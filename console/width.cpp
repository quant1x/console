// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

#include <cstdint>
#include <string>
#include <vector>

#include "console/ansi.h"
#include "console/unicode_width_tables.h"
#include "console/width.h"

namespace console {
    namespace {

        const unicode_width::Range *find_range(char32_t cp) {
            std::size_t lo = 0;
            std::size_t hi = std::size(unicode_width::kWidths);
            while (lo < hi) {
                const std::size_t mid = lo + (hi - lo) / 2;
                if (unicode_width::kWidths[mid].last < cp) {
                    lo = mid + 1;
                } else {
                    hi = mid;
                }
            }
            if (lo < std::size(unicode_width::kWidths) && unicode_width::kWidths[lo].first <= cp) {
                return &unicode_width::kWidths[lo];
            }
            return nullptr;
        }

        int char_width(char32_t cp) {
            if (const auto *range = find_range(cp); range != nullptr) {
                return range->width;
            }
            return 1;
        }

        // 解一个码点并返回消耗的字节数；非法字节按 U+FFFD 计。
        char32_t next_codepoint(std::string_view text, std::size_t &index) {
            const auto  lead   = static_cast<unsigned char>(text[index]);
            std::size_t length = 1;
            char32_t    cp     = 0xFFFD;
            if (lead < 0x80) {
                cp = lead;
            } else if ((lead & 0xE0) == 0xC0) {
                length = 2;
                cp     = lead & 0x1F;
            } else if ((lead & 0xF0) == 0xE0) {
                length = 3;
                cp     = lead & 0x0F;
            } else if ((lead & 0xF8) == 0xF0) {
                length = 4;
                cp     = lead & 0x07;
            }
            if (length > 1) {
                if (index + length > text.size()) {
                    index += 1;
                    return 0xFFFD;
                }
                for (std::size_t k = 1; k < length; ++k) {
                    const auto byte = static_cast<unsigned char>(text[index + k]);
                    if ((byte & 0xC0) != 0x80) {
                        index += 1;
                        return 0xFFFD;
                    }
                    cp = (cp << 6) | (byte & 0x3F);
                }
            }
            index += length;
            return cp;
        }

        int str_width(std::string_view text) {
            int         total     = 0;
            bool        join_next = false;
            std::size_t index     = 0;
            while (index < text.size()) {
                const char32_t cp = next_codepoint(text, index);
                if (join_next) {
                    join_next = false;
                    continue;
                }
                if (cp == 0x200D) {
                    join_next = true;
                    continue;
                }
                total += char_width(cp);
            }
            return total;
        }

        std::size_t cut_index(std::string_view text, int budget) {
            int         columns       = 0;
            std::size_t cluster_start = 0;
            bool        joins_next    = false;
            std::size_t index         = 0;
            while (index < text.size()) {
                const std::size_t start = index;
                const char32_t    cp    = next_codepoint(text, index);
                const bool        keeps = start == cluster_start || joins_next || char_width(cp) == 0;
                joins_next              = cp == 0x200D;
                if (keeps) {
                    continue;
                }
                const int cluster_width = str_width(text.substr(cluster_start, start - cluster_start));
                if (columns + cluster_width > budget) {
                    return cluster_start;
                }
                columns += cluster_width;
                cluster_start = start;
            }
            return cluster_start;
        }

    }  // namespace

    int measure_text_width(std::string_view text) {
        bool printable = true;
        for (const char ch : text) {
            const auto byte = static_cast<unsigned char>(ch);
            if (byte < 0x20 || byte > 0x7E) {
                printable = false;
                break;
            }
        }
        if (printable) {
            return static_cast<int>(text.size());
        }
        int              total = 0;
        AnsiCodeIterator iterator(text);
        while (const auto item = iterator.next()) {
            if (!item->second) {
                total += str_width(item->first);
            }
        }
        return total;
    }

    std::string truncate_str(std::string_view text, int width, std::string_view tail) {
        if (measure_text_width(text) <= width) {
            return std::string(text);
        }
        AnsiCodeIterator iterator(text);
        int              length = 0;
        std::string      result;
        bool             active     = false;
        const int        tail_width = measure_text_width(tail);
        while (const auto item = iterator.next()) {
            if (item->second) {
                if (active) {
                    result += item->first;
                }
                continue;
            }
            if (active) {
                continue;
            }
            const int budget = width - tail_width;
            if (str_width(item->first) + length > budget) {
                const auto current   = iterator.current_slice();
                const int  remaining = budget - length;
                const auto cut       = current.size() - item->first.size() + cut_index(item->first, remaining);
                result               = std::string(current.substr(0, cut)) + std::string(tail);
                active               = true;
            }
            length += str_width(item->first);
        }
        return result;
    }

    std::string pad_str(std::string_view text, int width, Alignment align, std::optional<std::string_view> truncate) {
        return pad_str_with(text, width, align, truncate, ' ');
    }

    std::string pad_str_with(
        std::string_view text, int width, Alignment align, std::optional<std::string_view> truncate, char pad) {
        const int columns = measure_text_width(text);
        if (columns >= width) {
            if (!truncate.has_value()) {
                return std::string(text);
            }
            return truncate_str(text, width, *truncate);
        }
        const int pad_width = char_width(static_cast<char32_t>(static_cast<unsigned char>(pad)));
        const int unit      = pad_width > 0 ? pad_width : 1;
        const int diff      = (width - columns) / unit;
        int       left      = 0;
        int       right     = diff;
        if (align == Alignment::Right) {
            left  = diff;
            right = 0;
        } else if (align == Alignment::Center) {
            left  = diff / 2;
            right = diff - left;
        }
        std::string out;
        out.append(static_cast<std::size_t>(left), pad);
        out += text;
        out.append(static_cast<std::size_t>(right), pad);
        return out;
    }

}  // namespace console
