// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

package console

import (
	"os"
	"testing"
)

func resetColorCache() {
	stdoutColors, stderrColors, stdoutTrue, stderrTrue = nil, nil, nil, nil
}

func clearEnv(t *testing.T, keys ...string) {
	t.Helper()
	for _, key := range keys {
		value, ok := os.LookupEnv(key)
		if err := os.Unsetenv(key); err != nil {
			t.Fatal(err)
		}
		if ok {
			t.Cleanup(func() { _ = os.Setenv(key, value) })
		} else {
			t.Cleanup(func() { _ = os.Unsetenv(key) })
		}
	}
}

func TestDefaults(t *testing.T) {
	clearEnv(t, "NO_COLOR", "TERM", "CLICOLOR", "CLICOLOR_FORCE", "COLORTERM")
	if defaultColorsEnabled(false) {
		t.Fatal("非 tty 不应着色")
	}
	if !defaultColorsEnabled(true) {
		t.Fatal("tty 应着色")
	}
	t.Setenv("CLICOLOR", "0")
	if defaultColorsEnabled(true) {
		t.Fatal("CLICOLOR=0 应关闭")
	}
	clearEnv(t, "CLICOLOR")
	t.Setenv("CLICOLOR_FORCE", "1")
	if !defaultColorsEnabled(false) {
		t.Fatal("CLICOLOR_FORCE 应强制")
	}
	clearEnv(t, "CLICOLOR_FORCE")
	t.Setenv("NO_COLOR", "")
	if isColorTerminal(true) {
		t.Fatal("NO_COLOR 应关闭")
	}
	clearEnv(t, "NO_COLOR")
	t.Setenv("TERM", "dumb")
	if isColorTerminal(true) {
		t.Fatal("TERM=dumb 应关闭")
	}
	clearEnv(t, "TERM")

	if defaultTrueColors(false) {
		t.Fatal("非 tty 不应真彩")
	}
	t.Setenv("COLORTERM", "truecolor")
	if defaultTrueColors(false) {
		t.Fatal("非 tty 不应真彩")
	}
	if !defaultTrueColors(true) {
		t.Fatal("tty + truecolor 应真彩")
	}
	t.Setenv("COLORTERM", "24bit")
	if !defaultTrueColors(true) {
		t.Fatal("24bit 应真彩")
	}
	t.Setenv("COLORTERM", "kitty")
	if defaultTrueColors(true) {
		t.Fatal("其他 COLORTERM 不应真彩")
	}
}

func TestEnabledAccessors(t *testing.T) {
	resetColorCache()
	SetColorsEnabled(true)
	if !ColorsEnabled() {
		t.Fatal("stdout 应着色")
	}
	SetColorsEnabled(false)
	if ColorsEnabled() {
		t.Fatal("stdout 应关闭")
	}
	SetColorsEnabledStderr(true)
	if !ColorsEnabledStderr() {
		t.Fatal("stderr 应着色")
	}
	SetTrueColorsEnabled(true)
	if !TrueColorsEnabled() {
		t.Fatal("stdout 应真彩")
	}
	SetTrueColorsEnabledStderr(true)
	if !TrueColorsEnabledStderr() {
		t.Fatal("stderr 应真彩")
	}

	resetColorCache()
	_ = ColorsEnabled()
	_ = ColorsEnabledStderr()
	_ = TrueColorsEnabled()
	_ = TrueColorsEnabledStderr()
}

func TestTerminalFile(t *testing.T) {
	if isTerminalFile(nil) {
		t.Fatal("nil 不应为终端")
	}
	file, err := os.CreateTemp(t.TempDir(), "console")
	if err != nil {
		t.Fatal(err)
	}
	if isTerminalFile(file) {
		t.Fatal("普通文件不应为终端")
	}
	_ = file.Close()
	if isTerminalFile(file) {
		t.Fatal("已关闭文件不应为终端")
	}
}

