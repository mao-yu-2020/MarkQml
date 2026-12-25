# RenderMark 测试说明

本目录包含七套 Qt Quick Test 回归测试、一套独立安装消费测试，以及供手动验收使用的 Markdown 夹具。回归测试直接加载 `RenderMark` QML 模块，不依赖 WebEngine。

## 测试内容

| 测试文件 | 覆盖范围 |
|---|---|
| `tst_render_mark.qml` | 行内布局、表格、任务列表、代码块、文档加载、HTML 策略、链接安全和动态/全量模式切换 |
| `tst_render_inline.qml` | 本地与 data URI 行内图片、远程资源控制、行内公式、脚注引用、`inlineHooks`、回调和链接安全 |
| `tst_render_blocks.qml` | HTML 块、列表编号与分隔符、嵌套符号、有序任务列表、表格单元格、Mermaid 渲染与回退、脚注定义和样式边距 |
| `tst_render_cjk.qml` | CJK 友好 cmark-gfm fork 的粗体、斜体、删除线及非回归样例 |
| `tst_render_math.qml` | 行内/块级公式、宏定义与覆盖语义、MathJax 结构、MathML、内容宽度左对齐与显式居中、输入边界和代码/链接保护 |
| `tst_render_model.qml` | 解析选项、脚注、行内公式节点、渲染模型投影、透明容器展开、源树只读与模型切换/销毁 |
| `tst_render_block_view.qml` | 动态块视图惰性创建、滚动、内容宽度跟踪、模型重置和 CJK 横向查看 |

`tests/fixtures/feature-tour.md` 是 22 节人工全功能验收样例，包含基础语法、扩展渲染、宿主交互、异常输入与布局切换。它不是 `qmltestrunner` 的自动化断言文件。

## CTest 注册方式

默认 `MARKQML_ENABLE_TESTS=ON`，并且 CMake 能找到 `qmltestrunner` 时：

- `RenderMarkQmlTests`：使用 `QT_QPA_PLATFORM=offscreen` 对 `tests/` 目录运行全部 QML 测试，工作目录设为源码根目录。
- `RenderMarkInstallConsumerTests`：仅在非 Android 平台且同时找到 Python 3 时注册。它调用 `tests/run_consumer_smoke.py`，在干净的临时目录中执行安装、外部 `find_package(RenderMark)`、编译链接和程序启动。

因此桌面完整配置下 `ctest` 通常显示 **2 个测试目标**，而不是按 QML 文件数量拆成七条 CTest 记录。Android 构建只注册其平台可用的测试项。

## 运行方法

优先使用构建系统已生成好的环境运行 CTest：

```bash
ctest --test-dir <构建目录> --output-on-failure
```

只查看测试列表：

```bash
ctest --test-dir <构建目录> -N
```

手动运行单套 QML 测试时，需要同时提供 QML 模块导入路径和动态库加载路径：

```bash
QT_QPA_PLATFORM=offscreen \
QML2_IMPORT_PATH="$PWD/<构建目录>" \
PATH="$PWD/<构建目录>:$PWD/<构建目录>/RenderMark:$PATH" \
LD_LIBRARY_PATH="$PWD/<构建目录>:$PWD/<构建目录>/RenderMark:${LD_LIBRARY_PATH:-}" \
qmltestrunner -input tests/tst_render_inline.qml \
  -import "$PWD/<构建目录>"
```

Linux 下若同时设置 `PATH` 与 `LD_LIBRARY_PATH`，两者都保留即可；macOS 改用 `DYLD_LIBRARY_PATH`。Windows 在 Git Bash 中注意将 `PATH` 按当前平台要求传给子进程，或使用 CTest 避免手工处理路径分隔符。

## 依赖与构建配置

- `tst_render_math.qml` 要求配置时启用数学依赖（默认 `MARKQML_ENABLE_MATH=ON`），运行时能加载 `JKQTCommon6`、`JKQTMath6`、`JKQTMathText6`。该套件当前验证 JKQTMathText 排版结果；关闭 `MARKQML_ENABLE_MATH` 的构建应跳过这套断言，而不是把纯文本回退结果当成排版成功。
- 当前自动化套件未单独覆盖关闭数学依赖时的纯文本回退断言；需要验收该构建配置时，按 `feature-tour.md` 第 12、13 节做人工检查。
- Windows 构建会把 cmark 与所需 JKQT 运行库部署到输出目录。若手动运行 `qmltestrunner` 报 DLL 缺失，先检查库搜索路径，再检查是否混用了 Debug 与 Release 运行库。
- GNU/Linux 无 vcpkg 时可通过系统开发包或 `CMARK_GFM_ROOT` 配置；完整构建步骤见根目录 `README.md`。

所有 QML 测试均设计为无窗口环境可运行；遇到平台插件问题时优先保留 CTest 自动注入的 `QT_QPA_PLATFORM=offscreen` 与库路径设置。
