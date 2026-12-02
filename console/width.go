// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

// Package console 提供终端颜色与字符宽度两类基础能力。
//
// spec: console/width.py、console/color.py。
//
// 宽度以终端列为单位：半角 1 列、东亚宽字符 2 列、组合与控制字符 0 列；
// SetDefaultCJK 把 East Asian Ambiguous 字符从 1 列改为 2 列。测宽跳过 ANSI
// 转义序列。
package console

import (
	"strings"
	"sync/atomic"
	"unicode/utf8"

	"github.com/mattn/go-runewidth"
)

// AnsiSegment 是 ANSI 分段结果：Text 为片段文本，Ansi 表示是否为转义序列。
type AnsiSegment struct {
	Text string
	Ansi bool
}

var (
	cjkWide    atomic.Bool
	condNarrow = newWidthCondition(false)
	condCJK    = newWidthCondition(true)
)

// newWidthCondition 固定“歧义宽度”口径，其余沿用 go-runewidth 的默认判断。
// 不读 runewidth.DefaultCondition：它会按控制台代码页自动切到 CJK 口径。
func newWidthCondition(eastAsian bool) *runewidth.Condition {
	c := runewidth.NewCondition()
	c.EastAsianWidth = eastAsian
	return c
}

func widthCondition(cjk bool) *runewidth.Condition {
	if cjk {
		return condCJK
	}
	return condNarrow
}

// SetDefaultCJK 切换 Ambiguous 字符的宽度口径，进程级生效。
func SetDefaultCJK(isCJK bool) {
	cjkWide.Store(isCJK)
}

// DefaultCJK 返回当前的 Ambiguous 宽度口径。
func DefaultCJK() bool {
	return cjkWide.Load()
}

// CharWidth 测单个字符的列宽，使用全局 CJK 开关。
func CharWidth(r rune) int {
	return CharWidthWith(r, cjkWide.Load())
}

// CharWidthWith 测单个字符的列宽；控制字符记 0 列。
func CharWidthWith(r rune, cjk bool) int {
	if w := widthCondition(cjk).RuneWidth(r); w > 0 {
		return w
	}
	return 0
}

// StrWidth 测字符串宽度，不识别 ANSI 序列。
func StrWidth(s string) int {
	return StrWidthWith(s, cjkWide.Load())
}

// StrWidthWith 测字符串宽度，不识别 ANSI 序列。
func StrWidthWith(s string, cjk bool) int {
	return widthCondition(cjk).StringWidth(s)
}

// MeasureTextWidth 测可见宽度：跳过 ANSI 转义，只累加文本片段。
func MeasureTextWidth(s string) int {
	total := 0
	for _, seg := range AnsiSegments(s) {
		if !seg.Ansi {
			total += StrWidth(seg.Text)
		}
	}
	return total
}

// ANSI 状态机状态，与 Python spec 的 `_transition` 一一对应。
const (
	ansiStart = iota
	ansiS1
	ansiS2
	ansiS3
	ansiS4
	ansiS5
	ansiS6
	ansiS7
	ansiS8
	ansiS9
	ansiS10
	ansiS11
	ansiTrap
)

func isFinalState(state int) bool {
	switch state {
	case ansiS3, ansiS5, ansiS6, ansiS7, ansiS8, ansiS9, ansiS11:
		return true
	}
	return false
}

func isFinalChar(r rune) bool {
	return (r >= 'A' && r <= 'P') || strings.ContainsRune("RZcqry=><", r) || (r >= 'f' && r <= 'n')
}

func transition(state int, r rune) int {
	if r == 0x1b || r == 0x9b {
		if state == ansiStart {
			return ansiS1
		}
		return ansiTrap
	}
	if r == '(' || r == ')' {
		switch state {
		case ansiS1:
			return ansiS2
		case ansiS2, ansiS4:
			return ansiS4
		}
		return ansiTrap
	}
	if r == ';' {
		switch state {
		case ansiS1, ansiS2, ansiS4:
			return ansiS4
		case ansiS5, ansiS6, ansiS7, ansiS8, ansiS10:
			return ansiS10
		}
		return ansiTrap
	}
	if r == '[' || r == '#' || r == '?' {
		switch state {
		case ansiS1, ansiS2, ansiS4:
			return ansiS4
		}
		return ansiTrap
	}
	if r >= '0' && r <= '2' {
		switch state {
		case ansiS1, ansiS4:
			return ansiS5
		case ansiS2:
			return ansiS3
		case ansiS5:
			return ansiS6
		case ansiS6:
			return ansiS7
		case ansiS7:
			return ansiS8
		case ansiS8:
			return ansiS9
		case ansiS10:
			return ansiS5
		}
		return ansiTrap
	}
	if r >= '3' && r <= '9' {
		switch state {
		case ansiS1, ansiS2, ansiS4, ansiS10:
			return ansiS5
		case ansiS5:
			return ansiS6
		case ansiS6:
			return ansiS7
		case ansiS7:
			return ansiS8
		case ansiS8:
			return ansiS9
		}
		return ansiTrap
	}
	if isFinalChar(r) {
		switch state {
		case ansiS1, ansiS2, ansiS4, ansiS5, ansiS6, ansiS7, ansiS8, ansiS10:
			return ansiS11
		}
		return ansiTrap
	}
	return ansiTrap
}