func TestStyleRender(t *testing.T) {
	reset := "\x1b[0m"
	force := true
	check := func(style *Style, want string) {
		t.Helper()
		if got := style.ForceStyling(force).ApplyTo("x").String(); got != want {
			t.Fatalf("got %q, want %q", got, want)
		}
	}
	check(NewStyle(), "x")
	check(NewStyle().Red(), "\x1b[31mx"+reset)
	check(NewStyle().Bright().Red(), "\x1b[38;5;9mx"+reset)
	check(NewStyle().Color256(42), "\x1b[38;5;42mx"+reset)
	check(NewStyle().TrueColor(1, 2, 3), "\x1b[38;2;1;2;3mx"+reset)
	check(NewStyle().OnBlue(), "\x1b[44mx"+reset)
	check(NewStyle().Blue(), "\x1b[34mx"+reset)
	check(NewStyle().OnBright().OnGreen(), "\x1b[48;5;10mx"+reset)
	check(NewStyle().OnColor256(17), "\x1b[48;5;17mx"+reset)
	check(NewStyle().OnTrueColor(1, 2, 3), "\x1b[48;2;1;2;3mx"+reset)
	check(NewStyle().Bold(), "\x1b[1mx"+reset)
	check(
		NewStyle().Bold().Dim().Italic().Underlined().Blink().BlinkFast().Reverse().Hidden().Strikethrough(),
		"\x1b[1m\x1b[2m\x1b[3m\x1b[4m\x1b[5m\x1b[6m\x1b[7m\x1b[8m\x1b[9mx"+reset,
	)
	check(NewStyle().Attr(AttrBold), "\x1b[1mx"+reset)
	check(NewStyle().Fg(Black), "\x1b[30mx"+reset)
	check(NewStyle().Bg(White), "\x1b[47mx"+reset)
	check(NewStyle().Black(), "\x1b[30mx"+reset)
	check(NewStyle().Green(), "\x1b[32mx"+reset)
	check(NewStyle().Yellow(), "\x1b[33mx"+reset)
	check(NewStyle().Magenta(), "\x1b[35mx"+reset)
	check(NewStyle().Cyan(), "\x1b[36mx"+reset)
	check(NewStyle().White(), "\x1b[37mx"+reset)
	check(NewStyle().OnBlack(), "\x1b[40mx"+reset)
	check(NewStyle().OnRed(), "\x1b[41mx"+reset)
	check(NewStyle().OnYellow(), "\x1b[43mx"+reset)
	check(NewStyle().OnMagenta(), "\x1b[45mx"+reset)
	check(NewStyle().OnCyan(), "\x1b[46mx"+reset)
	check(NewStyle().OnWhite(), "\x1b[47mx"+reset)

	off := false
	if got := NewStyle().Red().ForceStyling(off).ApplyTo("x").String(); got != "x" {
		t.Fatalf("关闭样式 = %q", got)
	}

	SetColorsEnabled(true)
	if got := NewStyle().Red().ApplyTo("x").String(); got != "\x1b[31mx"+reset {
		t.Fatalf("全局开启 = %q", got)
	}
	SetColorsEnabled(false)
	if got := NewStyle().Red().ApplyTo("x").String(); got != "x" {
		t.Fatalf("全局关闭 = %q", got)
	}
	SetColorsEnabledStderr(true)
	if got := NewStyle().Red().ForStderr().ApplyTo("x").String(); got != "\x1b[31mx"+reset {
		t.Fatalf("stderr 开启 = %q", got)
	}
	if got := NewStyle().Red().ForStderr().ForStdout().ApplyTo("x").String(); got != "x" {
		t.Fatalf("ForStdout = %q", got)
	}

	styled := Styled("x").ForceStyling(true)
	if got := styled.String(); got != "x" {
		t.Fatalf("空样式 = %q", got)
	}
	if got := Styled("x").ForStderr().String(); got != "x" {
		t.Fatalf("空样式 stderr = %q", got)
	}
}

