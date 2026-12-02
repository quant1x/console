// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

//! 字符宽度与 ANSI 序列处理。
//!
//! spec: `console/width.py`。
//!
//! 宽度以终端列为单位：半角字符 1 列，东亚宽字符 2 列，组合与控制字符 0 列。
//! 测宽跳过 ANSI 转义；`Width::set_default_cjk(true)` 把 Ambiguous 字符改为 2 列，
//! 该开关是进程级全局设置。

use std::sync::atomic::{AtomicBool, Ordering};

use unicode_width::UnicodeWidthChar;

static CJK_WIDE: AtomicBool = AtomicBool::new(false);

/// 宽度测量入口；开关值在进程内共享，所有实例看到同一设置。
#[derive(Clone, Copy, Debug, Default)]
pub struct Width;

/// 进程级默认实例，对齐 Python 的 `DEFAULT_WIDTH`。
pub const DEFAULT_WIDTH: Width = Width;

impl Width {
    /// 切换 Ambiguous 字符的宽度口径。
    ///
    /// :param is_cjk: 为 `true` 时 Ambiguous 字符按 2 列计
    pub fn set_default_cjk(self, is_cjk: bool) {
        CJK_WIDE.store(is_cjk, Ordering::Relaxed);
    }

    /// 测单个字符的宽度。
    pub fn char(self, ch: char) -> usize {
        char_width(ch, CJK_WIDE.load(Ordering::Relaxed))
    }

    /// 测字符串的宽度，不跳过 ANSI 序列。
    pub fn str(self, s: &str) -> usize {
        str_width(s, CJK_WIDE.load(Ordering::Relaxed))
    }

    /// 测字符串的可见宽度，跳过 ANSI 序列。
    pub fn ansi_str(self, s: &str) -> usize {
        measure_text_width(s)
    }
}

/// 测单个字符的终端列数。
///
/// 控制字符记 0 列；其余交给 `unicode-width`；`cjk` 为真时 Ambiguous 字符按 2 列计。
pub fn char_width(ch: char, cjk: bool) -> usize {
    if ch.is_control() {
        return 0;
    }
    let width = if cjk {
        UnicodeWidthChar::width_cjk(ch)
    } else {
        UnicodeWidthChar::width(ch)
    };
    width.unwrap_or(0)
}

/// 逐字符累加宽度，不识别 ANSI 序列。
pub fn str_width(s: &str, cjk: bool) -> usize {
    s.chars().map(|ch| char_width(ch, cjk)).sum()
}

// ---------------------------------------------------------------------------
// ANSI 分段
// ---------------------------------------------------------------------------

const ANSI_START: u8 = 0;
const ANSI_S1: u8 = 1;
const ANSI_S2: u8 = 2;
const ANSI_S3: u8 = 3;
const ANSI_S4: u8 = 4;
const ANSI_S5: u8 = 5;
const ANSI_S6: u8 = 6;
const ANSI_S7: u8 = 7;
const ANSI_S8: u8 = 8;
const ANSI_S9: u8 = 9;
const ANSI_S10: u8 = 10;
const ANSI_S11: u8 = 11;
const ANSI_TRAP: u8 = 12;

fn is_final_state(state: u8) -> bool {
    matches!(
        state,
        ANSI_S3 | ANSI_S5 | ANSI_S6 | ANSI_S7 | ANSI_S8 | ANSI_S9 | ANSI_S11
    )
}

fn is_digit_0_2(c: char) -> bool {
    matches!(c, '0'..='2')
}

fn is_digit_3_9(c: char) -> bool {
    matches!(c, '3'..='9')
}

fn is_final_char(c: char) -> bool {
    matches!(
        c,
        'A'..='P' | 'R' | 'Z' | 'c' | 'q' | 'r' | 'y' | '=' | '>' | '<' | 'f'..='n'
    )
}

