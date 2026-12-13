# Changelog
All notable changes to this project will be documented in this file.

## [Unreleased]

## [0.1.6] - 2026-12-13
### Changed
- chore[go]: 更新go版本到1.27.5，更新依赖库版本
- release version 0.1.6

## [0.1.5] - 2026-12-13
### Changed
- docs[multi]:台账与代码必须同批提交
  - 工单：无（规范文本澄清，未建单）
  - §7 五步表第 4 步：补台账改为与代码同一个提交，落点扩为「台账 + 代码」
  - 新增约束条：评论、状态行与落地记录只能作为对应代码提交的一部分，先写台账再提交代码；禁止代码提交后再单独补台账 / 评论；平台侧 comment / edit / 关单不产生提交，不受此限
- release version 0.1.5

## [0.1.4] - 2026-12-05
### Changed
- chore[python]：元数据标记 Python 包不发布
  - [project] classifiers 首位加 Private :: Do Not Upload，标记本仓 Python 包不发布到 PyPI
- release version 0.1.4

## [0.1.3] - 2026-12-05
### Changed
- fix[rust]：crate 发布包纳入对拍工具
  - Cargo.toml 的 include 白名单补入 examples/gen_parity.rs、tests/parity.rs 与 tests/parity_cases_console_rs.tsv
  - 消除 cargo package 的 ignoring example / ignoring test 告警；打包产物仅薄封装与对拍工具，不含其它语言源码
- release version 0.1.3

## [0.1.2] - 2026-12-05
### Changed
- docs[multi]:补齐 AGENTS.md 与 CONTRIBUTING.md
  - 工单：1
  - 新增 CONTRIBUTING.md：语言角色（Python 为 spec，Rust 薄封装，Go / C++ / Zig 移植）、版本基线、console/ 目录同基名布局、测试与覆盖率门槛、代码规范 5.1～5.8（§5.8 为文件编码与行尾约定，.githooks 引用的就是它）、文档规范、工单与台账五步、编码与提交、版本与发布
  - 新增 AGENTS.md：开工前必读顺序、硬约束表、各语言测试命令、交付前自检
  - 工单一节按本地台账口径写：docs/issues/<工单号>-<标题>.md 为源、编号由建单返回、起草用 draft-<slug>.md、不从平台导入
- fix[python]：FakeStream 继承 io.StringIO 消除类型告警
  - FakeStream 改为继承 io.StringIO，满足 Term.__init__ 与 read_write_pair 对 IO[str] 的入参要求
  - write 返回 len(text) 对齐 IO[str].write 契约，isatty 的实例替换行为保持不变
- fix[multi]：修复 Linux CI 平台相关失败
  - go：TestEmojiString 按平台设置 LANG / WT_SESSION，darwin 恒真只测 emoji 分支，避免依赖 Windows 专属 WT_SESSION
  - cpp：test_emoji 与 test_term 补齐 Linux 的 LANG 分支（emoji.cpp 未覆盖的 4 分支、term.cpp 的 1 分支），断言收紧为精确值
  - zig：新增 env 驱动用例，设置 TERM 后驱动 isDumb 与 colorsEnabled，覆盖 style.zig 与 term.zig 的 getEnv 成功分支
- docs[multi]：建工单 #2 台账与索引
  - 工单：2
  - 新增 docs/issues/2-缺陷[ci]-修复 Linux CI 平台相关失败.md（本地台账：正文四段 + 属性表 + 评论）
  - 新增 docs/issues/README.md（工单索引）
- release version 0.1.2

## [0.1.1] - 2026-12-04
### Changed
- fix[multi]：修复 Linux CI 平台相关失败
  - 颜色能力测试在非 Windows 上显式设 TERM=xterm，避免 is_dumb 平台默认值导致断言失败（python/c++/go）
  - go 作业禁用 cgo（CGO_ENABLED=0），避免 console/ 混放的 .cpp 被误当 cgo 源
  - go.mod 升级到 1.27.4，golang.org/x/term 移为直接依赖
  - zig 行覆盖脚本对无法下断点的行不再计入覆盖分母，规避 gdb 版本差异的假未覆盖
- release version 0.1.1

## [0.1.0] - 2026-12-03
### Changed
- chore[repo]：统一编码、行尾与忽略约定
  .editorconfig 统一 UTF-8 无 BOM 与 LF 行尾；.gitattributes 按语言钉住
  行尾换行；.gitignore 覆盖构建产物、编辑器本地配置与 temp/。
