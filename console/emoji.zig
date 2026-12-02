// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

//! 按平台选择 emoji 或回退文本。

const std = @import("std");
const builtin = @import("builtin");

pub fn wantsEmoji() bool {
    return switch (builtin.os.tag) {
        .macos => true,
        .windows => std.c.getenv("WT_SESSION") != null,
        else => blk: {
            const raw = std.c.getenv("LANG") orelse break :blk false;
            const lang = std.mem.span(raw);
            break :blk lang.len >= 5 and std.ascii.eqlIgnoreCase(lang[lang.len - 5 ..], "UTF-8");
        },
    };
}

pub const Emoji = struct {
    emoji: []const u8,
    fallback: []const u8,

    pub fn render(self: Emoji, allocator: std.mem.Allocator) ![]u8 {
        return allocator.dupe(u8, if (wantsEmoji()) self.emoji else self.fallback);
    }
};
