// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

package console

import "testing"

const (
	red   = "\x1b[31m"
	reset = "\x1b[0m"
)

func TestCharWidth(t *testing.T) {
	cases := []struct {
		r    rune
		want int
	}{
		{'a', 1}, {'中', 2}, {'，', 2}, {'😀', 2},
		{'\x00', 0}, {'\x1b', 0}, {'\u0301', 0}, {'\u200b', 0},
	}
	for _, c := range cases {
		if got := CharWidthWith(c.r, false); got != c.want {
			t.Errorf("CharWidthWith(%q) = %d, want %d", c.r, got, c.want)
		}
	}
}

func TestCJKSwitch(t *testing.T) {
	defer SetDefaultCJK(false)
	if got := CharWidth('±'); got != 1 {
		t.Fatalf("默认 ± = %d, want 1", got)
	}
	SetDefaultCJK(true)
	if !DefaultCJK() {
		t.Fatal("DefaultCJK 应为 true")
	}
	if got := CharWidth('±'); got != 2 {
		t.Fatalf("CJK 下 ± = %d, want 2", got)
	}
	if got := StrWidth("±"); got != 2 {
		t.Fatalf("CJK 下 StrWidth(±) = %d, want 2", got)
	}
	if got := StrWidthWith("±", false); got != 1 {
		t.Fatalf("StrWidthWith false = %d, want 1", got)
	}
}

func TestAnsiSegments(t *testing.T) {
	if got := AnsiSegments(""); got != nil {
		t.Fatalf("空串应返回 nil，实际 %v", got)
	}
	if got := AnsiSegments("abc"); len(got) != 1 || got[0].Ansi || got[0].Text != "abc" {
		t.Fatalf("abc 分段错误: %v", got)
	}
	got := AnsiSegments(red + "abc" + reset)
	if len(got) != 3 || !got[0].Ansi || got[1].Text != "abc" || !got[2].Ansi {
		t.Fatalf("着色分段错误: %v", got)
	}
	if got := AnsiSegments("\x1b"); len(got) != 1 || got[0].Ansi {
		t.Fatalf("孤立 ESC 应视为文本: %v", got)
	}
	if got := AnsiSegments("\x1b[3"); len(got) != 1 || !got[0].Ansi {
		t.Fatalf("CSI 参数位应按 ANSI 处理: %v", got)
	}
	if got := AnsiSegments("\u009b31m"); len(got) != 1 || !got[0].Ansi {
		t.Fatalf("C1 CSI 未识别: %v", got)
	}
}

func TestMeasureTextWidth(t *testing.T) {
	if got := MeasureTextWidth(red + "中文" + reset); got != 4 {
		t.Fatalf("中文可见宽度 = %d, want 4", got)
	}
	if got := MeasureTextWidth(""); got != 0 {
		t.Fatalf("空串宽度 = %d, want 0", got)
	}
}

func TestAnsiSlice(t *testing.T) {
	cases := []struct {
		in         string
		start, end int
		want       string
	}{
		{"abcdef", 1, 4, "bcd"},
		{"abcdef", -3, 2, "ab"},
		{"abcdef", 3, 3, ""},
		{"abcdef", 4, 2, ""},
		{red + "abc" + reset, 1, 3, red + "bc" + reset},
		{"中文", 1, 3, ""},
		{"中文", 0, 2, "中"},
		{"中文", 2, 4, "文"},
	}
	for _, c := range cases {
		if got := AnsiSlice(c.in, c.start, c.end); got != c.want {
			t.Errorf("AnsiSlice(%q,%d,%d) = %q, want %q", c.in, c.start, c.end, got, c.want)
		}
	}
}

func TestPadAndTruncate(t *testing.T) {
	cases := []struct {
		in       string
		width    int
		align    rune
		truncate bool
		want     string
	}{
		{"abc", 5, '<', true, "abc  "},
		{"abc", 5, '^', true, " abc "},
		{"abc", 5, '>', true, "  abc"},
		{"abc", 3, '<', true, "abc"},
		{"中文", 6, '<', true, "中文  "},
		{"abcdef", 3, '<', true, "abc"},
		{"abcdef", 3, '^', true, "bcd"},
		{"abcdef", 3, '>', true, "def"},
		{"abcdef", 3, '<', false, "abcdef"},
		{"abc", 0, '<', true, ""},
	}
	for _, c := range cases {
		if got := PadAndTruncate(c.in, c.width, c.align, c.truncate); got != c.want {
			t.Errorf("PadAndTruncate(%q,%d,%q,%v) = %q, want %q", c.in, c.width, c.align, c.truncate, got, c.want)
		}
	}
}

