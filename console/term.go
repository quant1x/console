// Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
// SPDX-License-Identifier: MIT

package console

import (
	"bufio"
	"errors"
	"fmt"
	"io"
	"os"
	"runtime"

	"golang.org/x/term"
)

// TermTarget 是终端输出目标。
type TermTarget int

const (
	targetStdout TermTarget = iota
	targetStderr
	targetReadWritePair
)

// TermFamily 是终端实现族。
type TermFamily int

const (
	familyFile TermFamily = iota
	familyUnixTerm
	familyWindowsConsole
)

// Term 是终端抽象。
type Term struct {
	writer   io.Writer
	reader   io.Reader
	input    *bufio.Reader
	buffer   []string
	buffered bool
	target   TermTarget
	style    *Style
	isTTY    bool
}

func writerIsTTY(writer io.Writer) bool {
	file, ok := writer.(*os.File)
	return ok && isTerminalFile(file)
}

func newTerm(writer io.Writer, reader io.Reader, buffered bool, target TermTarget, style *Style, isTTY bool) *Term {
	if style == nil {
		style = NewStyle()
	}
	term := &Term{
		writer: writer, reader: reader, buffered: buffered,
		target: target, style: style, isTTY: isTTY,
	}
	if reader != nil {
		term.input = bufio.NewReader(reader)
	}
	return term
}

// NewTerm 包装任意 writer。
func NewTerm(writer io.Writer) *Term {
	return newTerm(writer, nil, false, targetStdout, nil, writerIsTTY(writer))
}

// NewTermWithReader 包装读写对。
func NewTermWithReader(reader io.Reader, writer io.Writer, style *Style) *Term {
	return newTerm(writer, reader, false, targetReadWritePair, style, writerIsTTY(writer))
}

// StdTerm 返回 stdout 终端。
func StdTerm() *Term {
	return newTerm(os.Stdout, nil, false, targetStdout, nil, isTerminalFile(os.Stdout))
}

// StderrTerm 返回 stderr 终端。
func StderrTerm() *Term {
	return newTerm(os.Stderr, nil, false, targetStderr, nil, isTerminalFile(os.Stderr))
}

// BufferedStdTerm 返回缓冲 stdout 终端。
func BufferedStdTerm() *Term {
	return newTerm(os.Stdout, nil, true, targetStdout, nil, isTerminalFile(os.Stdout))
}

// BufferedStderrTerm 返回缓冲 stderr 终端。
func BufferedStderrTerm() *Term {
	return newTerm(os.Stderr, nil, true, targetStderr, nil, isTerminalFile(os.Stderr))
}

// Style 返回终端样式。
func (t *Term) Style() *Style { return t.style }

// Target 返回输出目标。
func (t *Term) Target() TermTarget { return t.target }

// IsTerm 返回是否连接真实终端。
func (t *Term) IsTerm() bool { return t.isTTY }

// Features 返回能力查询。
func (t *Term) Features() TermFeatures { return TermFeatures{term: t} }

// WriteString 写入字符串。
func (t *Term) WriteString(s string) error {
	if t.buffered {
		t.buffer = append(t.buffer, s)
		return nil
	}
	_, err := io.WriteString(t.writer, s)
	return err
}

// WriteLine 写入一行。
func (t *Term) WriteLine(s string) error {
	if err := t.WriteString(s); err != nil {
		return err
	}
	return t.WriteString("\n")
}

// Flush 刷新缓冲。
func (t *Term) Flush() error {
	if t.buffered && len(t.buffer) > 0 {
		if _, err := io.WriteString(t.writer, joinStrings(t.buffer)); err != nil {
			return err
		}
		t.buffer = t.buffer[:0]
	}
	if flusher, ok := t.writer.(interface{ Flush() error }); ok {
		return flusher.Flush()
	}
	return nil
}

func joinStrings(parts []string) string {
	out := ""
	for _, part := range parts {
		out += part
	}
	return out
}

var terminalSizeFn = func(file *os.File) (int, int, error) {
	return term.GetSize(int(file.Fd()))
}

