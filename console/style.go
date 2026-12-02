// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

package console

import (
	"fmt"
	"os"
	"strconv"
	"strings"
)

// Attribute 是文本属性，值等于 SGR 参数减一。
type Attribute uint8

const (
	AttrBold Attribute = iota
	AttrDim
	AttrItalic
	AttrUnderlined
	AttrBlink
	AttrBlinkFast
	AttrReverse
	AttrHidden
	AttrStrikethrough
)

// Color 是终端颜色。
type Color struct {
	kind  uint8
	index uint8
	red   uint8
	green uint8
	blue  uint8
}

const (
	colorNamed uint8 = iota
	color256
	colorTrue
)

var (
	Black   = Color{kind: colorNamed, index: 0}
	Red     = Color{kind: colorNamed, index: 1}
	Green   = Color{kind: colorNamed, index: 2}
	Yellow  = Color{kind: colorNamed, index: 3}
	Blue    = Color{kind: colorNamed, index: 4}
	Magenta = Color{kind: colorNamed, index: 5}
	Cyan    = Color{kind: colorNamed, index: 6}
	White   = Color{kind: colorNamed, index: 7}
)

// Color256 构造 256 色。
func Color256(index uint8) Color {
	return Color{kind: color256, index: index}
}

// TrueColor 构造真彩色。
func TrueColor(red, green, blue uint8) Color {
	return Color{kind: colorTrue, red: red, green: green, blue: blue}
}

// Style 是可链式构建的样式。
type Style struct {
	fg       *Color
	bg       *Color
	fgBright bool
	bgBright bool
	attrs    uint16
	force    *bool
	stderr   bool
}

// NewStyle 返回空样式。
func NewStyle() *Style {
	return &Style{}
}

// StyleFromDotted 解析 console-rs 点分说明符。
func StyleFromDotted(spec string) *Style {
	style := NewStyle()
	for _, part := range strings.Split(spec, ".") {
		switch {
		case part == "bright":
			style.fgBright = true
		case part == "on_bright":
			style.bgBright = true
		case strings.HasPrefix(part, "on_#") && len(part) == 10:
			if r, g, b, ok := parseHex(part[4:]); ok {
				color := TrueColor(r, g, b)
				style.bg = &color
			}
		case strings.HasPrefix(part, "#") && len(part) == 7:
			if r, g, b, ok := parseHex(part[1:]); ok {
				color := TrueColor(r, g, b)
				style.fg = &color
			}
		case strings.HasPrefix(part, "on_"):
			name := part[3:]
			if color, ok := namedColor(name); ok {
				style.bg = &color
			} else if n, err := strconv.Atoi(name); err == nil && n >= 0 && n <= 255 {
				color := Color256(uint8(n))
				style.bg = &color
			}
		default:
			if attr, ok := attrByName(part); ok {
				style.attrs |= 1 << attr
			} else if color, ok := namedColor(part); ok {
				style.fg = &color
			} else if n, err := strconv.Atoi(part); err == nil && n >= 0 && n <= 255 {
				color := Color256(uint8(n))
				style.fg = &color
			}
		}
	}
	return style
}

func parseHex(hex string) (uint8, uint8, uint8, bool) {
	if len(hex) != 6 {
		return 0, 0, 0, false
	}
	r, err1 := strconv.ParseUint(hex[0:2], 16, 8)
	g, err2 := strconv.ParseUint(hex[2:4], 16, 8)
	b, err3 := strconv.ParseUint(hex[4:6], 16, 8)
	return uint8(r), uint8(g), uint8(b), err1 == nil && err2 == nil && err3 == nil
}

func namedColor(name string) (Color, bool) {
	names := map[string]Color{
		"black": Black, "red": Red, "green": Green, "yellow": Yellow,
		"blue": Blue, "magenta": Magenta, "cyan": Cyan, "white": White,
	}
	color, ok := names[name]
	return color, ok
}

