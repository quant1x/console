// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

#include <iostream>
#include <string>

#include "console/color.h"
#include "console/stream.h"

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

        bool stream_enabled(std::ostream &os) {
            const Choice choice = choice_of(os);
            if (choice == Choice::always) {
                return true;
            }
            if (choice == Choice::never) {
                return false;
            }
            if (&os == &std::cout) {
                return colors_enabled();
            }
            if (&os == &std::cerr || &os == &std::clog) {
                return colors_enabled_stderr();
            }
            return false;
        }

        std::string rgb_spec(std::uint8_t red, std::uint8_t green, std::uint8_t blue, bool background) {
            static constexpr char kDigits[] = "0123456789abcdef";
            std::string           spec      = background ? "on_#" : "#";
            for (const std::uint8_t value : {red, green, blue}) {
                spec.push_back(kDigits[value >> 4]);
                spec.push_back(kDigits[value & 0x0F]);
            }
            return spec;
        }

    }  // namespace

    std::ostream &colorize(std::ostream &os) {
        os.iword(override_index()) = static_cast<long>(Choice::always);
        return os;
    }

    std::ostream &nocolorize(std::ostream &os) {
        os.iword(override_index()) = static_cast<long>(Choice::never);
        return os;
    }

    bool is_colorized(std::ostream &os) {
        return stream_enabled(os);
    }

    std::ostream &style(std::ostream &os, std::string_view spec) {
        if (stream_enabled(os)) {
            os << Style::from_dotted_str(spec).codes();
        }
        return os;
    }

    std::ostream &reset(std::ostream &os) {
        if (stream_enabled(os)) {
            os << "\x1b[0m";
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

}  // namespace console::stream
