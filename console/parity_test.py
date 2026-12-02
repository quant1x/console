# -*- coding: UTF-8 -*-
# Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
# SPDX-License-Identifier: MIT

"""对拍：按 console-rs 生成的 tests/parity_cases.tsv 校验 Python spec。"""

import io
import unittest
from pathlib import Path

from console import (
    Alignment,
    Style,
    measure_text_width,
    pad_str,
    strip_ansi_codes,
    truncate_str,
)
from console.key import read_key

_CASES = Path(__file__).resolve().parents[1] / "tests" / "parity_cases_console_rs.tsv"
_KEYS = Path(__file__).resolve().parents[1] / "tests" / "parity_keys_python.tsv"
_ALIGN = {"l": Alignment.LEFT, "c": Alignment.CENTER, "r": Alignment.RIGHT}


def _decode(field: str) -> str:
    return bytes.fromhex(field).decode("utf-8") if field else ""


def _run(op: str, text: str, a: str, b: str, c: str) -> str:
    if op == "measure":
        return str(measure_text_width(text))
    if op == "strip":
        return strip_ansi_codes(text)
    if op == "truncate":
        return truncate_str(text, int(a), _decode(b))
    if op == "pad":
        tail = None if c == "-" else _decode(c)
        return pad_str(text, int(a), _ALIGN[b], tail)
    if op == "style":
        return str(Style.from_dotted_str(_decode(a)).apply_to(text).force_styling(True))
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

    def test_key_cases(self) -> None:
        count = 0
        for line_no, line in enumerate(_KEYS.read_text(encoding="utf-8").splitlines(), start=1):
            if not line or line.startswith("#"):
                continue
            raw, expected = line.split("\t")
            key = read_key(io.StringIO(bytes.fromhex(raw).decode("utf-8")))
            self.assertEqual(key.kind.value, expected, f"第 {line_no} 行")
            count += 1
        self.assertGreater(count, 0)


if __name__ == "__main__":
    unittest.main()
