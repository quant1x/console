// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

// 字符宽度与 ANSI 序列处理。
//
// spec: console/width.py。
//
// 宽度以终端列为单位：半角 1 列、东亚宽字符 2 列、组合与控制字符 0 列；
// set_default_cjk(true) 把 East Asian Ambiguous 字符改为 2 列，进程级生效。

#pragma once
#ifndef CONSOLE_WIDTH_H
#define CONSOLE_WIDTH_H 1

#include <string>
#include <string_view>
#include <vector>

namespace console {

/// ANSI 分段结果：text 为片段文本，is_ansi 表示是否为转义序列。
struct AnsiSegment {
    std::string text;
    bool        is_ansi = false;
};

/// 测单个字符的列宽。
int char_width(char32_t cp, bool cjk = false);

/// 测字符串宽度，不识别 ANSI 序列。
int str_width(std::string_view text, bool cjk = false);

/// 测可见宽度：跳过 ANSI 转义，只累加文本片段。
int measure_text_width(std::string_view text);

/// 把字符串拆成 (文本, 是否 ANSI) 片段。
std::vector<AnsiSegment> ansi_segments(std::string_view text);

/// 按可见列区间 [start, end) 取子串，保留区间内的 ANSI 序列。
std::string ansi_slice(std::string_view text, int start, int end);

/// 把字符串补到指定可见宽度，必要时先截断；align 取 '<'、'^'、'>'。
std::string pad_and_truncate(std::string_view text, int width, char align, bool truncate);

/// 把字符串截到指定可见宽度，超出部分用 `…` 收尾。
std::string truncate(std::string_view text, int width);

/// 用指定省略号截断；若结果仍带未闭合 SGR，自动补复位序列。
std::string truncate_with(std::string_view text, int width, std::string_view ellipsis);

/// 切换 Ambiguous 字符的宽度口径，进程级生效。
void set_default_cjk(bool is_cjk);

/// 返回当前的 Ambiguous 宽度口径。
bool default_cjk();

/// 与 Python `DEFAULT_WIDTH` 对应的实例入口。
class Width {
public:
    void set_default_cjk(bool is_cjk) const;
    int  char_width(char32_t cp) const;
    int  str_width(std::string_view text) const;
    int  ansi_str(std::string_view text) const;
};

/// 进程级默认实例。
inline constexpr Width DEFAULT_WIDTH{};

} // namespace console

#endif // CONSOLE_WIDTH_H
