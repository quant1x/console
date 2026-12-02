// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

//! 以 console-rs 为基准生成五语言共用的对拍语料。
//!
//! 用法：`cargo run --example gen_parity > tests/parity_cases_console_rs.tsv`

use console::{Alignment, Style, strip_ansi_codes, style};

fn hex(text: &str) -> String {
    text.as_bytes()
        .iter()
        .map(|byte| format!("{byte:02x}"))
        .collect()
}

fn row(op: &str, input: &str, a: &str, b: &str, c: &str, expected: &str) -> String {
    format!("{op}\t{}\t{a}\t{b}\t{c}\t{}", hex(input), hex(expected))
}

fn main() {
    let texts = [
        "abc",
        "a b",
        "中文",
        "a中b",
        "😀",
        "e\u{0301}",
        "👨\u{200d}👩\u{200d}👧",
        "１２３",
        "\x1b[31m中文\x1b[0m",
        "\x1b[38;5;196mred\x1b[0m",
        "\x1b]0;title\x07text",
        "很长的一段中文标题",
        "",
        "\x1b[31mabcdef",
        "\x1b[3",
    ];
    let styles = [
        "red",
        "green.bold",
        "bright.red.on_blue",
        "#ff0000",
        "42",
        "on_17",
        "on_bright.on_green",
        "on_#112233",
        "dim.underlined",
        "blink_fast.strikethrough",
        "nope",
    ];

    println!(
        "# 对拍语料（console-rs 0.16.6 生成）：input / a / b / c / expected 为 UTF-8 十六进制，a/b/c 含义由 op 决定"
    );

    for text in texts {
        println!(
            "{}",
            row(
                "measure",
                text,
                "-",
                "-",
                "-",
                &console::measure_text_width(text).to_string()
            )
        );
        println!(
            "{}",
            row("strip", text, "-", "-", "-", &strip_ansi_codes(text))
        );
    }

    for text in texts {
        for width in [0_usize, 1, 3, 5, 10] {
            println!(
                "{}",
                row(
                    "truncate",
                    text,
                    &width.to_string(),
                    &hex("…"),
                    "-",
                    &console::truncate_str(text, width, "…")
                )
            );
        }
        println!(
            "{}",
            row(
                "truncate",
                text,
                "4",
                "",
                "-",
                &console::truncate_str(text, 4, "")
            )
        );
        println!(
            "{}",
            row(
                "truncate",
                text,
                "4",
                &hex("\x1b[0m"),
                "-",
                &console::truncate_str(text, 4, "\x1b[0m")
            )
        );
    }

    for text in texts {
        for width in [0_usize, 3, 8] {
            for (name, align) in [
                ("l", Alignment::Left),
                ("c", Alignment::Center),
                ("r", Alignment::Right),
            ] {
                println!(
                    "{}",
                    row(
                        "pad",
                        text,
                        &width.to_string(),
                        name,
                        "-",
                        &console::pad_str(text, width, align, None)
                    )
                );
                println!(
                    "{}",
                    row(
                        "pad",
                        text,
                        &width.to_string(),
                        name,
                        &hex("…"),
                        &console::pad_str(text, width, align, Some("…"))
                    )
                );
            }
        }
    }

    for text in ["涨幅x", "abc"] {
        for spec in styles {
            let rendered = Style::from_dotted_str(spec)
                .apply_to(text)
                .force_styling(true)
                .to_string();
            println!("{}", row("style", text, &hex(spec), "-", "-", &rendered));
        }
    }

    // 模板本身用 style() 触发一次，确保示例覆盖快捷入口。
    let _ = style("").force_styling(false);
}
