# -*- coding: UTF-8 -*-
# Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
# SPDX-License-Identifier: MIT

"""宽度计算的用例：字符宽度、ANSI 分段、测宽、切片、补白与截断。"""

import unittest

from console import width as width_mod
from console.width import (
    DEFAULT_WIDTH,
    Width,
    ansi_segments,
    ansi_slice,
    char_width,
    measure_text_width,
    pad_and_truncate,
    str_width,
    truncate,
)

_RED = "\x1b[31m"
_RESET = "\x1b[0m"


class CharWidthTest(unittest.TestCase):
    def tearDown(self) -> None:
        DEFAULT_WIDTH.set_default_cjk(False)

    def test_ascii_and_cjk(self) -> None:
        self.assertEqual(char_width("a"), 1)
        self.assertEqual(char_width("中"), 2)
        self.assertEqual(char_width("，"), 2)
        self.assertEqual(char_width("😀"), 2)

    def test_zero_width(self) -> None:
        self.assertEqual(char_width(""), 0)
        self.assertEqual(char_width("\x00"), 0)
        self.assertEqual(char_width("\x1b"), 0)
        self.assertEqual(char_width("\u0301"), 0)
        self.assertEqual(char_width("\u200b"), 0)

    def test_ambiguous_depends_on_cjk_switch(self) -> None:
        self.assertEqual(DEFAULT_WIDTH.char("±"), 1)
        DEFAULT_WIDTH.set_default_cjk(True)
        self.assertEqual(DEFAULT_WIDTH.char("±"), 2)
        DEFAULT_WIDTH.set_default_cjk(False)
        self.assertEqual(DEFAULT_WIDTH.char("±"), 1)

    def test_width_instance_shares_global_switch(self) -> None:
        other = Width()
        DEFAULT_WIDTH.set_default_cjk(True)
        self.assertEqual(other.char("○"), 2)
        self.assertEqual(other.str("○"), 2)

    def test_str_width_counts_each_char(self) -> None:
        self.assertEqual(str_width("a中b"), 4)
        self.assertEqual(str_width("e\u0301"), 1)


class AnsiSegmentsTest(unittest.TestCase):
    def test_plain_text_is_one_segment(self) -> None:
        self.assertEqual(ansi_segments("abc"), [("abc", False)])

    def test_color_sequences_are_split_out(self) -> None:
        self.assertEqual(
            ansi_segments(_RED + "abc" + _RESET),
            [(_RED, True), ("abc", False), (_RESET, True)],
        )

    def test_escape_without_parameters_stays_text(self) -> None:
        self.assertEqual(ansi_segments("\x1b"), [("\x1b", False)])

    def test_open_csi_prefix_is_ansi_segment(self) -> None:
        self.assertEqual(ansi_segments("\x1b[3"), [("\x1b[3", True)])

    def test_empty_string(self) -> None:
        self.assertEqual(ansi_segments(""), [])


class MeasureTextWidthTest(unittest.TestCase):
    def tearDown(self) -> None:
        DEFAULT_WIDTH.set_default_cjk(False)

    def test_skips_ansi(self) -> None:
        self.assertEqual(measure_text_width(_RED + "abc" + _RESET), 3)
        self.assertEqual(measure_text_width(_RED + "中文" + _RESET), 4)

    def test_empty(self) -> None:
        self.assertEqual(measure_text_width(""), 0)

    def test_cjk_switch_applies_to_ambiguous(self) -> None:
        self.assertEqual(measure_text_width("±"), 1)
        DEFAULT_WIDTH.set_default_cjk(True)
        self.assertEqual(measure_text_width("±"), 2)


