// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

// console 的 C++ 用例：console-rs 契约 + 共享对拍语料。

#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include "console/ansi.h"
#include "console/color.h"
#include "console/emoji.h"
#include "console/key.h"
#include "console/stream.h"
#include "console/term.h"
#include "console/width.h"

namespace {

    int g_failures = 0;

    void set_env(const char *name, const char *value) {
#if defined(_WIN32)
        _putenv_s(name, value);
#else
        setenv(name, value, 1);
#endif
    }

    void unset_env(const char *name) {
#if defined(_WIN32)
        _putenv_s(name, "");
#else
        unsetenv(name);
#endif
    }

#define CHECK(condition)                                                              \
    do {                                                                              \
        if (!(condition)) {                                                           \
            std::cerr << __FILE__ << ':' << __LINE__ << " 失败: " #condition << '\n'; \
            ++g_failures;                                                             \
        }                                                                             \
    } while (false)

    std::string hex_decode(std::string_view hex) {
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
        std::string out;
        for (std::size_t i = 0; i + 1 < hex.size(); i += 2) {
            const int hi = nibble(hex[i]);
            const int lo = nibble(hex[i + 1]);
            CHECK(hi >= 0 && lo >= 0);
            out.push_back(static_cast<char>((hi << 4) | lo));
        }
        return out;
    }

    console::Alignment alignment_of(std::string_view name) {
        if (name == "l") {
            return console::Alignment::Left;
        }
        if (name == "c") {
            return console::Alignment::Center;
        }
        return console::Alignment::Right;
    }

    std::string
    run_case(std::string_view op, const std::string &text, std::string_view a, std::string_view b, std::string_view c) {
        if (op == "measure") {
            return std::to_string(console::measure_text_width(text));
        }
        if (op == "strip") {
            return console::strip_ansi_codes(text);
        }
        if (op == "truncate") {
            return console::truncate_str(text, std::stoi(std::string(a)), hex_decode(b));
        }
        if (op == "pad") {
            std::optional<std::string> tail;
            if (c != "-") {
                tail = hex_decode(c);
            }
            return console::pad_str(text, std::stoi(std::string(a)), alignment_of(b), tail);
        }
        if (op == "style") {
            return console::Style::from_dotted_str(hex_decode(a)).apply_to(text).force_styling(true).str();
        }
        CHECK(false && "未知 op");
        return {};
    }

    void test_ansi() {
        using namespace console;
        CHECK(strip_ansi_codes("abc") == "abc");
        CHECK(strip_ansi_codes("\x1b[31m中文\x1b[0m") == "中文");
        CHECK(strip_ansi_codes("\x1b]0;title\x07text") == "text");
        CHECK(strip_ansi_codes("\x1b]0;title\x1b\\text") == "text");
        CHECK(strip_ansi_codes("\x1bPpayload\x1b\\text") == "text");
        CHECK(strip_ansi_codes("\x1bPpayload\x9ctext") == "text");
        CHECK(strip_ansi_codes("\x1bPpayload") == "");
        CHECK(strip_ansi_codes("\x9b"
                               "31mred") == "red");
        CHECK(strip_ansi_codes("\x1b[31mabc") == "abc");
        CHECK(strip_ansi_codes("\x1b[3") == "");
        CHECK(strip_ansi_codes("a\x1b[31") == "a");
        CHECK(strip_ansi_codes("\x1b]0;t\x1bXtext").empty());
        CHECK(strip_ansi_codes("\x1bPpayload\x1b").empty());
        CHECK(WithoutAnsi("\x1b[31mred\x1b[0m").str() == "red");

        AnsiCodeIterator                                iterator("a\x1b[31mb\x1b[0mc");
        const std::vector<std::pair<std::string, bool>> want = {
            {"a", false},
            {"\x1b[31m", true},
            {"b", false},
            {"\x1b[0m", true},
            {"c", false},
        };
        for (const auto &item : want) {
            const auto got = iterator.next();
            CHECK(got.has_value() && got->first == item.first && got->second == item.second);
        }
        CHECK(!iterator.next().has_value());

        AnsiCodeIterator cursor("ab\x1b[31mcd");
        CHECK(cursor.current_slice() == "" && cursor.rest_slice() == "ab\x1b[31mcd");
        CHECK(cursor.next().has_value());
        CHECK(cursor.current_slice() == "ab" && cursor.rest_slice() == "\x1b[31mcd");
        CHECK(cursor.next().has_value());
        CHECK(cursor.next().has_value());
        CHECK(cursor.current_slice() == "ab\x1b[31mcd" && cursor.rest_slice() == "");

        AnsiCodeIterator only("\x1b[31m");
        CHECK(only.next().has_value());
        CHECK(!only.next().has_value());
        AnsiCodeIterator empty("");
        CHECK(!empty.next().has_value());
    }

