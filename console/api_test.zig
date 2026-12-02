// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

//! 工具层边角用例（不计入覆盖率分母）。

const std = @import("std");
const ansi = @import("ansi.zig");
const console_style = @import("style.zig");
const emoji = @import("emoji.zig");
const width = @import("width.zig");

const E: u8 = 0x1b;

test "ansi edge inputs" {
    const allocator = std.testing.allocator;
    const inputs = [_][]const u8{
        &[_]u8{ E, '(', 'B' },
        &[_]u8{ E, ')' },
        &[_]u8{ E, '(', '(' },
        &[_]u8{ E, '#', '8' },
        &[_]u8{ E, '?', '2', '5', 'h' },
        &[_]u8{ E, '[' },
        &[_]u8{ E, '[', ';' },
        &[_]u8{ E, '[', '0', ';' },
        &[_]u8{ E, '[', '0', ';', '1', ';', '2', 'm' },
        &[_]u8{ E, '[', '9', 'm' },
        &[_]u8{ E, '(', '0', 'm' },
        &[_]u8{ E, '[', '0', 'x' },
        &[_]u8{ E, '[', '0', '(' },
        &[_]u8{ E, '(', '0', ';' },
        &[_]u8{ E, '[', '0', '[' },
        &[_]u8{ E, '0' },
        &[_]u8{ E, '[', '0', '0', '0', '0', '0', 'm' },
        &[_]u8{ E, '[', '9', '9', '9', '9', '9', 'm' },
        &[_]u8{ E, '(', '9' },
        &[_]u8{ E, '(', '0', '9' },
        &[_]u8{ E, 'R' },
        &[_]u8{ E, 'c' },
        &[_]u8{ E, 'n' },
        &[_]u8{ E, '=' },
        &[_]u8{ E, '[' },
        &[_]u8{ E, '[' },
        &[_]u8{ E, '/' },
        &[_]u8{ E, ':' },
        &[_]u8{ E, ';' },
        &[_]u8{ E, '[', E, 'X' },
        &[_]u8{ E, ']', 'a', E, 'X' },
        &[_]u8{ E, ']', 'a', E },
        &[_]u8{ E, 'P', 'x', E, 'Y' },
        &[_]u8{ E, 'P', 'x', E },
        &[_]u8{ E, ']', 'a', 'b', 'c' },
        &[_]u8{ E, 'P', 'a', 'b', 'c' },
        &[_]u8{ E, 'P', 'x', 0x9C },
        &[_]u8{ 0x9B, '3', '1', 'm' },
    };
    for (inputs) |input| {
        const stripped = try ansi.stripAnsiCodes(allocator, input);
        defer allocator.free(stripped);
        _ = try width.measureTextWidth(allocator, input);
        var iterator = try ansi.AnsiCodeIterator.init(allocator, input);
        defer iterator.deinit(allocator);
        while (iterator.next()) |_| {}
    }
}

test "style builders and dotted specs" {
    const allocator = std.testing.allocator;
    const force = true;

    var style = console_style.Style.init()
        .blackColor()
        .redColor()
        .greenColor()
        .yellowColor()
        .blueColor()
        .magentaColor()
        .cyanColor()
        .whiteColor()
        .onBlack()
        .onRed()
        .onGreen()
        .onYellow()
        .onBlue()
        .onMagenta()
        .onCyan()
        .onWhite()
        .color256Fg(17)
        .trueColorFg(1, 2, 3)
        .onColor256(18)
        .onTrueColor(4, 5, 6)
        .bright()
        .onBright()
        .bold()
        .dim()
        .italic()
        .underlined()
        .blink()
        .blinkFast()
        .reverse()
        .hidden()
        .strikethrough()
        .attr(.bold)
        .forceStyling(force);
    const styled = try style.render(allocator, "x");
    defer allocator.free(styled);
    const codes = try style.codes(allocator);
    defer allocator.free(codes);

    const specs = [_][]const u8{
        "red.on_blue.bold", "bright.red", "on_bright.on_green", "#ff0000", "on_#112233", "42.on_17",
        "nope",             "#zzzzzz",    "on_#zzzzzz",         "#12345",  "on_",        "on_#",
    };
    for (specs) |spec| {
        const text = try console_style.Style.fromDottedStr(spec).forceStyling(true).render(allocator, "x");
        defer allocator.free(text);
    }

    const off = try console_style.Style.init().redColor().forceStyling(false).render(allocator, "x");
    defer allocator.free(off);
    const stderr = try console_style.Style.init().redColor().forStderr().render(allocator, "x");
    defer allocator.free(stderr);
    const stdout = try console_style.Style.init().redColor().forStderr().forStdout().forceStyling(true).render(allocator, "x");
    defer allocator.free(stdout);

    console_style.setColorsEnabled(true);
    _ = console_style.colorsEnabled();
    console_style.setColorsEnabledStderr(true);
    _ = console_style.colorsEnabledStderr();
    console_style.setTrueColorsEnabled(true);
    _ = console_style.trueColorsEnabled();
    console_style.setTrueColorsEnabledStderr(true);
    _ = console_style.trueColorsEnabledStderr();
    console_style.setColorsEnabled(false);
    console_style.setColorsEnabledStderr(false);
    console_style.setTrueColorsEnabled(false);
    console_style.setTrueColorsEnabledStderr(false);
    console_style.resetColorCache();
    _ = console_style.colorsEnabled();
    _ = console_style.colorsEnabledStderr();
    _ = console_style.trueColorsEnabled();
    _ = console_style.trueColorsEnabledStderr();
}

