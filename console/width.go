// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

package console

import (
	"strings"

	"github.com/mattn/go-runewidth"
)

// Alignment 是补白方向。
type Alignment uint8

const (
	AlignLeft Alignment = iota
	AlignCenter
	AlignRight
)

var widthCondition = func() *runewidth.Condition {
	condition := runewidth.NewCondition()
	condition.EastAsianWidth = false
	return condition
}()

func charWidth(r rune) int {
	return widthCondition.RuneWidth(r)
}

func strWidth(s string) int {
	return widthCondition.StringWidth(s)
}

// MeasureTextWidth 测可见列宽；可打印 ASCII 直接取字节数。
func MeasureTextWidth(s string) int {
	printable := true
	for _, b := range []byte(s) {
		if b < 0x20 || b > 0x7e {
			printable = false
			break
		}
	}
	if printable {
		return len(s)
	}
	total := 0
	it := NewAnsiCodeIterator(s)
	for {
		part, ansi, ok := it.Next()
		if !ok {
			break
		}
		if !ansi {
			total += strWidth(part)
		}
	}
	return total
}

func cutIndex(s string, budget int) int {
	columns := 0
	clusterStart := 0
	joinsNext := false
	for index, r := range s {
		keepsCluster := index == clusterStart || joinsNext || charWidth(r) == 0
		joinsNext = r == '\u200d'
		if keepsCluster {
			continue
		}
		clusterWidth := strWidth(s[clusterStart:index])
		if columns+clusterWidth > budget {
			return clusterStart
		}
		columns += clusterWidth
		clusterStart = index
	}
	if columns+strWidth(s[clusterStart:]) <= budget {
		return len(s)
	}
	return clusterStart
}

// TruncateStr 按显示宽度截断，保留 ANSI 并在尾部追加 tail。
func TruncateStr(s string, width int, tail string) string {
	if MeasureTextWidth(s) <= width {
		return s
	}
	it := NewAnsiCodeIterator(s)
	length := 0
	result := ""
	active := false
	tailWidth := MeasureTextWidth(tail)
	for {
		part, ansi, ok := it.Next()
		if !ok {
			break
		}
		if ansi {
			if active {
				result += part
			}
			continue
		}
		if !active {
			budget := width - tailWidth
			if budget < 0 {
				budget = 0
			}
			if strWidth(part)+length > budget {
				current := it.CurrentSlice()
				remaining := budget - length
				cut := len(current) - len(part) + cutIndex(part, remaining)
				result = current[:cut] + tail
				active = true
			}
			length += strWidth(part)
		}
	}
	return result
}

// PadStr 按列宽补空格；超宽时按 truncate 标记截断。
func PadStr(s string, width int, align Alignment, truncate *string) string {
	return PadStrWith(s, width, align, truncate, " ")
}

// PadStrWith 按列宽补指定字符；超宽时按 truncate 标记截断。
func PadStrWith(s string, width int, align Alignment, truncate *string, pad string) string {
	columns := MeasureTextWidth(s)
	if columns >= width {
		if truncate == nil {
			return s
		}
		return TruncateStr(s, width, *truncate)
	}
	padWidth := charWidth([]rune(pad)[0])
	if padWidth < 1 {
		padWidth = 1
	}
	diff := (width - columns) / padWidth
	left, right := 0, diff
	switch align {
	case AlignRight:
		left, right = diff, 0
	case AlignCenter:
		left, right = diff/2, diff-diff/2
	}
	return strings.Repeat(pad, left) + s + strings.Repeat(pad, right)
}
