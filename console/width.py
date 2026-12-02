# -*- coding: UTF-8 -*-
# Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
# SPDX-License-Identifier: MIT

"""终端列宽、截断与补白，语义对齐 console-rs `utils.rs`。"""

from __future__ import annotations

import enum
import unicodedata

from .ansi import AnsiCodeIterator

__all__ = ["Alignment", "measure_text_width", "pad_str", "pad_str_with", "truncate_str"]


class Alignment(enum.Enum):
    """补白对齐方向。"""

    LEFT = "left"
    CENTER = "center"
    RIGHT = "right"


def _char_width(ch: str) -> int:
    if not ch:
        return 0
    code = ord(ch)
    if code < 0x20 or 0x7F <= code <= 0x9F:
        return 0
    if unicodedata.category(ch) in ("Mn", "Me", "Cf", "Cc", "Cs"):
        return 0
    east_asian = unicodedata.east_asian_width(ch)
    if east_asian in ("W", "F"):
        return 2
    return 1


def _str_width(text: str) -> int:
    total = 0
    join_next = False
    for ch in text:
        if join_next:
            join_next = False
            continue
        if ch == "\u200d":
            join_next = True
            continue
        total += _char_width(ch)
    return total


def measure_text_width(text: str) -> int:
    """测可见列宽；可打印 ASCII 直接取字节数。"""
    if text.isascii() and all(0x20 <= ord(ch) <= 0x7E for ch in text):
        return len(text)
    return sum(_str_width(part) for part, is_ansi in AnsiCodeIterator(text) if not is_ansi)


def _cut_index(text: str, budget: int) -> int:
    """最长可放入 budget 列的前缀下标，不拆开显示簇。"""
    columns = 0
    cluster_start = 0
    joins_next = False
    for index, ch in enumerate(text):
        keeps_cluster = index == cluster_start or joins_next or _char_width(ch) == 0
        joins_next = ch == "\u200d"
        if keeps_cluster:
            continue
        cluster_width = _str_width(text[cluster_start:index])
        if columns + cluster_width > budget:
            return cluster_start
        columns += cluster_width
        cluster_start = index
    if columns + _str_width(text[cluster_start:]) <= budget:
        return len(text)
    return cluster_start


def truncate_str(text: str, width: int, tail: str) -> str:
    """按显示宽度截断，保留 ANSI 序列并在尾部追加 tail。"""
    if measure_text_width(text) <= width:
        return text

    iterator = AnsiCodeIterator(text)
    length = 0
    result: str | None = None
    tail_width = measure_text_width(tail)

    while True:
        try:
            part, is_ansi = next(iterator)
        except StopIteration:
            break
        if is_ansi:
            if result is not None:
                result += part
            continue
        if result is None:
            budget = max(width - tail_width, 0)
            if _str_width(part) + length > budget:
                current = iterator.current_slice()
                remaining = max(budget - length, 0)
                cut = len(current) - len(part) + _cut_index(part, remaining)
                result = current[:cut] + tail
            length += _str_width(part)
    return text if result is None else result


def pad_str(text: str, width: int, align: Alignment, truncate: str | None = None) -> str:
    """按列宽补空格；超宽时按 truncate 标记截断。"""
    return pad_str_with(text, width, align, truncate, " ")


def pad_str_with(
    text: str,
    width: int,
    align: Alignment,
    truncate: str | None,
    pad: str,
) -> str:
    """按列宽补指定字符；超宽时按 truncate 标记截断。"""
    columns = measure_text_width(text)
    if columns >= width:
        return text if truncate is None else truncate_str(text, width, truncate)

    diff = (width - columns) // max(_char_width(pad), 1)
    if align is Alignment.LEFT:
        left, right = 0, diff
    elif align is Alignment.RIGHT:
        left, right = diff, 0
    else:
        left, right = diff // 2, diff - diff // 2
    return pad * left + text + pad * right