fn transition(state: u8, c: char) -> u8 {
    if c == '\x1b' || c == '\u{9b}' {
        return if state == ANSI_START {
            ANSI_S1
        } else {
            ANSI_TRAP
        };
    }

    if c == '(' || c == ')' {
        if state == ANSI_S1 {
            return ANSI_S2;
        }
        if state == ANSI_S2 || state == ANSI_S4 {
            return ANSI_S4;
        }
        return ANSI_TRAP;
    }

    if c == ';' {
        if state == ANSI_S1 || state == ANSI_S2 || state == ANSI_S4 {
            return ANSI_S4;
        }
        if matches!(state, ANSI_S5 | ANSI_S6 | ANSI_S7 | ANSI_S8 | ANSI_S10) {
            return ANSI_S10;
        }
        return ANSI_TRAP;
    }

    if matches!(c, '[' | '#' | '?') {
        if state == ANSI_S1 || state == ANSI_S2 || state == ANSI_S4 {
            return ANSI_S4;
        }
        return ANSI_TRAP;
    }

    if is_digit_0_2(c) {
        return match state {
            ANSI_S1 | ANSI_S4 => ANSI_S5,
            ANSI_S2 => ANSI_S3,
            ANSI_S5 => ANSI_S6,
            ANSI_S6 => ANSI_S7,
            ANSI_S7 => ANSI_S8,
            ANSI_S8 => ANSI_S9,
            ANSI_S10 => ANSI_S5,
            _ => ANSI_TRAP,
        };
    }

    if is_digit_3_9(c) {
        return match state {
            ANSI_S1 | ANSI_S2 | ANSI_S4 | ANSI_S10 => ANSI_S5,
            ANSI_S5 => ANSI_S6,
            ANSI_S6 => ANSI_S7,
            ANSI_S7 => ANSI_S8,
            ANSI_S8 => ANSI_S9,
            _ => ANSI_TRAP,
        };
    }

    if is_final_char(c) {
        return match state {
            ANSI_S1 | ANSI_S2 | ANSI_S4 | ANSI_S5 | ANSI_S6 | ANSI_S7 | ANSI_S8 | ANSI_S10 => {
                ANSI_S11
            }
            _ => ANSI_TRAP,
        };
    }

    ANSI_TRAP
}

/// 从 `start` 处的 ESC 开始匹配一个 ANSI 序列，返回结束字节下标。
fn match_ansi_code_at(s: &str, start: usize) -> Option<usize> {
    let mut state = ANSI_START;
    let mut maybe_end = None;
    for (offset, c) in s[start..].char_indices() {
        state = transition(state, c);
        if is_final_state(state) {
            maybe_end = Some(start + offset + c.len_utf8());
        }
        if state == ANSI_TRAP {
            break;
        }
    }
    maybe_end
}

/// 把字符串拆成 (文本, 是否 ANSI 序列) 的片段。
///
/// 只带 ESC 或停在 CSI 引导符上的片段按普通文本处理；进入参数位后（如 `\x1b[3`）
/// 按 ANSI 片段计，宽度为 0，与 Python spec 的分段状态机一致。
pub fn ansi_segments(s: &str) -> Vec<(&str, bool)> {
    let mut segments: Vec<(&str, bool)> = Vec::new();
    let mut start = 0;
    let mut i = 0;
    while i < s.len() {
        let ch = s[i..].chars().next().expect("i 落在字符边界上");
        if (ch == '\x1b' || ch == '\u{9b}')
            && let Some(end) = match_ansi_code_at(s, i)
        {
            if i > start {
                segments.push((&s[start..i], false));
            }
            segments.push((&s[i..end], true));
            start = end;
            i = end;
            continue;
        }
        i += ch.len_utf8();
    }
    if start < s.len() {
        segments.push((&s[start..], false));
    }
    segments
}

