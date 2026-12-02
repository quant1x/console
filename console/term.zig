// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

//! 终端抽象：写入、尺寸、光标与终端特性，语义对齐 console-rs `term.rs`。

const std = @import("std");
const builtin = @import("builtin");
const style_mod = @import("style.zig");
const emoji_mod = @import("emoji.zig");
const key_mod = @import("key.zig");
const width_mod = @import("width.zig");
const echo_mod = @import("echo.zig");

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

const win = struct {
    const HANDLE = *anyopaque;
    const COORD = extern struct { x: i16, y: i16 };
    const SMALL_RECT = extern struct { left: i16, top: i16, right: i16, bottom: i16 };
    const CONSOLE_SCREEN_BUFFER_INFO = extern struct {
        size: COORD,
        cursor: COORD,
        attributes: u16,
        window: SMALL_RECT,
        maximum: COORD,
    };
    extern "kernel32" fn GetStdHandle(which: u32) callconv(.winapi) ?HANDLE;
    extern "kernel32" fn GetConsoleMode(handle: HANDLE, mode: *u32) callconv(.winapi) c_int;
    extern "kernel32" fn GetConsoleScreenBufferInfo(handle: HANDLE, info: *CONSOLE_SCREEN_BUFFER_INFO) callconv(.winapi) c_int;
};

fn windowsHandle(fd: i32) ?win.HANDLE {
    const which: u32 = if (fd == 2) @bitCast(@as(i32, -12)) else @bitCast(@as(i32, -11));
    return win.GetStdHandle(which);
}

fn isTerminalFd(fd: i32) bool {
    if (terminal_override) |value| return value;
    if (builtin.os.tag == .windows) {
        const handle = windowsHandle(fd) orelse return false;
        var mode: u32 = 0;
        return win.GetConsoleMode(handle, &mode) != 0;
    }
    return false;
}

fn terminalSize(fd: i32) ?[2]usize {
    if (size_override) |value| return value;
    if (builtin.os.tag == .windows) {
        const handle = windowsHandle(fd) orelse return null;
        var info: win.CONSOLE_SCREEN_BUFFER_INFO = undefined;
        if (win.GetConsoleScreenBufferInfo(handle, &info) == 0) return null;
        const rows: usize = @intCast(info.window.bottom - info.window.top + 1);
        const columns: usize = @intCast(info.window.right - info.window.left + 1);
        return .{ rows, columns };
    }
    return null;
}

fn getEnv(name: [*:0]const u8) ?[]const u8 {
    const value = std.c.getenv(name) orelse return null;
    return std.mem.span(value);
}

pub fn isDumb() bool {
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

    /// 读取一个字符；非终端返回 NotATerminal，回车返回 '\n'。
    pub fn readChar(self: *Term) !u21 {
        if (!self.is_tty) return error.NotATerminal;
        while (true) {
            const key = try self.readKey();
            switch (key.kind) {
                .char => return key.ch,
                .enter => return '\n',
                else => {},
            }
        }
    }

    /// 读取一个按键；非终端返回 unknown。
    pub fn readKey(self: *Term) !key_mod.Key {
        if (!self.is_tty) return .{ .kind = .unknown };
        const reader = self.reader orelse return error.NoReader;
        return key_mod.readKey(reader);
    }

    /// 读取一个按键（raw）；本实现不把 Ctrl-C 转成信号，与 readKey 等价。
    pub fn readKeyRaw(self: *Term) !key_mod.Key {
        return self.readKey();
    }

    /// 读取一行；非终端返回空串。
    pub fn readLine(self: *Term, allocator: std.mem.Allocator) ![]u8 {
        return self.readLineInitialText(allocator, "");
    }

    /// 带初始文本读取一行，返回初始文本之后新输入的文本。
    ///
    /// 初始文本不可退格删除；非终端直接返回空串，与 console-rs 一致。
    pub fn readLineInitialText(self: *Term, allocator: std.mem.Allocator, initial: []const u8) ![]u8 {
        if (!self.is_tty) return allocator.alloc(u8, 0);
        try self.writeStr(initial);
        var typed = std.ArrayList(u8).empty;
        errdefer typed.deinit(allocator);
        while (true) {
            const key = self.readKey() catch |err| switch (err) {
                error.EndOfStream => break,
                else => return err,
            };
            switch (key.kind) {
                .backspace => {
                    if (typed.items.len > 0) {
                        var start = typed.items.len - 1;
                        while (start > 0 and (typed.items[start] & 0xC0) == 0x80) start -= 1;
                        const codepoint = std.unicode.utf8Decode(typed.items[start..]) catch 0xFFFD;
                        typed.shrinkRetainingCapacity(start);
                        try self.clearChars(width_mod.charWidth(codepoint));
                    }
                    try self.flush();
                },
                .char => {
                    var encoded: [4]u8 = undefined;
                    const encoded_len = std.unicode.utf8Encode(key.ch, &encoded) catch 0;
                    try typed.appendSlice(allocator, encoded[0..encoded_len]);
                    try self.writeStr(encoded[0..encoded_len]);
                    try self.flush();
                },
                .enter => {
                    try self.writeStr("\n");
                    try self.writeStr(initial);
                    break;
                },
                else => {},
            }
        }
        return typed.toOwnedSlice(allocator);
    }

    /// 无回显读取一行；非终端返回空串。
    pub fn readSecureLine(self: *Term, allocator: std.mem.Allocator) ![]u8 {
        if (!self.is_tty) return allocator.alloc(u8, 0);
        const reader = self.reader orelse return error.NoReader;
        echo_mod.disable();
        defer echo_mod.restore();
        const line = try key_mod.readLine(allocator, reader);
        try self.writeLine("");
        return line;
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
