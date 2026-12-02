# -*- coding: UTF-8 -*-
# Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
# SPDX-License-Identifier: MIT

"""包版本回退用例。"""

import sys
import types
import unittest
from importlib.metadata import PackageNotFoundError
from unittest.mock import patch

import console as console_pkg


class VersionTest(unittest.TestCase):
    def test_generated_version(self) -> None:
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
