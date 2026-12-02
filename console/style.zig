// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

//! 颜色、样式与格式化包装，语义对齐 console-rs `utils.rs`。

const std = @import("std");

pub const ColorKind = enum { named, color256, true_color };

pub const Color = struct {
    kind: ColorKind,
    index: u8 = 0,
    red: u8 = 0,
    green: u8 = 0,
    blue: u8 = 0,
};

pub const black = Color{ .kind = .named, .index = 0 };
pub const red = Color{ .kind = .named, .index = 1 };
pub const green = Color{ .kind = .named, .index = 2 };
pub const yellow = Color{ .kind = .named, .index = 3 };
pub const blue = Color{ .kind = .named, .index = 4 };
pub const magenta = Color{ .kind = .named, .index = 5 };
pub const cyan = Color{ .kind = .named, .index = 6 };
pub const white = Color{ .kind = .named, .index = 7 };

pub fn color256(index: u8) Color {
    return .{ .kind = .color256, .index = index };
}

pub fn trueColor(red_value: u8, green_value: u8, blue_value: u8) Color {
    return .{ .kind = .true_color, .red = red_value, .green = green_value, .blue = blue_value };
}

pub const Attribute = enum(u8) {
    bold = 0,
    dim = 1,
    italic = 2,
    underlined = 3,
    blink = 4,
    blink_fast = 5,
    reverse = 6,
    hidden = 7,
    strikethrough = 8,
};

