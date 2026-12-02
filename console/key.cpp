// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

#include "console/key.h"

#include <istream>
#include <string>

namespace console {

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
        return Key{KeyKind::Escape, 0};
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
    if (ch >= 0x20 && ch != '\x7f') {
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
