# console.color — 颜色契约

## 是什么

终端颜色的两件事：

1. **能力探测**：这次输出该不该着色、能表示多少色（16 / 256 / 真彩色）
2. **样式渲染**：把 `green.bold` 一类说明符变成 SGR 序列，低色深时自动降级

`mopr` 与 `quant1x` 现有的 `NO_COLOR` + `isatty` 判断、手写 ANSI 常量，统一收敛到这里。

## 能力探测

`detect_color_mode(stream=None, choice=AUTO, env=None) -> ColorMode`：

| 条件 | 结果 |
| --- | --- |
| `choice=never` | `NONE` |
| `CLICOLOR_FORCE` / `FORCE_COLOR` 非空且非 `0` | 越过后续关闭条件，按色深环境判定 |
| `NO_COLOR` 非空 | `NONE` |
| `CLICOLOR=0` | `NONE` |
| `TERM=dumb` | `NONE` |
| 目标流不是 tty | `NONE` |
| `COLORTERM=truecolor` / `24bit` | `TRUECOLOR` |
| `TERM` 含 `256color` | `ANSI256` |
| 无信号 | `always` → `ANSI256`；`auto` → `ANSI16` |

- `NO_COLOR` 只在**非空**时生效；实测 `NO_COLOR=`（空串）按未设置处理。
- 强制变量优先于 `NO_COLOR`：用户显式要求着色时以强制为准。
- `is_tty` 吞掉 `AttributeError` / `ValueError` / `OSError`，流不支持 `isatty` 时视为非终端。

## 样式说明符

点分语法，片段顺序无关，无法识别的片段忽略：

| 片段 | 含义 |
| --- | --- |
| `black` … `white` | 前景 8 色 |
| `bright` | 与颜色名连用，取亮色 |
| `on_<color>` / `on_bright` | 背景色 / 亮背景 |
| `bold`、`dim`、`italic`、`underlined`、`blink`、`blink_fast`、`reverse`、`hidden`、`strikethrough` | 文本属性 |
| `0` … `255` | 前景 256 色下标 |
| `on_0` … `on_255` | 背景 256 色下标 |
| `#rrggbb` / `on_#rrggbb` | 前景 / 背景真彩色 |

示例：`green.bold`、`bright.red.on_blue`、`#ff8800`、`42.on_17`。

## 色深降级

| 目标色深 | 表现 |
| --- | --- |
| `TRUECOLOR` | RGB 输出 `38;2;r;g;b` / `48;2;r;g;b`；256 与颜色名保持原样 |
| `ANSI256` | RGB 归到最近的 xterm-256 下标；其余保持 |
| `ANSI16` | RGB 与 256 都归到最近的 16 色；亮色用 `90`/`100` 段 |
| `NONE` | 不输出任何 SGR，原样返回文本 |

- 16 色按 RGB 欧氏距离取最近；256 色灰度段与 6×6×6 色立方按 xterm 标准映射。
- 属性与颜色同时存在时，输出顺序为前景、背景、属性，最后统一 `\x1b[0m` 复位。

## API

| 入口 | 说明 |
| --- | --- |
| `ColorChoice` | `AUTO` / `ALWAYS` / `NEVER`，对应 `--color` 取值 |
| `ColorMode` | `NONE` / `ANSI16` / `ANSI256` / `TRUECOLOR` |
| `detect_color_mode(...)` | 判定目标流色深 |
| `color_supported(...)` | 是否应着色 |
| `is_tty(stream)` | 目标流是否为终端 |
| `Style(spec).render(text, mode)` | 套样式 |
| `apply_ansi_style(text, spec, mode=TRUECOLOR)` | 函数式入口，签名与 `mpb` 兼容 |

## 边界约定

- 空说明符或空文本原样返回，不产生空转义对。
- `mode=NONE` 时不解析、不输出 SGR。
- Windows 控制台需先打开 `ENABLE_VIRTUAL_TERMINAL_PROCESSING`（由调用方负责），
  否则 SGR 会按普通文本打印。

## Rust 对应

| Python | Rust |
| --- | --- |
| `ColorChoice.AUTO / ALWAYS / NEVER` | `ColorChoice::Auto / Always / Never` |
| `ColorMode.NONE / ANSI16 / ANSI256 / TRUECOLOR` | `ColorMode::None / Ansi16 / Ansi256 / TrueColor` |
| `detect_color_mode(stream, choice, env)` | `detect_color_mode(is_tty, choice)` / `detect_color_mode_with(is_tty, choice, env)` |
| `color_supported(stream, env)` | `color_supported(is_tty)` |
| `Style(spec).render(text, mode=TRUECOLOR)` | `Style::new(spec).render(text, mode)`（无默认参数） |
| `apply_ansi_style(text, spec, mode=TRUECOLOR)` | `apply_ansi_style(text, spec, mode)` |

Rust 另提供链式构建：`Style::builder().red().on_blue().bold()`，以及 `Color` /
`Attribute` 枚举与 `Style::from_dotted_str`，语义与点分说明符一致。

## Go / C++ / Zig 对应

| 语义 | Go | C++ | Zig |
| --- | --- | --- | --- |
| 着色开关 | `ColorAuto` / `ColorAlways` / `ColorNever` | `ColorChoice::Auto` / `Always` / `Never` | `.auto` / `.always` / `.never` |
| 色深 | `ColorNone` / `ColorANSI16` / `ColorANSI256` / `ColorTrueColor` | `ColorMode::None` / `Ansi16` / `Ansi256` / `TrueColor` | `.none` / `.ansi16` / `.ansi256` / `.true_color` |
| 探测 | `DetectColorMode` / `DetectColorModeWith` | `detect_color_mode` / `detect_color_mode_with` | `detectColorMode` / `detectColorModeWith` |
| 样式 | `NewStyle(spec).Render(text, mode)` | `Style(spec).render(text, mode)` | `Style.init(spec).render(allocator, text, mode)` |
| 函数式入口 | `ApplyANSIStyle` | `apply_ansi_style` | `applyAnsiStyle` |

C++ 另有流式门面 `console/stream.h`：

| 入口 | 说明 |
| --- | --- |
| `colorize(os)` / `nocolorize(os)` | 强制该流着色 / 不着色 |
| `is_colorized(os)` | 该流当前是否输出颜色 |
| `style(os, spec)` | 按点分说明符输出起始 SGR |
| `color<R,G,B>(os)` / `on_color<R,G,B>(os)` | 真彩色前景 / 背景 |
| `color<Index>(os)` / `on_color<Index>(os)` | 256 色前景 / 背景 |
| `red(os)` … `white(os)`、`on_red(os)` … | 8 色前景 / 背景 |
| `reset(os)` | 输出复位序列 |

流式门面在内部复用 `Style::codes()`，因此色深降级与环境探测与字符串接口一致。
