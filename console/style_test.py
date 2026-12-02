# -*- coding: UTF-8 -*-
# Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
# SPDX-License-Identifier: MIT

"""颜色开关、Style 与 StyledObject 用例。"""

import importlib
import os
import unittest
from unittest.mock import patch

from console import (
    Attribute,
    Color,
    Style,
    StyledObject,
    colors_enabled,
    colors_enabled_stderr,
    set_colors_enabled,
    set_colors_enabled_stderr,
    set_true_colors_enabled,
    set_true_colors_enabled_stderr,
    style,
    true_colors_enabled,
    true_colors_enabled_stderr,
)

style_mod = importlib.import_module("console.style")

_RESET = "\x1b[0m"


class _Stream:
    def __init__(self, tty: bool) -> None:
        self._tty = tty

    def isatty(self) -> bool:
        return self._tty


def _clear_cache() -> None:
    style_mod._stdout_colors = None
    style_mod._stderr_colors = None
    style_mod._stdout_true_colors = None
    style_mod._stderr_true_colors = None


class ColorsEnabledTest(unittest.TestCase):
    def setUp(self) -> None:
        _clear_cache()

    def tearDown(self) -> None:
        _clear_cache()

    def test_stdout_defaults(self) -> None:
        with patch.object(style_mod.sys, "stdout", _Stream(True)), patch.dict(os.environ, {}, clear=True):
            self.assertTrue(colors_enabled())
        _clear_cache()
        with (
            patch.object(style_mod.sys, "stdout", _Stream(True)),
            patch.dict(os.environ, {"CLICOLOR": "0"}, clear=True),
        ):
            self.assertFalse(colors_enabled())
        _clear_cache()
        with (
            patch.object(style_mod.sys, "stdout", _Stream(False)),
            patch.dict(os.environ, {"CLICOLOR_FORCE": "1"}, clear=True),
        ):
            self.assertTrue(colors_enabled())
        _clear_cache()
        with patch.object(style_mod.sys, "stdout", _Stream(True)), patch.dict(os.environ, {"NO_COLOR": ""}, clear=True):
            self.assertFalse(colors_enabled())
        _clear_cache()
        with patch.object(style_mod.sys, "stdout", _Stream(True)), patch.dict(os.environ, {"TERM": "dumb"}, clear=True):
            self.assertFalse(colors_enabled())
        _clear_cache()
        with patch.object(style_mod.sys, "stdout", _Stream(False)), patch.dict(os.environ, {}, clear=True):
            self.assertFalse(colors_enabled())

    def test_stderr_default(self) -> None:
        with patch.object(style_mod.sys, "stderr", _Stream(True)), patch.dict(os.environ, {}, clear=True):
            self.assertTrue(colors_enabled_stderr())

    def test_true_colors(self) -> None:
        for value in ("truecolor", "24bit"):
            _clear_cache()
            with (
                patch.object(style_mod.sys, "stdout", _Stream(True)),
                patch.dict(os.environ, {"COLORTERM": value}, clear=True),
            ):
                self.assertTrue(true_colors_enabled())
        _clear_cache()
        with (
            patch.object(style_mod.sys, "stdout", _Stream(True)),
            patch.dict(os.environ, {"COLORTERM": "kitty"}, clear=True),
        ):
            self.assertFalse(true_colors_enabled())
        _clear_cache()
        with (
            patch.object(style_mod.sys, "stderr", _Stream(True)),
            patch.dict(os.environ, {"COLORTERM": "truecolor"}, clear=True),
        ):
            self.assertTrue(true_colors_enabled_stderr())

    def test_setters_and_cache(self) -> None:
        set_colors_enabled(True)
        self.assertTrue(colors_enabled())
        set_colors_enabled(False)
        self.assertFalse(colors_enabled())
        set_colors_enabled_stderr(True)
        self.assertTrue(colors_enabled_stderr())
        set_true_colors_enabled(True)
        self.assertTrue(true_colors_enabled())
        set_true_colors_enabled_stderr(True)
        self.assertTrue(true_colors_enabled_stderr())

    def test_true_color_requires_color_terminal(self) -> None:
        _clear_cache()
        with (
            patch.object(style_mod.sys, "stdout", _Stream(False)),
            patch.dict(os.environ, {"COLORTERM": "truecolor"}, clear=True),
        ):
            self.assertFalse(true_colors_enabled())

    def test_all_named_builders(self) -> None:
        foreground = [
            ("black", 30),
            ("red", 31),
            ("green", 32),
            ("yellow", 33),
            ("blue", 34),
            ("magenta", 35),
            ("cyan", 36),
            ("white", 37),
        ]
        for name, code in foreground:
            rendered = str(getattr(Style(), name)().apply_to("x").force_styling(True))
            self.assertEqual(rendered, f"[{code}mx" + _RESET)
        background = [
            ("on_black", 40),
            ("on_red", 41),
            ("on_green", 42),
            ("on_yellow", 43),
            ("on_blue", 44),
            ("on_magenta", 45),
            ("on_cyan", 46),
            ("on_white", 47),
        ]
        for name, code in background:
            rendered = str(getattr(Style(), name)().apply_to("x").force_styling(True))
            self.assertEqual(rendered, f"[{code}mx" + _RESET)

    def test_non_tty_stream(self) -> None:
        self.assertFalse(style_mod._is_terminal(object()))
        broken = _Stream(True)
        broken.isatty = lambda: (_ for _ in ()).throw(OSError("x"))
        self.assertFalse(style_mod._is_terminal(broken))


