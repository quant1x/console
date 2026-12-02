// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

//! 终端颜色能力与样式渲染。
//!
//! spec: `console/color.py`。
//!
//! 分两层：
//!
//! - **能力探测**：依 `--color` 取值、目标流是否为终端、`NO_COLOR` / `CLICOLOR` /
//!   `FORCE_COLOR` / `TERM` / `COLORTERM` 判定是否着色以及色深。
//! - **样式渲染**：解析点分说明符（`green.bold`、`#ff0000`、`on_blue`、`42`），
//!   按目标色深输出 SGR；低色深下把 RGB/256 归到最接近的可表示颜色。

/// 着色开关，取值与命令行 `--color` 一致。
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub enum ColorChoice {
    #[default]
    Auto,
    Always,
    Never,
}

impl ColorChoice {
    /// 命令行取值字符串。
    pub fn as_str(self) -> &'static str {
        match self {
            Self::Auto => "auto",
            Self::Always => "always",
            Self::Never => "never",
        }
    }
}

/// 终端可表示的色深。
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum ColorMode {
    None,
    Ansi16,
    Ansi256,
    TrueColor,
}

/// 判定目标流应使用的色深，环境变量取自进程。
pub fn detect_color_mode(is_tty: bool, choice: ColorChoice) -> ColorMode {
    detect_color_mode_with(is_tty, choice, |key| std::env::var(key).ok())
}

/// 判定目标流应使用的色深，环境变量由 `env` 提供，便于测试与嵌入。
///
/// 判定顺序：
///
/// 1. `ColorChoice::Never` → `ColorMode::None`。
/// 2. `Auto` 时，`CLICOLOR_FORCE` / `FORCE_COLOR`（非空且非 `0`）可越过后续所有关闭
///    条件；否则 `NO_COLOR` 非空、`CLICOLOR=0`、`TERM=dumb`、目标流不是终端，任一
///    条命中即 `None`。
/// 3. 色深依次看 `COLORTERM`（真彩色）、`TERM` 含 `256color`；无信号时 `Always` 按
///    256 色、`Auto` 按 16 色。
pub fn detect_color_mode_with<F>(is_tty: bool, choice: ColorChoice, env: F) -> ColorMode
where
    F: Fn(&str) -> Option<String>,
{
    if choice == ColorChoice::Never {
        return ColorMode::None;
    }

    if choice == ColorChoice::Auto && !is_forced(&env) {
        if env("NO_COLOR").is_some_and(|value| !value.is_empty()) {
            return ColorMode::None;
        }
        if env("CLICOLOR").as_deref() == Some("0") {
            return ColorMode::None;
        }
        if env("TERM").is_some_and(|value| value.eq_ignore_ascii_case("dumb")) {
            return ColorMode::None;
        }
        if !is_tty {
            return ColorMode::None;
        }
    }

    if let Some(depth) = detect_depth(&env) {
        return depth;
    }
    if choice == ColorChoice::Always {
        ColorMode::Ansi256
    } else {
        ColorMode::Ansi16
    }
}

/// 判断目标流是否应输出颜色。
pub fn color_supported(is_tty: bool) -> bool {
    detect_color_mode(is_tty, ColorChoice::Auto) != ColorMode::None
}

fn is_forced<F>(env: &F) -> bool
where
    F: Fn(&str) -> Option<String>,
{
    ["CLICOLOR_FORCE", "FORCE_COLOR"]
        .iter()
        .any(|key| env(key).is_some_and(|value| !value.is_empty() && value != "0"))
}

fn detect_depth<F>(env: &F) -> Option<ColorMode>
where
    F: Fn(&str) -> Option<String>,
{
    if let Some(colorterm) = env("COLORTERM") {
        let colorterm = colorterm.to_ascii_lowercase();
        if colorterm == "truecolor" || colorterm == "24bit" {
            return Some(ColorMode::TrueColor);
        }
    }
    if let Some(term) = env("TERM")
        && term.to_ascii_lowercase().contains("256color")
    {
        return Some(ColorMode::Ansi256);
    }
    None
}

// ---------------------------------------------------------------------------
// 色深降级：RGB → 256 → 16
// ---------------------------------------------------------------------------