- chore[cpp]：加入 .clang-format / .clang-tidy / .clangd
  格式化规则、静态检查项与 clangd 的编译数据库指向一并入库，供编辑器与
  命令行共用。
- chore[rust]：锁定 Rust 工具链到 1.100.1
  rustup 按 rust-toolchain.toml 自动安装 rustfmt、clippy 与同版本
  rust-analyzer，保证开发、CI 与生产构建一致。
- chore[git]：加入提交信息编码与 BOM 校验钩子
  commit-msg 拦截非 UTF-8、GBK 乱码与禁止的署名尾注；pre-commit 拦截本次
  新增行混入的 BOM。
- chore[repo]：建立 Python 包骨架与 MIT 许可
  发行名 quant1x-console、包名 console，版本交给 setuptools_scm；README 说明本仓
  只收敛终端颜色与字符宽度，表格、进度条留在各自项目。
- feat[python]：终端字符宽度与 ANSI 安全切片截断
  宽度以终端列为单位：ASCII 1 列、东亚宽/全角 2 列、组合与控制字符 0 列，
  Ambiguous 字符由进程级 CJK 开关决定。ANSI 分段沿用 mpb 的状态机，测宽跳过
  转义；新增 truncate 在截断后补复位序列，避免颜色外溢。
- feat[python]：终端颜色能力探测与样式渲染
  按 --color 取值、tty、NO_COLOR/CLICOLOR/FORCE_COLOR/TERM/COLORTERM 判定色深；
  样式说明符沿用 mpb 的点分语法，RGB 与 256 色在低色深下归到最近的可表示颜色，
  NONE 时原样返回。
- feat[rust]：终端字符宽度与 ANSI 安全切片截断
  按 Python spec 对齐：宽度表用 unicode-width 0.2，Ambiguous 字符由进程级开关切换，
  ANSI 分段沿用同一状态机；补 truncate / truncate_with，截断后自动补复位序列。
- feat[rust]：终端颜色能力探测与样式渲染
  ColorChoice / ColorMode 与 Python 同名同义，环境变量判定顺序一致；样式说明符沿用
  同一套点分语法，RGB 与 256 色按目标色深降级，输出与 Python 逐字对齐。
- refactor[rust]：crate 入口移到仓库根，模块入口改用 console/mod.rs
  根 lib.rs 只声明 console 模块并重导出公共项；console/mod.rs 聚合 width 与 color，
  Cargo.toml 的 lib path 同步指向 lib.rs。对外路径 console::width / console::color
  与 crate 根重导出保持不变。
- fix[git]：钩子脚本的 SPDX 标识改为 MIT
  commit_msg_check.py 与 text_check.py 沿用了他仓的 AGPL 头，与本仓 MIT 协议不符。
- test[python]：补齐边界用例并接入分支覆盖率门槛
  覆盖 ANSI 状态机的每条迁移、色深降级各分支、样式说明符的非法片段与版本回退；
  coverage 配置改为分支统计、排除用例与生成的 _version.py，报告门槛设为 100%。
- test[rust]：补齐边界用例，行与区域覆盖率达到 100%
  补状态机全迁移表、调色板各分支、样式属性与颜色名的全部匹配项、非法说明符与
  Debug/spec 入口；llvm-cov 统计口径下行、区域、函数均为 100%。
- test[multi]：加入 Python/Rust 共享语料对拍
  tests/parity_cases.tsv 由 Python spec 生成，覆盖测宽、截断、补白与样式渲染；
  Python 与 Rust 两侧读同一份语料校验输出逐字一致，README 补测试与覆盖率命令。
- chore[repo]：补充 tsv 行尾规则与对拍语料生成脚本
  .gitattributes 为 *.tsv 钉住 LF；tests/gen_parity_cases.py 从 Python spec 生成对拍
  语料，重跑即可刷新 parity_cases.tsv。
- feat[go]：终端字符宽度与颜色能力
  宽度用 go-runewidth 的窄/CJK 两套 Condition，ANSI 分段、切片、补白与截断按
  Python spec 对齐；颜色探测、样式说明符与色深降级同口径。单测含共享语料对拍，
  语句覆盖率 100%。
- feat[cpp]：终端宽度与颜色实现（CMake + Conan 2）
  静态库目标 console / 别名 quant1x::console；宽度表取自 unicode-width 0.2.2，
  ANSI 状态机与色深降级按 spec 对齐。Conan 2 配方含包验收 test_package，CMake
  侧带 CTest 用例与共享语料对拍。
