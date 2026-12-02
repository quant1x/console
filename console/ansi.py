# -*- coding: UTF-8 -*-
# Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
# SPDX-License-Identifier: MIT

"""ANSI 序列识别与剥离，语义对齐 console-rs `ansi.rs`。"""

from __future__ import annotations

__all__ = ["AnsiCodeIterator", "WithoutAnsi", "strip_ansi_codes"]

_ESC = "\x1b"
_ST = "\x9c"

# console-rs 的状态机：S1 是进入参数后的初始状态。
_S1, _S2, _S3, _S4, _S5, _S6, _S7, _S8, _S9, _S10, _S11, _TRAP = range(1, 13)
_FINAL_STATES = frozenset((_S3, _S5, _S6, _S7, _S8, _S9, _S11))


def _transition(state: int, ch: str) -> int:
    code = ord(ch)
    if code in (0x1B, 0x9B):
        return _S1 if state == 0 else _TRAP
    if ch in "()":
        if state == _S1:
            return _S2
        if state in (_S2, _S4):
            return _S4
        return _TRAP
    if ch in ";:":
        if state in (_S1, _S2, _S4):
            return _S4
        if state in (_S5, _S6, _S7, _S8, _S10):
            return _S10
        return _TRAP
    if ch in "[#?":
        if state in (_S1, _S2, _S4):
            return _S4
        return _TRAP
    if "0" <= ch <= "2":
        return {
            _S1: _S5,
            _S4: _S5,
            _S2: _S3,
            _S5: _S6,
            _S6: _S7,
            _S7: _S8,
            _S8: _S9,
            _S10: _S5,
        }.get(state, _TRAP)
    if "3" <= ch <= "9":
        return {
            _S1: _S5,
            _S4: _S5,
            _S2: _S5,
            _S5: _S6,
            _S6: _S7,
            _S7: _S8,
            _S8: _S9,
            _S10: _S5,
        }.get(state, _TRAP)
    if _is_final_char(ch):
        if state in (_S1, _S2, _S4, _S5, _S6, _S7, _S8, _S10):
            return _S11
        return _TRAP
    return _TRAP


def _is_final_char(ch: str) -> bool:
    return ("@" <= ch <= "Z") or ("`" <= ch <= "~") or ch in "=><"


def _dfa_end(s: str, start: int) -> int | None:
    state = _S1
    maybe_end: int | None = None
    index = start
    while index < len(s):
        state = _transition(state, s[index])
        if state in _FINAL_STATES:
            maybe_end = index
        if state == _TRAP:
            return None if maybe_end is None else maybe_end + 1
        index += 1
    return None if maybe_end is None else maybe_end + 1


def _consume_osc(s: str, start: int) -> int:
    end = start + 1
    if start + 1 >= len(s) or s[start + 1] != "]":
        return end
    end = start + 2
    index = start + 2
    while index < len(s):
        ch = s[index]
        end = index + 1
        if ch == _ESC:
            nxt = s[index + 1] if index + 1 < len(s) else None
            if nxt == "\\":
                end = index + 2
                return end
            index += 1
            continue
        if ch == "\x07":
            return end
        index += 1
    return end


def _consume_dcs(s: str, start: int) -> int:
    end = start + 1
    if start + 1 >= len(s) or s[start + 1] != "P":
        return end
    end = start + 2
    index = start + 2
    while index < len(s):
        ch = s[index]
        end = index + 1
        if ch == _ESC:
            nxt = s[index + 1] if index + 1 < len(s) else None
            if nxt == "\\":
                return index + 2
            if nxt is None:
                return end
            index += 1
            continue
        if ch == _ST:
            return end
        index += 1
    return end


def _find_ansi(s: str, start: int) -> tuple[int, int] | None:
    index = start
    while index < len(s):
        ch = s[index]
        if ch == _ESC:
            if index + 1 < len(s) and s[index + 1] == "]":
                return index, _consume_osc(s, index)
            if index + 1 < len(s) and s[index + 1] == "P":
                return index, _consume_dcs(s, index)
            end = _dfa_end(s, index + 1)
            if end is not None:
                return index, end
        elif ch == "\x9b":
            end = _dfa_end(s, index + 1)
            if end is not None:
                return index, end
        index += 1
    return None


class AnsiCodeIterator:
    """遍历字符串中的 ANSI 片段与普通文本。"""

    def __init__(self, text: str) -> None:
        self._s = text
        self._matches: list[tuple[int, int]] = []
        cursor = 0
        while True:
            found = _find_ansi(self._s, cursor)
            if found is None:
                break
            self._matches.append(found)
            cursor = found[1]
        self._index = 0
        self._last = 0
        self._cur = 0
        self._pending: tuple[str, bool] | None = None

    def __iter__(self) -> "AnsiCodeIterator":
        return self

    def __next__(self) -> tuple[str, bool]:
        if self._pending is not None:
            item, flag = self._pending
            self._pending = None
            self._cur += len(item)
            return item, flag
        if self._index < len(self._matches):
            start, end = self._matches[self._index]
            self._index += 1
            text = self._s[self._last : start]
            self._last = end
            ansi = self._s[start:end]
            if not text:
                self._cur = end
                return ansi, True
            self._cur = start
            self._pending = (ansi, True)
            return text, False
        if self._last < len(self._s):
            rest = self._s[self._last :]
            self._last = len(self._s)
            self._cur = len(self._s)
            return rest, False
        raise StopIteration

    def current_slice(self) -> str:
        """当前片段之前的字符串。"""
        return self._s[: self._cur]

    def rest_slice(self) -> str:
        """从当前片段到末尾的字符串。"""
        return self._s[self._cur :]


class WithoutAnsi:
    """只输出非 ANSI 部分的包装。"""

    def __init__(self, text: str) -> None:
        self._text = text

    def __str__(self) -> str:
        return "".join(part for part, is_ansi in AnsiCodeIterator(self._text) if not is_ansi)

    def __format__(self, spec: str) -> str:
        return format(str(self), spec)


def strip_ansi_codes(text: str) -> str:
    """移除字符串中的 ANSI 序列。"""
    return str(WithoutAnsi(text))