const XTERM16: [(u8, u8, u8); 16] = [
    (0, 0, 0),
    (128, 0, 0),
    (0, 128, 0),
    (128, 128, 0),
    (0, 0, 128),
    (128, 0, 128),
    (0, 128, 128),
    (192, 192, 192),
    (128, 128, 128),
    (255, 0, 0),
    (0, 255, 0),
    (255, 255, 0),
    (0, 0, 255),
    (255, 0, 255),
    (0, 255, 255),
    (255, 255, 255),
];

const CUBE: [u8; 6] = [0, 95, 135, 175, 215, 255];

fn rgb_to_256(r: u8, g: u8, b: u8) -> u8 {
    if r == g && g == b {
        if r < 8 {
            return 16;
        }
        if r > 248 {
            return 231;
        }
        return (232.0 + (f64::from(r) - 8.0) / 247.0 * 24.0).round() as u8;
    }

    fn level(v: u8) -> u8 {
        if v < 48 {
            0
        } else if v < 114 {
            1
        } else {
            (v - 35) / 40
        }
    }

    16 + 36 * level(r) + 6 * level(g) + level(b)
}

fn rgb_256_to_rgb(n: u8) -> (u8, u8, u8) {
    if n < 16 {
        return XTERM16[usize::from(n)];
    }
    if n < 232 {
        let n = n - 16;
        return (
            CUBE[usize::from(n / 36)],
            CUBE[usize::from((n % 36) / 6)],
            CUBE[usize::from(n % 6)],
        );
    }
    let gray = 8 + (n - 232) * 10;
    (gray, gray, gray)
}

fn nearest_16(rgb: (u8, u8, u8)) -> u8 {
    let (r, g, b) = (i32::from(rgb.0), i32::from(rgb.1), i32::from(rgb.2));
    let mut best = 0;
    let mut best_distance = i32::MAX;
    for (index, (pr, pg, pb)) in XTERM16.iter().enumerate() {
        let distance =
            (r - i32::from(*pr)).pow(2) + (g - i32::from(*pg)).pow(2) + (b - i32::from(*pb)).pow(2);
        if distance < best_distance {
            best = index as u8;
            best_distance = distance;
        }
    }
    best
}

fn sgr_16(index: u8, foreground: bool) -> String {
    if foreground {
        if index >= 8 {
            (90 + index - 8).to_string()
        } else {
            (30 + index).to_string()
        }
    } else if index >= 8 {
        (100 + index - 8).to_string()
    } else {
        (40 + index).to_string()
    }
}

// ---------------------------------------------------------------------------
// 样式说明符
// ---------------------------------------------------------------------------

#[derive(Clone, Copy, Debug, Default)]
struct Spec {
    fg: u8,
    fg_set: bool,
    fg_256: Option<u8>,
    fg_rgb: (u8, u8, u8),
    fg_is_rgb: bool,
    fg_bright: bool,
    bg: u8,
    bg_set: bool,
    bg_256: Option<u8>,
    bg_rgb: (u8, u8, u8),
    bg_is_rgb: bool,
    bg_bright: bool,
    attr_bits: u16,
}

fn parse_hex(value: &str) -> Option<u8> {
    if value.len() != 2 || !value.chars().all(|c| c.is_ascii_hexdigit()) {
        return None;
    }
    u8::from_str_radix(value, 16).ok()
}

fn parse_dotted_style(spec: &str) -> Spec {
    let mut style = Spec::default();
    for part in spec.split('.') {
        if let Some(index) = fg_index(part) {
            style.fg = index;
            style.fg_set = true;
        } else if part == "bright" {
            style.fg_bright = true;
        } else if let Some(name) = part.strip_prefix("on_") {
            if let Some(index) = fg_index(name) {
                style.bg = index;
                style.bg_set = true;
            } else if name == "bright" {
                style.bg_bright = true;
            } else if let Some(hex) = name.strip_prefix('#') {
                if let Some(rgb) = parse_rgb(hex) {
                    style.bg_rgb = rgb;
                    style.bg_is_rgb = true;
                }
            } else if let Ok(value) = name.parse::<u8>() {
                style.bg_256 = Some(value);
            }
        } else if let Some(bits) = attr_bit(part) {
            style.attr_bits |= bits;
        } else if let Some(hex) = part.strip_prefix('#') {
            if let Some(rgb) = parse_rgb(hex) {
                style.fg_rgb = rgb;
                style.fg_is_rgb = true;
            }
        } else if let Ok(value) = part.parse::<u8>() {
            style.fg_256 = Some(value);
        }
    }
    style
}

