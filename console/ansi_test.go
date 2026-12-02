// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

package console

import (
	"fmt"
	"testing"
)

func TestStripAnsi(t *testing.T) {
	cases := map[string]string{
		"abc":                     "abc",
		"":                        "",
		"\x1b[31m中文\x1b[0m":       "中文",
		"\x1b]0;title\x07text":    "text",
		"\x1b]0;title\x1b\\text":  "text",
		"\x1bPpayload\x1b\\text":  "text",
		"\x1bPpayload\x9ctext":    "text",
		"\x1bPpayload":            "",
		"\x9b31mred":              "red",
		"\x1b[31mabc":             "abc",
		"\x1b[3":                  "",
		"a\x1b[31":                "a",
		"\x1b]0;t\x1bXtext":       "",
		"\x1bPpayload\x1b":        "",
		"plain \u4e2d\u6587 text": "plain \u4e2d\u6587 text",
	}
	for input, want := range cases {
		if got := StripAnsiCodes(input); got != want {
			t.Errorf("StripAnsiCodes(%q) = %q, want %q", input, got, want)
		}
	}
}

func TestWithoutAnsi(t *testing.T) {
	if got := NewWithoutAnsi("\x1b[31m红\x1b[0m").String(); got != "红" {
		t.Fatalf("WithoutAnsi = %q", got)
	}
	if got := fmt.Sprint(NewWithoutAnsi("plain")); got != "plain" {
		t.Fatalf("Sprint = %q", got)
	}
}

func TestAnsiIterator(t *testing.T) {
	it := NewAnsiCodeIterator("a\x1b[31mb\x1b[0mc")
	want := []struct {
		text string
		ansi bool
	}{
		{"a", false},
		{"\x1b[31m", true},
		{"b", false},
		{"\x1b[0m", true},
		{"c", false},
	}
	for _, item := range want {
		text, ansi, ok := it.Next()
		if !ok || text != item.text || ansi != item.ansi {
			t.Fatalf("Next = %q,%v,%v，期望 %q,%v", text, ansi, ok, item.text, item.ansi)
		}
	}
	if _, _, ok := it.Next(); ok {
		t.Fatal("迭代应结束")
	}

	only := NewAnsiCodeIterator("\x1b[31m")
	if text, ansi, ok := only.Next(); !ok || !ansi || text != "\x1b[31m" {
		t.Fatalf("纯 ANSI 迭代错误: %q %v %v", text, ansi, ok)
	}

	empty := NewAnsiCodeIterator("")
	if _, _, ok := empty.Next(); ok {
		t.Fatal("空串应无片段")
	}

	cursor := NewAnsiCodeIterator("ab\x1b[31mcd")
	if cursor.CurrentSlice() != "" || cursor.RestSlice() != "ab\x1b[31mcd" {
		t.Fatal("初始切片错误")
	}
	_, _, _ = cursor.Next()
	if cursor.CurrentSlice() != "ab" || cursor.RestSlice() != "\x1b[31mcd" {
		t.Fatal("当前切片错误")
	}
	_, _, _ = cursor.Next()
	_, _, _ = cursor.Next()
	if cursor.CurrentSlice() != "ab\x1b[31mcd" || cursor.RestSlice() != "" {
		t.Fatal("末尾切片错误")
	}

	trailing := NewAnsiCodeIterator("\x1b[31mab")
	_, _, _ = trailing.Next()
	if text, _, _ := trailing.Next(); text != "ab" {
		t.Fatalf("尾文本 = %q", text)
	}
}

func TestAnsiInternals(t *testing.T) {
	const (
		s1, s2, s3, s4, s5, s6, s7, s8, s9, s10, s11, trap = 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12
	)
	if transition(0, 0x1b) != s1 || transition(s1, 0x1b) != trap {
		t.Fatal("ESC 迁移错误")
	}
	for _, c := range []byte{'('} {
		if transition(s1, c) != s2 || transition(s2, c) != s4 || transition(s4, c) != s4 || transition(s3, c) != trap {
			t.Fatal("括号迁移错误")
		}
	}
	for _, c := range []byte{';', ':'} {
		if transition(s1, c) != s4 || transition(s5, c) != s10 || transition(s3, c) != trap {
			t.Fatal("分隔符迁移错误")
		}
	}
	for _, c := range []byte{'[', '#', '?'} {
		if transition(s1, c) != s4 || transition(s5, c) != trap {
			t.Fatal("CSI 引导迁移错误")
		}
	}
	digitChecks := []struct {
		state int
		ch    byte
		want  int
	}{
		{s1, '0', s5}, {s4, '0', s5}, {s2, '0', s3}, {s5, '0', s6}, {s6, '0', s7},
		{s7, '0', s8}, {s8, '0', s9}, {s10, '0', s5}, {s3, '0', trap},
		{s1, '9', s5}, {s2, '9', s5}, {s5, '9', s6}, {s6, '9', s7}, {s7, '9', s8},
		{s8, '9', s9}, {s10, '9', s5}, {s3, '9', trap},
	}
	for _, check := range digitChecks {
		if got := transition(check.state, check.ch); got != check.want {
			t.Fatalf("transition(%d,%q)=%d，期望 %d", check.state, check.ch, got, check.want)
		}
	}
	for _, state := range []int{s1, s2, s4, s5, s6, s7, s8, s10} {
		if transition(state, 'A') != s11 {
			t.Fatalf("终结符 state=%d", state)
		}
	}
	if transition(s3, 'A') != trap || transition(s1, ' ') != trap {
		t.Fatal("终结符 trap 错误")
	}
	if !isFinalChar('@') || !isFinalChar('Z') || !isFinalChar('`') || !isFinalChar('~') || !isFinalChar('=') || isFinalChar(' ') {
		t.Fatal("isFinalChar 错误")
	}

	if end, ok := dfaEnd("31m", 0); !ok || end != 3 {
		t.Fatalf("dfaEnd = %d,%v", end, ok)
	}
	if _, ok := dfaEnd(" !", 0); ok {
		t.Fatal("dfaEnd 不应命中")
	}
	if end, ok := dfaEnd("0", 0); !ok || end != 1 {
		t.Fatal("数字本身是终结状态")
	}

	if consumeOsc("]x", 0) != 1 || consumeDcs("Px", 0) != 1 {
		t.Fatal("引导符保护错误")
	}
	if consumeDcs("\x1bP\x1b", 0) != 3 || consumeDcs("\x1bPx\x1bY", 0) != 4 {
		t.Fatal("DCS 终止错误")
	}
	if _, _, ok := findAnsi("abc", 0); ok {
		t.Fatal("普通文本不应命中")
	}
	if _, _, ok := findAnsi("\x1b", 0); ok {
		t.Fatal("孤立 ESC 不应命中")
	}
}