// matchAnsi 从 runes[start] 开始匹配一个 ANSI 序列，返回结束下标（不含）。
func matchAnsi(runes []rune, start int) (int, bool) {
	state := ansiStart
	maybeEnd := -1
	for i := start; i < len(runes); i++ {
		state = transition(state, runes[i])
		if isFinalState(state) {
			maybeEnd = i + 1
		}
		if state == ansiTrap {
			break
		}
	}
	return maybeEnd, maybeEnd >= 0
}

// AnsiSegments 把字符串拆成 (文本, 是否 ANSI) 片段。
//
// 只带 ESC 或停在 CSI 引导符上的片段按普通文本处理；进入参数位后（如 `\x1b[3`）
// 按 ANSI 片段计，宽度为 0。
func AnsiSegments(s string) []AnsiSegment {
	if s == "" {
		return nil
	}
	runes := []rune(s)
	offsets := make([]int, len(runes)+1)
	for i, r := range runes {
		offsets[i+1] = offsets[i] + utf8.RuneLen(r)
	}

	var out []AnsiSegment
	start := 0
	i := 0
	for i < len(runes) {
		if runes[i] == 0x1b || runes[i] == 0x9b {
			if end, ok := matchAnsi(runes, i); ok {
				if i > start {
					out = append(out, AnsiSegment{Text: s[offsets[start]:offsets[i]]})
				}
				out = append(out, AnsiSegment{Text: s[offsets[i]:offsets[end]], Ansi: true})
				start = end
				i = end
				continue
			}
		}
		i++
	}
	if start < len(runes) {
		out = append(out, AnsiSegment{Text: s[offsets[start]:]})
	}
	return out
}

// AnsiSlice 按可见列区间 [start, end) 取子串，保留区间内的 ANSI 序列。
func AnsiSlice(s string, start, end int) string {
	if start < 0 {
		start = 0
	}
	if end <= start {
		return ""
	}
	var b strings.Builder
	column := 0
	for _, seg := range AnsiSegments(s) {
		if seg.Ansi {
			b.WriteString(seg.Text)
			continue
		}
		for _, r := range seg.Text {
			w := CharWidth(r)
			if start <= column && column+w <= end {
				b.WriteRune(r)
			}
			column += w
			if column > end {
				break
			}
		}
		if column > end {
			break
		}
	}
	return b.String()
}

// PadAndTruncate 把字符串补到指定可见宽度，必要时先截断。
//
// align 取 `<`、`^`、`>`；width <= 0 返回空串。
func PadAndTruncate(s string, width int, align rune, truncate bool) string {
	if width <= 0 {
		return ""
	}
	cols := MeasureTextWidth(s)
	if cols == width {
		return s
	}
	value := s
	if cols > width {
		if !truncate {
			return value
		}
		startCol := 0
		switch align {
		case '^':
			startCol = (cols - width) / 2
		case '>':
			startCol = cols - width
		}
		startCol = max(startCol, 0)
		value = AnsiSlice(value, startCol, startCol+width)
		cols = MeasureTextWidth(value)
	}
	pad := width - cols
	left, right := 0, 0
	switch align {
	case '^':
		left = pad / 2
		right = pad - left
	case '>':
		left = pad
	default:
		right = pad
	}
	return strings.Repeat(" ", left) + value + strings.Repeat(" ", right)
}

// Truncate 把字符串截到指定可见宽度，超出部分用 `…` 收尾。
func Truncate(s string, width int) string {
	return TruncateWith(s, width, "…")
}

// TruncateWith 用指定省略号截断；若结果仍带未闭合 SGR，自动补复位序列。
func TruncateWith(s string, width int, ellipsis string) string {
	if width <= 0 {
		return ""
	}
	if MeasureTextWidth(s) <= width {
		return s
	}
	ellipsisWidth := MeasureTextWidth(ellipsis)
	var out string
	if ellipsisWidth >= width {
		out = AnsiSlice(s, 0, width)
	} else {
		out = AnsiSlice(s, 0, width-ellipsisWidth) + ellipsis
	}
	if strings.Contains(out, "\x1b[") && !strings.HasSuffix(out, "\x1b[0m") {
		out += "\x1b[0m"
	}
	return out
}
