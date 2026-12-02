# -*- coding: UTF-8 -*-
# Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
# SPDX-License-Identifier: MIT

"""ANSI 迭代、剥离与状态机用例。"""

import unittest

from console import AnsiCodeIterator, WithoutAnsi, strip_ansi_codes
from console.ansi import (
    _S1,
    _S2,
    _S3,
    _S4,
    _S5,
    _S6,
    _S7,
    _S8,
    _S9,
    _S10,
    _S11,
    _TRAP,
    _consume_dcs,
    _consume_osc,
    _dfa_end,
    _find_ansi,
    _transition,
)


class StripTest(unittest.TestCase):
    def test_plain(self) -> None:
        self.assertEqual(strip_ansi_codes("abc"), "abc")
        self.assertEqual(strip_ansi_codes(""), "")

    def test_sgr(self) -> None:
        self.assertEqual(strip_ansi_codes("\x1b[31m中文\x1b[0m"), "中文")

    def test_osc_and_dcs(self) -> None:
        self.assertEqual(strip_ansi_codes("\x1b]0;title\x07text"), "text")
        self.assertEqual(strip_ansi_codes("\x1b]0;title\x1b\\text"), "text")
        self.assertEqual(strip_ansi_codes("\x1bP1;2qpayload\x1b\\text"), "text")
        self.assertEqual(strip_ansi_codes("\x1bP1;2qpayload\x9ctext"), "text")
        self.assertEqual(strip_ansi_codes("\x1bPpayload"), "")
        self.assertEqual(strip_ansi_codes("\x1b]0;t\x1bXtext"), "")
        self.assertEqual(strip_ansi_codes("\x1bPpayload\x1b"), "")

    def test_c1_and_malformed(self) -> None:
        self.assertEqual(strip_ansi_codes("\x9b31mred"), "red")
        self.assertEqual(strip_ansi_codes("\x1b[31mabc"), "abc")
        self.assertEqual(strip_ansi_codes("\x1b[3"), "")
        self.assertEqual(strip_ansi_codes("a\x1b[31"), "a")

    def test_without_ansi_format(self) -> None:
        wrapper = WithoutAnsi("\x1b[31mred\x1b[0m")
        self.assertEqual(str(wrapper), "red")
        self.assertEqual(f"{wrapper:>5}", "  red")


class IteratorTest(unittest.TestCase):
    def test_segments(self) -> None:
        iterator = AnsiCodeIterator("a\x1b[31mb\x1b[0mc")
        self.assertEqual(
            list(iterator), [("a", False), ("\x1b[31m", True), ("b", False), ("\x1b[0m", True), ("c", False)]
        )

    def test_empty_and_ansi_only(self) -> None:
        self.assertEqual(list(AnsiCodeIterator("")), [])
        self.assertEqual(list(AnsiCodeIterator("\x1b[31m")), [("\x1b[31m", True)])

    def test_current_and_rest(self) -> None:
        iterator = AnsiCodeIterator("ab\x1b[31mcd")
        self.assertEqual(iterator.current_slice(), "")
        self.assertEqual(next(iterator), ("ab", False))
        self.assertEqual(iterator.current_slice(), "ab")
        self.assertEqual(iterator.rest_slice(), "\x1b[31mcd")
        self.assertEqual(next(iterator), ("\x1b[31m", True))
        self.assertEqual(next(iterator), ("cd", False))
        self.assertEqual(iterator.current_slice(), "ab\x1b[31mcd")
        self.assertEqual(iterator.rest_slice(), "")
        with self.assertRaises(StopIteration):
            next(iterator)

    def test_trailing_text_without_ansi(self) -> None:
        iterator = AnsiCodeIterator("\x1b[31mab")
        self.assertEqual(next(iterator), ("\x1b[31m", True))
        self.assertEqual(next(iterator), ("ab", False))


class TransitionTest(unittest.TestCase):
    def test_escape_and_digits(self) -> None:
        self.assertEqual(_transition(0, "\x1b"), _S1)
        self.assertEqual(_transition(_S1, "\x1b"), _TRAP)
        self.assertEqual(_transition(_S1, "0"), _S5)
        self.assertEqual(_transition(_S2, "0"), _S3)
        self.assertEqual(_transition(_S1, "9"), _S5)
        self.assertEqual(_transition(_S2, "9"), _S5)
        self.assertEqual(_transition(_S5, "0"), _S6)
        self.assertEqual(_transition(_S6, "0"), _S7)
        self.assertEqual(_transition(_S7, "0"), _S8)
        self.assertEqual(_transition(_S8, "0"), _S9)
        self.assertEqual(_transition(_S10, "0"), _S5)
        self.assertEqual(_transition(_S3, "0"), _TRAP)
        self.assertEqual(_transition(_S5, "9"), _S6)
        self.assertEqual(_transition(_S6, "9"), _S7)
        self.assertEqual(_transition(_S7, "9"), _S8)
        self.assertEqual(_transition(_S8, "9"), _S9)
        self.assertEqual(_transition(_S10, "9"), _S5)
        self.assertEqual(_transition(_S3, "9"), _TRAP)

    def test_punctuation(self) -> None:
        for ch in "()":
            self.assertEqual(_transition(_S1, ch), _S2)
            self.assertEqual(_transition(_S2, ch), _S4)
            self.assertEqual(_transition(_S4, ch), _S4)
            self.assertEqual(_transition(_S3, ch), _TRAP)
        for ch in ";:":
            self.assertEqual(_transition(_S1, ch), _S4)
            self.assertEqual(_transition(_S5, ch), _S10)
            self.assertEqual(_transition(_S3, ch), _TRAP)
        for ch in "[#?":
            self.assertEqual(_transition(_S1, ch), _S4)
            self.assertEqual(_transition(_S5, ch), _TRAP)
        for state in (_S1, _S2, _S4, _S5, _S6, _S7, _S8, _S10):
            self.assertEqual(_transition(state, "A"), _S11)
        self.assertEqual(_transition(_S3, "A"), _TRAP)
        self.assertEqual(_transition(_S1, " "), _TRAP)

    def test_final_char_ranges(self) -> None:
        self.assertEqual(_transition(_S1, "@"), _S11)
        self.assertEqual(_transition(_S1, "Z"), _S11)
        self.assertEqual(_transition(_S1, "`"), _S11)
        self.assertEqual(_transition(_S1, "~"), _S11)
        self.assertEqual(_transition(_S1, "="), _S11)


class FindTest(unittest.TestCase):
    def test_dfa_end_without_filter(self) -> None:
        self.assertEqual(_dfa_end("31m", 0), 3)
        self.assertIsNone(_dfa_end(" !", 0))

    def test_consume_prefix_guards(self) -> None:
        self.assertEqual(_consume_osc("]x", 0), 1)
        self.assertEqual(_consume_dcs("Px", 0), 1)
        self.assertEqual(_consume_dcs("\x1bP\x1b", 0), 3)
        self.assertEqual(_consume_dcs("\x1bPx\x1bY", 0), 5)

    def test_find_malformed(self) -> None:
        self.assertIsNone(_find_ansi("abc", 0))
        self.assertEqual(_find_ansi("\x1b", 0), None)
        self.assertEqual(_find_ansi("\x9b", 0), None)


if __name__ == "__main__":
    unittest.main()
