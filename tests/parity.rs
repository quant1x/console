// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

//! 对拍：按 `tests/parity_cases_console_rs.tsv` 校验 console-rs 基准输出。

use std::fs;
use std::path::PathBuf;

use console::{Alignment, Style, measure_text_width, pad_str, strip_ansi_codes, truncate_str};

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

fn alignment(name: &str) -> Alignment {
    match name {
        "l" => Alignment::Left,
        "c" => Alignment::Center,
        "r" => Alignment::Right,
        other => panic!("未知对齐: {other}"),
    }
}

fn run(op: &str, text: &str, a: &str, b: &str, c: &str) -> String {
    match op {
        "measure" => measure_text_width(text).to_string(),
        "strip" => strip_ansi_codes(text).into_owned(),
        "truncate" => truncate_str(text, a.parse().expect("宽度"), &decode(b)).into_owned(),
        "pad" => {
            let tail = if c == "-" { None } else { Some(decode(c)) };
            pad_str(
                text,
                a.parse().expect("宽度"),
                alignment(b),
                tail.as_deref(),
            )
            .into_owned()
        }
        "style" => Style::from_dotted_str(&decode(a))
            .apply_to(text)
            .force_styling(true)
            .to_string(),
        other => panic!("未知 op: {other}"),
    }
}

#[test]
fn golden_cases_match_console_rs() {
    let path = PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("tests/parity_cases_console_rs.tsv");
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
