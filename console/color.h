// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

// 颜色、样式与格式化包装，语义对齐 console-rs `utils.rs`。

#pragma once
#ifndef CONSOLE_COLOR_H
#define CONSOLE_COLOR_H 1

#include <cstdint>
#include <ostream>
#include <string>
#include <string_view>

namespace console {

    /// 终端颜色。
    struct Color {
        enum class Kind { Named, Color256, TrueColor };

        Kind         kind  = Kind::Named;
        std::uint8_t index = 0;
        std::uint8_t red   = 0;
        std::uint8_t green = 0;
        std::uint8_t blue  = 0;
    };

    inline constexpr Color kBlack{Color::Kind::Named, 0, 0, 0, 0};
    inline constexpr Color kRed{Color::Kind::Named, 1, 0, 0, 0};
    inline constexpr Color kGreen{Color::Kind::Named, 2, 0, 0, 0};
    inline constexpr Color kYellow{Color::Kind::Named, 3, 0, 0, 0};
    inline constexpr Color kBlue{Color::Kind::Named, 4, 0, 0, 0};
    inline constexpr Color kMagenta{Color::Kind::Named, 5, 0, 0, 0};
    inline constexpr Color kCyan{Color::Kind::Named, 6, 0, 0, 0};
    inline constexpr Color kWhite{Color::Kind::Named, 7, 0, 0, 0};

    /// 构造 256 色。
    constexpr Color color256(std::uint8_t index) {
        return Color{Color::Kind::Color256, index, 0, 0, 0};
    }

    /// 构造真彩色。
    constexpr Color true_color(std::uint8_t red, std::uint8_t green, std::uint8_t blue) {
        return Color{Color::Kind::TrueColor, 0, red, green, blue};
    }

    /// 文本属性，值等于 SGR 参数减一。
    enum class Attribute : std::uint8_t {
        Bold = 0,
        Dim,
        Italic,
        Underlined,
        Blink,
        BlinkFast,
        Reverse,
        Hidden,
        Strikethrough,
    };

    class StyledObject;

    /// 可链式构建的样式。
    class Style {
    public:
        /// 空样式。
        Style() = default;

        /// 解析点分说明符。
        static Style from_dotted_str(std::string_view spec);

        [[nodiscard]] Style fg(Color color) const;
        [[nodiscard]] Style bg(Color color) const;
        [[nodiscard]] Style black() const;
        [[nodiscard]] Style red() const;
        [[nodiscard]] Style green() const;
        [[nodiscard]] Style yellow() const;
        [[nodiscard]] Style blue() const;
        [[nodiscard]] Style magenta() const;
        [[nodiscard]] Style cyan() const;
        [[nodiscard]] Style white() const;
        [[nodiscard]] Style color256(std::uint8_t index) const;
        [[nodiscard]] Style true_color(std::uint8_t red, std::uint8_t green, std::uint8_t blue) const;
        [[nodiscard]] Style on_black() const;
        [[nodiscard]] Style on_red() const;
        [[nodiscard]] Style on_green() const;
        [[nodiscard]] Style on_yellow() const;
        [[nodiscard]] Style on_blue() const;
        [[nodiscard]] Style on_magenta() const;
        [[nodiscard]] Style on_cyan() const;
        [[nodiscard]] Style on_white() const;
        [[nodiscard]] Style on_color256(std::uint8_t index) const;
        [[nodiscard]] Style on_true_color(std::uint8_t red, std::uint8_t green, std::uint8_t blue) const;
        [[nodiscard]] Style bright() const;
        [[nodiscard]] Style on_bright() const;
        [[nodiscard]] Style attr(Attribute attribute) const;
        [[nodiscard]] Style bold() const;
        [[nodiscard]] Style dim() const;
        [[nodiscard]] Style italic() const;
        [[nodiscard]] Style underlined() const;
        [[nodiscard]] Style blink() const;
        [[nodiscard]] Style blink_fast() const;
        [[nodiscard]] Style reverse() const;
        [[nodiscard]] Style hidden() const;
        [[nodiscard]] Style strikethrough() const;
        [[nodiscard]] Style force_styling(bool value) const;
        [[nodiscard]] Style for_stderr() const;
        [[nodiscard]] Style for_stdout() const;