/// 测可见宽度：跳过 ANSI 转义，只累加文本片段。
pub fn measure_text_width(s: &str) -> usize {
    let cjk = CJK_WIDE.load(Ordering::Relaxed);
    ansi_segments(s)
        .iter()
        .filter(|(_, is_ansi)| !is_ansi)
        .map(|(text, _)| str_width(text, cjk))
        .sum()
}

/// 按可见列区间取子串，保留区间内出现的 ANSI 序列。
///
/// 区间是左闭右开的可见列范围；宽字符不会被切开，跨越边界的整字丢弃。
pub fn ansi_slice(s: &str, start: usize, end: usize) -> String {
    if end <= start {
        return String::new();
    }

    let mut out = String::new();
    let mut col = 0;
    for (text, is_ansi) in ansi_segments(s) {
        if is_ansi {
            out.push_str(text);
            continue;
        }
        for ch in text.chars() {
            let w = DEFAULT_WIDTH.char(ch);
            if start <= col && col + w <= end {
                out.push(ch);
            }
            col += w;
            if col > end {
                break;
            }
        }
        if col > end {
            break;
        }
    }
    out
}

/// 文本对齐方式，对应 Python 的 `"<"` / `"^"` / `">"`。
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Align {
    Left,
    Center,
    Right,
}

/// 把字符串补到指定可见宽度，必要时先截断。
pub fn pad_and_truncate(s: &str, width: usize, align: Align, truncate_text: bool) -> String {
    if width == 0 {
        return String::new();
    }
    let mut cols = measure_text_width(s);
    let mut text = s.to_string();
    if cols == width {
        return text;
    }
    if cols > width {
        if !truncate_text {
            return text;
        }
        let start_col = match align {
            Align::Center => (cols - width) / 2,
            Align::Right => cols - width,
            Align::Left => 0,
        };
        text = ansi_slice(&text, start_col, start_col + width);
        cols = measure_text_width(&text);
    }

    let pad = width - cols;
    let (left_pad, right_pad) = match align {
        Align::Center => (pad / 2, pad - pad / 2),
        Align::Right => (pad, 0),
        Align::Left => (0, pad),
    };
    format!("{}{}{}", " ".repeat(left_pad), text, " ".repeat(right_pad))
}

/// 把字符串截到指定可见宽度，超出部分用 `…` 收尾。
pub fn truncate(s: &str, width: usize) -> String {
    truncate_with(s, width, "…")
}

/// 把字符串截到指定可见宽度，超出部分用指定省略号收尾。
///
/// 截断后若仍带着未闭合的 SGR 序列，自动补一个复位序列，避免颜色外溢。
pub fn truncate_with(s: &str, width: usize, ellipsis: &str) -> String {
    if width == 0 {
        return String::new();
    }
    if measure_text_width(s) <= width {
        return s.to_string();
    }
    let ellipsis_width = measure_text_width(ellipsis);
    let mut out = if ellipsis_width >= width {
        ansi_slice(s, 0, width)
    } else {
        let mut out = ansi_slice(s, 0, width - ellipsis_width);
        out.push_str(ellipsis);
        out
    };
    if out.contains("\x1b[") && !out.ends_with("\x1b[0m") {
        out.push_str("\x1b[0m");
    }
    out
}

#[cfg(test)]
mod tests {
    use super::*;

    const RED: &str = "\x1b[31m";
    const RESET: &str = "\x1b[0m";

    #[test]
    fn char_width_covers_ascii_cjk_emoji_and_zero_width() {
        assert_eq!(char_width('a', false), 1);
        assert_eq!(char_width('中', false), 2);
        assert_eq!(char_width('，', false), 2);
        assert_eq!(char_width('😀', false), 2);
        assert_eq!(char_width('\x00', false), 0);
        assert_eq!(char_width('\x1b', false), 0);
        assert_eq!(char_width('\u{0301}', false), 0);
        assert_eq!(char_width('\u{200b}', false), 0);
        assert_eq!(char_width('\u{fe0f}', false), 0);
    }

