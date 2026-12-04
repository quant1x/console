// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

package console

import (
	"errors"
	"os"
	"runtime"
	"strings"
	"testing"
)

type fakeWriter struct {
	data    strings.Builder
	flushed int
	err     error
}

func (w *fakeWriter) Write(p []byte) (int, error) {
	if w.err != nil {
		return 0, w.err
	}
	return w.data.Write(p)
}

func (w *fakeWriter) Flush() error { w.flushed++; return nil }

func TestTermWrite(t *testing.T) {
	writer := &fakeWriter{}
	term := newTerm(writer, nil, false, targetStdout, nil, false)
	if err := term.WriteString("a"); err != nil {
		t.Fatal(err)
	}
	if err := term.WriteLine("b"); err != nil {
		t.Fatal(err)
	}
	if writer.data.String() != "ab\n" {
		t.Fatalf("data = %q", writer.data.String())
	}
	if err := term.Flush(); err != nil || writer.flushed != 1 {
		t.Fatal("flush")
	}
}

func TestTermBuffered(t *testing.T) {
	writer := &fakeWriter{}
	term := newTerm(writer, nil, true, targetStdout, nil, false)
	_ = term.WriteString("a")
	_ = term.WriteLine("b")
	if writer.data.Len() != 0 {
		t.Fatal("缓冲期间不应写穿")
	}
	if err := term.Flush(); err != nil {
		t.Fatal(err)
	}
	if writer.data.String() != "ab\n" {
		t.Fatalf("data = %q", writer.data.String())
	}
	_ = term.Flush()
}

func TestTermWriteErrors(t *testing.T) {
	writer := &fakeWriter{err: errors.New("write")}
	term := newTerm(writer, nil, false, targetStdout, nil, false)
	if err := term.WriteString("x"); err == nil {
		t.Fatal("应返回写入错误")
	}
	if err := term.WriteLine("x"); err == nil {
		t.Fatal("应返回写入错误")
	}
	buffered := newTerm(writer, nil, true, targetStdout, nil, false)
	_ = buffered.WriteString("x")
	if err := buffered.Flush(); err == nil {
		t.Fatal("flush 应返回写入错误")
	}
}

func TestTermSize(t *testing.T) {
	file, err := os.CreateTemp(t.TempDir(), "term")
	if err != nil {
		t.Fatal(err)
	}
	defer file.Close()
	term := newTerm(file, nil, false, targetStdout, nil, false)

	old := terminalSizeFn
	defer func() { terminalSizeFn = old }()
	terminalSizeFn = func(*os.File) (int, int, error) { return 80, 24, nil }
	if rows, columns, ok := term.SizeChecked(); !ok || rows != 24 || columns != 80 {
		t.Fatalf("size = %d,%d,%v", rows, columns, ok)
	}
	if rows, columns := term.Size(); rows != 24 || columns != 80 {
		t.Fatal("size fallback")
	}
	terminalSizeFn = func(*os.File) (int, int, error) { return 0, 0, nil }
	if _, _, ok := term.SizeChecked(); ok {
		t.Fatal("零尺寸应失败")
	}
	if rows, columns := term.Size(); rows != 24 || columns != 80 {
		t.Fatal("零尺寸回退")
	}
	terminalSizeFn = func(*os.File) (int, int, error) { return 0, 0, errors.New("size") }
	if _, _, ok := term.SizeChecked(); ok {
		t.Fatal("错误应失败")
	}
	if _, _, ok := newTerm(&fakeWriter{}, nil, false, targetStdout, nil, false).SizeChecked(); ok {
		t.Fatal("非文件不应有尺寸")
	}
	_, _, _ = old(file)
}

func TestTermControls(t *testing.T) {
	writer := &fakeWriter{}
	term := newTerm(writer, nil, false, targetStdout, nil, false)
	_ = term.MoveCursorTo(1, 2)
	_ = term.MoveCursorUp(2)
	_ = term.MoveCursorDown(3)
	_ = term.MoveCursorLeft(4)
	_ = term.MoveCursorRight(5)
	_ = term.MoveCursorUp(0)
	_ = term.MoveCursorDown(0)
	_ = term.MoveCursorLeft(0)
	_ = term.MoveCursorRight(0)
	_ = term.ClearLine()
	_ = term.ClearLastLines(2)
	_ = term.ClearLastLines(0)
	_ = term.ClearScreen()
	_ = term.ClearToEndOfScreen()
	_ = term.ClearChars(3)
	_ = term.ClearChars(0)
	term.SetTitle("t")
	_ = term.ShowCursor()
	_ = term.HideCursor()
	want := "\x1b[3;2H\x1b[2A\x1b[3B\x1b[4D\x1b[5C" +
		"\r\x1b[2K\x1b[2A\r\x1b[2K\x1b[1B\r\x1b[2K\x1b[1B\x1b[2A" +
		"\r\x1b[2J\r\x1b[H\r\x1b[0J\x1b[3D\x1b[0K" +
		"\x1b[?25h\x1b[?25l"
	if writer.data.String() != want {
		t.Fatalf("data = %q", writer.data.String())
	}
}

