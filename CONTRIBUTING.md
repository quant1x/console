# console — 协作规范

Quant1X 的终端基础能力库：以 Rust 的 [console](https://github.com/console-rs/console)（0.16.6）为语义参照，
Python 是其余移植的 spec，Go / C++ / Zig 是其独立移植；Rust 侧本仓只做薄封装（`pub use console::*`）。

## 目录

| 节 | 内容 |
| --- | --- |
| [1](#1-语言角色) | 语言角色 |
| [2](#2-语言与版本基线) | 语言与版本基线 |
| [3](#3-目录与多语言布局) | 目录与多语言布局 |
| [4](#4-测试与覆盖率) | 测试与覆盖率 |
| [5](#5-代码规范) | 代码规范 |
| [6](#6-文档规范) | 文档规范 |
| [7](#7-工单与台账) | 工单与台账 |
| [8](#8-编码与提交) | 编码与提交 |
| [9](#9-版本与发布) | 版本与发布 |

## 1. 语言角色

- **Python 是 spec**：`console/*.py` 定义语义、边界与失败约定；只有 Python 已定的语义才推广到别的语言。
- **Rust 是薄封装**：`lib.rs` 里 `pub use console::*`，不重写语义。
- **Go / C++ / Zig 是移植**：与 Python 行为一致；语言惯用法按各自语言写。

## 2. 语言与版本基线

| 语言 | 基线 |
| --- | --- |
| Python | `pyproject.toml` 的 `requires-python` |
| Rust | `rust-toolchain.toml`（edition 2024） |
| Go | `go.mod` |
| C++ | `CMakeLists.txt` 的 `CMAKE_CXX_STANDARD`；依赖由 `conanfile.py` 管 |
| Zig | `build.zig.zon` 的 `minimum_zig_version` |

## 3. 目录与多语言布局

### 3.1 源码集中在 `console/`

所有实现放 `console/` 子目录，根目录只留清单与配置文件。

### 3.2 同一功能同基名

```
console/ansi.go   ansi.py   ansi.cpp   ansi.h   ansi.zig
console/width.*   color.*   emoji.*    key.*    term.*
```

某语言暂缺时，在对应 Issue 里记「未落地」并写明原因，不留空实现——空实现会被读成「这里已经支持」。

### 3.3 语言独有文件

Zig 的 `console.zig`、`echo.zig`、`unicode_width.zig` 与 C++ 的 `stream.h` / `stream.cpp` 属语言侧补充，
在 `README.md` 的文件表里标注「仅 XX」。

### 3.4 `temp/` 是垃圾站

临时脚本、探针、覆盖率中间产物落 `temp/`，不入库、不进提交。

## 4. 测试与覆盖率

| 语言 | 命令 | 门槛 |
| --- | --- | --- |
| Python | `python -m pytest console -q` | `pyproject.toml` 的 `fail_under = 100` |
| Rust | `cargo test --all-targets` | CI 另跑 `cargo fmt --check`、`cargo clippy --all-targets -- -D warnings` |
| Go | `go vet ./...`；`go test ./console -coverprofile=cover.out` | 语句覆盖须 100%；`gofmt -l console` 须为空 |
| C++ | `cmake -S . -B build-cpp -DCMAKE_BUILD_TYPE=Debug` → `cmake --build build-cpp --config Debug` → `ctest --test-dir build-cpp -C Debug --output-on-failure` | 行 / 分支 / 函数覆盖按 CI 脚本 |
| Zig | `zig build test` | 行覆盖按 `scripts/zig_coverage.sh` |

- 用例与被测文件同目录、同基名（如 `ansi_test.cpp`、`progress_bar_render_test.py`）。
- 覆盖率门槛只升不降；确实降了必须在 Issue 里写明原因。

## 5. 代码规范

### 5.1 注释

注释回答「这是什么、怎么做」；不写「原来是 X、现在改成 Y」这类变更叙事，写进提交信息。

### 5.2 调试开关

行为决策归模块自己；公开 API 不暴露「做不做」开关。仅为调试保留的开关命名 `debug_*`，默认值即生产行为。

### 5.3 跨平台分支

Windows 控制台、`isatty`、终端宽度这类差异要把分支条件写清，不靠运行时试错；同一能力的各平台实现用文件名
后缀（`*_windows.go` 等）分开，避免长 `runtime.GOOS` 分支。

### 5.4 资源与生命周期

终端状态的获取与恢复要成对：颜色、光标、原始模式即使在异常路径上也必须恢复，否则调用方的终端会留在错误状态。

### 5.5 错误与失败约定

失败返回错误 / 抛出异常，不用 panic 表达运行时故障；「当前平台不支持这项能力」与「参数非法」要分开表达。

### 5.6 幂等与重复触发

写样式、清屏、刷新这类可被重复调用的路径，重复执行结果必须与一次相同；做不到的在模块 `.md` 或 `README.md`
写明「重复触发会怎样、为什么暂时接受」。

### 5.7 依赖与外部行为

新增第三方依赖须在 Issue 里说明理由与替代方案；语义以 Python spec 为准，不因某个库的行为反向改契约。

### 5.8 文件编码与行尾约定

- 源码一律 **UTF-8 无 BOM、LF**；`.bat` / `.cmd` 是唯一例外（GBK + CRLF，**禁 BOM**）。
- `.githooks/pre-commit`（`text_check.py`）拦本次新增行里混入的 BOM，`commit-msg` 拦提交信息乱码与 AI 署名；
  首次 clone 后执行 `git config core.hooksPath .githooks`。
- **工具回写陷阱**：编辑器插件、`Set-Content`、跨平台拷贝可能把整份文件改成 CRLF 或加 BOM，而可见字符一字未变
  —— 症状是 `git status` 报整个文件被改动、`git diff` 却为空。按仓库口径重新检出，不要手工另存。
- BOM 要按字节全文查，只看文件头三字节会漏掉被拼进中间的那种。

## 6. 文档规范

- `README.md`：定位、语言表、各语言命令、覆盖率要求。
- `console/color.md`、`console/width.md`：颜色与列宽契约，**语义变更必须同批更新**。
- 文档里的字母与数字一律半角，全角只留给汉字与中文标点。

## 7. 工单与台账

每项任务先在 Codeberg（`quant1x/console`）建一张 Issue，再动代码。

- **标题模板** `type[scope]:一句话`（半角冒号）：`type` 取 `特性` / `缺陷` / `任务` / `文档`；`scope` 取
  模块名（`ansi` / `width` / `color` / `term` / `docs` / `ci`）。
- **正文四段**：背景 / 需求 / 不在本次范围 / 验收（命令与覆盖率结果）。
- **`docs/issues/<工单号>-<标题>.md` 是本地台账**（首次建单时创建该目录）：本地是源，平台上的 issue 是
  它的镜像。
  - 命名：编号原样放最前、不补零（编号由建单接口返回，本地不预分配、不猜）；其后接标题原文，非法字符
    `\ / : * ? " < > |` 与半角括号换成 `-`，连续 `-` 合并。
  - 结构：标题 → 属性表 → `## 正文` → `## 评论（N）`，评论按时间追加、不删旧条。

五步，多轮调整重复 3→4→5：

| 步 | 做什么 | 落点 |
| --- | --- | --- |
| 1 | 建本地台账：正文四段起草 | `docs/issues/draft-<slug>.md` |
| 2 | 建 issue：拿返回值把草稿改名为 `<工单号>-<标题>.md`，属性表与索引补全 | 平台 + 台账 |
| 3 | 实现 | 代码 |
| 4 | 补台账：改正文、追加评论 —— 与代码同一个提交 | 台账 + 代码 |
| 5 | 同步平台：`edit --body-file`、`comment --body` | 平台 |

- **台账与代码同批提交**：评论、状态行与落地记录只能作为对应代码提交的一部分 —— 先写台账、再提交
  代码，提交即认可台账内容；禁止「代码一个提交、之后单独补评论 / 台账」的独立提交。平台侧
  `comment` / `edit` / 关单不产生提交，不受此限。

**台账是源**：改口径先改台账再同步。**不从平台导入**：导出会整份覆盖台账，只在补回从未手改的历史单时用。

## 8. 编码与提交

- 源码 UTF-8 无 BOM、LF；`.bat` / `.cmd` 例外（GBK + CRLF，禁 BOM）。
- 提交信息中文，主题 `type[language]:summary`（`language` 取 `python` / `cpp` / `zig` / `go` / `rust` / `multi`），
  正文 `- ` 分条，**首条写工单号**。
- 不得含版本号、tag、发布信息，不得带 `Co-authored-by` 或 AI 署名。
- Windows 下中文提交信息写 `.git/commit-msg.tmp` 后 `git commit -F`。

## 9. 版本与发布

- Rust / Python 的版本号在清单文件里（`Cargo.toml` / `pyproject.toml`），C++ 走 conan 的 `git describe`；
  统一由发版流程写入，不手工改。
- `CHANGELOG.md` 由 auto-changelog 生成，不手工编辑。
