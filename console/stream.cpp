// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

#include "console/stream.h"

#include <iostream>
#include <string>

#include "console/color.h"

namespace console::stream {
namespace {

enum class Choice : long { auto_detect = 0, always = 1, never = 2 };

int override_index() {
    static const int index = std::ios_base::xalloc();
    return index;
}

Choice choice_of(std::ostream &os) {
    return static_cast<Choice>(os.iword(override_index()));
}

int stream_fd(std::ostream &os) {
    if (&os == &std::cout) {
        return 1;
    }
    if (&os == &std::cerr || &os == &std::clog) {
        return 2;
    }
    return -1;
}

ColorMode mode_for(std::ostream &os) {
    const Choice choice = choice_of(os);
    if (choice == Choice::always) {
        return detect_color_mode(true, ColorChoice::Always);
    }
    if (choice == Choice::never) {
        return ColorMode::None;
    }
    const int fd = stream_fd(os);
    if (fd < 0) {
        return detect_color_mode(false, ColorChoice::Auto);
    }
    return detect_color_mode(is_terminal(fd), ColorChoice::Auto);
}

std::string rgb_spec(std::uint8_t red, std::uint8_t green, std::uint8_t blue, bool background) {
    static constexpr char kDigits[] = "0123456789abcdef";
    std::string           spec = background ? "on_#" : "#";
    for (const std::uint8_t value : {red, green, blue}) {
        spec.push_back(kDigits[value >> 4]);
        spec.push_back(kDigits[value & 0x0F]);
    }
    return spec;
}

} // namespace

std::ostream &colorize(std::ostream &os) {
    os.iword(override_index()) = static_cast<long>(Choice::always);
    return os;
}

std::ostream &nocolorize(std::ostream &os) {
    os.iword(override_index()) = static_cast<long>(Choice::never);
    return os;
}

bool is_colorized(std::ostream &os) {
    return mode_for(os) != ColorMode::None;
}

std::ostream &style(std::ostream &os, std::string_view spec) {
    const ColorMode mode = mode_for(os);
    if (mode == ColorMode::None) {
        return os;
    }
    os << Style(std::string(spec)).codes(mode);
    return os;
}

std::ostream &reset(std::ostream &os) {
    if (mode_for(os) != ColorMode::None) {
        os << ANSI_RESET;
    }
    return os;
}

std::ostream &rgb(std::ostream &os, std::uint8_t red, std::uint8_t green, std::uint8_t blue, bool background) {
    return style(os, rgb_spec(red, green, blue, background));
}

std::ostream &indexed(std::ostream &os, std::uint8_t index, bool background) {
    std::string spec = background ? "on_" : "";
    spec += std::to_string(index);
    return style(os, spec);
}

std::ostream &black(std::ostream &os) {
    return style(os, "black");
}

std::ostream &red(std::ostream &os) {
    return style(os, "red");
}

std::ostream &green(std::ostream &os) {
    return style(os, "green");
}

std::ostream &yellow(std::ostream &os) {
    return style(os, "yellow");
}

std::ostream &blue(std::ostream &os) {
    return style(os, "blue");
}

std::ostream &magenta(std::ostream &os) {
    return style(os, "magenta");
}

std::ostream &cyan(std::ostream &os) {
    return style(os, "cyan");
}

std::ostream &white(std::ostream &os) {
    return style(os, "white");
}

std::ostream &on_black(std::ostream &os) {
    return style(os, "on_black");
}

std::ostream &on_red(std::ostream &os) {
    return style(os, "on_red");
}

std::ostream &on_green(std::ostream &os) {
    return style(os, "on_green");
}

std::ostream &on_yellow(std::ostream &os) {
    return style(os, "on_yellow");
}

std::ostream &on_blue(std::ostream &os) {
    return style(os, "on_blue");
}

std::ostream &on_magenta(std::ostream &os) {
    return style(os, "on_magenta");
}

std::ostream &on_cyan(std::ostream &os) {
    return style(os, "on_cyan");
}

std::ostream &on_white(std::ostream &os) {
    return style(os, "on_white");
}

} // namespace console::stream
