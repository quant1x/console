# -*- coding: UTF-8 -*-
# Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
# SPDX-License-Identifier: MIT

"""终端颜色能力与样式渲染。

分两层：

- **能力探测**：依 `--color` 取值、目标流是否为终端、`NO_COLOR` / `CLICOLOR` /
  `FORCE_COLOR` / `TERM` / `COLORTERM` 判定是否着色以及色深（16 色 / 256 色 /
  真彩色）。
- **样式渲染**：解析点分样式说明符（`green.bold`、`#ff0000`、`on_blue`、`42`），
  按目标色深输出 SGR 序列；低色深下把 RGB/256 归到最接近的可表示颜色。

样式说明符与 mpb 一致，便于进度条等上层直接迁移。
"""

from __future__ import annotations

import os
import string
import sys
from collections.abc import Mapping
from dataclasses import dataclass
from enum import Enum, IntEnum
from typing import Any

__all__ = [
    "ColorChoice",
    "ColorMode",
    "Style",
    "apply_ansi_style",
    "color_supported",
    "detect_color_mode",
    "is_tty",
]


class ColorChoice(str, Enum):
    """着色开关，取值与命令行 `--color` 一致。"""

    AUTO = "auto"
    ALWAYS = "always"
    NEVER = "never"


class ColorMode(IntEnum):
    """终端可表示的色深。"""

    NONE = 0
    ANSI16 = 1
    ANSI256 = 2
    TRUECOLOR = 3


def is_tty(stream: Any = None) -> bool:
    """判断目标流是否为终端。

    :param stream: 输出流；`None` 表示 `sys.stdout`
    :return: 是终端为 `True`；流不支持 `isatty` 时为 `False`
    """
    if stream is None:
        stream = sys.stdout
    try:
        return bool(stream.isatty())
    except (AttributeError, ValueError, OSError):
        return False


def _is_forced(env: Mapping[str, str]) -> bool:
    for key in ("CLICOLOR_FORCE", "FORCE_COLOR"):
        value = env.get(key)
        if value is not None and value not in ("", "0"):
            return True
    return False


def _detect_depth(env: Mapping[str, str]) -> ColorMode | None:
    if (env.get("COLORTERM") or "").lower() in ("truecolor", "24bit"):
        return ColorMode.TRUECOLOR
    if "256color" in (env.get("TERM") or "").lower():
        return ColorMode.ANSI256
    return None


def detect_color_mode(
    stream: Any = None,
    choice: ColorChoice = ColorChoice.AUTO,
    env: Mapping[str, str] | None = None,
) -> ColorMode:
    """判定目标流应使用的色深。

    判定顺序：

    1. `choice=never` → `NONE`。
    2. `choice=auto` 时，`CLICOLOR_FORCE` / `FORCE_COLOR`（非空且非 `0`）可越过
       后续所有关闭条件；否则 `NO_COLOR` 非空、`CLICOLOR=0`、`TERM=dumb`、目标流
       不是终端，任一条命中即 `NONE`。
    3. 色深依次看 `COLORTERM`（真彩色）、`TERM` 含 `256color`；无信号时
       `always` 按 256 色、`auto` 按 16 色。

    :param stream: 目标输出流；`None` 表示 `sys.stdout`
    :param choice: 着色开关
    :param env: 环境变量表；`None` 表示 `os.environ`
    :return: 目标色深
    """
    choice = ColorChoice(choice)
    if choice is ColorChoice.NEVER:
        return ColorMode.NONE

    env = os.environ if env is None else env
    if choice is ColorChoice.AUTO and not _is_forced(env):
        if env.get("NO_COLOR"):
            return ColorMode.NONE
        if env.get("CLICOLOR") == "0":
            return ColorMode.NONE
        if (env.get("TERM") or "").lower() == "dumb":
            return ColorMode.NONE
        if not is_tty(stream):
            return ColorMode.NONE

    depth = _detect_depth(env)
    if depth is not None:
        return depth
    return ColorMode.ANSI256 if choice is ColorChoice.ALWAYS else ColorMode.ANSI16


def color_supported(stream: Any = None, env: Mapping[str, str] | None = None) -> bool:
    """判断目标流是否应输出颜色。

    :param stream: 目标输出流；`None` 表示 `sys.stdout`
    :param env: 环境变量表；`None` 表示 `os.environ`
    :return: 色深不是 `NONE` 时为 `True`
    """
    return detect_color_mode(stream, env=env) is not ColorMode.NONE


# ---------------------------------------------------------------------------
# 色深降级：RGB → 256 → 16
# ---------------------------------------------------------------------------

