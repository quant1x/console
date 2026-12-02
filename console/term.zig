// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

//! 终端抽象：写入、尺寸、光标与终端特性，语义对齐 console-rs `term.rs`。

const std = @import("std");
const style_mod = @import("style.zig");
const emoji_mod = @import("emoji.zig");
const key_mod = @import("key.zig");

pub const TermTarget = enum { stdout, stderr, read_write_pair };
pub const TermFamily = enum { file, unix_term, windows_console };

var size_override: ?[2]usize = null;
var terminal_override: ?bool = null;

pub fn setTerminalSizeForTest(value: ?[2]usize) void {
    size_override = value;
}

pub fn setTerminalForTest(value: ?bool) void {
    terminal_override = value;
}

fn isTerminalFd(fd: i32) bool {
    _ = fd;
    if (terminal_override) |value| return value;
    return false;
}

fn terminalSize(fd: i32) ?[2]usize {
    _ = fd;
    return size_override;
}

fn getEnv(name: [*:0]const u8) ?[]const u8 {
    const value = std.c.getenv(name) orelse return null;
    return std.mem.span(value);
}

pub fn isDumb() bool {
    const builtin = @import("builtin");
    const fallback: []const u8 = if (builtin.os.tag == .windows) "" else "dumb";
    const value = getEnv("TERM") orelse fallback;
    return std.mem.eql(u8, value, "dumb");
}

pub fn userAttended() bool {
    return isTerminalFd(1);
}

pub fn userAttendedStderr() bool {
    return isTerminalFd(2);
}

pub const TermFeatures = struct {
    term: *const Term,

    pub fn isAttended(self: TermFeatures) bool {
        return self.term.is_tty;
    }

    pub fn colorsSupported(self: TermFeatures) bool {
        return self.isAttended() and getEnv("NO_COLOR") == null and !isDumb();
    }

    pub fn trueColorsSupported(self: TermFeatures) bool {
        const value = getEnv("COLORTERM") orelse "";
        return self.colorsSupported() and (std.mem.eql(u8, value, "truecolor") or std.mem.eql(u8, value, "24bit"));
    }

    pub fn isMsysTTY(_: TermFeatures) bool {
        return false;
    }

    pub fn wantsEmoji(self: TermFeatures) bool {
        return self.isAttended() and emoji_mod.wantsEmoji();
    }

    pub fn family(self: TermFeatures) TermFamily {
        if (!self.isAttended()) return .file;
        return switch (@import("builtin").os.tag) {
            .windows => .windows_console,
            else => .unix_term,
        };
    }
};

pub const Term = struct {
    writer: *std.Io.Writer,
    buffer: std.ArrayList(u8),
    buffered: bool,
    target_value: TermTarget,
    style_value: style_mod.Style,
    is_tty: bool,
    fd: i32,
    owner: std.mem.Allocator,
    reader: ?*std.Io.Reader = null,

    pub fn init(
        allocator: std.mem.Allocator,
        writer: *std.Io.Writer,
        buffered: bool,
        target: TermTarget,
        fd: i32,
        reader: ?*std.Io.Reader,
    ) Term {
        return .{
            .writer = writer,
            .buffer = std.ArrayList(u8).empty,
            .buffered = buffered,
            .target_value = target,
            .style_value = style_mod.Style.init(),
            .is_tty = fd >= 0 and isTerminalFd(fd),
            .fd = fd,
            .owner = allocator,
            .reader = reader,
        };
    }

    pub fn deinit(self: *Term) void {
        self.buffer.deinit(self.owner);
    }

    pub fn getStyle(self: Term) style_mod.Style {
        return self.style_value;
    }

    pub fn getTarget(self: Term) TermTarget {
        return self.target_value;
    }

    pub fn isTerm(self: Term) bool {
        return self.is_tty;
    }

    pub fn features(self: *const Term) TermFeatures {
        return .{ .term = self };
    }

    pub fn writeStr(self: *Term, text: []const u8) !void {
        if (self.buffered) {
            try self.buffer.appendSlice(self.owner, text);
            return;
        }
        try self.writer.writeAll(text);
    }

    pub fn writeLine(self: *Term, text: []const u8) !void {
        try self.writeStr(text);
        try self.writeStr("\n");
    }

    pub fn flush(self: *Term) !void {
        if (self.buffered and self.buffer.items.len > 0) {
            try self.writer.writeAll(self.buffer.items);
            self.buffer.clearRetainingCapacity();
        }
        try self.writer.flush();
    }

    pub fn sizeChecked(self: Term) ?[2]usize {
        if (self.fd < 0) return null;
        return terminalSize(self.fd);
    }

    pub fn size(self: Term) [2]usize {
        return self.sizeChecked() orelse .{ 24, 80 };
    }

    pub fn moveCursorTo(self: *Term, x: usize, y: usize) !void {
        try self.writer.print("\x1b[{d};{d}H", .{ y + 1, x + 1 });
    }

    fn moveCursor(self: *Term, n: usize, direction: u8) !void {
        if (n == 0) return;
        try self.writer.print("\x1b[{d}{c}", .{ n, direction });
    }

    pub fn moveCursorUp(self: *Term, n: usize) !void {
        return self.moveCursor(n, 'A');
    }

    pub fn moveCursorDown(self: *Term, n: usize) !void {
        return self.moveCursor(n, 'B');
    }

    pub fn moveCursorLeft(self: *Term, n: usize) !void {
        return self.moveCursor(n, 'D');
    }

    pub fn moveCursorRight(self: *Term, n: usize) !void {
        return self.moveCursor(n, 'C');
    }

    pub fn clearLine(self: *Term) !void {
        try self.writeStr("\r\x1b[2K");
    }

    pub fn clearLastLines(self: *Term, n: usize) !void {
        try self.moveCursorUp(n);
        var i: usize = 0;
        while (i < n) : (i += 1) {
            try self.clearLine();
            try self.moveCursorDown(1);
        }
        try self.moveCursorUp(n);
    }

    pub fn clearScreen(self: *Term) !void {
        try self.writeStr("\r\x1b[2J\r\x1b[H");
    }

    pub fn clearToEndOfScreen(self: *Term) !void {
        try self.writeStr("\r\x1b[0J");
    }

    pub fn clearChars(self: *Term, n: usize) !void {
        if (n == 0) return;
        try self.writer.print("\x1b[{d}D\x1b[0K", .{n});
    }

    pub fn readChar(self: *Term) !u8 {
        const reader = self.reader orelse return error.NoReader;
        return key_mod.readChar(reader);
    }

    pub fn readKey(self: *Term) !key_mod.Key {
        const reader = self.reader orelse return error.NoReader;
        return key_mod.readKey(reader);
    }

    pub fn readLine(self: *Term, allocator: std.mem.Allocator) ![]u8 {
        const reader = self.reader orelse return error.NoReader;
        return key_mod.readLine(allocator, reader);
    }

    pub fn setTitle(self: *Term, title: []const u8) !void {
        if (!self.is_tty) return;
        try self.writeStr("\x1b]0;");
        try self.writeStr(title);
        try self.writeStr("\x07");
    }

    pub fn showCursor(self: *Term) !void {
        try self.writeStr("\x1b[?25h");
    }

    pub fn hideCursor(self: *Term) !void {
        try self.writeStr("\x1b[?25l");
    }
};