fn fg_index(name: &str) -> Option<u8> {
    Some(match name {
        "black" => 0,
        "red" => 1,
        "green" => 2,
        "yellow" => 3,
        "blue" => 4,
        "magenta" => 5,
        "cyan" => 6,
        "white" => 7,
        _ => return None,
    })
}

fn attr_bit(name: &str) -> Option<u16> {
    Some(
        1 << match name {
            "bold" => 0,
            "dim" => 1,
            "italic" => 2,
            "underlined" => 3,
            "blink" => 4,
            "blink_fast" => 5,
            "reverse" => 6,
            "hidden" => 7,
            "strikethrough" => 8,
            _ => return None,
        },
    )
}

fn parse_rgb(hex: &str) -> Option<(u8, u8, u8)> {
    if hex.len() != 6 || !hex.is_ascii() {
        return None;
    }
    Some((
        parse_hex(&hex[0..2])?,
        parse_hex(&hex[2..4])?,
        parse_hex(&hex[4..6])?,
    ))
}

fn fg_param(style: &Spec, mode: ColorMode) -> Option<String> {
    if style.fg_is_rgb {
        let (r, g, b) = style.fg_rgb;
        return Some(match mode {
            ColorMode::TrueColor => format!("38;2;{r};{g};{b}"),
            ColorMode::Ansi256 => format!("38;5;{}", rgb_to_256(r, g, b)),
            _ => sgr_16(nearest_16((r, g, b)), true),
        });
    }
    if let Some(value) = style.fg_256 {
        return Some(match mode {
            ColorMode::TrueColor | ColorMode::Ansi256 => format!("38;5;{value}"),
            _ => sgr_16(nearest_16(rgb_256_to_rgb(value)), true),
        });
    }
    if style.fg_set {
        if style.fg_bright {
            return Some(match mode {
                ColorMode::TrueColor | ColorMode::Ansi256 => format!("38;5;{}", style.fg + 8),
                _ => sgr_16(style.fg + 8, true),
            });
        }
        return Some(match mode {
            ColorMode::TrueColor | ColorMode::Ansi256 => (30 + style.fg).to_string(),
            _ => sgr_16(style.fg, true),
        });
    }
    None
}

fn bg_param(style: &Spec, mode: ColorMode) -> Option<String> {
    if style.bg_is_rgb {
        let (r, g, b) = style.bg_rgb;
        return Some(match mode {
            ColorMode::TrueColor => format!("48;2;{r};{g};{b}"),
            ColorMode::Ansi256 => format!("48;5;{}", rgb_to_256(r, g, b)),
            _ => sgr_16(nearest_16((r, g, b)), false),
        });
    }
    if let Some(value) = style.bg_256 {
        return Some(match mode {
            ColorMode::TrueColor | ColorMode::Ansi256 => format!("48;5;{value}"),
            _ => sgr_16(nearest_16(rgb_256_to_rgb(value)), false),
        });
    }
    if style.bg_set {
        if style.bg_bright {
            return Some(match mode {
                ColorMode::TrueColor | ColorMode::Ansi256 => format!("48;5;{}", style.bg + 8),
                _ => sgr_16(style.bg + 8, false),
            });
        }
        return Some(match mode {
            ColorMode::TrueColor | ColorMode::Ansi256 => (40 + style.bg).to_string(),
            _ => sgr_16(style.bg, false),
        });
    }
    None
}

/// 终端颜色。
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Color {
    Black,
    Red,
    Green,
    Yellow,
    Blue,
    Magenta,
    Cyan,
    White,
    Color256(u8),
    TrueColor(u8, u8, u8),
}

impl Color {
    fn spec(self, background: bool) -> String {
        let prefix = if background { "on_" } else { "" };
        match self {
            Self::Black => format!("{prefix}black"),
            Self::Red => format!("{prefix}red"),
            Self::Green => format!("{prefix}green"),
            Self::Yellow => format!("{prefix}yellow"),
            Self::Blue => format!("{prefix}blue"),
            Self::Magenta => format!("{prefix}magenta"),
            Self::Cyan => format!("{prefix}cyan"),
            Self::White => format!("{prefix}white"),
            Self::Color256(index) => format!("{prefix}{index}"),
            Self::TrueColor(red, green, blue) => format!("{prefix}#{red:02x}{green:02x}{blue:02x}"),
        }
    }
}