    void test_style() {
        using namespace console;
        set_colors_enabled(true);
        set_colors_enabled_stderr(true);
        const std::string reset = "\x1b[0m";

        CHECK(style("x").str() == "x");
        CHECK(Style::from_dotted_str("red").apply_to("x").force_styling(true).str() == "\x1b[31mx" + reset);
        CHECK(Style().red().apply_to("x").str() == "\x1b[31mx" + reset);
        CHECK(Style().bright().red().apply_to("x").str() == "\x1b[38;5;9mx" + reset);
        CHECK(Style().color256(42).apply_to("x").str() == "\x1b[38;5;42mx" + reset);
        CHECK(Style().true_color(1, 2, 3).apply_to("x").str() == "\x1b[38;2;1;2;3mx" + reset);
        CHECK(Style().on_blue().apply_to("x").str() == "\x1b[44mx" + reset);
        CHECK(Style().on_bright().on_green().apply_to("x").str() == "\x1b[48;5;10mx" + reset);
        CHECK(Style().on_color256(17).apply_to("x").str() == "\x1b[48;5;17mx" + reset);
        CHECK(Style().on_true_color(1, 2, 3).apply_to("x").str() == "\x1b[48;2;1;2;3mx" + reset);
        CHECK(Style().bold().apply_to("x").str() == "\x1b[1mx" + reset);
        CHECK(Style().attr(Attribute::Bold).apply_to("x").str() == "\x1b[1mx" + reset);
        CHECK(Style()
                  .bold()
                  .dim()
                  .italic()
                  .underlined()
                  .blink()
                  .blink_fast()
                  .reverse()
                  .hidden()
                  .strikethrough()
                  .apply_to("x")
                  .str() == "\x1b[1m\x1b[2m\x1b[3m\x1b[4m\x1b[5m\x1b[6m\x1b[7m\x1b[8m\x1b[9mx" + reset);
        CHECK(Style().fg(kRed).apply_to("x").str() == "\x1b[31mx" + reset);
        CHECK(Style().bg(kBlue).apply_to("x").str() == "\x1b[44mx" + reset);
        CHECK(Style().black().apply_to("x").str() == "\x1b[30mx" + reset);
        CHECK(Style().green().apply_to("x").str() == "\x1b[32mx" + reset);
        CHECK(Style().yellow().apply_to("x").str() == "\x1b[33mx" + reset);
        CHECK(Style().magenta().apply_to("x").str() == "\x1b[35mx" + reset);
        CHECK(Style().cyan().apply_to("x").str() == "\x1b[36mx" + reset);
        CHECK(Style().white().apply_to("x").str() == "\x1b[37mx" + reset);
        CHECK(Style().blue().apply_to("x").str() == "\x1b[34mx" + reset);
        CHECK(Style().on_black().apply_to("x").str() == "\x1b[40mx" + reset);
        CHECK(Style().on_red().apply_to("x").str() == "\x1b[41mx" + reset);
        CHECK(Style().on_yellow().apply_to("x").str() == "\x1b[43mx" + reset);
        CHECK(Style().on_magenta().apply_to("x").str() == "\x1b[45mx" + reset);
        CHECK(Style().on_cyan().apply_to("x").str() == "\x1b[46mx" + reset);
        CHECK(Style().on_white().apply_to("x").str() == "\x1b[47mx" + reset);
        CHECK(Style().on_green().apply_to("x").str() == "\x1b[42mx" + reset);

        CHECK(Style().red().force_styling(false).apply_to("x").str() == "x");
        set_colors_enabled(false);
        CHECK(Style().red().apply_to("x").str() == "x");
        set_colors_enabled_stderr(false);
        CHECK(Style().red().for_stderr().apply_to("x").str() == "x");
        set_colors_enabled_stderr(true);
        CHECK(Style().red().for_stderr().apply_to("x").str() == "\x1b[31mx" + reset);
        CHECK(Style().red().for_stderr().for_stdout().force_styling(true).apply_to("x").str() == "\x1b[31mx" + reset);

        CHECK(Style().apply_to("x").force_styling(true).str() == "x");

        const std::vector<std::pair<std::string, std::string>> dotted = {
            {"red.on_blue.bold", "\x1b[31m\x1b[44m\x1b[1mx" + reset},
            {"#ff0000", "\x1b[38;2;255;0;0mx" + reset},
            {"on_#112233", "\x1b[48;2;17;34;51mx" + reset},
            {"42.on_17", "\x1b[38;5;42m\x1b[48;5;17mx" + reset},
            {"bright.red", "\x1b[38;5;9mx" + reset},
            {"on_bright.on_green", "\x1b[48;5;10mx" + reset},
            {"nope", "x"},
            {"#zzzzzz", "x"},
            {"on_#zzzzzz", "x"},
            {"#12345", "x"},
            {"on_300", "x"},
            {"on_#", "x"},
            {"#0g0000", "x"},
            {"on_", "x"},
            {"#zz0000", "x"},
            {"#00zz00", "x"},
            {"#0000zz", "x"},
            {"12x", "x"},
            {"on_12x", "x"},
            {"-1", "x"},
            {"on_-1", "x"},
            {"300", "x"},
            {"red.", "[31mx[0m"},
            {".", "x"},
            {"italic.bold", "[1m[3mx[0m"},
            {"blink.bold", "[1m[5mx[0m"},
            {"reverse.bold", "[1m[7mx[0m"},
            {"hidden.bold", "[1m[8mx[0m"},
        };
        for (const auto &[spec, want] : dotted) {
            CHECK(Style::from_dotted_str(spec).apply_to("x").force_styling(true).str() == want);
        }

        std::ostringstream os;
        os << Style().green().bold().apply_to("ok").force_styling(true);
        CHECK(os.str() == "\x1b[32m\x1b[1mok" + reset);
    }

