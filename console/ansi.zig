// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

//! ANSI 序列识别与剥离，语义对齐 console-rs `ansi.rs`。

const std = @import("std");

pub const Segment = struct {
    text: []const u8,
    ansi: bool,
};

fn isFinalChar(c: u8) bool {
    return (c >= '@' and c <= 'Z') or (c >= '`' and c <= '~') or c == '=' or c == '>' or c == '<';
}

fn transition(state: u8, c: u8) u8 {
    if (c == 0x1B or c == 0x9B) {
        return if (state == 0) 1 else 12;
    }
    if (c == '(' or c == ')') {
        if (state == 1) return 2;
        if (state == 2 or state == 4) return 4;
        return 12;
    }
    if (c == ';' or c == ':') {
        if (state == 1 or state == 2 or state == 4) return 4;
        if (state == 5 or state == 6 or state == 7 or state == 8 or state == 10) return 10;
        return 12;
    }
    if (c == '[' or c == '#' or c == '?') {
        if (state == 1 or state == 2 or state == 4) return 4;
        return 12;
    }
    if (c >= '0' and c <= '2') {
        return switch (state) {
            1, 4 => 5,
            2 => 3,
            5 => 6,
            6 => 7,
            7 => 8,
            8 => 9,
            10 => 5,
            else => 12,
        };
    }
    if (c >= '3' and c <= '9') {
        return switch (state) {
            1, 2, 4, 10 => 5,
            5 => 6,
            6 => 7,
            7 => 8,
            8 => 9,
            else => 12,
        };
    }
    if (isFinalChar(c)) {
        return switch (state) {
            1, 2, 4, 5, 6, 7, 8, 10 => 11,
            else => 12,
        };
    }
    return 12;
}

fn isFinalState(state: u8) bool {
    return state == 3 or state == 5 or state == 6 or state == 7 or state == 8 or state == 9 or state == 11;
}

fn dfaEnd(text: []const u8, start: usize) ?usize {
    var state: u8 = 1;
    var maybe: ?usize = null;
    var i = start;
    while (i < text.len) : (i += 1) {
        state = transition(state, text[i]);
        if (isFinalState(state)) maybe = i;
        if (state == 12) break;
    }
    return if (maybe) |index| index + 1 else null;
}

fn consumeOsc(text: []const u8, start: usize) usize {
    var end = start + 2;
    var i = start + 2;
    while (i < text.len) : (i += 1) {
        end = i + 1;
        if (text[i] == 0x1B) {
            if (i + 1 < text.len and text[i + 1] == '\\') return i + 2;
            i += 1;
        } else if (text[i] == 0x07) {
            return end;
        }
    }
    return end;
}

fn consumeDcs(text: []const u8, start: usize) usize {
    var end = start + 2;
    var i = start + 2;
    while (i < text.len) : (i += 1) {
        end = i + 1;
        if (text[i] == 0x1B) {
            if (i + 1 >= text.len) return end;
            if (text[i + 1] == '\\') return i + 2;
            i += 1;
        } else if (text[i] == 0x9C) {
            return end;
        }
    }
    return end;
}

fn findAnsi(text: []const u8, start: usize) ?[2]usize {
    var i = start;
    while (i < text.len) : (i += 1) {
        if (text[i] == 0x1B) {
            if (i + 1 < text.len and text[i + 1] == ']') return .{ i, consumeOsc(text, i) };
            if (i + 1 < text.len and text[i + 1] == 'P') return .{ i, consumeDcs(text, i) };
            if (dfaEnd(text, i + 1)) |end| return .{ i, end };
        } else if (text[i] == 0x9B) {
            if (dfaEnd(text, i + 1)) |end| return .{ i, end };
        }
    }
    return null;
}

pub const AnsiCodeIterator = struct {
    text: []const u8,
    matches: [][2]usize,
    index: usize = 0,
    last: usize = 0,
    cur: usize = 0,
    pending: ?Segment = null,

    pub fn init(allocator: std.mem.Allocator, text: []const u8) !AnsiCodeIterator {
        var matches = std.ArrayList([2]usize).empty;
        errdefer matches.deinit(allocator);
        var cursor: usize = 0;
        while (findAnsi(text, cursor)) |found| {
            try matches.append(allocator, found);
            cursor = found[1];
        }
        return .{ .text = text, .matches = try matches.toOwnedSlice(allocator) };
    }

    pub fn deinit(self: *AnsiCodeIterator, allocator: std.mem.Allocator) void {
        allocator.free(self.matches);
    }

    pub fn next(self: *AnsiCodeIterator) ?Segment {
        if (self.pending) |item| {
            self.pending = null;
            self.cur += item.text.len;
            return item;
        }
        if (self.index < self.matches.len) {
            const bounds = self.matches[self.index];
            self.index += 1;
            const text = self.text[self.last..bounds[0]];
            self.last = bounds[1];
            const ansi = self.text[bounds[0]..bounds[1]];
            if (text.len == 0) {
                self.cur = bounds[1];
                return .{ .text = ansi, .ansi = true };
            }
            self.cur = bounds[0];
            self.pending = .{ .text = ansi, .ansi = true };
            return .{ .text = text, .ansi = false };
        }
        if (self.last < self.text.len) {
            const rest = self.text[self.last..];
            self.last = self.text.len;
            self.cur = self.text.len;
            return .{ .text = rest, .ansi = false };
        }
        return null;
    }

    pub fn currentSlice(self: *const AnsiCodeIterator) []const u8 {
        return self.text[0..self.cur];
    }

    pub fn restSlice(self: *const AnsiCodeIterator) []const u8 {
        return self.text[self.cur..];
    }
};

pub fn stripAnsiCodes(allocator: std.mem.Allocator, text: []const u8) ![]u8 {
    var out = std.ArrayList(u8).empty;
    errdefer out.deinit(allocator);
    var iterator = try AnsiCodeIterator.init(allocator, text);
    defer iterator.deinit(allocator);
    while (iterator.next()) |item| {
        if (!item.ansi) try out.appendSlice(allocator, item.text);
    }
    return out.toOwnedSlice(allocator);
}

/// 只输出非 ANSI 部分的包装。
pub const WithoutAnsi = struct {
    text: []const u8,

    pub fn init(text: []const u8) WithoutAnsi {
        return .{ .text = text };
    }

    pub fn str(self: WithoutAnsi, allocator: std.mem.Allocator) ![]u8 {
        return stripAnsiCodes(allocator, self.text);
    }
};
