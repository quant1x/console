# -*- coding: UTF-8 -*-
# Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
# SPDX-License-Identifier: MIT

"""颜色、样式与格式化包装，语义对齐 console-rs `utils.rs`。"""

from __future__ import annotations

import enum
import os
import sys
from dataclasses import dataclass
from typing import Any

__all__ = [
    "Attribute",
    "Color",
    "Color256",
    "Style",
    "StyledObject",
    "TrueColor",
    "colors_enabled",
    "colors_enabled_stderr",
    "set_colors_enabled",
    "set_colors_enabled_stderr",
    "set_true_colors_enabled",
    "set_true_colors_enabled_stderr",
    "style",
    "true_colors_enabled",
    "true_colors_enabled_stderr",
]


class Color(enum.Enum):
    """8 色前景/背景。"""

    BLACK = "black"
    RED = "red"
    GREEN = "green"
    YELLOW = "yellow"
    BLUE = "blue"
    MAGENTA = "magenta"
    CYAN = "cyan"
    WHITE = "white"


@dataclass(frozen=True)
class Color256:
    """256 色下标。"""

    index: int


@dataclass(frozen=True)
class TrueColor:
    """真彩色分量。"""

    red: int
    green: int
    blue: int


class Attribute(enum.IntEnum):
    """文本属性，值等于 SGR 参数减一。"""

    BOLD = 0
    DIM = 1
    ITALIC = 2
    UNDERLINED = 3
    BLINK = 4
    BLINK_FAST = 5
    REVERSE = 6
    HIDDEN = 7
    STRIKETHROUGH = 8


_COLOR_NUMBERS = {
    Color.BLACK: 0,
    Color.RED: 1,
    Color.GREEN: 2,
    Color.YELLOW: 3,
    Color.BLUE: 4,
    Color.MAGENTA: 5,
    Color.CYAN: 6,
    Color.WHITE: 7,
}

_ATTR_NAMES = {
    "bold": Attribute.BOLD,
    "dim": Attribute.DIM,
    "italic": Attribute.ITALIC,
    "underlined": Attribute.UNDERLINED,
    "blink": Attribute.BLINK,
    "blink_fast": Attribute.BLINK_FAST,
    "reverse": Attribute.REVERSE,
    "hidden": Attribute.HIDDEN,
    "strikethrough": Attribute.STRIKETHROUGH,
}

_stdout_colors: bool | None = None
_stderr_colors: bool | None = None
_stdout_true_colors: bool | None = None
_stderr_true_colors: bool | None = None


def _is_terminal(stream: Any) -> bool:
    try:
        return bool(stream.isatty())
    except (AttributeError, ValueError, OSError):
        return False


def _is_color_terminal(stream: Any) -> bool:
    if not _is_terminal(stream):
        return False
    if "NO_COLOR" in os.environ:
        return False
    return os.environ.get("TERM") != "dumb"


def _is_true_color_terminal(stream: Any) -> bool:
    if not _is_color_terminal(stream):
        return False
    return os.environ.get("COLORTERM") in ("truecolor", "24bit")


def _default_colors_enabled(stream: Any) -> bool:
    clicolor = os.environ.get("CLICOLOR", "1") != "0"
    forced = os.environ.get("CLICOLOR_FORCE", "0") != "0"
    return (_is_color_terminal(stream) and clicolor) or forced


def colors_enabled() -> bool:
    """stdout 是否应输出颜色。"""
    global _stdout_colors
    if _stdout_colors is None:
        _stdout_colors = _default_colors_enabled(sys.stdout)
    return _stdout_colors


def colors_enabled_stderr() -> bool:
    """stderr 是否应输出颜色。"""
    global _stderr_colors
    if _stderr_colors is None:
        _stderr_colors = _default_colors_enabled(sys.stderr)
    return _stderr_colors


