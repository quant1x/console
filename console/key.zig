// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

//! 按键映射与基础输入，API 对齐 console-rs `Key`。

const std = @import("std");

pub const KeyKind = enum {
    unknown,
    arrow_left,
    arrow_right,
    arrow_up,
    arrow_down,
    enter,
    escape,
    backspace,
    home,
    end,
    tab,
    back_tab,
    alt,
    del,
    shift,
    insert,
    page_up,
    page_down,
    char,
    ctrl_c,
};

pub const Key = struct {
    kind: KeyKind,
    ch: u8 = 0,
};

pub fn readChar(reader: *std.Io.Reader) !u8 {
    var buffer: [1]u8 = undefined;
    const count = try reader.readSliceShort(&buffer);
    if (count == 0) return error.EndOfStream;
    return buffer[0];
}

pub fn readKey(reader: *std.Io.Reader) !Key {
    const value = try readChar(reader);
    return switch (value) {
        '\r', '\n' => .{ .kind = .enter },
        0x1B => .{ .kind = .escape },
        0x7F, 0x08 => .{ .kind = .backspace },
        '\t' => .{ .kind = .tab },
        0x03 => .{ .kind = .ctrl_c },
        0x20...0x7E => .{ .kind = .char, .ch = value },
        else => .{ .kind = .unknown },
    };
}

pub fn readLine(allocator: std.mem.Allocator, reader: *std.Io.Reader) ![]u8 {
    var out = std.ArrayList(u8).empty;
    errdefer out.deinit(allocator);
    while (true) {
        var buffer: [1]u8 = undefined;
        const count = try reader.readSliceShort(&buffer);
        if (count == 0) break;
        const value = buffer[0];
        if (value == '\n' or value == '\r') break;
        try out.append(allocator, value);
    }
    return out.toOwnedSlice(allocator);
}
