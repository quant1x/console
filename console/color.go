// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

package console

import (
	"os"
	"strconv"
	"strings"
)

// ColorChoice 是着色开关，取值与命令行 `--color` 一致。
type ColorChoice string

const (
	// ColorAuto 依 tty 与环境变量判定是否着色。
	ColorAuto ColorChoice = "auto"
	// ColorAlways 强制着色。
	ColorAlways ColorChoice = "always"
	// ColorNever 强制不着色。
	ColorNever ColorChoice = "never"
)

// ColorMode 是终端可表示的色深。
type ColorMode int

const (
	// ColorNone 不输出颜色。
	ColorNone ColorMode = iota
	// ColorANSI16 16 色。
	ColorANSI16
	// ColorANSI256 256 色。
	ColorANSI256
	// ColorTrueColor 真彩色。
	ColorTrueColor
)

// IsTerminal 判断文件是否指向终端。
func IsTerminal(f *os.File) bool {
	if f == nil {
		return false
	}
	info, err := f.Stat()
	if err != nil {
		return false
	}
	return info.Mode()&os.ModeCharDevice != 0
}

// DetectColorMode 判定目标流的色深，环境变量取自进程。
func DetectColorMode(isTTY bool, choice ColorChoice) ColorMode {
	return DetectColorModeWith(isTTY, choice, func(key string) (string, bool) {
		return os.LookupEnv(key)
	})
}

// DetectColorModeWith 判定目标流的色深，环境变量由 lookup 提供。
//
// 判定顺序：
//  1. `never` → `ColorNone`。
//  2. `auto` 时，`CLICOLOR_FORCE` / `FORCE_COLOR`（非空且非 `0`）可越过后续关闭
//     条件；否则 `NO_COLOR` 非空、`CLICOLOR=0`、`TERM=dumb`、目标流不是终端，任一
//     条命中即 `ColorNone`。
//  3. 色深依次看 `COLORTERM`、`TERM` 含 `256color`；无信号时 `always` 按 256 色、
//     `auto` 按 16 色。
func DetectColorModeWith(isTTY bool, choice ColorChoice, lookup func(string) (string, bool)) ColorMode {
	if choice == ColorNever {
		return ColorNone
	}

	if choice == ColorAuto && !isForced(lookup) {
		if value, ok := lookup("NO_COLOR"); ok && value != "" {
			return ColorNone
		}
		if value, ok := lookup("CLICOLOR"); ok && value == "0" {
			return ColorNone
		}
		if value, ok := lookup("TERM"); ok && strings.EqualFold(value, "dumb") {
			return ColorNone
		}
		if !isTTY {
			return ColorNone
		}
	}

	if depth, ok := detectDepth(lookup); ok {
		return depth
	}
	if choice == ColorAlways {
		return ColorANSI256
	}
	return ColorANSI16
}

// ColorSupported 判断目标流是否应输出颜色。
func ColorSupported(isTTY bool) bool {
	return DetectColorMode(isTTY, ColorAuto) != ColorNone
}

func isForced(lookup func(string) (string, bool)) bool {
	for _, key := range []string{"CLICOLOR_FORCE", "FORCE_COLOR"} {
		if value, ok := lookup(key); ok && value != "" && value != "0" {
			return true
		}
	}
	return false
}

func detectDepth(lookup func(string) (string, bool)) (ColorMode, bool) {
	if value, ok := lookup("COLORTERM"); ok {
		lower := strings.ToLower(value)
		if lower == "truecolor" || lower == "24bit" {
			return ColorTrueColor, true
		}
	}
	if value, ok := lookup("TERM"); ok && strings.Contains(strings.ToLower(value), "256color") {
		return ColorANSI256, true
	}
	return ColorNone, false
}

// ---------------------------------------------------------------------------
// 色深降级：RGB → 256 → 16
// ---------------------------------------------------------------------------

var xterm16 = [16][3]uint8{
	{0, 0, 0}, {128, 0, 0}, {0, 128, 0}, {128, 128, 0},
	{0, 0, 128}, {128, 0, 128}, {0, 128, 128}, {192, 192, 192},
	{128, 128, 128}, {255, 0, 0}, {0, 255, 0}, {255, 255, 0},
	{0, 0, 255}, {255, 0, 255}, {0, 255, 255}, {255, 255, 255},
}

var cube = [6]uint8{0, 95, 135, 175, 215, 255}

