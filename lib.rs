// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

//! Quant1X 终端基础能力。
//!
//! Rust 侧直接复用 [console-rs/console](https://github.com/console-rs/console)
//! 0.16.6：本 crate 只做 `pub use`，不再自研。Python / C++ / Go / Zig 以
//! Python spec 为锚点补齐同一套 API。
//!
//! ```
//! use console::{style, Style};
//!
//! println!("This is {} neat", style("quite").cyan());
//! let cyan = Style::new().cyan();
//! println!("{}", cyan.apply_to("quite"));
//! ```

#![forbid(unsafe_code)]

pub use console_rs::*;

/// 本 crate 的版本（`Cargo.toml`）。
pub const VERSION: &str = env!("CARGO_PKG_VERSION");
