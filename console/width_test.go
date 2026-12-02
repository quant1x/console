// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

package console

import "testing"

func TestMeasure(t *testing.T) {
	if got := MeasureTextWidth("abc"); got != 3 {
		t.Fatalf("ascii = %d", got)
	}
	if got := MeasureTextWidth(""); got != 0 {
		t.Fatalf("空串 = %d", got)
	}
	if got := MeasureTextWidth("中文"); got != 4 {
		t.Fatalf("中文 = %d", got)
	}
	if got := MeasureTextWidth("\x1b[31m中文\x1b[0m"); got != 4 {
		t.Fatalf("ANSI 中文 = %d", got)
	}
	if got := MeasureTextWidth("👨\u200d👩\u200d👧"); got != 2 {
		t.Fatalf("ZWJ = %d", got)
	}
	if got := MeasureTextWidth("\x1b]0;t\x07text"); got != 4 {
		t.Fatalf("OSC = %d", got)
	}
	if charWidth('中') != 2 || charWidth(0x1b) != 0 {
		t.Fatal("charWidth 错误")
	}
	if strWidth("a中") != 3 || strWidth("👨\u200d👩") != 2 {
		t.Fatal("strWidth 错误")
	}
}

func TestTruncate(t *testing.T) {
	cases := []struct {
		text  string
		width int
		tail  string
		want  string
	}{
		{"abc", 5, "…", "abc"},
		{"abcdef", 4, "…", "abc…"},
		{"abcdef", 4, "", "abcd"},
		{"中文标题", 5, "…", "中文…"},
		{"e\u0301x", 1, "", "e\u0301"},
		{"👨\u200d👩\u200d👧x", 2, "", "👨\u200d👩\u200d👧"},
		{"\x1b[31mabcdef\x1b[0m", 4, "…", "\x1b[31mabc…\x1b[0m"},
		{"\x1b[31mabcdef\x1b[0mghij", 4, "…", "\x1b[31mabc…\x1b[0m"},
		{"ab\x1b[31mcdef\x1b[0m", 4, "", "ab\x1b[31mcd\x1b[0m"},
		{"abcdef", 0, "…", "…"},
	}
	for _, c := range cases {
		if got := TruncateStr(c.text, c.width, c.tail); got != c.want {
			t.Errorf("TruncateStr(%q,%d,%q) = %q, want %q", c.text, c.width, c.tail, got, c.want)
		}
	}
	if cutIndex("abcdef", 3) != 3 || cutIndex("abcdef", 10) != 6 || cutIndex("中", 1) != 0 {
		t.Fatal("cutIndex 错误")
	}
}

func TestPad(t *testing.T) {
	if got := PadStr("abc", 5, AlignLeft, nil); got != "abc  " {
		t.Fatalf("left = %q", got)
	}
	if got := PadStr("abc", 5, AlignRight, nil); got != "  abc" {
		t.Fatalf("right = %q", got)
	}
	if got := PadStr("abc", 5, AlignCenter, nil); got != " abc " {
		t.Fatalf("center = %q", got)
	}
	if got := PadStr("abcdef", 3, AlignLeft, nil); got != "abcdef" {
		t.Fatalf("不截断 = %q", got)
	}
	tail := "…"
	if got := PadStr("abcdef", 4, AlignLeft, &tail); got != "abc…" {
		t.Fatalf("截断 = %q", got)
	}
	if got := PadStrWith("abc", 5, AlignLeft, nil, "中"); got != "abc中" {
		t.Fatalf("宽字符补白 = %q", got)
	}
	if got := PadStrWith("abc", 5, AlignLeft, nil, "\u200b"); got != "abc\u200b\u200b" {
		t.Fatalf("零宽补白 = %q", got)
	}
	if got := PadStrWith("abc", 6, AlignRight, nil, "."); got != "...abc" {
		t.Fatalf("自定义补白 = %q", got)
	}
}
