# -*- coding: UTF-8 -*-
# Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
# SPDX-License-Identifier: MIT

"""终端抽象：写入、尺寸、光标与终端特性，语义对齐 console-rs `term.rs`。"""

from __future__ import annotations

import enum
import os
import sys
from typing import IO, Any

from . import key as key_mod
from .emoji import wants_emoji
from .style import Style
from .width import _char_width

__all__ = [
    "Term",
    "TermFamily",
    "TermFeatures",
    "TermTarget",
    "is_dumb",
    "user_attended",
    "user_attended_stderr",
]


class TermTarget(enum.Enum):
    """终端输出的目标。"""

    STDOUT = "stdout"
    STDERR = "stderr"
    READ_WRITE_PAIR = "read_write_pair"


class TermFamily(enum.Enum):
    """终端实现族。"""

    FILE = "file"
    UNIX_TERM = "unix_term"
    WINDOWS_CONSOLE = "windows_console"
    DUMMY = "dummy"


def is_dumb() -> bool:
    """判断是否为 dumb 终端。"""
    default = os.name != "nt"
    term = os.environ.get("TERM")
    return term == "dumb" if term is not None else default


def _is_a_terminal(stream: Any) -> bool:
    try:
        return bool(stream.isatty())
    except (AttributeError, ValueError, OSError):
        return False


class TermFeatures:
    """终端能力查询。"""

    def __init__(self, term: "Term") -> None:
        self._term = term

    def is_attended(self) -> bool:
        """是否连接真实终端。"""
        return self._term.is_term

    def colors_supported(self) -> bool:
        """终端是否支持颜色。"""
        if not self.is_attended():
            return False
        if "NO_COLOR" in os.environ:
            return False
        return not is_dumb()

    def true_colors_supported(self) -> bool:
        """终端是否支持真彩色。"""
        if not self.colors_supported():
            return False
        return os.environ.get("COLORTERM") in ("truecolor", "24bit")

    def is_msys_tty(self) -> bool:
        """是否 MSYS 终端（Python 侧固定为假）。"""
        return False

    def wants_emoji(self) -> bool:
        """是否适合输出 emoji。"""
        return self.is_attended() and wants_emoji()

    def family(self) -> TermFamily:
        """终端实现族。"""
        if not self.is_attended():
            return TermFamily.FILE
        if os.name == "nt":
            return TermFamily.WINDOWS_CONSOLE
        return TermFamily.UNIX_TERM


