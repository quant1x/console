// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

package console

import (
	"os"
	"path/filepath"
	"testing"
)

func envOf(pairs map[string]string) func(string) (string, bool) {
	return func(key string) (string, bool) {
		v, ok := pairs[key]
		return v, ok
	}
}

func TestStyleRendering(t *testing.T) {
	if got := NewStyle("").Render("x", ColorTrueColor); got != "x" {
		t.Fatalf("空说明符 = %q", got)
	}
	if got := NewStyle("red").Render("", ColorTrueColor); got != "" {
		t.Fatalf("空文本 = %q", got)
	}
	cases := []struct {
		spec, want string
	}{
		{"red", "\x1b[31mx\x1b[0m"},
		{"green.bold", "\x1b[32m\x1b[1mx\x1b[0m"},
		{"on_blue", "\x1b[44mx\x1b[0m"},
		{"bright.red", "\x1b[38;5;9mx\x1b[0m"},
		{"on_bright.on_green", "\x1b[48;5;10mx\x1b[0m"},
		{"42", "\x1b[38;5;42mx\x1b[0m"},
		{"#ff0000", "\x1b[38;2;255;0;0mx\x1b[0m"},
		{"on_#112233", "\x1b[48;2;17;34;51mx\x1b[0m"},
		{"bold", "\x1b[1mx\x1b[0m"},
	}
	for _, c := range cases {
		if got := NewStyle(c.spec).Render("x", ColorTrueColor); got != c.want {
			t.Errorf("%s = %q, want %q", c.spec, got, c.want)
		}
	}
}

func TestStyleModeMatrix(t *testing.T) {
	if got := NewStyle("red.bold").Render("x", ColorNone); got != "x" {
		t.Fatalf("NONE 应原样返回: %q", got)
	}
	if got := NewStyle("red").Render("x", ColorANSI16); got != "\x1b[31mx\x1b[0m" {
		t.Fatalf("16 色 named = %q", got)
	}
	if got := NewStyle("bright.red").Render("x", ColorANSI16); got != "\x1b[91mx\x1b[0m" {
		t.Fatalf("16 色 bright = %q", got)
	}
	if got := NewStyle("#ff0000").Render("x", ColorANSI16); got != "\x1b[91mx\x1b[0m" {
		t.Fatalf("16 色 RGB = %q", got)
	}
	if got := NewStyle("on_#ffffff").Render("x", ColorANSI16); got != "\x1b[107mx\x1b[0m" {
		t.Fatalf("16 色背景 RGB = %q", got)
	}
	if got := NewStyle("#ff0000").Render("x", ColorANSI256); got != "\x1b[38;5;196mx\x1b[0m" {
		t.Fatalf("256 色 RGB = %q", got)
	}
	if got := NewStyle("on_17").Render("x", ColorANSI256); got != "\x1b[48;5;17mx\x1b[0m" {
		t.Fatalf("256 色背景 = %q", got)
	}
	if got := NewStyle("42").Render("x", ColorANSI16); got == "" || got[0:2] != "\x1b[" {
		t.Fatalf("16 色 256 下标 = %q", got)
	}
	if got := NewStyle("on_17").Render("x", ColorANSI16); got == "" || got[0:2] != "\x1b[" {
		t.Fatalf("16 色背景 256 下标 = %q", got)
	}
}

func TestStyleInvalid(t *testing.T) {
	for _, spec := range []string{"nope", "on_300", "300", "on_x", "#12345", "on_#11223", "#gggggg", "on_#gggggg", "#12zz34", "#1234zz"} {
		if got := NewStyle(spec).Render("x", ColorTrueColor); got != "x" {
			t.Errorf("%s = %q", spec, got)
		}
	}
}

func TestApplyANSIStyleAndSpec(t *testing.T) {
	style := NewStyle("red")
	if style.Spec() != "red" {
		t.Fatalf("Spec = %q", style.Spec())
	}
	if got := ApplyANSIStyle("x", "red", ColorTrueColor); got != "\x1b[31mx\x1b[0m" {
		t.Fatalf("ApplyANSIStyle = %q", got)
	}
	if got := ApplyANSIStyle("x", "red", ColorNone); got != "x" {
		t.Fatalf("ApplyANSIStyle NONE = %q", got)
	}
}

