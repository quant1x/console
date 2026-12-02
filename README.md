# console

Quant1X 的终端基础能力库：**console-rs/console 0.16.6 的 Python / C++ / Go / Zig 实现**。

- Rust 列直接复用 console-rs（本仓 crate 只做 `pub use`），作为语义基准。
- Python 是其余移植语言的 spec；C++ / Go / Zig 按 Python 补齐。
- 协议 MIT。

## 当前状态

| 语言 | 状态 |
| --- | --- |
| Rust | 已对齐：`quant1x-console` 薄封装 `console 0.16.6` |
| Python | 已对齐：`style` / `width` / `ansi` / `emoji` 工具层 |
| Go | 已对齐：`style` / `width` / `ansi` / `emoji`，语句覆盖 100% |
| C++ | 已对齐 console-rs 契约，行/分支/函数 100% |
| Zig | 已对齐 console-rs 契约，行覆盖 100%（平台回显开关除外） |
| Term（Phase 2） | Python / Go / C++ / Zig 已实现 |
| 输入（Phase 3） | Python / Go / C++ / Zig 已解析 ESC 序列并实现 `read_line_initial_text` |

`read_secure_line` 四语言均已提供：Python 走 `getpass`，Go 走 `x/term`，C++ / Zig 关闭
stdin 回显后读取；非终端一律返回空串。

非终端（后台服务 / 守护进程）下的读操作与 console-rs 一致：`read_char` 报错、
`read_key` 返回 UNKNOWN、`read_line` 返回空串，不会阻塞。

`read_key_raw` 与 `read_key` 等价：本实现不把 Ctrl-C 转成 SIGINT，两者都返回 `CTRL_C`。

Phase 1a 的工具层覆盖：`Style` / `Color` / `Attribute` / `StyledObject`、颜色开关
（`CLICOLOR` / `CLICOLOR_FORCE` / `NO_COLOR`）、`measure_text_width`、
`truncate_str`、`pad_str*`、`strip_ansi_codes`、`AnsiCodeIterator`、`Emoji`。

## Python

```python
from console import Style, measure_text_width, style, truncate_str

print(style("quite").cyan().force_styling(True))
print(Style.from_dotted_str("red.on_blue").apply_to("x").force_styling(True))
print(measure_text_width("\x1b[31m中文\x1b[0m"), truncate_str("很长的一段中文标题", 10, "…"))
```

安装与验证：

```sh
pip install -e .
python -m pytest console -q
python -m coverage run --branch -m pytest console -q && python -m coverage report
```

## Rust

```rust
use console::{style, Style};

println!("This is {} neat", style("quite").cyan());
let cyan = Style::new().cyan();
println!("{}", cyan.apply_to("quite"));
```

`cargo test` 运行 console-rs 的 re-export 冒烟与对拍。

## 对拍语料

- `tests/parity_cases_console_rs.tsv`：console-rs 0.16.6 生成的基准语料，
  Python / Rust 使用；生成器为 `examples/gen_parity.rs`。
- `tests/parity_keys_python.tsv`：按键序列 → `KeyKind` 的基准，以 Python 为 spec，
  四语言共用；输入统一按 UTF-8 解码，C1 控制符视为不可打印。

## 目录

```
Cargo.toml / lib.rs     Rust 薄封装（console-rs 0.16.6）
console/
  style.py              Color / Attribute / Style / StyledObject / 颜色开关
  width.py              measure_text_width / truncate_str / pad_str*
  ansi.py               AnsiCodeIterator / strip_ansi_codes
  emoji.py              Emoji / wants_emoji
  term.py / term.go / term.*  Term / TermFeatures / 尺寸 / 光标
  key.py / key.go / key.*  Key / 基础输入
  ansi.* / color.* / width.* / emoji.*   五语言实现（Rust 为 console-rs 薄封装）
tests/
  parity_cases_console_rs.tsv
scripts/
  zig_coverage.sh       Zig 行覆盖（Linux/macOS）
examples/gen_parity.rs  console-rs 基准语料生成器
```

## 许可

MIT，见 `LICENSE`。Rust 侧依赖 console-rs（MIT）。
