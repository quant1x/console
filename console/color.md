# console.style — 颜色与样式契约

对齐 console-rs `utils.rs`（Python `console/style.py`，Rust 直接复用 console-rs）。

## 颜色开关

| 入口 | 说明 |
| --- | --- |
| `colors_enabled()` / `colors_enabled_stderr()` | stdout / stderr 是否着色；首次使用时缓存 |
| `set_colors_enabled(bool)` / `set_colors_enabled_stderr(bool)` | 覆盖缓存值 |
| `true_colors_enabled*` / `set_true_colors_enabled*` | 真彩色能力 |

默认判定：tty 且 `NO_COLOR` 未设置且 `TERM != "dumb"`，并按 `CLICOLOR != "0"`；
`CLICOLOR_FORCE != "0"` 可越过。真彩色另看 `COLORTERM=truecolor|24bit`。
不做 RGB→256→16 降级，`TrueColor` 直接输出 `38;2;r;g;b` / `48;2;r;g;b`。

## Style

- `Style()` 空样式；`Style.from_dotted_str(spec)` 解析点分说明符。
- builder：`fg/bg`、8 色、`color256`、`true_color`、`bright/on_bright`、
  `attr`、9 个属性方法。
- `force_styling(bool)`、`for_stderr()/for_stdout()`。
- `apply_to(value)` 返回 `StyledObject`，`str()` / `format()` 时渲染。
- `style(value)` 等价于空样式包装。
- 输出顺序：前景、背景、属性；仅在实际输出代码时追加 `\x1b[0m`。

## 边界

- 空样式或关闭着色时原样返回。
- 说明符无法识别的片段忽略。
- 颜色开关是进程级状态，测试需显式 `set_colors_enabled` 或 `force_styling`。

C++ / Go / Zig 仍在 Phase 1b 迁移中，当前实现尚未完全对齐本契约。