pub const Style = struct {
    fg: ?Color = null,
    bg: ?Color = null,
    fg_bright: bool = false,
    bg_bright: bool = false,
    attrs: u16 = 0,
    force: ?bool = null,
    stderr: bool = false,

    pub fn init() Style {
        return .{};
    }

    pub fn fromDottedStr(spec: []const u8) Style {
        var result = Style.init();
        var iterator = std.mem.splitScalar(u8, spec, '.');
        while (iterator.next()) |part| {
            if (std.mem.eql(u8, part, "bright")) {
                result.fg_bright = true;
            } else if (std.mem.eql(u8, part, "on_bright")) {
                result.bg_bright = true;
            } else if (std.mem.startsWith(u8, part, "on_") and part.len > 3) {
                const name = part[3..];
                if (namedColor(name)) |color| {
                    result.bg = color;
                } else if (std.mem.startsWith(u8, name, "#")) {
                    if (parseTrueColor(name[1..])) |color| result.bg = color;
                } else if (std.fmt.parseInt(u8, name, 10)) |index| {
                    result.bg = color256(index);
                } else |_| {}
            } else if (attrByName(part)) |attribute| {
                result.attrs |= @as(u16, 1) << @as(u4, @intCast(@backingInt(attribute)));
            } else if (std.mem.startsWith(u8, part, "#")) {
                if (parseTrueColor(part[1..])) |color| result.fg = color;
            } else if (namedColor(part)) |color| {
                result.fg = color;
            } else if (std.fmt.parseInt(u8, part, 10)) |index| {
                result.fg = color256(index);
            } else |_| {}
        }
        return result;
    }

    pub fn fgColor(self: Style, color: Color) Style {
        var copy = self;
        copy.fg = color;
        return copy;
    }

    pub fn bgColor(self: Style, color: Color) Style {
        var copy = self;
        copy.bg = color;
        return copy;
    }

    pub fn blackColor(self: Style) Style {
        return self.fgColor(black);
    }
    pub fn redColor(self: Style) Style {
        return self.fgColor(red);
    }
    pub fn greenColor(self: Style) Style {
        return self.fgColor(green);
    }
    pub fn yellowColor(self: Style) Style {
        return self.fgColor(yellow);
    }
    pub fn blueColor(self: Style) Style {
        return self.fgColor(blue);
    }
    pub fn magentaColor(self: Style) Style {
        return self.fgColor(magenta);
    }
    pub fn cyanColor(self: Style) Style {
        return self.fgColor(cyan);
    }
    pub fn whiteColor(self: Style) Style {
        return self.fgColor(white);
    }
    pub fn color256Fg(self: Style, index: u8) Style {
        return self.fgColor(color256(index));
    }
    pub fn trueColorFg(self: Style, r: u8, g: u8, b: u8) Style {
        return self.fgColor(trueColor(r, g, b));
    }

    pub fn onBlack(self: Style) Style {
        return self.bgColor(black);
    }
    pub fn onRed(self: Style) Style {
        return self.bgColor(red);
    }
    pub fn onGreen(self: Style) Style {
        return self.bgColor(green);
    }
    pub fn onYellow(self: Style) Style {
        return self.bgColor(yellow);
    }
    pub fn onBlue(self: Style) Style {
        return self.bgColor(blue);
    }
    pub fn onMagenta(self: Style) Style {
        return self.bgColor(magenta);
    }
    pub fn onCyan(self: Style) Style {
        return self.bgColor(cyan);
    }
    pub fn onWhite(self: Style) Style {
        return self.bgColor(white);
    }
    pub fn onColor256(self: Style, index: u8) Style {
        return self.bgColor(color256(index));
    }
    pub fn onTrueColor(self: Style, r: u8, g: u8, b: u8) Style {
        return self.bgColor(trueColor(r, g, b));
    }

    pub fn bright(self: Style) Style {
        var copy = self;
        copy.fg_bright = true;
        return copy;
    }
    pub fn onBright(self: Style) Style {
        var copy = self;
        copy.bg_bright = true;
        return copy;
    }

    pub fn attr(self: Style, attribute: Attribute) Style {
        var copy = self;
        copy.attrs |= @as(u16, 1) << @as(u4, @intCast(@backingInt(attribute)));
        return copy;
    }

    pub fn bold(self: Style) Style {
        return self.attr(.bold);
    }
    pub fn dim(self: Style) Style {
        return self.attr(.dim);
    }
    pub fn italic(self: Style) Style {
        return self.attr(.italic);
    }
    pub fn underlined(self: Style) Style {
        return self.attr(.underlined);
    }
    pub fn blink(self: Style) Style {
        return self.attr(.blink);
    }
    pub fn blinkFast(self: Style) Style {
        return self.attr(.blink_fast);
    }
    pub fn reverse(self: Style) Style {
        return self.attr(.reverse);
    }
    pub fn hidden(self: Style) Style {
        return self.attr(.hidden);
    }
    pub fn strikethrough(self: Style) Style {
        return self.attr(.strikethrough);
    }

    pub fn forceStyling(self: Style, value: bool) Style {
        var copy = self;
        copy.force = value;
        return copy;
    }
    pub fn forStderr(self: Style) Style {
        var copy = self;
        copy.stderr = true;
        return copy;
    }
    pub fn forStdout(self: Style) Style {
        var copy = self;
        copy.stderr = false;
        return copy;
    }

    pub fn enabled(self: Style) bool {
        if (self.force) |value| return value;
        return if (self.stderr) colorsEnabledStderr() else colorsEnabled();
    }

    pub fn codes(self: Style, allocator: std.mem.Allocator) ![]u8 {
        var out = std.ArrayList(u8).empty;
        errdefer out.deinit(allocator);
        if (self.fg) |color| try appendColor(allocator, &out, color, self.fg_bright, true);
        if (self.bg) |color| try appendColor(allocator, &out, color, self.bg_bright, false);
        var bit: u4 = 0;
        while (bit < 9) : (bit += 1) {
            if (self.attrs & (@as(u16, 1) << bit) != 0) {
                const escape = try std.fmt.allocPrint(allocator, "\x1b[{d}m", .{bit + 1});
                defer allocator.free(escape);
                try out.appendSlice(allocator, escape);
            }
        }
        return out.toOwnedSlice(allocator);
    }

    pub fn render(self: Style, allocator: std.mem.Allocator, value: []const u8) ![]u8 {
        if (!self.enabled()) return allocator.dupe(u8, value);
        const prefix = try self.codes(allocator);
        defer allocator.free(prefix);
        if (prefix.len == 0) return allocator.dupe(u8, value);
        var out = std.ArrayList(u8).empty;
        errdefer out.deinit(allocator);
        try out.appendSlice(allocator, prefix);
        try out.appendSlice(allocator, value);
        try out.appendSlice(allocator, "\x1b[0m");
        return out.toOwnedSlice(allocator);
    }
};

fn appendColor(allocator: std.mem.Allocator, out: *std.ArrayList(u8), color: Color, bright: bool, foreground: bool) !void {
    const code = switch (color.kind) {
        .true_color => if (foreground)
            try std.fmt.allocPrint(allocator, "\x1b[38;2;{d};{d};{d}m", .{ color.red, color.green, color.blue })
        else
            try std.fmt.allocPrint(allocator, "\x1b[48;2;{d};{d};{d}m", .{ color.red, color.green, color.blue }),
        .color256 => if (foreground)
            try std.fmt.allocPrint(allocator, "\x1b[38;5;{d}m", .{color.index})
        else
            try std.fmt.allocPrint(allocator, "\x1b[48;5;{d}m", .{color.index}),
        .named => blk: {
            if (bright) {
                break :blk if (foreground)
                    try std.fmt.allocPrint(allocator, "\x1b[38;5;{d}m", .{color.index + 8})
                else
                    try std.fmt.allocPrint(allocator, "\x1b[48;5;{d}m", .{color.index + 8});
            }
            break :blk try std.fmt.allocPrint(
                allocator,
                "\x1b[{d}m",
                .{color.index + if (foreground) @as(u8, 30) else @as(u8, 40)},
            );
        },
    };
    defer allocator.free(code);
    try out.appendSlice(allocator, code);
}

