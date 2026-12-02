# console.width — 列宽契约

对齐 console-rs `utils.rs` 与 `ansi.rs`（Python `console/width.py`）。

## 测宽

- `measure_text_width(s)`：可打印 ASCII 直接取字节长度；否则用
  `AnsiCodeIterator` 跳过 ANSI，再按 Unicode 列宽累加。
- 组合字符、ZWJ 连接的 emoji 序列按显示簇计宽（例如家庭 emoji 为 2 列）。
- 控制字符为 0 列，东亚宽/全角字符为 2 列。

## 截断

`truncate_str(s, width, tail)`：

- 超宽时追加 `tail`；
- 不拆开显示簇（基字符 + 组合字符、ZWJ 连接序列）；
- 区间内的 ANSI 序列原样保留；
- 不超宽时原样返回。

## 补白

- `pad_str(s, width, Alignment, truncate=None)`：按列宽补空格。
- `pad_str_with(..., pad: str)`：补指定字符；`pad` 宽度为 0 时按 1 列处理。
- 超宽时：`truncate=None` 原样返回，否则调用 `truncate_str`。
- `Alignment`：`LEFT` / `CENTER` / `RIGHT`。

## ANSI

- `AnsiCodeIterator` 产出 `(text, is_ansi)`，支持 `current_slice()` / `rest_slice()`；
- `strip_ansi_codes` 与 `WithoutAnsi` 只保留非 ANSI 部分；
- 支持 CSI、OSC、DCS 与 C1 `0x9B`。

C++ / Go / Zig 仍在 Phase 1b 迁移中，当前实现尚未完全对齐本契约。
