# -*- coding: UTF-8 -*-
# Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
# SPDX-License-Identifier: MIT

"""Quant1X 终端基础能力。

当前收敛两块能力：

- `console.width`：字符宽度、ANSI 安全的测宽/切片/补白/截断
- `console.color`：着色开关与色深探测、样式说明符渲染

Python 是语义锚点；表格、进度条等上层能力在各自仓库实现，复用本包。
"""

from importlib.metadata import PackageNotFoundError
from importlib.metadata import version as _package_version

from .color import (
    ColorChoice,
    ColorMode,
    Style,
    apply_ansi_style,
    color_supported,
    detect_color_mode,
    is_tty,
)
from .width import (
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

__all__ = [
    "DEFAULT_WIDTH",
    "ColorChoice",
    "ColorMode",
    "Style",
    "Width",
    "ansi_segments",
    "ansi_slice",
    "apply_ansi_style",
    "char_width",
    "color_supported",
    "detect_color_mode",
    "is_tty",
    "measure_text_width",
    "pad_and_truncate",
    "str_width",
    "truncate",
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
