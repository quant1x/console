// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

package console

import (
	"bufio"
	"encoding/hex"
	"os"
	"path/filepath"
	"runtime"
	"strconv"
	"strings"
	"testing"
)

func decodeCase(t *testing.T, value string) string {
	t.Helper()
	if value == "" {
		return ""
	}
	raw, err := hex.DecodeString(value)
	if err != nil {
		t.Fatalf("非法十六进制 %q: %v", value, err)
	}
	return string(raw)
}

func caseAlign(name string) Alignment {
	switch name {
	case "l":
		return AlignLeft
	case "c":
		return AlignCenter
	default:
		return AlignRight
	}
}

func runCase(t *testing.T, op, text, a, b, c string) string {
	t.Helper()
	switch op {
	case "measure":
		return strconv.Itoa(MeasureTextWidth(text))
	case "strip":
		return StripAnsiCodes(text)
	case "truncate":
		width, err := strconv.Atoi(a)
		if err != nil {
			t.Fatalf("非法宽度 %q", a)
		}
		return TruncateStr(text, width, decodeCase(t, b))
	case "pad":
		width, err := strconv.Atoi(a)
		if err != nil {
			t.Fatalf("非法宽度 %q", a)
		}
		var tail *string
		if c != "-" {
			value := decodeCase(t, c)
			tail = &value
		}
		return PadStr(text, width, caseAlign(b), tail)
	case "style":
		return StyleFromDotted(decodeCase(t, a)).ApplyTo(text).ForceStyling(true).String()
	default:
		t.Fatalf("未知 op: %s", op)
		return ""
	}
}

// TestParityCases 读取 console-rs 基准语料。
func TestParityCases(t *testing.T) {
	_, file, _, ok := runtime.Caller(0)
	if !ok {
		t.Fatal("无法定位测试文件")
	}
	path := filepath.Join(filepath.Dir(file), "..", "tests", "parity_cases_console_rs.tsv")
	data, err := os.ReadFile(path)
	if err != nil {
		t.Fatalf("读取对拍语料: %v", err)
	}
	count := 0
	for index, line := range strings.Split(string(data), "\n") {
		line = strings.TrimSuffix(line, "\r")
		if line == "" || strings.HasPrefix(line, "#") {
			continue
		}
		fields := strings.Split(line, "\t")
		if len(fields) != 6 {
			t.Fatalf("第 %d 行列数不对: %q", index+1, line)
		}
		got := runCase(t, fields[0], decodeCase(t, fields[1]), fields[2], fields[3], fields[4])
		if want := decodeCase(t, fields[5]); got != want {
			t.Fatalf("第 %d 行对拍失败: %q != %q", index+1, got, want)
		}
		count++
	}
	if count == 0 {
		t.Fatal("对拍语料为空")
	}
}

// keyKindNames 把 KeyKind 映射为对拍语料里的名字。
var keyKindNames = [...]string{
	"unknown", "arrow_left", "arrow_right", "arrow_up", "arrow_down",
	"enter", "escape", "backspace", "home", "end", "tab", "back_tab",
	"alt", "del", "shift", "insert", "page_up", "page_down", "char", "ctrl_c",
}

// TestParityKeys 读取按键序列语料，校验与 Python spec 一致。
func TestParityKeys(t *testing.T) {
	_, file, _, ok := runtime.Caller(0)
	if !ok {
		t.Fatal("无法定位测试文件")
	}
	path := filepath.Join(filepath.Dir(file), "..", "tests", "parity_keys_python.tsv")
	data, err := os.ReadFile(path)
	if err != nil {
		t.Fatalf("读取按键语料: %v", err)
	}
	count := 0
	for index, line := range strings.Split(string(data), "\n") {
		line = strings.TrimSuffix(line, "\r")
		if line == "" || strings.HasPrefix(line, "#") {
			continue
		}
		fields := strings.Split(line, "\t")
		if len(fields) != 2 {
			t.Fatalf("第 %d 行列数不对: %q", index+1, line)
		}
		key, err := ReadKey(bufio.NewReader(strings.NewReader(decodeCase(t, fields[0]))))
		if err != nil {
			t.Fatalf("第 %d 行读取失败: %v", index+1, err)
		}
		if got := keyKindNames[key.Kind]; got != fields[1] {
			t.Fatalf("第 %d 行对拍失败: %q != %q", index+1, got, fields[1])
		}
		count++
	}
	if count == 0 {
		t.Fatal("按键语料为空")
	}
}
