// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

//! Quant1X 终端基础能力。
//!
//! 能力按模块收敛：`width` 负责字符宽度与 ANSI 安全切片，`color` 负责着色开关、
//! 色深探测与样式渲染。Python 实现是语义锚点（spec），Rust 侧按同一契约对齐。
//!
//! ```
//! use console::width::{measure_text_width, truncate};
//! use console::color::{ColorMode, Style};
//!
//! assert_eq!(measure_text_width("\x1b[31m中文\x1b[0m"), 4);
//! assert_eq!(truncate("很长的一段中文标题", 11), "很长的一段…");
//! let red = Style::new("#ff0000");
//! assert_eq!(red.render("涨幅", ColorMode::Ansi16), "\x1b[91m涨幅\x1b[0m");
//! ```

#![forbid(unsafe_code)]

pub mod color;
pub mod width;

pub use color::{
    ColorChoice, ColorMode, Style, apply_ansi_style, color_supported, detect_color_mode,
};
pub use width::{
    Align, DEFAULT_WIDTH, Width, ansi_segments, ansi_slice, char_width, measure_text_width,
    pad_and_truncate, str_width, truncate, truncate_with,
};

/// 本 crate 的版本（`Cargo.toml`）。
pub const VERSION: &str = env!("CARGO_PKG_VERSION");