func TestTruncate(t *testing.T) {
	if got := Truncate("abc", 5); got != "abc" {
		t.Fatalf("短文本不应变化: %q", got)
	}
	if got := Truncate("abcdef", 4); got != "abc…" {
		t.Fatalf("普通截断 = %q", got)
	}
	if got := Truncate("中文标题", 5); got != "中文…" || MeasureTextWidth(got) != 5 {
		t.Fatalf("CJK 截断 = %q", got)
	}
	if got := Truncate("abcdef", 1); got != "a" {
		t.Fatalf("省略号比目标宽时 = %q", got)
	}
	if got := Truncate("abcdef", 0); got != "" {
		t.Fatalf("零宽 = %q", got)
	}
	out := Truncate(red+"abcdef"+reset, 4)
	if out != red+"abc…"+reset {
		t.Fatalf("ANSI 截断 = %q", out)
	}
	if got := TruncateWith(red+"abcdef", 3, reset); got != red+"abc"+reset {
		t.Fatalf("省略号自带复位 = %q", got)
	}
}

func TestTransitionTable(t *testing.T) {
	const (
		start                                              = ansiStart
		s1, s2, s3, s4, s5, s6, s7, s8, s9, s10, s11, trap = ansiS1, ansiS2, ansiS3, ansiS4, ansiS5, ansiS6, ansiS7, ansiS8, ansiS9, ansiS10, ansiS11, ansiTrap
	)
	for _, esc := range []rune{0x1b, 0x9b} {
		if transition(start, esc) != s1 || transition(s1, esc) != trap {
			t.Fatalf("ESC 迁移错误: %q", esc)
		}
	}
	for _, r := range []rune{'(', ')'} {
		if transition(s1, r) != s2 || transition(s2, r) != s4 || transition(s4, r) != s4 || transition(s3, r) != trap {
			t.Fatalf("括号迁移错误: %q", r)
		}
	}
	for _, st := range []int{s1, s2, s4} {
		if transition(st, ';') != s4 {
			t.Fatalf("分号迁移错误 state=%d", st)
		}
	}
	for _, st := range []int{s5, s6, s7, s8, s10} {
		if transition(st, ';') != s10 {
			t.Fatalf("分号迁移错误 state=%d", st)
		}
	}
	if transition(s3, ';') != trap {
		t.Fatal("分号应落入 trap")
	}
	for _, r := range []rune{'[', '#', '?'} {
		if transition(s1, r) != s4 || transition(s2, r) != s4 || transition(s4, r) != s4 || transition(s5, r) != trap {
			t.Fatalf("CSI 引导迁移错误: %q", r)
		}
	}
	for _, st := range []int{s1, s4} {
		if transition(st, '0') != s5 {
			t.Fatalf("数字 0-2 迁移错误 state=%d", st)
		}
	}
	if transition(s2, '0') != s3 || transition(s5, '0') != s6 || transition(s6, '0') != s7 ||
		transition(s7, '0') != s8 || transition(s8, '0') != s9 || transition(s10, '0') != s5 {
		t.Fatal("数字 0-2 逐级迁移错误")
	}
	for _, st := range []int{start, s3, s9, s11, trap} {
		if transition(st, '0') != trap {
			t.Fatalf("数字 0-2 应落入 trap state=%d", st)
		}
	}
	for _, st := range []int{s1, s2, s4, s10} {
		if transition(st, '9') != s5 {
			t.Fatalf("数字 3-9 迁移错误 state=%d", st)
		}
	}
	if transition(s5, '9') != s6 || transition(s6, '9') != s7 || transition(s7, '9') != s8 || transition(s8, '9') != s9 {
		t.Fatal("数字 3-9 逐级迁移错误")
	}
	for _, st := range []int{start, s3, s9, s11, trap} {
		if transition(st, '9') != trap {
			t.Fatalf("数字 3-9 应落入 trap state=%d", st)
		}
	}
	for _, st := range []int{s1, s2, s4, s5, s6, s7, s8, s10} {
		if transition(st, 'm') != s11 {
			t.Fatalf("终止符迁移错误 state=%d", st)
		}
	}
	for _, st := range []int{start, s3, s9, s11, trap} {
		if transition(st, 'm') != trap {
			t.Fatalf("终止符应落入 trap state=%d", st)
		}
	}
	if transition(s1, 'x') != trap {
		t.Fatal("其它字符应落入 trap")
	}
	for _, r := range []rune{'A', 'R', 'c', 'n'} {
		if !isFinalChar(r) {
			t.Fatalf("%q 应为终止符", r)
		}
	}
	if isFinalChar('x') || isFinalState(trap) {
		t.Fatal("终止符/状态判断错误")
	}
}
