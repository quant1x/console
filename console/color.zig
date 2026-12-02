// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

//! 终端颜色能力与样式渲染。
//!
//! spec: console/color.py。
//!
//! 分两层：能力探测（tty、NO_COLOR、TERM 等）与样式说明符渲染（含色深降级）。

const std = @import("std");

/// 着色开关，取值与命令行 `--color` 一致。
pub const ColorChoice = enum {
    auto,
    always,
    never,
};

/// 终端可表示的色深。
pub const ColorMode = enum {
    none,
    ansi16,
    ansi256,
    true_color,
};

const xterm16 = [16][3]u8{
    .{ 0, 0, 0 },       .{ 128, 0, 0 },   .{ 0, 128, 0 },   .{ 128, 128, 0 },
    .{ 0, 0, 128 },     .{ 128, 0, 128 }, .{ 0, 128, 128 }, .{ 192, 192, 192 },
    .{ 128, 128, 128 }, .{ 255, 0, 0 },   .{ 0, 255, 0 },   .{ 255, 255, 0 },
    .{ 0, 0, 255 },     .{ 255, 0, 255 }, .{ 0, 255, 255 }, .{ 255, 255, 255 },
};

const cube = [6]u8{ 0, 95, 135, 175, 215, 255 };

fn rgbTo256(r: u8, g: u8, b: u8) u8 {
    if (r == g and g == b) {
        if (r < 8) return 16;
        if (r > 248) return 231;
        const value: f64 = @as(f64, @floatFromInt(r));
        return @intFromFloat(232.0 + @round((value - 8.0) / 247.0 * 24.0));
    }
    const level = struct {
        fn of(v: u8) u8 {
            if (v < 48) return 0;
            if (v < 114) return 1;
            return (v - 35) / 40;
        }
    }.of;
    return 16 + 36 * level(r) + 6 * level(g) + level(b);
}

fn rgb256ToRgb(n: u8) [3]u8 {
    if (n < 16) return xterm16[n];
    if (n < 232) {
        const m: usize = n - 16;
        return .{ cube[m / 36], cube[(m % 36) / 6], cube[m % 6] };
    }
    const gray: u8 = 8 + (n - 232) * 10;
    return .{ gray, gray, gray };
}

fn nearest16(rgb: [3]u8) u8 {
    var best: u8 = 0;
    var best_distance: i32 = -1;
    for (xterm16, 0..) |entry, index| {
        const dr: i32 = @as(i32, rgb[0]) - @as(i32, entry[0]);
        const dg: i32 = @as(i32, rgb[1]) - @as(i32, entry[1]);
        const db: i32 = @as(i32, rgb[2]) - @as(i32, entry[2]);
        const distance = dr * dr + dg * dg + db * db;
        if (best_distance < 0 or distance < best_distance) {
            best = @intCast(index);
            best_distance = distance;
        }
    }
    return best;
}

fn sgr16(index: u8, foreground: bool) u8 {
    if (foreground) {
        return if (index >= 8) 90 + index - 8 else 30 + index;
    }
    return if (index >= 8) 100 + index - 8 else 40 + index;
}

fn fgIndex(name: []const u8) ?u8 {
    const names = [8][]const u8{ "black", "red", "green", "yellow", "blue", "magenta", "cyan", "white" };
    for (names, 0..) |candidate, index| {
        if (std.mem.eql(u8, candidate, name)) return @intCast(index);
    }
    return null;
}

fn attrBit(name: []const u8) ?u16 {
    const names = [9][]const u8{
        "bold", "dim", "italic", "underlined", "blink", "blink_fast", "reverse", "hidden", "strikethrough",
    };
    for (names, 0..) |candidate, bit| {
        if (std.mem.eql(u8, candidate, name)) return @as(u16, 1) << @intCast(bit);
    }
    return null;
}