// SizeChecked 返回终端尺寸 (rows, columns)。
func (t *Term) SizeChecked() (int, int, bool) {
	file, ok := t.writer.(*os.File)
	if !ok {
		return 0, 0, false
	}
	width, height, err := terminalSizeFn(file)
	if err != nil || width <= 0 || height <= 0 {
		return 0, 0, false
	}
	return height, width, true
}

// Size 返回终端尺寸，无法确定时回退 24x80。
func (t *Term) Size() (int, int) {
	if rows, columns, ok := t.SizeChecked(); ok {
		return rows, columns
	}
	return 24, 80
}

// MoveCursorTo 移到 0 基坐标 (x, y)。
func (t *Term) MoveCursorTo(x, y int) error {
	return t.WriteString(fmt.Sprintf("\x1b[%d;%dH", y+1, x+1))
}

// MoveCursorUp 上移 n 行。
func (t *Term) MoveCursorUp(n int) error {
	return t.moveCursor(n, 'A')
}

// MoveCursorDown 下移 n 行。
func (t *Term) MoveCursorDown(n int) error {
	return t.moveCursor(n, 'B')
}

// MoveCursorLeft 左移 n 列。
func (t *Term) MoveCursorLeft(n int) error {
	return t.moveCursor(n, 'D')
}

// MoveCursorRight 右移 n 列。
func (t *Term) MoveCursorRight(n int) error {
	return t.moveCursor(n, 'C')
}

func (t *Term) moveCursor(n int, direction byte) error {
	if n <= 0 {
		return nil
	}
	return t.WriteString(fmt.Sprintf("\x1b[%d%c", n, direction))
}

// ClearLine 清除当前行。
func (t *Term) ClearLine() error {
	return t.WriteString("\r\x1b[2K")
}

// ClearLastLines 清除光标之前的 n 行。
func (t *Term) ClearLastLines(n int) error {
	if err := t.MoveCursorUp(n); err != nil {
		return err
	}
	for i := 0; i < n; i++ {
		if err := t.ClearLine(); err != nil {
			return err
		}
		if err := t.MoveCursorDown(1); err != nil {
			return err
		}
	}
	return t.MoveCursorUp(n)
}

// ClearScreen 清屏并回到左上角。
func (t *Term) ClearScreen() error {
	return t.WriteString("\r\x1b[2J\r\x1b[H")
}

// ClearToEndOfScreen 清除光标到屏幕末尾。
func (t *Term) ClearToEndOfScreen() error {
	return t.WriteString("\r\x1b[0J")
}

// ClearChars 清除当前行末尾 n 个字符。
func (t *Term) ClearChars(n int) error {
	if n <= 0 {
		return nil
	}
	return t.WriteString(fmt.Sprintf("\x1b[%dD\x1b[0K", n))
}

// ReadChar 读取一个字符；非终端返回错误，回车返回 '\n'。
func (t *Term) ReadChar() (rune, error) {
	if !t.isTTY {
		return 0, errors.New("console: 不是终端")
	}
	if t.input == nil {
		return 0, io.EOF
	}
	for {
		key, err := t.ReadKey()
		if err != nil {
			return 0, err
		}
		switch key.Kind {
		case KeyChar:
			return key.Char, nil
		case KeyEnter:
			return '\n', nil
		}
	}
}

// ReadKey 读取一个按键；非终端返回 KeyUnknown。
func (t *Term) ReadKey() (Key, error) {
	if !t.isTTY {
		return Key{Kind: KeyUnknown}, nil
	}
	if t.input == nil {
		return Key{}, io.EOF
	}
	return ReadKey(t.input)
}

// ReadKeyRaw 读取一个按键（raw）；本实现不把 Ctrl-C 转成信号，与 ReadKey 等价。
func (t *Term) ReadKeyRaw() (Key, error) {
	return t.ReadKey()
}

// ReadLine 读取一行；非终端返回空串。
func (t *Term) ReadLine() (string, error) {
	return t.ReadLineInitialText("")
}

