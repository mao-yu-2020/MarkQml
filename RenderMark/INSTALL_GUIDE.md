# RenderMark 安装与外部集成说明

本文对应当前 `RenderMark/CMakeLists.txt` 和 `cmake/RenderMarkConfig.cmake.in`，说明构建树、安装树、公开头文件与 QML 模块之间的关系。仓库级构建选项和完整 API 见根目录 `README.md`。

## 1. 从构建树到安装树

`RenderMark` 是一个共享库，同时承载 URI 为 `RenderMark` 的 QML 模块。`qt_add_qml_module()` 生成插件、资源、`qmldir` 和 `.qmltypes`；安装规则再把这些产物与 C++ 头文件、依赖运行库和 CMake 包配置放到标准位置。

下面展示一次安装后各文件的归属：

```text
源码与构建产物
├─ src/ 下公开头文件 ───────────▶ include/RenderMark/*.h（扁平）
├─ RenderMark 共享库 ───────────▶ bin/ 或 lib/
├─ RenderMarkplugin ────────────▶ lib/qml/RenderMark/
├─ qml/ 下原始 .qml ────────────▶ lib/qml/RenderMark/qml/...
├─ qmldir / .qmltypes ──────────▶ lib/qml/RenderMark/
├─ cmark 与 JKQT 运行库 ────────▶ bin/ 或 lib/
└─ RenderMarkConfig*.cmake ─────▶ lib/cmake/RenderMark/
```

安装目录中的 QML 原始文件保留 `qml/` 前缀，是因为生成的 `qmldir` 也记录同样的相对路径。例如：

```text
qmldir 条目
  MarkNodeHeading 1.0 qml/nodes/MarkNodeHeading.qml
                              │
                              ▼
安装位置
  <prefix>/lib/qml/RenderMark/qml/nodes/MarkNodeHeading.qml
```

这两条路径必须同时移动，不能一边把原始 QML 扁平复制到模块根目录、一边保留子目录形式的 `qmldir`。`nodeSources` 的相对路径则由 `Loader.setSource()` 相对于 `MarkNodeComponent.qml` 解析，当前内置值使用 `nodes/...` 和 `views/...`。

## 2. 构建阶段的模块定义

模块仍只通过一次 `qt_add_qml_module()` 创建：

- `URI RenderMark` 与 `VERSION 1.0` 不变，物理目录分组不改变消费者的 `import RenderMark`。
- `RENDERMARK_QML_FILES` 保存 `qml/` 相对路径，`SOURCES` 使用 `src/` 下的新路径。
- `QTP0004` 设置为 `NEW`，Qt 6.8 会为包含 QML 的子目录生成辅助 `qmldir`，满足构建期类型解析与缓存编译要求。
- 所有 `.qml` 仍由 `qt_add_qml_module()` 管理，不手写 `.qrc` 或修改生成的 `qmldir`。

新增 QML 文件时，把它放入合适的 `qml/` 子目录并加入 `RENDERMARK_QML_FILES`。如果它是需要被外部 `import RenderMark` 直接使用的公开类型，确认生成的 `qmldir` 包含对应条目，并检查组件内部引用的资源相对路径。

## 3. C++ 头文件与 include 契约

源文件内部按职责分布在六个目录：

| 源码目录 | 主要归属 |
|---|---|
| `src/document` | 文档来源与资源基准 |
| `src/parser` | cmark 会话、解析入口和 AST 构建 |
| `src/model` | 节点模型、树、投影和渲染模型 |
| `src/math` | 公式预处理、排版和绘制 |
| `src/inline` | 行内富文本渲染 |
| `src/support` | URL 解析、HTML 安全策略和 QML 包装 |

编译树内通过 `target_include_directories()` 暴露上述目录及生成 `rendermark_export.h` 的二进制目录，因此源码可继续使用 `#include "Mark.h"` 这类 basename 形式。

安装时，`RENDERMARK_HEADERS` 中列出的公开头文件全部安装到 `include/RenderMark/` 的同一层级，不保留 `src/` 子目录；`rendermark_export.h` 也安装到这里。这样外部代码原有的 `#include <Mark.h>`、`#include <MarkTree.h>` 等写法保持有效。

注意：

- `RENDERMARK_SOURCES` 中的私有头（如 `CmarkSession.h`）只参与目标编译，不随公开头文件安装。
- 新增公开头文件要同时加入 `RENDERMARK_HEADERS`，并检查其内部引用的其他公开头也能在安装目录中找到。
- 公开头文件按当前设计保持扁平安装，不建议改成保留 `src/` 子目录的安装方式。

