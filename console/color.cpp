// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

#include <charconv>
#include <cstdlib>
#include <optional>
#include <string>
#include <vector>

#include "console/color.h"

#if defined(_WIN32)
#include <io.h>
#else
#include <unistd.h>
#endif

namespace console {
    namespace {

        std::optional<bool> g_stdout_colors;
        std::optional<bool> g_stderr_colors;
        std::optional<bool> g_stdout_true;
        std::optional<bool> g_stderr_true;

        bool is_terminal_fd(int fd) {
#if defined(_WIN32)
            return _isatty(fd) != 0;
#else
            return ::isatty(fd) != 0;
#endif
        }

        bool color_terminal_impl(bool tty) {
            if (!tty) {
                return false;
            }
            if (std::getenv("NO_COLOR") != nullptr) {
                return false;
            }
            const char *term = std::getenv("TERM");
            return term == nullptr || std::string_view(term) != "dumb";
        }

        bool default_colors_enabled_impl(bool tty) {
            const char *clicolor = std::getenv("CLICOLOR");
            const bool  normal   = clicolor == nullptr || std::string_view(clicolor) != "0";
            const char *force    = std::getenv("CLICOLOR_FORCE");
            const bool  forced   = force != nullptr && std::string_view(force) != "0";
            return (color_terminal_impl(tty) && normal) || forced;
        }

        bool default_true_colors_impl(bool tty) {
            if (!color_terminal_impl(tty)) {
                return false;
            }
            const char *term = std::getenv("COLORTERM");
            if (term == nullptr) {
                return false;
            }
            return std::string_view(term) == "truecolor" || std::string_view(term) == "24bit";
        }

        std::optional<std::uint8_t> parse_hex2(std::string_view value) {
            unsigned parsed = 0;
            auto     result = std::from_chars(value.data(), value.data() + value.size(), parsed, 16);
            if (result.ec != std::errc{} || result.ptr != value.data() + value.size()) {
                return std::nullopt;
            }
            return static_cast<std::uint8_t>(parsed);
        }

        std::optional<Color> parse_true_color(std::string_view hex) {
            if (hex.size() != 6) {
                return std::nullopt;
            }
            const auto r = parse_hex2(hex.substr(0, 2));
            const auto g = parse_hex2(hex.substr(2, 2));
            const auto b = parse_hex2(hex.substr(4, 2));
            if (!r || !g || !b) {
                return std::nullopt;
            }
            return true_color(*r, *g, *b);
        }

        std::optional<int> parse_index(std::string_view value) {
            if (value.empty()) {
                return std::nullopt;
            }
            int  parsed = 0;
            auto result = std::from_chars(value.data(), value.data() + value.size(), parsed);
            if (result.ec != std::errc{} || result.ptr != value.data() + value.size()) {
                return std::nullopt;
            }
            return parsed;
        }

        std::optional<Color> named_color(std::string_view name) {
            if (name == "black") {
                return kBlack;
            }
            if (name == "red") {
                return kRed;
            }
            if (name == "green") {
                return kGreen;
            }
            if (name == "yellow") {
                return kYellow;
            }
            if (name == "blue") {
                return kBlue;
            }
            if (name == "magenta") {
                return kMagenta;
            }
            if (name == "cyan") {
                return kCyan;
            }
            if (name == "white") {
                return kWhite;
            }
            return std::nullopt;
        }

        std::optional<Attribute> attr_by_name(std::string_view name) {
            if (name == "bold") {
                return Attribute::Bold;
            }
            if (name == "dim") {
                return Attribute::Dim;
            }
            if (name == "italic") {
                return Attribute::Italic;
            }
            if (name == "underlined") {
                return Attribute::Underlined;
            }
            if (name == "blink") {
                return Attribute::Blink;
            }
            if (name == "blink_fast") {
                return Attribute::BlinkFast;
            }
            if (name == "reverse") {
                return Attribute::Reverse;
            }
            if (name == "hidden") {
                return Attribute::Hidden;
            }
            if (name == "strikethrough") {
                return Attribute::Strikethrough;
            }
            return std::nullopt;
        }