fn parseHex2(value: []const u8) ?u8 {
    if (value.len != 2) return null;
    return std.fmt.parseInt(u8, value, 16) catch null;
}

fn parseRgb(hex: []const u8) ?[3]u8 {
    if (hex.len != 6) return null;
    const r = parseHex2(hex[0..2]) orelse return null;
    const g = parseHex2(hex[2..4]) orelse return null;
    const b = parseHex2(hex[4..6]) orelse return null;
    return .{ r, g, b };
}

const StyleSpec = struct {
    fg: u8 = 0,
    fg_set: bool = false,
    fg_256: i16 = -1,
    fg_rgb: [3]u8 = .{ 0, 0, 0 },
    fg_is_rgb: bool = false,
    fg_bright: bool = false,
    bg: u8 = 0,
    bg_set: bool = false,
    bg_256: i16 = -1,
    bg_rgb: [3]u8 = .{ 0, 0, 0 },
    bg_is_rgb: bool = false,
    bg_bright: bool = false,
    attr_bits: u16 = 0,
};

fn parseDottedStyle(spec: []const u8) StyleSpec {
    var out = StyleSpec{};
    var iterator = std.mem.splitScalar(u8, spec, '.');
    while (iterator.next()) |part| {
        if (fgIndex(part)) |index| {
            out.fg = index;
            out.fg_set = true;
            continue;
        }
        if (std.mem.eql(u8, part, "bright")) {
            out.fg_bright = true;
            continue;
        }
        if (std.mem.eql(u8, part, "on_bright")) {
            out.bg_bright = true;
            continue;
        }
        if (std.mem.startsWith(u8, part, "on_")) {
            const name = part[3..];
            if (fgIndex(name)) |index| {
                out.bg = index;
                out.bg_set = true;
            } else if (std.mem.startsWith(u8, name, "#")) {
                if (parseRgb(name[1..])) |rgb| {
                    out.bg_rgb = rgb;
                    out.bg_is_rgb = true;
                }
            } else if (std.fmt.parseInt(u8, name, 10)) |value| {
                out.bg_256 = value;
            } else |_| {}
            continue;
        }
        if (attrBit(part)) |bits| {
            out.attr_bits |= bits;
            continue;
        }
        if (std.mem.startsWith(u8, part, "#")) {
            if (parseRgb(part[1..])) |rgb| {
                out.fg_rgb = rgb;
                out.fg_is_rgb = true;
            }
            continue;
        }
        if (std.fmt.parseInt(u8, part, 10)) |value| {
            out.fg_256 = value;
        } else |_| {}
    }
    return out;
}

fn allocCode(allocator: std.mem.Allocator, code: u8) ![]u8 {
    return std.fmt.allocPrint(allocator, "{d}", .{code});
}

fn fgParam(allocator: std.mem.Allocator, spec: StyleSpec, mode: ColorMode) !?[]u8 {
    if (spec.fg_is_rgb) {
        const rgb = spec.fg_rgb;
        return switch (mode) {
            .true_color => try std.fmt.allocPrint(allocator, "38;2;{d};{d};{d}", .{ rgb[0], rgb[1], rgb[2] }),
            .ansi256 => try std.fmt.allocPrint(allocator, "38;5;{d}", .{rgbTo256(rgb[0], rgb[1], rgb[2])}),
            else => try allocCode(allocator, sgr16(nearest16(rgb), true)),
        };
    }
    if (spec.fg_256 >= 0) {
        const value: u8 = @intCast(spec.fg_256);
        return switch (mode) {
            .true_color, .ansi256 => try std.fmt.allocPrint(allocator, "38;5;{d}", .{value}),
            else => try allocCode(allocator, sgr16(nearest16(rgb256ToRgb(value)), true)),
        };
    }
    if (spec.fg_set) {
        if (spec.fg_bright) {
            return switch (mode) {
                .true_color, .ansi256 => try std.fmt.allocPrint(allocator, "38;5;{d}", .{spec.fg + 8}),
                else => try allocCode(allocator, sgr16(spec.fg + 8, true)),
            };
        }
        return switch (mode) {
            .true_color, .ansi256 => try std.fmt.allocPrint(allocator, "{d}", .{30 + spec.fg}),
            else => try allocCode(allocator, sgr16(spec.fg, true)),
        };
    }
    return null;
}