/// 终端样式属性。
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Attribute {
    Bold,
    Dim,
    Italic,
    Underlined,
    Blink,
    BlinkFast,
    Reverse,
    Hidden,
    Strikethrough,
}

impl Attribute {
    fn name(self) -> &'static str {
        match self {
            Self::Bold => "bold",
            Self::Dim => "dim",
            Self::Italic => "italic",
            Self::Underlined => "underlined",
            Self::Blink => "blink",
            Self::BlinkFast => "blink_fast",
            Self::Reverse => "reverse",
            Self::Hidden => "hidden",
            Self::Strikethrough => "strikethrough",
        }
    }
}

/// 样式说明符。
///
/// 说明符由点分隔，支持前景色名、`bright`、`on_<颜色>`、`on_bright`、属性名、
/// 256 色下标、`#rrggbb` 与 `on_#rrggbb`；无法识别的片段忽略。空说明符不改变文本。
pub struct Style {
    spec: String,
    parsed: Spec,
}

impl Style {
    /// 解析样式说明符。
    pub fn new(spec: &str) -> Self {
        Self {
            spec: spec.to_string(),
            parsed: parse_dotted_style(spec),
        }
    }

    /// 解析点分说明符，与 `new` 同义（对齐 console-rs 的命名）。
    pub fn from_dotted_str(spec: &str) -> Self {
        Self::new(spec)
    }

    /// 空样式，供链式构建。
    pub fn builder() -> Self {
        Self::new("")
    }

    fn part(mut self, part: &str) -> Self {
        if !self.spec.is_empty() {
            self.spec.push('.');
        }
        self.spec.push_str(part);
        self.parsed = parse_dotted_style(&self.spec);
        self
    }

    /// 设置前景色。
    pub fn fg(self, color: Color) -> Self {
        self.part(&color.spec(false))
    }

    /// 设置背景色。
    pub fn bg(self, color: Color) -> Self {
        self.part(&color.spec(true))
    }

    /// 前景 8 色。
    pub fn black(self) -> Self {
        self.fg(Color::Black)
    }
    pub fn red(self) -> Self {
        self.fg(Color::Red)
    }
    pub fn green(self) -> Self {
        self.fg(Color::Green)
    }
    pub fn yellow(self) -> Self {
        self.fg(Color::Yellow)
    }
    pub fn blue(self) -> Self {
        self.fg(Color::Blue)
    }
    pub fn magenta(self) -> Self {
        self.fg(Color::Magenta)
    }
    pub fn cyan(self) -> Self {
        self.fg(Color::Cyan)
    }
    pub fn white(self) -> Self {
        self.fg(Color::White)
    }

    /// 前景 256 色 / 真彩色。
    pub fn color256(self, index: u8) -> Self {
        self.fg(Color::Color256(index))
    }
    pub fn true_color(self, red: u8, green: u8, blue: u8) -> Self {
        self.fg(Color::TrueColor(red, green, blue))
    }

    /// 背景 8 色。
    pub fn on_black(self) -> Self {
        self.bg(Color::Black)
    }
    pub fn on_red(self) -> Self {
        self.bg(Color::Red)
    }
    pub fn on_green(self) -> Self {
        self.bg(Color::Green)
    }
    pub fn on_yellow(self) -> Self {
        self.bg(Color::Yellow)
    }
    pub fn on_blue(self) -> Self {
        self.bg(Color::Blue)
    }
    pub fn on_magenta(self) -> Self {
        self.bg(Color::Magenta)
    }
    pub fn on_cyan(self) -> Self {
        self.bg(Color::Cyan)
    }
    pub fn on_white(self) -> Self {
        self.bg(Color::White)
    }

    /// 背景 256 色 / 真彩色。
    pub fn on_color256(self, index: u8) -> Self {
        self.bg(Color::Color256(index))
    }
    pub fn on_true_color(self, red: u8, green: u8, blue: u8) -> Self {
        self.bg(Color::TrueColor(red, green, blue))
    }

    /// 亮色开关，与前景/背景色名连用。
    pub fn bright(self) -> Self {
        self.part("bright")
    }
    pub fn on_bright(self) -> Self {
        self.part("on_bright")
    }

    /// 追加一个文本属性。
    pub fn attr(self, attribute: Attribute) -> Self {
        self.part(attribute.name())
    }