func attrByName(name string) (Attribute, bool) {
	names := map[string]Attribute{
		"bold": AttrBold, "dim": AttrDim, "italic": AttrItalic, "underlined": AttrUnderlined,
		"blink": AttrBlink, "blink_fast": AttrBlinkFast, "reverse": AttrReverse,
		"hidden": AttrHidden, "strikethrough": AttrStrikethrough,
	}
	attr, ok := names[name]
	return attr, ok
}

// Fg 设置前景色。
func (s *Style) Fg(color Color) *Style {
	s.fg = &color
	return s
}

// Bg 设置背景色。
func (s *Style) Bg(color Color) *Style {
	s.bg = &color
	return s
}

func (s *Style) fgNamed(index uint8) *Style {
	return s.Fg(Color{kind: colorNamed, index: index})
}

// Black 设置前景为黑色。
func (s *Style) Black() *Style { return s.fgNamed(0) }

// Red 设置前景为红色。
func (s *Style) Red() *Style { return s.fgNamed(1) }

// Green 设置前景为绿色。
func (s *Style) Green() *Style { return s.fgNamed(2) }

// Yellow 设置前景为黄色。
func (s *Style) Yellow() *Style { return s.fgNamed(3) }

// Blue 设置前景为蓝色。
func (s *Style) Blue() *Style { return s.fgNamed(4) }

// Magenta 设置前景为洋红。
func (s *Style) Magenta() *Style { return s.fgNamed(5) }

// Cyan 设置前景为青色。
func (s *Style) Cyan() *Style { return s.fgNamed(6) }

// White 设置前景为白色。
func (s *Style) White() *Style { return s.fgNamed(7) }

// Color256 设置 256 色前景。
func (s *Style) Color256(index uint8) *Style { return s.Fg(Color256(index)) }

// TrueColor 设置真彩色前景。
func (s *Style) TrueColor(red, green, blue uint8) *Style { return s.Fg(TrueColor(red, green, blue)) }

func (s *Style) bgNamed(index uint8) *Style {
	return s.Bg(Color{kind: colorNamed, index: index})
}

// OnBlack 设置背景为黑色。
func (s *Style) OnBlack() *Style { return s.bgNamed(0) }

// OnRed 设置背景为红色。
func (s *Style) OnRed() *Style { return s.bgNamed(1) }

// OnGreen 设置背景为绿色。
func (s *Style) OnGreen() *Style { return s.bgNamed(2) }

// OnYellow 设置背景为黄色。
func (s *Style) OnYellow() *Style { return s.bgNamed(3) }

// OnBlue 设置背景为蓝色。
func (s *Style) OnBlue() *Style { return s.bgNamed(4) }

// OnMagenta 设置背景为洋红。
func (s *Style) OnMagenta() *Style { return s.bgNamed(5) }

// OnCyan 设置背景为青色。
func (s *Style) OnCyan() *Style { return s.bgNamed(6) }

// OnWhite 设置背景为白色。
func (s *Style) OnWhite() *Style { return s.bgNamed(7) }

// OnColor256 设置 256 色背景。
func (s *Style) OnColor256(index uint8) *Style { return s.Bg(Color256(index)) }

// OnTrueColor 设置真彩色背景。
func (s *Style) OnTrueColor(red, green, blue uint8) *Style { return s.Bg(TrueColor(red, green, blue)) }

// Bright 前景亮色。
func (s *Style) Bright() *Style { s.fgBright = true; return s }

// OnBright 背景亮色。
func (s *Style) OnBright() *Style { s.bgBright = true; return s }

// Attr 追加文本属性。
func (s *Style) Attr(attr Attribute) *Style {
	s.attrs |= 1 << attr
	return s
}

// Bold 加粗。
func (s *Style) Bold() *Style { return s.Attr(AttrBold) }

// Dim 变暗。
func (s *Style) Dim() *Style { return s.Attr(AttrDim) }

