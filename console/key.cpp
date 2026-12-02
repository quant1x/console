// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

#include <istream>
#include <string>

#include "console/key.h"

namespace console {

    namespace {

        /// 解码一个多字节 UTF-8 序列的剩余部分；非法序列返回 U+FFFD。
        char32_t decode_utf8(std::istream &reader, unsigned char first) {
            int      extra     = 0;
            char32_t codepoint = 0;
            if ((first & 0xE0) == 0xC0) {
                extra     = 1;
                codepoint = first & 0x1F;
            } else if ((first & 0xF0) == 0xE0) {
                extra     = 2;
                codepoint = first & 0x0F;
            } else if ((first & 0xF8) == 0xF0) {
                extra     = 3;
                codepoint = first & 0x07;
            } else {
                return 0xFFFD;
            }
            for (int index = 0; index < extra; ++index) {
                char next = 0;
                if (!reader.get(next)) {
                    return 0xFFFD;
                }
                const auto byte = static_cast<unsigned char>(next);
                if ((byte & 0xC0) != 0x80) {
                    return 0xFFFD;
                }
                codepoint = (codepoint << 6) | (byte & 0x3F);
            }
            return codepoint;
        }

        /// 把一个码点编码为 UTF-8。
        std::string encode_utf8(char32_t codepoint) {
            std::string out;
            if (codepoint < 0x80) {
                out.push_back(static_cast<char>(codepoint));
            } else if (codepoint < 0x800) {
                out.push_back(static_cast<char>(0xC0 | (codepoint >> 6)));
                out.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
            } else if (codepoint < 0x10000) {
                out.push_back(static_cast<char>(0xE0 | (codepoint >> 12)));
                out.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
                out.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
            } else {
                out.push_back(static_cast<char>(0xF0 | (codepoint >> 18)));
                out.push_back(static_cast<char>(0x80 | ((codepoint >> 12) & 0x3F)));
                out.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
                out.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
            }
            return out;
        }

        KeyKind csi_key(char ch) {
            switch (ch) {
                case 'A':
                    return KeyKind::ArrowUp;
                case 'B':
                    return KeyKind::ArrowDown;
                case 'C':
                    return KeyKind::ArrowRight;
                case 'D':
                    return KeyKind::ArrowLeft;
                case 'H':
                    return KeyKind::Home;
                case 'F':
                    return KeyKind::End;
                case 'Z':
                    return KeyKind::BackTab;
                default:
                    return KeyKind::Unknown;
            }
        }

        KeyKind csi_tilde_key(const std::string &params) {
            if (params == "1" || params == "7") {
                return KeyKind::Home;
            }
            if (params == "4" || params == "8") {
                return KeyKind::End;
            }
            if (params == "2") {
                return KeyKind::Insert;
            }
            if (params == "3") {
                return KeyKind::Del;
            }
            if (params == "5") {
                return KeyKind::PageUp;
            }
            if (params == "6") {
                return KeyKind::PageDown;
            }
            return KeyKind::Unknown;
        }

        Key read_escape(std::istream &reader) {
            const char32_t prefix = read_char(reader);
            if (prefix == 0) {
                return Key{KeyKind::Escape, 0};
            }
            if (prefix == 'O') {
                return Key{csi_key(static_cast<char>(read_char(reader))), 0};
            }
            if (prefix != '[') {
                return Key{KeyKind::Unknown, 0};
            }
            std::string params;
            while (true) {
                const char32_t ch = read_char(reader);
                if (ch == 0) {
                    return Key{KeyKind::Unknown, 0};
                }
                if ((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || ch == '~') {
                    if (ch == '~') {
                        return Key{csi_tilde_key(params), 0};
                    }
                    return Key{csi_key(static_cast<char>(ch)), 0};
                }
                // ESC 参数只可能是 ASCII；越界部分按低 8 位截断。
                params.push_back(static_cast<char>(ch));
            }
        }

    }  // namespace

    char32_t read_char(std::istream &reader) {
        char first = 0;
        if (!reader.get(first)) {
            return 0;
        }
        const auto byte = static_cast<unsigned char>(first);
        if (byte < 0x80) {
            return byte;
        }
        return decode_utf8(reader, byte);
    }

    std::string encode_char(char32_t codepoint) {
        return encode_utf8(codepoint);
    }

    std::optional<Key> read_key(std::istream &reader) {
        const char32_t ch = read_char(reader);
        if (ch == 0) {
            return std::nullopt;
        }
        if (ch == '\r' || ch == '\n') {
            return Key{KeyKind::Enter, 0};
        }
        if (ch == '\x1b') {
            return read_escape(reader);
        }
        if (ch == '\x7f' || ch == '\b') {
            return Key{KeyKind::Backspace, 0};
        }
        if (ch == '\t') {
            return Key{KeyKind::Tab, 0};
        }
        if (ch == '\x03') {
            return Key{KeyKind::CtrlC, 0};
        }
        if (ch >= 0x20 && !(ch >= 0x7F && ch <= 0x9F)) {
            return Key{KeyKind::Char, ch};
        }
        return Key{KeyKind::Unknown, 0};
    }

    std::string read_line(std::istream &reader) {
        std::string line;
        std::getline(reader, line);
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        return line;
    }

}  // namespace console