    pub fn bold(self) -> Self {
        self.attr(Attribute::Bold)
    }
    pub fn dim(self) -> Self {
        self.attr(Attribute::Dim)
    }
    pub fn italic(self) -> Self {
        self.attr(Attribute::Italic)
    }
    pub fn underlined(self) -> Self {
        self.attr(Attribute::Underlined)
    }
    pub fn blink(self) -> Self {
        self.attr(Attribute::Blink)
    }
    pub fn blink_fast(self) -> Self {
        self.attr(Attribute::BlinkFast)
    }
    pub fn reverse(self) -> Self {
        self.attr(Attribute::Reverse)
    }
    pub fn hidden(self) -> Self {
        self.attr(Attribute::Hidden)
    }
    pub fn strikethrough(self) -> Self {
        self.attr(Attribute::Strikethrough)
    }

    /// 原始说明符。
    pub fn spec(&self) -> &str {
        &self.spec
    }

    /// 给文本套上样式；`ColorMode::None` 时原样返回。
    pub fn render(&self, text: &str, mode: ColorMode) -> String {
        if text.is_empty() || self.spec.is_empty() || mode == ColorMode::None {
            return text.to_string();
        }

        let mut params: Vec<String> = Vec::new();
        if let Some(param) = fg_param(&self.parsed, mode) {
            params.push(param);
        }
        if let Some(param) = bg_param(&self.parsed, mode) {
            params.push(param);
        }
        for bit in 0..9 {
            if self.parsed.attr_bits & (1 << bit) != 0 {
                params.push((bit + 1).to_string());
            }
        }

        if params.is_empty() {
            return text.to_string();
        }

        let mut out = String::new();
        for param in params {
            out.push_str("\x1b[");
            out.push_str(&param);
            out.push('m');
        }
        out.push_str(text);
        out.push_str("\x1b[0m");
        out
    }
}

impl std::fmt::Debug for Style {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        f.debug_struct("Style").field("spec", &self.spec).finish()
    }
}

/// 按样式说明符给文本着色。
pub fn apply_ansi_style(text: &str, spec: &str, mode: ColorMode) -> String {
    Style::new(spec).render(text, mode)
}

#[cfg(test)]
mod tests {
    use std::collections::HashMap;

    use super::*;

    fn mode_of(tty: bool, choice: ColorChoice, pairs: &[(&str, &str)]) -> ColorMode {
        let env: HashMap<&str, &str> = pairs.iter().copied().collect();
        detect_color_mode_with(tty, choice, |key| {
            env.get(key).map(|value| (*value).to_string())
        })
    }

    #[test]
    fn spec_rendering_matches_python() {
        assert_eq!(
            Style::new("red").render("x", ColorMode::TrueColor),
            "\x1b[31mx\x1b[0m"
        );
        assert_eq!(
            Style::new("green.bold").render("x", ColorMode::TrueColor),
            "\x1b[32m\x1b[1mx\x1b[0m"
        );
        assert_eq!(
            Style::new("on_blue").render("x", ColorMode::TrueColor),
            "\x1b[44mx\x1b[0m"
        );
        assert_eq!(
            Style::new("bright.red").render("x", ColorMode::TrueColor),
            "\x1b[38;5;9mx\x1b[0m"
        );
        assert_eq!(
            Style::new("on_bright.on_green").render("x", ColorMode::TrueColor),
            "\x1b[48;5;10mx\x1b[0m"
        );
        assert_eq!(
            Style::new("42").render("x", ColorMode::TrueColor),
            "\x1b[38;5;42mx\x1b[0m"
        );
        assert_eq!(
            Style::new("#ff0000").render("x", ColorMode::TrueColor),
            "\x1b[38;2;255;0;0mx\x1b[0m"
        );
        assert_eq!(
            Style::new("on_#112233").render("x", ColorMode::TrueColor),
            "\x1b[48;2;17;34;51mx\x1b[0m"
        );
    }

    #[test]
    fn empty_or_none_mode_leaves_text_alone() {
        assert_eq!(Style::new("").render("x", ColorMode::TrueColor), "x");
        assert_eq!(Style::new("red").render("", ColorMode::TrueColor), "");
        assert_eq!(Style::new("red.bold").render("x", ColorMode::None), "x");
        assert_eq!(Style::new("nope").render("x", ColorMode::TrueColor), "x");
    }