- feat[zig]：终端字符宽度与颜色能力
  宽度表与 Rust 共用 unicode-width 0.2.2 区间表；ANSI 状态机、切片、补白、截断
  与颜色渲染按 Python spec 对齐，测试读同一份对拍语料。
- docs[multi]：补充 Go/C++/Zig 入口与对拍说明
  README 增补三语言入口、测试命令与目录结构；width.md / color.md 给出 Go、C++、
  Zig 的 API 对应，并注明各自的宽度表来源。
- test[cpp]：补齐边界用例，行覆盖率达到 100%
  补 ANSI 状态机全迁移、灰度与 256 色降级、非法 UTF-8、终端探测与入口分支；
  CMake 增 CONSOLE_COVERAGE 选项。clang 源码插桩下库代码行/函数覆盖 100%。
- test[zig]：补齐分支与分配失败用例，行覆盖率达到 100%
  补 ANSI 状态机、非法 UTF-8、256 色灰度与颜色探测用例；用
  checkAllAllocationFailures 覆盖 errdefer 路径并修正 params 的泄漏点。新增
  gdb 断点统计脚本，库代码行覆盖 424/424。
- docs[multi]：补充覆盖率命令与五语言对拍说明
  README 写明 Go/C++/Zig 的覆盖率复跑方式，并说明 Zig 0.17.1 无内建插桩、由
  scripts/zig_coverage.sh 以 gdb 断点统计；对拍语料明确为五语言共用。
- test[cpp]：补齐分支覆盖，行/分支/函数均达 100%
  按 ANSI 状态机各状态与终结符、十六进制解析失败、灰度/256 色与颜色探测的短路
  条件逐条补输入；去掉宽度表的冗余边界判断与补白里不可达的负值钳位。
- feat[cpp]：新增流式着色门面
  console/stream.h 提供 colorize / nocolorize / is_colorized、style(os, spec)、
  RGB/256 色模板与 8 色前景/背景命名入口；每个流用 xalloc 保存覆盖状态，色深
  复用 detect_color_mode，渲染底层走 Style::codes。Conan 源清单与 test_package
  同步覆盖该头。
- docs[cpp]：补充流式着色用法
  README 增加 stream 门面示例；color.md 补流式入口表，说明其色深与环境探测
  与字符串接口一致。
- fix[cpp]：.clangd 指向 build 编译数据库并固定 C++20
- feat[rust]：补充 Style 链式构建与 Color/Attribute 枚举
  对齐 console-rs/console 的 builder 用法：新增 builder()/from_dotted_str、fg/bg、
  8 色/256/RGB、bright/on_bright 与 9 个属性方法，并导出 Color/Attribute。仍保留
  Style::new(spec) 与显式 ColorMode，不引入全局颜色开关。lib 行/区域/函数覆盖 100%。
- docs[rust]：补充链式构建示例与入口说明
  README 的 Rust 示例改用 Style::builder；color.md 注明 builder、Color/Attribute
  与 from_dotted_str 的对应关系。
- refactor[rust]：改为 console-rs 0.16.6 薄封装
  Cargo 依赖 console 并改名为 console_rs，lib.rs 只做 pub use；删除自研
  color.rs/width.rs/mod.rs。对拍改用 examples/gen_parity.rs 以 console-rs 生成
  tests/parity_cases_console_rs.tsv。
- refactor[python]：按 console-rs 重排工具层
  新增 ansi.py / style.py / emoji.py，width.py 改为 measure_text_width /
  truncate_str / pad_str*；删除 ColorMode、detect_color_mode、色深降级与旧
  Style.render。对拍改读 console-rs 基准语料，行与分支覆盖 100%。
- docs[multi]：更新 Phase 1a 状态与工具层契约
  README 改为 console-rs 四语言移植的定位，区分已对齐的 Python/Rust 与待迁移的
  C++/Go/Zig；color.md/width.md 重写为 console-rs 工具层契约。
- test[python]：宽度用例对齐 console-rs 契约
- refactor[go]：按 console-rs 重写工具层
  新增 ansi/style/emoji，width 改为 MeasureTextWidth / TruncateStr / PadStr*；
  删除旧 Width/CJK 开关、ColorMode 与色深降级。对拍切到 console-rs 基准语料，
  go test 语句覆盖 100%。
- docs[go]：标记 Go 已对齐 console-rs 工具层
  README 与 color.md/width.md 同步状态：Go 完成，C++/Zig 待迁移。
