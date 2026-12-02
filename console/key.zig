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

fn csiKey(ch: u8) KeyKind {
    return switch (ch) {
        'A' => .arrow_up,
        'B' => .arrow_down,
        'C' => .arrow_right,
        'D' => .arrow_left,
        'H' => .home,
        'F' => .end,
        'Z' => .back_tab,
        else => .unknown,
    };
}

fn csiTildeKey(params: []const u8) KeyKind {
    if (std.mem.eql(u8, params, "1") or std.mem.eql(u8, params, "7")) return .home;
    if (std.mem.eql(u8, params, "4") or std.mem.eql(u8, params, "8")) return .end;
    if (std.mem.eql(u8, params, "2")) return .insert;
    if (std.mem.eql(u8, params, "3")) return .del;
    if (std.mem.eql(u8, params, "5")) return .page_up;
    if (std.mem.eql(u8, params, "6")) return .page_down;
    return .unknown;
}

fn readEscape(reader: *std.Io.Reader) Key {
    const prefix = readChar(reader) catch return .{ .kind = .escape };
    if (prefix == 'O') {
        const final = readChar(reader) catch return .{ .kind = .unknown };
        return .{ .kind = csiKey(final) };
    }
    if (prefix != '[') return .{ .kind = .unknown };
    var params: [32]u8 = undefined;
    var len: usize = 0;
    while (true) {
        const ch = readChar(reader) catch return .{ .kind = .unknown };
        if ((ch >= 'A' and ch <= 'Z') or (ch >= 'a' and ch <= 'z') or ch == '~') {
            if (ch == '~') return .{ .kind = csiTildeKey(params[0..len]) };
            return .{ .kind = csiKey(ch) };
        }
        if (len < params.len) {
            params[len] = ch;
            len += 1;
        }
    }
}

pub fn readKey(reader: *std.Io.Reader) !Key {
    const value = try readChar(reader);
    if (value == 0x1B) return readEscape(reader);
    return switch (value) {
        '\r', '\n' => .{ .kind = .enter },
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