    #[test]
    fn ansi16_downgrade_matches_python() {
        assert_eq!(
            Style::new("red").render("x", ColorMode::Ansi16),
            "\x1b[31mx\x1b[0m"
        );
        assert_eq!(
            Style::new("bright.red").render("x", ColorMode::Ansi16),
            "\x1b[91mx\x1b[0m"
        );
        assert_eq!(
            Style::new("#ff0000").render("x", ColorMode::Ansi16),
            "\x1b[91mx\x1b[0m"
        );
        assert_eq!(
            Style::new("#000000").render("x", ColorMode::Ansi16),
            "\x1b[30mx\x1b[0m"
        );
        assert_eq!(
            Style::new("#ffffff").render("x", ColorMode::Ansi16),
            "\x1b[97mx\x1b[0m"
        );
        assert_eq!(
            Style::new("on_#ffffff").render("x", ColorMode::Ansi16),
            "\x1b[107mx\x1b[0m"
        );
    }

    #[test]
    fn ansi256_mapping_matches_python() {
        assert_eq!(
            Style::new("#ff0000").render("x", ColorMode::Ansi256),
            "\x1b[38;5;196mx\x1b[0m"
        );
        assert_eq!(
            Style::new("#808080").render("x", ColorMode::Ansi256),
            "\x1b[38;5;244mx\x1b[0m"
        );
    }

    #[test]
    fn apply_ansi_style_matches_style_render() {
        assert_eq!(
            apply_ansi_style("x", "red", ColorMode::TrueColor),
            "\x1b[31mx\x1b[0m"
        );
        assert_eq!(apply_ansi_style("x", "red", ColorMode::None), "x");
    }

    #[test]
    fn choice_and_tty_rules() {
        assert_eq!(mode_of(true, ColorChoice::Never, &[]), ColorMode::None);
        assert_eq!(mode_of(false, ColorChoice::Always, &[]), ColorMode::Ansi256);
        assert_eq!(mode_of(false, ColorChoice::Auto, &[]), ColorMode::None);
        assert_eq!(mode_of(true, ColorChoice::Auto, &[]), ColorMode::Ansi16);
    }

    #[test]
    fn depth_env_is_honored() {
        assert_eq!(
            mode_of(false, ColorChoice::Always, &[("COLORTERM", "truecolor")]),
            ColorMode::TrueColor
        );
        assert_eq!(
            mode_of(false, ColorChoice::Always, &[("TERM", "xterm-256color")]),
            ColorMode::Ansi256
        );
        assert_eq!(
            mode_of(true, ColorChoice::Auto, &[("COLORTERM", "24bit")]),
            ColorMode::TrueColor
        );
        assert_eq!(
            mode_of(true, ColorChoice::Auto, &[("TERM", "screen-256color")]),
            ColorMode::Ansi256
        );
        assert_eq!(
            mode_of(
                true,
                ColorChoice::Auto,
                &[("COLORTERM", "kitty"), ("TERM", "xterm")]
            ),
            ColorMode::Ansi16
        );
    }

    #[test]
    fn disabling_env_vars() {
        assert_eq!(
            mode_of(true, ColorChoice::Auto, &[("NO_COLOR", "1")]),
            ColorMode::None
        );
        assert_eq!(
            mode_of(true, ColorChoice::Auto, &[("NO_COLOR", "")]),
            ColorMode::Ansi16
        );
        assert_eq!(
            mode_of(true, ColorChoice::Auto, &[("CLICOLOR", "0")]),
            ColorMode::None
        );
        assert_eq!(
            mode_of(true, ColorChoice::Auto, &[("CLICOLOR", "1")]),
            ColorMode::Ansi16
        );
        assert_eq!(
            mode_of(true, ColorChoice::Auto, &[("TERM", "dumb")]),
            ColorMode::None
        );
    }

    #[test]
    fn force_overrides_tty_and_no_color() {
        assert_eq!(
            mode_of(false, ColorChoice::Auto, &[("FORCE_COLOR", "1")]),
            ColorMode::Ansi16
        );
        assert_eq!(
            mode_of(false, ColorChoice::Auto, &[("CLICOLOR_FORCE", "1")]),
            ColorMode::Ansi16
        );
        assert_eq!(
            mode_of(
                false,
                ColorChoice::Auto,
                &[("FORCE_COLOR", "1"), ("NO_COLOR", "1")]
            ),
            ColorMode::Ansi16
        );
        assert_eq!(
            mode_of(false, ColorChoice::Auto, &[("FORCE_COLOR", "0")]),
            ColorMode::None
        );
    }