        std::string color_code(const Color &color, bool bright, bool foreground) {
            if (color.kind == Color::Kind::TrueColor) {
                return foreground ? "\x1b[38;2;" + std::to_string(color.red) + ";" + std::to_string(color.green) + ";" +
                                        std::to_string(color.blue) + "m"
                                  : "\x1b[48;2;" + std::to_string(color.red) + ";" + std::to_string(color.green) + ";" +
                                        std::to_string(color.blue) + "m";
            }
            if (color.kind == Color::Kind::Color256) {
                return foreground ? "\x1b[38;5;" + std::to_string(color.index) + "m"
                                  : "\x1b[48;5;" + std::to_string(color.index) + "m";
            }
            if (foreground) {
                return bright ? "\x1b[38;5;" + std::to_string(color.index + 8) + "m"
                              : "\x1b[" + std::to_string(color.index + 30) + "m";
            }
            return bright ? "\x1b[48;5;" + std::to_string(color.index + 8) + "m"
                          : "\x1b[" + std::to_string(color.index + 40) + "m";
        }

    }  // namespace

    Style Style::from_dotted_str(std::string_view spec) {
        Style       style;
        std::size_t pos = 0;
        while (true) {
            const std::size_t dot = spec.find('.', pos);
            const auto part = spec.substr(pos, dot == std::string_view::npos ? std::string_view::npos : dot - pos);
            if (part == "bright") {
                style.fg_bright_ = true;
            } else if (part == "on_bright") {
                style.bg_bright_ = true;
            } else if (part.size() > 3 && part.substr(0, 3) == "on_") {
                const auto name = part.substr(3);
                if (const auto color = named_color(name); color.has_value()) {
                    style.bg_     = *color;
                    style.has_bg_ = true;
                } else if (name.size() > 1 && name[0] == '#') {
                    if (const auto color = parse_true_color(name.substr(1)); color.has_value()) {
                        style.bg_     = *color;
                        style.has_bg_ = true;
                    }
                } else if (const auto index = parse_index(name); index.has_value() && *index >= 0 && *index <= 255) {
                    style.bg_     = console::color256(static_cast<std::uint8_t>(*index));
                    style.has_bg_ = true;
                }
            } else if (const auto attr = attr_by_name(part); attr.has_value()) {
                style.attrs_ |= static_cast<std::uint16_t>(1U << static_cast<unsigned>(*attr));
            } else if (part.size() > 1 && part[0] == '#') {
                if (const auto color = parse_true_color(part.substr(1)); color.has_value()) {
                    style.fg_     = *color;
                    style.has_fg_ = true;
                }
            } else if (const auto color = named_color(part); color.has_value()) {
                style.fg_     = *color;
                style.has_fg_ = true;
            } else if (const auto index = parse_index(part); index.has_value() && *index >= 0 && *index <= 255) {
                style.fg_     = console::color256(static_cast<std::uint8_t>(*index));
                style.has_fg_ = true;
            }
            if (dot == std::string_view::npos) {
                break;
            }
            pos = dot + 1;
        }
        return style;
    }

    Style Style::fg(Color color) const {
        Style copy   = *this;
        copy.fg_     = color;
        copy.has_fg_ = true;
        return copy;
    }

    Style Style::bg(Color color) const {
        Style copy   = *this;
        copy.bg_     = color;
        copy.has_bg_ = true;
        return copy;
    }

    Style Style::black() const {
        return fg(kBlack);
    }
    Style Style::red() const {
        return fg(kRed);
    }
    Style Style::green() const {
        return fg(kGreen);
    }
    Style Style::yellow() const {
        return fg(kYellow);
    }
    Style Style::blue() const {
        return fg(kBlue);
    }
    Style Style::magenta() const {
        return fg(kMagenta);
    }
    Style Style::cyan() const {
        return fg(kCyan);
    }
    Style Style::white() const {
        return fg(kWhite);
    }
    Style Style::color256(std::uint8_t index) const {
        return fg(console::color256(index));
    }
    Style Style::true_color(std::uint8_t red, std::uint8_t green, std::uint8_t blue) const {
        return fg(console::true_color(red, green, blue));
    }
    Style Style::on_black() const {
        return bg(kBlack);
    }
    Style Style::on_red() const {
        return bg(kRed);
    }
    Style Style::on_green() const {
        return bg(kGreen);
    }
    Style Style::on_yellow() const {
        return bg(kYellow);
    }
    Style Style::on_blue() const {
        return bg(kBlue);
    }
    Style Style::on_magenta() const {
        return bg(kMagenta);
    }
    Style Style::on_cyan() const {
        return bg(kCyan);
    }
    Style Style::on_white() const {
        return bg(kWhite);
    }
    Style Style::on_color256(std::uint8_t index) const {
        return bg(console::color256(index));
    }
    Style Style::on_true_color(std::uint8_t red, std::uint8_t green, std::uint8_t blue) const {
        return bg(console::true_color(red, green, blue));
    }

