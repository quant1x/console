// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

// 按平台选择 emoji 或回退文本，语义对齐 console-rs `Emoji`。

#pragma once
#ifndef CONSOLE_EMOJI_H
#define CONSOLE_EMOJI_H 1

#include <ostream>
#include <string>
#include <string_view>

namespace console {

    /// 当前环境是否适合输出 emoji。
    bool wants_emoji();

    /// 带回退文本的 emoji。
    class Emoji {
    public:
        Emoji(std::string emoji, std::string fallback);

        [[nodiscard]] std::string str() const;

    private:
        std::string emoji_;
        std::string fallback_;
    };

    std::ostream &operator<<(std::ostream &os, const Emoji &emoji);

}  // namespace console

#endif  // CONSOLE_EMOJI_H
