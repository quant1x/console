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
#include "console/stream.h"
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

    CHECK(Style("red").codes(ColorMode::None).empty());
    CHECK(Style("red").codes(ColorMode::TrueColor) == "\x1b[31m");
    CHECK(Style("nope").codes(ColorMode::TrueColor).empty());
    for (const std::string_view spec : {"nope", "on_300", "300", "on_x", "#12345", "on_#11223", "#gggggg"}) {
        CHECK(Style(std::string(spec)).render("x", ColorMode::TrueColor) == "x");
    }
    for (const std::string_view spec : {"12x", "on_12x", "on_-1", "-1", "on_256"}) {
        CHECK(Style(std::string(spec)).render("x", ColorMode::TrueColor) == "x");
    }
    CHECK(Style("#0g0000").render("x", ColorMode::TrueColor) == "x");
    CHECK(Style("#zz0000").render("x", ColorMode::TrueColor) == "x");
    CHECK(Style("#00zz00").render("x", ColorMode::TrueColor) == "x");
    CHECK(Style("#0000zz").render("x", ColorMode::TrueColor) == "x");
    CHECK(Style("#646465").render("x", ColorMode::Ansi256).rfind("\x1b[", 0) == 0);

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
    CHECK(detect_color_mode_with(false, ColorChoice::Auto, env_of({{"FORCE_COLOR", ""}})) == ColorMode::None);
    CHECK(detect_color_mode_with(false, ColorChoice::Auto, env_of({{"CLICOLOR_FORCE", "0"}})) == ColorMode::None);
    CHECK(detect_color_mode_with(true, ColorChoice::Auto, env_of({{"CLICOLOR", "1"}})) == ColorMode::Ansi16);
    CHECK(detect_color_mode_with(true, ColorChoice::Auto, env_of({{"COLORTERM", "24bit"}})) == ColorMode::TrueColor);
    CHECK(detect_color_mode_with(true, ColorChoice::Auto, env_of({{"COLORTERM", "kitty"}})) == ColorMode::Ansi16);
    CHECK(color_supported(true));
    CHECK(!color_supported(false));
    CHECK(apply_ansi_style("x", "red", ColorMode::TrueColor) == "\x1b[31mx\x1b[0m");
}

