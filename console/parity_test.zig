// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

//! 对拍：按 tests/parity_cases_console_rs.tsv 校验 Zig 实现。

const std = @import("std");
const console = @import("console.zig");
const width = console.width;
const style = console.style;
const ansi = console.ansi;
const keymod = @import("key.zig");

const parity_path = "tests/parity_cases_console_rs.tsv";
const parity_keys_path = "tests/parity_keys_python.tsv";

fn nibble(ch: u8) !u8 {
    return switch (ch) {
        '0'...'9' => ch - '0',
        'a'...'f' => ch - 'a' + 10,
        'A'...'F' => ch - 'A' + 10,
        else => error.InvalidHex,
    };
}

fn decodeHex(allocator: std.mem.Allocator, hex: []const u8) ![]u8 {
    if (hex.len == 0) return allocator.dupe(u8, "");
    const out = try allocator.alloc(u8, hex.len / 2);
    for (out, 0..) |*byte, index| {
        const hi = try nibble(hex[index * 2]);
        const lo = try nibble(hex[index * 2 + 1]);
        byte.* = (hi << 4) | lo;
    }
    return out;
}

fn alignmentOf(name: []const u8) width.Alignment {
    if (std.mem.eql(u8, name, "l")) return .left;
    if (std.mem.eql(u8, name, "c")) return .center;
    return .right;
}

fn runCase(
    allocator: std.mem.Allocator,
    op: []const u8,
    text: []const u8,
    a: []const u8,
    b: []const u8,
    c: []const u8,
) ![]u8 {
    if (std.mem.eql(u8, op, "measure")) {
        return std.fmt.allocPrint(allocator, "{d}", .{try width.measureTextWidth(allocator, text)});
    }
    if (std.mem.eql(u8, op, "strip")) {
        return ansi.stripAnsiCodes(allocator, text);
    }
    if (std.mem.eql(u8, op, "truncate")) {
        const target = try std.fmt.parseInt(usize, a, 10);
        const tail = try decodeHex(allocator, b);
        defer allocator.free(tail);
        return width.truncateStr(allocator, text, target, tail);
    }
    if (std.mem.eql(u8, op, "pad")) {
        const target = try std.fmt.parseInt(usize, a, 10);
        const tail = if (!std.mem.eql(u8, c, "-")) try decodeHex(allocator, c) else null;
        defer if (tail) |value| allocator.free(value);
        return width.padStr(allocator, text, target, alignmentOf(b), tail);
    }
    if (std.mem.eql(u8, op, "style")) {
        const spec = try decodeHex(allocator, a);
        defer allocator.free(spec);
        return style.Style.fromDottedStr(spec).forceStyling(true).render(allocator, text);
    }
    return error.UnknownOp;
}

test "parity cases match console-rs" {
    const allocator = std.testing.allocator;
    const cases = try std.Io.Dir.cwd().readFileAlloc(std.testing.io, parity_path, allocator, .limited(1 << 20));
    defer allocator.free(cases);
    var count: usize = 0;
    var lines = std.mem.splitScalar(u8, cases, '\n');
    while (lines.next()) |raw| {
        var line = raw;
        if (line.len > 0 and line[line.len - 1] == '\r') line = line[0 .. line.len - 1];
        if (line.len == 0 or line[0] == '#') continue;

        var fields: [6][]const u8 = undefined;
        var field_count: usize = 0;
        var parts = std.mem.splitScalar(u8, line, '\t');
        while (parts.next()) |part| : (field_count += 1) {
            if (field_count >= fields.len) return error.TooManyFields;
            fields[field_count] = part;
        }
        if (field_count != fields.len) return error.BadFieldCount;

        const text = try decodeHex(allocator, fields[1]);
        defer allocator.free(text);
        const got = try runCase(allocator, fields[0], text, fields[2], fields[3], fields[4]);
        defer allocator.free(got);
        const want = try decodeHex(allocator, fields[5]);
        defer allocator.free(want);
        try std.testing.expectEqualStrings(want, got);
        count += 1;
    }
    try std.testing.expect(count > 0);
}

test "parity key cases match python spec" {
    const allocator = std.testing.allocator;
    const cases = try std.Io.Dir.cwd().readFileAlloc(std.testing.io, parity_keys_path, allocator, .limited(1 << 20));
    defer allocator.free(cases);
    var count: usize = 0;
    var lines = std.mem.splitScalar(u8, cases, '\n');
    while (lines.next()) |raw| {
        var line = raw;
        if (line.len > 0 and line[line.len - 1] == '\r') line = line[0 .. line.len - 1];
        if (line.len == 0 or line[0] == '#') continue;
        const tab = std.mem.indexOfScalar(u8, line, '\t') orelse return error.BadFieldCount;
        const bytes = try decodeHex(allocator, line[0..tab]);
        defer allocator.free(bytes);
        var reader = std.Io.Reader.fixed(bytes);
        const key = try keymod.readKey(&reader);
        try std.testing.expectEqualStrings(line[tab + 1 ..], @tagName(key.kind));
        count += 1;
    }
    try std.testing.expect(count > 0);
}
