# -*- coding: UTF-8 -*-
# Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
# SPDX-License-Identifier: MIT

"""列宽、截断与补白用例。"""

import unittest

from console import Alignment, measure_text_width, pad_str, pad_str_with, truncate_str
from console.width import _char_width, _cut_index, _str_width


class CharWidthTest(unittest.TestCase):
    def test_widths(self) -> None:
        self.assertEqual(_char_width(""), 0)
        self.assertEqual(_char_width("\x00"), 0)
        self.assertEqual(_char_width("\x1b"), 0)
        self.assertEqual(_char_width("\u0301"), 0)
        self.assertEqual(_char_width("\u200b"), 0)
        self.assertEqual(_char_width("中"), 2)
        self.assertEqual(_char_width("，"), 2)
        self.assertEqual(_char_width("😀"), 2)
        self.assertEqual(_char_width("a"), 1)
        self.assertEqual(_char_width("±"), 1)

    def test_string_width_handles_zwj(self) -> None:
        self.assertEqual(_str_width("👨\u200d👩\u200d👧"), 2)
        self.assertEqual(_str_width("a中"), 3)


class MeasureTest(unittest.TestCase):
    def test_ascii_fast_path(self) -> None:
        self.assertEqual(measure_text_width("abc"), 3)
        self.assertEqual(measure_text_width(""), 0)

    def test_unicode_and_ansi(self) -> None:
        self.assertEqual(measure_text_width("中文"), 4)
        self.assertEqual(measure_text_width("\x1b[31m中文\x1b[0m"), 4)
        self.assertEqual(measure_text_width("\x1b]0;t\x07text"), 4)


class TruncateTest(unittest.TestCase):
    def test_short_text(self) -> None:
        self.assertEqual(truncate_str("abc", 5, "…"), "abc")

    def test_plain_and_tail(self) -> None:
        self.assertEqual(truncate_str("abcdef", 4, "…"), "abc…")
        self.assertEqual(truncate_str("abcdef", 4, ""), "abcd")

    def test_cjk_and_cluster(self) -> None:
        self.assertEqual(truncate_str("中文标题", 5, "…"), "中文…")
        self.assertEqual(truncate_str("e\u0301x", 1, ""), "e\u0301")
        self.assertEqual(truncate_str("👨\u200d👩\u200d👧x", 2, ""), "👨\u200d👩\u200d👧")

    def test_ansi_preserved(self) -> None:
        result = truncate_str("\x1b[31mabcdef\x1b[0m", 4, "…")
        self.assertEqual(result, "\x1b[31mabc…\x1b[0m")

    def test_ansi_with_trailing_text(self) -> None:
        self.assertEqual(truncate_str("[31mabcdef[0mghij", 4, "…"), "[31mabc…[0m")
        self.assertEqual(truncate_str("ab[31mcdef[0m", 4, ""), "ab[31mcd[0m")

    def test_tail_wider_than_width(self) -> None:
        self.assertEqual(truncate_str("abcdef", 0, "…"), "…")


class PadTest(unittest.TestCase):
    def test_alignment(self) -> None:
        self.assertEqual(pad_str("abc", 5, Alignment.LEFT), "abc  ")
        self.assertEqual(pad_str("abc", 5, Alignment.RIGHT), "  abc")
        self.assertEqual(pad_str("abc", 5, Alignment.CENTER), " abc ")

    def test_no_truncate_returns_input(self) -> None:
        self.assertEqual(pad_str("abcdef", 3, Alignment.LEFT), "abcdef")

    def test_truncate_marker(self) -> None:
        self.assertEqual(pad_str("abcdef", 4, Alignment.LEFT, "…"), "abc…")

    def test_custom_pad_character(self) -> None:
        self.assertEqual(pad_str_with("abc", 5, Alignment.LEFT, None, "."), "abc..")
        self.assertEqual(pad_str_with("abc", 5, Alignment.LEFT, None, "中"), "abc中")


class CutIndexTest(unittest.TestCase):
    def test_budget_boundaries(self) -> None:
        self.assertEqual(_cut_index("abcdef", 3), 3)
        self.assertEqual(_cut_index("abcdef", 10), 6)
        self.assertEqual(_cut_index("中", 1), 0)


if __name__ == "__main__":
    unittest.main()