    void test_width() {
        using namespace console;
        CHECK(measure_text_width("abc") == 3);
        CHECK(measure_text_width("") == 0);
        CHECK(measure_text_width("中文") == 4);
        CHECK(measure_text_width("\x1b[31m中文\x1b[0m") == 4);
        CHECK(measure_text_width("👨\u200d👩\u200d👧") == 2);
        CHECK(measure_text_width("\x1b]0;t\x07text") == 4);
        CHECK(measure_text_width("\xFF") == 1);
        CHECK(measure_text_width("\xED\xA0\x80") == 1);
        CHECK(measure_text_width("\xF4\x90\x80\x80") == 1);
        CHECK(measure_text_width("\xE4\xB8") == 2);
        CHECK(measure_text_width("\xE4\x41\x41") == 3);

        CHECK(truncate_str("abc", 5, "…") == "abc");
        CHECK(truncate_str("abcdef", 4, "…") == "abc…");
        CHECK(truncate_str("abcdef", 4, "") == "abcd");
        CHECK(truncate_str("中文标题", 5, "…") == "中文…");
        CHECK(truncate_str("e\u0301x", 1, "") == "e\u0301");
        CHECK(truncate_str("👨\u200d👩\u200d👧x", 2, "") == "👨\u200d👩\u200d👧");
        CHECK(truncate_str("\x1b[31mabcdef\x1b[0m", 4, "…") == "\x1b[31mabc…\x1b[0m");
        CHECK(truncate_str("\x1b[31mabcdef\x1b[0mghij", 4, "…") == "\x1b[31mabc…\x1b[0m");
        CHECK(truncate_str("ab\x1b[31mcdef\x1b[0m", 4, "") == "ab\x1b[31mcd\x1b[0m");
        CHECK(truncate_str("abcdef", 0, "…") == "…");

        CHECK(pad_str("abc", 5, Alignment::Left) == "abc  ");
        CHECK(pad_str("abc", 5, Alignment::Right) == "  abc");
        CHECK(pad_str("abc", 5, Alignment::Center) == " abc ");
        CHECK(pad_str("abcdef", 3, Alignment::Left) == "abcdef");
        CHECK(pad_str("abcdef", 4, Alignment::Left, "…") == "abc…");
        CHECK(pad_str_with("abc", 5, Alignment::Left, std::nullopt, '.') == "abc..");
        CHECK(pad_str_with("abc", 5, Alignment::Left, std::nullopt, '\0') == std::string("abc\0\0", 5));
    }

    void test_emoji() {
        using namespace console;
#if defined(_WIN32)
        set_env("WT_SESSION", "1");
        CHECK(Emoji("🚀", "->").str() == "🚀");
        unset_env("WT_SESSION");
        CHECK(Emoji("🚀", "->").str() == "->");
#else
        set_env("LANG", "zh_CN.UTF-8");
        CHECK(Emoji("🚀", "->").str() == "🚀");
        set_env("LANG", "C");
        CHECK(Emoji("🚀", "->").str() == "->");
        set_env("LANG", "zh_CN.GBK");
        CHECK(Emoji("🚀", "->").str() == "->");
        unset_env("LANG");
        CHECK(Emoji("🚀", "->").str() == "->");
#endif
        std::ostringstream os;
        os << Emoji("🚀", "->");
        CHECK(os.str() == Emoji("🚀", "->").str());
    }

