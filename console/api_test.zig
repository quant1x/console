// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

//! 工具层边角用例（不计入覆盖率分母）。

const std = @import("std");
const builtin = @import("builtin");
const ansi = @import("ansi.zig");
const console_style = @import("style.zig");
const emoji = @import("emoji.zig");
const width = @import("width.zig");
const termmod = @import("term.zig");
const keymod = @import("key.zig");

extern "c" fn setenv(name: [*:0]const u8, value: [*:0]const u8, overwrite: c_int) c_int;
extern "c" fn unsetenv(name: [*:0]const u8) c_int;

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
    {
        const text = try ansi.WithoutAnsi.init(&[_]u8{ E, '[', '3', '1', 'm', 'o', 'k' }).str(allocator);
        defer allocator.free(text);
        try std.testing.expectEqualStrings("ok", text);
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

test "term write and controls" {
    const allocator = std.testing.allocator;
    termmod.setTerminalForTest(true);
    var allocating = std.Io.Writer.Allocating.init(allocator);
    defer allocating.deinit();
    var term = termmod.Term.init(allocator, &allocating.writer, false, .stdout, 3, null);
    defer term.deinit();
    try term.writeStr("a");
    try term.writeLine("b");
    try term.moveCursorTo(1, 2);
    try term.moveCursorUp(2);
    try term.moveCursorDown(3);
    try term.moveCursorLeft(4);
    try term.moveCursorRight(5);
    try term.moveCursorUp(0);
    try term.clearLine();
    try term.clearLastLines(2);
    try term.clearLastLines(0);
    try term.clearScreen();
    try term.clearToEndOfScreen();
    try term.clearChars(3);
    try term.clearChars(0);
    try term.setTitle("t");
    try term.showCursor();
    try term.hideCursor();
    try std.testing.expect(allocating.written().len > 0);

    termmod.setTerminalSizeForTest(.{ 24, 80 });
    try std.testing.expectEqual([2]usize{ 24, 80 }, term.sizeChecked().?);
    try std.testing.expectEqual([2]usize{ 24, 80 }, term.size());
    termmod.setTerminalSizeForTest(null);
    try std.testing.expect(term.sizeChecked() == null);
    try std.testing.expectEqual([2]usize{ 24, 80 }, term.size());

    const features = term.features();
    try std.testing.expect(features.isAttended());
    try std.testing.expect(!features.isMsysTTY());
    _ = features.colorsSupported();
    _ = features.trueColorsSupported();
    _ = features.wantsEmoji();
    _ = features.family();
    _ = termmod.isDumb();
    try std.testing.expect(termmod.userAttended());
    try std.testing.expect(termmod.userAttendedStderr());
    try std.testing.expect(term.isTerm());
    try std.testing.expectEqual(termmod.TermTarget.stdout, term.getTarget());
    _ = term.getStyle();
}

test "term buffered and non tty" {
    const allocator = std.testing.allocator;
    termmod.setTerminalForTest(false);
    var allocating = std.Io.Writer.Allocating.init(allocator);
    defer allocating.deinit();
    var term = termmod.Term.init(allocator, &allocating.writer, true, .stderr, 3, null);
    defer term.deinit();
    try term.writeStr("a");
    try term.writeLine("b");
    try std.testing.expectEqual(@as(usize, 0), allocating.written().len);
    try term.flush();
    try std.testing.expect(allocating.written().len > 0);
    try term.flush();
    try term.setTitle("t");
    const features = term.features();
    try std.testing.expect(!features.isAttended());
    try std.testing.expect(!features.colorsSupported());
    try std.testing.expect(!features.trueColorsSupported());
    try std.testing.expect(!features.wantsEmoji());
    try std.testing.expectEqual(termmod.TermFamily.file, features.family());
    termmod.setTerminalForTest(null);
    _ = termmod.userAttended();
}

test "key basics" {
    const allocator = std.testing.allocator;
    {
        var reader = std.Io.Reader.fixed("a");
        try std.testing.expectEqual(@as(u21, 'a'), try keymod.readChar(&reader));
        try std.testing.expectError(error.EndOfStream, keymod.readChar(&reader));
    }
    const cases = [_]struct { []const u8, keymod.KeyKind }{
        .{ &[_]u8{13}, .enter },      .{ &[_]u8{10}, .enter },    .{ &[_]u8{27}, .escape },
        .{ &[_]u8{127}, .backspace }, .{ &[_]u8{8}, .backspace }, .{ &[_]u8{9}, .tab },
        .{ &[_]u8{3}, .ctrl_c },      .{ &[_]u8{1}, .unknown },
    };
    for (cases) |case| {
        var reader = std.Io.Reader.fixed(case[0]);
        try std.testing.expectEqual(case[1], (try keymod.readKey(&reader)).kind);
    }
    {
        var reader = std.Io.Reader.fixed("A");
        const key = try keymod.readKey(&reader);
        try std.testing.expectEqual(keymod.KeyKind.char, key.kind);
        try std.testing.expectEqual(@as(u21, 'A'), key.ch);
        try std.testing.expectError(error.EndOfStream, keymod.readKey(&reader));
    }
    {
        var reader = std.Io.Reader.fixed("a\u{e9}\u{4e2d}\u{1f600}");
        try std.testing.expectEqual(@as(u21, 'a'), try keymod.readChar(&reader));
        try std.testing.expectEqual(@as(u21, 0xE9), try keymod.readChar(&reader));
        try std.testing.expectEqual(@as(u21, 0x4E2D), try keymod.readChar(&reader));
        try std.testing.expectEqual(@as(u21, 0x1F600), try keymod.readChar(&reader));
        try std.testing.expectError(error.EndOfStream, keymod.readChar(&reader));
    }
    {
        var invalid = [_]u8{0x80};
        var reader = std.Io.Reader.fixed(&invalid);
        try std.testing.expectEqual(@as(u21, 0xFFFD), try keymod.readChar(&reader));
        var truncated = [_]u8{0xE4};
        var truncated_reader = std.Io.Reader.fixed(&truncated);
        try std.testing.expectError(error.EndOfStream, keymod.readChar(&truncated_reader));
        var broken = [_]u8{ 0xC3, 'A' };
        var broken_reader = std.Io.Reader.fixed(&broken);
        try std.testing.expectEqual(@as(u21, 0xFFFD), try keymod.readChar(&broken_reader));
        var control = [_]u8{ 0xC2, 0x85 };
        var control_reader = std.Io.Reader.fixed(&control);
        try std.testing.expectEqual(keymod.KeyKind.unknown, (try keymod.readKey(&control_reader)).kind);
    }
    const sequences = [_]struct { []const u8, keymod.KeyKind }{
        .{ "[A", .arrow_up },   .{ "[B", .arrow_down }, .{ "[C", .arrow_right },
        .{ "[D", .arrow_left }, .{ "[H", .home },       .{ "[F", .end },
        .{ "[Z", .back_tab },   .{ "[a", .unknown },    .{ "[Q", .unknown },
        .{ "[1~", .home },      .{ "[7~", .home },      .{ "[4~", .end },
        .{ "[8~", .end },       .{ "[2~", .insert },    .{ "[3~", .del },
        .{ "[5~", .page_up },   .{ "[6~", .page_down }, .{ "[99~", .unknown },
        .{ "[!A", .arrow_up },  .{ "[!", .unknown },    .{ "[[", .unknown },
        .{ "[{", .unknown },    .{ "[", .unknown },     .{ "OA", .arrow_up },
        .{ "OX", .unknown },    .{ "O", .unknown },     .{ "X", .unknown },
    };
    for (sequences) |entry| {
        var buffer: [64]u8 = undefined;
        buffer[0] = 0x1B;
        @memcpy(buffer[1..][0..entry[0].len], entry[0]);
        var reader = std.Io.Reader.fixed(buffer[0 .. 1 + entry[0].len]);
        try std.testing.expectEqual(entry[1], (try keymod.readKey(&reader)).kind);
    }
    {
        var reader = std.Io.Reader.fixed("abc" ++ [_]u8{10} ++ "rest");
        const line = try keymod.readLine(allocator, &reader);
        defer allocator.free(line);
        try std.testing.expectEqualStrings("abc", line);
        var crlf = std.Io.Reader.fixed("abc" ++ [_]u8{10});
        const cr = try keymod.readLine(allocator, &crlf);
        defer allocator.free(cr);
        try std.testing.expectEqualStrings("abc", cr);
        var eof = std.Io.Reader.fixed("abc");
        const rest = try keymod.readLine(allocator, &eof);
        defer allocator.free(rest);
        try std.testing.expectEqualStrings("abc", rest);
    }
}

test "term input" {
    const allocator = std.testing.allocator;
    termmod.setTerminalForTest(true);
    var input = std.Io.Reader.fixed("a" ++ [_]u8{10} ++ "line" ++ [_]u8{10});
    var output = std.Io.Writer.Allocating.init(allocator);
    defer output.deinit();
    var term = termmod.Term.init(allocator, &output.writer, false, .read_write_pair, 3, &input);
    defer term.deinit();
    try std.testing.expectEqual(@as(u21, 'a'), try term.readChar());
    try std.testing.expectEqual(keymod.KeyKind.enter, (try term.readKey()).kind);
    const line = try term.readLine(allocator);
    defer allocator.free(line);
    try std.testing.expectEqualStrings("line", line);

    var skip_keys = [_]u8{ 27, '[', 'A', 13 };
    var skip_input = std.Io.Reader.fixed(&skip_keys);
    var skip_output = std.Io.Writer.Allocating.init(allocator);
    defer skip_output.deinit();
    var skip_term = termmod.Term.init(allocator, &skip_output.writer, false, .read_write_pair, 3, &skip_input);
    defer skip_term.deinit();
    try std.testing.expectEqual(@as(u21, '\n'), try skip_term.readChar());

    var raw_input = std.Io.Reader.fixed("A");
    var raw_output = std.Io.Writer.Allocating.init(allocator);
    defer raw_output.deinit();
    var raw_term = termmod.Term.init(allocator, &raw_output.writer, false, .read_write_pair, 3, &raw_input);
    defer raw_term.deinit();
    const raw_key = try raw_term.readKeyRaw();
    try std.testing.expectEqual(keymod.KeyKind.char, raw_key.kind);
    try std.testing.expectEqual(@as(u21, 'A'), raw_key.ch);

    var empty = std.Io.Writer.Allocating.init(allocator);
    defer empty.deinit();
    var bare = termmod.Term.init(allocator, &empty.writer, false, .stdout, 3, null);
    defer bare.deinit();
    try std.testing.expectError(error.NoReader, bare.readChar());
    try std.testing.expectError(error.NoReader, bare.readKey());
    try std.testing.expectError(error.NoReader, bare.readLine(allocator));

    termmod.setTerminalForTest(false);
    var plain_input = std.Io.Reader.fixed("a");
    var plain_output = std.Io.Writer.Allocating.init(allocator);
    defer plain_output.deinit();
    var plain = termmod.Term.init(allocator, &plain_output.writer, false, .read_write_pair, 3, &plain_input);
    defer plain.deinit();
    try std.testing.expectError(error.NotATerminal, plain.readChar());
    try std.testing.expectEqual(keymod.KeyKind.unknown, (try plain.readKey()).kind);
    try std.testing.expectEqual(keymod.KeyKind.unknown, (try plain.readKeyRaw()).kind);
    const empty_line = try plain.readLine(allocator);
    defer allocator.free(empty_line);
    try std.testing.expectEqualStrings("", empty_line);
    termmod.setTerminalForTest(null);
}

fn readLineOom(allocator: std.mem.Allocator) !void {
    var reader = std.Io.Reader.fixed("abc");
    const line = try keymod.readLine(allocator, &reader);
    allocator.free(line);
}

test "key readLine unwinds on oom" {
    try std.testing.checkAllAllocationFailures(std.testing.allocator, readLineOom, .{});
}

test "line edit" {
    const allocator = std.testing.allocator;
    termmod.setTerminalForTest(true);
    defer termmod.setTerminalForTest(null);

    {
        var keys = [_]u8{ 'c', 127, 13 };
        var output = std.Io.Writer.Allocating.init(allocator);
        defer output.deinit();
        var input = std.Io.Reader.fixed(&keys);
        var term = termmod.Term.init(allocator, &output.writer, false, .read_write_pair, 1, &input);
        defer term.deinit();
        const typed = try term.readLineInitialText(allocator, "ab");
        defer allocator.free(typed);
        try std.testing.expectEqualStrings("", typed);
        try std.testing.expectEqualStrings("abc\x1b[1D\x1b[0K\nab", output.written());
    }
    {
        var keys = [_]u8{ 0xE4, 0xB8, 0xAD, 127, 13 };
        var output = std.Io.Writer.Allocating.init(allocator);
        defer output.deinit();
        var input = std.Io.Reader.fixed(&keys);
        var term = termmod.Term.init(allocator, &output.writer, false, .read_write_pair, 1, &input);
        defer term.deinit();
        const typed = try term.readLineInitialText(allocator, "");
        defer allocator.free(typed);
        try std.testing.expectEqualStrings("", typed);
        try std.testing.expectEqualStrings("中\x1b[2D\x1b[0K\n", output.written());
    }
    {
        var keys = [_]u8{ 0xC3, 0xA9, 0xF0, 0x9F, 0x98, 0x80, 13 };
        var output = std.Io.Writer.Allocating.init(allocator);
        defer output.deinit();
        var input = std.Io.Reader.fixed(&keys);
        var term = termmod.Term.init(allocator, &output.writer, false, .read_write_pair, 1, &input);
        defer term.deinit();
        const typed = try term.readLineInitialText(allocator, "a");
        defer allocator.free(typed);
        try std.testing.expectEqualStrings("é😀", typed);
        try std.testing.expectEqualStrings("aé😀\na", output.written());
    }
    {
        var keys = [_]u8{ 'x', 13, 'y' };
        var output = std.Io.Writer.Allocating.init(allocator);
        defer output.deinit();
        var input = std.Io.Reader.fixed(&keys);
        var term = termmod.Term.init(allocator, &output.writer, false, .read_write_pair, 1, &input);
        defer term.deinit();
        const typed = try term.readLineInitialText(allocator, "");
        defer allocator.free(typed);
        try std.testing.expectEqualStrings("x", typed);
    }
    {
        var keys = [_]u8{ 127, 13 };
        var output = std.Io.Writer.Allocating.init(allocator);
        defer output.deinit();
        var input = std.Io.Reader.fixed(&keys);
        var term = termmod.Term.init(allocator, &output.writer, false, .read_write_pair, 1, &input);
        defer term.deinit();
        const typed = try term.readLineInitialText(allocator, "ab");
        defer allocator.free(typed);
        try std.testing.expectEqualStrings("", typed);
    }
    {
        var keys = [_]u8{ 27, '[', 'A', 13 };
        var output = std.Io.Writer.Allocating.init(allocator);
        defer output.deinit();
        var input = std.Io.Reader.fixed(&keys);
        var term = termmod.Term.init(allocator, &output.writer, false, .read_write_pair, 1, &input);
        defer term.deinit();
        const typed = try term.readLineInitialText(allocator, "q");
        defer allocator.free(typed);
        try std.testing.expectEqualStrings("", typed);
    }
    {
        var output = std.Io.Writer.Allocating.init(allocator);
        defer output.deinit();
        var input = std.Io.Reader.fixed("");
        var term = termmod.Term.init(allocator, &output.writer, false, .read_write_pair, 1, &input);
        defer term.deinit();
        const typed = try term.readLineInitialText(allocator, "ab");
        defer allocator.free(typed);
        try std.testing.expectEqualStrings("", typed);
    }
    {
        var output = std.Io.Writer.Allocating.init(allocator);
        defer output.deinit();
        var term = termmod.Term.init(allocator, &output.writer, false, .read_write_pair, 1, null);
        defer term.deinit();
        try std.testing.expectError(error.NoReader, term.readLineInitialText(allocator, ""));
    }
    {
        var keys = [_]u8{ 'x', 13 };
        var output = std.Io.Writer.Allocating.init(allocator);
        defer output.deinit();
        var input = std.Io.Reader.fixed(&keys);
        var term = termmod.Term.init(allocator, &output.writer, false, .read_write_pair, 1, &input);
        defer term.deinit();
        term.is_tty = false;
        const typed = try term.readLineInitialText(allocator, "a");
        defer allocator.free(typed);
        try std.testing.expectEqualStrings("", typed);
        try std.testing.expect(output.written().len == 0);
    }
}

fn lineEditOom(allocator: std.mem.Allocator) !void {
    var keys = [_]u8{ 'c', 13 };
    var input = std.Io.Reader.fixed(&keys);
    var buffer: [64]u8 = undefined;
    var writer = std.Io.Writer.fixed(&buffer);
    var term = termmod.Term.init(allocator, &writer, false, .read_write_pair, 1, &input);
    defer term.deinit();
    const typed = try term.readLineInitialText(allocator, "");
    allocator.free(typed);
}

test "line edit unwinds on oom" {
    termmod.setTerminalForTest(true);
    defer termmod.setTerminalForTest(null);
    try std.testing.checkAllAllocationFailures(std.testing.allocator, lineEditOom, .{});
}

test "secure line" {
    const allocator = std.testing.allocator;
    termmod.setTerminalForTest(true);
    defer termmod.setTerminalForTest(null);
    {
        var keys = [_]u8{ 's', 'e', 'c', 10 };
        var input = std.Io.Reader.fixed(&keys);
        var output = std.Io.Writer.Allocating.init(allocator);
        defer output.deinit();
        var term = termmod.Term.init(allocator, &output.writer, false, .read_write_pair, 1, &input);
        defer term.deinit();
        const line = try term.readSecureLine(allocator);
        defer allocator.free(line);
        try std.testing.expectEqualStrings("sec", line);
        try std.testing.expectEqualStrings("\n", output.written());
    }
    {
        var output = std.Io.Writer.Allocating.init(allocator);
        defer output.deinit();
        var term = termmod.Term.init(allocator, &output.writer, false, .read_write_pair, 1, null);
        defer term.deinit();
        try std.testing.expectError(error.NoReader, term.readSecureLine(allocator));
    }
    {
        var input = std.Io.Reader.fixed("");
        var output = std.Io.Writer.Allocating.init(allocator);
        defer output.deinit();
        var term = termmod.Term.init(allocator, &output.writer, false, .read_write_pair, 1, &input);
        defer term.deinit();
        term.is_tty = false;
        const line = try term.readSecureLine(allocator);
        defer allocator.free(line);
        try std.testing.expectEqualStrings("", line);
        try std.testing.expectEqual(@as(usize, 0), output.written().len);
    }
}

test "styled object builders" {
    const allocator = std.testing.allocator;
    const cyan = try console_style.style("x").cyanColor().forceStyling(true).render(allocator);
    defer allocator.free(cyan);
    try std.testing.expectEqualStrings("\x1b[36mx\x1b[0m", cyan);

    const want = try console_style.Style.init().redColor().onBlue().bold().forceStyling(true).render(allocator, "x");
    defer allocator.free(want);
    const got = try console_style.style("x").redColor().onBlue().bold().forceStyling(true).render(allocator);
    defer allocator.free(got);
    try std.testing.expectEqualStrings(want, got);

    var proxy = console_style.style("x");
    proxy = proxy.fgColor(console_style.red);
    proxy = proxy.bgColor(console_style.blue);
    proxy = proxy.attr(.bold);
    proxy = proxy.blackColor();
    proxy = proxy.redColor();
    proxy = proxy.greenColor();
    proxy = proxy.yellowColor();
    proxy = proxy.blueColor();
    proxy = proxy.magentaColor();
    proxy = proxy.cyanColor();
    proxy = proxy.whiteColor();
    proxy = proxy.color256Fg(1);
    proxy = proxy.trueColorFg(1, 2, 3);
    proxy = proxy.bright();
    proxy = proxy.onBlack();
    proxy = proxy.onRed();
    proxy = proxy.onGreen();
    proxy = proxy.onYellow();
    proxy = proxy.onBlue();
    proxy = proxy.onMagenta();
    proxy = proxy.onCyan();
    proxy = proxy.onWhite();
    proxy = proxy.onColor256(1);
    proxy = proxy.onTrueColor(1, 2, 3);
    proxy = proxy.onBright();
    proxy = proxy.bold();
    proxy = proxy.dim();
    proxy = proxy.italic();
    proxy = proxy.underlined();
    proxy = proxy.blink();
    proxy = proxy.blinkFast();
    proxy = proxy.reverse();
    proxy = proxy.hidden();
    proxy = proxy.strikethrough();
    proxy = proxy.forStdout();
    const rendered = try proxy.render(allocator);
    defer allocator.free(rendered);
    try std.testing.expect(rendered.len > 0);
}

test "env driven color and dumb" {
    switch (builtin.os.tag) {
        .windows => {},
        else => {
            _ = setenv("TERM", "xterm", 1);
            _ = termmod.isDumb();
            console_style.resetColorCache();
            _ = console_style.colorsEnabled();
            _ = unsetenv("TERM");
            console_style.resetColorCache();
            _ = console_style.colorsEnabled();
            _ = termmod.isDumb();
        },
    }
}