void test_edges() {
    using namespace console;
    CHECK(is_terminal(0) == is_terminal(0));
    CHECK(stdout_is_terminal() == is_terminal(1));
    CHECK(stderr_is_terminal() == is_terminal(2));
    CHECK(Style("red").spec() == "red");
    CHECK(detect_color_mode(true) == detect_color_mode(true));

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
    CHECK(detect_color_mode_with(true, ColorChoice::Auto, env_of({{"TERM", "XTERM"}})) == ColorMode::Ansi16);
    CHECK(detect_color_mode_with(true, ColorChoice::Auto, env_of({{"COLORTERM", "TRUECOLOR"}})) == ColorMode::TrueColor);
    CHECK(detect_color_mode_with(true, ColorChoice::Auto, env_of({{"TERM", "xterm-256COLOR"}})) == ColorMode::Ansi256);

    // 灰度与 256 色降级
    CHECK(Style("#000000").render("x", ColorMode::Ansi256) == "\x1b[38;5;16mx\x1b[0m");
    CHECK(Style("#ffffff").render("x", ColorMode::Ansi256) == "\x1b[38;5;231mx\x1b[0m");
    CHECK(Style("#646464").render("x", ColorMode::Ansi256) == "\x1b[38;5;241mx\x1b[0m");
    CHECK(Style("#646464").render("x", ColorMode::Ansi16) == "\x1b[90mx\x1b[0m");
    CHECK(Style("on_#646464").render("x", ColorMode::Ansi256) == "\x1b[48;5;241mx\x1b[0m");
    CHECK(Style("240").render("x", ColorMode::TrueColor) == "\x1b[38;5;240mx\x1b[0m");
    CHECK(Style("240").render("x", ColorMode::Ansi16).rfind("\x1b[", 0) == 0);
    CHECK(Style("1").render("x", ColorMode::Ansi16) == "\x1b[31mx\x1b[0m");
    CHECK(Style("on_240").render("x", ColorMode::Ansi16).rfind("\x1b[", 0) == 0);
    CHECK(Style("on_240").render("x", ColorMode::TrueColor) == "\x1b[48;5;240mx\x1b[0m");
    CHECK(Style("bright.red").render("x", ColorMode::Ansi256) == "\x1b[38;5;9mx\x1b[0m");
    CHECK(Style("on_bright.on_green").render("x", ColorMode::Ansi256) == "\x1b[48;5;10mx\x1b[0m");
    CHECK(Style("on_#112233").render("x", ColorMode::Ansi256) == "\x1b[48;5;17mx\x1b[0m");
    CHECK(Style("on_#112233").render("x", ColorMode::Ansi16) == "\x1b[40mx\x1b[0m");
    CHECK(Style("red").render("x", ColorMode::Ansi256) == "\x1b[31mx\x1b[0m");

    // 空片段与非法片段
    for (const std::string_view spec : {"red.", ".", "on_", "on_.", "300", "on_300"}) {
        (void)Style(std::string(spec)).render("x", ColorMode::TrueColor);
    }

    // 非法 UTF-8：不完整 / 非法首字节 / 非法续字节
    const std::string bad_lead("\xFF", 1);
    const std::string truncated("\xE4\xB8", 2);
    const std::string bad_cont("\xE4\x41\x41", 3);
    CHECK(measure_text_width(bad_lead) == 1);
    CHECK(measure_text_width(truncated) == 2);
    CHECK(measure_text_width(bad_cont) == 3);
    CHECK(measure_text_width("😀") == 2);

    // 覆盖 ANSI 状态机的各迁移
    const std::vector<std::string> ansi_inputs = {
        "\x1b(B",    "\x1b)",      "\x1b((",    "\x1b(",      "\x1b#8",  "\x1b?25h",
        "\x1b[;",    "\x1b[0;",    "\x1b[0;1;2;3;4;5m",       "\x1b[9m", "\x1b(0m",
        "\x1b[38;5;196m",          "\x1b\x1b",  "\x1b[0x",    "\x1b(B\x1b",
        "\x1b[0(",   "\x1b(0;",    "\x1b[0[",   "\x1b" "0",    "\x1b[0000m",
        "\x1b[9999m",               "\x1b(09",   "\x1b(00",    "\x1bm",   "\x1b(m",
        "\x1b[m",    "\x1b(0(",     "\x1b[00000m",             "\x1b(9",
        "\x1b[99999m",              "\x1b" "9",
        "\x1bR",     "\x1bZ",       "\x1b" "c",   "\x1bq",     "\x1br",   "\x1by",
        "\x1b=",     "\x1b>",       "\x1b<",       "\x1b" "f",   "\x1bn",   "\x1b" "A",
        "\x1bP",     "\x1b[(",      "\x1b(;",    "\x1b[;",    "\x1b[0;", "\x1b[00;",
        "\x1b[000;", "\x1b[0000;",  "\x1b[0;0;", "\x1b(['",   "\x1b[[",  "\x1b/",
        "\x1b:",     "\x1b;",       "\x1b[0;;",  "\x1b[0;0",  "\xC2\x9B" "31m",
        "\x1b[0;m",
    };
    for (const auto &input : ansi_inputs) {
        (void)measure_text_width(input);
        (void)ansi_slice(input, 0, 1);
        (void)ansi_segments(input);
    }

    // 字符宽度入口
    CHECK(char_width(0x110000) == 1);
    CHECK(char_width(0xD800) == 1);
    Width width;
    width.set_default_cjk(true);
    CHECK(default_cjk());
    width.set_default_cjk(false);
    CHECK(ansi_slice("abcdef", -3, 2) == "ab");
    CHECK(pad_and_truncate("\x1b[31mabcdef", 3, '>', true).size() > 0);
}

