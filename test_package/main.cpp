// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

#include <iostream>
#include <string>

#include <sstream>

#include "console/color.h"
#include "console/stream.h"
#include "console/width.h"

int main() {
    if (console::measure_text_width("中文") != 4) {
        std::cerr << "宽度计算不符合预期\n";
        return 1;
    }
    const auto styled = console::Style::from_dotted_str("green.bold").apply_to("ok").force_styling(true).str();
    if (styled != "\x1b[32m\x1b[1mok\x1b[0m") {
        std::cerr << "样式渲染不符合预期\n";
        return 1;
    }
    std::ostringstream stream;
    console::stream::colorize(stream);
    stream << console::stream::red << "ok" << console::stream::reset;
    if (stream.str() != "\x1b[31mok\x1b[0m") {
        std::cerr << "流式着色不符合预期\n";
        return 1;
    }
    std::cout << "console_test_package passed\n";
    return 0;
}
