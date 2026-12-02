// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

// 终端抽象：写入、尺寸、光标与终端特性，语义对齐 console-rs `term.rs`。

#pragma once
#ifndef CONSOLE_TERM_H
#define CONSOLE_TERM_H 1

#include <iosfwd>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include "console/color.h"
#include "console/key.h"

namespace console {

    /// 终端输出目标。
    enum class TermTarget { Stdout, Stderr, ReadWritePair };

    /// 终端实现族。
    enum class TermFamily { File, UnixTerm, WindowsConsole };

    class Term;

    /// 终端能力查询。
    class TermFeatures {
    public:
        explicit TermFeatures(const Term &term);

        [[nodiscard]] bool        is_attended() const;
        [[nodiscard]] bool        colors_supported() const;
        [[nodiscard]] bool        true_colors_supported() const;
        [[nodiscard]] static bool is_msys_tty();
        [[nodiscard]] bool        wants_emoji() const;
        [[nodiscard]] TermFamily  family() const;

    private:
        const Term *term_;
    };

    /// 终端抽象。
    class Term {
    public:
        explicit Term(std::ostream &writer,
                      bool          buffered = false,
                      TermTarget    target   = TermTarget::Stdout,
                      int           fd       = -1,
                      Style         style    = Style());

        static Term stdout_term();
        static Term stderr_term();
        static Term buffered_stdout();
        static Term buffered_stderr();
        static Term read_write_pair(std::istream &reader, std::ostream &writer, Style style = Style(), int fd = -1);

        [[nodiscard]] const Style &style() const;
        [[nodiscard]] TermTarget   target() const;
        [[nodiscard]] bool         is_term() const;
        [[nodiscard]] TermFeatures features() const;

        void write_str(std::string_view text);
        void write_line(std::string_view text);
        void flush();

        [[nodiscard]] std::optional<std::pair<int, int>> size_checked() const;
        [[nodiscard]] std::pair<int, int>                size() const;

        void move_cursor_to(int x, int y);
        void move_cursor_up(int n);
        void move_cursor_down(int n);
        void move_cursor_left(int n);
        void move_cursor_right(int n);

        void clear_line();
        void clear_last_lines(int n);
        void clear_screen();
        void clear_to_end_of_screen();
        void clear_chars(int n);

        void set_title(std::string_view title);
        void show_cursor();
        void hide_cursor();

        char32_t           read_char();
        std::optional<Key> read_key();
        std::optional<Key> read_key_raw();
        std::string        read_line();

        /// 带初始文本读取一行，返回初始文本之后新输入的文本；非终端返回空串。
        std::string read_line_initial_text(std::string_view initial);

        /// 无回显读取一行；非终端返回空串。
        std::string read_secure_line();

    private:
        std::ostream *writer_;
        std::istream *reader_   = nullptr;
        bool          buffered_ = false;
        std::string   buffer_;
        TermTarget    target_ = TermTarget::Stdout;
        int           fd_     = -1;
        bool          is_tty_ = false;
        Style         style_;
    };

    bool is_dumb();
    bool user_attended();
    bool user_attended_stderr();

    namespace detail {
        std::optional<std::pair<int, int>> terminal_size(int fd);
        void                               set_terminal_size_for_test(std::optional<std::pair<int, int>> value);
        void                               set_terminal_for_test(std::optional<bool> value);
        bool                               is_terminal_fd(int fd);
        bool                               is_dumb_for(bool has_value, std::string_view value);
    }  // namespace detail

}  // namespace console

#endif  // CONSOLE_TERM_H