    void test_stream() {
        using namespace console;
        namespace stream = console::stream;
        set_colors_enabled(true);
        const std::string reset = "\x1b[0m";

        std::ostringstream plain;
        CHECK(!stream::is_colorized(plain));
        stream::style(plain, "red");
        stream::reset(plain);
        CHECK(plain.str().empty());

        std::ostringstream styled;
        stream::colorize(styled);
        CHECK(stream::is_colorized(styled));
        styled << stream::red << "x" << stream::reset;
        CHECK(styled.str() == "\x1b[31mx" + reset);

        std::ostringstream template_out;
        stream::colorize(template_out);
        stream::color<255, 0, 0>(template_out);
        stream::on_color<17, 34, 51>(template_out);
        stream::color<42>(template_out);
        stream::on_color<17>(template_out);
        CHECK(template_out.str() == "\x1b[38;2;255;0;0m\x1b[48;2;17;34;51m\x1b[38;5;42m\x1b[48;5;17m");

        std::ostringstream named;
        stream::colorize(named);
        using Fn                                          = std::ostream &(*)(std::ostream &);
        const std::vector<std::pair<const char *, Fn>> fg = {
            {"black", &stream::black},
            {"red", &stream::red},
            {"green", &stream::green},
            {"yellow", &stream::yellow},
            {"blue", &stream::blue},
            {"magenta", &stream::magenta},
            {"cyan", &stream::cyan},
            {"white", &stream::white},
        };
        for (const auto &[spec, fn] : fg) {
            fn(named);
            CHECK(named.str() == Style::from_dotted_str(spec).codes());
            named.str("");
        }
        const std::vector<std::pair<const char *, Fn>> bg = {
            {"on_black", &stream::on_black},
            {"on_red", &stream::on_red},
            {"on_green", &stream::on_green},
            {"on_yellow", &stream::on_yellow},
            {"on_blue", &stream::on_blue},
            {"on_magenta", &stream::on_magenta},
            {"on_cyan", &stream::on_cyan},
            {"on_white", &stream::on_white},
        };
        for (const auto &[spec, fn] : bg) {
            fn(named);
            CHECK(named.str() == Style::from_dotted_str(spec).codes());
            named.str("");
        }
        stream::style(named, "green.bold");
        stream::style(named, "nope");
        CHECK(named.str() == Style::from_dotted_str("green.bold").codes());

        (void)stream::is_colorized(std::cout);
        (void)stream::is_colorized(std::cerr);
        (void)stream::is_colorized(std::clog);

        std::ostringstream off;
        stream::nocolorize(off);
        CHECK(!stream::is_colorized(off));
        stream::red(off);
        stream::reset(off);
        CHECK(off.str().empty());
    }

    void test_env_defaults() {
        using namespace console;
        unset_env("NO_COLOR");
        unset_env("TERM");
        unset_env("CLICOLOR");
        unset_env("CLICOLOR_FORCE");
        unset_env("COLORTERM");

        CHECK(!detail::default_colors_enabled(false));
        CHECK(detail::default_colors_enabled(true));
        set_env("CLICOLOR", "0");
        CHECK(!detail::default_colors_enabled(true));
        set_env("CLICOLOR", "1");
        CHECK(detail::default_colors_enabled(true));
        unset_env("CLICOLOR");
        set_env("CLICOLOR_FORCE", "1");
        CHECK(detail::default_colors_enabled(false));
        set_env("CLICOLOR_FORCE", "0");
        CHECK(!detail::default_colors_enabled(false));
        unset_env("CLICOLOR_FORCE");
        set_env("NO_COLOR", "1");
        CHECK(!detail::color_terminal(true));
        unset_env("NO_COLOR");
        set_env("TERM", "dumb");
        CHECK(!detail::color_terminal(true));
        set_env("TERM", "xterm");
        CHECK(detail::color_terminal(true));
        unset_env("TERM");
        CHECK(detail::color_terminal(true));
        CHECK(!detail::color_terminal(false));

        CHECK(!detail::default_true_colors(false));
        set_env("COLORTERM", "truecolor");
        CHECK(detail::default_true_colors(true));
        set_env("COLORTERM", "24bit");
        CHECK(detail::default_true_colors(true));
        set_env("COLORTERM", "kitty");
        CHECK(!detail::default_true_colors(true));
        CHECK(!detail::default_true_colors(true));
        unset_env("COLORTERM");
        CHECK(!detail::default_true_colors(true));

        detail::reset_color_cache();
        (void)colors_enabled();
        (void)colors_enabled_stderr();
        (void)true_colors_enabled();
        (void)true_colors_enabled_stderr();
        set_true_colors_enabled(true);
        CHECK(true_colors_enabled());
        set_true_colors_enabled_stderr(true);
        CHECK(true_colors_enabled_stderr());
        set_true_colors_enabled(false);
        set_true_colors_enabled_stderr(false);
        CHECK(!true_colors_enabled());
        CHECK(!true_colors_enabled_stderr());
    }

