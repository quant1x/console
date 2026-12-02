// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

// console 的 C++ 用例：边界行为 + 与 Python/Rust 共用的对拍语料。

#include <cstdint>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include "console/color.h"
#include "console/width.h"

namespace {

int g_failures = 0;

#define CHECK(condition)                                                              \
    do {                                                                              \
        if (!(condition)) {                                                           \
            std::cerr << __FILE__ << ':' << __LINE__ << " 失败: " #condition << '\n'; \
            ++g_failures;                                                             \
        }                                                                             \
    } while (false)

std::string hex_decode(std::string_view hex) {
    std::string out;
    out.reserve(hex.size() / 2);
    const auto nibble = [](char ch) -> int {
        if (ch >= '0' && ch <= '9') {
            return ch - '0';
        }
        if (ch >= 'a' && ch <= 'f') {
            return ch - 'a' + 10;
        }
        if (ch >= 'A' && ch <= 'F') {
            return ch - 'A' + 10;
        }
        return -1;
    };
    for (std::size_t i = 0; i + 1 < hex.size(); i += 2) {
        const int hi = nibble(hex[i]);
        const int lo = nibble(hex[i + 1]);
        CHECK(hi >= 0 && lo >= 0);
        out.push_back(static_cast<char>((hi << 4) | lo));
    }
    return out;
}

console::ColorMode case_mode(std::string_view name) {
    if (name == "none") {
        return console::ColorMode::None;
    }
    if (name == "16") {
        return console::ColorMode::Ansi16;
    }
    if (name == "256") {
        return console::ColorMode::Ansi256;
    }
    return console::ColorMode::TrueColor;
}

std::string run_case(std::string_view op, const std::string &text, std::string_view a, std::string_view b, std::string_view c) {
    if (op == "measure") {
        return std::to_string(console::measure_text_width(text));
    }
    if (op == "truncate") {
        return console::truncate_with(text, std::stoi(std::string(a)), hex_decode(b));
    }
    if (op == "pad") {
        return console::pad_and_truncate(text, std::stoi(std::string(a)), b.empty() ? '<' : b[0], c == "1");
    }
    if (op == "style") {
        return console::Style(hex_decode(a)).render(text, case_mode(b));
    }
    CHECK(false && "未知 op");
    return {};
}

void test_width() {
    using namespace console;
    CHECK(char_width(U'a') == 1);
    CHECK(char_width(U'中') == 2);
    CHECK(char_width(U'😀') == 2);
    CHECK(char_width(0x00) == 0);
    CHECK(char_width(0x1b) == 0);
    CHECK(char_width(0x0301) == 0);

    CHECK(Width{}.char_width(U'±') == 1);
    set_default_cjk(true);
    CHECK(default_cjk());
    CHECK(Width{}.char_width(U'±') == 2);
    CHECK(Width{}.str_width("±") == 2);
    set_default_cjk(false);
    CHECK(Width{}.char_width(U'±') == 1);

    const std::string red   = "\x1b[31m";
    const std::string reset = "\x1b[0m";
    CHECK(measure_text_width(red + "中文" + reset) == 4);
    CHECK(Width{}.ansi_str(red + "abc" + reset) == 3);
    CHECK(str_width("a中") == 3);

    const auto segments = ansi_segments(red + "abc" + reset);
    CHECK(segments.size() == 3);
    CHECK(segments[0].is_ansi && !segments[1].is_ansi && segments[2].is_ansi);
    CHECK(ansi_segments("\x1b").size() == 1 && !ansi_segments("\x1b")[0].is_ansi);
    CHECK(ansi_segments("\x1b[3").size() == 1 && ansi_segments("\x1b[3")[0].is_ansi);

    CHECK(ansi_slice("abcdef", 1, 4) == "bcd");
    CHECK(ansi_slice("abcdef", -3, 2) == "ab");
    CHECK(ansi_slice("abcdef", 3, 3).empty());
    CHECK(ansi_slice(red + "abc" + reset, 1, 3) == red + "bc" + reset);
    CHECK(ansi_slice("中文", 1, 3).empty());
    CHECK(ansi_slice("中文", 0, 2) == "中");

    CHECK(pad_and_truncate("abc", 5, '<', true) == "abc  ");
    CHECK(pad_and_truncate("abc", 5, '^', true) == " abc ");
    CHECK(pad_and_truncate("abc", 5, '>', true) == "  abc");
    CHECK(pad_and_truncate("abc", 3, '<', true) == "abc");
    CHECK(pad_and_truncate("abcdef", 3, '^', true) == "bcd");
    CHECK(pad_and_truncate("abcdef", 3, '>', true) == "def");
    CHECK(pad_and_truncate("abcdef", 3, '<', false) == "abcdef");
    CHECK(pad_and_truncate("abc", 0, '<', true).empty());

    CHECK(truncate("abcdef", 4) == "abc…");
    CHECK(truncate("中文标题", 5) == "中文…");
    CHECK(truncate("abcdef", 1) == "a");
    CHECK(truncate("abcdef", 0).empty());
    CHECK(truncate(red + "abcdef" + reset, 4) == red + "abc…" + reset);
    CHECK(truncate_with(red + "abcdef", 3, reset) == red + "abc" + reset);
}

void test_color() {
    using namespace console;
    CHECK(Style("").render("x", ColorMode::TrueColor) == "x");
    CHECK(Style("red").render("", ColorMode::TrueColor).empty());
    CHECK(Style("red").render("x", ColorMode::TrueColor) == "\x1b[31mx\x1b[0m");
    CHECK(Style("green.bold").render("x", ColorMode::TrueColor) == "\x1b[32m\x1b[1mx\x1b[0m");
    CHECK(Style("on_blue").render("x", ColorMode::TrueColor) == "\x1b[44mx\x1b[0m");
    CHECK(Style("bright.red").render("x", ColorMode::TrueColor) == "\x1b[38;5;9mx\x1b[0m");
    CHECK(Style("on_bright.on_green").render("x", ColorMode::TrueColor) == "\x1b[48;5;10mx\x1b[0m");
    CHECK(Style("42").render("x", ColorMode::TrueColor) == "\x1b[38;5;42mx\x1b[0m");
    CHECK(Style("#ff0000").render("x", ColorMode::TrueColor) == "\x1b[38;2;255;0;0mx\x1b[0m");
    CHECK(Style("on_#112233").render("x", ColorMode::TrueColor) == "\x1b[48;2;17;34;51mx\x1b[0m");
    CHECK(Style("bold").render("x", ColorMode::TrueColor) == "\x1b[1mx\x1b[0m");
    CHECK(Style("red.bold").render("x", ColorMode::None) == "x");

    CHECK(Style("red").render("x", ColorMode::Ansi16) == "\x1b[31mx\x1b[0m");
    CHECK(Style("bright.red").render("x", ColorMode::Ansi16) == "\x1b[91mx\x1b[0m");
    CHECK(Style("#ff0000").render("x", ColorMode::Ansi16) == "\x1b[91mx\x1b[0m");
    CHECK(Style("on_#ffffff").render("x", ColorMode::Ansi16) == "\x1b[107mx\x1b[0m");
    CHECK(Style("#ff0000").render("x", ColorMode::Ansi256) == "\x1b[38;5;196mx\x1b[0m");
    CHECK(Style("on_17").render("x", ColorMode::Ansi256) == "\x1b[48;5;17mx\x1b[0m");

    for (const std::string_view spec : {"nope", "on_300", "300", "on_x", "#12345", "on_#11223", "#gggggg"}) {
        CHECK(Style(std::string(spec)).render("x", ColorMode::TrueColor) == "x");
    }

    const auto env_of = [](std::vector<std::pair<std::string, std::string>> pairs) {
        return [pairs = std::move(pairs)](std::string_view key) -> std::optional<std::string> {
            for (const auto &[name, value] : pairs) {
                if (name == key) {
                    return value;
                }
            }
            return std::nullopt;
        };
    };
    CHECK(detect_color_mode_with(true, ColorChoice::Never, env_of({{"COLORTERM", "truecolor"}})) == ColorMode::None);
    CHECK(detect_color_mode_with(false, ColorChoice::Always, env_of({})) == ColorMode::Ansi256);
    CHECK(detect_color_mode_with(false, ColorChoice::Always, env_of({{"COLORTERM", "truecolor"}})) == ColorMode::TrueColor);
    CHECK(detect_color_mode_with(false, ColorChoice::Always, env_of({{"TERM", "xterm-256color"}})) == ColorMode::Ansi256);
    CHECK(detect_color_mode_with(false, ColorChoice::Auto, env_of({})) == ColorMode::None);
    CHECK(detect_color_mode_with(true, ColorChoice::Auto, env_of({})) == ColorMode::Ansi16);
    CHECK(detect_color_mode_with(true, ColorChoice::Auto, env_of({{"NO_COLOR", "1"}})) == ColorMode::None);
    CHECK(detect_color_mode_with(true, ColorChoice::Auto, env_of({{"NO_COLOR", ""}})) == ColorMode::Ansi16);
    CHECK(detect_color_mode_with(true, ColorChoice::Auto, env_of({{"CLICOLOR", "0"}})) == ColorMode::None);
    CHECK(detect_color_mode_with(true, ColorChoice::Auto, env_of({{"TERM", "dumb"}})) == ColorMode::None);
    CHECK(detect_color_mode_with(false, ColorChoice::Auto, env_of({{"FORCE_COLOR", "1"}})) == ColorMode::Ansi16);
    CHECK(detect_color_mode_with(false, ColorChoice::Auto, env_of({{"CLICOLOR_FORCE", "1"}})) == ColorMode::Ansi16);
    CHECK(detect_color_mode_with(false, ColorChoice::Auto, env_of({{"FORCE_COLOR", "0"}})) == ColorMode::None);
    CHECK(color_supported(true));
    CHECK(!color_supported(false));
    CHECK(apply_ansi_style("x", "red", ColorMode::TrueColor) == "\x1b[31mx\x1b[0m");
}

void test_parity(const std::string &path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        std::cerr << "无法打开对拍语料: " << path << '\n';
        ++g_failures;
        return;
    }
    std::string        line;
    int                line_no = 0;
    std::size_t        count   = 0;
    while (std::getline(in, line)) {
        ++line_no;
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.empty() || line[0] == '#') {
            continue;
        }
        std::vector<std::string_view> fields;
        std::string_view              rest(line);
        while (true) {
            const auto tab = rest.find('\t');
            if (tab == std::string_view::npos) {
                fields.push_back(rest);
                break;
            }
            fields.push_back(rest.substr(0, tab));
            rest.remove_prefix(tab + 1);
        }
        if (fields.size() != 6) {
            std::cerr << "第 " << line_no << " 行列数不对\n";
            ++g_failures;
            continue;
        }
        const auto text = hex_decode(fields[1]);
        const auto got  = run_case(fields[0], text, fields[2], fields[3], fields[4]);
        const auto want = hex_decode(fields[5]);
        if (got != want) {
            std::cerr << "第 " << line_no << " 行对拍失败: " << got << " != " << want << '\n';
            ++g_failures;
        }
        ++count;
    }
    CHECK(count > 0);
}

} // namespace

int main(int argc, char **argv) {
    test_width();
    test_color();
    if (argc > 1) {
        test_parity(argv[1]);
    } else {
        std::cerr << "缺少对拍语料路径参数\n";
        ++g_failures;
    }
    if (g_failures != 0) {
        std::cerr << g_failures << " 项失败\n";
        return 1;
    }
    std::cout << "console C++ tests passed\n";
    return 0;
}