    #[test]
    fn cjk_switch_changes_ambiguous_width() {
        assert_eq!(DEFAULT_WIDTH.char('±'), 1);
        DEFAULT_WIDTH.set_default_cjk(true);
        assert_eq!(DEFAULT_WIDTH.char('±'), 2);
        assert_eq!(DEFAULT_WIDTH.str("±"), 2);
        assert_eq!(measure_text_width("±"), 2);
        DEFAULT_WIDTH.set_default_cjk(false);
        assert_eq!(DEFAULT_WIDTH.char('±'), 1);
    }

    #[test]
    fn ansi_segments_split_out_sequences() {
        assert_eq!(ansi_segments("abc"), vec![("abc", false)]);
        assert_eq!(
            ansi_segments(&format!("{RED}abc{RESET}")),
            vec![(RED, true), ("abc", false), (RESET, true)]
        );
        assert_eq!(ansi_segments("\x1b"), vec![("\x1b", false)]);
        assert_eq!(ansi_segments("\x1b[3"), vec![("\x1b[3", true)]);
    }

    #[test]
    fn measure_skips_ansi() {
        assert_eq!(measure_text_width(&format!("{RED}abc{RESET}")), 3);
        assert_eq!(measure_text_width(&format!("{RED}中文{RESET}")), 4);
        assert_eq!(measure_text_width(""), 0);
    }

    #[test]
    fn ansi_slice_keeps_styles_and_whole_wide_chars() {
        assert_eq!(ansi_slice("abcdef", 1, 4), "bcd");
        assert_eq!(ansi_slice("abcdef", 0, 0), "");
        assert_eq!(
            ansi_slice(&format!("{RED}abc{RESET}"), 1, 3),
            format!("{RED}bc{RESET}")
        );
        assert_eq!(ansi_slice("中文", 1, 3), "");
        assert_eq!(ansi_slice("中文", 0, 2), "中");
        assert_eq!(ansi_slice("中文", 2, 4), "文");
    }

    #[test]
    fn padding_follows_alignment() {
        assert_eq!(pad_and_truncate("abc", 5, Align::Left, true), "abc  ");
        assert_eq!(pad_and_truncate("abc", 5, Align::Center, true), " abc ");
        assert_eq!(pad_and_truncate("abc", 5, Align::Right, true), "  abc");
        assert_eq!(pad_and_truncate("中文", 6, Align::Left, true), "中文  ");
        assert_eq!(pad_and_truncate("abcdef", 3, Align::Left, true), "abc");
        assert_eq!(pad_and_truncate("abcdef", 3, Align::Left, false), "abcdef");
        assert_eq!(pad_and_truncate("abc", 0, Align::Left, true), "");
    }

    #[test]
    fn truncate_adds_ellipsis_and_reset() {
        assert_eq!(truncate("abc", 5), "abc");
        assert_eq!(truncate("abcdef", 4), "abc…");
        assert_eq!(truncate("中文标题", 5), "中文…");
        assert_eq!(measure_text_width(&truncate("中文标题", 5)), 5);
        assert_eq!(truncate("abcdef", 1), "a");
        assert_eq!(truncate("abcdef", 0), "");
        let out = truncate(&format!("{RED}abcdef{RESET}"), 4);
        assert_eq!(out, format!("{RED}abc…{RESET}"));
        assert_eq!(measure_text_width(&out), 4);
        assert_eq!(
            truncate_with(&format!("{RED}abcdef"), 3, RESET),
            format!("{RED}abc{RESET}")
        );
    }

    #[test]
    fn width_instance_str_and_ansi_str() {
        assert_eq!(DEFAULT_WIDTH.str("a中"), 3);
        assert_eq!(DEFAULT_WIDTH.ansi_str(&format!("{RED}a中{RESET}")), 3);
    }

