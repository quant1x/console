// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

//! 对拍：按 `tests/parity_cases.tsv` 校验 Rust 实现。
//!
//! 语料由 Python spec 生成并提交，Python 侧 `console/parity_test.py` 读同一份
//! 文件；两边输出必须逐字一致。

use std::fs;
use std::path::PathBuf;

use console::color::{ColorMode, Style};
use console::width::{Align, measure_text_width, pad_and_truncate, truncate_with};

fn decode(hex: &str) -> String {
    assert!(hex.len().is_multiple_of(2), "十六进制长度必须为偶数: {hex}");
    let mut bytes = Vec::with_capacity(hex.len() / 2);
    let mut i = 0;
    while i < hex.len() {
        bytes.push(u8::from_str_radix(&hex[i..i + 2], 16).expect("合法十六进制"));
        i += 2;
    }
    String::from_utf8(bytes).expect("合法 UTF-8")
}

fn mode(name: &str) -> ColorMode {
    match name {
        "none" => ColorMode::None,
        "16" => ColorMode::Ansi16,
        "256" => ColorMode::Ansi256,
        "true" => ColorMode::TrueColor,
        other => panic!("未知色深: {other}"),
    }
}

fn run(op: &str, text: &str, a: &str, b: &str, c: &str) -> String {
    match op {
        "measure" => measure_text_width(text).to_string(),
        "truncate" => truncate_with(text, a.parse().expect("宽度"), &decode(b)),
        "pad" => {
            let align = match b {
                "<" => Align::Left,
                "^" => Align::Center,
                _ => Align::Right,
            };
            pad_and_truncate(text, a.parse().expect("宽度"), align, c == "1")
        }
        "style" => Style::new(&decode(a)).render(text, mode(b)),
        other => panic!("未知 op: {other}"),
    }
}

#[test]
fn golden_cases_match_python_spec() {
    let path = PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("tests/parity_cases.tsv");
    let data = fs::read_to_string(&path).expect("读取对拍语料");
    let mut count = 0;
    for (index, line) in data.lines().enumerate() {
        if line.is_empty() || line.starts_with('#') {
            continue;
        }
        let fields: Vec<&str> = line.split('\t').collect();
        assert_eq!(fields.len(), 6, "第 {} 行列数不对", index + 1);
        let got = run(
            fields[0],
            &decode(fields[1]),
            fields[2],
            fields[3],
            fields[4],
        );
        assert_eq!(
            got,
            decode(fields[5]),
            "第 {} 行对拍失败: {line}",
            index + 1
        );
        count += 1;
    }
    assert!(count > 0, "对拍语料为空");
}