## 4. 安装规则与依赖闭包

| 安装内容 | 默认目标位置 | 说明 |
|---|---|---|
| `RenderMark` 主库 | `lib` / `bin` | 静态/导入库与动态运行库按平台区分 |
| `RenderMarkplugin` | `lib/qml/RenderMark` | QML 模块插件 |
| 公开头与导出宏头 | `include/RenderMark` | 扁平布局 |
| 原始 QML | `lib/qml/RenderMark/qml/...` | 保留源码 `qml/` 子树 |
| 模块 qmldir 与类型描述文件 | `lib/qml/RenderMark` | 模块元数据 |
| CMake 包配置与版本文件 | `lib/cmake/RenderMark` | 供 `find_package(RenderMark)` 使用 |

依赖安装按平台处理：

- **Windows**：安装 cmark 导入库与 DLL；启用数学排版时，同时安装 `JKQTCommon6`、`JKQTMath6` 和 `JKQTMathText6` 的运行库。`JKQTMath6` 也是运行时闭包的一部分。
- **GNU/Linux**：根据实际 `libcmark-gfm` 目标位置复制共享库、符号链接或静态归档；公开头不暴露 cmark 类型，因此不安装 cmark 头文件。
- **Android**：cmark 与 JKQT 使用静态链接产物并入应用原生库；安装规则按 ABI 设置包配置中的库名后缀和插件名。

`RenderMarkConfig.cmake.in` 使用 `find_dependency` 声明 Qt6 Quick/Network 与可选数学依赖，并创建 cmark、`RenderMarkplugin` 和 `RenderMark::RenderMark` 导入目标。外部项目通常只需链接 `RenderMark::RenderMark`，其 `INTERFACE_LINK_LIBRARIES` 会带出必要的公开依赖。

同时导出变量：

```cmake
RenderMark_QML_IMPORT_PATH  # <prefix>/lib/qml
```

## 5. 执行安装

完成正常项目配置与构建后，对顶层构建目录执行安装即可；不需要手动进入 `RenderMark` 子构建目录：

```bash
cmake --install <构建目录> --prefix <安装前缀> --config RelWithDebInfo
```

`<构建目录>` 必须是包含本项目 `cmake_install.cmake` 且已完成配置的目录。多配置生成器通过 `--config` 选择与构建产物一致的配置。Windows 下不要混用 MSVC `Debug`（`/MDd`）与 `Release`/`RelWithDebInfo`（`/MD`）运行库。

## 6. 外部项目消费

外部 CMake 项目最小配置如下：

```cmake
cmake_minimum_required(VERSION 3.16)
project(MyConsumer LANGUAGES CXX)

find_package(RenderMark CONFIG REQUIRED)
find_package(Qt6 6.8 REQUIRED COMPONENTS Quick)
qt_standard_project_setup(REQUIRES 6.8)

qt_add_executable(MyConsumer main.cpp)
qt_add_qml_module(MyConsumer
    URI MyConsumer
    QML_FILES Main.qml
)
target_link_libraries(MyConsumer PRIVATE RenderMark::RenderMark)
```

配置时让 `CMAKE_PREFIX_PATH` 包含安装前缀、Qt 前缀以及数学依赖配置所在的包路径。`Main.qml` 中直接使用：

```qml
import QtQuick
import RenderMark

RenderMark {
    anchors.fill: parent
    markdown: "# Hello"
}
```

如果 QML 直接从文件系统导入模块，可在创建引擎后调用 `engine.addImportPath(RenderMark_QML_IMPORT_PATH)`，或在环境变量 `QML2_IMPORT_PATH` 中指向同一 `lib/qml` 目录。Android 通常由 `androiddeployqt` 处理 QML 模块打包。

Windows 运行外部程序时，将 `<prefix>/bin` 加入进程 `PATH`，使 `RenderMark.dll`、cmark DLL 和 JKQT DLL 能被加载器找到。

## 7. 自动化验收

仓库的 `RenderMarkInstallConsumerTests` 就是当前安装契约的端到端测试。它依次执行：

```text
安装临时前缀 ─▶ 独立配置与编译
                   │
                   ▼
             运行程序并验证 QML
```

因此交付前运行项目 CTest 可同时覆盖安装规则和外部包配置。若要单独运行该脚本，可使用 `tests/run_consumer_smoke.py` 的参数约定；正常本地验收优先通过 CTest，避免手工拼错的编译器、SDK 与 Qt 路径参数。