class AnsiSliceTest(unittest.TestCase):
    def test_plain_slice(self) -> None:
        self.assertEqual(ansi_slice("abcdef", 1, 4), "bcd")

    def test_negative_start_and_empty_range(self) -> None:
        self.assertEqual(ansi_slice("abcdef", -3, 2), "ab")
        self.assertEqual(ansi_slice("abcdef", 3, 3), "")
        self.assertEqual(ansi_slice("abcdef", 4, 2), "")

    def test_keeps_ansi_inside_range(self) -> None:
        self.assertEqual(ansi_slice(_RED + "abc" + _RESET, 1, 3), _RED + "bc" + _RESET)

    def test_wide_char_is_not_split(self) -> None:
        self.assertEqual(ansi_slice("中文", 1, 3), "")
        self.assertEqual(ansi_slice("中文", 0, 2), "中")
        self.assertEqual(ansi_slice("中文", 2, 4), "文")


class PadAndTruncateTest(unittest.TestCase):
    def test_padding_by_alignment(self) -> None:
        self.assertEqual(pad_and_truncate("abc", 5, "<", True), "abc  ")
        self.assertEqual(pad_and_truncate("abc", 5, "^", True), " abc ")
        self.assertEqual(pad_and_truncate("abc", 5, ">", True), "  abc")

    def test_padding_counts_cjk_columns(self) -> None:
        self.assertEqual(pad_and_truncate("中文", 6, "<", True), "中文  ")

    def test_truncate_or_keep(self) -> None:
        self.assertEqual(pad_and_truncate("abcdef", 3, "<", True), "abc")
        self.assertEqual(pad_and_truncate("abcdef", 3, "<", False), "abcdef")

    def test_zero_width(self) -> None:
        self.assertEqual(pad_and_truncate("abc", 0, "<", True), "")


class TruncateTest(unittest.TestCase):
    def test_short_text_is_unchanged(self) -> None:
        self.assertEqual(truncate("abc", 5), "abc")

    def test_plain_text_gets_ellipsis(self) -> None:
        self.assertEqual(truncate("abcdef", 4), "abc…")

    def test_cjk_columns(self) -> None:
        self.assertEqual(truncate("中文标题", 5), "中文…")
        self.assertEqual(measure_text_width(truncate("中文标题", 5)), 5)

    def test_ellipsis_wider_than_target(self) -> None:
        self.assertEqual(truncate("abcdef", 1), "a")

    def test_zero_width(self) -> None:
        self.assertEqual(truncate("abcdef", 0), "")

    def test_ansi_text_gets_reset(self) -> None:
        out = truncate(_RED + "abcdef" + _RESET, 4)
        self.assertEqual(out, _RED + "abc…" + _RESET)
        self.assertEqual(measure_text_width(out), 4)

    def test_ellipsis_already_closes_sgr(self) -> None:
        self.assertEqual(truncate(_RED + "abcdef", 3, _RESET), _RED + "abc" + _RESET)


class WidthEntryTest(unittest.TestCase):
    def tearDown(self) -> None:
        DEFAULT_WIDTH.set_default_cjk(False)

    def test_instance_str_and_ansi_str(self) -> None:
        width = Width()
        self.assertEqual(width.str("a中"), 3)
        self.assertEqual(width.ansi_str(_RED + "a中" + _RESET), 3)


class PadEdgesTest(unittest.TestCase):
    def test_exact_width_is_returned_as_is(self) -> None:
        self.assertEqual(pad_and_truncate("abc", 3, "<", True), "abc")

    def test_center_and_right_truncation(self) -> None:
        self.assertEqual(pad_and_truncate("abcdef", 3, "^", True), "bcd")
        self.assertEqual(pad_and_truncate("abcdef", 3, ">", True), "def")