fn bgParam(allocator: std.mem.Allocator, spec: StyleSpec, mode: ColorMode) !?[]u8 {
    if (spec.bg_is_rgb) {
        const rgb = spec.bg_rgb;
        return switch (mode) {
            .true_color => try std.fmt.allocPrint(allocator, "48;2;{d};{d};{d}", .{ rgb[0], rgb[1], rgb[2] }),
            .ansi256 => try std.fmt.allocPrint(allocator, "48;5;{d}", .{rgbTo256(rgb[0], rgb[1], rgb[2])}),
            else => try allocCode(allocator, sgr16(nearest16(rgb), false)),
        };
    }
    if (spec.bg_256 >= 0) {
        const value: u8 = @intCast(spec.bg_256);
        return switch (mode) {
            .true_color, .ansi256 => try std.fmt.allocPrint(allocator, "48;5;{d}", .{value}),
            else => try allocCode(allocator, sgr16(nearest16(rgb256ToRgb(value)), false)),
        };
    }
    if (spec.bg_set) {
        if (spec.bg_bright) {
            return switch (mode) {
                .true_color, .ansi256 => try std.fmt.allocPrint(allocator, "48;5;{d}", .{spec.bg + 8}),
                else => try allocCode(allocator, sgr16(spec.bg + 8, false)),
            };
        }
        return switch (mode) {
            .true_color, .ansi256 => try std.fmt.allocPrint(allocator, "{d}", .{40 + spec.bg}),
            else => try allocCode(allocator, sgr16(spec.bg, false)),
        };
    }
    return null;
}

/// 样式说明符：点分语法，无法识别的片段忽略。
pub const Style = struct {
    spec: []const u8,
    parsed: StyleSpec,

    pub fn init(spec: []const u8) Style {
        return .{ .spec = spec, .parsed = parseDottedStyle(spec) };
    }

    /// 给文本套上样式；none 模式或空文本、空说明符时原样返回。
    pub fn render(self: Style, allocator: std.mem.Allocator, text: []const u8, mode: ColorMode) ![]u8 {
        if (text.len == 0 or self.spec.len == 0 or mode == .none) {
            return allocator.dupe(u8, text);
        }

        var params: [16][]u8 = undefined;
        var count: usize = 0;
        defer {
            for (params[0..count]) |param| allocator.free(param);
        }

        if (try fgParam(allocator, self.parsed, mode)) |param| {
            params[count] = param;
            count += 1;
        }
        if (try bgParam(allocator, self.parsed, mode)) |param| {
            params[count] = param;
            count += 1;
        }
        var bit: u4 = 0;
        while (bit < 9) : (bit += 1) {
            if (self.parsed.attr_bits & (@as(u16, 1) << bit) != 0) {
                params[count] = try std.fmt.allocPrint(allocator, "{d}", .{bit + 1});
                count += 1;
            }
        }
        if (count == 0) {
            return allocator.dupe(u8, text);
        }

        var out = std.ArrayList(u8).empty;
        errdefer out.deinit(allocator);
        for (params[0..count]) |param| {
            try out.appendSlice(allocator, "\x1b[");
            try out.appendSlice(allocator, param);
            try out.append(allocator, 'm');
        }
        try out.appendSlice(allocator, text);
        try out.appendSlice(allocator, "\x1b[0m");
        return out.toOwnedSlice(allocator);
    }
};

/// 按样式说明符给文本着色。
pub fn applyAnsiStyle(allocator: std.mem.Allocator, text: []const u8, spec: []const u8, mode: ColorMode) ![]u8 {
    return Style.init(spec).render(allocator, text, mode);
}

