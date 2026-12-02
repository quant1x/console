// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

package console

import "strings"

// AnsiCodeIterator 遍历字符串中的 ANSI 片段与普通文本。
type AnsiCodeIterator struct {
	s       string
	matches [][2]int
	index   int
	last    int
	cur     int
	pending *ansiItem
}

type ansiItem struct {
	text string
	ansi bool
}

// NewAnsiCodeIterator 创建迭代器。
func NewAnsiCodeIterator(s string) *AnsiCodeIterator {
	it := &AnsiCodeIterator{s: s}
	for cursor := 0; ; {
		start, end, ok := findAnsi(s, cursor)
		if !ok {
			break
		}
		it.matches = append(it.matches, [2]int{start, end})
		cursor = end
	}
	return it
}

// Next 返回下一个片段；第二个返回值表示是否为 ANSI，第三个表示是否还有数据。
func (it *AnsiCodeIterator) Next() (string, bool, bool) {
	if it.pending != nil {
		item := *it.pending
		it.pending = nil
		it.cur += len(item.text)
		return item.text, item.ansi, true
	}
	if it.index < len(it.matches) {
		start, end := it.matches[it.index][0], it.matches[it.index][1]
		it.index++
		text := it.s[it.last:start]
		it.last = end
		ansi := it.s[start:end]
		if text == "" {
			it.cur = end
			return ansi, true, true
		}
		it.cur = start
		it.pending = &ansiItem{text: ansi, ansi: true}
		return text, false, true
	}
	if it.last < len(it.s) {
		rest := it.s[it.last:]
		it.last = len(it.s)
		it.cur = len(it.s)
		return rest, false, true
	}
	return "", false, false
}

// CurrentSlice 返回当前片段之前的字符串。
func (it *AnsiCodeIterator) CurrentSlice() string {
	return it.s[:it.cur]
}

// RestSlice 返回从当前片段到末尾的字符串。
func (it *AnsiCodeIterator) RestSlice() string {
	return it.s[it.cur:]
}

// StripAnsiCodes 移除 ANSI 序列。
func StripAnsiCodes(s string) string {
	var b strings.Builder
	it := NewAnsiCodeIterator(s)
	for {
		part, ansi, ok := it.Next()
		if !ok {
			break
		}
		if !ansi {
			b.WriteString(part)
		}
	}
	return b.String()
}

// WithoutAnsi 包装字符串，取内容时剥离 ANSI。
type WithoutAnsi struct {
	text string
}

// NewWithoutAnsi 构造 WithoutAnsi。
func NewWithoutAnsi(text string) WithoutAnsi {
	return WithoutAnsi{text: text}
}

// String 返回剥离 ANSI 后的内容。
func (w WithoutAnsi) String() string {
	return StripAnsiCodes(w.text)
}

func isFinalChar(c byte) bool {
	return (c >= '@' && c <= 'Z') || (c >= '`' && c <= '~') || strings.IndexByte("=><", c) >= 0
}

func transition(state int, c byte) int {
	const (
		s1   = 1
		s2   = 2
		s3   = 3
		s4   = 4
		s5   = 5
		s6   = 6
		s7   = 7
		s8   = 8
		s9   = 9
		s10  = 10
		s11  = 11
		trap = 12
	)
	switch {
	case c == 0x1b || c == 0x9b:
		if state == 0 {
			return s1
		}
		return trap
	case c == '(' || c == ')':
		if state == s1 {
			return s2
		}
		if state == s2 || state == s4 {
			return s4
		}
		return trap
	case c == ';' || c == ':':
		if state == s1 || state == s2 || state == s4 {
			return s4
		}
		if state == s5 || state == s6 || state == s7 || state == s8 || state == s10 {
			return s10
		}
		return trap
	case c == '[' || c == '#' || c == '?':
		if state == s1 || state == s2 || state == s4 {
			return s4
		}
		return trap
	case c >= '0' && c <= '2':
		switch state {
		case s1, s4:
			return s5
		case s2:
			return s3
		case s5:
			return s6
		case s6:
			return s7
		case s7:
			return s8
		case s8:
			return s9
		case s10:
			return s5
		}
		return trap
	case c >= '3' && c <= '9':
		switch state {
		case s1, s2, s4, s10:
			return s5
		case s5:
			return s6
		case s6:
			return s7
		case s7:
			return s8
		case s8:
			return s9
		}
		return trap
	case isFinalChar(c):
		switch state {
		case s1, s2, s4, s5, s6, s7, s8, s10:
			return s11
		}
		return trap
	}
	return trap
}

func dfaEnd(s string, start int) (int, bool) {
	state := 1
	maybe := -1
	for i := start; i < len(s); i++ {
		state = transition(state, s[i])
		switch state {
		case 3, 5, 6, 7, 8, 9, 11:
			maybe = i
		}
		if state == 12 {
			if maybe < 0 {
				return 0, false
			}
			return maybe + 1, true
		}
	}
	if maybe < 0 {
		return 0, false
	}
	return maybe + 1, true
}

func consumeOsc(s string, start int) int {
	end := start + 1
	if start+1 >= len(s) || s[start+1] != ']' {
		return end
	}
	end = start + 2
	for i := start + 2; i < len(s); i++ {
		end = i + 1
		switch s[i] {
		case 0x1b:
			if i+1 < len(s) && s[i+1] == '\\' {
				return i + 2
			}
			i++
		case 0x07:
			return end
		}
	}
	return end
}

func consumeDcs(s string, start int) int {
	end := start + 1
	if start+1 >= len(s) || s[start+1] != 'P' {
		return end
	}
	end = start + 2
	for i := start + 2; i < len(s); i++ {
		end = i + 1
		switch s[i] {
		case 0x1b:
			if i+1 >= len(s) {
				return end
			}
			if s[i+1] == '\\' {
				return i + 2
			}
			i++
		case 0x9c:
			return end
		}
	}
	return end
}

func findAnsi(s string, start int) (int, int, bool) {
	for i := start; i < len(s); i++ {
		switch s[i] {
		case 0x1b:
			if i+1 < len(s) && s[i+1] == ']' {
				return i, consumeOsc(s, i), true
			}
			if i+1 < len(s) && s[i+1] == 'P' {
				return i, consumeDcs(s, i), true
			}
			if end, ok := dfaEnd(s, i+1); ok {
				return i, end, true
			}
		case 0x9b:
			if end, ok := dfaEnd(s, i+1); ok {
				return i, end, true
			}
		}
	}
	return 0, 0, false
}