test "width edges" {
    const allocator = std.testing.allocator;
    const inputs = [_][]const u8{
        "",
        "abc",
        "中文",
        "👨\u{200d}👩\u{200d}👧",
        &[_]u8{0xFF},
        &[_]u8{ 0xED, 0xA0, 0x80 },
        &[_]u8{ 0xF4, 0x90, 0x80, 0x80 },
        &[_]u8{ 0xE4, 0x41, 0x41 },
        &[_]u8{ 0xE4, 0xB8 },
    };
    for (inputs) |input| _ = try width.measureTextWidth(allocator, input);

    const truncations = [_]struct { []const u8, usize, []const u8 }{
        .{ "abcdef", 4, "…" },
        .{ "abcdef", 4, "" },
        .{ "中文标题", 5, "…" },
        .{ "e\u{0301}x", 1, "" },
        .{ "👨\u{200d}👩\u{200d}👧x", 2, "" },
        .{ "abcdef", 0, "…" },
    };
    for (truncations) |case| {
        const text = try width.truncateStr(allocator, case[0], case[1], case[2]);
        defer allocator.free(text);
    }

    const pads = [_]struct { []const u8, usize, width.Alignment, ?[]const u8 }{
        .{ "abc", 5, .left, null },
        .{ "abc", 5, .right, null },
        .{ "abc", 5, .center, null },
        .{ "abcdef", 3, .left, null },
        .{ "abcdef", 4, .left, "…" },
    };
    for (pads) |case| {
        const text = try width.padStr(allocator, case[0], case[1], case[2], case[3]);
        defer allocator.free(text);
    }
    const custom = try width.padStrWith(allocator, "abc", 5, .left, null, '.');
    defer allocator.free(custom);
    const zero = try width.padStrWith(allocator, "abc", 5, .left, null, 0);
    defer allocator.free(zero);
}

test "emoji render" {
    const allocator = std.testing.allocator;
    _ = emoji.wantsEmoji();
    const text = try (emoji.Emoji{ .emoji = "🚀", .fallback = "->" }).render(allocator);
    defer allocator.free(text);
}

fn stripOom(allocator: std.mem.Allocator) !void {
    const text = try ansi.stripAnsiCodes(allocator, "abc");
    allocator.free(text);
}

fn iteratorOom(allocator: std.mem.Allocator) !void {
    var iterator = try ansi.AnsiCodeIterator.init(allocator, &[_]u8{ E, '[', '3', '1', 'm' });
    iterator.deinit(allocator);
}

fn codesOom(allocator: std.mem.Allocator) !void {
    const text = try console_style.Style.init().redColor().bold().codes(allocator);
    allocator.free(text);
}

fn renderOom(allocator: std.mem.Allocator) !void {
    const text = try console_style.Style.init().redColor().bold().render(allocator, "x");
    allocator.free(text);
}

fn padOom(allocator: std.mem.Allocator) !void {
    const text = try width.padStr(allocator, "abc", 8, .left, null);
    allocator.free(text);
}

fn truncateOom(allocator: std.mem.Allocator) !void {
    const text = try width.truncateStr(allocator, "abcdefgh", 4, "…");
    allocator.free(text);
}

test "allocation failures unwind" {
    try std.testing.checkAllAllocationFailures(std.testing.allocator, stripOom, .{});
    try std.testing.checkAllAllocationFailures(std.testing.allocator, iteratorOom, .{});
    try std.testing.checkAllAllocationFailures(std.testing.allocator, codesOom, .{});
    try std.testing.checkAllAllocationFailures(std.testing.allocator, renderOom, .{});
    try std.testing.checkAllAllocationFailures(std.testing.allocator, padOom, .{});
    try std.testing.checkAllAllocationFailures(std.testing.allocator, truncateOom, .{});
}
