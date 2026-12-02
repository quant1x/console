# console

Quant1X 的终端基础能力库。仓库按 monorepo 组织，把各语言共用的终端能力收敛到一处，
最终为 [mopr](https://codeberg.org/quant1x/mopr) 与 [quant1x](https://codeberg.org/quant1x/quant1x)
提供统一的终端颜色与字符宽度。

Python 是语义锚点（spec）：新能力先落 Python 实现与用例，`.md` 与代码同批更新；
其它语言按 spec 对齐。协议为 MIT。

## 当前范围

| 模块 | 能力 | 状态 |
| --- | --- | --- |
| `console.width` | 字符宽度、ANSI 分段、可见宽度、切片、补白与截断 | 已实现 |
| `console.color` | 着色开关与色深探测、样式说明符解析与渲染 | 已实现 |
| 表格渲染 | 终端表格 | 规划中 |
| 进度条 | 由 `mpb` 提供，复用本库的宽度与颜色 | 不在本仓 |

## 多语言

| 语言 | 入口 | 说明 |
| --- | --- | --- |
| Python | `console/*.py` | 语义锚点（spec），零第三方依赖 |
| Rust | `Cargo.toml` + `console/*.rs` | 宽度表用 `unicode-width 0.2`，API 按 Python 契约对齐 |

## 安装

```sh
pip install -e .   # Python
cargo test         # Rust
```

Python 侧 `requires-python >= 3.10`；Rust 侧工具链由 `rust-toolchain.toml` 固定。

## 快速开始

```python
from console import Style, detect_color_mode, measure_text_width, truncate

line = "名称  涨幅"
print(f"{line}  可见宽度={measure_text_width(line)}")

mode = detect_color_mode()  # 依 tty、NO_COLOR、TERM 判定
accent = Style("green.bold")
print(accent.render("+3.21%", mode), truncate("很长的一段中文标题", 10))
```

```rust
use console::color::{ColorMode, Style};
use console::width::{measure_text_width, truncate};

assert_eq!(measure_text_width("\x1b[31m中文\x1b[0m"), 4);
assert_eq!(truncate("很长的一段中文标题", 11), "很长的一段…");
assert_eq!(Style::new("#ff0000").render("涨幅", ColorMode::Ansi16), "\x1b[91m涨幅\x1b[0m");
```

## 测试与覆盖率

```sh
python -m pytest console -q                              # Python 用例
python -m coverage run --branch -m pytest console -q     # Python 覆盖率（行 + 分支）
python -m coverage report                                # 门槛 100%，低于则失败

cargo test                                               # Rust 单元用例 + 对拍
cargo llvm-cov --lib --fail-under-lines 100              # Rust 库覆盖率（行/区域/函数）
```

`tests/parity_cases.tsv` 是 Python 与 Rust 共用的对拍语料，由 Python spec 生成
（`tests/gen_parity_cases.py`）；`console/parity_test.py` 与 `tests/parity.rs`
读同一份文件，要求两边输出逐字一致。

## 目录

```
Cargo.toml      Rust crate（package = quant1x-console，lib = console）
lib.rs          Rust crate 入口，聚合 console 模块
console/
  mod.rs        Rust 模块入口，重导出 width / color
  width.py      字符宽度、ANSI 分段、测宽、切片、补白、截断
  width.rs      width 的 Rust 实现
  width.md      宽度契约
  color.py      色深与着色开关探测、样式说明符
  color.rs      color 的 Rust 实现
  color.md      颜色契约
```
