// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

package console

import (
	"bufio"
	"errors"
	"strings"
	"testing"
)

func TestReadChar(t *testing.T) {
	value, err := ReadChar(bufio.NewReader(strings.NewReader("a")))
	if err != nil || value != 'a' {
		t.Fatal("read char")
	}
	if _, err := ReadChar(bufio.NewReader(strings.NewReader(""))); err == nil {
		t.Fatal("EOF 应返回错误")
	}
}

func TestReadKey(t *testing.T) {
	cases := map[rune]KeyKind{
		'\r': KeyEnter, '\n': KeyEnter, 0x1b: KeyEscape,
		0x7f: KeyBackspace, '\b': KeyBackspace, '\t': KeyTab, 0x03: KeyCtrlC, 0x01: KeyUnknown,
		0x85: KeyUnknown, '中': KeyChar,
	}
	for raw, kind := range cases {
		key, err := ReadKey(bufio.NewReader(strings.NewReader(string(raw))))
		if err != nil || key.Kind != kind {
			t.Fatalf("ReadKey(%q) = %v,%v", raw, key, err)
		}
	}
	key, err := ReadKey(bufio.NewReader(strings.NewReader("A")))
	if err != nil || key.Kind != KeyChar || key.Char != 'A' {
		t.Fatal("printable")
	}
	if _, err := ReadKey(bufio.NewReader(strings.NewReader(""))); err == nil {
		t.Fatal("EOF 应返回错误")
	}
}

func TestEscapeSequences(t *testing.T) {
	cases := map[string]KeyKind{
		"\x1b[A": KeyArrowUp, "\x1b[B": KeyArrowDown, "\x1b[C": KeyArrowRight, "\x1b[D": KeyArrowLeft,
		"\x1b[H": KeyHome, "\x1b[F": KeyEnd, "\x1b[Z": KeyBackTab,
		"\x1b[3~": KeyDel, "\x1b[5~": KeyPageUp, "\x1b[6~": KeyPageDown,
		"\x1b[2~": KeyInsert, "\x1b[1~": KeyHome, "\x1b[4~": KeyEnd,
		"\x1b[1;5A": KeyArrowUp, "\x1b[7~": KeyHome, "\x1b[8~": KeyEnd,
		"\x1bOA": KeyArrowUp, "\x1bOX": KeyUnknown, "\x1b[99~": KeyUnknown,
		"\x1b[Q": KeyUnknown, "\x1bX": KeyUnknown, "\x1b[": KeyUnknown,
		"\x1bO": KeyUnknown, "\x1b[!": KeyUnknown, "\x1b[!A": KeyArrowUp,
		"\x1b": KeyEscape,
	}
	for raw, kind := range cases {
		key, err := ReadKey(bufio.NewReader(strings.NewReader(raw)))
		if err != nil || key.Kind != kind {
			t.Fatalf("ReadKey(%q) = %v,%v", raw, key, err)
		}
	}
}

func TestReadLine(t *testing.T) {
	line, err := ReadLine(bufio.NewReader(strings.NewReader("abc\nrest")))
	if err != nil || line != "abc" {
		t.Fatal(line, err)
	}
	line, _ = ReadLine(bufio.NewReader(strings.NewReader("abc\r\n")))
	if line != "abc" {
		t.Fatal(line)
	}
	line, _ = ReadLine(bufio.NewReader(strings.NewReader("abc")))
	if line != "abc" {
		t.Fatal(line)
	}
	broken := bufio.NewReader(errReader{})
	if _, err := ReadLine(broken); err == nil {
		t.Fatal("应返回读取错误")
	}
}

type errReader struct{}

func (errReader) Read([]byte) (int, error) { return 0, errors.New("read") }

func TestTermInput(t *testing.T) {
	writer := &fakeWriter{}
	term := newTerm(writer, strings.NewReader("a\nb\n"), false, targetReadWritePair, nil, true)
	if value, err := term.ReadChar(); err != nil || value != 'a' {
		t.Fatal(value, err)
	}
	if key, err := term.ReadKey(); err != nil || key.Kind != KeyEnter {
		t.Fatal(key, err)
	}
	if line, err := term.ReadLine(); err != nil || line != "b" {
		t.Fatal(line, err)
	}

	plain := NewTerm(&fakeWriter{})
	if _, err := plain.ReadChar(); err == nil {
		t.Fatal("非终端 ReadChar 应报错")
	}
	if key, err := plain.ReadKey(); err != nil || key.Kind != KeyUnknown {
		t.Fatal("非终端 ReadKey 应返回 KeyUnknown", key, err)
	}
	if line, err := plain.ReadLine(); err != nil || line != "" {
		t.Fatal("非终端 ReadLine 应返回空串", line, err)
	}

	bare := newTerm(&fakeWriter{}, nil, false, targetReadWritePair, nil, true)
	if _, err := bare.ReadChar(); err == nil {
		t.Fatal("tty 无 reader")
	}
	if _, err := bare.ReadKey(); err == nil {
		t.Fatal("tty 无 reader")
	}
	if _, err := bare.ReadLine(); err == nil {
		t.Fatal("tty 无 reader")
	}

	broken := newTerm(&fakeWriter{}, errReader{}, false, targetReadWritePair, nil, true)
	if _, err := broken.ReadChar(); err == nil {
		t.Fatal("ReadChar 应返回读取错误")
	}
}

func TestTermReadCharSkipsOtherKeys(t *testing.T) {
	term := newTerm(&fakeWriter{}, strings.NewReader("\x1b[A\r"), false, targetReadWritePair, nil, true)
	if value, err := term.ReadChar(); err != nil || value != '\n' {
		t.Fatal(value, err)
	}
}

func TestTermReadKeyRaw(t *testing.T) {
	term := newTerm(&fakeWriter{}, strings.NewReader("A"), false, targetReadWritePair, nil, true)
	if key, err := term.ReadKeyRaw(); err != nil || key.Kind != KeyChar || key.Char != 'A' {
		t.Fatal(key, err)
	}
	plain := NewTerm(&fakeWriter{})
	if key, err := plain.ReadKeyRaw(); err != nil || key.Kind != KeyUnknown {
		t.Fatal(key, err)
	}
}
