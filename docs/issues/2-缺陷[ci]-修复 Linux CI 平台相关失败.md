# #2 缺陷[ci]:修复 Linux CI 平台相关失败

| 属性 | 值 |
| --- | --- |
| 状态 | done |
| 标签 | type/bug / status/done |
| 指派 | — |
| 截止 | — |
| 里程碑 | — |
| 创建 | 2026-12-04T23:06:07+01:00 |
| 关闭 | 2026-12-04T23:06:07+01:00 |
| 链接 | https://codeberg.org/quant1x/console/issues/2 |

## 正文

## 背景
发布 0.1.1 后 CI 三个 job 失败：go 的 TestEmojiString 只设 Windows 专属 WT_SESSION，Linux 上断言失败；cpp-coverage 与 zig-coverage 的 emoji/终端平台分支在 Linux 未覆盖，覆盖率不达标。

## 需求
让 emoji/终端能力测试按平台覆盖对应环境变量（Windows WT_SESSION、Linux LANG），恢复 CI 全绿。

## 不在本次范围
不改动任何库源码语义，不新增功能，不调整覆盖率门槛。

## 验收
- Go：gofmt 空、go vet 干净、go test ./console 100.0% 语句覆盖
- C++：Linux(clang) 覆盖率 100%（7 个源文件）、Windows(MSVC) 测试通过
- Zig：Linux(gdb) ZIG_LINES 930/930、zig build test 通过
- Python：pytest 91 通过、覆盖率 100%、ruff 干净

## 评论（1）

### 1. 2026-12-04T23:06:27+01:00 · wangfeng

落地提交：ae09e4c fix[multi]：修复 Linux CI 平台相关失败

验证：
- Go：gofmt 空、go vet 干净、go test ./console 100.0% 语句覆盖
- C++：Linux(clang) 覆盖率 100%（7 个源文件）、Windows(MSVC) 测试通过
- Zig：Linux(gdb) ZIG_LINES 930/930、zig build test 通过
- Python：pytest 91 通过、覆盖率 100%、ruff 干净
