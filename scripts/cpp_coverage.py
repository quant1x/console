#!/usr/bin/env python3
# -*- coding: UTF-8 -*-
# Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
# SPDX-License-Identifier: MIT
"""校验 C++ 源码级覆盖率是否达到 100%。

需要 clang 的 `-fprofile-instr-generate -fcoverage-mapping`（CMake `CONSOLE_COVERAGE=ON`）。
只统计库源文件，测试文件不参与；行/分支/函数/区域任一未全覆盖即以非零退出。

用法（仓库根执行）：
    LLVM_PROFILE_FILE=build-cpp/console_tests.profraw ./build-cpp/console_tests tests/parity_cases_console_rs.tsv
    python3 scripts/cpp_coverage.py build-cpp/console_tests build-cpp/console_tests.profraw build-cpp/console_tests.profdata
"""

import glob
import json
import os
import shutil
import subprocess
import sys

LIB_FILES = {"ansi.cpp", "color.cpp", "emoji.cpp", "key.cpp", "stream.cpp", "term.cpp", "width.cpp"}


def find_tool(name: str) -> str:
    """按 PATH、版本化路径顺序查找 llvm 工具。"""
    if os.environ.get(name.upper()):
        return os.environ[name.upper()]
    found = shutil.which(name)
    if found:
        return found
    candidates: list[str] = []
    for pattern in (f"/usr/bin/{name}-*", f"/usr/lib/llvm-*/bin/{name}"):
        candidates.extend(sorted(glob.glob(pattern)))
    if candidates:
        return candidates[-1]
    raise SystemExit(f"找不到 {name}")


def main() -> int:
    if len(sys.argv) < 3:
        raise SystemExit("用法: cpp_coverage.py <可执行文件> <profraw> [profdata]")
    binary = sys.argv[1]
    profraw = sys.argv[2]
    profdata = sys.argv[3] if len(sys.argv) > 3 else f"{profraw}data"

    subprocess.run([find_tool("llvm-profdata"), "merge", "-sparse", profraw, "-o", profdata], check=True)
    exported = subprocess.run(
        [find_tool("llvm-cov"), "export", binary, f"-instr-profile={profdata}"],
        capture_output=True,
        text=True,
        check=True,
    ).stdout

    missing: list[str] = []
    seen = 0
    for item in json.loads(exported)["data"][0]["files"]:
        name = item["filename"].replace("\\", "/")
        if name.rsplit("/", 1)[-1] not in LIB_FILES or "/tests/" in name:
            continue
        seen += 1
        for kind in ("regions", "functions", "lines", "branches"):
            summary = item["summary"][kind]
            if summary["covered"] != summary["count"]:
                missing.append(f"{name}: {kind} {summary['covered']}/{summary['count']}")

    if seen == 0:
        raise SystemExit("覆盖数据里没有库源文件")
    if missing:
        print("\n".join(missing))
        raise SystemExit("C++ 覆盖率未达 100%")
    print(f"C++ 覆盖率 100%（{seen} 个源文件）")
    return 0


if __name__ == "__main__":
    sys.exit(main())
