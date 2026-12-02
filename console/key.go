// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

package console

import (
	"bufio"
	"errors"
	"io"
	"strings"
	"unicode"
)

// KeyKind 是按键类别。
type KeyKind int

const (
	KeyUnknown KeyKind = iota
	KeyArrowLeft
	KeyArrowRight
	KeyArrowUp
	KeyArrowDown
	KeyEnter
	KeyEscape
	KeyBackspace
	KeyHome
	KeyEnd
	KeyTab
	KeyBackTab
	KeyAlt
	KeyDel
	KeyShift
	KeyInsert
	KeyPageUp
	KeyPageDown
	KeyChar
	KeyCtrlC
)

// Key 是一次按键。
type Key struct {
	Kind KeyKind
	Char rune
}

func readRune(reader *bufio.Reader) (rune, error) {
	value, _, err := reader.ReadRune()
	if err != nil {
		return 0, err
	}
	return value, nil
}

// ReadChar 读取一个字符。
func ReadChar(reader *bufio.Reader) (rune, error) {
	return readRune(reader)
}

var csiKeys = map[rune]KeyKind{
	'A': KeyArrowUp, 'B': KeyArrowDown, 'C': KeyArrowRight, 'D': KeyArrowLeft,
	'H': KeyHome, 'F': KeyEnd, 'Z': KeyBackTab,
}

var csiTildeKeys = map[string]KeyKind{
	"1": KeyHome, "7": KeyHome, "4": KeyEnd, "8": KeyEnd,
	"2": KeyInsert, "3": KeyDel, "5": KeyPageUp, "6": KeyPageDown,
}

func readEscape(reader *bufio.Reader) Key {
	prefix, err := readRune(reader)
	if err != nil {
		return Key{Kind: KeyEscape}
	}
	if prefix == 'O' {
		final, err := readRune(reader)
		if err != nil {
			return Key{Kind: KeyUnknown}
		}
		if kind, ok := csiKeys[final]; ok {
			return Key{Kind: kind}
		}
		return Key{Kind: KeyUnknown}
	}
	if prefix != '[' {
		return Key{Kind: KeyUnknown}
	}
	params := ""
	for {
		ch, err := readRune(reader)
		if err != nil {
			return Key{Kind: KeyUnknown}
		}
		if (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || ch == '~' {
			if ch == '~' {
				if kind, ok := csiTildeKeys[params]; ok {
					return Key{Kind: kind}
				}
				return Key{Kind: KeyUnknown}
			}
			if kind, ok := csiKeys[ch]; ok {
				return Key{Kind: kind}
			}
			return Key{Kind: KeyUnknown}
		}
		params += string(ch)
	}
}

// ReadKey 读取一个按键；ESC 序列解析为方向键等。
func ReadKey(reader *bufio.Reader) (Key, error) {
	value, err := readRune(reader)
	if err != nil {
		return Key{}, err
	}
	switch value {
	case '\r', '\n':
		return Key{Kind: KeyEnter}, nil
	case 0x1b:
		return readEscape(reader), nil
	case 0x7f, '\b':
		return Key{Kind: KeyBackspace}, nil
	case '\t':
		return Key{Kind: KeyTab}, nil
	case 0x03:
		return Key{Kind: KeyCtrlC}, nil
	}
	if value >= 0x20 && unicode.IsPrint(value) {
		return Key{Kind: KeyChar, Char: value}, nil
	}
	return Key{Kind: KeyUnknown}, nil
}

// ReadLine 读取一行；去掉行尾换行，EOF 返回已读内容。
func ReadLine(reader *bufio.Reader) (string, error) {
	line, err := reader.ReadString('\n')
	if err != nil && !errors.Is(err, io.EOF) {
		return "", err
	}
	line = strings.TrimSuffix(line, "\n")
	line = strings.TrimSuffix(line, "\r")
	return line, nil
}
