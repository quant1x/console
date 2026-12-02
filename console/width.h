// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

// 终端列宽、截断与补白，语义对齐 console-rs `utils.rs`。

#pragma once
#ifndef CONSOLE_WIDTH_H
#define CONSOLE_WIDTH_H 1

#include <optional>
#include <string>
#include <string_view>

namespace console {

    /// 补白对齐方向。
    enum class Alignment { Left, Center, Right };

    /// 测可见列宽；可打印 ASCII 直接取字节数。
    int measure_text_width(std::string_view text);

    /// 按显示宽度截断，保留 ANSI 并在尾部追加 tail。
    std::string truncate_str(std::string_view text, int width, std::string_view tail);

    /// 按列宽补空格；超宽时按 truncate 标记截断。
    std::string
    pad_str(std::string_view text, int width, Alignment align, std::optional<std::string_view> truncate = std::nullopt);

    /// 按列宽补指定字符；超宽时按 truncate 标记截断。
    std::string
    pad_str_with(std::string_view text, int width, Alignment align, std::optional<std::string_view> truncate, char pad);

}  // namespace console

#endif  // CONSOLE_WIDTH_H