class StyleRenderTest(unittest.TestCase):
    def setUp(self) -> None:
        set_colors_enabled(True)
        set_colors_enabled_stderr(True)

    def test_force_and_none(self) -> None:
        self.assertEqual(Style().red().apply_to("x").force_styling(True).__str__(), "\x1b[31mx" + _RESET)
        self.assertEqual(str(Style().red().apply_to("x").force_styling(False)), "x")
        self.assertEqual(str(Style().apply_to("x").force_styling(True)), "x")

    def test_disabled_globals(self) -> None:
        set_colors_enabled(False)
        self.assertEqual(str(Style().red().apply_to("x")), "x")
        set_colors_enabled_stderr(False)
        self.assertEqual(str(Style().red().for_stderr().apply_to("x")), "x")
        set_colors_enabled_stderr(True)
        self.assertEqual(str(Style().red().for_stderr().apply_to("x")), "\x1b[31mx" + _RESET)

    def test_foreground_variants(self) -> None:
        self.assertEqual(str(Style().red().apply_to("x")), "\x1b[31mx" + _RESET)
        self.assertEqual(str(Style().bright().red().apply_to("x")), "\x1b[38;5;9mx" + _RESET)
        self.assertEqual(str(Style().color256(42).apply_to("x")), "\x1b[38;5;42mx" + _RESET)
        self.assertEqual(str(Style().true_color(1, 2, 3).apply_to("x")), "\x1b[38;2;1;2;3mx" + _RESET)
        self.assertEqual(str(Style().fg(Color.RED).apply_to("x")), "\x1b[31mx" + _RESET)

    def test_background_variants(self) -> None:
        self.assertEqual(str(Style().on_blue().apply_to("x")), "\x1b[44mx" + _RESET)
        self.assertEqual(str(Style().on_bright().on_green().apply_to("x")), "\x1b[48;5;10mx" + _RESET)
        self.assertEqual(str(Style().on_color256(17).apply_to("x")), "\x1b[48;5;17mx" + _RESET)
        self.assertEqual(str(Style().on_true_color(1, 2, 3).apply_to("x")), "\x1b[48;2;1;2;3mx" + _RESET)
        self.assertEqual(str(Style().bg(Color.BLUE).apply_to("x")), "\x1b[44mx" + _RESET)

    def test_attributes(self) -> None:
        self.assertEqual(str(Style().bold().apply_to("x")), "\x1b[1mx" + _RESET)
        self.assertEqual(str(Style().attr(Attribute.BOLD).apply_to("x")), "\x1b[1mx" + _RESET)
        text = (
            Style()
            .bold()
            .dim()
            .italic()
            .underlined()
            .blink()
            .blink_fast()
            .reverse()
            .hidden()
            .strikethrough()
            .apply_to("x")
        )
        self.assertEqual(str(text), "\x1b[1m\x1b[2m\x1b[3m\x1b[4m\x1b[5m\x1b[6m\x1b[7m\x1b[8m\x1b[9mx" + _RESET)

    def test_for_stdout_and_stderr_proxies(self) -> None:
        styled = Style().red().for_stderr().apply_to("x").force_styling(True)
        self.assertEqual(str(styled), "\x1b[31mx" + _RESET)
        self.assertEqual(str(styled.for_stderr()), "\x1b[31mx" + _RESET)
        self.assertEqual(
            str(Style().red().for_stderr().for_stdout().apply_to("x").force_styling(True)), "\x1b[31mx" + _RESET
        )

    def test_format_and_repr(self) -> None:
        styled = StyledObject(Style().red(), "x").force_styling(True)
        self.assertEqual(f"{styled}", "\x1b[31mx" + _RESET)
        self.assertEqual(repr(styled), "\x1b[31mx" + _RESET)
        self.assertEqual(str(style("x").force_styling(False)), "x")

    def test_chained_builders(self) -> None:
        self.assertEqual(str(style("x").cyan().force_styling(True)), "\x1b[36mx" + _RESET)
        expected = str(Style().red().on_blue().bold().apply_to("x").force_styling(True))
        self.assertEqual(str(style("x").red().on_blue().bold().force_styling(True)), expected)

    def test_all_builder_proxies(self) -> None:
        obj = style("x").force_styling(True)
        for name in (
            "black",
            "red",
            "green",
            "yellow",
            "blue",
            "magenta",
            "cyan",
            "white",
            "bright",
            "on_black",
            "on_red",
            "on_green",
            "on_yellow",
            "on_blue",
            "on_magenta",
            "on_cyan",
            "on_white",
            "on_bright",
            "bold",
            "dim",
            "italic",
            "underlined",
            "blink",
            "blink_fast",
            "reverse",
            "hidden",
            "strikethrough",
            "for_stdout",
        ):
            self.assertIs(getattr(obj, name)(), obj)
        self.assertIs(obj.fg(Color.RED), obj)
        self.assertIs(obj.bg(Color.BLUE), obj)
        self.assertIs(obj.attr(Attribute.BOLD), obj)
        self.assertIs(obj.color256(1), obj)
        self.assertIs(obj.true_color(1, 2, 3), obj)
        self.assertIs(obj.on_color256(1), obj)
        self.assertIs(obj.on_true_color(1, 2, 3), obj)