// Italic 斜体。
func (s *Style) Italic() *Style { return s.Attr(AttrItalic) }

// Underlined 下划线。
func (s *Style) Underlined() *Style { return s.Attr(AttrUnderlined) }

// Blink 闪烁。
func (s *Style) Blink() *Style { return s.Attr(AttrBlink) }

// BlinkFast 快速闪烁。
func (s *Style) BlinkFast() *Style { return s.Attr(AttrBlinkFast) }

// Reverse 反显。
func (s *Style) Reverse() *Style { return s.Attr(AttrReverse) }

// Hidden 隐藏。
func (s *Style) Hidden() *Style { return s.Attr(AttrHidden) }

// Strikethrough 删除线。
func (s *Style) Strikethrough() *Style { return s.Attr(AttrStrikethrough) }

// ForceStyling 覆盖自动着色判定。
func (s *Style) ForceStyling(value bool) *Style { s.force = &value; return s }

// ForStderr 指定 stderr。
func (s *Style) ForStderr() *Style { s.stderr = true; return s }

// ForStdout 指定 stdout。
func (s *Style) ForStdout() *Style { s.stderr = false; return s }

// ApplyTo 把样式绑定到值上。
func (s *Style) ApplyTo(value any) *StyledObject {
	return &StyledObject{style: s, value: value}
}

func (s *Style) enabled() bool {
	if s.force != nil {
		return *s.force
	}
	if s.stderr {
		return ColorsEnabledStderr()
	}
	return ColorsEnabled()
}

func (s *Style) render(value string) string {
	if !s.enabled() {
		return value
	}
	var b strings.Builder
	wrote := false
	if s.fg != nil {
		b.WriteString(colorCode(*s.fg, s.fgBright, true))
		wrote = true
	}
	if s.bg != nil {
		b.WriteString(colorCode(*s.bg, s.bgBright, false))
		wrote = true
	}
	for bit := 0; bit < 9; bit++ {
		if s.attrs&(1<<bit) != 0 {
			fmt.Fprintf(&b, "\x1b[%dm", bit+1)
			wrote = true
		}
	}
	if !wrote {
		return value
	}
	b.WriteString(value)
	b.WriteString("\x1b[0m")
	return b.String()
}

func colorCode(color Color, bright, foreground bool) string {
	if color.kind == colorTrue {
		if foreground {
			return fmt.Sprintf("\x1b[38;2;%d;%d;%dm", color.red, color.green, color.blue)
		}
		return fmt.Sprintf("\x1b[48;2;%d;%d;%dm", color.red, color.green, color.blue)
	}
	if color.kind == color256 {
		if foreground {
			return fmt.Sprintf("\x1b[38;5;%dm", color.index)
		}
		return fmt.Sprintf("\x1b[48;5;%dm", color.index)
	}
	if foreground {
		if bright {
			return fmt.Sprintf("\x1b[38;5;%dm", color.index+8)
		}
		return fmt.Sprintf("\x1b[%dm", color.index+30)
	}
	if bright {
		return fmt.Sprintf("\x1b[48;5;%dm", color.index+8)
	}
	return fmt.Sprintf("\x1b[%dm", color.index+40)
}

// StyledObject 是样式与值的绑定。
type StyledObject struct {
	style *Style
	value any
}

// String 渲染样式文本。
func (o *StyledObject) String() string {
	return o.style.render(fmt.Sprint(o.value))
}

// ForceStyling 覆盖自动着色判定。
func (o *StyledObject) ForceStyling(value bool) *StyledObject {
	o.style.ForceStyling(value)
	return o
}

// ForStderr 指定 stderr。
func (o *StyledObject) ForStderr() *StyledObject {
	o.style.ForStderr()
	return o
}

// Fg 委托给样式构建器。
func (o *StyledObject) Fg(color Color) *StyledObject {
	o.style.Fg(color)
	return o
}