    void test_styled_object_edges() {
        using namespace console;
        CHECK(style("x").cyan().force_styling(true).str() == "\x1b[36mx\x1b[0m");
        const std::string chained = Style().red().on_blue().bold().apply_to("x").force_styling(true).str();
        CHECK(style("x").red().on_blue().bold().force_styling(true).str() == chained);

        const StyledObject proxy(Style(), "x");
        (void)proxy.fg(kRed);
        (void)proxy.bg(kBlue);
        (void)proxy.attr(Attribute::Bold);
        (void)proxy.black();
        (void)proxy.red();
        (void)proxy.green();
        (void)proxy.yellow();
        (void)proxy.blue();
        (void)proxy.magenta();
        (void)proxy.cyan();
        (void)proxy.white();
        (void)proxy.color256(1);
        (void)proxy.true_color(1, 2, 3);
        (void)proxy.bright();
        (void)proxy.on_black();
        (void)proxy.on_red();
        (void)proxy.on_green();
        (void)proxy.on_yellow();
        (void)proxy.on_blue();
        (void)proxy.on_magenta();
        (void)proxy.on_cyan();
        (void)proxy.on_white();
        (void)proxy.on_color256(1);
        (void)proxy.on_true_color(1, 2, 3);
        (void)proxy.on_bright();
        (void)proxy.bold();
        (void)proxy.dim();
        (void)proxy.italic();
        (void)proxy.underlined();
        (void)proxy.blink();
        (void)proxy.blink_fast();
        (void)proxy.reverse();
        (void)proxy.hidden();
        (void)proxy.strikethrough();
        const auto styled = Style().red().apply_to("x").force_styling(true);
        CHECK(styled.for_stderr().str() == "[31mx[0m");
        CHECK(styled.for_stdout().str() == "[31mx[0m");
    }

    void test_ansi_edges() {
        using namespace console;
        const std::vector<std::string> inputs = {
            "(B",
            ")",
            "((",
            "(",
            "#8",
            "?25h",
            "[;",
            "[0;",
            "[0;1;2;3;4;5m",
            "[9m",
            "(0m",
            "[38;5;196m",
            "",
            "[0x",
            "[0(",
            "(0;",
            "[0[",
            ""
            "0",
            "[00000m",
            "[99999m",
            "(9",
            "(09",
            "(00",
            ""
            "9",
            "R",
            "Z",
            "c",
            "q",
            "r",
            "y",
            "=",
            ">",
            "<",
            "f",
            "n",
            "A",
            "P",
            "[(",
            "(;",
            "[;",
            "[0;",
            "[00;",
            "[000;",
            "[0000;",
            "[0;0;",
            "(['",
            "[[",
            "/",
            ":",
            ";",
            "[0;;",
            "[0;0",
            "Â"
            "31m",
            "[0;m",
        };
        for (const std::string &input : {"\x1bPx\x1bY",
                                         "\x1b]abc",
                                         "\x1bPabc",
                                         "\x1b]a\x1bX",
                                         "\x9B"
                                         "31m",
                                         "\x9B[",
                                         "\x1b[\x9B",
                                         "\x1b[\x1bX",
                                         "\x1b]a\x1b",
                                         "\x1b[A",
                                         "\x1b[0000A"}) {
            (void)strip_ansi_codes(input);
            (void)measure_text_width(input);
        }
        const std::string double_escape = std::string(1, char(27)) + std::string(1, char(27));
        (void)measure_text_width(double_escape);
        (void)strip_ansi_codes(double_escape);
        for (const auto &input : inputs) {
            (void)strip_ansi_codes(input);
            (void)measure_text_width(input);
            AnsiCodeIterator iterator(input);
            while (iterator.next().has_value()) {
            }
        }
    }

