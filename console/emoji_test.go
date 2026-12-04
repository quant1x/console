// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

package console

import (
	"os"
	"runtime"
	"testing"
)

func TestEmoji(t *testing.T) {
	if !wantsEmojiFor("darwin") {
		t.Fatal("macOS 应支持 emoji")
	}
	t.Setenv("WT_SESSION", "1")
	if !wantsEmojiFor("windows") {
		t.Fatal("Windows Terminal 应支持 emoji")
	}
	_ = os.Unsetenv("WT_SESSION")
	if wantsEmojiFor("windows") {
		t.Fatal("旧控制台不应支持 emoji")
	}
	t.Setenv("LANG", "zh_CN.UTF-8")
	if !wantsEmojiFor("linux") {
		t.Fatal("UTF-8 locale 应支持 emoji")
	}
	t.Setenv("LANG", "C")
	if wantsEmojiFor("linux") {
		t.Fatal("C locale 不应支持 emoji")
	}
}

func TestEmojiString(t *testing.T) {
	if runtime.GOOS == "windows" {
		t.Setenv("WT_SESSION", "1")
	} else {
		t.Setenv("LANG", "C.UTF-8")
	}
	if got := (Emoji{Emoji: "🚀", Fallback: "->"}).String(); got != "🚀" {
		t.Fatalf("emoji = %q", got)
	}
	if runtime.GOOS == "darwin" {
		return
	}
	if runtime.GOOS == "windows" {
		_ = os.Unsetenv("WT_SESSION")
	} else {
		_ = os.Unsetenv("LANG")
	}
	if got := (Emoji{Emoji: "🚀", Fallback: "->"}).String(); got != "->" {
		t.Fatalf("fallback = %q", got)
	}
}
