// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

#include "console/color.h"

#include <cctype>
#include <charconv>
#include <cstdlib>
#include <string>
#include <string_view>
#include <vector>

#if defined(_WIN32)
#include <io.h>
#else
#include <unistd.h>
#endif

namespace console {
namespace {

constexpr std::array<std::array<std::uint8_t, 3>, 16> kXterm16 = {{
    {{0, 0, 0}},
    {{128, 0, 0}},
    {{0, 128, 0}},
    {{128, 128, 0}},
    {{0, 0, 128}},
    {{128, 0, 128}},
    {{0, 128, 128}},
    {{192, 192, 192}},
    {{128, 128, 128}},
    {{255, 0, 0}},
    {{0, 255, 0}},
    {{255, 255, 0}},
    {{0, 0, 255}},
    {{255, 0, 255}},
    {{0, 255, 255}},
    {{255, 255, 255}},
}};

constexpr std::array<std::uint8_t, 6> kCube = {0, 95, 135, 175, 215, 255};

std::optional<int> parse_int(std::string_view value) {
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

std::optional<std::uint8_t> parse_hex2(std::string_view value) {
    unsigned parsed = 0;
    auto     result = std::from_chars(value.data(), value.data() + value.size(), parsed, 16);
    if (result.ec != std::errc{} || result.ptr != value.data() + value.size()) {
        return std::nullopt;
    }
    return static_cast<std::uint8_t>(parsed);
}

std::optional<std::array<std::uint8_t, 3>> parse_rgb(std::string_view hex) {
    if (hex.size() != 6) {
        return std::nullopt;
    }
    const auto r = parse_hex2(hex.substr(0, 2));
    const auto g = parse_hex2(hex.substr(2, 2));
    const auto b = parse_hex2(hex.substr(4, 2));
    if (!r || !g || !b) {
        return std::nullopt;
    }
    return std::array<std::uint8_t, 3>{*r, *g, *b};
}

std::uint8_t rgb_to_256(std::uint8_t r, std::uint8_t g, std::uint8_t b) {
    if (r == g && g == b) {
        if (r < 8) {
            return 16;
        }
        if (r > 248) {
            return 231;
        }
        return static_cast<std::uint8_t>(232 + static_cast<int>((static_cast<double>(r) - 8.0) / 247.0 * 24.0 + 0.5));
    }
    const auto level = [](std::uint8_t v) {
        if (v < 48) {
            return 0;
        }
        if (v < 114) {
            return 1;
        }
        return (v - 35) / 40;
    };
    return static_cast<std::uint8_t>(16 + 36 * level(r) + 6 * level(g) + level(b));
}

std::array<std::uint8_t, 3> rgb_256_to_rgb(std::uint8_t n) {
    if (n < 16) {
        return kXterm16[n];
    }
    if (n < 232) {
        const int m = static_cast<int>(n) - 16;
        return {kCube[m / 36], kCube[(m % 36) / 6], kCube[m % 6]};
    }
    const auto gray = static_cast<std::uint8_t>(8 + (static_cast<int>(n) - 232) * 10);
    return {gray, gray, gray};
}

std::uint8_t nearest_16(const std::array<std::uint8_t, 3> &rgb) {
    std::uint8_t best          = 0;
    int          best_distance = -1;
    for (std::size_t index = 0; index < kXterm16.size(); ++index) {
        const int dr       = static_cast<int>(rgb[0]) - static_cast<int>(kXterm16[index][0]);
        const int dg       = static_cast<int>(rgb[1]) - static_cast<int>(kXterm16[index][1]);
        const int db       = static_cast<int>(rgb[2]) - static_cast<int>(kXterm16[index][2]);
        const int distance = dr * dr + dg * dg + db * db;
        if (best_distance < 0 || distance < best_distance) {
            best          = static_cast<std::uint8_t>(index);
            best_distance = distance;
        }
    }
    return best;
}

std::string sgr_16(std::uint8_t index, bool foreground) {
    if (foreground) {
        return std::to_string(index >= 8 ? 90 + index - 8 : 30 + index);
    }
    return std::to_string(index >= 8 ? 100 + index - 8 : 40 + index);
}

std::optional<std::uint8_t> fg_index(std::string_view name) {
    static const std::array<std::string_view, 8> kNames = {"black", "red", "green", "yellow", "blue", "magenta", "cyan", "white"};
    for (std::size_t i = 0; i < kNames.size(); ++i) {
        if (kNames[i] == name) {
            return static_cast<std::uint8_t>(i);
        }
    }
    return std::nullopt;
}

std::optional<std::uint16_t> attr_bit(std::string_view name) {
    static const std::array<std::pair<std::string_view, std::uint16_t>, 9> kAttrs = {{
        {"bold", 1 << 0},
        {"dim", 1 << 1},
        {"italic", 1 << 2},
        {"underlined", 1 << 3},
        {"blink", 1 << 4},
        {"blink_fast", 1 << 5},
        {"reverse", 1 << 6},
        {"hidden", 1 << 7},
        {"strikethrough", 1 << 8},
    }};
    for (const auto &[attr, bits] : kAttrs) {
        if (attr == name) {
            return bits;
        }
    }
    return std::nullopt;
}

StyleSpec parse_dotted_style(std::string_view spec) {
    StyleSpec out;
    std::size_t pos = 0;
    while (true) {
        const std::size_t dot  = spec.find('.', pos);
        const auto        part = spec.substr(pos, dot == std::string_view::npos ? std::string_view::npos : dot - pos);
        if (const auto index = fg_index(part); index.has_value()) {
            out.fg     = *index;
            out.fg_set = true;
        } else if (part == "bright") {
            out.fg_bright = true;
        } else if (part == "on_bright") {
            out.bg_bright = true;
        } else if (part.size() > 3 && part.substr(0, 3) == "on_") {
            const auto name = part.substr(3);
            if (const auto index = fg_index(name); index.has_value()) {
                out.bg     = *index;
                out.bg_set = true;
            } else if (name.size() > 1 && name[0] == '#') {
                if (const auto rgb = parse_rgb(name.substr(1)); rgb.has_value()) {
                    out.bg_rgb    = *rgb;
                    out.bg_is_rgb = true;
                }
            } else if (const auto value = parse_int(name); value && *value >= 0 && *value <= 255) {
                out.bg_256 = *value;
            }
        } else if (const auto bits = attr_bit(part); bits.has_value()) {
            out.attr_bits |= *bits;
        } else if (part.size() > 1 && part[0] == '#') {
            if (const auto rgb = parse_rgb(part.substr(1)); rgb.has_value()) {
                out.fg_rgb    = *rgb;
                out.fg_is_rgb = true;
            }
        } else if (const auto value = parse_int(part); value && *value >= 0 && *value <= 255) {
            out.fg_256 = *value;
        }
        if (dot == std::string_view::npos) {
            break;
        }
        pos = dot + 1;
    }
    return out;
}

std::optional<std::string> fg_param(const StyleSpec &style, ColorMode mode) {
    if (style.fg_is_rgb) {
        const auto &rgb = style.fg_rgb;
        if (mode == ColorMode::TrueColor) {
            return "38;2;" + std::to_string(rgb[0]) + ";" + std::to_string(rgb[1]) + ";" + std::to_string(rgb[2]);
        }
        if (mode == ColorMode::Ansi256) {
            return "38;5;" + std::to_string(rgb_to_256(rgb[0], rgb[1], rgb[2]));
        }
        return sgr_16(nearest_16(rgb), true);
    }
    if (style.fg_256 >= 0) {
        if (mode == ColorMode::TrueColor || mode == ColorMode::Ansi256) {
            return "38;5;" + std::to_string(style.fg_256);
        }
        return sgr_16(nearest_16(rgb_256_to_rgb(static_cast<std::uint8_t>(style.fg_256))), true);
    }
    if (style.fg_set) {
        if (style.fg_bright) {
            if (mode == ColorMode::TrueColor || mode == ColorMode::Ansi256) {
                return "38;5;" + std::to_string(style.fg + 8);
            }
            return sgr_16(style.fg + 8, true);
        }
        if (mode == ColorMode::TrueColor || mode == ColorMode::Ansi256) {
            return std::to_string(30 + style.fg);
        }
        return sgr_16(style.fg, true);
    }
    return std::nullopt;
}

std::optional<std::string> bg_param(const StyleSpec &style, ColorMode mode) {
    if (style.bg_is_rgb) {
        const auto &rgb = style.bg_rgb;
        if (mode == ColorMode::TrueColor) {
            return "48;2;" + std::to_string(rgb[0]) + ";" + std::to_string(rgb[1]) + ";" + std::to_string(rgb[2]);
        }
        if (mode == ColorMode::Ansi256) {
            return "48;5;" + std::to_string(rgb_to_256(rgb[0], rgb[1], rgb[2]));
        }
        return sgr_16(nearest_16(rgb), false);
    }
    if (style.bg_256 >= 0) {
        if (mode == ColorMode::TrueColor || mode == ColorMode::Ansi256) {
            return "48;5;" + std::to_string(style.bg_256);
        }
        return sgr_16(nearest_16(rgb_256_to_rgb(static_cast<std::uint8_t>(style.bg_256))), false);
    }
    if (style.bg_set) {
        if (style.bg_bright) {
            if (mode == ColorMode::TrueColor || mode == ColorMode::Ansi256) {
                return "48;5;" + std::to_string(style.bg + 8);
            }
            return sgr_16(style.bg + 8, false);
        }
        if (mode == ColorMode::TrueColor || mode == ColorMode::Ansi256) {
            return std::to_string(40 + style.bg);
        }
        return sgr_16(style.bg, false);
    }
    return std::nullopt;
}

std::string lower_ascii(std::string_view text) {
    std::string out(text);
    for (auto &ch : out) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return out;
}

} // namespace

bool is_terminal(int fd) {
#if defined(_WIN32)
    return _isatty(fd) != 0;
#else
    return ::isatty(fd) != 0;
#endif
}

bool stdout_is_terminal() {
    return is_terminal(1);
}

bool stderr_is_terminal() {
    return is_terminal(2);
}

ColorMode detect_color_mode(bool is_tty, ColorChoice choice) {
    return detect_color_mode_with(is_tty, choice, [](std::string_view key) -> std::optional<std::string> {
        const std::string name(key);
        if (const char *value = std::getenv(name.c_str()); value != nullptr) {
            return std::string(value);
        }
        return std::nullopt;
    });
}

ColorMode detect_color_mode_with(bool is_tty, ColorChoice choice, const EnvLookup &env) {
    if (choice == ColorChoice::Never) {
        return ColorMode::None;
    }
    if (choice == ColorChoice::Auto) {
        bool forced = false;
        for (const std::string_view key : {"CLICOLOR_FORCE", "FORCE_COLOR"}) {
            if (const auto value = env(key); value.has_value() && !value->empty() && *value != "0") {
                forced = true;
                break;
            }
        }
        if (!forced) {
            if (const auto value = env("NO_COLOR"); value.has_value() && !value->empty()) {
                return ColorMode::None;
            }
            if (const auto value = env("CLICOLOR"); value.has_value() && *value == "0") {
                return ColorMode::None;
            }
            if (const auto value = env("TERM"); value.has_value() && *value == "dumb") {
                return ColorMode::None;
            }
            if (!is_tty) {
                return ColorMode::None;
            }
        }
    }

    if (const auto value = env("COLORTERM"); value.has_value()) {
        const std::string lower = lower_ascii(*value);
        if (lower == "truecolor" || lower == "24bit") {
            return ColorMode::TrueColor;
        }
    }
    if (const auto value = env("TERM"); value.has_value()) {
        if (lower_ascii(*value).find("256color") != std::string::npos) {
            return ColorMode::Ansi256;
        }
    }
    return choice == ColorChoice::Always ? ColorMode::Ansi256 : ColorMode::Ansi16;
}

bool color_supported(bool is_tty) {
    return detect_color_mode(is_tty, ColorChoice::Auto) != ColorMode::None;
}

Style::Style(std::string spec)
    : spec_(std::move(spec))
    , parsed_(parse_dotted_style(spec_)) {
}

const std::string &Style::spec() const {
    return spec_;
}

std::string Style::codes(ColorMode mode) const {
    if (spec_.empty() || mode == ColorMode::None) {
        return {};
    }

    std::vector<std::string> params;
    if (const auto fg = fg_param(parsed_, mode); fg.has_value()) {
        params.push_back(*fg);
    }
    if (const auto bg = bg_param(parsed_, mode); bg.has_value()) {
        params.push_back(*bg);
    }
    for (int bit = 0; bit < 9; ++bit) {
        if (parsed_.attr_bits & (1 << bit)) {
            params.push_back(std::to_string(bit + 1));
        }
    }
    if (params.empty()) {
        return {};
    }

    std::string out;
    for (const auto &param : params) {
        out += "\x1b[";
        out += param;
        out += 'm';
    }
    return out;
}

std::string Style::render(std::string_view text, ColorMode mode) const {
    if (text.empty() || spec_.empty() || mode == ColorMode::None) {
        return std::string(text);
    }
    const std::string prefix = codes(mode);
    if (prefix.empty()) {
        return std::string(text);
    }
    std::string out = prefix;
    out += text;
    out += ANSI_RESET;
    return out;
}

std::string apply_ansi_style(std::string_view text, std::string_view spec, ColorMode mode) {
    return Style(std::string(spec)).render(text, mode);
}

} // namespace console
