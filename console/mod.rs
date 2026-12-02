// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

//! Rust 实现入口：聚合 `width` 与 `color`，并重导出两模块的公共项。
//!
//! 对外路径与 crate 根一致：`console::width::*`、`console::color::*` 以及
//! `console::{Style, measure_text_width, ...}`。

pub mod color;
pub mod width;

pub use color::{
    Attribute, Color, ColorChoice, ColorMode, Style, apply_ansi_style, color_supported,
    detect_color_mode, detect_color_mode_with,
};
pub use width::{
    Align, DEFAULT_WIDTH, Width, ansi_segments, ansi_slice, char_width, measure_text_width,
    pad_and_truncate, str_width, truncate, truncate_with,
};
