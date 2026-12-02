// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

#include <cstdlib>
#include <iostream>
#include <optional>
#include <string>

#include "console/term.h"

#if defined(_WIN32)
#include <io.h>
#include <windows.h>
#else
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>
#endif

#include "console/emoji.h"
#include "console/width.h"

namespace console {
    namespace {

        std::optional<std::pair<int, int>> g_terminal_size_override;
        std::optional<bool>                g_terminal_override;

#if !defined(CONSOLE_COVERAGE_BUILD) && defined(_WIN32)
        HANDLE g_echo_handle = nullptr;
        DWORD  g_echo_mode   = 0;
#elif !defined(CONSOLE_COVERAGE_BUILD)
        termios g_echo_saved{};
        bool    g_echo_active = false;
#endif

    }  // namespace

    namespace detail {

        bool is_terminal_fd(int fd) {
            if (g_terminal_override.has_value()) {
                return *g_terminal_override;
            }
            if (fd < 0) {
                return false;
            }
#if defined(_WIN32)
            return _isatty(fd) != 0;
#else
            return ::isatty(fd) != 0;
#endif
        }

        void set_terminal_size_for_test(std::optional<std::pair<int, int>> value) {
            g_terminal_size_override = value;
        }

        void set_terminal_for_test(std::optional<bool> value) {
            g_terminal_override = value;
        }

        bool is_dumb_for(bool has_value, std::string_view value) {
#if defined(_WIN32)
            const bool default_value = false;
#else
            const bool default_value = true;
#endif
            return has_value ? value == "dumb" : default_value;
        }

        std::optional<std::pair<int, int>> terminal_size(int fd) {
            if (g_terminal_size_override.has_value()) {
                return g_terminal_size_override;
            }
#if defined(CONSOLE_COVERAGE_BUILD)
            return std::nullopt;
#elif defined(_WIN32)
            HANDLE                     handle = GetStdHandle(fd == 1 ? STD_OUTPUT_HANDLE : STD_ERROR_HANDLE);
            CONSOLE_SCREEN_BUFFER_INFO info;
            if (handle == INVALID_HANDLE_VALUE || GetConsoleScreenBufferInfo(handle, &info) == 0) {
                return std::nullopt;
            }
            return std::pair<int, int>{info.srWindow.Bottom - info.srWindow.Top + 1,
                                       info.srWindow.Right - info.srWindow.Left + 1};
#else
            winsize size{};
            if (ioctl(fd, TIOCGWINSZ, &size) != 0 || size.ws_row == 0 || size.ws_col == 0) {
                return std::nullopt;
            }
            return std::pair<int, int>{size.ws_row, size.ws_col};
#endif
        }

        /// 关闭标准输入回显；失败时静默跳过。
        void disable_stdin_echo() {
#if defined(CONSOLE_COVERAGE_BUILD)
            // 覆盖率构建不触碰真实终端。
#elif defined(_WIN32)
            HANDLE handle = GetStdHandle(STD_INPUT_HANDLE);
            DWORD  mode   = 0;
            if (handle == INVALID_HANDLE_VALUE || handle == nullptr || GetConsoleMode(handle, &mode) == 0) {
                return;
            }
            g_echo_handle = handle;
            g_echo_mode   = mode;
            SetConsoleMode(handle, mode & ~static_cast<DWORD>(ENABLE_ECHO_INPUT));
#else
            if (tcgetattr(STDIN_FILENO, &g_echo_saved) != 0) {
                return;
            }
            termios updated = g_echo_saved;
            updated.c_lflag &= ~static_cast<tcflag_t>(ECHO);
            g_echo_active = tcsetattr(STDIN_FILENO, TCSADRAIN, &updated) == 0;
#endif
        }