// Bg 委托给样式构建器。
func (o *StyledObject) Bg(color Color) *StyledObject {
	o.style.Bg(color)
	return o
}

// Attr 委托给样式构建器。
func (o *StyledObject) Attr(attribute Attribute) *StyledObject {
	o.style.Attr(attribute)
	return o
}

// Color256 委托给样式构建器。
func (o *StyledObject) Color256(index uint8) *StyledObject {
	o.style.Color256(index)
	return o
}

// TrueColor 委托给样式构建器。
func (o *StyledObject) TrueColor(red, green, blue uint8) *StyledObject {
	o.style.TrueColor(red, green, blue)
	return o
}

// OnColor256 委托给样式构建器。
func (o *StyledObject) OnColor256(index uint8) *StyledObject {
	o.style.OnColor256(index)
	return o
}

// OnTrueColor 委托给样式构建器。
func (o *StyledObject) OnTrueColor(red, green, blue uint8) *StyledObject {
	o.style.OnTrueColor(red, green, blue)
	return o
}

// Black 委托给样式构建器。
func (o *StyledObject) Black() *StyledObject {
	o.style.Black()
	return o
}

// Red 委托给样式构建器。
func (o *StyledObject) Red() *StyledObject {
	o.style.Red()
	return o
}

// Green 委托给样式构建器。
func (o *StyledObject) Green() *StyledObject {
	o.style.Green()
	return o
}

// Yellow 委托给样式构建器。
func (o *StyledObject) Yellow() *StyledObject {
	o.style.Yellow()
	return o
}

// Blue 委托给样式构建器。
func (o *StyledObject) Blue() *StyledObject {
	o.style.Blue()
	return o
}

// Magenta 委托给样式构建器。
func (o *StyledObject) Magenta() *StyledObject {
	o.style.Magenta()
	return o
}

// Cyan 委托给样式构建器。
func (o *StyledObject) Cyan() *StyledObject {
	o.style.Cyan()
	return o
}

// White 委托给样式构建器。
func (o *StyledObject) White() *StyledObject {
	o.style.White()
	return o
}

// Bright 委托给样式构建器。
func (o *StyledObject) Bright() *StyledObject {
	o.style.Bright()
	return o
}

// OnBlack 委托给样式构建器。
func (o *StyledObject) OnBlack() *StyledObject {
	o.style.OnBlack()
	return o
}

// OnRed 委托给样式构建器。
func (o *StyledObject) OnRed() *StyledObject {
	o.style.OnRed()
	return o
}

// OnGreen 委托给样式构建器。
func (o *StyledObject) OnGreen() *StyledObject {
	o.style.OnGreen()
	return o
}

// OnYellow 委托给样式构建器。
func (o *StyledObject) OnYellow() *StyledObject {
	o.style.OnYellow()
	return o
}

// OnBlue 委托给样式构建器。
func (o *StyledObject) OnBlue() *StyledObject {
	o.style.OnBlue()
	return o
}

// OnMagenta 委托给样式构建器。
func (o *StyledObject) OnMagenta() *StyledObject {
	o.style.OnMagenta()
	return o
}

// OnCyan 委托给样式构建器。
func (o *StyledObject) OnCyan() *StyledObject {
	o.style.OnCyan()
	return o
}

// OnWhite 委托给样式构建器。
func (o *StyledObject) OnWhite() *StyledObject {
	o.style.OnWhite()
	return o
}

// OnBright 委托给样式构建器。
func (o *StyledObject) OnBright() *StyledObject {
	o.style.OnBright()
	return o
}

// Bold 委托给样式构建器。
func (o *StyledObject) Bold() *StyledObject {
	o.style.Bold()
	return o
}

// Dim 委托给样式构建器。
func (o *StyledObject) Dim() *StyledObject {
	o.style.Dim()
	return o
}

// Italic 委托给样式构建器。
func (o *StyledObject) Italic() *StyledObject {
	o.style.Italic()
	return o
}

