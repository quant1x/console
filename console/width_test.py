# -*- coding: UTF-8 -*-
# Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
# SPDX-License-Identifier: MIT

"""宽度计算的用例：字符宽度、ANSI 分段、测宽、切片、补白与截断。"""

import unittest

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


if __name__ == "__main__":
    unittest.main()