    Style Style::bright() const {
        Style copy      = *this;
        copy.fg_bright_ = true;
        return copy;
    }

    Style Style::on_bright() const {
        Style copy      = *this;
        copy.bg_bright_ = true;
        return copy;
    }

    Style Style::attr(Attribute attribute) const {
        Style copy = *this;
        copy.attrs_ |= static_cast<std::uint16_t>(1U << static_cast<unsigned>(attribute));
        return copy;
    }

    Style Style::bold() const {
        return attr(Attribute::Bold);
    }
    Style Style::dim() const {
        return attr(Attribute::Dim);
    }
    Style Style::italic() const {
        return attr(Attribute::Italic);
    }
    Style Style::underlined() const {
        return attr(Attribute::Underlined);
    }
    Style Style::blink() const {
        return attr(Attribute::Blink);
    }
    Style Style::blink_fast() const {
        return attr(Attribute::BlinkFast);
    }
    Style Style::reverse() const {
        return attr(Attribute::Reverse);
    }
    Style Style::hidden() const {
        return attr(Attribute::Hidden);
    }
    Style Style::strikethrough() const {
        return attr(Attribute::Strikethrough);
    }

    Style Style::force_styling(bool value) const {
        Style copy      = *this;
        copy.has_force_ = true;
        copy.force_     = value;
        return copy;
    }

    Style Style::for_stderr() const {
        Style copy   = *this;
        copy.stderr_ = true;
        return copy;
    }

    Style Style::for_stdout() const {
        Style copy   = *this;
        copy.stderr_ = false;
        return copy;
    }

    StyledObject Style::apply_to(std::string value) const {
        return StyledObject(*this, std::move(value));
    }

    std::string Style::codes() const {
        std::string out;
        if (has_fg_) {
            out += color_code(fg_, fg_bright_, true);
        }
        if (has_bg_) {
            out += color_code(bg_, bg_bright_, false);
        }
        for (int bit = 0; bit < 9; ++bit) {
            if ((attrs_ & (1U << bit)) != 0) {
                out += "\x1b[" + std::to_string(bit + 1) + "m";
            }
        }
        return out;
    }

    bool Style::enabled() const {
        if (has_force_) {
            return force_;
        }
        return stderr_ ? colors_enabled_stderr() : colors_enabled();
    }

    std::string Style::render(std::string_view value) const {
        if (!enabled()) {
            return std::string(value);
        }
        const std::string prefix = codes();
        if (prefix.empty()) {
            return std::string(value);
        }
        std::string out = prefix;
        out += value;
        out += "\x1b[0m";
        return out;
    }

    StyledObject::StyledObject(Style style, std::string value) : style_(style), value_(std::move(value)) {
    }

    StyledObject StyledObject::force_styling(bool value) const {
        return StyledObject(style_.force_styling(value), value_);
    }

    StyledObject StyledObject::for_stderr() const {
        return StyledObject(style_.for_stderr(), value_);
    }

    StyledObject StyledObject::for_stdout() const {
        return StyledObject(style_.for_stdout(), value_);
    }

    StyledObject StyledObject::fg(Color color) const {
        return StyledObject(style_.fg(color), value_);
    }

    StyledObject StyledObject::bg(Color color) const {
        return StyledObject(style_.bg(color), value_);
    }

    StyledObject StyledObject::attr(Attribute attribute) const {
        return StyledObject(style_.attr(attribute), value_);
    }

    StyledObject StyledObject::color256(std::uint8_t index) const {
        return StyledObject(style_.color256(index), value_);
    }

    StyledObject StyledObject::true_color(std::uint8_t red, std::uint8_t green, std::uint8_t blue) const {
        return StyledObject(style_.true_color(red, green, blue), value_);
    }

    StyledObject StyledObject::on_color256(std::uint8_t index) const {
        return StyledObject(style_.on_color256(index), value_);
    }

    StyledObject StyledObject::on_true_color(std::uint8_t red, std::uint8_t green, std::uint8_t blue) const {
        return StyledObject(style_.on_true_color(red, green, blue), value_);
    }

    StyledObject StyledObject::black() const {
        return StyledObject(style_.black(), value_);
    }

    StyledObject StyledObject::red() const {
        return StyledObject(style_.red(), value_);
    }

    StyledObject StyledObject::green() const {
        return StyledObject(style_.green(), value_);
    }

    StyledObject StyledObject::yellow() const {
        return StyledObject(style_.yellow(), value_);
    }

