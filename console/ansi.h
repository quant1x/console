// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

// ANSI 序列识别与剥离，语义对齐 console-rs `ansi.rs`。

#pragma once
#ifndef CONSOLE_ANSI_H
#define CONSOLE_ANSI_H 1

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace console {

    /// 遍历字符串中的 ANSI 片段与普通文本。
    class AnsiCodeIterator {
    public:
        explicit AnsiCodeIterator(std::string_view text);

        /// 下一个片段；第二项为是否为 ANSI。
        std::optional<std::pair<std::string_view, bool>> next();

        /// 当前片段之前的字符串。
        [[nodiscard]] std::string_view current_slice() const;

        /// 从当前片段到末尾的字符串。
        [[nodiscard]] std::string_view rest_slice() const;

    private:
        std::string_view                                 text_;
        std::vector<std::pair<std::size_t, std::size_t>> matches_;
        std::size_t                                      index_ = 0;
        std::size_t                                      last_  = 0;
        std::size_t                                      cur_   = 0;
        std::optional<std::pair<std::string_view, bool>> pending_;
    };

    /// 移除字符串中的 ANSI 序列。
    std::string strip_ansi_codes(std::string_view text);

    /// 只输出非 ANSI 部分的包装。
    class WithoutAnsi {
    public:
        explicit WithoutAnsi(std::string_view text);

        [[nodiscard]] std::string str() const;

    private:
        std::string_view text_;
    };

}  // namespace console

#endif  // CONSOLE_ANSI_H
