#!/bin/sh
# Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
# SPDX-License-Identifier: MIT
# Zig 行覆盖：需要 Linux/macOS 的 gdb 与 readelf（Zig 0.17.1 无内建插桩）。
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$root"
mkdir -p build/zig-cov
zig test console/console.zig -lc -femit-bin=build/zig-cov/tests --test-no-exec
gdb -batch -x scripts/zig_coverage.py build/zig-cov/tests