        /// 绑定到值上。
        [[nodiscard]] StyledObject apply_to(std::string value) const;

        /// 渲染为字符串。
        [[nodiscard]] std::string render(std::string_view value) const;

        /// 起始 SGR 序列（不含文本与复位）。
        [[nodiscard]] std::string codes() const;

        /// 是否应输出颜色。
        [[nodiscard]] bool enabled() const;

    private:
        bool          has_fg_ = false;
        bool          has_bg_ = false;
        Color         fg_{};
        Color         bg_{};
        bool          fg_bright_ = false;
        bool          bg_bright_ = false;
        std::uint16_t attrs_     = 0;
        bool          has_force_ = false;
        bool          force_     = false;
        bool          stderr_    = false;
    };

    /// 样式与值的绑定。
    class StyledObject {
    public:
        StyledObject(Style style, std::string value);

        [[nodiscard]] StyledObject force_styling(bool value) const;
        [[nodiscard]] StyledObject for_stderr() const;
        [[nodiscard]] StyledObject for_stdout() const;

        [[nodiscard]] StyledObject fg(Color color) const;
        [[nodiscard]] StyledObject bg(Color color) const;
        [[nodiscard]] StyledObject attr(Attribute attribute) const;
        [[nodiscard]] StyledObject color256(std::uint8_t index) const;
        [[nodiscard]] StyledObject true_color(std::uint8_t red, std::uint8_t green, std::uint8_t blue) const;
        [[nodiscard]] StyledObject on_color256(std::uint8_t index) const;
        [[nodiscard]] StyledObject on_true_color(std::uint8_t red, std::uint8_t green, std::uint8_t blue) const;
        [[nodiscard]] StyledObject black() const;
        [[nodiscard]] StyledObject red() const;
        [[nodiscard]] StyledObject green() const;
        [[nodiscard]] StyledObject yellow() const;
        [[nodiscard]] StyledObject blue() const;
        [[nodiscard]] StyledObject magenta() const;
        [[nodiscard]] StyledObject cyan() const;
        [[nodiscard]] StyledObject white() const;
        [[nodiscard]] StyledObject bright() const;
        [[nodiscard]] StyledObject on_black() const;
        [[nodiscard]] StyledObject on_red() const;
        [[nodiscard]] StyledObject on_green() const;
        [[nodiscard]] StyledObject on_yellow() const;
        [[nodiscard]] StyledObject on_blue() const;
        [[nodiscard]] StyledObject on_magenta() const;
        [[nodiscard]] StyledObject on_cyan() const;
        [[nodiscard]] StyledObject on_white() const;
        [[nodiscard]] StyledObject on_bright() const;
        [[nodiscard]] StyledObject bold() const;
        [[nodiscard]] StyledObject dim() const;
        [[nodiscard]] StyledObject italic() const;
        [[nodiscard]] StyledObject underlined() const;
        [[nodiscard]] StyledObject blink() const;
        [[nodiscard]] StyledObject blink_fast() const;
        [[nodiscard]] StyledObject reverse() const;
        [[nodiscard]] StyledObject hidden() const;
        [[nodiscard]] StyledObject strikethrough() const;

        [[nodiscard]] std::string str() const;

    private:
        Style       style_;
        std::string value_;
    };

    std::ostream &operator<<(std::ostream &os, const StyledObject &styled);

    /// 用空样式包装一个值。
    StyledObject style(std::string value);

    bool colors_enabled();
    bool colors_enabled_stderr();
    bool true_colors_enabled();
    bool true_colors_enabled_stderr();
    void set_colors_enabled(bool value);
    void set_colors_enabled_stderr(bool value);
    void set_true_colors_enabled(bool value);
    void set_true_colors_enabled_stderr(bool value);

    namespace detail {
        bool color_terminal(bool tty);
        bool default_colors_enabled(bool tty);
        bool default_true_colors(bool tty);
        void reset_color_cache();
    }  // namespace detail

}  // namespace console

#endif  // CONSOLE_COLOR_H
