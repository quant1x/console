# -*- coding: UTF-8 -*-
# Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
# SPDX-License-Identifier: MIT

"""Emoji 选择逻辑用例。"""

import os
import sys
import unittest
from unittest.mock import patch

from console import Emoji, wants_emoji


class EmojiTest(unittest.TestCase):
    def test_macos(self) -> None:
        with patch.object(sys, "platform", "darwin"), patch.dict(os.environ, {}, clear=True):
            self.assertTrue(wants_emoji())
            self.assertEqual(str(Emoji("🚀", "->")), "🚀")

    def test_windows_terminal(self) -> None:
        with patch.object(sys, "platform", "win32"), patch.dict(os.environ, {"WT_SESSION": "1"}, clear=True):
            self.assertTrue(wants_emoji())
        with patch.object(sys, "platform", "win32"), patch.dict(os.environ, {}, clear=True):
            self.assertFalse(wants_emoji())
            self.assertEqual(str(Emoji("🚀", "->")), "->")

    def test_linux_lang(self) -> None:
        with patch.object(sys, "platform", "linux"), patch.dict(os.environ, {"LANG": "zh_CN.UTF-8"}, clear=True):
            self.assertTrue(wants_emoji())
        with patch.object(sys, "platform", "linux"), patch.dict(os.environ, {"LANG": "C"}, clear=True):
            self.assertFalse(wants_emoji())

    def test_format(self) -> None:
        with patch.object(sys, "platform", "linux"), patch.dict(os.environ, {"LANG": "C"}, clear=True):
            self.assertEqual(f"{Emoji('🚀', '->'):>3}", " ->")


if __name__ == "__main__":
    unittest.main()