func TestFromDotted(t *testing.T) {
	force := true
	cases := []struct {
		spec string
		want string
	}{
		{"red.on_blue.bold", "\x1b[31m\x1b[44m\x1b[1mx\x1b[0m"},
		{"#ff0000", "\x1b[38;2;255;0;0mx\x1b[0m"},
		{"on_#112233", "\x1b[48;2;17;34;51mx\x1b[0m"},
		{"42.on_17", "\x1b[38;5;42m\x1b[48;5;17mx\x1b[0m"},
		{"bright.red", "\x1b[38;5;9mx\x1b[0m"},
		{"on_bright.on_green", "\x1b[48;5;10mx\x1b[0m"},
		{"nope", "x"},
		{"#zzzzzz", "x"},
		{"on_#zzzzzz", "x"},
		{"#12345", "x"},
		{"on_300", "x"},
	}
	for _, c := range cases {
		if got := StyleFromDotted(c.spec).ForceStyling(force).ApplyTo("x").String(); got != c.want {
			t.Errorf("%s = %q, want %q", c.spec, got, c.want)
		}
	}
	if _, _, _, ok := parseHex("12"); ok {
		t.Fatal("短十六进制应失败")
	}
}

func TestStyledObjectBuilders(t *testing.T) {
	obj := Styled("x").ForceStyling(true)
	if obj.String() != "\x1b[36mx\x1b[0m" && obj.Cyan().String() != "\x1b[36mx\x1b[0m" {
		t.Fatal("链式着色")
	}
	want := NewStyle().Red().OnBlue().Bold().ApplyTo("x").ForceStyling(true).String()
	if got := Styled("x").Red().OnBlue().Bold().ForceStyling(true).String(); got != want {
		t.Fatalf("链式 = %q, want %q", got, want)
	}

	calls := []func(*StyledObject){
		func(o *StyledObject) { o.Black() },
		func(o *StyledObject) { o.Red() },
		func(o *StyledObject) { o.Green() },
		func(o *StyledObject) { o.Yellow() },
		func(o *StyledObject) { o.Blue() },
		func(o *StyledObject) { o.Magenta() },
		func(o *StyledObject) { o.Cyan() },
		func(o *StyledObject) { o.White() },
		func(o *StyledObject) { o.Bright() },
		func(o *StyledObject) { o.OnBlack() },
		func(o *StyledObject) { o.OnRed() },
		func(o *StyledObject) { o.OnGreen() },
		func(o *StyledObject) { o.OnYellow() },
		func(o *StyledObject) { o.OnBlue() },
		func(o *StyledObject) { o.OnMagenta() },
		func(o *StyledObject) { o.OnCyan() },
		func(o *StyledObject) { o.OnWhite() },
		func(o *StyledObject) { o.OnBright() },
		func(o *StyledObject) { o.Bold() },
		func(o *StyledObject) { o.Dim() },
		func(o *StyledObject) { o.Italic() },
		func(o *StyledObject) { o.Underlined() },
		func(o *StyledObject) { o.Blink() },
		func(o *StyledObject) { o.BlinkFast() },
		func(o *StyledObject) { o.Reverse() },
		func(o *StyledObject) { o.Hidden() },
		func(o *StyledObject) { o.Strikethrough() },
		func(o *StyledObject) { o.ForStdout() },
		func(o *StyledObject) { o.Fg(Red) },
		func(o *StyledObject) { o.Bg(Blue) },
		func(o *StyledObject) { o.Attr(AttrBold) },
		func(o *StyledObject) { o.Color256(1) },
		func(o *StyledObject) { o.TrueColor(1, 2, 3) },
		func(o *StyledObject) { o.OnColor256(1) },
		func(o *StyledObject) { o.OnTrueColor(1, 2, 3) },
	}
	for _, call := range calls {
		call(obj)
	}
	if obj.String() == "" {
		t.Fatal("代理后应能渲染")
	}
}