void test_stream() {
    using namespace console;
    namespace stream = console::stream;
    const ColorMode forced   = detect_color_mode(true, ColorChoice::Always);
    const std::string reset_text(ANSI_RESET);

    std::ostringstream plain;
    CHECK(!stream::is_colorized(plain));
    stream::style(plain, "red");
    stream::reset(plain);
    CHECK(plain.str().empty());

    std::ostringstream styled;
    CHECK(&stream::colorize(styled) == &styled);
    CHECK(stream::is_colorized(styled));
    styled << stream::red << "x" << stream::reset;
    CHECK(styled.str() == Style("red").render("x", forced));

    std::ostringstream template_out;
    stream::colorize(template_out);
    stream::color<255, 0, 0>(template_out);
    template_out << "x";
    stream::on_color<17, 34, 51>(template_out);
    stream::reset(template_out);
    CHECK(template_out.str() == Style("#ff0000").codes(forced) + "x" +
                                    Style("on_#112233").codes(forced) + reset_text);

    std::ostringstream indexed_out;
    stream::colorize(indexed_out);
    stream::color<42>(indexed_out);
    indexed_out << "x";
    stream::on_color<17>(indexed_out);
    stream::reset(indexed_out);
    CHECK(indexed_out.str() ==
          Style("42").codes(forced) + "x" + Style("on_17").codes(forced) + reset_text);

    std::ostringstream runtime;
    stream::colorize(runtime);
    stream::rgb(runtime, 255, 0, 0, false);
    stream::rgb(runtime, 17, 34, 51, true);
    stream::indexed(runtime, 42, false);
    stream::indexed(runtime, 17, true);
    CHECK(runtime.str() == Style("#ff0000").codes(forced) + Style("on_#112233").codes(forced) +
                               Style("42").codes(forced) + Style("on_17").codes(forced));

    std::ostringstream applied;
    stream::colorize(applied);
    stream::style(applied, "green.bold");
    stream::style(applied, "");
    stream::style(applied, "nope");
    CHECK(applied.str() == Style("green.bold").codes(forced));

    using Fn = std::ostream &(*)(std::ostream &);
    struct Named {
        const char *spec;
        Fn          fn;
    };
    const Named foreground[] = {
        {"black", &stream::black},   {"red", &stream::red},     {"green", &stream::green},
        {"yellow", &stream::yellow}, {"blue", &stream::blue},   {"magenta", &stream::magenta},
        {"cyan", &stream::cyan},     {"white", &stream::white},
    };
    for (const auto &entry : foreground) {
        std::ostringstream os;
        stream::colorize(os);
        os << entry.fn;
        CHECK(os.str() == Style(entry.spec).codes(forced));
    }
    const Named background[] = {
        {"on_black", &stream::on_black},     {"on_red", &stream::on_red},         {"on_green", &stream::on_green},
        {"on_yellow", &stream::on_yellow},   {"on_blue", &stream::on_blue},       {"on_magenta", &stream::on_magenta},
        {"on_cyan", &stream::on_cyan},       {"on_white", &stream::on_white},
    };
    for (const auto &entry : background) {
        std::ostringstream os;
        stream::colorize(os);
        os << entry.fn;
        CHECK(os.str() == Style(entry.spec).codes(forced));
    }

    std::ostringstream left;
    std::ostringstream right;
    stream::colorize(left);
    CHECK(stream::is_colorized(left));
    CHECK(!stream::is_colorized(right));
    CHECK(&stream::nocolorize(left) == &left);
    CHECK(!stream::is_colorized(left));
    left << stream::red;
    CHECK(left.str().empty());

    (void)stream::is_colorized(std::cout);
    (void)stream::is_colorized(std::cerr);
    (void)stream::is_colorized(std::clog);
}

void test_parity(const std::string &path) {    std::ifstream in(path, std::ios::binary);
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
    test_edges();
    test_stream();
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
