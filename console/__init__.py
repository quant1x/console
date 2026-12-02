# -*- coding: UTF-8 -*-
# Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
# SPDX-License-Identifier: MIT

"""Quant1X 终端基础能力，API 对齐 console-rs/console 0.16.6。

Python 是 C++ / Go / Zig 的语义锚点；Rust 侧直接复用 console-rs。
"""

from importlib.metadata import PackageNotFoundError
from importlib.metadata import version as _package_version

from .ansi import AnsiCodeIterator, WithoutAnsi, strip_ansi_codes
from .emoji import Emoji, wants_emoji
from .key import Key, KeyKind
from .style import (
    Attribute,
    Color,
    Color256,
    Style,
    StyledObject,
    TrueColor,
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
from .term import Term, TermFamily, TermFeatures, TermTarget, is_dumb, user_attended, user_attended_stderr
from .width import Alignment, measure_text_width, pad_str, pad_str_with, truncate_str

__all__ = [
    "Alignment",
    "AnsiCodeIterator",
    "Attribute",
    "Color",
    "Color256",
    "Emoji",
    "Key",
    "KeyKind",
    "Style",
    "StyledObject",
    "Term",
    "TermFamily",
    "TermFeatures",
    "TermTarget",
    "TrueColor",
    "WithoutAnsi",
    "colors_enabled",
    "colors_enabled_stderr",
    "measure_text_width",
    "pad_str",
    "pad_str_with",
    "is_dumb",
    "set_colors_enabled",
    "set_colors_enabled_stderr",
    "set_true_colors_enabled",
    "set_true_colors_enabled_stderr",
    "strip_ansi_codes",
    "style",
    "true_colors_enabled",
    "true_colors_enabled_stderr",
    "truncate_str",
    "user_attended",
    "user_attended_stderr",
    "wants_emoji",
]


def _get_version() -> str:
    """取包版本。

    :return: 优先读 setuptools_scm 生成的 `_version.py`，其次读包元数据，都没有时 `0.0.0`
    """
    try:
        from ._version import version as generated_version

        return generated_version
    except ImportError:
        pass
    try:
        return _package_version("quant1x-console")
    except PackageNotFoundError:
        return "0.0.0"


__version__ = _get_version()