    StyledObject StyledObject::blue() const {
        return StyledObject(style_.blue(), value_);
    }

    StyledObject StyledObject::magenta() const {
        return StyledObject(style_.magenta(), value_);
    }

    StyledObject StyledObject::cyan() const {
        return StyledObject(style_.cyan(), value_);
    }

    StyledObject StyledObject::white() const {
        return StyledObject(style_.white(), value_);
    }

    StyledObject StyledObject::bright() const {
        return StyledObject(style_.bright(), value_);
    }

    StyledObject StyledObject::on_black() const {
        return StyledObject(style_.on_black(), value_);
    }

    StyledObject StyledObject::on_red() const {
        return StyledObject(style_.on_red(), value_);
    }

    StyledObject StyledObject::on_green() const {
        return StyledObject(style_.on_green(), value_);
    }

    StyledObject StyledObject::on_yellow() const {
        return StyledObject(style_.on_yellow(), value_);
    }

    StyledObject StyledObject::on_blue() const {
        return StyledObject(style_.on_blue(), value_);
    }

    StyledObject StyledObject::on_magenta() const {
        return StyledObject(style_.on_magenta(), value_);
    }

    StyledObject StyledObject::on_cyan() const {
        return StyledObject(style_.on_cyan(), value_);
    }

    StyledObject StyledObject::on_white() const {
        return StyledObject(style_.on_white(), value_);
    }

    StyledObject StyledObject::on_bright() const {
        return StyledObject(style_.on_bright(), value_);
    }

    StyledObject StyledObject::bold() const {
        return StyledObject(style_.bold(), value_);
    }

    StyledObject StyledObject::dim() const {
        return StyledObject(style_.dim(), value_);
    }

    StyledObject StyledObject::italic() const {
        return StyledObject(style_.italic(), value_);
    }

    StyledObject StyledObject::underlined() const {
        return StyledObject(style_.underlined(), value_);
    }

    StyledObject StyledObject::blink() const {
        return StyledObject(style_.blink(), value_);
    }

    StyledObject StyledObject::blink_fast() const {
        return StyledObject(style_.blink_fast(), value_);
    }

    StyledObject StyledObject::reverse() const {
        return StyledObject(style_.reverse(), value_);
    }

    StyledObject StyledObject::hidden() const {
        return StyledObject(style_.hidden(), value_);
    }

    StyledObject StyledObject::strikethrough() const {
        return StyledObject(style_.strikethrough(), value_);
    }

    std::string StyledObject::str() const {
        return style_.render(value_);
    }

    std::ostream &operator<<(std::ostream &os, const StyledObject &styled) {
        os << styled.str();
        return os;
    }

    StyledObject style(std::string value) {
        return Style().apply_to(std::move(value));
    }

    bool colors_enabled() {
        if (!g_stdout_colors.has_value()) {
            g_stdout_colors = default_colors_enabled_impl(is_terminal_fd(1));
        }
        return *g_stdout_colors;
    }

    bool colors_enabled_stderr() {
        if (!g_stderr_colors.has_value()) {
            g_stderr_colors = default_colors_enabled_impl(is_terminal_fd(2));
        }
        return *g_stderr_colors;
    }

    bool true_colors_enabled() {
        if (!g_stdout_true.has_value()) {
            g_stdout_true = default_true_colors_impl(is_terminal_fd(1));
        }
        return *g_stdout_true;
    }

    bool true_colors_enabled_stderr() {
        if (!g_stderr_true.has_value()) {
            g_stderr_true = default_true_colors_impl(is_terminal_fd(2));
        }
        return *g_stderr_true;
    }

    void set_colors_enabled(bool value) {
        g_stdout_colors = value;
    }
    void set_colors_enabled_stderr(bool value) {
        g_stderr_colors = value;
    }
    void set_true_colors_enabled(bool value) {
        g_stdout_true = value;
    }
    void set_true_colors_enabled_stderr(bool value) {
        g_stderr_true = value;
    }

    namespace detail {

        bool color_terminal(bool tty) {
            return color_terminal_impl(tty);
        }

        bool default_colors_enabled(bool tty) {
            return default_colors_enabled_impl(tty);
        }

        bool default_true_colors(bool tty) {
            return default_true_colors_impl(tty);
        }

        void reset_color_cache() {
            g_stdout_colors.reset();
            g_stderr_colors.reset();
            g_stdout_true.reset();
            g_stderr_true.reset();
        }

    }  // namespace detail

}  // namespace console