    void test_term() {
        using namespace console;
        detail::set_terminal_for_test(false);
        std::ostringstream out;
        Term               term(out, false, TermTarget::Stdout, 3);
        CHECK(!term.is_term());
        term.write_str("a");
        term.write_line("b");
        CHECK(out.str() == std::string("ab") + char(10));
        term.flush();

        std::ostringstream buffered;
        Term               buffer(buffered, true, TermTarget::Stdout, 3);
        buffer.write_str("a");
        buffer.write_line("b");
        CHECK(buffered.str().empty());
        buffer.flush();
        CHECK(buffered.str() == std::string("ab") + char(10));
        buffer.flush();

        detail::set_terminal_size_for_test(std::pair<int, int>{24, 80});
        CHECK((term.size_checked() == std::pair<int, int>{24, 80}));
        CHECK((term.size() == std::pair<int, int>{24, 80}));
        detail::set_terminal_size_for_test(std::nullopt);
        CHECK(!term.size_checked().has_value());
        CHECK((term.size() == std::pair<int, int>{24, 80}));
        Term no_fd(out);
        CHECK(!no_fd.size_checked().has_value());

        std::ostringstream controls;
        Term               control(controls, false, TermTarget::Stdout, 3);
        control.move_cursor_to(1, 2);
        control.move_cursor_up(2);
        control.move_cursor_down(3);
        control.move_cursor_left(4);
        control.move_cursor_right(5);
        control.move_cursor_up(0);
        control.move_cursor_down(0);
        control.move_cursor_left(0);
        control.move_cursor_right(0);
        control.clear_line();
        control.clear_last_lines(2);
        control.clear_last_lines(0);
        control.clear_screen();
        control.clear_to_end_of_screen();
        control.clear_chars(3);
        control.clear_chars(0);
        control.set_title("t");
        control.show_cursor();
        control.hide_cursor();
        CHECK(controls.str().find(std::string(1, char(27)) + "[3;2H") != std::string::npos);
        CHECK(controls.str().find(std::string(1, char(27)) + "[?25l") != std::string::npos);
        CHECK(!controls.str().empty());
        detail::set_terminal_for_test(true);
        std::ostringstream title;
        Term               tty(title, false, TermTarget::Stdout, 3);
        tty.set_title("t");
        CHECK(title.str().find(std::string(1, char(27)) + "]0;t") != std::string::npos);
        CHECK(tty.is_term());
        CHECK(tty.features().is_attended());
        CHECK(tty.features().family() == TermFamily::WindowsConsole || tty.features().family() == TermFamily::UnixTerm);
        CHECK(!tty.features().is_msys_tty());
#if defined(_WIN32)
        unset_env("WT_SESSION");
        (void)tty.features().wants_emoji();
        set_env("WT_SESSION", "1");
        (void)tty.features().wants_emoji();
        unset_env("WT_SESSION");
#else
        set_env("LANG", "zh_CN.UTF-8");
        (void)tty.features().wants_emoji();
        set_env("LANG", "C");
        (void)tty.features().wants_emoji();
        unset_env("LANG");
#endif
        (void)no_fd.features().wants_emoji();

        unset_env("NO_COLOR");
        unset_env("TERM");
        unset_env("COLORTERM");
        // 非 Windows 上 TERM 缺失按 dumb 处理（is_dumb 平台默认值）。
#if defined(_WIN32)
        CHECK(tty.features().colors_supported());
#else
        CHECK(!tty.features().colors_supported());
#endif
        set_env("NO_COLOR", "1");
        CHECK(!tty.features().colors_supported());
        unset_env("NO_COLOR");
        set_env("TERM", "dumb");
        CHECK(!tty.features().colors_supported());
        set_env("TERM", "xterm");
        set_env("COLORTERM", "truecolor");
        CHECK(tty.features().true_colors_supported());
        set_env("COLORTERM", "24bit");
        CHECK(tty.features().true_colors_supported());
        set_env("COLORTERM", "kitty");
        CHECK(!tty.features().true_colors_supported());
        unset_env("COLORTERM");
        CHECK(!tty.features().true_colors_supported());

        detail::set_terminal_for_test(false);
        CHECK(!no_fd.features().is_attended());
        CHECK(!no_fd.features().colors_supported());
        CHECK(!no_fd.features().true_colors_supported());
        CHECK(no_fd.features().family() == TermFamily::File);
        unset_env("TERM");
        (void)is_dumb();
        set_env("TERM", "xterm");
        CHECK(!is_dumb());
        CHECK(!detail::is_dumb_for(true, "xterm"));
        CHECK(detail::is_dumb_for(true, "dumb"));
        (void)detail::is_dumb_for(false, "");
        unset_env("TERM");
        (void)user_attended();
        (void)user_attended_stderr();

        Style              style = Style().red();
        std::istringstream input("x");
        Term               paired = Term::read_write_pair(input, out, style);
        CHECK(paired.target() == TermTarget::ReadWritePair);
        CHECK(paired.style().codes() == style.codes());
        CHECK(Term::stdout_term().target() == TermTarget::Stdout);
        CHECK(Term::stderr_term().target() == TermTarget::Stderr);
        CHECK(Term::buffered_stdout().target() == TermTarget::Stdout);
        CHECK(Term::buffered_stderr().target() == TermTarget::Stderr);
        detail::set_terminal_for_test(std::nullopt);
        detail::set_terminal_size_for_test(std::nullopt);
        (void)detail::is_terminal_fd(1);
        (void)detail::terminal_size(1);
    }