    #[test]
    fn pad_exact_and_center_right_truncation() {
        assert_eq!(pad_and_truncate("abc", 3, Align::Left, true), "abc");
        assert_eq!(pad_and_truncate("abcdef", 3, Align::Center, true), "bcd");
        assert_eq!(pad_and_truncate("abcdef", 3, Align::Right, true), "def");
    }

    #[test]
    fn transition_table_matches_spec() {
        for esc in ['\x1b', '\u{9b}'] {
            assert_eq!(transition(ANSI_START, esc), ANSI_S1);
            assert_eq!(transition(ANSI_S1, esc), ANSI_TRAP);
        }
        for c in ['(', ')'] {
            assert_eq!(transition(ANSI_S1, c), ANSI_S2);
            assert_eq!(transition(ANSI_S2, c), ANSI_S4);
            assert_eq!(transition(ANSI_S4, c), ANSI_S4);
            assert_eq!(transition(ANSI_S3, c), ANSI_TRAP);
        }
        for state in [ANSI_S1, ANSI_S2, ANSI_S4] {
            assert_eq!(transition(state, ';'), ANSI_S4);
        }
        for state in [ANSI_S5, ANSI_S6, ANSI_S7, ANSI_S8, ANSI_S10] {
            assert_eq!(transition(state, ';'), ANSI_S10);
        }
        assert_eq!(transition(ANSI_S3, ';'), ANSI_TRAP);

        for c in ['[', '#', '?'] {
            assert_eq!(transition(ANSI_S1, c), ANSI_S4);
            assert_eq!(transition(ANSI_S2, c), ANSI_S4);
            assert_eq!(transition(ANSI_S4, c), ANSI_S4);
            assert_eq!(transition(ANSI_S5, c), ANSI_TRAP);
        }

        for state in [ANSI_S1, ANSI_S4] {
            assert_eq!(transition(state, '0'), ANSI_S5);
        }
        assert_eq!(transition(ANSI_S2, '0'), ANSI_S3);
        assert_eq!(transition(ANSI_S5, '0'), ANSI_S6);
        assert_eq!(transition(ANSI_S6, '0'), ANSI_S7);
        assert_eq!(transition(ANSI_S7, '0'), ANSI_S8);
        assert_eq!(transition(ANSI_S8, '0'), ANSI_S9);
        assert_eq!(transition(ANSI_S10, '0'), ANSI_S5);
        for state in [ANSI_START, ANSI_S3, ANSI_S9, ANSI_S11, ANSI_TRAP] {
            assert_eq!(transition(state, '0'), ANSI_TRAP);
        }

        for state in [ANSI_S1, ANSI_S2, ANSI_S4, ANSI_S10] {
            assert_eq!(transition(state, '9'), ANSI_S5);
        }
        assert_eq!(transition(ANSI_S5, '9'), ANSI_S6);
        assert_eq!(transition(ANSI_S6, '9'), ANSI_S7);
        assert_eq!(transition(ANSI_S7, '9'), ANSI_S8);
        assert_eq!(transition(ANSI_S8, '9'), ANSI_S9);
        for state in [ANSI_START, ANSI_S3, ANSI_S9, ANSI_S11, ANSI_TRAP] {
            assert_eq!(transition(state, '9'), ANSI_TRAP);
        }

        for state in [
            ANSI_S1, ANSI_S2, ANSI_S4, ANSI_S5, ANSI_S6, ANSI_S7, ANSI_S8, ANSI_S10,
        ] {
            assert_eq!(transition(state, 'm'), ANSI_S11);
        }
        for state in [ANSI_START, ANSI_S3, ANSI_S9, ANSI_S11, ANSI_TRAP] {
            assert_eq!(transition(state, 'm'), ANSI_TRAP);
        }

        assert_eq!(transition(ANSI_S1, 'x'), ANSI_TRAP);
        assert!(is_final_char('A'));
        assert!(is_final_char('R'));
        assert!(is_final_char('c'));
        assert!(is_final_char('n'));
        assert!(!is_final_char('x'));
    }
}