fn lowerAscii(ch: u8) u8 {
    return if (ch >= 'A' and ch <= 'Z') ch + ('a' - 'A') else ch;
}

fn equalsIgnoreCase(a: []const u8, b: []const u8) bool {
    if (a.len != b.len) return false;
    for (a, b) |left, right| {
        if (lowerAscii(left) != lowerAscii(right)) return false;
    }
    return true;
}

fn containsIgnoreCase(haystack: []const u8, needle: []const u8) bool {
    if (needle.len == 0) return true;
    var index: usize = 0;
    while (index + needle.len <= haystack.len) : (index += 1) {
        if (equalsIgnoreCase(haystack[index .. index + needle.len], needle)) return true;
    }
    return false;
}

fn processEnv(key: []const u8) ?[]const u8 {
    return std.posix.getenv(key);
}

/// 判定目标流应使用的色深，环境变量取自进程。
pub fn detectColorMode(is_tty: bool, choice: ColorChoice) ColorMode {
    return detectColorModeWith(is_tty, choice, &processEnv);
}

/// 判定目标流应使用的色深，环境变量由 env 提供。
pub fn detectColorModeWith(
    is_tty: bool,
    choice: ColorChoice,
    env: *const fn ([]const u8) ?[]const u8,
) ColorMode {
    if (choice == .never) return .none;

    if (choice == .auto and !isForced(env)) {
        if (env("NO_COLOR")) |value| {
            if (value.len > 0) return .none;
        }
        if (env("CLICOLOR")) |value| {
            if (std.mem.eql(u8, value, "0")) return .none;
        }
        if (env("TERM")) |value| {
            if (equalsIgnoreCase(value, "dumb")) return .none;
        }
        if (!is_tty) return .none;
    }

    if (env("COLORTERM")) |value| {
        if (equalsIgnoreCase(value, "truecolor") or equalsIgnoreCase(value, "24bit")) {
            return .true_color;
        }
    }
    if (env("TERM")) |value| {
        if (containsIgnoreCase(value, "256color")) return .ansi256;
    }
    return if (choice == .always) .ansi256 else .ansi16;
}

/// 判断目标流是否应输出颜色。
pub fn colorSupported(is_tty: bool) bool {
    return detectColorMode(is_tty, .auto) != .none;
}

fn isForced(env: *const fn ([]const u8) ?[]const u8) bool {
    for ([_][]const u8{ "CLICOLOR_FORCE", "FORCE_COLOR" }) |key| {
        if (env(key)) |value| {
            if (value.len > 0 and !std.mem.eql(u8, value, "0")) return true;
        }
    }
    return false;
}

// --- tests ---

test "style rendering" {
    const allocator = std.testing.allocator;
    const cases = [_]struct { spec: []const u8, text: []const u8, mode: ColorMode, want: []const u8 }{
        .{ .spec = "red", .text = "x", .mode = .true_color, .want = "\x1b[31mx\x1b[0m" },
        .{ .spec = "green.bold", .text = "x", .mode = .true_color, .want = "\x1b[32m\x1b[1mx\x1b[0m" },
        .{ .spec = "#ff0000", .text = "x", .mode = .ansi16, .want = "\x1b[91mx\x1b[0m" },
        .{ .spec = "#ff0000", .text = "x", .mode = .ansi256, .want = "\x1b[38;5;196mx\x1b[0m" },
        .{ .spec = "on_17", .text = "x", .mode = .ansi256, .want = "\x1b[48;5;17mx\x1b[0m" },
    };
    for (cases) |case| {
        const got = try Style.init(case.spec).render(allocator, case.text, case.mode);
        defer allocator.free(got);
        try std.testing.expectEqualStrings(case.want, got);
    }
}

