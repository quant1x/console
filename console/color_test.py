# -*- coding: UTF-8 -*-
# Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
# SPDX-License-Identifier: MIT

"""颜色能力与样式渲染的用例。"""

import unittest

from console.color import (
    ColorChoice,
    ColorMode,
    Style,
    apply_ansi_style,
    color_supported,
    detect_color_mode,
    is_tty,
)

_TTY = ColorChoice.AUTO


class _Stream:
    """只实现 `isatty` 的假输出流。"""

    def __init__(self, tty: bool) -> None:
        self._tty = tty

    def isatty(self) -> bool:
        return self._tty


class StyleRenderTest(unittest.TestCase):
    def test_empty_spec_and_text(self) -> None:
        self.assertEqual(Style().render("x"), "x")
        self.assertEqual(Style("red").render(""), "")

    def test_named_color_and_attribute(self) -> None:
        self.assertEqual(Style("red").render("x"), "\x1b[31mx\x1b[0m")
        self.assertEqual(Style("green.bold").render("x"), "\x1b[32m\x1b[1mx\x1b[0m")

    def test_background_and_bright(self) -> None:
        self.assertEqual(Style("on_blue").render("x"), "\x1b[44mx\x1b[0m")
        self.assertEqual(Style("bright.red").render("x"), "\x1b[38;5;9mx\x1b[0m")
        self.assertEqual(Style("on_bright.on_green").render("x"), "\x1b[48;5;10mx\x1b[0m")

    def test_256_and_rgb(self) -> None:
        self.assertEqual(Style("42").render("x"), "\x1b[38;5;42mx\x1b[0m")
        self.assertEqual(Style("#ff0000").render("x"), "\x1b[38;2;255;0;0mx\x1b[0m")
        self.assertEqual(Style("on_#112233").render("x"), "\x1b[48;2;17;34;51mx\x1b[0m")

    def test_none_mode_strips_colors(self) -> None:
        self.assertEqual(Style("red.bold").render("x", ColorMode.NONE), "x")

    def test_unknown_parts_are_ignored(self) -> None:
        self.assertEqual(Style("nope").render("x"), "x")
        self.assertEqual(Style("red.nope").render("x"), "\x1b[31mx\x1b[0m")

    def test_ansi16_downgrade(self) -> None:
        self.assertEqual(Style("red").render("x", ColorMode.ANSI16), "\x1b[31mx\x1b[0m")
        self.assertEqual(Style("bright.red").render("x", ColorMode.ANSI16), "\x1b[91mx\x1b[0m")
        self.assertEqual(Style("#ff0000").render("x", ColorMode.ANSI16), "\x1b[91mx\x1b[0m")
        self.assertEqual(Style("#000000").render("x", ColorMode.ANSI16), "\x1b[30mx\x1b[0m")
        self.assertEqual(Style("#ffffff").render("x", ColorMode.ANSI16), "\x1b[97mx\x1b[0m")
        self.assertEqual(Style("on_#ffffff").render("x", ColorMode.ANSI16), "\x1b[107mx\x1b[0m")

    def test_ansi256_rgb_mapping(self) -> None:
        self.assertEqual(Style("#ff0000").render("x", ColorMode.ANSI256), "\x1b[38;5;196mx\x1b[0m")
        self.assertEqual(Style("#808080").render("x", ColorMode.ANSI256), "\x1b[38;5;244mx\x1b[0m")

    def test_apply_ansi_style_keeps_compatible_signature(self) -> None:
        self.assertEqual(apply_ansi_style("x", "red"), "\x1b[31mx\x1b[0m")
        self.assertEqual(apply_ansi_style("x", "red", ColorMode.NONE), "x")


class DetectColorModeTest(unittest.TestCase):
    def test_never_wins(self) -> None:
        env = {"COLORTERM": "truecolor"}
        self.assertIs(detect_color_mode(_Stream(True), ColorChoice.NEVER, env), ColorMode.NONE)

    def test_always_defaults_to_256(self) -> None:
        self.assertIs(detect_color_mode(_Stream(False), ColorChoice.ALWAYS, {}), ColorMode.ANSI256)

    def test_always_honors_depth_env(self) -> None:
        self.assertIs(
            detect_color_mode(_Stream(False), ColorChoice.ALWAYS, {"COLORTERM": "truecolor"}),
            ColorMode.TRUECOLOR,
        )
        self.assertIs(
            detect_color_mode(_Stream(False), ColorChoice.ALWAYS, {"TERM": "xterm-256color"}),
            ColorMode.ANSI256,
        )

    def test_auto_requires_tty(self) -> None:
        self.assertIs(detect_color_mode(_Stream(False), _TTY, {}), ColorMode.NONE)
        self.assertIs(detect_color_mode(_Stream(True), _TTY, {}), ColorMode.ANSI16)
        self.assertIs(detect_color_mode(object(), _TTY, {}), ColorMode.NONE)

    def test_auto_honors_depth_env(self) -> None:
        self.assertIs(
            detect_color_mode(_Stream(True), _TTY, {"COLORTERM": "24bit"}),
            ColorMode.TRUECOLOR,
        )
        self.assertIs(
            detect_color_mode(_Stream(True), _TTY, {"TERM": "screen-256color"}),
            ColorMode.ANSI256,
        )

    def test_no_color_disables(self) -> None:
        self.assertIs(detect_color_mode(_Stream(True), _TTY, {"NO_COLOR": "1"}), ColorMode.NONE)
        self.assertIs(detect_color_mode(_Stream(True), _TTY, {"NO_COLOR": ""}), ColorMode.ANSI16)

    def test_clicolor_zero_disables(self) -> None:
        self.assertIs(detect_color_mode(_Stream(True), _TTY, {"CLICOLOR": "0"}), ColorMode.NONE)
        self.assertIs(detect_color_mode(_Stream(True), _TTY, {"CLICOLOR": "1"}), ColorMode.ANSI16)

    def test_dumb_terminal_disables(self) -> None:
        self.assertIs(detect_color_mode(_Stream(True), _TTY, {"TERM": "dumb"}), ColorMode.NONE)

    def test_force_overrides_tty_and_no_color(self) -> None:
        self.assertIs(
            detect_color_mode(_Stream(False), _TTY, {"FORCE_COLOR": "1"}),
            ColorMode.ANSI16,
        )
        self.assertIs(
            detect_color_mode(_Stream(False), _TTY, {"CLICOLOR_FORCE": "1"}),
            ColorMode.ANSI16,
        )
        self.assertIs(
            detect_color_mode(_Stream(False), _TTY, {"FORCE_COLOR": "1", "NO_COLOR": "1"}),
            ColorMode.ANSI16,
        )
        self.assertIs(
            detect_color_mode(_Stream(False), _TTY, {"FORCE_COLOR": "0"}),
            ColorMode.NONE,
        )

    def test_color_supported(self) -> None:
        self.assertTrue(color_supported(_Stream(True), {}))
        self.assertFalse(color_supported(_Stream(False), {}))

    def test_is_tty(self) -> None:
        self.assertTrue(is_tty(_Stream(True)))
        self.assertFalse(is_tty(object()))


if __name__ == "__main__":
    unittest.main()