func rgbTo256(r, g, b uint8) uint8 {
	if r == g && g == b {
		if r < 8 {
			return 16
		}
		if r > 248 {
			return 231
		}
		return uint8(232 + int((float64(r)-8.0)/247.0*24.0+0.5))
	}
	level := func(v uint8) int {
		if v < 48 {
			return 0
		}
		if v < 114 {
			return 1
		}
		return int((v - 35) / 40)
	}
	return uint8(16 + 36*level(r) + 6*level(g) + level(b))
}

func rgb256ToRGB(n uint8) (uint8, uint8, uint8) {
	if n < 16 {
		c := xterm16[n]
		return c[0], c[1], c[2]
	}
	if n < 232 {
		m := int(n - 16)
		return cube[m/36], cube[(m%36)/6], cube[m%6]
	}
	gray := uint8(8 + int(n-232)*10)
	return gray, gray, gray
}

func nearest16(r, g, b uint8) uint8 {
	best := 0
	bestDistance := -1
	for index, c := range xterm16 {
		dr := int(r) - int(c[0])
		dg := int(g) - int(c[1])
		db := int(b) - int(c[2])
		distance := dr*dr + dg*dg + db*db
		if bestDistance < 0 || distance < bestDistance {
			best = index
			bestDistance = distance
		}
	}
	return uint8(best)
}

func sgr16(index uint8, foreground bool) string {
	if foreground {
		if index >= 8 {
			return strconv.Itoa(90 + int(index) - 8)
		}
		return strconv.Itoa(30 + int(index))
	}
	if index >= 8 {
		return strconv.Itoa(100 + int(index) - 8)
	}
	return strconv.Itoa(40 + int(index))
}

// ---------------------------------------------------------------------------
// 样式说明符
// ---------------------------------------------------------------------------

type styleSpec struct {
	fg       uint8
	fgSet    bool
	fg256    int
	fgRGB    [3]uint8
	fgIsRGB  bool
	fgBright bool
	bg       uint8
	bgSet    bool
	bg256    int
	bgRGB    [3]uint8
	bgIsRGB  bool
	bgBright bool
	attrBits uint16
}

var fgNames = map[string]uint8{
	"black": 0, "red": 1, "green": 2, "yellow": 3,
	"blue": 4, "magenta": 5, "cyan": 6, "white": 7,
}

var attrNames = map[string]uint16{
	"bold": 1 << 0, "dim": 1 << 1, "italic": 1 << 2, "underlined": 1 << 3,
	"blink": 1 << 4, "blink_fast": 1 << 5, "reverse": 1 << 6,
	"hidden": 1 << 7, "strikethrough": 1 << 8,
}

func parseHex(value string) (uint8, bool) {
	if len(value) != 2 {
		return 0, false
	}
	n, err := strconv.ParseUint(value, 16, 8)
	if err != nil {
		return 0, false
	}
	return uint8(n), true
}

func parseRGB(hex string) ([3]uint8, bool) {
	var out [3]uint8
	if len(hex) != 6 {
		return out, false
	}
	for i := 0; i < 3; i++ {
		v, ok := parseHex(hex[i*2 : i*2+2])
		if !ok {
			return out, false
		}
		out[i] = v
	}
	return out, true
}

func parseDottedStyle(spec string) styleSpec {
	out := styleSpec{fg256: -1, bg256: -1}
	for _, part := range strings.Split(spec, ".") {
		if index, ok := fgNames[part]; ok {
			out.fg = index
			out.fgSet = true
			continue
		}
		switch part {
		case "bright":
			out.fgBright = true
			continue
		case "on_bright":
			out.bgBright = true
			continue
		}
		if name, ok := strings.CutPrefix(part, "on_"); ok {
			if index, ok := fgNames[name]; ok {
				out.bg = index
				out.bgSet = true
				continue
			}
			if hex, ok := strings.CutPrefix(name, "#"); ok {
				if rgb, ok := parseRGB(hex); ok {
					out.bgRGB = rgb
					out.bgIsRGB = true
				}
				continue
			}
			if n, err := strconv.Atoi(name); err == nil && n >= 0 && n <= 255 {
				out.bg256 = n
			}
			continue
		}
		if bits, ok := attrNames[part]; ok {
			out.attrBits |= bits
			continue
		}
		if hex, ok := strings.CutPrefix(part, "#"); ok {
			if rgb, ok := parseRGB(hex); ok {
				out.fgRGB = rgb
				out.fgIsRGB = true
			}
			continue
		}
		if n, err := strconv.Atoi(part); err == nil && n >= 0 && n <= 255 {
			out.fg256 = n
		}
	}
	return out
}