- chore[repo]：公开仓库地址统一为 github.com/quant1x/console
- docs：移除 README 中的仓库地址行
- refactor[cpp]：按 console-rs 重写工具层
- test[cpp]：补齐覆盖，行/分支/函数 100%
- refactor[zig]：按 console-rs 重写工具层
- chore[multi]：移除旧版对拍语料
- feat[python]：新增 Term 终端抽象
- feat[go]：新增 Term 终端抽象
- feat[cpp]：新增 Term 终端抽象
- test[cpp]：Term 覆盖率达到 100%
- feat[zig]：新增 Term 终端抽象
- feat[python]：新增 Key 与基础输入
- feat[go]：新增 Key 与基础输入
- feat[cpp]：新增 Key 与基础输入
- feat[zig]：新增 Key 与基础输入
- test[cpp]：Key 输入覆盖率达到 100%
- fix[zig]：接入 Windows 控制台 tty 与尺寸探测
- feat[python]：解析 ESC 按键序列
- feat[multi]：补齐 ESC 序列解析与行编辑
  - Python / Go / C++ / Zig 的 read_key 统一解析 CSI/SS3 方向键、Home/End、Insert/Del 等序列
  - Term 新增 read_line_initial_text：初始文本不可退格，回车返回新增内容，EOF 返回已输入内容
  - Zig 公开 width.charWidth，供行编辑计算退格宽度
  - 各语言均保持 100% 覆盖率
- feat[multi]：输入按 UTF-8 解码并新增按键对拍
  - C++ / Zig 的 read_char 改为 UTF-8 解码，Key.ch 升级为码点；Go 用 IsPrint 判定可打印，C1 控制符统一视为不可打印
  - 行编辑按码点回显与退格，CJK / emoji 可正常编辑
  - Go / Zig 补齐 WithoutAnsi 包装
  - 新增 tests/parity_keys_python.tsv，四语言共用按键序列对拍语料
  - 各语言维持 100% 覆盖率
- test[cpp]：包验收覆盖 Term 与 Key
  conan create 的 test_package 增加按键解析与 Term 写入断言，验证打包后的 key.h / term.h
  可被使用方正常包含、链接与调用。
- docs：标注 read_secure_line 的覆盖范围
- build[rust]：crate 打包只含薄封装
  include 锚定根目录的 lib.rs / LICENSE / README.md，避免 cargo package 把多语言源码
  一并打进 crate；打包后 7 个文件，已验证可独立编译。
- feat[multi]：补齐 read_secure_line
  - Term 新增无回显读行，非终端返回空串
  - Python 复用 getpass；Go 用 x/term.ReadPassword（函数可注入）；C++ / Zig 关闭 stdin 回显后读取
  - C++ read_write_pair 增加可选 fd，便于把真实终端接入输入路径
  - Zig 平台回显开关独立到 echo.zig，不计入行覆盖（与 C++ CONSOLE_COVERAGE_BUILD 同口径）
  - 各语言维持 100% 覆盖率
- ci：新增五语言流水线
  - Python：ruff 检查/格式 + coverage（fail_under=100）
  - Rust：fmt、clippy -D warnings、全 target 测试
  - Go：gofmt、vet、语句覆盖 100% 校验
  - C++：Ubuntu 与 Windows 双平台构建 + ctest
  - Zig：zig build test；另设 gdb 行覆盖作业，未覆盖即失败
- ci[cpp]：新增覆盖率作业
  - scripts/cpp_coverage.py 合并 profraw、导出 llvm-cov JSON，按库源文件断言行/分支/函数/区域 100%
  - CI 增加 cpp-coverage 作业（clang + llvm），未达标即失败
- fix[python]：wheel 只打包 Python 模块
  include-package-data 关闭后，wheel 从 63 个文件降到 21 个，不再携带 C++ / Go / Zig
  源码与语料；已在干净虚拟环境安装并通过导入与 API 冒烟。
- feat[multi]：StyledObject 补齐链式构建方法
  - 四语言的 StyledObject 委托 fg/bg/attr、8 色、256/真彩、bright、on_* 与 9 个属性
  - 修复 README 示例 style("x").cyan() 在 Python / Go / C++ / Zig 中不可用的问题
  - 测试覆盖全部代理方法；各语言维持 100% 覆盖率
