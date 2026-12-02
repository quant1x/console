# -*- coding: UTF-8 -*-
# Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
# SPDX-License-Identifier: MIT

"""字符宽度与 ANSI 序列处理。

宽度以终端列为单位：半角字符为 1 列，东亚全角/宽字符为 2 列，组合字符、控制
字符与格式字符为 0 列。测宽一律跳过 ANSI 转义序列，只统计可见字符的列数。

`DEFAULT_WIDTH.set_default_cjk(True)` 把 East Asian Ambiguous 字符（`█`、`○`、
`±` 一类）从 1 列改为 2 列；该开关是进程级全局设置，所有入口共享。
"""

from __future__ import annotations

import unicodedata

__all__ = [
    "DEFAULT_WIDTH",
    "Width",
    "ansi_segments",
    "ansi_slice",
    "char_width",
    "measure_text_width",
    "pad_and_truncate",
    "str_width",
    "truncate",
]


class Width:
    """宽度测量入口。

    Ambiguous 字符默认按 1 列计，`set_default_cjk(True)` 后按 2 列计。开关值
    保存在模块级变量里，因此每个 `Width` 实例看到的是同一个设置。
    """

    def set_default_cjk(self, is_cjk: bool) -> None:
        """切换 Ambiguous 字符的宽度口径。

        :param is_cjk: 为真时 Ambiguous 字符按 2 列计
        """
        global _CJK_WIDE
        _CJK_WIDE = bool(is_cjk)

    def char(self, ch: str) -> int:
        """测单个字符的宽度。

        :param ch: 单个字符
        :return: 终端列数
        """
        return char_width(ch, _CJK_WIDE)

    def str(self, s: str) -> int:
        """测字符串的宽度，不跳过 ANSI 序列。

        :param s: 待测字符串
        :return: 终端列数
        """
        return str_width(s, _CJK_WIDE)

    def ansi_str(self, s: str) -> int:
        """测字符串的可见宽度，跳过 ANSI 序列。

        :param s: 可能含 ANSI 转义的字符串
        :return: 终端列数
        """
        return measure_text_width(s)


_CJK_WIDE = False
DEFAULT_WIDTH = Width()


def char_width(ch: str, cjk: bool = False) -> int:
    """测单个字符的终端列数。

    控制字符、组合字符、格式字符与代理字符记 0 列；东亚宽字符与全角字符记
    2 列；Ambiguous 字符在 `cjk` 为真时记 2 列，否则 1 列。

    :param ch: 单个字符
    :param cjk: Ambiguous 字符是否按 2 列计
    :return: 终端列数
    """
    if not ch:
        return 0
    cp = ord(ch)
    if cp < 0x20 or 0x7F <= cp <= 0x9F:
        return 0
    category = unicodedata.category(ch)
    if category in ("Mn", "Me", "Cf", "Cc", "Cs"):
        return 0
    east_asian = unicodedata.east_asian_width(ch)
    if east_asian in ("W", "F"):
        return 2
    if east_asian == "A":
        return 2 if cjk else 1
    return 1


def str_width(s: str, cjk: bool = False) -> int:
    """逐字符累加宽，不识别 ANSI 序列。

    :param s: 待测字符串
    :param cjk: Ambiguous 字符是否按 2 列计
    :return: 终端列数
    """
    return sum(char_width(ch, cjk) for ch in s)


# ---------------------------------------------------------------------------
# ANSI 分段
# ---------------------------------------------------------------------------

_ANSI_START = 0
_ANSI_S1, _ANSI_S2, _ANSI_S3, _ANSI_S4 = 1, 2, 3, 4
_ANSI_S5, _ANSI_S6, _ANSI_S7, _ANSI_S8 = 5, 6, 7, 8
_ANSI_S9, _ANSI_S10, _ANSI_S11, _ANSI_TRAP = 9, 10, 11, 12

_FINAL_STATES = frozenset((_ANSI_S3, _ANSI_S5, _ANSI_S6, _ANSI_S7, _ANSI_S8, _ANSI_S9, _ANSI_S11))


def _is_digit_0_2(c: str) -> bool:
    return "0" <= c <= "2"


def _is_digit_3_9(c: str) -> bool:
    return "3" <= c <= "9"


def _is_final_char(c: str) -> bool:
    return ("A" <= c <= "P") or c in ("R", "Z", "c", "q", "r", "y", "=", ">", "<") or ("f" <= c <= "n")


def _transition(state: int, c: str) -> int:
    code = ord(c)
    if code in (0x1B, 0x9B):
        if state == _ANSI_START:
            return _ANSI_S1
        return _ANSI_TRAP

    if c in ("(", ")"):
        if state == _ANSI_S1:
            return _ANSI_S2
        if state in (_ANSI_S2, _ANSI_S4):
            return _ANSI_S4
        return _ANSI_TRAP

    if c == ";":
        if state in (_ANSI_S1, _ANSI_S2, _ANSI_S4):
            return _ANSI_S4
        if state in (_ANSI_S5, _ANSI_S6, _ANSI_S7, _ANSI_S8, _ANSI_S10):
            return _ANSI_S10
        return _ANSI_TRAP

    if c in ("[", "#", "?"):
        if state in (_ANSI_S1, _ANSI_S2, _ANSI_S4):
            return _ANSI_S4
        return _ANSI_TRAP

    if _is_digit_0_2(c):
        if state in (_ANSI_S1, _ANSI_S4):
            return _ANSI_S5
        if state == _ANSI_S2:
            return _ANSI_S3
        if state == _ANSI_S5:
            return _ANSI_S6
        if state == _ANSI_S6:
            return _ANSI_S7
        if state == _ANSI_S7:
            return _ANSI_S8
        if state == _ANSI_S8:
            return _ANSI_S9
        if state == _ANSI_S10:
            return _ANSI_S5
        return _ANSI_TRAP

    if _is_digit_3_9(c):
        if state in (_ANSI_S1, _ANSI_S4):
            return _ANSI_S5
        if state == _ANSI_S2:
            return _ANSI_S5
        if state == _ANSI_S5:
            return _ANSI_S6
        if state == _ANSI_S6:
            return _ANSI_S7
        if state == _ANSI_S7:
            return _ANSI_S8
        if state == _ANSI_S8:
            return _ANSI_S9
        if state == _ANSI_S10:
            return _ANSI_S5
        return _ANSI_TRAP

    if _is_final_char(c):
        if state in (_ANSI_S1, _ANSI_S2, _ANSI_S4, _ANSI_S5, _ANSI_S6, _ANSI_S7, _ANSI_S8, _ANSI_S10):
            return _ANSI_S11
        return _ANSI_TRAP

    return _ANSI_TRAP