func TestPalette(t *testing.T) {
	if got := rgbTo256(0, 0, 0); got != 16 {
		t.Fatalf("黑 = %d", got)
	}
	if got := rgbTo256(255, 255, 255); got != 231 {
		t.Fatalf("白 = %d", got)
	}
	if got := rgbTo256(100, 100, 100); got != 241 {
		t.Fatalf("灰 = %d", got)
	}
	if got := rgbTo256(95, 0, 0); got != 52 {
		t.Fatalf("立方 r = %d", got)
	}
	if got := rgbTo256(0, 95, 0); got != 22 {
		t.Fatalf("立方 g = %d", got)
	}
	if got := rgbTo256(0, 0, 95); got != 17 {
		t.Fatalf("立方 b = %d", got)
	}
	if got := rgbTo256(47, 0, 0); got != 16 {
		t.Fatalf("level 0 = %d", got)
	}
	if got := rgbTo256(114, 0, 0); got != 52 {
		t.Fatalf("level 2 = %d", got)
	}
	if r, g, b := rgb256ToRGB(1); r != 128 || g != 0 || b != 0 {
		t.Fatalf("16 色表还原 = %d,%d,%d", r, g, b)
	}
	if r, g, b := rgb256ToRGB(21); r != 0 || g != 0 || b != 255 {
		t.Fatalf("立方还原 = %d,%d,%d", r, g, b)
	}
	if r, g, b := rgb256ToRGB(232); r != 8 || g != 8 || b != 8 {
		t.Fatalf("灰阶还原 = %d,%d,%d", r, g, b)
	}
	if got := nearest16(255, 0, 0); got != 9 {
		t.Fatalf("最近红 = %d", got)
	}
	if got := nearest16(255, 255, 255); got != 15 {
		t.Fatalf("最近白 = %d", got)
	}
	if got := sgr16(1, true); got != "31" {
		t.Fatalf("sgr fg 暗 = %s", got)
	}
	if got := sgr16(9, true); got != "91" {
		t.Fatalf("sgr fg 亮 = %s", got)
	}
	if got := sgr16(1, false); got != "41" {
		t.Fatalf("sgr bg 暗 = %s", got)
	}
	if got := sgr16(9, false); got != "101" {
		t.Fatalf("sgr bg 亮 = %s", got)
	}
	if _, ok := parseHex("f"); ok {
		t.Fatal("短十六进制应失败")
	}
	if _, ok := parseHex("zz"); ok {
		t.Fatal("非十六进制应失败")
	}
	if _, ok := parseRGB("12345"); ok {
		t.Fatal("短 RGB 应失败")
	}
	if _, ok := parseRGB("12zz34"); ok {
		t.Fatal("非法 RGB 应失败")
	}
}

func TestDetectColorMode(t *testing.T) {
	cases := []struct {
		name   string
		tty    bool
		choice ColorChoice
		env    map[string]string
		want   ColorMode
	}{
		{"never", true, ColorNever, map[string]string{"COLORTERM": "truecolor"}, ColorNone},
		{"always 默认 256", false, ColorAlways, nil, ColorANSI256},
		{"always 真彩", false, ColorAlways, map[string]string{"COLORTERM": "truecolor"}, ColorTrueColor},
		{"always 24bit", false, ColorAlways, map[string]string{"COLORTERM": "24bit"}, ColorTrueColor},
		{"always 256", false, ColorAlways, map[string]string{"TERM": "xterm-256color"}, ColorANSI256},
		{"auto 非 tty", false, ColorAuto, nil, ColorNone},
		{"auto tty", true, ColorAuto, nil, ColorANSI16},
		{"auto 真彩", true, ColorAuto, map[string]string{"COLORTERM": "truecolor"}, ColorTrueColor},
		{"auto 256", true, ColorAuto, map[string]string{"TERM": "screen-256color"}, ColorANSI256},
		{"no_color", true, ColorAuto, map[string]string{"NO_COLOR": "1"}, ColorNone},
		{"no_color 空串", true, ColorAuto, map[string]string{"NO_COLOR": ""}, ColorANSI16},
		{"clicolor", true, ColorAuto, map[string]string{"CLICOLOR": "0"}, ColorNone},
		{"clicolor 1", true, ColorAuto, map[string]string{"CLICOLOR": "1"}, ColorANSI16},
		{"dumb", true, ColorAuto, map[string]string{"TERM": "dumb"}, ColorNone},
		{"force", false, ColorAuto, map[string]string{"FORCE_COLOR": "1"}, ColorANSI16},
		{"clicolor_force", false, ColorAuto, map[string]string{"CLICOLOR_FORCE": "1"}, ColorANSI16},
		{"force 覆盖 no_color", false, ColorAuto, map[string]string{"FORCE_COLOR": "1", "NO_COLOR": "1"}, ColorANSI16},
		{"force 0", false, ColorAuto, map[string]string{"FORCE_COLOR": "0"}, ColorNone},
		{"非信号 COLORTERM", true, ColorAuto, map[string]string{"COLORTERM": "kitty", "TERM": "xterm"}, ColorANSI16},
	}
	for _, c := range cases {
		if got := DetectColorModeWith(c.tty, c.choice, envOf(c.env)); got != c.want {
			t.Errorf("%s: got %v, want %v", c.name, got, c.want)
		}
	}
}

func TestColorSupportedAndTerminal(t *testing.T) {
	if !ColorSupported(true) || ColorSupported(false) {
		t.Fatal("ColorSupported 判定错误")
	}
	if IsTerminal(nil) {
		t.Fatal("nil 不应视为终端")
	}
	dir := t.TempDir()
	path := filepath.Join(dir, "f.txt")
	if err := os.WriteFile(path, []byte("x"), 0o600); err != nil {
		t.Fatal(err)
	}
	f, err := os.Open(path)
	if err != nil {
		t.Fatal(err)
	}
	if IsTerminal(f) {
		t.Fatal("普通文件不应视为终端")
	}
	_ = f.Close()
	if IsTerminal(f) {
		t.Fatal("已关闭文件不应视为终端")
	}
}

func TestDetectColorModeUsesProcessEnv(t *testing.T) {
	t.Setenv("NO_COLOR", "1")
	if got := DetectColorMode(true, ColorAuto); got != ColorNone {
		t.Fatalf("进程环境 NO_COLOR 未生效: %v", got)
	}
}
