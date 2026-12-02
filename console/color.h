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

    Kind    kind  = Kind::Named;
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

    Style fg(Color color) const;
    Style bg(Color color) const;
    Style black() const;
    Style red() const;
    Style green() const;
    Style yellow() const;
    Style blue() const;
    Style magenta() const;
    Style cyan() const;
    Style white() const;
    Style color256(std::uint8_t index) const;
    Style true_color(std::uint8_t red, std::uint8_t green, std::uint8_t blue) const;
    Style on_black() const;
    Style on_red() const;
    Style on_green() const;
    Style on_yellow() const;
    Style on_blue() const;
    Style on_magenta() const;
    Style on_cyan() const;
    Style on_white() const;
    Style on_color256(std::uint8_t index) const;
    Style on_true_color(std::uint8_t red, std::uint8_t green, std::uint8_t blue) const;
    Style bright() const;
    Style on_bright() const;
    Style attr(Attribute attribute) const;
    Style bold() const;
    Style dim() const;
    Style italic() const;
    Style underlined() const;
    Style blink() const;
    Style blink_fast() const;
    Style reverse() const;
    Style hidden() const;
    Style strikethrough() const;
    Style force_styling(bool value) const;
    Style for_stderr() const;
    Style for_stdout() const;

    /// 绑定到值上。
    StyledObject apply_to(std::string value) const;

    /// 渲染为字符串。
    std::string render(std::string_view value) const;

    /// 起始 SGR 序列（不含文本与复位）。
    std::string codes() const;

    /// 是否应输出颜色。
    bool enabled() const;

private:
    bool                has_fg_    = false;
    bool                has_bg_    = false;
    Color               fg_{};
    Color               bg_{};
    bool                fg_bright_ = false;
    bool                bg_bright_ = false;
    std::uint16_t       attrs_     = 0;
    bool                has_force_ = false;
    bool                force_     = false;
    bool                stderr_    = false;
};

/// 样式与值的绑定。
class StyledObject {
public:
    StyledObject(Style style, std::string value);

    StyledObject force_styling(bool value) const;
    StyledObject for_stderr() const;
    StyledObject for_stdout() const;

    StyledObject fg(Color color) const;
    StyledObject bg(Color color) const;
    StyledObject attr(Attribute attribute) const;
    StyledObject color256(std::uint8_t index) const;
    StyledObject true_color(std::uint8_t red, std::uint8_t green, std::uint8_t blue) const;
    StyledObject on_color256(std::uint8_t index) const;
    StyledObject on_true_color(std::uint8_t red, std::uint8_t green, std::uint8_t blue) const;
    StyledObject black() const;
    StyledObject red() const;
    StyledObject green() const;
    StyledObject yellow() const;
    StyledObject blue() const;
    StyledObject magenta() const;
    StyledObject cyan() const;
    StyledObject white() const;
    StyledObject bright() const;
    StyledObject on_black() const;
    StyledObject on_red() const;
    StyledObject on_green() const;
    StyledObject on_yellow() const;
    StyledObject on_blue() const;
    StyledObject on_magenta() const;
    StyledObject on_cyan() const;
    StyledObject on_white() const;
    StyledObject on_bright() const;
    StyledObject bold() const;
    StyledObject dim() const;
    StyledObject italic() const;
    StyledObject underlined() const;
    StyledObject blink() const;
    StyledObject blink_fast() const;
    StyledObject reverse() const;
    StyledObject hidden() const;
    StyledObject strikethrough() const;

    std::string str() const;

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
} // namespace detail

} // namespace console

#endif // CONSOLE_COLOR_H