        /// 恢复标准输入回显。
        void restore_stdin_echo() {
#if defined(CONSOLE_COVERAGE_BUILD)
            // 覆盖率构建不触碰真实终端。
#elif defined(_WIN32)
            if (g_echo_handle != nullptr) {
                SetConsoleMode(g_echo_handle, g_echo_mode);
                g_echo_handle = nullptr;
            }
#else
            if (g_echo_active) {
                tcsetattr(STDIN_FILENO, TCSADRAIN, &g_echo_saved);
                g_echo_active = false;
            }
#endif
        }

    }  // namespace detail

    TermFeatures::TermFeatures(const Term &term) : term_(&term) {
    }

    bool TermFeatures::is_attended() const {
        return term_->is_term();
    }

    bool TermFeatures::colors_supported() const {
        if (!is_attended()) {
            return false;
        }
        if (std::getenv("NO_COLOR") != nullptr) {
            return false;
        }
        return !is_dumb();
    }

    bool TermFeatures::true_colors_supported() const {
        if (!colors_supported()) {
            return false;
        }
        const char *value = std::getenv("COLORTERM");
        if (value == nullptr) {
            return false;
        }
        return std::string_view(value) == "truecolor" || std::string_view(value) == "24bit";
    }

    bool TermFeatures::is_msys_tty() {
        return false;
    }

    bool TermFeatures::wants_emoji() const {
        return is_attended() && console::wants_emoji();
    }

    TermFamily TermFeatures::family() const {
        if (!is_attended()) {
            return TermFamily::File;
        }
#if defined(_WIN32)
        return TermFamily::WindowsConsole;
#else
        return TermFamily::UnixTerm;
#endif
    }

    Term::Term(std::ostream &writer, bool buffered, TermTarget target, int fd, Style style)
        : writer_(&writer), buffered_(buffered), target_(target), fd_(fd), style_(style) {
        is_tty_ = detail::is_terminal_fd(fd_);
    }

    Term Term::stdout_term() {
        return Term(std::cout, false, TermTarget::Stdout, 1);
    }

    Term Term::stderr_term() {
        return Term(std::cerr, false, TermTarget::Stderr, 2);
    }

    Term Term::buffered_stdout() {
        return Term(std::cout, true, TermTarget::Stdout, 1);
    }

    Term Term::buffered_stderr() {
        return Term(std::cerr, true, TermTarget::Stderr, 2);
    }

    Term Term::read_write_pair(std::istream &reader, std::ostream &writer, Style style, int fd) {
        Term term(writer, false, TermTarget::ReadWritePair, fd, style);
        term.reader_ = &reader;
        return term;
    }

    const Style &Term::style() const {
        return style_;
    }

    TermTarget Term::target() const {
        return target_;
    }

    bool Term::is_term() const {
        return is_tty_;
    }

    TermFeatures Term::features() const {
        return TermFeatures(*this);
    }

    void Term::write_str(std::string_view text) {
        if (buffered_) {
            buffer_ += text;
            return;
        }
        writer_->write(text.data(), static_cast<std::streamsize>(text.size()));
    }

    void Term::write_line(std::string_view text) {
        write_str(text);
        write_str("\n");
    }

    void Term::flush() {
        if (buffered_ && !buffer_.empty()) {
            writer_->write(buffer_.data(), static_cast<std::streamsize>(buffer_.size()));
            buffer_.clear();
        }
        writer_->flush();
    }

    std::optional<std::pair<int, int>> Term::size_checked() const {
        if (fd_ < 0) {
            return std::nullopt;
        }
        return detail::terminal_size(fd_);
    }

    std::pair<int, int> Term::size() const {
        if (const auto checked = size_checked(); checked.has_value()) {
            return *checked;
        }
        return {24, 80};
    }

    void Term::move_cursor_to(int x, int y) {
        write_str("\x1b[" + std::to_string(y + 1) + ";" + std::to_string(x + 1) + "H");
    }

    void Term::move_cursor_up(int n) {
        if (n > 0) {
            write_str("\x1b[" + std::to_string(n) + "A");
        }
    }