class Term:
    """终端抽象。"""

    def __init__(
        self,
        writer: IO[str],
        *,
        reader: IO[str] | None = None,
        buffered: bool = False,
        target: TermTarget = TermTarget.STDOUT,
        style: Style | None = None,
    ) -> None:
        self._writer = writer
        self._reader = reader
        self._buffered = buffered
        self._buffer: list[str] = []
        self._target = target
        self._style = style if style is not None else Style()
        self._is_term = _is_a_terminal(writer)

    @classmethod
    def stdout(cls) -> "Term":
        return cls(sys.stdout, target=TermTarget.STDOUT)

    @classmethod
    def stderr(cls) -> "Term":
        return cls(sys.stderr, target=TermTarget.STDERR)

    @classmethod
    def buffered_stdout(cls) -> "Term":
        return cls(sys.stdout, buffered=True, target=TermTarget.STDOUT)

    @classmethod
    def buffered_stderr(cls) -> "Term":
        return cls(sys.stderr, buffered=True, target=TermTarget.STDERR)

    @classmethod
    def read_write_pair(cls, reader: IO[str], writer: IO[str], style: Style | None = None) -> "Term":
        return cls(writer, reader=reader, target=TermTarget.READ_WRITE_PAIR, style=style)

    def style(self) -> Style:
        """该终端的样式。"""
        return self._style

    def target(self) -> TermTarget:
        """输出目标。"""
        return self._target

    @property
    def is_term(self) -> bool:
        """是否连接真实终端。"""
        return self._is_term

    def features(self) -> TermFeatures:
        """能力查询。"""
        return TermFeatures(self)

    def _write_through(self, text: str) -> None:
        self._writer.write(text)

    def write_str(self, text: str) -> None:
        """写入字符串。"""
        if self._buffered:
            self._buffer.append(text)
        else:
            self._write_through(text)

    def write_line(self, text: str) -> None:
        """写入一行。"""
        self.write_str(text)
        self.write_str("\n")

    def flush(self) -> None:
        """刷新缓冲。"""
        if self._buffered and self._buffer:
            self._write_through("".join(self._buffer))
            self._buffer.clear()
        self._writer.flush()

    def size_checked(self) -> tuple[int, int] | None:
        """终端尺寸 (rows, columns)；无法确定时为空。"""
        try:
            fd = self._writer.fileno()
            size = os.get_terminal_size(fd)
        except (AttributeError, ValueError, OSError):
            return None
        if size.lines <= 0 or size.columns <= 0:
            return None
        return size.lines, size.columns

    def size(self) -> tuple[int, int]:
        """终端尺寸；无法确定时回退 24x80。"""
        return self.size_checked() or (24, 80)

    def move_cursor_to(self, x: int, y: int) -> None:
        """光标移到 0 基坐标 (x, y)。"""
        self.write_str(f"\x1b[{y + 1};{x + 1}H")

    def move_cursor_up(self, n: int) -> None:
        if n > 0:
            self.write_str(f"\x1b[{n}A")

    def move_cursor_down(self, n: int) -> None:
        if n > 0:
            self.write_str(f"\x1b[{n}B")

    def move_cursor_left(self, n: int) -> None:
        if n > 0:
            self.write_str(f"\x1b[{n}D")

    def move_cursor_right(self, n: int) -> None:
        if n > 0:
            self.write_str(f"\x1b[{n}C")

    def clear_line(self) -> None:
        self.write_str("\r\x1b[2K")

    def clear_last_lines(self, n: int) -> None:
        self.move_cursor_up(n)
        for _ in range(n):
            self.clear_line()
            self.move_cursor_down(1)
        self.move_cursor_up(n)

    def clear_screen(self) -> None:
        self.write_str("\r\x1b[2J\r\x1b[H")

    def clear_to_end_of_screen(self) -> None:
        self.write_str("\r\x1b[0J")

    def clear_chars(self, n: int) -> None:
        if n > 0:
            self.write_str(f"\x1b[{n}D\x1b[0K")

    def read_char(self) -> str:
        """读取一个字符；非终端抛 `OSError`，回车返回 `\\n`，与 console-rs 一致。"""
        if not self._is_term:
            raise OSError("不是终端")
        while True:
            key = self.read_key()
            if key.kind is key_mod.KeyKind.CHAR:
                return key.char or ""
            if key.kind is key_mod.KeyKind.ENTER:
                return "\n"

    def read_key(self) -> "key_mod.Key":
        """读取一个按键；非终端返回 `UNKNOWN`，与 console-rs 一致。"""
        if not self._is_term:
            return key_mod.Key(key_mod.KeyKind.UNKNOWN)
        if self._reader is None:
            raise OSError("终端未提供输入流")
        return key_mod.read_key(self._reader)

    def read_key_raw(self) -> "key_mod.Key":
        """读取一个按键（raw）；本实现不把 Ctrl-C 转成信号，与 `read_key` 等价。"""
        return self.read_key()

    def read_line(self) -> str:
        """读取一行；非终端返回空串，与 console-rs 一致。"""
        return self.read_line_initial_text("")

    def read_line_initial_text(self, initial: str) -> str:
        """带初始文本读取一行，返回初始文本之后新输入的文本。

        初始文本不可退格删除；非终端直接返回空串，与 console-rs 一致。
        """
        if not self._is_term:
            return ""
        self.write_str(initial)
        chars = list(initial)
        prefix_len = len(chars)
        while True:
            try:
                key = self.read_key()
            except EOFError:
                break
            if key.kind is key_mod.KeyKind.BACKSPACE:
                if prefix_len < len(chars):
                    self.clear_chars(_char_width(chars.pop()))
                self.flush()
            elif key.kind is key_mod.KeyKind.CHAR:
                char = key.char or ""
                chars.append(char)
                self.write_str(char)
                self.flush()
            elif key.kind is key_mod.KeyKind.ENTER:
                self.write_str(f"\n{initial}")
                return "".join(chars[prefix_len:])
        return "".join(chars[prefix_len:])

    def read_secure_line(self) -> str:
        """无回显读取一行；非终端返回空串，与 console-rs 一致。"""
        if not self._is_term:
            return ""
        return key_mod.read_secure_line()

    def set_title(self, title: str) -> None:
        if self._is_term:
            self.write_str(f"\x1b]0;{title}\x07")

    def show_cursor(self) -> None:
        self.write_str("\x1b[?25h")

    def hide_cursor(self) -> None:
        self.write_str("\x1b[?25l")


def user_attended() -> bool:
    """stdout 是否连接终端。"""
    return Term.stdout().features().is_attended()


def user_attended_stderr() -> bool:
    """stderr 是否连接终端。"""
    return Term.stderr().features().is_attended()
