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
| Go | `go.mod` + `console/*.go` | 宽度口径用 `go-runewidth` 的窄/CJK 两套 Condition |
| C++ | `CMakeLists.txt` + `console/*.h/.cpp` | CMake + Conan 2，静态库 `quant1x::console` |
| Zig | `build.zig` + `console/*.zig` | 与 Rust 共用同一份 unicode-width 区间表 |

## 安装

```sh
pip install -e .          # Python
cargo test                # Rust
go test ./console         # Go
zig build test            # Zig
cmake -S . -B build && cmake --build build && ctest --test-dir build --output-on-failure   # C++
conan create .            # C++ 打包 + test_package 验收
```

Python 侧 `requires-python >= 3.10`；Rust 侧工具链由 `rust-toolchain.toml` 固定；
C++ 要求 C++20。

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
assert_eq!(
    Style::builder().green().bold().render("ok", ColorMode::Ansi16),
    "\x1b[32m\x1b[1mok\x1b[0m"
);
```

## C++ 流式着色

```cpp
#include <iostream>
#include "console/stream.h"

std::cout << console::stream::green << "ok" << console::stream::reset;
console::stream::color<255, 0, 0>(std::cout);      // 真彩色前景
console::stream::on_color<17>(std::cout);          // 256 色背景
```

每个流可用 `colorize` / `nocolorize` 独立覆盖自动判定；色深仍由
`detect_color_mode` 按 tty、`NO_COLOR`、`COLORTERM` 等环境变量决定。

## 测试与覆盖率

```sh
python -m pytest console -q                              # Python 用例
python -m coverage run --branch -m pytest console -q     # Python 覆盖率（行 + 分支）
python -m coverage report                                # 门槛 100%，低于则失败

cargo test                                               # Rust 单元用例 + 对拍
cargo llvm-cov --lib --fail-under-lines 100              # Rust 库覆盖率（行/区域/函数）

go test ./console -cover                                 # Go 用例 + 覆盖率（语句 100%）

# C++：clang 源码插桩，行/分支/函数覆盖 100%（用例文件不计入分母）
cmake -S . -B build-cov -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER=clang++ -DCONSOLE_COVERAGE=ON
cmake --build build-cov
LLVM_PROFILE_FILE=cov.profraw ./build-cov/console_tests.exe tests/parity_cases.tsv
llvm-profdata merge -sparse cov.profraw -o cov.profdata
llvm-cov report ./build-cov/console_tests.exe -instr-profile=cov.profdata -ignore-filename-regex="tests[\\/]"

# Zig：Linux/macOS 下用 gdb 断点统计行覆盖（Zig 0.17.1 无内建插桩）
sh scripts/zig_coverage.sh
```

Zig 0.17.1 没有覆盖率插桩，kcov 43 也读不出它的 DWARF 行表；`scripts/zig_coverage.sh`
改为按 `.debug_line` 的地址下断点，命中即计为覆盖，当前为 `424/424`。

`tests/parity_cases.tsv` 是五语言共用的对拍语料，由 Python spec 生成
（`tests/gen_parity_cases.py`）；Python、Rust、Go、C++、Zig 的用例读同一份文件，
要求输出逐字一致。

## 目录

```
Cargo.toml           Rust crate（package = quant1x-console，lib = console）
lib.rs               Rust crate 入口
go.mod / go.sum      Go module（package console）
CMakeLists.txt       C++ 构建（静态库 console / 别名 quant1x::console）
conanfile.py         C++ Conan 2 配方
test_package/        conan create 的使用方验收
build.zig / .zon     Zig 构建
console/
  mod.rs             Rust 模块入口
  console.zig        Zig 模块入口
  width.py|.rs|.go|.h|.cpp|.zig    宽度实现
  color.py|.rs|.go|.h|.cpp|.zig    颜色实现
  unicode_width_tables.h            C++ 宽度表
  unicode_width.zig                 Zig 宽度表
  *_test.go|.py                     Python / Go 用例
  parity_test.zig                   Zig 对拍
  width.md / color.md               契约文档
tests/
  parity_cases.tsv   各语言共用对拍语料
  gen_parity_cases.py
  parity.rs          Rust 对拍
  console_test.cpp   C++ 用例 + 对拍
scripts/
  zig_coverage.sh    Zig 行覆盖（Linux/macOS，gdb 断点）
  zig_coverage.py
```