class TransitionTest(unittest.TestCase):
    """覆盖 ANSI 状态机的每条迁移，保证分段行为与 mpb 一致。"""

    START = width_mod._ANSI_START
    S1 = width_mod._ANSI_S1
    S2 = width_mod._ANSI_S2
    S3 = width_mod._ANSI_S3
    S4 = width_mod._ANSI_S4
    S5 = width_mod._ANSI_S5
    S6 = width_mod._ANSI_S6
    S7 = width_mod._ANSI_S7
    S8 = width_mod._ANSI_S8
    S9 = width_mod._ANSI_S9
    S10 = width_mod._ANSI_S10
    S11 = width_mod._ANSI_S11
    TRAP = width_mod._ANSI_TRAP

    def test_escape(self) -> None:
        for start in ("\x1b", "\x9b"):
            self.assertEqual(width_mod._transition(self.START, start), self.S1)
            self.assertEqual(width_mod._transition(self.S1, start), self.TRAP)

    def test_charset_prefix(self) -> None:
        for c in ("(", ")"):
            self.assertEqual(width_mod._transition(self.S1, c), self.S2)
            self.assertEqual(width_mod._transition(self.S2, c), self.S4)
            self.assertEqual(width_mod._transition(self.S4, c), self.S4)
            self.assertEqual(width_mod._transition(self.S3, c), self.TRAP)

    def test_semicolon(self) -> None:
        for state in (self.S1, self.S2, self.S4):
            self.assertEqual(width_mod._transition(state, ";"), self.S4)
        for state in (self.S5, self.S6, self.S7, self.S8, self.S10):
            self.assertEqual(width_mod._transition(state, ";"), self.S10)
        self.assertEqual(width_mod._transition(self.S3, ";"), self.TRAP)

    def test_csi_leads(self) -> None:
        for c in ("[", "#", "?"):
            self.assertEqual(width_mod._transition(self.S1, c), self.S4)
            self.assertEqual(width_mod._transition(self.S2, c), self.S4)
            self.assertEqual(width_mod._transition(self.S4, c), self.S4)
            self.assertEqual(width_mod._transition(self.S5, c), self.TRAP)

    def test_digit_0_2(self) -> None:
        for state in (self.S1, self.S4):
            self.assertEqual(width_mod._transition(state, "0"), self.S5)
        self.assertEqual(width_mod._transition(self.S2, "0"), self.S3)
        self.assertEqual(width_mod._transition(self.S5, "0"), self.S6)
        self.assertEqual(width_mod._transition(self.S6, "0"), self.S7)
        self.assertEqual(width_mod._transition(self.S7, "0"), self.S8)
        self.assertEqual(width_mod._transition(self.S8, "0"), self.S9)
        self.assertEqual(width_mod._transition(self.S10, "0"), self.S5)
        for state in (self.START, self.S3, self.S9, self.S11, self.TRAP):
            self.assertEqual(width_mod._transition(state, "0"), self.TRAP)

    def test_digit_3_9(self) -> None:
        for state in (self.S1, self.S2, self.S4, self.S10):
            self.assertEqual(width_mod._transition(state, "9"), self.S5)
        self.assertEqual(width_mod._transition(self.S5, "9"), self.S6)
        self.assertEqual(width_mod._transition(self.S6, "9"), self.S7)
        self.assertEqual(width_mod._transition(self.S7, "9"), self.S8)
        self.assertEqual(width_mod._transition(self.S8, "9"), self.S9)
        for state in (self.START, self.S3, self.S9, self.S11, self.TRAP):
            self.assertEqual(width_mod._transition(state, "9"), self.TRAP)

    def test_final_chars(self) -> None:
        for state in (self.S1, self.S2, self.S4, self.S5, self.S6, self.S7, self.S8, self.S10):
            self.assertEqual(width_mod._transition(state, "m"), self.S11)
        for state in (self.START, self.S3, self.S9, self.S11, self.TRAP):
            self.assertEqual(width_mod._transition(state, "m"), self.TRAP)

    def test_other_chars_fall_into_trap(self) -> None:
        self.assertEqual(width_mod._transition(self.S1, "x"), self.TRAP)
        self.assertEqual(width_mod._is_final_char("A"), True)
        self.assertEqual(width_mod._is_final_char("R"), True)
        self.assertEqual(width_mod._is_final_char("c"), True)
        self.assertEqual(width_mod._is_final_char("n"), True)
        self.assertEqual(width_mod._is_final_char("x"), False)


if __name__ == "__main__":
    unittest.main()