fn namedColor(name: []const u8) ?Color {
    const names = [_]struct { []const u8, Color }{
        .{ "black", black }, .{ "red", red },         .{ "green", green }, .{ "yellow", yellow },
        .{ "blue", blue },   .{ "magenta", magenta }, .{ "cyan", cyan },   .{ "white", white },
    };
    for (names) |entry| if (std.mem.eql(u8, entry[0], name)) return entry[1];
    return null;
}

fn attrByName(name: []const u8) ?Attribute {
    const names = [_]struct { []const u8, Attribute }{
        .{ "bold", .bold },             .{ "dim", .dim },       .{ "italic", .italic },
        .{ "underlined", .underlined }, .{ "blink", .blink },   .{ "blink_fast", .blink_fast },
        .{ "reverse", .reverse },       .{ "hidden", .hidden }, .{ "strikethrough", .strikethrough },
    };
    for (names) |entry| if (std.mem.eql(u8, entry[0], name)) return entry[1];
    return null;
}

fn parseHex(value: []const u8) ?u8 {
    if (value.len != 2) return null;
    return std.fmt.parseInt(u8, value, 16) catch null;
}

fn parseTrueColor(hex: []const u8) ?Color {
    if (hex.len != 6) return null;
    const r = parseHex(hex[0..2]) orelse return null;
    const g = parseHex(hex[2..4]) orelse return null;
    const b = parseHex(hex[4..6]) orelse return null;
    return trueColor(r, g, b);
}

pub const StyledObject = struct {
    style: Style,
    value: []const u8,

    pub fn fgColor(self: StyledObject, color: Color) StyledObject {
        return .{ .style = self.style.fgColor(color), .value = self.value };
    }

    pub fn bgColor(self: StyledObject, color: Color) StyledObject {
        return .{ .style = self.style.bgColor(color), .value = self.value };
    }

    pub fn attr(self: StyledObject, attribute: Attribute) StyledObject {
        return .{ .style = self.style.attr(attribute), .value = self.value };
    }

    pub fn color256Fg(self: StyledObject, index: u8) StyledObject {
        return .{ .style = self.style.color256Fg(index), .value = self.value };
    }

    pub fn trueColorFg(self: StyledObject, r: u8, g: u8, b: u8) StyledObject {
        return .{ .style = self.style.trueColorFg(r, g, b), .value = self.value };
    }

    pub fn onColor256(self: StyledObject, index: u8) StyledObject {
        return .{ .style = self.style.onColor256(index), .value = self.value };
    }

    pub fn onTrueColor(self: StyledObject, r: u8, g: u8, b: u8) StyledObject {
        return .{ .style = self.style.onTrueColor(r, g, b), .value = self.value };
    }

    pub fn blackColor(self: StyledObject) StyledObject {
        return .{ .style = self.style.blackColor(), .value = self.value };
    }

    pub fn redColor(self: StyledObject) StyledObject {
        return .{ .style = self.style.redColor(), .value = self.value };
    }

    pub fn greenColor(self: StyledObject) StyledObject {
        return .{ .style = self.style.greenColor(), .value = self.value };
    }

    pub fn yellowColor(self: StyledObject) StyledObject {
        return .{ .style = self.style.yellowColor(), .value = self.value };
    }

    pub fn blueColor(self: StyledObject) StyledObject {
        return .{ .style = self.style.blueColor(), .value = self.value };
    }

    pub fn magentaColor(self: StyledObject) StyledObject {
        return .{ .style = self.style.magentaColor(), .value = self.value };
    }

    pub fn cyanColor(self: StyledObject) StyledObject {
        return .{ .style = self.style.cyanColor(), .value = self.value };
    }

    pub fn whiteColor(self: StyledObject) StyledObject {
        return .{ .style = self.style.whiteColor(), .value = self.value };
    }

    pub fn bright(self: StyledObject) StyledObject {
        return .{ .style = self.style.bright(), .value = self.value };
    }

    pub fn onBlack(self: StyledObject) StyledObject {
        return .{ .style = self.style.onBlack(), .value = self.value };
    }

    pub fn onRed(self: StyledObject) StyledObject {
        return .{ .style = self.style.onRed(), .value = self.value };
    }

    pub fn onGreen(self: StyledObject) StyledObject {
        return .{ .style = self.style.onGreen(), .value = self.value };
    }

    pub fn onYellow(self: StyledObject) StyledObject {
        return .{ .style = self.style.onYellow(), .value = self.value };
    }

    pub fn onBlue(self: StyledObject) StyledObject {
        return .{ .style = self.style.onBlue(), .value = self.value };
    }

    pub fn onMagenta(self: StyledObject) StyledObject {
        return .{ .style = self.style.onMagenta(), .value = self.value };
    }

    pub fn onCyan(self: StyledObject) StyledObject {
        return .{ .style = self.style.onCyan(), .value = self.value };
    }

    pub fn onWhite(self: StyledObject) StyledObject {
        return .{ .style = self.style.onWhite(), .value = self.value };
    }

    pub fn onBright(self: StyledObject) StyledObject {
        return .{ .style = self.style.onBright(), .value = self.value };
    }

    pub fn bold(self: StyledObject) StyledObject {
        return .{ .style = self.style.bold(), .value = self.value };
    }

    pub fn dim(self: StyledObject) StyledObject {
        return .{ .style = self.style.dim(), .value = self.value };
    }

    pub fn italic(self: StyledObject) StyledObject {
        return .{ .style = self.style.italic(), .value = self.value };
    }

    pub fn underlined(self: StyledObject) StyledObject {
        return .{ .style = self.style.underlined(), .value = self.value };
    }

    pub fn blink(self: StyledObject) StyledObject {
        return .{ .style = self.style.blink(), .value = self.value };
    }

    pub fn blinkFast(self: StyledObject) StyledObject {
        return .{ .style = self.style.blinkFast(), .value = self.value };
    }

    pub fn reverse(self: StyledObject) StyledObject {
        return .{ .style = self.style.reverse(), .value = self.value };
    }

    pub fn hidden(self: StyledObject) StyledObject {
        return .{ .style = self.style.hidden(), .value = self.value };
    }

    pub fn strikethrough(self: StyledObject) StyledObject {
        return .{ .style = self.style.strikethrough(), .value = self.value };
    }

    pub fn forStdout(self: StyledObject) StyledObject {
        return .{ .style = self.style.forStdout(), .value = self.value };
    }

    pub fn render(self: StyledObject, allocator: std.mem.Allocator) ![]u8 {
        return self.style.render(allocator, self.value);
    }

    pub fn forceStyling(self: StyledObject, value: bool) StyledObject {
        return .{ .style = self.style.forceStyling(value), .value = self.value };
    }

    pub fn forStderr(self: StyledObject) StyledObject {
        return .{ .style = self.style.forStderr(), .value = self.value };
    }
};

