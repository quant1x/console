// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

#include <iostream>
#include <string>

#include "console/color.h"
#include "console/width.h"

int main() {
    if (console::measure_text_width("中文") != 4) {
        std::cerr << "宽度计算不符合预期\n";
        return 1;
    }
    const auto styled = console::Style("green.bold").render("ok", console::ColorMode::Ansi16);
    if (styled != "\x1b[32m\x1b[1mok\x1b[0m") {
        std::cerr << "样式渲染不符合预期\n";
        return 1;
    }
    std::cout << "console_test_package passed\n";
    return 0;
}