- fix[cpp]：构建目录改用 build-cpp，修复 clangd 缺头文件
  - build/ 被 setuptools 的 wheel 构建占用后，CMake 回落到 Visual Studio 生成器，不再导出
    compile_commands.json，clangd 拿不到 -I 参数，报 'console/emoji.h' file not found
  - CMake 改用 build-cpp 并保持 Ninja 生成器，.clangd 指向该目录的编译数据库
  - 同步 CI 与 scripts/cpp_coverage.py 的路径，.gitignore 忽略 build-cpp/
- fix[multi]：静态检查告警清零
  - .clang-tidy 换成项目实际启用的检查集，去掉已废弃项，关闭返回处强制花括号初始化
  - 按 clang-tidy 修复：补 [[nodiscard]]、去掉 trivially-copyable 的 std::move、修正 const HANDLE、cast 改 auto
  - Term::read_char 改为返回 char32_t，消除 char32_t→char 窄化，非 ASCII 输入不再截断
  - 清理 width.cpp 无用变量与 color.cpp 无用参数，编译器告警清零
  - CI 新增 cpp-static 作业，clang-tidy 告警即失败；顺带修掉 style.py 多余空行
- style[cpp]：按 .clang-format 全量重排
  - 统一 console 源文件、测试与 test_package 的格式（命名空间缩进、指针对齐、include 分组）
  - 生成表 unicode_width_tables.h 加 clang-format off，保持数据原样
  - CI 的 cpp-static 作业增加 clang-format --dry-run --Werror 门禁
  - 重排后构建/ctest、clang-tidy 零告警、覆盖率 100%、conan create 均通过
- fix[cpp]：.clang-format 改成 schema 兼容的枚举写法
  - 布尔风格选项改为字符串枚举：AlignConsecutive* → Consecutive、AlignOperands → Align、
    AllowShortBlocks/IfStatements → Never、BinPackParameters → OnePerLine、ReflowComments → Always、
    SortUsingDeclarations → Lexicographic、SpacesInAngles → Never、SortIncludes → {Enabled: true}
  - AlwaysBreakTemplateDeclarations: Yes 加引号，避免 YAML 1.1 把 Yes 解析成布尔
  - 校验：clang-format 输出哈希前后一致，--dry-run --Werror 0 违规，编辑器 schema 无告警
- style[cmake]：行宽收敛到 80 列
  - 根 CMakeLists 的 option 描述、覆盖率编译选项、测试编译定义与 add_test 命令行折行
  - test_package 的 STATUS 消息拆成两段，CMake 会无分隔拼接
  - 重新配置/构建/ctest 与 conan create 均通过
- fix[conan]：版本取当前分支可达的最新 tag
  - 改用 git describe --tags --abbrev=0，只取从 HEAD 可达的 tag；无 tag 或非 git 返回空串
  - 验证：在不可达提交上打 v9.9.9、当前分支打 v0.0.1-test，结果取 v0.0.1-test
  - 无 tag 时仍回退 0.1.0，conan create 通过
- fix[multi]：非终端读操作对齐 console-rs
  - read_char：非终端报错；终端下循环按键，Char 返回字符、Enter 返回换行
  - read_key：非终端返回 UNKNOWN，不再读取输入流
  - read_line：改走 read_line_initial_text，非终端返回空串
  - 解决后台服务 / 守护进程没有 console 时读操作阻塞的问题
  - 各语言补充非终端、无 reader、跳过非字符键的用例，覆盖率保持 100%
- feat[multi]：补齐 read_key_raw
  - Python / Go / C++ / Zig 的 Term 增加 read_key_raw，非终端同样返回 UNKNOWN
  - 本实现不把 Ctrl-C 转成 SIGINT，因此与 read_key 行为一致，注释与 README 已说明
  - 各语言补用例，覆盖率保持 100%
- release version 0.1.0


[Unreleased]: https://codeberg.org/quant1x/console/compare/v0.1.6...HEAD
[0.1.6]: https://codeberg.org/quant1x/console/compare/v0.1.5...v0.1.6
[0.1.5]: https://codeberg.org/quant1x/console/compare/v0.1.4...v0.1.5
[0.1.4]: https://codeberg.org/quant1x/console/compare/v0.1.3...v0.1.4
[0.1.3]: https://codeberg.org/quant1x/console/compare/v0.1.2...v0.1.3
[0.1.2]: https://codeberg.org/quant1x/console/compare/v0.1.1...v0.1.2
[0.1.1]: https://codeberg.org/quant1x/console/compare/v0.1.0...v0.1.1

[0.1.0]: https://codeberg.org/quant1x/console/releases/tag/v0.1.0