    #[test]
    fn color_supported_needs_tty() {
        assert!(color_supported(true));
        assert!(!color_supported(false));
    }

    #[test]
    fn choice_as_str_covers_all_variants() {
        assert_eq!(ColorChoice::Auto.as_str(), "auto");
        assert_eq!(ColorChoice::Always.as_str(), "always");
        assert_eq!(ColorChoice::Never.as_str(), "never");
    }

    #[test]
    fn palette_helpers_cover_branches() {
        assert_eq!(rgb_to_256(0, 0, 0), 16);
        assert_eq!(rgb_to_256(255, 255, 255), 231);
        assert_eq!(rgb_to_256(100, 100, 100), 241);
        assert_eq!(rgb_to_256(95, 0, 0), 52);
        assert_eq!(rgb_to_256(0, 95, 0), 22);
        assert_eq!(rgb_to_256(0, 0, 95), 17);
        assert_eq!(rgb_to_256(0, 0, 200), 20);
        assert_eq!(rgb_to_256(47, 0, 0), 16);
        assert_eq!(rgb_to_256(114, 0, 0), 52);

        assert_eq!(rgb_256_to_rgb(1), (128, 0, 0));
        assert_eq!(rgb_256_to_rgb(21), (0, 0, 255));
        assert_eq!(rgb_256_to_rgb(231), (255, 255, 255));
        assert_eq!(rgb_256_to_rgb(232), (8, 8, 8));
        assert_eq!(rgb_256_to_rgb(255), (238, 238, 238));

        assert_eq!(nearest_16((255, 0, 0)), 9);
        assert_eq!(nearest_16((0, 0, 0)), 0);
        assert_eq!(nearest_16((255, 255, 255)), 15);
        assert_eq!(sgr_16(1, true), "31");
        assert_eq!(sgr_16(9, true), "91");
        assert_eq!(sgr_16(1, false), "41");
        assert_eq!(sgr_16(9, false), "101");

        assert_eq!(parse_hex("ff"), Some(255));
        assert_eq!(parse_hex("f"), None);
        assert_eq!(parse_hex("zz"), None);
    }

    #[test]
    fn style_handles_every_mode_branch() {
        assert!(
            Style::new("42")
                .render("x", ColorMode::Ansi16)
                .starts_with("\x1b[3")
        );
        assert_eq!(
            Style::new("42").render("x", ColorMode::Ansi256),
            "\x1b[38;5;42mx\x1b[0m"
        );
        assert_eq!(
            Style::new("on_17").render("x", ColorMode::Ansi256),
            "\x1b[48;5;17mx\x1b[0m"
        );
        assert!(
            Style::new("on_17")
                .render("x", ColorMode::Ansi16)
                .starts_with("\x1b[4")
        );

        assert_eq!(
            Style::new("on_red").render("x", ColorMode::Ansi256),
            "\x1b[41mx\x1b[0m"
        );
        assert_eq!(
            Style::new("on_red").render("x", ColorMode::Ansi16),
            "\x1b[41mx\x1b[0m"
        );
        assert_eq!(
            Style::new("on_bright.on_green").render("x", ColorMode::Ansi256),
            "\x1b[48;5;10mx\x1b[0m"
        );
        assert_eq!(
            Style::new("on_bright.on_green").render("x", ColorMode::Ansi16),
            "\x1b[102mx\x1b[0m"
        );
        assert_eq!(
            Style::new("on_#112233").render("x", ColorMode::Ansi256),
            "\x1b[48;5;17mx\x1b[0m"
        );
        assert_eq!(
            Style::new("bright.red").render("x", ColorMode::Ansi256),
            "\x1b[38;5;9mx\x1b[0m"
        );
        assert_eq!(
            Style::new("red").render("x", ColorMode::Ansi256),
            "\x1b[31mx\x1b[0m"
        );
        assert_eq!(
            Style::new("bold").render("x", ColorMode::TrueColor),
            "\x1b[1mx\x1b[0m"
        );
    }

    #[test]
    fn invalid_spec_parts_are_dropped() {
        for spec in [
            "on_300",
            "300",
            "on_x",
            "x",
            "#12345",
            "on_#11223",
            "#gggggg",
            "on_#gggggg",
            "#12zz34",
            "#1234zz",
        ] {
            assert_eq!(
                Style::new(spec).render("x", ColorMode::TrueColor),
                "x",
                "{spec}"
            );
        }
    }