def true_colors_enabled() -> bool:
    """stdout 是否支持真彩色。"""
    global _stdout_true_colors
    if _stdout_true_colors is None:
        _stdout_true_colors = _is_true_color_terminal(sys.stdout)
    return _stdout_true_colors


def true_colors_enabled_stderr() -> bool:
    """stderr 是否支持真彩色。"""
    global _stderr_true_colors
    if _stderr_true_colors is None:
        _stderr_true_colors = _is_true_color_terminal(sys.stderr)
    return _stderr_true_colors


def set_colors_enabled(value: bool) -> None:
    """覆盖 stdout 的着色开关。"""
    global _stdout_colors
    _stdout_colors = value


def set_colors_enabled_stderr(value: bool) -> None:
    """覆盖 stderr 的着色开关。"""
    global _stderr_colors
    _stderr_colors = value


def set_true_colors_enabled(value: bool) -> None:
    """覆盖 stdout 的真彩色开关。"""
    global _stdout_true_colors
    _stdout_true_colors = value


def set_true_colors_enabled_stderr(value: bool) -> None:
    """覆盖 stderr 的真彩色开关。"""
    global _stderr_true_colors
    _stderr_true_colors = value


class Style:
    """可链式构建的样式。"""

    def __init__(self) -> None:
        self._fg: Color | Color256 | TrueColor | None = None
        self._bg: Color | Color256 | TrueColor | None = None
        self.fg_bright = False
        self.bg_bright = False
        self.attrs: set[Attribute] = set()
        self.force: bool | None = None
        self._for_stderr = False

    @classmethod
    def from_dotted_str(cls, spec: str) -> "Style":
        """解析 console-rs 的点分说明符。"""
        style = cls()
        for part in spec.split("."):
            if part in _ATTR_NAMES:
                style.attrs.add(_ATTR_NAMES[part])
                continue
            if part == "bright":
                style.fg_bright = True
                continue
            if part == "on_bright":
                style.bg_bright = True
                continue
            if part.startswith("on_#") and len(part) == 10:
                try:
                    style._bg = TrueColor(int(part[4:6], 16), int(part[6:8], 16), int(part[8:10], 16))
                except ValueError:
                    continue
                continue
            if part.startswith("#") and len(part) == 7:
                try:
                    style._fg = TrueColor(int(part[1:3], 16), int(part[3:5], 16), int(part[5:7], 16))
                except ValueError:
                    continue
                continue
            if part.startswith("on_"):
                name = part[3:]
                color = _named_color(name)
                if color is not None:
                    style._bg = color
                else:
                    try:
                        style._bg = Color256(int(name))
                    except ValueError:
                        continue
                continue
            color = _named_color(part)
            if color is not None:
                style._fg = color
            else:
                try:
                    style._fg = Color256(int(part))
                except ValueError:
                    continue
        return style

    def fg(self, color: Color | Color256 | TrueColor) -> "Style":
        self._fg = color
        return self

    def bg(self, color: Color | Color256 | TrueColor) -> "Style":
        self._bg = color
        return self

    def attr(self, attribute: Attribute) -> "Style":
        self.attrs.add(attribute)
        return self

    def force_styling(self, value: bool) -> "Style":
        self.force = value
        return self

    def for_stderr(self) -> "Style":
        self._for_stderr = True
        return self

    def for_stdout(self) -> "Style":
        self._for_stderr = False
        return self

    def apply_to(self, value: Any) -> "StyledObject":
        return StyledObject(self, value)

    def _enabled(self) -> bool:
        if self.force is not None:
            return self.force
        return colors_enabled_stderr() if self._for_stderr else colors_enabled()

    def _render(self, value: str) -> str:
        if not self._enabled():
            return value
        codes: list[str] = []
        if self._fg is not None:
            codes.append(_foreground(self._fg, self.fg_bright))
        if self._bg is not None:
            codes.append(_background(self._bg, self.bg_bright))
        for attribute in sorted(self.attrs):
            codes.append(f"\x1b[{int(attribute) + 1}m")
        if not codes:
            return value
        return "".join(codes) + value + "\x1b[0m"

    def _named(self, color: Color) -> "Style":
        self._fg = color
        return self

    def black(self) -> "Style":
        return self._named(Color.BLACK)

    def red(self) -> "Style":
        return self._named(Color.RED)

    def green(self) -> "Style":
        return self._named(Color.GREEN)

    def yellow(self) -> "Style":
        return self._named(Color.YELLOW)

    def blue(self) -> "Style":
        return self._named(Color.BLUE)

    def magenta(self) -> "Style":
        return self._named(Color.MAGENTA)

    def cyan(self) -> "Style":
        return self._named(Color.CYAN)

    def white(self) -> "Style":
        return self._named(Color.WHITE)

    def color256(self, index: int) -> "Style":
        return self.fg(Color256(index))

    def true_color(self, red: int, green: int, blue: int) -> "Style":
        return self.fg(TrueColor(red, green, blue))

    def on_black(self) -> "Style":
        return self._on_named(Color.BLACK)

    def on_red(self) -> "Style":
        return self._on_named(Color.RED)

    def on_green(self) -> "Style":
        return self._on_named(Color.GREEN)

    def on_yellow(self) -> "Style":
        return self._on_named(Color.YELLOW)

    def on_blue(self) -> "Style":
        return self._on_named(Color.BLUE)

    def on_magenta(self) -> "Style":
        return self._on_named(Color.MAGENTA)

    def on_cyan(self) -> "Style":
        return self._on_named(Color.CYAN)

    def on_white(self) -> "Style":
        return self._on_named(Color.WHITE)

    def _on_named(self, color: Color) -> "Style":
        self._bg = color
        return self

    def on_color256(self, index: int) -> "Style":
        return self.bg(Color256(index))

    def on_true_color(self, red: int, green: int, blue: int) -> "Style":
        return self.bg(TrueColor(red, green, blue))

    def bright(self) -> "Style":
        self.fg_bright = True
        return self

    def on_bright(self) -> "Style":
        self.bg_bright = True
        return self

    def bold(self) -> "Style":
        return self.attr(Attribute.BOLD)

    def dim(self) -> "Style":
        return self.attr(Attribute.DIM)

    def italic(self) -> "Style":
        return self.attr(Attribute.ITALIC)

    def underlined(self) -> "Style":
        return self.attr(Attribute.UNDERLINED)

    def blink(self) -> "Style":
        return self.attr(Attribute.BLINK)

    def blink_fast(self) -> "Style":
        return self.attr(Attribute.BLINK_FAST)

    def reverse(self) -> "Style":
        return self.attr(Attribute.REVERSE)

    def hidden(self) -> "Style":
        return self.attr(Attribute.HIDDEN)

    def strikethrough(self) -> "Style":
        return self.attr(Attribute.STRIKETHROUGH)


