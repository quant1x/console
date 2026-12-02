// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

package console

import (
	"os"
	"runtime"
	"strings"
)

// WantsEmoji 返回当前环境是否适合输出 emoji。
func WantsEmoji() bool {
	return wantsEmojiFor(runtime.GOOS)
}

func wantsEmojiFor(goos string) bool {
	if goos == "darwin" {
		return true
	}
	if goos == "windows" {
		_, ok := os.LookupEnv("WT_SESSION")
		return ok
	}
	return strings.HasSuffix(strings.ToUpper(os.Getenv("LANG")), "UTF-8")
}

// Emoji 是带回退文本的 emoji。
type Emoji struct {
	Emoji    string
	Fallback string
}

// String 按环境选择 emoji 或回退文本。
func (e Emoji) String() string {
	if WantsEmoji() {
		return e.Emoji
	}
	return e.Fallback
}
