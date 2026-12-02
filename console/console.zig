// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

//! Quant1X 终端基础能力（Zig）。
//!
//! spec: console-rs 0.16.6；Python 为其余语言锚点。

pub const ansi = @import("ansi.zig");
pub const emoji = @import("emoji.zig");
pub const style = @import("style.zig");
pub const width = @import("width.zig");
pub const term = @import("term.zig");

test {
    _ = ansi;
    _ = emoji;
    _ = style;
    _ = width;
    _ = term;
    _ = @import("parity_test.zig");
    _ = @import("api_test.zig");
}