    void test_key() {
        using namespace console;
        {
            std::istringstream input("a");
            CHECK(read_char(input) == 'a');
            CHECK(read_char(input) == 0);
        }
        {
            std::istringstream input("aé中😀");
            CHECK(read_char(input) == U'a');
            CHECK(read_char(input) == U'é');
            CHECK(read_char(input) == U'中');
            CHECK(read_char(input) == U'😀');
            CHECK(read_char(input) == 0);
        }
        {
            std::istringstream invalid("\x80");
            CHECK(read_char(invalid) == 0xFFFD);
            std::istringstream truncated("\xE4");
            CHECK(read_char(truncated) == 0xFFFD);
            std::istringstream broken("\xE4"
                                      "a");
            CHECK(read_char(broken) == 0xFFFD);
            std::istringstream control("\xC2\x85");
            const auto         key = read_key(control);
            CHECK(key.has_value() && key->kind == KeyKind::Unknown);
        }
        {
            std::istringstream input("中");
            const auto         key = read_key(input);
            CHECK(key.has_value() && key->kind == KeyKind::Char && key->ch == U'中');
            CHECK(encode_char(U'中') == "中");
        }
        const std::vector<std::pair<char, KeyKind>> cases = {
            {char(13), KeyKind::Enter},
            {char(10), KeyKind::Enter},
            {char(27), KeyKind::Escape},
            {char(127), KeyKind::Backspace},
            {char(8), KeyKind::Backspace},
            {char(9), KeyKind::Tab},
            {char(3), KeyKind::CtrlC},
            {char(1), KeyKind::Unknown},
        };
        for (const auto &[raw, kind] : cases) {
            std::istringstream input(std::string(1, raw));
            const auto         key = read_key(input);
            CHECK(key.has_value() && key->kind == kind);
        }
        const std::vector<std::pair<std::string, KeyKind>> sequences = {
            {"\x1b[A", KeyKind::ArrowUp},   {"\x1b[B", KeyKind::ArrowDown}, {"\x1b[C", KeyKind::ArrowRight},
            {"\x1b[D", KeyKind::ArrowLeft}, {"\x1b[H", KeyKind::Home},      {"\x1b[F", KeyKind::End},
            {"\x1b[Z", KeyKind::BackTab},   {"\x1b[a", KeyKind::Unknown},   {"\x1b[Q", KeyKind::Unknown},
            {"\x1b[1~", KeyKind::Home},     {"\x1b[7~", KeyKind::Home},     {"\x1b[4~", KeyKind::End},
            {"\x1b[8~", KeyKind::End},      {"\x1b[2~", KeyKind::Insert},   {"\x1b[3~", KeyKind::Del},
            {"\x1b[5~", KeyKind::PageUp},   {"\x1b[6~", KeyKind::PageDown}, {"\x1b[99~", KeyKind::Unknown},
            {"\x1b[!A", KeyKind::ArrowUp},  {"\x1b[!", KeyKind::Unknown},   {"\x1b[[", KeyKind::Unknown},
            {"\x1b[{", KeyKind::Unknown},   {"\x1b[", KeyKind::Unknown},    {"\x1bOA", KeyKind::ArrowUp},
            {"\x1bOX", KeyKind::Unknown},   {"\x1bO", KeyKind::Unknown},    {"\x1bX", KeyKind::Unknown},
            {"\x1b", KeyKind::Escape},
        };
        for (const auto &[raw, kind] : sequences) {
            std::istringstream input(raw);
            const auto         key = read_key(input);
            CHECK(key.has_value() && key->kind == kind);
        }
        {
            std::istringstream input("A");
            const auto         key = read_key(input);
            CHECK(key.has_value() && key->kind == KeyKind::Char && key->ch == 'A');
            CHECK(!read_key(input).has_value());
        }
        {
            const std::string  newline(1, char(10));
            std::istringstream input("abc" + newline + "rest");
            CHECK(read_line(input) == "abc");
            std::istringstream crlf("abc" + std::string(1, char(13)) + newline);
            CHECK(read_line(crlf) == "abc");
            std::istringstream eof("abc");
            CHECK(read_line(eof) == "abc");
            std::istringstream done("");
            CHECK(read_line(done).empty());
        }
        detail::set_terminal_for_test(true);
        {
            std::istringstream input("a" + std::string(1, char(10)) + "line" + std::string(1, char(10)));
            std::ostringstream output;
            Term               term = Term::read_write_pair(input, output);
            CHECK(term.read_char() == 'a');
            CHECK(term.read_key()->kind == KeyKind::Enter);
            CHECK(term.read_line() == "line");
            Term no_reader(output, false, TermTarget::Stdout, 1);
            CHECK(no_reader.read_char() == 0);
            CHECK(!no_reader.read_key().has_value());
            CHECK(no_reader.read_line().empty());
        }
        {
            std::istringstream input("A");
            std::ostringstream output;
            Term               term = Term::read_write_pair(input, output);
            const auto         key  = term.read_key_raw();
            CHECK(key.has_value() && key->kind == KeyKind::Char && key->ch == U'A');
        }
        {
            std::istringstream input("\x1b[A" + std::string(1, char(13)));
            std::ostringstream output;
            Term               term = Term::read_write_pair(input, output);
            CHECK(term.read_char() == U'\n');
        }
        detail::set_terminal_for_test(std::nullopt);
        {
            std::istringstream input("a");
            std::ostringstream output;
            Term               term = Term::read_write_pair(input, output);
            CHECK(term.read_char() == 0);
            CHECK(term.read_key()->kind == KeyKind::Unknown);
            CHECK(term.read_key_raw()->kind == KeyKind::Unknown);
            CHECK(term.read_line().empty());
        }
    }

