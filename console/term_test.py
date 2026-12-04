# -*- coding: UTF-8 -*-
# Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
# SPDX-License-Identifier: MIT

"""终端抽象用例。"""

import io
import os
import unittest
from unittest.mock import patch

import console.term as term_mod
from console import Style, Term, TermFamily, TermTarget, is_dumb, user_attended, user_attended_stderr


class FakeStream(io.StringIO):
    def __init__(self, tty: bool = False, fd: int | None = 1) -> None:
        super().__init__()
        self._tty = tty
        self._fd = fd
        self.data = ""
        self.flushed = 0

    def isatty(self) -> bool:
        return self._tty

    def fileno(self) -> int:
        if self._fd is None:
            raise OSError("no fd")
        return self._fd

    def write(self, text: str) -> int:
        self.data += text
        return len(text)

    def flush(self) -> None:
        self.flushed += 1


class TerminalProbeTest(unittest.TestCase):
    def test_non_tty_objects(self) -> None:
        self.assertFalse(term_mod._is_a_terminal(object()))
        broken = FakeStream(tty=True)
        broken.isatty = lambda: (_ for _ in ()).throw(OSError("x"))
        self.assertFalse(term_mod._is_a_terminal(broken))


class TermWriteTest(unittest.TestCase):
    def test_write_and_line(self) -> None:
        stream = FakeStream()
        term = Term(stream)
        term.write_str("a")
        term.write_line("b")
        self.assertEqual(stream.data, "ab\n")
        term.flush()
        self.assertEqual(stream.flushed, 1)

    def test_buffered(self) -> None:
        stream = FakeStream()
        term = Term(stream, buffered=True)
        term.write_str("a")
        term.write_line("b")
        self.assertEqual(stream.data, "")
        term.flush()
        self.assertEqual(stream.data, "ab\n")
        term.flush()
        self.assertEqual(stream.flushed, 2)

    def test_target_style_and_pair(self) -> None:
        stream = FakeStream()
        style = Style().red()
        term = Term.read_write_pair(stream, stream, style)
        self.assertIs(term.target(), TermTarget.READ_WRITE_PAIR)
        self.assertIs(term.style(), style)
        self.assertIs(Term(stream).target(), TermTarget.STDOUT)

    def test_classmethods(self) -> None:
        stdout = FakeStream()
        stderr = FakeStream()
        with patch.object(term_mod.sys, "stdout", stdout), patch.object(term_mod.sys, "stderr", stderr):
            self.assertIs(Term.stdout().target(), TermTarget.STDOUT)
            self.assertIs(Term.stderr().target(), TermTarget.STDERR)
            self.assertIs(Term.buffered_stdout().target(), TermTarget.STDOUT)
            self.assertIs(Term.buffered_stderr().target(), TermTarget.STDERR)
            Term.buffered_stdout().write_str("x")
            self.assertEqual(stdout.data, "")
            self.assertTrue(user_attended() is False)
            self.assertTrue(user_attended_stderr() is False)


class TermSizeTest(unittest.TestCase):
    def test_size_checked(self) -> None:
        term = Term(FakeStream(fd=3))
        with patch.object(term_mod.os, "get_terminal_size", return_value=os.terminal_size((80, 24))):
            self.assertEqual(term.size_checked(), (24, 80))
            self.assertEqual(term.size(), (24, 80))

    def test_zero_or_missing(self) -> None:
        term = Term(FakeStream(fd=3))
        with patch.object(term_mod.os, "get_terminal_size", return_value=os.terminal_size((0, 0))):
            self.assertIsNone(term.size_checked())
            self.assertEqual(term.size(), (24, 80))
        with patch.object(term_mod.os, "get_terminal_size", side_effect=OSError("x")):
            self.assertIsNone(term.size_checked())
        self.assertIsNone(Term(FakeStream(fd=None)).size_checked())


