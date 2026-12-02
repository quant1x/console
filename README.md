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

## 安装

```sh
pip install -e .
```

零第三方依赖，`requires-python >= 3.10`。

## 快速开始

```python
from console import Style, detect_color_mode, measure_text_width, truncate

line = "名称  涨幅"
print(f"{line}  可见宽度={measure_text_width(line)}")

mode = detect_color_mode()  # 依 tty、NO_COLOR、TERM 判定
accent = Style("green.bold")
print(accent.render("+3.21%", mode), truncate("很长的一段中文标题", 10))
```

## 目录

```
console/
  width.py      字符宽度、ANSI 分段、测宽、切片、补白、截断
  width.md      宽度契约
  color.py      色深与着色开关探测、样式说明符
  color.md      颜色契约
```