// Underlined 委托给样式构建器。
func (o *StyledObject) Underlined() *StyledObject {
	o.style.Underlined()
	return o
}

// Blink 委托给样式构建器。
func (o *StyledObject) Blink() *StyledObject {
	o.style.Blink()
	return o
}

// BlinkFast 委托给样式构建器。
func (o *StyledObject) BlinkFast() *StyledObject {
	o.style.BlinkFast()
	return o
}

// Reverse 委托给样式构建器。
func (o *StyledObject) Reverse() *StyledObject {
	o.style.Reverse()
	return o
}

// Hidden 委托给样式构建器。
func (o *StyledObject) Hidden() *StyledObject {
	o.style.Hidden()
	return o
}

// Strikethrough 委托给样式构建器。
func (o *StyledObject) Strikethrough() *StyledObject {
	o.style.Strikethrough()
	return o
}

// ForStdout 委托给样式构建器。
func (o *StyledObject) ForStdout() *StyledObject {
	o.style.ForStdout()
	return o
}

// Styled 用空样式包装值。
func Styled(value any) *StyledObject {
	return NewStyle().ApplyTo(value)
}

var (
	stdoutColors, stderrColors *bool
	stdoutTrue, stderrTrue     *bool
)

func isTerminalFile(file *os.File) bool {
	if file == nil {
		return false
	}
	info, err := file.Stat()
	if err != nil {
		return false
	}
	return info.Mode()&os.ModeCharDevice != 0
}

func isColorTerminal(tty bool) bool {
	if !tty {
		return false
	}
	if _, ok := os.LookupEnv("NO_COLOR"); ok {
		return false
	}
	return os.Getenv("TERM") != "dumb"
}

func defaultColorsEnabled(tty bool) bool {
	clicolor := os.Getenv("CLICOLOR") != "0"
	forced := os.Getenv("CLICOLOR_FORCE") != "0" && os.Getenv("CLICOLOR_FORCE") != ""
	return (isColorTerminal(tty) && clicolor) || forced
}

func defaultTrueColors(tty bool) bool {
	if !isColorTerminal(tty) {
		return false
	}
	term := os.Getenv("COLORTERM")
	return term == "truecolor" || term == "24bit"
}

// ColorsEnabled 返回 stdout 是否着色。
func ColorsEnabled() bool {
	if stdoutColors == nil {
		value := defaultColorsEnabled(isTerminalFile(os.Stdout))
		stdoutColors = &value
	}
	return *stdoutColors
}

// ColorsEnabledStderr 返回 stderr 是否着色。
func ColorsEnabledStderr() bool {
	if stderrColors == nil {
		value := defaultColorsEnabled(isTerminalFile(os.Stderr))
		stderrColors = &value
	}
	return *stderrColors
}

// TrueColorsEnabled 返回 stdout 是否支持真彩色。
func TrueColorsEnabled() bool {
	if stdoutTrue == nil {
		value := defaultTrueColors(isTerminalFile(os.Stdout))
		stdoutTrue = &value
	}
	return *stdoutTrue
}

// TrueColorsEnabledStderr 返回 stderr 是否支持真彩色。
func TrueColorsEnabledStderr() bool {
	if stderrTrue == nil {
		value := defaultTrueColors(isTerminalFile(os.Stderr))
		stderrTrue = &value
	}
	return *stderrTrue
}

// SetColorsEnabled 覆盖 stdout 着色开关。
func SetColorsEnabled(value bool) { stdoutColors = &value }

// SetColorsEnabledStderr 覆盖 stderr 着色开关。
func SetColorsEnabledStderr(value bool) { stderrColors = &value }

// SetTrueColorsEnabled 覆盖 stdout 真彩色开关。
func SetTrueColorsEnabled(value bool) { stdoutTrue = &value }

// SetTrueColorsEnabledStderr 覆盖 stderr 真彩色开关。
func SetTrueColorsEnabledStderr(value bool) { stderrTrue = &value }
