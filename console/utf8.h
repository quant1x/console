// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

// UTF-8 编解码的最小实现：只覆盖宽度测量与切片需要的路径，非法字节按 U+FFFD 处理。

#pragma once
#ifndef CONSOLE_UTF8_H
#define CONSOLE_UTF8_H 1

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace console::utf8 {

    inline std::vector<char32_t> decode(std::string_view text) {
        std::vector<char32_t> out;
        out.reserve(text.size());
        std::size_t i = 0;
        while (i < text.size()) {
            const auto lead = static_cast<unsigned char>(text[i]);
            if (lead < 0x80) {
                out.push_back(lead);
                ++i;
                continue;
            }
            std::size_t length = 0;
            char32_t    cp     = 0;
            if ((lead & 0xE0) == 0xC0) {
                length = 2;
                cp     = lead & 0x1F;
            } else if ((lead & 0xF0) == 0xE0) {
                length = 3;
                cp     = lead & 0x0F;
            } else if ((lead & 0xF8) == 0xF0) {
                length = 4;
                cp     = lead & 0x07;
            } else {
                out.push_back(0xFFFD);
                ++i;
                continue;
            }
            if (i + length > text.size()) {
                out.push_back(0xFFFD);
                ++i;
                continue;
            }
            bool valid = true;
            for (std::size_t k = 1; k < length; ++k) {
                const auto byte = static_cast<unsigned char>(text[i + k]);
                if ((byte & 0xC0) != 0x80) {
                    valid = false;
                    break;
                }
                cp = (cp << 6) | (byte & 0x3F);
            }
            if (!valid) {
                out.push_back(0xFFFD);
                ++i;
                continue;
            }
            out.push_back(cp);
            i += length;
        }
        return out;
    }

    inline std::string encode(char32_t cp) {
        std::string out;
        if (cp < 0x80) {
            out.push_back(static_cast<char>(cp));
        } else if (cp < 0x800) {
            out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else if (cp < 0x10000) {
            out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else {
            out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        }
        return out;
    }

}  // namespace console::utf8

#endif  // CONSOLE_UTF8_H
