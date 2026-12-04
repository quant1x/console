# AGENTS.md — 智能体入口

本文件是 AI 编码助手在本仓库工作时的入口；规范全集在 [CONTRIBUTING.md](CONTRIBUTING.md)。

## 1. 开工前必读

| 顺序 | 文件 | 作用 |
| --- | --- | --- |
| 1 | 本文件 | 硬约束与常用命令 |
| 2 | [CONTRIBUTING.md](CONTRIBUTING.md) | 语言角色、布局、命名、文档、测试、工单、提交 |
| 3 | [README.md](README.md) | 各语言的构建 / 测试命令与覆盖要求 |

## 2. 硬约束

| # | 规则 | 细则 |
| --- | --- | --- |
| 1 | **Python 是 spec**，Rust 侧 `pub use console::*` 只做薄封装，Go / C++ / Zig 是移植 | §1 |
| 2 | **源码集中在 `console/` 子目录**，同一功能同基名（`ansi.go` / `ansi.py` / `ansi.cpp` / `ansi.h` / `ansi.zig`） | §3 |
| 3 | **契约有模块文档**：`console/color.md`、`console/width.md` 是颜色与列宽的唯一口径，改语义同批改它 | §6 |
| 4 | **覆盖率不降**：Python `fail_under=100`；Go 语句覆盖、C++ 行/分支/函数、Zig 行覆盖均按 CI 门槛 | §4 |
| 5 | **注释只说实现**；变更叙事写进提交信息 | §5 |
| 6 | **先建单再动手**，工单台账在 `docs/issues/`，本地是源、平台是镜像 | §7 |
| 7 | 源码 UTF-8 无 BOM、LF；`.githooks/` 已提供 `pre-commit` / `commit-msg`，首次 clone 后 `git config core.hooksPath .githooks` | §8 |

## 3. 常用命令

| 语言 | 测试 |
| --- | --- |
| Python（spec） | `python -m pytest console -q` |
| Rust | `cargo test --all-targets`，另有 `cargo fmt --check`、`cargo clippy --all-targets -- -D warnings` |
| Go | `go vet ./...`、`go test ./console -coverprofile=cover.out`（`CGO_ENABLED=0`），`gofmt -l console` 须为空 |
| C++ | `cmake -S . -B build-cpp -DCMAKE_BUILD_TYPE=Debug` → `cmake --build build-cpp --config Debug` → `ctest --test-dir build-cpp -C Debug --output-on-failure` |
| Zig | `zig build test` |

完整命令与覆盖率脚本（`scripts/cpp_coverage.py`、`scripts/zig_coverage.sh`）见 CI 配置与 README。

## 4. 交付前自检

1. **跨语言同步**：同一能力在各语言同名文件里都已实现，行为与 Python spec 一致。
2. **测试**：受影响语言的用例已补；覆盖率门槛未降。
3. **文档**：`console/color.md`、`console/width.md`、`README.md` 与实际一致；新文件在本文件 §3 表格里可见。
4. **台账**：对应 Issue 的台账文件已补落地说明、同步评论并关单。
5. **编码**：无 BOM、LF；提交信息中文、主题 `type[language]:summary`、正文首条写工单号。