pub fn styled(value: []const u8) StyledObject {
    return .{ .style = Style.init(), .value = value };
}

pub fn style(value: []const u8) StyledObject {
    return styled(value);
}

var stdout_colors: ?bool = null;
var stderr_colors: ?bool = null;
var stdout_true: ?bool = null;
var stderr_true: ?bool = null;

fn getEnv(name: [*:0]const u8) ?[]const u8 {
    const value = std.c.getenv(name) orelse return null;
    return std.mem.span(value);
}

fn colorTerminal() bool {
    const no_color = getEnv("NO_COLOR");
    const term = getEnv("TERM");
    return no_color == null and (term == null or !std.mem.eql(u8, term.?, "dumb"));
}

fn defaultColorsEnabled() bool {
    const clicolor = getEnv("CLICOLOR") orelse "1";
    const force = getEnv("CLICOLOR_FORCE") orelse "0";
    return (colorTerminal() and !std.mem.eql(u8, clicolor, "0")) or !std.mem.eql(u8, force, "0");
}

fn defaultTrueColors() bool {
    const term = getEnv("COLORTERM") orelse "";
    return colorTerminal() and (std.mem.eql(u8, term, "truecolor") or std.mem.eql(u8, term, "24bit"));
}

pub fn colorsEnabled() bool {
    if (stdout_colors == null) stdout_colors = defaultColorsEnabled();
    return stdout_colors.?;
}

pub fn colorsEnabledStderr() bool {
    if (stderr_colors == null) stderr_colors = defaultColorsEnabled();
    return stderr_colors.?;
}

pub fn trueColorsEnabled() bool {
    if (stdout_true == null) stdout_true = defaultTrueColors();
    return stdout_true.?;
}

pub fn trueColorsEnabledStderr() bool {
    if (stderr_true == null) stderr_true = defaultTrueColors();
    return stderr_true.?;
}

pub fn setColorsEnabled(value: bool) void {
    stdout_colors = value;
}

pub fn setColorsEnabledStderr(value: bool) void {
    stderr_colors = value;
}

pub fn setTrueColorsEnabled(value: bool) void {
    stdout_true = value;
}

pub fn setTrueColorsEnabledStderr(value: bool) void {
    stderr_true = value;
}

pub fn resetColorCache() void {
    stdout_colors = null;
    stderr_colors = null;
    stdout_true = null;
    stderr_true = null;
}