class FromDottedTest(unittest.TestCase):
    def test_named_and_attrs(self) -> None:
        self.assertEqual(
            str(Style.from_dotted_str("red.on_blue.bold").apply_to("x").force_styling(True)),
            "\x1b[31m\x1b[44m\x1b[1mx" + _RESET,
        )

    def test_true_color_and_index(self) -> None:
        self.assertEqual(
            str(Style.from_dotted_str("#ff0000").apply_to("x").force_styling(True)), "\x1b[38;2;255;0;0mx" + _RESET
        )
        self.assertEqual(
            str(Style.from_dotted_str("on_#112233").apply_to("x").force_styling(True)), "\x1b[48;2;17;34;51mx" + _RESET
        )
        self.assertEqual(
            str(Style.from_dotted_str("42.on_17").apply_to("x").force_styling(True)),
            "\x1b[38;5;42m\x1b[48;5;17mx" + _RESET,
        )

    def test_invalid_parts_are_ignored(self) -> None:
        for spec in ("#zzzzzz", "on_#zzzzzz", "#12345", "on_#123", "on_x", "x"):
            self.assertEqual(str(Style.from_dotted_str(spec).apply_to("x").force_styling(True)), "x")

    def test_bright_and_on_bright(self) -> None:
        self.assertEqual(
            str(Style.from_dotted_str("bright.red").apply_to("x").force_styling(True)), "\x1b[38;5;9mx" + _RESET
        )
        self.assertEqual(
            str(Style.from_dotted_str("on_bright.on_green").apply_to("x").force_styling(True)),
            "\x1b[48;5;10mx" + _RESET,
        )


if __name__ == "__main__":
    unittest.main()