func fgParam(s styleSpec, mode ColorMode) (string, bool) {
	if s.fgIsRGB {
		r, g, b := s.fgRGB[0], s.fgRGB[1], s.fgRGB[2]
		switch mode {
		case ColorTrueColor:
			return "38;2;" + strconv.Itoa(int(r)) + ";" + strconv.Itoa(int(g)) + ";" + strconv.Itoa(int(b)), true
		case ColorANSI256:
			return "38;5;" + strconv.Itoa(int(rgbTo256(r, g, b))), true
		default:
			return sgr16(nearest16(r, g, b), true), true
		}
	}
	if s.fg256 >= 0 {
		switch mode {
		case ColorTrueColor, ColorANSI256:
			return "38;5;" + strconv.Itoa(s.fg256), true
		default:
			r, g, b := rgb256ToRGB(uint8(s.fg256))
			return sgr16(nearest16(r, g, b), true), true
		}
	}
	if s.fgSet {
		if s.fgBright {
			switch mode {
			case ColorTrueColor, ColorANSI256:
				return "38;5;" + strconv.Itoa(int(s.fg)+8), true
			default:
				return sgr16(s.fg+8, true), true
			}
		}
		switch mode {
		case ColorTrueColor, ColorANSI256:
			return strconv.Itoa(30 + int(s.fg)), true
		default:
			return sgr16(s.fg, true), true
		}
	}
	return "", false
}

func bgParam(s styleSpec, mode ColorMode) (string, bool) {
	if s.bgIsRGB {
		r, g, b := s.bgRGB[0], s.bgRGB[1], s.bgRGB[2]
		switch mode {
		case ColorTrueColor:
			return "48;2;" + strconv.Itoa(int(r)) + ";" + strconv.Itoa(int(g)) + ";" + strconv.Itoa(int(b)), true
		case ColorANSI256:
			return "48;5;" + strconv.Itoa(int(rgbTo256(r, g, b))), true
		default:
			return sgr16(nearest16(r, g, b), false), true
		}
	}
	if s.bg256 >= 0 {
		switch mode {
		case ColorTrueColor, ColorANSI256:
			return "48;5;" + strconv.Itoa(s.bg256), true
		default:
			r, g, b := rgb256ToRGB(uint8(s.bg256))
			return sgr16(nearest16(r, g, b), false), true
		}
	}
	if s.bgSet {
		if s.bgBright {
			switch mode {
			case ColorTrueColor, ColorANSI256:
				return "48;5;" + strconv.Itoa(int(s.bg)+8), true
			default:
				return sgr16(s.bg+8, false), true
			}
		}
		switch mode {
		case ColorTrueColor, ColorANSI256:
			return strconv.Itoa(40 + int(s.bg)), true
		default:
			return sgr16(s.bg, false), true
		}
	}
	return "", false
}

// Style 是解析后的样式说明符。
type Style struct {
	spec   string
	parsed styleSpec
}

// NewStyle 解析点分样式说明符，无法识别的片段忽略。
func NewStyle(spec string) Style {
	return Style{spec: spec, parsed: parseDottedStyle(spec)}
}

// Spec 返回原始说明符。
func (s Style) Spec() string {
	return s.spec
}

// Render 给文本套上样式；ColorNone 或空文本、空说明符时原样返回。
func (s Style) Render(text string, mode ColorMode) string {
	if text == "" || s.spec == "" || mode == ColorNone {
		return text
	}
	var params []string
	if param, ok := fgParam(s.parsed, mode); ok {
		params = append(params, param)
	}
	if param, ok := bgParam(s.parsed, mode); ok {
		params = append(params, param)
	}
	for bit := 0; bit < 9; bit++ {
		if s.parsed.attrBits&(1<<bit) != 0 {
			params = append(params, strconv.Itoa(bit+1))
		}
	}
	if len(params) == 0 {
		return text
	}
	var b strings.Builder
	for _, param := range params {
		b.WriteString("\x1b[")
		b.WriteString(param)
		b.WriteByte('m')
	}
	b.WriteString(text)
	b.WriteString("\x1b[0m")
	return b.String()
}

// ApplyANSIStyle 按样式说明符给文本着色。
func ApplyANSIStyle(text, spec string, mode ColorMode) string {
	return NewStyle(spec).Render(text, mode)
}
