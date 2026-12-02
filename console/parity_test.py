# -*- coding: UTF-8 -*-
# Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
# SPDX-License-Identifier: MIT

"""对拍用例：按 tests/parity_cases.tsv 校验 Python 实现。

语料由 Python spec 生成并提交；Rust 侧 tests/parity.rs 读同一份文件，
两边输出必须逐字一致。
"""

import unittest
from pathlib import Path

from console import Style, measure_text_width, pad_and_truncate, truncate
from console.color import ColorMode

_CASES = Path(__file__).resolve().parents[1] / "tests" / "parity_cases.tsv"
_MODES = {
    "none": ColorMode.NONE,
    "16": ColorMode.ANSI16,
    "256": ColorMode.ANSI256,
    "true": ColorMode.TRUECOLOR,
}


def _decode(field: str) -> str:
    return bytes.fromhex(field).decode("utf-8") if field else ""


def _run(op: str, text: str, a: str, b: str, c: str) -> str:
    if op == "measure":
        return str(measure_text_width(text))
    if op == "truncate":
        return truncate(text, int(a), _decode(b))
    if op == "pad":
        return pad_and_truncate(text, int(a), b, c == "1")
    if op == "style":
        return Style(_decode(a)).render(text, _MODES[b])
    raise AssertionError(f"未知 op: {op}")


class ParityTest(unittest.TestCase):
    def test_golden_cases(self) -> None:
        count = 0
        for line_no, line in enumerate(_CASES.read_text(encoding="utf-8").splitlines(), start=1):
            if not line or line.startswith("#"):
                continue
            op, raw, a, b, c, expected = line.split("\t")
            self.assertEqual(_run(op, _decode(raw), a, b, c), _decode(expected), f"第 {line_no} 行")
            count += 1
        self.assertGreater(count, 0)


if __name__ == "__main__":
    unittest.main()