def _named_color(name: str) -> Color | None:
    try:
        return Color(name)
    except ValueError:
        return None


def _foreground(color: Color | Color256 | TrueColor, bright: bool) -> str:
    if isinstance(color, TrueColor):
        return f"\x1b[38;2;{color.red};{color.green};{color.blue}m"
    if isinstance(color, Color256):
        return f"\x1b[38;5;{color.index}m"
    number = _COLOR_NUMBERS[color]
    if bright:
        return f"\x1b[38;5;{number + 8}m"
    return f"\x1b[{number + 30}m"


def _background(color: Color | Color256 | TrueColor, bright: bool) -> str:
    if isinstance(color, TrueColor):
        return f"\x1b[48;2;{color.red};{color.green};{color.blue}m"
    if isinstance(color, Color256):
        return f"\x1b[48;5;{color.index}m"
    number = _COLOR_NUMBERS[color]
    if bright:
        return f"\x1b[48;5;{number + 8}m"
    return f"\x1b[{number + 40}m"


class StyledObject:
    """把样式与待输出值绑定的包装，`str()`/`format()` 时渲染。"""

    def __init__(self, style: Style, value: Any) -> None:
        self._style = style
        self._value = value

    def force_styling(self, value: bool) -> "StyledObject":
        self._style.force_styling(value)
        return self

    def for_stderr(self) -> "StyledObject":
        self._style.for_stderr()
        return self

    def fg(self, color: Color | Color256 | TrueColor) -> "StyledObject":
        self._style.fg(color)
        return self

    def bg(self, color: Color | Color256 | TrueColor) -> "StyledObject":
        self._style.bg(color)
        return self

    def attr(self, attribute: Attribute) -> "StyledObject":
        self._style.attr(attribute)
        return self

    def color256(self, index: int) -> "StyledObject":
        self._style.color256(index)
        return self

    def true_color(self, red: int, green: int, blue: int) -> "StyledObject":
        self._style.true_color(red, green, blue)
        return self

    def on_color256(self, index: int) -> "StyledObject":
        self._style.on_color256(index)
        return self

    def on_true_color(self, red: int, green: int, blue: int) -> "StyledObject":
        self._style.on_true_color(red, green, blue)
        return self

    def black(self) -> "StyledObject":
        self._style.black()
        return self

    def red(self) -> "StyledObject":
        self._style.red()
        return self

    def green(self) -> "StyledObject":
        self._style.green()
        return self

    def yellow(self) -> "StyledObject":
        self._style.yellow()
        return self

    def blue(self) -> "StyledObject":
        self._style.blue()
        return self

    def magenta(self) -> "StyledObject":
        self._style.magenta()
        return self

    def cyan(self) -> "StyledObject":
        self._style.cyan()
        return self

    def white(self) -> "StyledObject":
        self._style.white()
        return self

    def bright(self) -> "StyledObject":
        self._style.bright()
        return self

    def on_black(self) -> "StyledObject":
        self._style.on_black()
        return self

    def on_red(self) -> "StyledObject":
        self._style.on_red()
        return self

    def on_green(self) -> "StyledObject":
        self._style.on_green()
        return self

    def on_yellow(self) -> "StyledObject":
        self._style.on_yellow()
        return self

    def on_blue(self) -> "StyledObject":
        self._style.on_blue()
        return self

    def on_magenta(self) -> "StyledObject":
        self._style.on_magenta()
        return self

    def on_cyan(self) -> "StyledObject":
        self._style.on_cyan()
        return self

    def on_white(self) -> "StyledObject":
        self._style.on_white()
        return self

    def on_bright(self) -> "StyledObject":
        self._style.on_bright()
        return self

    def bold(self) -> "StyledObject":
        self._style.bold()
        return self

    def dim(self) -> "StyledObject":
        self._style.dim()
        return self

    def italic(self) -> "StyledObject":
        self._style.italic()
        return self

    def underlined(self) -> "StyledObject":
        self._style.underlined()
        return self

    def blink(self) -> "StyledObject":
        self._style.blink()
        return self

    def blink_fast(self) -> "StyledObject":
        self._style.blink_fast()
        return self

    def reverse(self) -> "StyledObject":
        self._style.reverse()
        return self

    def hidden(self) -> "StyledObject":
        self._style.hidden()
        return self

    def strikethrough(self) -> "StyledObject":
        self._style.strikethrough()
        return self

    def for_stdout(self) -> "StyledObject":
        self._style.for_stdout()
        return self


    def __str__(self) -> str:
        return self._style._render(str(self._value))

    def __format__(self, spec: str) -> str:
        return format(str(self), spec)

    def __repr__(self) -> str:
        return self.__str__()


def style(value: Any) -> StyledObject:
    """用空样式包装一个值。"""
    return StyledObject(Style(), value)