    void Term::move_cursor_down(int n) {
        if (n > 0) {
            write_str("\x1b[" + std::to_string(n) + "B");
        }
    }

    void Term::move_cursor_left(int n) {
        if (n > 0) {
            write_str("\x1b[" + std::to_string(n) + "D");
        }
    }

    void Term::move_cursor_right(int n) {
        if (n > 0) {
            write_str("\x1b[" + std::to_string(n) + "C");
        }
    }

    void Term::clear_line() {
        write_str("\r\x1b[2K");
    }

    void Term::clear_last_lines(int n) {
        move_cursor_up(n);
        for (int i = 0; i < n; ++i) {
            clear_line();
            move_cursor_down(1);
        }
        move_cursor_up(n);
    }

    void Term::clear_screen() {
        write_str("\r\x1b[2J\r\x1b[H");
    }

    void Term::clear_to_end_of_screen() {
        write_str("\r\x1b[0J");
    }

    void Term::clear_chars(int n) {
        if (n > 0) {
            write_str("\x1b[" + std::to_string(n) + "D\x1b[0K");
        }
    }

    void Term::set_title(std::string_view title) {
        if (!is_tty_) {
            return;
        }
        write_str(std::string("\x1b]0;") + std::string(title) + "\x07");
    }

    void Term::show_cursor() {
        write_str("\x1b[?25h");
    }

    void Term::hide_cursor() {
        write_str("\x1b[?25l");
    }

    char32_t Term::read_char() {
        if (!is_tty_) {
            return 0;
        }
        for (;;) {
            const std::optional<Key> key = read_key();
            if (!key.has_value()) {
                return 0;
            }
            if (key->kind == KeyKind::Char) {
                return key->ch;
            }
            if (key->kind == KeyKind::Enter) {
                return U'\n';
            }
        }
    }

    std::optional<Key> Term::read_key() {
        if (!is_tty_) {
            return Key{KeyKind::Unknown, 0};
        }
        if (reader_ == nullptr) {
            return std::nullopt;
        }
        return console::read_key(*reader_);
    }

    std::optional<Key> Term::read_key_raw() {
        return read_key();
    }

    std::string Term::read_line() {
        return read_line_initial_text("");
    }

    std::string Term::read_line_initial_text(std::string_view initial) {
        if (!is_tty_) {
            return {};
        }
        write_str(initial);
        std::string       chars(initial);
        const std::size_t prefix_len = chars.size();
        for (;;) {
            const std::optional<Key> key = read_key();
            if (!key.has_value()) {
                return chars.substr(prefix_len);
            }
            switch (key->kind) {
                case KeyKind::Backspace:
                    if (chars.size() > prefix_len) {
                        std::size_t start = chars.size() - 1;
                        while (start > prefix_len && (static_cast<unsigned char>(chars[start]) & 0xC0) == 0x80) {
                            --start;
                        }
                        const std::string last = chars.substr(start);
                        chars.erase(start);
                        clear_chars(measure_text_width(last));
                    }
                    flush();
                    break;
                case KeyKind::Char:
                    chars += encode_char(key->ch);
                    write_str(encode_char(key->ch));
                    flush();
                    break;
                case KeyKind::Enter:
                    write_str("\n" + std::string(initial));
                    return chars.substr(prefix_len);
                default:
                    break;
            }
        }
    }

    bool is_dumb() {
        const char *term = std::getenv("TERM");
        return detail::is_dumb_for(term != nullptr, term == nullptr ? "" : std::string_view(term));
    }

    std::string Term::read_secure_line() {
        if (!is_tty_ || reader_ == nullptr) {
            return {};
        }
        detail::disable_stdin_echo();
        const std::string line = console::read_line(*reader_);
        detail::restore_stdin_echo();
        write_line("");
        return line;
    }

    bool user_attended() {
        return Term::stdout_term().features().is_attended();
    }

    bool user_attended_stderr() {
        return Term::stderr_term().features().is_attended();
    }

}  // namespace console