    void test_parity(const std::string &path) {
        std::ifstream in(path, std::ios::binary);
        if (!in) {
            std::cerr << "无法打开对拍语料: " << path << '\n';
            ++g_failures;
            return;
        }
        std::string line;
        int         line_no = 0;
        std::size_t count   = 0;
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
                std::cerr << "第 " << line_no << " 行对拍失败\n";
                ++g_failures;
            }
            ++count;
        }
        CHECK(count > 0);
    }

    /// KeyKind 在对拍语料里的名字，顺序与枚举一致。
    const char *key_kind_names[] = {
        "unknown",   "arrow_left", "arrow_right", "arrow_up",  "arrow_down", "enter",  "escape",
        "backspace", "home",       "end",         "tab",       "back_tab",   "alt",    "del",
        "shift",     "insert",     "page_up",     "page_down", "char",       "ctrl_c",
    };

    void test_parity_keys(const std::string &path) {
        std::ifstream in(path, std::ios::binary);
        if (!in) {
            std::cerr << "无法打开按键语料: " << path << '\n';
            ++g_failures;
            return;
        }
        std::string line;
        int         line_no = 0;
        std::size_t count   = 0;
        while (std::getline(in, line)) {
            ++line_no;
            if (!line.empty() && line.back() == '\r') {
                line.pop_back();
            }
            if (line.empty() || line[0] == '#') {
                continue;
            }
            const auto tab = line.find('\t');
            if (tab == std::string::npos) {
                std::cerr << "第 " << line_no << " 行列数不对\n";
                ++g_failures;
                continue;
            }
            std::istringstream input(hex_decode(line.substr(0, tab)));
            const console::Key key = console::read_key(input).value_or(console::Key{});
            if (std::string(key_kind_names[static_cast<int>(key.kind)]) != line.substr(tab + 1)) {
                std::cerr << "第 " << line_no << " 行按键对拍失败\n";
                ++g_failures;
            }
            ++count;
        }
        CHECK(count > 0);
    }

}  // namespace

void test_line_edit() {
    using namespace console;
    detail::set_terminal_for_test(true);
    {
        const std::string  keys = std::string("c") + std::string(1, char(127)) + std::string(1, char(13));
        std::istringstream input(keys);
        std::ostringstream output;
        Term               term = Term::read_write_pair(input, output);
        CHECK(term.is_term());
        CHECK(term.read_line_initial_text("ab") == "");
        CHECK(output.str() == "abc\x1b[1D\x1b[0K\nab");
    }
    {
        std::istringstream input(std::string("中") + std::string(1, char(127)) + std::string(1, char(13)));
        std::ostringstream output;
        Term               term = Term::read_write_pair(input, output);
        CHECK(term.read_line_initial_text("") == "");
        CHECK(output.str() == "中\x1b[2D\x1b[0K\n");
    }
    {
        std::istringstream input(std::string("xy") + std::string(1, char(127)) + std::string(1, char(13)));
        std::ostringstream output;
        Term               term = Term::read_write_pair(input, output);
        CHECK(term.read_line_initial_text("a") == "x");
    }
    {
        std::istringstream input(std::string("é😀") + std::string(1, char(13)));
        std::ostringstream output;
        Term               term = Term::read_write_pair(input, output);
        CHECK(term.read_line_initial_text("a") == "é😀");
        CHECK(output.str() == "aé😀\na");
    }
    {
        std::istringstream input(std::string("x") + std::string(1, char(13)) + "y");
        std::ostringstream output;
        Term               term = Term::read_write_pair(input, output);
        CHECK(term.read_line_initial_text("") == "x");
    }
    {
        std::istringstream input(std::string(1, char(127)) + std::string(1, char(13)));
        std::ostringstream output;
        Term               term = Term::read_write_pair(input, output);
        CHECK(term.read_line_initial_text("ab") == "");
    }
    {
        std::istringstream input(std::string("\x1b[A") + std::string(1, char(13)));
        std::ostringstream output;
        Term               term = Term::read_write_pair(input, output);
        CHECK(term.read_line_initial_text("q") == "");
    }
    {
        std::istringstream input("");
        std::ostringstream output;
        Term               term = Term::read_write_pair(input, output);
        CHECK(term.read_line_initial_text("ab") == "");
    }
    {
        const std::string  newline(1, char(10));
        std::istringstream input("secret" + newline);
        std::ostringstream output;
        Term               term = Term::read_write_pair(input, output);
        CHECK(term.read_secure_line() == "secret");
        CHECK(output.str() == "\n");
    }
    {
        std::ostringstream output;
        Term               term(output, false, TermTarget::Stdout, 1);
        CHECK(term.read_secure_line().empty());
    }
    detail::set_terminal_for_test(std::nullopt);
    {
        std::istringstream input("x\r");
        std::ostringstream output;
        Term               term = Term::read_write_pair(input, output);
        CHECK(term.read_line_initial_text("a") == "");
        CHECK(term.read_secure_line().empty());
        CHECK(output.str().empty());
    }
}

int main(int argc, char **argv) {
    test_ansi();
    test_style();
    test_width();
    test_emoji();
    test_stream();
    test_env_defaults();
    test_styled_object_edges();
    test_ansi_edges();
    test_term();
    test_key();
    test_line_edit();
    if (argc > 1) {
        test_parity(argv[1]);
        std::string dir(argv[1]);
        const auto  pos = dir.find_last_of("/\\");
        if (pos != std::string::npos) {
            dir.erase(pos + 1);
        } else {
            dir.clear();
        }
        test_parity_keys(dir + "parity_keys_python.tsv");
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