func TestTermControlErrors(t *testing.T) {
	writer := &fakeWriter{err: errors.New("write")}
	term := newTerm(writer, nil, false, targetStdout, nil, false)
	funcs := []func() error{
		func() error { return term.MoveCursorTo(1, 1) },
		func() error { return term.MoveCursorUp(1) },
		func() error { return term.MoveCursorDown(1) },
		func() error { return term.MoveCursorLeft(1) },
		func() error { return term.MoveCursorRight(1) },
		func() error { return term.ClearLine() },
		func() error { return term.ClearLastLines(1) },
		func() error { return term.ClearScreen() },
		func() error { return term.ClearToEndOfScreen() },
		func() error { return term.ClearChars(1) },
		func() error { return term.ShowCursor() },
		func() error { return term.HideCursor() },
	}
	for _, fn := range funcs {
		if err := fn(); err == nil {
			t.Fatal("应返回写入错误")
		}
	}
}

type failingWriter struct {
	writes int
	failAt int
}

func (w *failingWriter) Write(p []byte) (int, error) {
	w.writes++
	if w.writes == w.failAt {
		return 0, errors.New("write")
	}
	return len(p), nil
}

type failingFlusher struct {
	fakeWriter
}

func (w *failingFlusher) Flush() error { return errors.New("flush") }

func TestTermFlushBranches(t *testing.T) {
	buffer := &strings.Builder{}
	plain := newTerm(buffer, nil, false, targetStdout, nil, false)
	if err := plain.Flush(); err != nil {
		t.Fatal(err)
	}
	flusher := &failingFlusher{}
	term := newTerm(flusher, nil, false, targetStdout, nil, false)
	if err := term.Flush(); err == nil {
		t.Fatal("应返回 flush 错误")
	}
	for failAt := 2; failAt <= 6; failAt++ {
		writer := &failingWriter{failAt: failAt}
		if err := newTerm(writer, nil, false, targetStdout, nil, false).ClearLastLines(2); err == nil {
			t.Fatalf("failAt=%d 应返回错误", failAt)
		}
	}
}

func TestTermStyleTargetPair(t *testing.T) {
	writer := &fakeWriter{}
	style := NewStyle().Red()
	term := NewTermWithReader(strings.NewReader(""), writer, style)
	if term.Style() != style || term.Target() != targetReadWritePair {
		t.Fatal("reader/style 未保存")
	}
	if NewTerm(writer).Target() != targetStdout {
		t.Fatal("target")
	}
}

func TestTermConstructors(t *testing.T) {
	_ = StdTerm()
	_ = StderrTerm()
	_ = BufferedStdTerm()
	_ = BufferedStderrTerm()
	_ = UserAttended()
	_ = UserAttendedStderr()
}

func TestTermTitleAndProbe(t *testing.T) {
	writer := &fakeWriter{}
	tty := newTerm(writer, nil, false, targetStdout, nil, true)
	tty.SetTitle("t")
	if writer.data.String() != "\x1b]0;t\x07" {
		t.Fatal("tty title")
	}
	if !tty.IsTerm() {
		t.Fatal("isTTY")
	}
}

func TestTermFeatures(t *testing.T) {
	clearEnv(t, "NO_COLOR", "TERM", "COLORTERM")
	tty := newTerm(&fakeWriter{}, nil, false, targetStdout, nil, true).Features()
	if !tty.IsAttended() || tty.IsMsysTTY() {
		t.Fatal("tty features")
	}
	if tty.Family() != familyFor(runtime.GOOS) {
		t.Fatal("family")
	}
	plain := newTerm(&fakeWriter{}, nil, false, targetStdout, nil, false).Features()
	if plain.IsAttended() || plain.ColorsSupported() || plain.TrueColorsSupported() || plain.WantsEmoji() {
		t.Fatal("非 tty features")
	}
	if plain.Family() != familyFile {
		t.Fatal("非 tty family")
	}
	t.Setenv("TERM", "xterm")
	if !tty.ColorsSupported() {
		t.Fatal("xterm 颜色")
	}
	t.Setenv("NO_COLOR", "")
	if tty.ColorsSupported() {
		t.Fatal("NO_COLOR")
	}
	clearEnv(t, "NO_COLOR")
	t.Setenv("TERM", "dumb")
	if tty.ColorsSupported() {
		t.Fatal("dumb")
	}
	t.Setenv("TERM", "xterm")
	t.Setenv("COLORTERM", "truecolor")
	if !tty.TrueColorsSupported() {
		t.Fatal("true colors")
	}
	t.Setenv("COLORTERM", "kitty")
	if tty.TrueColorsSupported() {
		t.Fatal("非真彩")
	}
}

