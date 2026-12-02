// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

// 流式着色门面：`std::cout << stream::red << "x" << stream::reset`。
//
// 底层仍走 `console::Style`，色深与开关沿用 `detect_color_mode`；每个流可用
// `colorize` / `nocolorize` 独立覆盖自动判定。

#pragma once
#ifndef CONSOLE_STREAM_H
#define CONSOLE_STREAM_H 1

#include <cstdint>
#include <ostream>
#include <string_view>

namespace console::stream {

    /// 强制该流着色（忽略 tty 判定，色深仍由环境决定）。
    std::ostream &colorize(std::ostream &os);

    /// 强制该流不着色。
    std::ostream &nocolorize(std::ostream &os);

    /// 该流当前是否会输出颜色。
    bool is_colorized(std::ostream &os);

    /// 按点分样式说明符输出起始 SGR；不着色或说明符无效时不输出。
    std::ostream &style(std::ostream &os, std::string_view spec);

    /// 输出复位序列；该流不着色时不输出。
    std::ostream &reset(std::ostream &os);

    /// 输出 RGB 前景/背景起始 SGR。
    std::ostream &
    rgb(std::ostream &os, std::uint8_t red, std::uint8_t green, std::uint8_t blue, bool background = false);

    /// 输出 256 色前景/背景起始 SGR。
    std::ostream &indexed(std::ostream &os, std::uint8_t index, bool background = false);

    /// 真彩色前景，例如 `os << stream::color<255, 0, 0>`。
    template <std::uint8_t R, std::uint8_t G, std::uint8_t B>
    std::ostream &color(std::ostream &os) {
        return rgb(os, R, G, B, false);
    }

    /// 真彩色背景。
    template <std::uint8_t R, std::uint8_t G, std::uint8_t B>
    std::ostream &on_color(std::ostream &os) {
        return rgb(os, R, G, B, true);
    }

    /// 256 色前景，例如 `os << stream::color<196>`。
    template <std::uint8_t I>
    std::ostream &color(std::ostream &os) {
        return indexed(os, I, false);
    }

    /// 256 色背景。
    template <std::uint8_t I>
    std::ostream &on_color(std::ostream &os) {
        return indexed(os, I, true);
    }

    std::ostream &black(std::ostream &os);
    std::ostream &red(std::ostream &os);
    std::ostream &green(std::ostream &os);
    std::ostream &yellow(std::ostream &os);
    std::ostream &blue(std::ostream &os);
    std::ostream &magenta(std::ostream &os);
    std::ostream &cyan(std::ostream &os);
    std::ostream &white(std::ostream &os);

    std::ostream &on_black(std::ostream &os);
    std::ostream &on_red(std::ostream &os);
    std::ostream &on_green(std::ostream &os);
    std::ostream &on_yellow(std::ostream &os);
    std::ostream &on_blue(std::ostream &os);
    std::ostream &on_magenta(std::ostream &os);
    std::ostream &on_cyan(std::ostream &os);
    std::ostream &on_white(std::ostream &os);

}  // namespace console::stream

#endif  // CONSOLE_STREAM_H