    #[test]
    fn every_named_color_and_attribute_is_recognized() {
        for (name, code) in [
            ("black", 30),
            ("red", 31),
            ("green", 32),
            ("yellow", 33),
            ("blue", 34),
            ("magenta", 35),
            ("cyan", 36),
            ("white", 37),
        ] {
            assert_eq!(
                Style::new(name).render("x", ColorMode::TrueColor),
                format!("\x1b[{code}mx\x1b[0m")
            );
        }
        for (name, code) in [
            ("bold", 1),
            ("dim", 2),
            ("italic", 3),
            ("underlined", 4),
            ("blink", 5),
            ("blink_fast", 6),
            ("reverse", 7),
            ("hidden", 8),
            ("strikethrough", 9),
        ] {
            assert_eq!(
                Style::new(name).render("x", ColorMode::TrueColor),
                format!("\x1b[{code}mx\x1b[0m")
            );
        }
    }

    #[test]
    fn builder_matches_dotted_specs() {
        assert_eq!(
            Style::from_dotted_str("red").render("x", ColorMode::TrueColor),
            Style::new("red").render("x", ColorMode::TrueColor)
        );

        let foreground = Style::builder()
            .black()
            .red()
            .green()
            .yellow()
            .blue()
            .magenta()
            .cyan()
            .white();
        assert_eq!(
            foreground.render("x", ColorMode::TrueColor),
            "\x1b[37mx\x1b[0m"
        );

        let background = Style::builder()
            .on_black()
            .on_red()
            .on_green()
            .on_yellow()
            .on_blue()
            .on_magenta()
            .on_cyan()
            .on_white();
        assert_eq!(
            background.render("x", ColorMode::TrueColor),
            "\x1b[47mx\x1b[0m"
        );

        assert_eq!(
            Style::builder()
                .color256(42)
                .render("x", ColorMode::TrueColor),
            Style::new("42").render("x", ColorMode::TrueColor)
        );
        assert_eq!(
            Style::builder()
                .true_color(255, 0, 0)
                .render("x", ColorMode::TrueColor),
            Style::new("#ff0000").render("x", ColorMode::TrueColor)
        );
        assert_eq!(
            Style::builder()
                .on_color256(17)
                .render("x", ColorMode::TrueColor),
            Style::new("on_17").render("x", ColorMode::TrueColor)
        );
        assert_eq!(
            Style::builder()
                .on_true_color(17, 34, 51)
                .render("x", ColorMode::TrueColor),
            Style::new("on_#112233").render("x", ColorMode::TrueColor)
        );
        assert_eq!(
            Style::builder()
                .fg(Color::Red)
                .bg(Color::Blue)
                .render("x", ColorMode::TrueColor),
            "\x1b[31m\x1b[44mx\x1b[0m"
        );
        assert_eq!(
            Style::builder()
                .attr(Attribute::Bold)
                .render("x", ColorMode::TrueColor),
            "\x1b[1mx\x1b[0m"
        );
        assert_eq!(
            Style::builder()
                .bright()
                .red()
                .render("x", ColorMode::TrueColor),
            Style::new("bright.red").render("x", ColorMode::TrueColor)
        );
        assert_eq!(
            Style::builder()
                .on_bright()
                .on_green()
                .render("x", ColorMode::TrueColor),
            Style::new("on_bright.on_green").render("x", ColorMode::TrueColor)
        );

        let attributes = Style::builder()
            .bold()
            .dim()
            .italic()
            .underlined()
            .blink()
            .blink_fast()
            .reverse()
            .hidden()
            .strikethrough();
        assert_eq!(
            attributes.spec(),
            "bold.dim.italic.underlined.blink.blink_fast.reverse.hidden.strikethrough"
        );
        assert_eq!(
            attributes.render("x", ColorMode::TrueColor),
            "\x1b[1m\x1b[2m\x1b[3m\x1b[4m\x1b[5m\x1b[6m\x1b[7m\x1b[8m\x1b[9mx\x1b[0m"
        );
    }

    #[test]
    fn accessor_and_debug() {
        let style = Style::new("red");
        assert_eq!(style.spec(), "red");
        assert_eq!(format!("{style:?}"), "Style { spec: \"red\" }");
    }
}