func TestPlatformHelpers(t *testing.T) {
	if familyFor("windows") != familyWindowsConsole || familyFor("linux") != familyUnixTerm {
		t.Fatal("familyFor")
	}
	if !isDumbFor("linux", "", false) || isDumbFor("windows", "", false) {
		t.Fatal("isDumbFor 默认值")
	}
	if !isDumbFor("windows", "dumb", true) || isDumbFor("windows", "xterm", true) {
		t.Fatal("isDumbFor 显式值")
	}
}

func TestTermReadLineInitialText(t *testing.T) {
	writer := &fakeWriter{}
	term := newTerm(writer, strings.NewReader("c\x7f\r"), false, targetReadWritePair, nil, true)
	got, err := term.ReadLineInitialText("ab")
	if err != nil || got != "" {
		t.Fatalf("got=%q err=%v", got, err)
	}
	if writer.data.String() != "abc\x1b[1D\x1b[0K\nab" {
		t.Fatalf("data = %q", writer.data.String())
	}

	writer = &fakeWriter{}
	term = newTerm(writer, strings.NewReader("x\ry"), false, targetReadWritePair, nil, true)
	if got, err = term.ReadLineInitialText(""); err != nil || got != "x" {
		t.Fatalf("suffix = %q, %v", got, err)
	}

	writer = &fakeWriter{}
	term = newTerm(writer, strings.NewReader("x"), false, targetReadWritePair, nil, true)
	if got, err = term.ReadLineInitialText("a"); err != nil || got != "x" {
		t.Fatalf("eof = %q, %v", got, err)
	}

	writer = &fakeWriter{}
	term = newTerm(writer, strings.NewReader("\x7f\r"), false, targetReadWritePair, nil, true)
	if got, err = term.ReadLineInitialText("ab"); err != nil || got != "" {
		t.Fatalf("prefix backspace = %q, %v", got, err)
	}

	writer = &fakeWriter{}
	term = newTerm(writer, strings.NewReader("\x1b[A\r"), false, targetReadWritePair, nil, true)
	if got, err = term.ReadLineInitialText("q"); err != nil || got != "" {
		t.Fatalf("ignored keys = %q, %v", got, err)
	}

	plain := newTerm(&fakeWriter{}, strings.NewReader("x\r"), false, targetReadWritePair, nil, false)
	if got, err = plain.ReadLineInitialText("a"); err != nil || got != "" {
		t.Fatalf("non tty = %q, %v", got, err)
	}

	bare := newTerm(&fakeWriter{}, nil, false, targetReadWritePair, nil, true)
	if _, err = bare.ReadLineInitialText(""); err == nil {
		t.Fatal("无 reader 应返回错误")
	}

	broken := newTerm(&fakeWriter{}, errReader{}, false, targetReadWritePair, nil, true)
	if _, err = broken.ReadLineInitialText(""); err == nil {
		t.Fatal("读取错误应返回")
	}

	for _, failAt := range []int{1, 2, 3, 4} {
		w := &failingWriter{failAt: failAt}
		tt := newTerm(w, strings.NewReader("c\x7f\r"), false, targetReadWritePair, nil, true)
		if _, err = tt.ReadLineInitialText(""); err == nil {
			t.Fatalf("failAt=%d 应返回写入错误", failAt)
		}
	}

	for _, src := range []string{"c\r", "\x7f\r"} {
		tt := newTerm(&failingFlusher{}, strings.NewReader(src), false, targetReadWritePair, nil, true)
		if _, err = tt.ReadLineInitialText(""); err == nil {
			t.Fatalf("src=%q 应返回 flush 错误", src)
		}
	}
}

func TestTermReadSecureLine(t *testing.T) {
	original := readPasswordFn
	defer func() { readPasswordFn = original }()

	if got, err := newTerm(&fakeWriter{}, nil, false, targetStdout, nil, false).ReadSecureLine(); err != nil || got != "" {
		t.Fatalf("非终端 = %q, %v", got, err)
	}
	if _, err := newTerm(&fakeWriter{}, strings.NewReader("x"), false, targetReadWritePair, nil, true).ReadSecureLine(); err == nil {
		t.Fatal("非文件输入应返回错误")
	}

	writer := &fakeWriter{}
	fileTerm := newTerm(writer, os.Stdin, false, targetReadWritePair, nil, true)
	readPasswordFn = func(int) ([]byte, error) { return []byte("secret"), nil }
	if got, err := fileTerm.ReadSecureLine(); err != nil || got != "secret" {
		t.Fatalf("got=%q err=%v", got, err)
	}
	if writer.data.String() != "\n" {
		t.Fatalf("data=%q", writer.data.String())
	}

	readPasswordFn = func(int) ([]byte, error) { return nil, errors.New("read") }
	if _, err := fileTerm.ReadSecureLine(); err == nil {
		t.Fatal("读取错误应返回")
	}

	readPasswordFn = func(int) ([]byte, error) { return []byte("x"), nil }
	bad := newTerm(&failingWriter{failAt: 1}, os.Stdin, false, targetReadWritePair, nil, true)
	if _, err := bad.ReadSecureLine(); err == nil {
		t.Fatal("写入错误应返回")
	}
}