// ReadLineInitialText 带初始文本读取一行，返回初始文本之后新输入的文本。
//
// 初始文本不可退格删除；非终端直接返回空串，与 console-rs 一致。
func (t *Term) ReadLineInitialText(initial string) (string, error) {
	if !t.isTTY {
		return "", nil
	}
	if t.input == nil {
		return "", io.EOF
	}
	if err := t.WriteString(initial); err != nil {
		return "", err
	}
	chars := []rune(initial)
	prefix := len(chars)
	for {
		key, err := t.ReadKey()
		if err != nil {
			if errors.Is(err, io.EOF) {
				return string(chars[prefix:]), nil
			}
			return "", err
		}
		switch key.Kind {
		case KeyBackspace:
			if prefix < len(chars) {
				last := chars[len(chars)-1]
				chars = chars[:len(chars)-1]
				if err := t.ClearChars(charWidth(last)); err != nil {
					return "", err
				}
			}
			if err := t.Flush(); err != nil {
				return "", err
			}
		case KeyChar:
			chars = append(chars, key.Char)
			if err := t.WriteString(string(key.Char)); err != nil {
				return "", err
			}
			if err := t.Flush(); err != nil {
				return "", err
			}
		case KeyEnter:
			if err := t.WriteString("\n" + initial); err != nil {
				return "", err
			}
			return string(chars[prefix:]), nil
		}
	}
}

// ReadSecureLine 无回显读取一行；非终端返回空串，与 console-rs 一致。
func (t *Term) ReadSecureLine() (string, error) {
	if !t.isTTY {
		return "", nil
	}
	file, ok := t.reader.(*os.File)
	if !ok {
		return "", errors.New("console: 输入流不是终端文件")
	}
	value, err := readPasswordFn(int(file.Fd()))
	if err != nil {
		return "", err
	}
	if err := t.WriteLine(""); err != nil {
		return "", err
	}
	return string(value), nil
}

// readPasswordFn 读取无回显输入；测试可替换。
var readPasswordFn = term.ReadPassword

// SetTitle 设置终端标题。
func (t *Term) SetTitle(title string) {
	if !t.isTTY {
		return
	}
	_ = t.WriteString("\x1b]0;" + title + "\x07")
}

// ShowCursor 显示光标。
func (t *Term) ShowCursor() error {
	return t.WriteString("\x1b[?25h")
}

// HideCursor 隐藏光标。
func (t *Term) HideCursor() error {
	return t.WriteString("\x1b[?25l")
}

// TermFeatures 是终端能力查询。
type TermFeatures struct {
	term *Term
}

// IsAttended 返回是否连接真实终端。
func (f TermFeatures) IsAttended() bool { return f.term.isTTY }

// ColorsSupported 返回终端是否支持颜色。
func (f TermFeatures) ColorsSupported() bool {
	if !f.IsAttended() {
		return false
	}
	if _, ok := os.LookupEnv("NO_COLOR"); ok {
		return false
	}
	return !IsDumb()
}

// TrueColorsSupported 返回终端是否支持真彩色。
func (f TermFeatures) TrueColorsSupported() bool {
	if !f.ColorsSupported() {
		return false
	}
	value := os.Getenv("COLORTERM")
	return value == "truecolor" || value == "24bit"
}

// IsMsysTTY 返回是否 MSYS 终端。
func (f TermFeatures) IsMsysTTY() bool { return false }

// WantsEmoji 返回是否适合 emoji。
func (f TermFeatures) WantsEmoji() bool { return f.IsAttended() && WantsEmoji() }

// Family 返回终端实现族。
func (f TermFeatures) Family() TermFamily {
	if !f.IsAttended() {
		return familyFile
	}
	return familyFor(runtime.GOOS)
}

func familyFor(goos string) TermFamily {
	if goos == "windows" {
		return familyWindowsConsole
	}
	return familyUnixTerm
}

// IsDumb 判断是否为 dumb 终端。
func IsDumb() bool {
	value, ok := os.LookupEnv("TERM")
	return isDumbFor(runtime.GOOS, value, ok)
}

func isDumbFor(goos string, value string, hasValue bool) bool {
	if hasValue {
		return value == "dumb"
	}
	return goos != "windows"
}

// UserAttended 返回 stdout 是否连接终端。
func UserAttended() bool { return StdTerm().Features().IsAttended() }

// UserAttendedStderr 返回 stderr 是否连接终端。
func UserAttendedStderr() bool { return StderrTerm().Features().IsAttended() }
