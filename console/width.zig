// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

//! 字符宽度与 ANSI 序列处理。
//!
//! spec: console/width.py。
//!
//! 宽度以终端列为单位：半角 1 列、东亚宽字符 2 列、组合与控制字符 0 列；
//! setDefaultCjk(true) 把 East Asian Ambiguous 字符改为 2 列，进程级生效。

const std = @import("std");
const uw = @import("unicode_width.zig");

/// ANSI 分段结果。
pub const Segment = struct {
    text: []const u8,
    ansi: bool,
};

var cjk_wide = std.atomic.Value(bool).init(false);

/// 切换 Ambiguous 字符的宽度口径。
pub fn setDefaultCjk(value: bool) void {
    cjk_wide.store(value, .monotonic);
}

/// 返回当前的 Ambiguous 宽度口径。
pub fn isCjk() bool {
    return cjk_wide.load(.monotonic);
}

fn findRange(cp: u21) ?uw.Range {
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
    if (lo < uw.widths.len and uw.widths[lo].first <= cp and cp <= uw.widths[lo].last) {
        return uw.widths[lo];
    }
    return null;
}

/// 测单个字符的列宽，使用全局 CJK 开关。
pub fn charWidth(cp: u21) usize {
    return charWidthWith(cp, isCjk());
}

/// 测单个字符的列宽。
pub fn charWidthWith(cp: u21, use_cjk: bool) usize {
    if (findRange(cp)) |range| {
        return if (use_cjk) range.width_cjk else range.width;
    }
    return 1;
}

