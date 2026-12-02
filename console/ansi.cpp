// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

#include <array>
#include <cstdint>

#include "console/ansi.h"

namespace console {
    namespace {

        bool is_final_char(char ch) {
            const auto c = static_cast<unsigned char>(ch);
            return (c >= '@' && c <= 'Z') || (c >= '`' && c <= '~') || c == '=' || c == '>' || c == '<';
        }

        int transition(int state, char ch) {
            const auto c = static_cast<unsigned char>(ch);
            if (c == 0x1B || c == 0x9B) {
                return 12;
            }
            if (ch == '(' || ch == ')') {
                if (state == 1) {
                    return 2;
                }
                if (state == 2 || state == 4) {
                    return 4;
                }
                return 12;
            }
            if (ch == ';' || ch == ':') {
                if (state == 1 || state == 2 || state == 4) {
                    return 4;
                }
                if (state == 5 || state == 6 || state == 7 || state == 8 || state == 10) {
                    return 10;
                }
                return 12;
            }
            if (ch == '[' || ch == '#' || ch == '?') {
                if (state == 1 || state == 2 || state == 4) {
                    return 4;
                }
                return 12;
            }
            if (c >= '0' && c <= '2') {
                switch (state) {
                    case 1:
                    case 4:
                        return 5;
                    case 2:
                        return 3;
                    case 5:
                        return 6;
                    case 6:
                        return 7;
                    case 7:
                        return 8;
                    case 8:
                        return 9;
                    case 10:
                        return 5;
                    default:
                        return 12;
                }
            }
            if (c >= '3' && c <= '9') {
                switch (state) {
                    case 1:
                    case 2:
                    case 4:
                    case 10:
                        return 5;
                    case 5:
                        return 6;
                    case 6:
                        return 7;
                    case 7:
                        return 8;
                    case 8:
                        return 9;
                    default:
                        return 12;
                }
            }
            if (is_final_char(ch)) {
                switch (state) {
                    case 1:
                    case 2:
                    case 4:
                    case 5:
                    case 6:
                    case 7:
                    case 8:
                    case 10:
                        return 11;
                    default:
                        return 12;
                }
            }
            return 12;
        }

        bool is_final_state(int state) {
            return state == 3 || state == 5 || state == 6 || state == 7 || state == 8 || state == 9 || state == 11;
        }

        std::optional<std::size_t> dfa_end(std::string_view text, std::size_t start) {
            int  state = 1;
            long maybe = -1;
            for (std::size_t i = start; i < text.size(); ++i) {
                state = transition(state, text[i]);
                if (is_final_state(state)) {
                    maybe = static_cast<long>(i);
                }
                if (state == 12) {
                    break;
                }
            }
            if (maybe < 0) {
                return std::nullopt;
            }
            return static_cast<std::size_t>(maybe) + 1;
        }

        std::size_t consume_osc(std::string_view text, std::size_t start) {
            std::size_t end = start + 2;
            for (std::size_t i = start + 2; i < text.size(); ++i) {
                end = i + 1;
                if (text[i] == '\x1b') {
                    if (i + 1 < text.size() && text[i + 1] == '\\') {
                        return i + 2;
                    }
                    ++i;
                } else if (text[i] == '\x07') {
                    return end;
                }
            }
            return end;
        }

        std::size_t consume_dcs(std::string_view text, std::size_t start) {
            std::size_t end = start + 2;
            for (std::size_t i = start + 2; i < text.size(); ++i) {
                end = i + 1;
                if (text[i] == '\x1b') {
                    if (i + 1 >= text.size()) {
                        return end;
                    }
                    if (text[i + 1] == '\\') {
                        return i + 2;
                    }
                    ++i;
                } else if (static_cast<unsigned char>(text[i]) == 0x9C) {
                    return end;
                }
            }
            return end;
        }

        std::optional<std::pair<std::size_t, std::size_t>> find_ansi(std::string_view text, std::size_t start) {
            for (std::size_t i = start; i < text.size(); ++i) {
                if (text[i] == '\x1b') {
                    if (i + 1 < text.size() && text[i + 1] == ']') {
                        return std::pair{i, consume_osc(text, i)};
                    }
                    if (i + 1 < text.size() && text[i + 1] == 'P') {
                        return std::pair{i, consume_dcs(text, i)};
                    }
                    if (const auto end = dfa_end(text, i + 1); end.has_value()) {
                        return std::pair{i, *end};
                    }
                } else if (static_cast<unsigned char>(text[i]) == 0x9B) {
                    if (const auto end = dfa_end(text, i + 1); end.has_value()) {
                        return std::pair{i, *end};
                    }
                }
            }
            return std::nullopt;
        }

    }  // namespace

    AnsiCodeIterator::AnsiCodeIterator(std::string_view text) : text_(text) {
        for (std::size_t cursor = 0;;) {
            const auto found = find_ansi(text_, cursor);
            if (!found.has_value()) {
                break;
            }
            matches_.push_back(*found);
            cursor = found->second;
        }
    }

    std::optional<std::pair<std::string_view, bool>> AnsiCodeIterator::next() {
        if (pending_.has_value()) {
            const auto item = *pending_;
            pending_.reset();
            cur_ += item.first.size();
            return item;
        }
        if (index_ < matches_.size()) {
            const auto [start, end] = matches_[index_++];
            const auto text         = text_.substr(last_, start - last_);
            last_                   = end;
            const auto ansi         = text_.substr(start, end - start);
            if (text.empty()) {
                cur_ = end;
                return std::pair{ansi, true};
            }
            cur_     = start;
            pending_ = std::pair{ansi, true};
            return std::pair{text, false};
        }
        if (last_ < text_.size()) {
            const auto rest = text_.substr(last_);
            last_           = text_.size();
            cur_            = text_.size();
            return std::pair{rest, false};
        }
        return std::nullopt;
    }

    std::string_view AnsiCodeIterator::current_slice() const {
        return text_.substr(0, cur_);
    }

    std::string_view AnsiCodeIterator::rest_slice() const {
        return text_.substr(cur_);
    }

    std::string strip_ansi_codes(std::string_view text) {
        std::string      out;
        AnsiCodeIterator iterator(text);
        while (const auto item = iterator.next()) {
            if (!item->second) {
                out += item->first;
            }
        }
        return out;
    }

    WithoutAnsi::WithoutAnsi(std::string_view text) : text_(text) {
    }

    std::string WithoutAnsi::str() const {
        return strip_ansi_codes(text_);
    }

}  // namespace console
