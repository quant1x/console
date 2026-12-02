// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

// 按键映射与基础输入，API 对齐 console-rs `Key`。

#pragma once
#ifndef CONSOLE_KEY_H
#define CONSOLE_KEY_H 1

#include <iosfwd>
#include <optional>
#include <string>

namespace console {

    /// 按键类别。
    enum class KeyKind {
        Unknown,
        ArrowLeft,
        ArrowRight,
        ArrowUp,
        ArrowDown,
        Enter,
        Escape,
        Backspace,
        Home,
        End,
        Tab,
        BackTab,
        Alt,
        Del,
        Shift,
        Insert,
        PageUp,
        PageDown,
        Char,
        CtrlC,
    };

    /// 一次按键。
    struct Key {
        KeyKind  kind = KeyKind::Unknown;
        char32_t ch   = 0;
    };

    /// 读取一个字符（UTF-8 解码）；EOF 返回 0。
    char32_t read_char(std::istream &reader);

    /// 把一个码点编码为 UTF-8。
    std::string encode_char(char32_t codepoint);

    /// 读取一个按键（单字符级别）；EOF 为空。
    std::optional<Key> read_key(std::istream &reader);

    /// 读取一行；去掉行尾换行。
    std::string read_line(std::istream &reader);

}  // namespace console

#endif  // CONSOLE_KEY_H