class TermFeaturesTest(unittest.TestCase):
    def setUp(self) -> None:
        self._env = dict(os.environ)
        os.environ.pop("NO_COLOR", None)
        os.environ.pop("TERM", None)
        os.environ.pop("COLORTERM", None)

    def tearDown(self) -> None:
        os.environ.clear()
        os.environ.update(self._env)

    def test_attended(self) -> None:
        features = Term(FakeStream(tty=True)).features()
        self.assertTrue(features.is_attended())
        os.environ["TERM"] = "xterm"
        self.assertTrue(features.colors_supported())
        self.assertFalse(features.is_msys_tty())
        with patch.object(term_mod.os, "name", "posix"):
            self.assertIs(features.family(), TermFamily.UNIX_TERM)
        with patch.object(term_mod.os, "name", "nt"):
            self.assertIs(features.family(), TermFamily.WINDOWS_CONSOLE)

    def test_not_attended(self) -> None:
        features = Term(FakeStream(tty=False)).features()
        self.assertFalse(features.is_attended())
        self.assertFalse(features.colors_supported())
        self.assertFalse(features.true_colors_supported())
        self.assertFalse(features.wants_emoji())
        self.assertIs(features.family(), TermFamily.FILE)

    def test_colors_env(self) -> None:
        features = Term(FakeStream(tty=True)).features()
        os.environ["NO_COLOR"] = ""
        self.assertFalse(features.colors_supported())
        del os.environ["NO_COLOR"]
        os.environ["TERM"] = "dumb"
        self.assertFalse(features.colors_supported())
        os.environ["TERM"] = "xterm"
        os.environ["COLORTERM"] = "truecolor"
        self.assertTrue(features.true_colors_supported())
        os.environ["COLORTERM"] = "kitty"
        self.assertFalse(features.true_colors_supported())

    def test_wants_emoji(self) -> None:
        features = Term(FakeStream(tty=True)).features()
        with patch.object(term_mod, "wants_emoji", return_value=True):
            self.assertTrue(features.wants_emoji())
        with patch.object(term_mod, "wants_emoji", return_value=False):
            self.assertFalse(features.wants_emoji())

    def test_is_dumb(self) -> None:
        with patch.object(term_mod.os, "name", "posix"), patch.dict(os.environ, {}, clear=True):
            self.assertTrue(is_dumb())
        with patch.object(term_mod.os, "name", "nt"), patch.dict(os.environ, {}, clear=True):
            self.assertFalse(is_dumb())
        with patch.dict(os.environ, {"TERM": "dumb"}, clear=True):
            self.assertTrue(is_dumb())


class TermControlTest(unittest.TestCase):
    def setUp(self) -> None:
        self.stream = FakeStream()
        self.term = Term(self.stream)

    def test_cursor(self) -> None:
        term = self.term
        term.move_cursor_to(1, 2)
        term.move_cursor_up(2)
        term.move_cursor_down(3)
        term.move_cursor_left(4)
        term.move_cursor_right(5)
        term.move_cursor_up(0)
        term.move_cursor_down(0)
        term.move_cursor_left(0)
        term.move_cursor_right(0)
        self.assertEqual(
            self.stream.data,
            "\x1b[3;2H\x1b[2A\x1b[3B\x1b[4D\x1b[5C",
        )

    def test_clear(self) -> None:
        term = self.term
        term.clear_line()
        term.clear_last_lines(2)
        term.clear_last_lines(0)
        term.clear_screen()
        term.clear_to_end_of_screen()
        term.clear_chars(3)
        term.clear_chars(0)
        self.assertEqual(
            self.stream.data,
            "\r\x1b[2K\x1b[2A\r\x1b[2K\x1b[1B\r\x1b[2K\x1b[1B\x1b[2A\r\x1b[2J\r\x1b[H\r\x1b[0J\x1b[3D\x1b[0K",
        )

    def test_title_and_cursor_visibility(self) -> None:
        self.term.set_title("t")
        self.assertEqual(self.stream.data, "")
        self.term.show_cursor()
        self.term.hide_cursor()
        self.assertEqual(self.stream.data, "\x1b[?25h\x1b[?25l")

    def test_title_on_tty(self) -> None:
        stream = FakeStream(tty=True)
        term = Term(stream)
        term.set_title("t")
        self.assertEqual(stream.data, "\x1b]0;t\x07")


class TermLineEditTest(unittest.TestCase):
    def test_append_and_backspace(self) -> None:
        stream = FakeStream(tty=True)
        term = Term(stream, reader=io.StringIO("c\x7f\r"))
        self.assertEqual(term.read_line_initial_text("ab"), "")
        self.assertEqual(stream.data, "abc\x1b[1D\x1b[0K\nab")

    def test_wide_char_backspace(self) -> None:
        stream = FakeStream(tty=True)
        term = Term(stream, reader=io.StringIO("中\x7f\r"))
        self.assertEqual(term.read_line_initial_text(""), "")
        self.assertEqual(stream.data, "中\x1b[2D\x1b[0K\n")

    def test_return_typed_suffix(self) -> None:
        stream = FakeStream(tty=True)
        term = Term(stream, reader=io.StringIO("x\ry"))
        self.assertEqual(term.read_line_initial_text(""), "x")

    def test_prefix_backspace_is_ignored(self) -> None:
        stream = FakeStream(tty=True)
        term = Term(stream, reader=io.StringIO("\x7f\r"))
        self.assertEqual(term.read_line_initial_text("ab"), "")

    def test_other_keys_ignored(self) -> None:
        stream = FakeStream(tty=True)
        term = Term(stream, reader=io.StringIO("\x1b[A\r"))
        self.assertEqual(term.read_line_initial_text("q"), "")

    def test_not_a_terminal(self) -> None:
        stream = FakeStream()
        term = Term(stream, reader=io.StringIO("x\r"))
        self.assertEqual(term.read_line_initial_text("a"), "")
        self.assertEqual(stream.data, "")

    def test_eof_returns_typed_text(self) -> None:
        stream = FakeStream(tty=True)
        term = Term(stream, reader=io.StringIO("x"))
        self.assertEqual(term.read_line_initial_text("a"), "x")


if __name__ == "__main__":
    unittest.main()
