// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

#include <cctype>
#include <cstdlib>
#include <string>

#include "console/emoji.h"

namespace console {

    bool wants_emoji() {
#if defined(__APPLE__)
        return true;
#elif defined(_WIN32)
        return std::getenv("WT_SESSION") != nullptr;
#else
        const char *lang = std::getenv("LANG");
        if (lang == nullptr) {
            return false;
        }
        std::string value(lang);
        for (char &ch : value) {
            ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
        }
        return value.size() >= 5 && value.compare(value.size() - 5, 5, "UTF-8") == 0;
#endif
    }

    Emoji::Emoji(std::string emoji, std::string fallback) : emoji_(std::move(emoji)), fallback_(std::move(fallback)) {
    }

    std::string Emoji::str() const {
        return wants_emoji() ? emoji_ : fallback_;
    }

    std::ostream &operator<<(std::ostream &os, const Emoji &emoji) {
        os << emoji.str();
        return os;
    }

}  // namespace console
