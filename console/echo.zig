// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

//! 标准输入回显开关（平台相关）。
//!
//! 需要真实终端才能生效，无法纳入自动化行覆盖；`scripts/zig_coverage.py`
//! 不统计本文件。行为与 console-rs `read_secure` 一致：失败时静默不改终端。

const std = @import("std");
const builtin = @import("builtin");

const win = struct {
    const HANDLE = *anyopaque;
    extern "kernel32" fn GetStdHandle(which: u32) callconv(.winapi) ?HANDLE;
    extern "kernel32" fn GetConsoleMode(handle: HANDLE, mode: *u32) callconv(.winapi) c_int;
    extern "kernel32" fn SetConsoleMode(handle: HANDLE, mode: u32) callconv(.winapi) c_int;
};

const STD_INPUT_HANDLE: u32 = @bitCast(@as(i32, -10));
const ENABLE_ECHO_INPUT: u32 = 0x0004;

var posix_saved: std.posix.termios = undefined;
var posix_active = false;
var win_handle: ?win.HANDLE = null;
var win_mode: u32 = 0;

/// 关闭标准输入回显。
pub fn disable() void {
    if (builtin.os.tag == .windows) {
        const handle = win.GetStdHandle(STD_INPUT_HANDLE) orelse return;
        var mode: u32 = 0;
        if (win.GetConsoleMode(handle, &mode) == 0) return;
        win_handle = handle;
        win_mode = mode;
        _ = win.SetConsoleMode(handle, mode & ~ENABLE_ECHO_INPUT);
        return;
    }
    const attrs = std.posix.tcgetattr(std.posix.STDIN_FILENO) catch return;
    var updated = attrs;
    updated.lflag.ECHO = false;
    std.posix.tcsetattr(std.posix.STDIN_FILENO, .NOW, updated) catch return;
    posix_saved = attrs;
    posix_active = true;
}

/// 恢复标准输入回显。
pub fn restore() void {
    if (builtin.os.tag == .windows) {
        if (win_handle) |handle| {
            _ = win.SetConsoleMode(handle, win_mode);
            win_handle = null;
        }
        return;
    }
    if (posix_active) {
        std.posix.tcsetattr(std.posix.STDIN_FILENO, .NOW, posix_saved) catch {};
        posix_active = false;
    }
}
