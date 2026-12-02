# -*- coding: UTF-8 -*-
# Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
# SPDX-License-Identifier: MIT

"""颜色能力与样式渲染的用例。"""

import sys
import types
import unittest
from importlib.metadata import PackageNotFoundError
from unittest.mock import patch

import console as console_pkg
from console.color import (
    ColorChoice,
    ColorMode,
    Style,
    _256_to_16,
    _256_to_rgb,
    _is_forced,
    _nearest_16,
    _parse_hex,
    _rgb_to_256,
    _sgr_16,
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
        self.assertIsInstance(is_tty(), bool)

    def test_choice_accepts_strings(self) -> None:
        self.assertIs(detect_color_mode(_Stream(True), "auto", {}), ColorMode.ANSI16)
        self.assertIs(detect_color_mode(_Stream(True), "never", {}), ColorMode.NONE)

    def test_colorterm_without_depth_signal(self) -> None:
        self.assertIs(
            detect_color_mode(_Stream(True), _TTY, {"COLORTERM": "kitty", "TERM": "xterm"}),
            ColorMode.ANSI16,
        )

    def test_env_defaults_to_process_environment(self) -> None:
        self.assertIsInstance(detect_color_mode(_Stream(False)), ColorMode)


class ForceTest(unittest.TestCase):
    def test_force_flags(self) -> None:
        self.assertFalse(_is_forced({}))
        self.assertFalse(_is_forced({"CLICOLOR_FORCE": ""}))
        self.assertFalse(_is_forced({"FORCE_COLOR": "0"}))
        self.assertTrue(_is_forced({"FORCE_COLOR": "1"}))
        self.assertTrue(_is_forced({"CLICOLOR_FORCE": "1"}))


class PaletteTest(unittest.TestCase):
    def test_rgb_to_256_grayscale(self) -> None:
        self.assertEqual(_rgb_to_256(0, 0, 0), 16)
        self.assertEqual(_rgb_to_256(255, 255, 255), 231)
        self.assertEqual(_rgb_to_256(100, 100, 100), 241)

    def test_rgb_to_256_cube(self) -> None:
        self.assertEqual(_rgb_to_256(95, 0, 0), 52)
        self.assertEqual(_rgb_to_256(0, 95, 0), 22)
        self.assertEqual(_rgb_to_256(0, 0, 95), 17)
        self.assertEqual(_rgb_to_256(0, 0, 200), 20)
        self.assertEqual(_rgb_to_256(47, 0, 0), 16)
        self.assertEqual(_rgb_to_256(114, 0, 0), 52)

    def test_256_to_rgb(self) -> None:
        self.assertEqual(_256_to_rgb(1), (128, 0, 0))
        self.assertEqual(_256_to_rgb(21), (0, 0, 255))
        self.assertEqual(_256_to_rgb(231), (255, 255, 255))
        self.assertEqual(_256_to_rgb(232), (8, 8, 8))
        self.assertEqual(_256_to_rgb(255), (238, 238, 238))

    def test_nearest_16_and_sgr(self) -> None:
        self.assertEqual(_nearest_16((255, 0, 0)), 9)
        self.assertEqual(_nearest_16((0, 0, 0)), 0)
        self.assertEqual(_nearest_16((255, 255, 255)), 15)
        self.assertEqual(_256_to_16(196), 9)
        self.assertEqual(_sgr_16(1, True), "31")
        self.assertEqual(_sgr_16(9, True), "91")
        self.assertEqual(_sgr_16(1, False), "41")
        self.assertEqual(_sgr_16(9, False), "101")

    def test_parse_hex(self) -> None:
        self.assertEqual(_parse_hex("ff"), 255)
        self.assertIsNone(_parse_hex("f"))
        self.assertIsNone(_parse_hex("zz"))


class StyleEdgeTest(unittest.TestCase):
    def test_256_colors_across_depths(self) -> None:
        self.assertEqual(Style("42").render("x", ColorMode.TRUECOLOR), "\x1b[38;5;42mx\x1b[0m")
        self.assertEqual(Style("42").render("x", ColorMode.ANSI256), "\x1b[38;5;42mx\x1b[0m")
        self.assertTrue(Style("42").render("x", ColorMode.ANSI16).startswith("\x1b[3"))

        self.assertEqual(Style("on_17").render("x", ColorMode.TRUECOLOR), "\x1b[48;5;17mx\x1b[0m")
        self.assertEqual(Style("on_17").render("x", ColorMode.ANSI256), "\x1b[48;5;17mx\x1b[0m")
        self.assertTrue(Style("on_17").render("x", ColorMode.ANSI16).startswith("\x1b[4"))

    def test_named_background_across_depths(self) -> None:
        self.assertEqual(Style("on_red").render("x", ColorMode.TRUECOLOR), "\x1b[41mx\x1b[0m")
        self.assertEqual(Style("on_red").render("x", ColorMode.ANSI16), "\x1b[41mx\x1b[0m")
        self.assertEqual(Style("on_bright.on_green").render("x", ColorMode.ANSI16), "\x1b[102mx\x1b[0m")
        self.assertEqual(Style("on_bright.on_green").render("x", ColorMode.TRUECOLOR), "\x1b[48;5;10mx\x1b[0m")

    def test_rgb_background_across_depths(self) -> None:
        self.assertEqual(Style("on_#112233").render("x", ColorMode.ANSI256), "\x1b[48;5;17mx\x1b[0m")
        self.assertEqual(Style("on_#112233").render("x", ColorMode.ANSI16), "\x1b[40mx\x1b[0m")

    def test_attribute_only_style(self) -> None:
        self.assertEqual(Style("bold").render("x"), "\x1b[1mx\x1b[0m")

    def test_invalid_parts_are_dropped(self) -> None:
        for spec in ("on_300", "300", "on_x", "x", "#12345", "on_#11223", "#gggggg", "on_#gggggg"):
            self.assertEqual(Style(spec).render("x"), "x", spec)


class VersionTest(unittest.TestCase):
    def test_generated_version_wins(self) -> None:
        fake = types.ModuleType("console._version")
        fake.version = "9.9.9"
        with patch.dict(sys.modules, {"console._version": fake}):
            self.assertEqual(console_pkg._get_version(), "9.9.9")

    def test_metadata_and_fallback(self) -> None:
        with patch.dict(sys.modules, {"console._version": None}):
            with patch.object(console_pkg, "_package_version", return_value="1.2.3"):
                self.assertEqual(console_pkg._get_version(), "1.2.3")
            with patch.object(console_pkg, "_package_version", side_effect=PackageNotFoundError):
                self.assertEqual(console_pkg._get_version(), "0.0.0")


if __name__ == "__main__":
    unittest.main()
