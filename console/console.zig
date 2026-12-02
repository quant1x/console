// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

//! Quant1X 终端基础能力（Zig）。
//!
//! spec: console/width.py、console/color.py。

pub const width = @import("width.zig");
pub const color = @import("color.zig");

test {
    _ = width;
    _ = color;
    _ = @import("parity_test.zig");
}