fn nextCodepoint(text: []const u8, index: *usize) u21 {
    if (index.* >= text.len) return 0;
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

/// 测字符串宽度，不识别 ANSI 序列。
pub fn strWidth(text: []const u8) usize {
    return strWidthWith(text, isCjk());
}

/// 测字符串宽度，不识别 ANSI 序列。
pub fn strWidthWith(text: []const u8, use_cjk: bool) usize {
    var width: usize = 0;
    var i: usize = 0;
    while (i < text.len) {
        width += charWidthWith(nextCodepoint(text, &i), use_cjk);
    }
    return width;
}

const State = enum(u8) {
    start,
    s1,
    s2,
    s3,
    s4,
    s5,
    s6,
    s7,
    s8,
    s9,
    s10,
    s11,
    trap,
};

fn isFinalState(state: State) bool {
    return switch (state) {
        .s3, .s5, .s6, .s7, .s8, .s9, .s11 => true,
        else => false,
    };
}

fn isFinalChar(c: u8) bool {
    return (c >= 'A' and c <= 'P') or c == 'R' or c == 'Z' or c == 'c' or c == 'q' or
        c == 'r' or c == 'y' or c == '=' or c == '>' or c == '<' or (c >= 'f' and c <= 'n');
}

fn transition(state: State, c: u8) State {
    if (c == 0x1B or c == 0x9B) {
        return if (state == .start) .s1 else .trap;
    }
    if (c == '(' or c == ')') {
        if (state == .s1) return .s2;
        if (state == .s2 or state == .s4) return .s4;
        return .trap;
    }
    if (c == ';') {
        if (state == .s1 or state == .s2 or state == .s4) return .s4;
        if (state == .s5 or state == .s6 or state == .s7 or state == .s8 or state == .s10) return .s10;
        return .trap;
    }
    if (c == '[' or c == '#' or c == '?') {
        if (state == .s1 or state == .s2 or state == .s4) return .s4;
        return .trap;
    }
    if (c >= '0' and c <= '2') {
        return switch (state) {
            .s1, .s4 => .s5,
            .s2 => .s3,
            .s5 => .s6,
            .s6 => .s7,
            .s7 => .s8,
            .s8 => .s9,
            .s10 => .s5,
            else => .trap,
        };
    }
    if (c >= '3' and c <= '9') {
        return switch (state) {
            .s1, .s2, .s4, .s10 => .s5,
            .s5 => .s6,
            .s6 => .s7,
            .s7 => .s8,
            .s8 => .s9,
            else => .trap,
        };
    }
    if (isFinalChar(c)) {
        return switch (state) {
            .s1, .s2, .s4, .s5, .s6, .s7, .s8, .s10 => .s11,
            else => .trap,
        };
    }
    return .trap;
}

fn matchAnsi(text: []const u8, start: usize) ?usize {
    var state: State = .start;
    var maybe_end: usize = 0;
    var has_end = false;
    var i = start;
    while (i < text.len) : (i += 1) {
        state = transition(state, text[i]);
        if (isFinalState(state)) {
            maybe_end = i + 1;
            has_end = true;
        }
        if (state == .trap) break;
    }
    return if (has_end) maybe_end else null;
}

/// 把字符串拆成 (文本, 是否 ANSI) 片段；调用方负责释放返回的切片。
pub fn ansiSegments(allocator: std.mem.Allocator, text: []const u8) ![]Segment {
    var out = std.ArrayList(Segment).empty;
    errdefer out.deinit(allocator);

    var start: usize = 0;
    var i: usize = 0;
    while (i < text.len) {
        if (text[i] == 0x1B or text[i] == 0x9B) {
            if (matchAnsi(text, i)) |end| {
                if (i > start) {
                    try out.append(allocator, .{ .text = text[start..i], .ansi = false });
                }
                try out.append(allocator, .{ .text = text[i..end], .ansi = true });
                start = end;
                i = end;
                continue;
            }
        }
        i += 1;
    }
    if (start < text.len) {
        try out.append(allocator, .{ .text = text[start..], .ansi = false });
    }
    return out.toOwnedSlice(allocator);
}

/// 测可见宽度：跳过 ANSI 转义，只累加文本片段。
pub fn measureTextWidth(text: []const u8) usize {
    const segments = ansiSegments(std.heap.page_allocator, text) catch return strWidth(text);
    defer std.heap.page_allocator.free(segments);

    var total: usize = 0;
    for (segments) |segment| {
        if (!segment.ansi) total += strWidth(segment.text);
    }
    return total;
}

/// 按可见列区间 [start, end) 取子串，保留区间内的 ANSI 序列。
pub fn ansiSlice(allocator: std.mem.Allocator, text: []const u8, start: usize, end: usize) ![]u8 {
    if (end <= start) return allocator.dupe(u8, "");

    var out = std.ArrayList(u8).empty;
    errdefer out.deinit(allocator);

    const segments = try ansiSegments(allocator, text);
    defer allocator.free(segments);

    var column: usize = 0;
    for (segments) |segment| {
        if (segment.ansi) {
            try out.appendSlice(allocator, segment.text);
            continue;
        }
        var i: usize = 0;
        while (i < segment.text.len) {
            const cp = nextCodepoint(segment.text, &i);
            const width = charWidth(cp);
            if (start <= column and column + width <= end) {
                var buf: [4]u8 = undefined;
                const len = std.unicode.utf8Encode(cp, &buf) catch 0;
                try out.appendSlice(allocator, buf[0..len]);
            }
            column += width;
            if (column > end) break;
        }
        if (column > end) break;
    }
    return out.toOwnedSlice(allocator);
}

/// 把字符串补到指定可见宽度，必要时先截断；align 取 '<'、'^'、'>'。
pub fn padAndTruncate(
    allocator: std.mem.Allocator,
    text: []const u8,
    width: usize,
    alignment: u8,
    truncate_text: bool,
) ![]u8 {
    if (width == 0) return allocator.dupe(u8, "");

    var cols = measureTextWidth(text);
    var value: []u8 = try allocator.dupe(u8, text);
    defer allocator.free(value);

    if (cols == width) {
        return allocator.dupe(u8, text);
    }
    if (cols > width) {
        if (!truncate_text) {
            return allocator.dupe(u8, text);
        }
        var start_col: usize = 0;
        if (alignment == '^') {
            start_col = (cols - width) / 2;
        } else if (alignment == '>') {
            start_col = cols - width;
        }
        const sliced = try ansiSlice(allocator, value, start_col, start_col + width);
        allocator.free(value);
        value = sliced;
        cols = measureTextWidth(value);
    }

    const pad = width - cols;
    var left: usize = 0;
    var right: usize = 0;
    if (alignment == '^') {
        left = pad / 2;
        right = pad - left;
    } else if (alignment == '>') {
        left = pad;
    } else {
        right = pad;
    }

    var out = try allocator.alloc(u8, left + value.len + right);
    @memset(out[0..left], ' ');
    @memcpy(out[left .. left + value.len], value);
    @memset(out[left + value.len ..], ' ');
    return out;
}

/// 把字符串截到指定可见宽度，超出部分用 `…` 收尾。
pub fn truncate(allocator: std.mem.Allocator, text: []const u8, width: usize) ![]u8 {
    return truncateWith(allocator, text, width, "…");
}

/// 用指定省略号截断；若结果仍带未闭合 SGR，自动补复位序列。
pub fn truncateWith(
    allocator: std.mem.Allocator,
    text: []const u8,
    width: usize,
    ellipsis: []const u8,
) ![]u8 {
    if (width == 0) return allocator.dupe(u8, "");

    if (measureTextWidth(text) <= width) {
        return allocator.dupe(u8, text);
    }
    const ellipsis_width = measureTextWidth(ellipsis);
    var out: []u8 = undefined;
    if (ellipsis_width >= width) {
        out = try ansiSlice(allocator, text, 0, width);
    } else {
        const head = try ansiSlice(allocator, text, 0, width - ellipsis_width);
        defer allocator.free(head);
        out = try std.mem.concat(allocator, u8, &.{ head, ellipsis });
    }
    if (std.mem.indexOf(u8, out, "\x1b[") != null and !std.mem.endsWith(u8, out, "\x1b[0m")) {
        const fixed = try std.mem.concat(allocator, u8, &.{ out, "\x1b[0m" });
        allocator.free(out);
        out = fixed;
    }
    return out;
}

// --- tests ---

test "width table and cjk switch" {
    try std.testing.expectEqual(@as(usize, 1), charWidth('a'));
    try std.testing.expectEqual(@as(usize, 0), charWidth(0x1B));
    try std.testing.expectEqual(@as(usize, 2), charWidth(0x4E2D));
    try std.testing.expectEqual(@as(usize, 1), charWidthWith('±', false));
    try std.testing.expectEqual(@as(usize, 2), charWidthWith('±', true));
}

test "measure skips ansi" {
    try std.testing.expectEqual(@as(usize, 4), measureTextWidth("\x1b[31m中文\x1b[0m"));
    try std.testing.expectEqual(@as(usize, 0), measureTextWidth(""));
}

test "invalid utf8 and unmapped codepoints" {
    try std.testing.expectEqual(@as(usize, 1), charWidthWith(0x110000, false));
    try std.testing.expectEqual(@as(usize, 1), measureTextWidth("\xFF"));
    try std.testing.expectEqual(@as(usize, 2), measureTextWidth("\xE4\xB8"));
    try std.testing.expectEqual(@as(usize, 1), measureTextWidth("\xE4\x41\x41"));
}

test "ansi state machine branches" {
    const inputs = [_][]const u8{
        "\x1b(B",   "\x1b)",       "\x1b((",            "\x1b(",   "\x1b#8",  "\x1b?25h",
        "\x1b[;",   "\x1b[0;",     "\x1b[0;1;2;3;4;5m", "\x1b[9m", "\x1b(0m", "\x1b[38;5;196m",
        "\x1b\x1b", "\x1b[0x",     "\x1b(B\x1b",        "\x1b[0(", "\x1b(0;", "\x1b[0[",
        "\x1b0",    "\x1b[00000m", "\x1b[99999m",       "\x1b(9",  "\x1b(09", "\x1b(00",
        "\x1b9",
    };
    for (inputs) |input| {
        _ = measureTextWidth(input);
        const sliced = try ansiSlice(std.testing.allocator, input, 0, 1);
        std.testing.allocator.free(sliced);
        const segments = try ansiSegments(std.testing.allocator, input);
        std.testing.allocator.free(segments);
    }
}

fn segmentsOom(allocator: std.mem.Allocator) !void {
    const segments = try ansiSegments(allocator, "abc");
    allocator.free(segments);
}

fn sliceOom(allocator: std.mem.Allocator) !void {
    const sliced = try ansiSlice(allocator, "\x1b[31mabc", 0, 3);
    allocator.free(sliced);
}

test "allocation failures unwind cleanly" {
    try std.testing.checkAllAllocationFailures(std.testing.allocator, segmentsOom, .{});
    try std.testing.checkAllAllocationFailures(std.testing.allocator, sliceOom, .{});
}