def _match_ansi_code_at(s: str, index: int) -> tuple[int, bool]:
    state = _ANSI_START
    maybe_end = -1
    j = index
    while j < len(s):
        state = _transition(state, s[j])
        if state in _FINAL_STATES:
            maybe_end = j
        if state == _ANSI_TRAP:
            break
        j += 1
    if maybe_end < 0:
        return 0, False
    return maybe_end + 1, True


def ansi_segments(s: str) -> list[tuple[str, bool]]:
    """把字符串拆成 (文本, 是否 ANSI 序列) 的片段。

    只带 ESC 或停在 CSI 引导符上的片段按普通文本处理；一旦进入参数位（如
    `\\x1b[3`），按 ANSI 片段计，宽度为 0。

    :param s: 待拆分的字符串
    :return: 片段列表，第二项为 `True` 表示该片段是 ANSI 转义序列
    """
    segments: list[tuple[str, bool]] = []
    start = 0
    i = 0
    while i < len(s):
        if s[i] in ("\x1b", "\x9b"):
            end, ok = _match_ansi_code_at(s, i)
            if ok:
                if i > start:
                    segments.append((s[start:i], False))
                segments.append((s[i:end], True))
                start = end
                i = end
                continue
        i += 1
    if start < len(s):
        segments.append((s[start:], False))
    return segments


def measure_text_width(s: str) -> int:
    """测可见宽度：跳过 ANSI 转义，只累加文本片段。

    :param s: 可能含 ANSI 转义的字符串
    :return: 终端列数
    """
    if not s:
        return 0
    total = 0
    for text, is_ansi in ansi_segments(s):
        if not is_ansi:
            total += str_width(text, _CJK_WIDE)
    return total


def ansi_slice(s: str, start: int, end: int) -> str:
    """按可见列区间取子串，保留区间内出现的 ANSI 序列。

    区间是左闭右开的可见列范围；跨越区间的宽字符不会被切开，整字丢弃。

    :param s: 可能含 ANSI 转义的字符串
    :param start: 起始列，负数按 0 处理
    :param end: 结束列（不含）
    :return: 子串；`end <= start` 时返回空串
    """
    if start < 0:
        start = 0
    if end <= start:
        return ""

    out: list[str] = []
    col = 0
    for text, is_ansi in ansi_segments(s):
        if is_ansi:
            out.append(text)
            continue
        for ch in text:
            w = DEFAULT_WIDTH.char(ch)
            if start <= col and col + w <= end:
                out.append(ch)
            col += w
            if col > end:
                break
        if col > end:
            break
    return "".join(out)


def pad_and_truncate(s: str, width: int, align: str, truncate_text: bool) -> str:
    """把字符串补到指定可见宽度，必要时先截断。

    :param s: 可能含 ANSI 转义的字符串
    :param width: 目标可见宽度
    :param align: `"<"` 左对齐、`"^"` 居中、`">"` 右对齐
    :param truncate_text: 超宽时是否截断；为假则原样返回
    :return: 宽度为 `width` 的字符串；`width <= 0` 时返回空串
    """
    if width <= 0:
        return ""
    cols = measure_text_width(s)
    if cols == width:
        return s
    if cols > width:
        if not truncate_text:
            return s
        if align == "^":
            start_col = (cols - width) // 2
        elif align == ">":
            start_col = cols - width
        else:
            start_col = 0
        start_col = max(0, start_col)
        end_col = start_col + width
        s = ansi_slice(s, start_col, end_col)
        cols = measure_text_width(s)

    pad = width - cols
    if align == "^":
        left_pad = pad // 2
        right_pad = pad - left_pad
    elif align == ">":
        left_pad, right_pad = pad, 0
    else:
        left_pad, right_pad = 0, pad
    return " " * left_pad + s + " " * right_pad


def truncate(s: str, width: int, ellipsis: str = "…") -> str:
    """把字符串截到指定可见宽度，超出部分用省略号收尾。

    截断后若仍带着未闭合的 SGR 序列，自动补一个复位序列，避免颜色外溢到
    后续输出。

    :param s: 可能含 ANSI 转义的字符串
    :param width: 目标可见宽度
    :param ellipsis: 省略号文本，其宽度计入目标宽度
    :return: 可见宽度不超过 `width` 的字符串
    """
    if width <= 0:
        return ""
    if measure_text_width(s) <= width:
        return s
    ellipsis_width = measure_text_width(ellipsis)
    if ellipsis_width >= width:
        out = ansi_slice(s, 0, width)
    else:
        out = ansi_slice(s, 0, width - ellipsis_width) + ellipsis
    if "\x1b[" in out and not out.endswith("\x1b[0m"):
        out += "\x1b[0m"
    return out
