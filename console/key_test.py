# -*- coding: UTF-8 -*-
# Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
# SPDX-License-Identifier: MIT

"""按键与基础输入用例。"""

import io
import unittest
from unittest.mock import patch

import console.key as key_mod
from console import Key, KeyKind, Term


class KeyTest(unittest.TestCase):
    def test_read_char(self) -> None:
        self.assertEqual(key_mod.read_char(io.StringIO("a")), "a")
        with self.assertRaises(EOFError):
            key_mod.read_char(io.StringIO(""))

    def test_read_key(self) -> None:
        cases = {
            "\r": KeyKind.ENTER,
            "\n": KeyKind.ENTER,
            "\x1b": KeyKind.ESCAPE,
            "\x7f": KeyKind.BACKSPACE,
            "\b": KeyKind.BACKSPACE,
            "\t": KeyKind.TAB,
            "\x03": KeyKind.CTRL_C,
            "\x01": KeyKind.UNKNOWN,
        }
        for raw, kind in cases.items():
            self.assertIs(key_mod.read_key(io.StringIO(raw)).kind, kind)
        printable = key_mod.read_key(io.StringIO("A"))
        self.assertIs(printable.kind, KeyKind.CHAR)
        self.assertEqual(printable.char, "A")

    def test_escape_sequences(self) -> None:
        cases = {
            "[A": KeyKind.ARROW_UP,
            "[B": KeyKind.ARROW_DOWN,
            "[C": KeyKind.ARROW_RIGHT,
            "[D": KeyKind.ARROW_LEFT,
            "[H": KeyKind.HOME,
            "[F": KeyKind.END,
            "[Z": KeyKind.BACK_TAB,
            "[3~": KeyKind.DEL,
            "[5~": KeyKind.PAGE_UP,
            "[6~": KeyKind.PAGE_DOWN,
            "[2~": KeyKind.INSERT,
            "[1~": KeyKind.HOME,
            "[4~": KeyKind.END,
            "OA": KeyKind.ARROW_UP,
            "[99~": KeyKind.UNKNOWN,
            "[!": KeyKind.UNKNOWN,
            "X": KeyKind.UNKNOWN,
        }
        for raw, kind in cases.items():
            self.assertIs(key_mod.read_key(io.StringIO(raw)).kind, kind)
        self.assertIs(key_mod.read_key(io.StringIO("[")).kind, KeyKind.UNKNOWN)
        self.assertIs(key_mod.read_key(io.StringIO("O")).kind, KeyKind.UNKNOWN)

    def test_read_line(self) -> None:
        self.assertEqual(key_mod.read_line(io.StringIO("abc\nrest")), "abc")
        self.assertEqual(key_mod.read_line(io.StringIO("abc\r")), "abc")
        self.assertEqual(key_mod.read_line(io.StringIO("abc")), "abc")

    def test_secure_line(self) -> None:
        with patch.object(key_mod.getpass, "getpass", return_value="secret"):
            self.assertEqual(key_mod.read_secure_line(), "secret")
            self.assertEqual(key_mod.read_secure_line("> "), "secret")


class TtyStream(io.StringIO):
    """isatty 为真的输出流，用于构造终端态 Term。"""

    def isatty(self) -> bool:
        return True


class TermInputTest(unittest.TestCase):
    def test_reader_methods(self) -> None:
        term = Term(TtyStream(), reader=io.StringIO("a\r\nb\n"))
        self.assertEqual(term.read_char(), "a")
        self.assertIs(term.read_line(), "")
        term = Term(TtyStream(), reader=io.StringIO("\x1b"))
        self.assertEqual(term.read_key(), Key(KeyKind.ESCAPE))
        term = Term(TtyStream(), reader=io.StringIO("line\n"))
        self.assertEqual(term.read_line(), "line")
        with patch.object(key_mod.getpass, "getpass", return_value="x"):
            self.assertEqual(term.read_secure_line(), "x")
            self.assertEqual(Term(TtyStream()).read_secure_line(), "x")

    def test_read_char_skips_other_keys(self) -> None:
        term = Term(TtyStream(), reader=io.StringIO("\x1b[A\r"))
        self.assertEqual(term.read_char(), "\n")

    def test_read_key_raw(self) -> None:
        term = Term(TtyStream(), reader=io.StringIO("A"))
        self.assertEqual(term.read_key_raw(), Key(KeyKind.CHAR, "A"))
        plain = Term(io.StringIO(), reader=io.StringIO("A"))
        self.assertIs(plain.read_key_raw().kind, KeyKind.UNKNOWN)

    def test_non_terminal_input(self) -> None:
        term = Term(io.StringIO(), reader=io.StringIO("a"))
        with self.assertRaises(OSError):
            term.read_char()
        self.assertIs(term.read_key().kind, KeyKind.UNKNOWN)
        self.assertEqual(term.read_line(), "")
        self.assertEqual(term.read_secure_line(), "")

    def test_missing_reader(self) -> None:
        term = Term(TtyStream())
        for method in (term.read_char, term.read_key, term.read_line):
            with self.assertRaises(OSError):
                method()


if __name__ == "__main__":
    unittest.main()