test "palette helpers" {
    try std.testing.expectEqual(@as(u8, 16), rgbTo256(0, 0, 0));
    try std.testing.expectEqual(@as(u8, 231), rgbTo256(255, 255, 255));
    try std.testing.expectEqual(@as(u8, 244), rgbTo256(128, 128, 128));
    try std.testing.expectEqual(@as(usize, 9), nearest16(.{ 255, 0, 0 }));
    try std.testing.expectEqual([3]u8{ 0, 0, 255 }, rgb256ToRgb(21));
    try std.testing.expectEqual(@as(u8, 91), sgr16(9, true));
}

test "detect color mode" {
    const Fake = struct {
        fn env(key: []const u8) ?[]const u8 {
            if (std.mem.eql(u8, key, "COLORTERM")) return "truecolor";
            if (std.mem.eql(u8, key, "NO_COLOR")) return "1";
            return null;
        }
        fn empty(_: []const u8) ?[]const u8 {
            return null;
        }
        fn dumb(key: []const u8) ?[]const u8 {
            if (std.mem.eql(u8, key, "TERM")) return "DUMB";
            return null;
        }
        fn color256(key: []const u8) ?[]const u8 {
            if (std.mem.eql(u8, key, "TERM")) return "xterm-256COLOR";
            return null;
        }
        fn trueColor(key: []const u8) ?[]const u8 {
            if (std.mem.eql(u8, key, "COLORTERM")) return "TRUECOLOR";
            return null;
        }
        fn clicolor(key: []const u8) ?[]const u8 {
            if (std.mem.eql(u8, key, "CLICOLOR")) return "0";
            return null;
        }
        fn force(key: []const u8) ?[]const u8 {
            if (std.mem.eql(u8, key, "FORCE_COLOR")) return "1";
            return null;
        }
        fn plainTerm(key: []const u8) ?[]const u8 {
            if (std.mem.eql(u8, key, "TERM")) return "XTERM";
            return null;
        }
    };
    try std.testing.expectEqual(ColorMode.none, detectColorModeWith(false, .auto, &Fake.env));
    try std.testing.expectEqual(ColorMode.none, detectColorModeWith(true, .never, &Fake.env));
    try std.testing.expectEqual(ColorMode.ansi256, detectColorModeWith(false, .always, &Fake.empty));
    try std.testing.expectEqual(ColorMode.ansi16, detectColorModeWith(true, .auto, &Fake.empty));
    try std.testing.expectEqual(ColorMode.none, detectColorModeWith(true, .auto, &Fake.dumb));
    try std.testing.expectEqual(ColorMode.ansi256, detectColorModeWith(true, .auto, &Fake.color256));
    try std.testing.expectEqual(ColorMode.true_color, detectColorModeWith(true, .auto, &Fake.trueColor));
    try std.testing.expectEqual(ColorMode.none, detectColorModeWith(true, .auto, &Fake.clicolor));
    try std.testing.expectEqual(ColorMode.ansi16, detectColorModeWith(false, .auto, &Fake.force));
    try std.testing.expectEqual(ColorMode.ansi16, detectColorModeWith(true, .auto, &Fake.plainTerm));
    try std.testing.expect(!containsIgnoreCase("XTERM", "256color"));
    try std.testing.expect(containsIgnoreCase("xterm-256color", "256color"));
}

test "256 palette gray and oom" {
    const allocator = std.testing.allocator;
    const styled = try Style.init("240").render(allocator, "x", .ansi16);
    defer allocator.free(styled);
    try std.testing.expect(styled.len > 0);
    try std.testing.expectEqual([3]u8{ 88, 88, 88 }, rgb256ToRgb(240));
}

fn renderOom(allocator: std.mem.Allocator) !void {
    const text = try Style.init("red.bold.on_blue").render(allocator, "x", .true_color);
    allocator.free(text);
}

test "render unwinds on allocation failure" {
    try std.testing.checkAllAllocationFailures(std.testing.allocator, renderOom, .{});
}
