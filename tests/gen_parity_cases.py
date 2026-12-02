# -*- coding: UTF-8 -*-
# Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
# SPDX-License-Identifier: MIT

"""生成 Python 与 Rust 共用的对拍语料。

语料由 Python spec 产出，`console/parity_test.py` 与 `tests/parity.rs` 读同一份
文件校验；更新 Python 语义后重跑本脚本即可刷新 `tests/parity_cases.tsv`。
"""

from pathlib import Path

from console import Style, measure_text_width, pad_and_truncate, truncate
from console.color import ColorMode

MODES = {
    "none": ColorMode.NONE,
    "16": ColorMode.ANSI16,
    "256": ColorMode.ANSI256,
    "true": ColorMode.TRUECOLOR,
}

TEXTS = [
    "abc",
    "a b",
    "中文",
    "a中b",
    "😀",
    "e\u0301",
    "±",
    "１２３",
    "\x1b[31m中文\x1b[0m",
    "\x1b[38;5;196mred\x1b[0m",
    "很长的一段中文标题",
    "",
    "\x1b[31mabcdef",
]

STYLES = [
    "red",
    "green.bold",
    "bright.red.on_blue",
    "#ff0000",
    "42",
    "on_17",
    "on_bright.on_green",
    "on_#112233",
    "dim.underlined",
    "blink_fast.strikethrough",
    "nope",
]


def hexs(text: str) -> str:
    return text.encode("utf-8").hex()


def row(op: str, text: str, a: str = "-", b: str = "-", c: str = "-") -> str:
    if op == "measure":
        expected = str(measure_text_width(text))
    elif op == "truncate":
        expected = truncate(text, int(a), b)
    elif op == "pad":
        expected = pad_and_truncate(text, int(a), b, c == "1")
    elif op == "style":
        expected = Style(a).render(text, MODES[b])
    else:
        raise ValueError(op)

    if op == "truncate":
        a_field, b_field = a, hexs(b)
    elif op == "pad":
        a_field, b_field = a, b
    elif op == "style":
        a_field, b_field = hexs(a), b
    else:
        a_field = b_field = "-"
    return "\t".join((op, hexs(text), a_field, b_field, c, hexs(expected)))


def cases() -> list[str]:
    lines = ["# 对拍语料：input / a / b / c / expected 为 UTF-8 十六进制，a、b、c 的含义由 op 决定"]
    for text in TEXTS:
        lines.append(row("measure", text))
    for text in TEXTS:
        for width in (0, 1, 3, 5, 10):
            lines.append(row("truncate", text, str(width), "…", "-"))
        lines.append(row("truncate", text, "4", "", "-"))
        lines.append(row("truncate", text, "4", "\x1b[0m", "-"))
    for text in TEXTS:
        for width in (0, 3, 8):
            for align in ("<", "^", ">"):
                for flag in ("0", "1"):
                    lines.append(row("pad", text, str(width), align, flag))
    for text in ("涨幅x", "abc"):
        for spec in STYLES:
            for mode in MODES:
                lines.append(row("style", text, spec, mode, "-"))
    return lines


if __name__ == "__main__":
    target = Path(__file__).resolve().parent / "parity_cases.tsv"
    target.write_text("\n".join(cases()) + "\n", encoding="utf-8", newline="\n")
    print(f"写入 {target}")
