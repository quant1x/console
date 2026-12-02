#!/usr/bin/env python3
# -*- coding: UTF-8 -*-
# Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
# SPDX-License-Identifier: MIT
"""用 gdb 断点统计 Zig 实现的行覆盖。

Zig 0.17.1 没有内建覆盖率插桩，kcov 43 又读不出 Zig 的 DWARF 行表（实测只
记录 compiler_rt），因此改为按 `.debug_line` 中每行的地址下断点，命中即计为
已覆盖。只统计 `// --- tests ---` 之前的库代码。

用法（在仓库根执行，需 Linux/macOS 的 gdb 与 readelf）：
    zig test console/console.zig -femit-bin=build/zig-cov/tests --test-no-exec
    gdb -batch -x scripts/zig_coverage.py build/zig-cov/tests
"""

import os
import re
import subprocess
import sys

import gdb

ROOT = os.getcwd()
# echo.zig 是平台相关的终端回显开关，需要真实 tty 才能生效，不计入行覆盖。
FILES = [
    os.path.join(ROOT, "console", "ansi.zig"),
    os.path.join(ROOT, "console", "emoji.zig"),
    os.path.join(ROOT, "console", "key.zig"),
    os.path.join(ROOT, "console", "style.zig"),
    os.path.join(ROOT, "console", "term.zig"),
    os.path.join(ROOT, "console", "width.zig"),
]
BINARY = os.path.abspath(sys.argv[1]) if len(sys.argv) > 1 else os.path.join(ROOT, "build", "zig-cov", "tests")

lines = subprocess.run(
    ["readelf", "--debug-dump=decodedline", BINARY], capture_output=True, text=True, check=True
).stdout

current = None
entries = {path: set() for path in FILES}
for raw in lines.splitlines():
    text = raw.strip()
    if text.startswith("/") and text.endswith(":"):
        current = text[:-1]
        continue
    match = re.match(r"^(\S+)\s+(\d+)\s+(0x[0-9a-f]+)", raw)
    if match and current in entries:
        entries[current].add((int(match.group(2)), int(match.group(3), 16)))

banner = {}
for path in FILES:
    with open(path, encoding="utf-8") as handle:
        for number, text in enumerate(handle, 1):
            if text.strip() == "// --- tests ---":
                banner[path] = number

hits = {}


class Counter(gdb.Breakpoint):
    def __init__(self, address, key):
        super().__init__(f"*0x{address:x}", internal=True)
        self.key = key

    def stop(self):
        hits[self.key] = hits.get(self.key, 0) + 1
        return False


wanted = {}
for path in FILES:
    limit = banner.get(path, 10**9)
    wanted[path] = {line for line, _ in entries[path] if line < limit}

for path in FILES:
    limit = banner.get(path, 10**9)
    for line, address in sorted(entries[path]):
        if line < limit:
            try:
                Counter(address, (path, line))
            except gdb.error:
                pass

gdb.execute("set pagination off")
gdb.execute("run")

covered = {key for key in hits if key[1] < banner.get(key[0], 10**9)}
total = sum(len(lines) for lines in wanted.values())
print(f"ZIG_LINES {len(covered)}/{total}")
missing = 0
for path in FILES:
    for line in sorted(wanted[path]):
        if (path, line) not in covered:
            print(f"UNHIT {path}:{line}")
            missing += 1
if missing:
    gdb.execute("quit 1")
