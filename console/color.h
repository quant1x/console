// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

// 终端颜色能力与样式渲染。
//
// spec: console/color.py。

#pragma once
#ifndef CONSOLE_COLOR_H
#define CONSOLE_COLOR_H 1

#include <array>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>

namespace console {

/// 着色开关，取值与命令行 `--color` 一致。
enum class ColorChoice { Auto, Always, Never };

/// 终端可表示的色深。
enum class ColorMode { None, Ansi16, Ansi256, TrueColor };

/// 判断文件描述符是否指向终端。
bool is_terminal(int fd);

/// 判断标准输出 / 标准错误是否指向终端。
bool stdout_is_terminal();
bool stderr_is_terminal();

/// 环境变量查询：返回值不存在时为空。
using EnvLookup = std::function<std::optional<std::string>(std::string_view)>;

/// 判定目标流应使用的色深，环境变量取自进程。
ColorMode detect_color_mode(bool is_tty, ColorChoice choice = ColorChoice::Auto);

/// 判定目标流应使用的色深，环境变量由 env 提供。
ColorMode detect_color_mode_with(bool is_tty, ColorChoice choice, const EnvLookup &env);

/// 判断目标流是否应输出颜色。
bool color_supported(bool is_tty);

/// 解析后的样式说明符字段，供 Style 内部使用。
struct StyleSpec {
    std::uint8_t                fg        = 0;
    bool                        fg_set    = false;
    int                         fg_256    = -1;
    std::array<std::uint8_t, 3> fg_rgb    = {0, 0, 0};
    bool                        fg_is_rgb = false;
    bool                        fg_bright = false;
    std::uint8_t                bg        = 0;
    bool                        bg_set    = false;
    int                         bg_256    = -1;
    std::array<std::uint8_t, 3> bg_rgb    = {0, 0, 0};
    bool                        bg_is_rgb = false;
    bool                        bg_bright = false;
    std::uint16_t               attr_bits = 0;
};

/// 样式说明符：点分语法，无法识别的片段忽略。
class Style {
public:
    explicit Style(std::string spec);

    /// 原始说明符。
    const std::string &spec() const;

    /// 给文本套上样式；ColorMode::None 或空文本、空说明符时原样返回。
    std::string render(std::string_view text, ColorMode mode) const;

    /// 起始 SGR 序列（不含文本与复位）；无样式或 None 时为空。
    std::string codes(ColorMode mode) const;

private:
    struct Parsed {
        std::uint8_t             fg       = 0;
        bool                     fg_set   = false;
        int                      fg_256   = -1;
        std::array<std::uint8_t, 3> fg_rgb = {0, 0, 0};
        bool                     fg_is_rgb = false;
        bool                     fg_bright = false;
        std::uint8_t             bg       = 0;
        bool                     bg_set   = false;
        int                      bg_256   = -1;
        std::array<std::uint8_t, 3> bg_rgb = {0, 0, 0};
        bool                     bg_is_rgb = false;
        bool                     bg_bright = false;
        std::uint16_t            attr_bits = 0;
    };

    std::string spec_;
    StyleSpec   parsed_;
};

/// 按样式说明符给文本着色。
std::string apply_ansi_style(std::string_view text, std::string_view spec, ColorMode mode);

/// 统一的复位序列。
inline constexpr std::string_view ANSI_RESET = "\x1b[0m";

} // namespace console

#endif // CONSOLE_COLOR_H
