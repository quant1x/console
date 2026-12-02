// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

#include "console/width.h"

#include <atomic>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "console/unicode_width_tables.h"
#include "console/utf8.h"

namespace console {
namespace {

std::atomic<bool> g_cjk_wide{false};

const unicode_width::Range *find_width_range(char32_t cp) {
    std::size_t lo  = 0;
    std::size_t hi  = std::size(unicode_width::kWidths);
    while (lo < hi) {
        const std::size_t mid = lo + (hi - lo) / 2;
        if (unicode_width::kWidths[mid].last < cp) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    if (lo < std::size(unicode_width::kWidths) && unicode_width::kWidths[lo].first <= cp &&
        cp <= unicode_width::kWidths[lo].last) {
        return &unicode_width::kWidths[lo];
    }
    return nullptr;
}

// ANSI 状态机，与 Python spec 的 `_transition` 一一对应。
constexpr int kAnsiStart = 0;
constexpr int kAnsiS1    = 1;
constexpr int kAnsiS2    = 2;
constexpr int kAnsiS3    = 3;
constexpr int kAnsiS4    = 4;
constexpr int kAnsiS5    = 5;
constexpr int kAnsiS6    = 6;
constexpr int kAnsiS7    = 7;
constexpr int kAnsiS8    = 8;
constexpr int kAnsiS9    = 9;
constexpr int kAnsiS10   = 10;
constexpr int kAnsiS11   = 11;
constexpr int kAnsiTrap  = 12;

bool is_final_state(int state) {
    switch (state) {
    case kAnsiS3:
    case kAnsiS5:
    case kAnsiS6:
    case kAnsiS7:
    case kAnsiS8:
    case kAnsiS9:
    case kAnsiS11:
        return true;
    default:
        return false;
    }
}

bool is_final_char(char32_t cp) {
    return (cp >= U'A' && cp <= U'P') || cp == U'R' || cp == U'Z' || cp == U'c' || cp == U'q' || cp == U'r' ||
           cp == U'y' || cp == U'=' || cp == U'>' || cp == U'<' || (cp >= U'f' && cp <= U'n');
}

int transition(int state, char32_t cp) {
    if (cp == 0x1B || cp == 0x9B) {
        return state == kAnsiStart ? kAnsiS1 : kAnsiTrap;
    }
    if (cp == U'(' || cp == U')') {
        if (state == kAnsiS1) {
            return kAnsiS2;
        }
        if (state == kAnsiS2 || state == kAnsiS4) {
            return kAnsiS4;
        }
        return kAnsiTrap;
    }
    if (cp == U';') {
        if (state == kAnsiS1 || state == kAnsiS2 || state == kAnsiS4) {
            return kAnsiS4;
        }
        if (state == kAnsiS5 || state == kAnsiS6 || state == kAnsiS7 || state == kAnsiS8 || state == kAnsiS10) {
            return kAnsiS10;
        }
        return kAnsiTrap;
    }
    if (cp == U'[' || cp == U'#' || cp == U'?') {
        if (state == kAnsiS1 || state == kAnsiS2 || state == kAnsiS4) {
            return kAnsiS4;
        }
        return kAnsiTrap;
    }
    if (cp >= U'0' && cp <= U'2') {
        switch (state) {
        case kAnsiS1:
        case kAnsiS4:
            return kAnsiS5;
        case kAnsiS2:
            return kAnsiS3;
        case kAnsiS5:
            return kAnsiS6;
        case kAnsiS6:
            return kAnsiS7;
        case kAnsiS7:
            return kAnsiS8;
        case kAnsiS8:
            return kAnsiS9;
        case kAnsiS10:
            return kAnsiS5;
        default:
            return kAnsiTrap;
        }
    }
    if (cp >= U'3' && cp <= U'9') {
        switch (state) {
        case kAnsiS1:
        case kAnsiS2:
        case kAnsiS4:
        case kAnsiS10:
            return kAnsiS5;
        case kAnsiS5:
            return kAnsiS6;
        case kAnsiS6:
            return kAnsiS7;
        case kAnsiS7:
            return kAnsiS8;
        case kAnsiS8:
            return kAnsiS9;
        default:
            return kAnsiTrap;
        }
    }
    if (is_final_char(cp)) {
        switch (state) {
        case kAnsiS1:
        case kAnsiS2:
        case kAnsiS4:
        case kAnsiS5:
        case kAnsiS6:
        case kAnsiS7:
        case kAnsiS8:
        case kAnsiS10:
            return kAnsiS11;
        default:
            return kAnsiTrap;
        }
    }
    return kAnsiTrap;
}

std::optional<std::size_t> match_ansi(const std::vector<char32_t> &cps, std::size_t start) {
    int         state      = kAnsiStart;
    std::size_t maybe_end  = 0;
    bool        has_end    = false;
    for (std::size_t i = start; i < cps.size(); ++i) {
        state = transition(state, cps[i]);
        if (is_final_state(state)) {
            maybe_end = i + 1;
            has_end   = true;
        }
        if (state == kAnsiTrap) {
            break;
        }
    }
    if (!has_end) {
        return std::nullopt;
    }
    return maybe_end;
}

} // namespace

int char_width(char32_t cp, bool cjk) {
    if (const auto *range = find_width_range(cp); range != nullptr) {
        return cjk ? range->width_cjk : range->width;
    }
    return 1;
}

int str_width(std::string_view text, bool cjk) {
    int total = 0;
    for (const char32_t cp : utf8::decode(text)) {
        total += char_width(cp, cjk);
    }
    return total;
}

void set_default_cjk(bool is_cjk) {
    g_cjk_wide.store(is_cjk);
}

bool default_cjk() {
    return g_cjk_wide.load();
}

void Width::set_default_cjk(bool is_cjk) const {
    console::set_default_cjk(is_cjk);
}

int Width::char_width(char32_t cp) const {
    return console::char_width(cp, g_cjk_wide.load());
}

int Width::str_width(std::string_view text) const {
    return console::str_width(text, g_cjk_wide.load());
}

int Width::ansi_str(std::string_view text) const {
    return measure_text_width(text);
}

std::vector<AnsiSegment> ansi_segments(std::string_view text) {
    const auto cps = utf8::decode(text);
    std::vector<std::size_t> offsets(cps.size() + 1, 0);
    for (std::size_t i = 0; i < cps.size(); ++i) {
        offsets[i + 1] = offsets[i] + utf8::encode(cps[i]).size();
    }

    std::vector<AnsiSegment> out;
    std::size_t              visible_start = 0;
    std::size_t              i             = 0;
    while (i < cps.size()) {
        if (cps[i] == 0x1B || cps[i] == 0x9B) {
            if (const auto end = match_ansi(cps, i); end.has_value()) {
                if (i > visible_start) {
                    out.push_back({std::string(text.substr(offsets[visible_start], offsets[i] - offsets[visible_start])), false});
                }
                out.push_back({std::string(text.substr(offsets[i], offsets[*end] - offsets[i])), true});
                visible_start = *end;
                i             = *end;
                continue;
            }
        }
        ++i;
    }
    if (visible_start < cps.size()) {
        out.push_back({std::string(text.substr(offsets[visible_start])), false});
    }
    return out;
}

int measure_text_width(std::string_view text) {
    int total = 0;
    for (const auto &segment : ansi_segments(text)) {
        if (!segment.is_ansi) {
            total += str_width(segment.text, g_cjk_wide.load());
        }
    }
    return total;
}

std::string ansi_slice(std::string_view text, int start, int end) {
    if (start < 0) {
        start = 0;
    }
    if (end <= start) {
        return {};
    }

    std::string out;
    int         column = 0;
    for (const auto &segment : ansi_segments(text)) {
        if (segment.is_ansi) {
            out += segment.text;
            continue;
        }
        for (const char32_t cp : utf8::decode(segment.text)) {
            const int width = Width{}.char_width(cp);
            if (start <= column && column + width <= end) {
                out += utf8::encode(cp);
            }
            column += width;
            if (column > end) {
                break;
            }
        }
        if (column > end) {
            break;
        }
    }
    return out;
}

std::string pad_and_truncate(std::string_view text, int width, char align, bool truncate) {
    if (width <= 0) {
        return {};
    }
    std::string value(text);
    int         cols = measure_text_width(value);
    if (cols == width) {
        return value;
    }
    if (cols > width) {
        if (!truncate) {
            return value;
        }
        int start_col = 0;
        if (align == '^') {
            start_col = (cols - width) / 2;
        } else if (align == '>') {
            start_col = cols - width;
        }
        start_col = start_col < 0 ? 0 : start_col;
        value     = ansi_slice(value, start_col, start_col + width);
        cols      = measure_text_width(value);
    }

    const int pad   = width - cols;
    int       left  = 0;
    int       right = 0;
    if (align == '^') {
        left  = pad / 2;
        right = pad - left;
    } else if (align == '>') {
        left = pad;
    } else {
        right = pad;
    }
    std::string out;
    out.reserve(static_cast<std::size_t>(left + right) + value.size());
    out.append(static_cast<std::size_t>(left), ' ');
    out += value;
    out.append(static_cast<std::size_t>(right), ' ');
    return out;
}

std::string truncate(std::string_view text, int width) {
    return truncate_with(text, width, "…");
}

std::string truncate_with(std::string_view text, int width, std::string_view ellipsis) {
    if (width <= 0) {
        return {};
    }
    if (measure_text_width(text) <= width) {
        return std::string(text);
    }
    const int ellipsis_width = measure_text_width(ellipsis);
    std::string out;
    if (ellipsis_width >= width) {
        out = ansi_slice(text, 0, width);
    } else {
        out = ansi_slice(text, 0, width - ellipsis_width);
        out.append(ellipsis);
    }
    if (out.find("\x1b[") != std::string::npos &&
        (out.size() < 4 || out.compare(out.size() - 4, 4, "\x1b[0m") != 0)) {
        out += "\x1b[0m";
    }
    return out;
}

} // namespace console
