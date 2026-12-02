// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

#include "console/key.h"

#include <istream>
#include <string>

namespace console {

namespace {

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
    const char prefix = read_char(reader);
    if (prefix == 0) {
        return Key{KeyKind::Escape, 0};
    }
    if (prefix == 'O') {
        return Key{csi_key(read_char(reader)), 0};
    }
    if (prefix != '[') {
        return Key{KeyKind::Unknown, 0};
    }
    std::string params;
    while (true) {
        const char ch = read_char(reader);
        if (ch == 0) {
            return Key{KeyKind::Unknown, 0};
        }
        if ((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || ch == '~') {
            if (ch == '~') {
                return Key{csi_tilde_key(params), 0};
            }
            return Key{csi_key(ch), 0};
        }
        params.push_back(ch);
    }
}

} // namespace

char read_char(std::istream &reader) {
    char value = 0;
    if (!reader.get(value)) {
        return 0;
    }
    return value;
}

std::optional<Key> read_key(std::istream &reader) {
    const char ch = read_char(reader);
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
    if (ch >= 0x20) {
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

} // namespace console
