# console.width — 宽度契约

## 是什么

终端输出按**列**排版，不按字符数。`console.width` 提供两件事：

1. 把字符/字符串换算成终端列数（CJK、emoji、组合字符都要算对）
2. 在“跳过 ANSI 转义”的前提下做测宽、切片、补白与截断

进度条、表格、CLI 帮助排版都依赖这层，不再各自手写 `len()` 或 `ljust()`。

## 列宽规则

| 字符类别 | 列数 |
| --- | --- |
| ASCII 与半角字符 | 1 |
| East Asian `W`（宽）/ `F`（全角） | 2 |
| East Asian `A`（Ambiguous） | 默认 1；`DEFAULT_WIDTH.set_default_cjk(True)` 后为 2 |
| 组合字符（`Mn` / `Me`） | 0 |
| 格式字符、控制字符、代理字符 | 0 |

- 宽度单位是终端列，不是 UTF-8 字节，也不是码点数。
- CJK 开关是**进程级全局状态**，`Width` 实例共享；测试与多场景混用时需显式复位。
- 只带 ESC 或停在 CSI 引导符上的片段按普通文本处理；进入参数位后（如 `\x1b[3`）
  按 ANSI 片段计，宽度为 0，与 `mpb` 的分段状态机一致。

## ANSI 序列

- `ansi_segments(s)` 把字符串拆成 `(文本, 是否 ANSI)` 片段；ANSI 片段原样保留。
- `measure_text_width(s)` 只累加文本片段，ANSI 片段的宽度为 0。
- `ansi_slice(s, start, end)` 按可见列取子串；宽字符不会被切开，跨越边界的整字丢弃。
- `truncate(s, width, ellipsis="…")` 在超宽时截到目标列数并用省略号收尾；若结果仍带
  未闭合的 SGR，自动补 `\x1b[0m`，避免颜色外溢。

## API

| 入口 | 说明 |
| --- | --- |
| `char_width(ch, cjk=False)` | 单字符列数 |
| `str_width(s, cjk=False)` | 逐字符累加，不识别 ANSI |
| `Width.char / .str / .ansi_str` | 绑定全局 CJK 开关的实例入口 |
| `DEFAULT_WIDTH` | 进程级默认实例 |
| `ansi_segments(s)` | ANSI 分段 |
| `measure_text_width(s)` | 可见列数 |
| `ansi_slice(s, start, end)` | 按可见列切片 |
| `pad_and_truncate(s, width, align, truncate)` | 补白（`<` / `^` / `>`），可选先截断 |
| `truncate(s, width, ellipsis="…")` | 截断并加省略号 |

## 边界约定

- `width <= 0` 的补白/截断返回空串。
- `ansi_slice` 的区间是左闭右开；`start` 为负按 0 处理；`end <= start` 返回空串。
- `pad_and_truncate` 在 `truncate=False` 且文本超宽时原样返回，不补白也不截断。
- `truncate` 的目标宽度不足省略号宽度时，不再追加省略号，直接按列截断。

## 与 mpb 的关系

`mpb/style.py` 的宽度实现是本模块的移植源，公共名保持一致（`Width`、`DEFAULT_WIDTH`、
`char_width`、`str_width`、`ansi_segments`、`measure_text_width`、`ansi_slice`、
`pad_and_truncate`）。`truncate` 为本模块新增，供表格与 CLI 复用。

## Rust 对应

| Python | Rust |
| --- | --- |
| `Width` / `DEFAULT_WIDTH` | `Width` / `DEFAULT_WIDTH` |
| `set_default_cjk(bool)` | `set_default_cjk(bool)`（进程级 `AtomicBool`） |
| `char_width(ch, cjk)` | `char_width(char, bool)` |
| `str_width(s, cjk)` | `str_width(&str, bool)` |
| `measure_text_width` / `ansi_segments` / `ansi_slice` | 同名；分段返回 `Vec<(&str, bool)>`，切片返回 `String` |
| `pad_and_truncate(s, w, "<", b)` | `pad_and_truncate(s, w, Align::Left, b)` |
| `truncate(s, w, ellipsis="…")` | `truncate(s, w)` / `truncate_with(s, w, ellipsis)` |

Rust 的宽度表来自 `unicode-width 0.2`，Python 用 `unicodedata` 加规则。ASCII、CJK、
emoji 与组合字符一致；极少数连字或未分配码点可能不同。

## Go / C++ / Zig 对应

| 语义 | Go | C++ | Zig |
| --- | --- | --- | --- |
| 测可见宽度 | `MeasureTextWidth` | `measure_text_width` | `measureTextWidth` |
| 单字符 | `CharWidth` / `CharWidthWith` | `char_width` | `charWidth` / `charWidthWith` |
| 字符串 | `StrWidth` / `StrWidthWith` | `str_width` | `strWidth` / `strWidthWith` |
| 分段 | `AnsiSegments` | `ansi_segments` | `ansiSegments` |
| 切片 | `AnsiSlice` | `ansi_slice` | `ansiSlice` |
| 补白 | `PadAndTruncate` | `pad_and_truncate` | `padAndTruncate` |
| 截断 | `Truncate` / `TruncateWith` | `truncate` / `truncate_with` | `truncate` / `truncateWith` |
| CJK 开关 | `SetDefaultCJK` | `set_default_cjk` | `setDefaultCjk` |

Go 的宽度口径来自 `go-runewidth` 的窄/CJK 两套 Condition；C++ 与 Zig 直接使用
`unicode-width 0.2.2` 的区间表。
