// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

//! 终端列宽、截断与补白，语义对齐 console-rs `utils.rs`。

const std = @import("std");
const uw = @import("unicode_width.zig");
const ansi = @import("ansi.zig");

pub const Alignment = enum { left, center, right };

fn findRange(cp: u21) uw.Range {
    var lo: usize = 0;
    var hi: usize = uw.widths.len;
    while (lo < hi) {
        const mid = lo + (hi - lo) / 2;
        if (uw.widths[mid].last < cp) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    return uw.widths[@min(lo, uw.widths.len - 1)];
}

/// 单个码点的显示列宽。
pub fn charWidth(cp: u21) usize {
    return findRange(cp).width;
}

fn nextCodepoint(text: []const u8, index: *usize) u21 {
    const first = text[index.*];
    const len = std.unicode.utf8ByteSequenceLength(first) catch {
        index.* += 1;
        return 0xFFFD;
    };
    if (index.* + len > text.len) {
        index.* += 1;
        return 0xFFFD;
    }
    const cp = std.unicode.utf8Decode(text[index.* .. index.* + len]) catch 0xFFFD;
    index.* += len;
    return cp;
}

fn strWidth(text: []const u8) usize {
    var total: usize = 0;
    var join_next = false;
    var i: usize = 0;
    while (i < text.len) {
        const cp = nextCodepoint(text, &i);
        if (join_next) {
            join_next = false;
            continue;
        }
        if (cp == 0x200D) {
            join_next = true;
            continue;
        }
        total += charWidth(cp);
    }
    return total;
}

pub fn measureTextWidth(allocator: std.mem.Allocator, text: []const u8) !usize {
    var printable = true;
    for (text) |byte| {
        if (byte < 0x20 or byte > 0x7E) {
            printable = false;
            break;
        }
    }
    if (printable) return text.len;

    var iterator = try ansi.AnsiCodeIterator.init(allocator, text);
    defer iterator.deinit(allocator);
    var total: usize = 0;
    while (iterator.next()) |item| {
        if (!item.ansi) total += strWidth(item.text);
    }
    return total;
}

fn cutIndex(text: []const u8, budget: usize) usize {
    var columns: usize = 0;
    var cluster_start: usize = 0;
    var joins_next = false;
    var i: usize = 0;
    while (i < text.len) {
        const start = i;
        const cp = nextCodepoint(text, &i);
        const keeps = start == cluster_start or joins_next or charWidth(cp) == 0;
        joins_next = cp == 0x200D;
        if (keeps) continue;
        const cluster_width = strWidth(text[cluster_start..start]);
        if (columns + cluster_width > budget) return cluster_start;
        columns += cluster_width;
        cluster_start = start;
    }
    return cluster_start;
}

pub fn truncateStr(allocator: std.mem.Allocator, text: []const u8, width: usize, tail: []const u8) ![]u8 {
    if (try measureTextWidth(allocator, text) <= width) return allocator.dupe(u8, text);
    var iterator = try ansi.AnsiCodeIterator.init(allocator, text);
    defer iterator.deinit(allocator);
    var length: usize = 0;
    var result = std.ArrayList(u8).empty;
    errdefer result.deinit(allocator);
    var active = false;
    const tail_width = try measureTextWidth(allocator, tail);
    while (iterator.next()) |item| {
        if (item.ansi) {
            if (active) try result.appendSlice(allocator, item.text);
            continue;
        }
        if (active) continue;
        const budget = if (width > tail_width) width - tail_width else 0;
        if (strWidth(item.text) + length > budget) {
            const current = iterator.currentSlice();
            const remaining = budget - length;
            const cut = current.len - item.text.len + cutIndex(item.text, remaining);
            try result.appendSlice(allocator, current[0..cut]);
            try result.appendSlice(allocator, tail);
            active = true;
        }
        length += strWidth(item.text);
    }
    return result.toOwnedSlice(allocator);
}

pub fn padStr(allocator: std.mem.Allocator, text: []const u8, width: usize, alignment: Alignment, truncate: ?[]const u8) ![]u8 {
    return padStrWith(allocator, text, width, alignment, truncate, ' ');
}

pub fn padStrWith(
    allocator: std.mem.Allocator,
    text: []const u8,
    width: usize,
    alignment: Alignment,
    truncate: ?[]const u8,
    pad: u8,
) ![]u8 {
    const columns = try measureTextWidth(allocator, text);
    if (columns >= width) {
        if (truncate) |tail| return truncateStr(allocator, text, width, tail);
        return allocator.dupe(u8, text);
    }
    const pad_width = charWidth(pad);
    const unit = if (pad_width > 0) pad_width else 1;
    const diff = (width - columns) / unit;
    const left = switch (alignment) {
        .left => 0,
        .right => diff,
        .center => diff / 2,
    };
    const right = switch (alignment) {
        .left => diff,
        .right => 0,
        .center => diff - diff / 2,
    };
    var out = std.ArrayList(u8).empty;
    errdefer out.deinit(allocator);
    try out.appendNTimes(allocator, pad, left);
    try out.appendSlice(allocator, text);
    try out.appendNTimes(allocator, pad, right);
    return out.toOwnedSlice(allocator);
}
