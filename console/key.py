# -*- coding: UTF-8 -*-
# Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
# SPDX-License-Identifier: MIT

"""按键映射与基础输入，API 对齐 console-rs `Key`。

`read_key` 解析方向键等 ESC 序列；带初始文本的行编辑见 `Term.read_line_initial_text`。
"""

from __future__ import annotations

import enum
import getpass
from dataclasses import dataclass
from typing import IO

__all__ = ["Key", "KeyKind", "read_char", "read_key", "read_line", "read_secure_line"]


class KeyKind(enum.Enum):
    """按键类别。"""

    UNKNOWN = "unknown"
    ARROW_LEFT = "arrow_left"
    ARROW_RIGHT = "arrow_right"
    ARROW_UP = "arrow_up"
    ARROW_DOWN = "arrow_down"
    ENTER = "enter"
    ESCAPE = "escape"
    BACKSPACE = "backspace"
    HOME = "home"
    END = "end"
    TAB = "tab"
    BACK_TAB = "back_tab"
    ALT = "alt"
    DEL = "del"
    SHIFT = "shift"
    INSERT = "insert"
    PAGE_UP = "page_up"
    PAGE_DOWN = "page_down"
    CHAR = "char"
    CTRL_C = "ctrl_c"


@dataclass(frozen=True)
class Key:
    """一次按键；`CHAR` 时 `char` 保存字符。"""

    kind: KeyKind
    char: str | None = None


def read_char(reader: IO[str]) -> str:
    """读取一个字符；EOF 抛 `EOFError`。"""
    value = reader.read(1)
    if value == "":
        raise EOFError("输入已结束")
    return value


_CSI_KEYS = {
    "A": KeyKind.ARROW_UP,
    "B": KeyKind.ARROW_DOWN,
    "C": KeyKind.ARROW_RIGHT,
    "D": KeyKind.ARROW_LEFT,
    "H": KeyKind.HOME,
    "F": KeyKind.END,
    "Z": KeyKind.BACK_TAB,
}

_CSI_TILDE_KEYS = {
    "1": KeyKind.HOME,
    "7": KeyKind.HOME,
    "4": KeyKind.END,
    "8": KeyKind.END,
    "2": KeyKind.INSERT,
    "3": KeyKind.DEL,
    "5": KeyKind.PAGE_UP,
    "6": KeyKind.PAGE_DOWN,
}


def _read_escape(reader: IO[str]) -> Key:
    prefix = reader.read(1)
    if prefix == "":
        return Key(KeyKind.ESCAPE)
    if prefix == "O":
        final = reader.read(1)
        return Key(_CSI_KEYS.get(final, KeyKind.UNKNOWN))
    if prefix != "[":
        return Key(KeyKind.UNKNOWN)
    params = ""
    while True:
        ch = reader.read(1)
        if ch == "":
            return Key(KeyKind.UNKNOWN)
        if ch.isalpha() or ch == "~":
            break
        params += ch
    if ch == "~":
        return Key(_CSI_TILDE_KEYS.get(params, KeyKind.UNKNOWN))
    return Key(_CSI_KEYS.get(ch, KeyKind.UNKNOWN))


def read_key(reader: IO[str]) -> Key:
    """读取一个按键；ESC 序列解析为方向键等。"""
    ch = read_char(reader)
    if ch in ("\r", "\n"):
        return Key(KeyKind.ENTER)
    if ch == "\x1b":
        return _read_escape(reader)
    if ch in ("\x7f", "\b"):
        return Key(KeyKind.BACKSPACE)
    if ch == "\t":
        return Key(KeyKind.TAB)
    if ch == "\x03":
        return Key(KeyKind.CTRL_C)
    if ch.isprintable():
        return Key(KeyKind.CHAR, ch)
    return Key(KeyKind.UNKNOWN)


def read_line(reader: IO[str]) -> str:
    """读取一行；去掉行尾换行，EOF 返回已读内容。"""
    parts: list[str] = []
    while True:
        ch = reader.read(1)
        if ch == "":
            break
        if ch in ("\r", "\n"):
            break
        parts.append(ch)
    return "".join(parts)


def read_secure_line(prompt: str = "") -> str:
    """无回显读取一行。"""
    return getpass.getpass(prompt)