_XTERM16 = (
    (0, 0, 0),
    (128, 0, 0),
    (0, 128, 0),
    (128, 128, 0),
    (0, 0, 128),
    (128, 0, 128),
    (0, 128, 128),
    (192, 192, 192),
    (128, 128, 128),
    (255, 0, 0),
    (0, 255, 0),
    (255, 255, 0),
    (0, 0, 255),
    (255, 0, 255),
    (0, 255, 255),
    (255, 255, 255),
)

_CUBE = (0, 95, 135, 175, 215, 255)


def _rgb_to_256(r: int, g: int, b: int) -> int:
    """把 RGB 归到 xterm-256 调色板下标。"""
    if r == g == b:
        if r < 8:
            return 16
        if r > 248:
            return 231
        return 232 + round((r - 8) / 247 * 24)

    def level(v: int) -> int:
        if v < 48:
            return 0
        if v < 114:
            return 1
        return (v - 35) // 40

    return 16 + 36 * level(r) + 6 * level(g) + level(b)


def _256_to_rgb(n: int) -> tuple[int, int, int]:
    """把 xterm-256 下标还原成 RGB。"""
    if n < 16:
        return _XTERM16[n]
    if n < 232:
        n -= 16
        return (_CUBE[n // 36], _CUBE[(n % 36) // 6], _CUBE[n % 6])
    gray = 8 + (n - 232) * 10
    return (gray, gray, gray)


def _nearest_16(rgb: tuple[int, int, int]) -> int:
    """在 16 色表里找欧氏距离最近的颜色下标。"""
    r, g, b = rgb
    best = 0
    best_distance = None
    for index, (pr, pg, pb) in enumerate(_XTERM16):
        distance = (r - pr) ** 2 + (g - pg) ** 2 + (b - pb) ** 2
        if best_distance is None or distance < best_distance:
            best = index
            best_distance = distance
    return best


def _sgr_16(index: int, foreground: bool) -> str:
    """16 色下标转 SGR 参数：0-7 用 30/40 段，8-15 用亮色 90/100 段。"""
    if foreground:
        return str(90 + index - 8) if index >= 8 else str(30 + index)
    return str(100 + index - 8) if index >= 8 else str(40 + index)


# ---------------------------------------------------------------------------
# 样式说明符
# ---------------------------------------------------------------------------

_ATTR_NAMES = {
    "bold": 1 << 0,
    "dim": 1 << 1,
    "italic": 1 << 2,
    "underlined": 1 << 3,
    "blink": 1 << 4,
    "blink_fast": 1 << 5,
    "reverse": 1 << 6,
    "hidden": 1 << 7,
    "strikethrough": 1 << 8,
}

_FG_NAMES = {
    "black": 0,
    "red": 1,
    "green": 2,
    "yellow": 3,
    "blue": 4,
    "magenta": 5,
    "cyan": 6,
    "white": 7,
}


@dataclass
class _Spec:
    fg: int = 0
    fg_set: bool = False
    fg_256: int = -1
    fg_rgb: tuple[int, int, int] = (0, 0, 0)
    fg_is_rgb: bool = False
    fg_bright: bool = False
    bg: int = 0
    bg_set: bool = False
    bg_256: int = -1
    bg_rgb: tuple[int, int, int] = (0, 0, 0)
    bg_is_rgb: bool = False
    bg_bright: bool = False
    attr_bits: int = 0


def _parse_hex(value: str) -> int | None:
    if len(value) != 2 or any(c not in string.hexdigits for c in value):
        return None
    return int(value, 16)


def _parse_dotted_style(spec: str) -> _Spec:
    style = _Spec()
    for part in spec.split("."):
        if part in _FG_NAMES:
            style.fg = _FG_NAMES[part]
            style.fg_set = True
        elif part == "bright":
            style.fg_bright = True
        elif part.startswith("on_") and part[3:] in _FG_NAMES:
            style.bg = _FG_NAMES[part[3:]]
            style.bg_set = True
        elif part == "on_bright":
            style.bg_bright = True
        elif part in _ATTR_NAMES:
            style.attr_bits |= _ATTR_NAMES[part]
        elif part.startswith("on_#") and len(part) == 10:
            red, green, blue = _parse_hex(part[4:6]), _parse_hex(part[6:8]), _parse_hex(part[8:10])
            if red is not None and green is not None and blue is not None:
                style.bg_rgb = (red, green, blue)
                style.bg_is_rgb = True
        elif part.startswith("#") and len(part) == 7:
            red, green, blue = _parse_hex(part[1:3]), _parse_hex(part[3:5]), _parse_hex(part[5:7])
            if red is not None and green is not None and blue is not None:
                style.fg_rgb = (red, green, blue)
                style.fg_is_rgb = True
        elif part.startswith("on_"):
            try:
                value = int(part[3:])
            except ValueError:
                continue
            if 0 <= value <= 255:
                style.bg_256 = value
        else:
            try:
                value = int(part)
            except ValueError:
                continue
            if 0 <= value <= 255:
                style.fg_256 = value
    return style


def _fg_param(style: _Spec, mode: ColorMode) -> str | None:
    if style.fg_is_rgb:
        red, green, blue = style.fg_rgb
        if mode is ColorMode.TRUECOLOR:
            return f"38;2;{red};{green};{blue}"
        if mode is ColorMode.ANSI256:
            return f"38;5;{_rgb_to_256(red, green, blue)}"
        return _sgr_16(_nearest_16((red, green, blue)), True)
    if style.fg_256 >= 0:
        if mode in (ColorMode.TRUECOLOR, ColorMode.ANSI256):
            return f"38;5;{style.fg_256}"
        return _sgr_16(_256_to_16(style.fg_256), True)
    if style.fg_set:
        if style.fg_bright:
            if mode in (ColorMode.TRUECOLOR, ColorMode.ANSI256):
                return f"38;5;{style.fg + 8}"
            return _sgr_16(style.fg + 8, True)
        if mode in (ColorMode.TRUECOLOR, ColorMode.ANSI256):
            return str(30 + style.fg)
        return _sgr_16(style.fg, True)
    return None


def _bg_param(style: _Spec, mode: ColorMode) -> str | None:
    if style.bg_is_rgb:
        red, green, blue = style.bg_rgb
        if mode is ColorMode.TRUECOLOR:
            return f"48;2;{red};{green};{blue}"
        if mode is ColorMode.ANSI256:
            return f"48;5;{_rgb_to_256(red, green, blue)}"
        return _sgr_16(_nearest_16((red, green, blue)), False)
    if style.bg_256 >= 0:
        if mode in (ColorMode.TRUECOLOR, ColorMode.ANSI256):
            return f"48;5;{style.bg_256}"
        return _sgr_16(_256_to_16(style.bg_256), False)
    if style.bg_set:
        if style.bg_bright:
            if mode in (ColorMode.TRUECOLOR, ColorMode.ANSI256):
                return f"48;5;{style.bg + 8}"
            return _sgr_16(style.bg + 8, False)
        if mode in (ColorMode.TRUECOLOR, ColorMode.ANSI256):
            return str(40 + style.bg)
        return _sgr_16(style.bg, False)
    return None


def _256_to_16(index: int) -> int:
    return _nearest_16(_256_to_rgb(index))


class Style:
    """样式说明符。

    说明符由点分隔，支持前景色名、`bright`、`on_<颜色>`、`on_bright`、属性名、
    256 色下标、`#rrggbb` 与 `on_#rrggbb`；无法识别的片段忽略。空说明符不改变
    文本。

    :param spec: 样式说明符，例如 `green.bold`、`#ff8800.on_blue`
    """

    def __init__(self, spec: str = "") -> None:
        self.spec = spec or ""
        self._parsed = _parse_dotted_style(self.spec)

    def render(self, text: str, mode: ColorMode = ColorMode.TRUECOLOR) -> str:
        """给文本套上样式。

        :param text: 待着色文本
        :param mode: 目标色深；`NONE` 原样返回
        :return: 带 SGR 序列的文本；无样式或空文本时原样返回
        """
        if not text or not self.spec:
            return text
        mode = ColorMode(mode)
        if mode is ColorMode.NONE:
            return text

        params: list[str] = []
        fg = _fg_param(self._parsed, mode)
        if fg is not None:
            params.append(fg)
        bg = _bg_param(self._parsed, mode)
        if bg is not None:
            params.append(bg)
        for bit in range(9):
            if self._parsed.attr_bits & (1 << bit):
                params.append(str(bit + 1))

        if not params:
            return text
        return "".join(f"\x1b[{param}m" for param in params) + text + "\x1b[0m"


def apply_ansi_style(text: str, spec: str, mode: ColorMode = ColorMode.TRUECOLOR) -> str:
    """按样式说明符给文本着色。

    :param text: 待着色文本
    :param spec: 样式说明符
    :param mode: 目标色深
    :return: 着色后的文本
    """
    return Style(spec).render(text, mode)
