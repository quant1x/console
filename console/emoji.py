# -*- coding: UTF-8 -*-
# Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
# SPDX-License-Identifier: MIT

"""按平台选择 emoji 或回退文本，语义对齐 console-rs `Emoji`。"""

from __future__ import annotations

import os
import sys

__all__ = ["Emoji", "wants_emoji"]


def wants_emoji() -> bool:
    """当前环境是否适合输出 emoji。"""
    if sys.platform == "darwin":
        return True
    if sys.platform.startswith("win"):
        return "WT_SESSION" in os.environ
    return os.environ.get("LANG", "").upper().endswith("UTF-8")


class Emoji:
    """带回退文本的 emoji。"""

    def __init__(self, emoji: str, fallback: str) -> None:
        self.emoji = emoji
        self.fallback = fallback

    def __str__(self) -> str:
        return self.emoji if wants_emoji() else self.fallback

    def __format__(self, spec: str) -> str:
        return format(str(self), spec)
