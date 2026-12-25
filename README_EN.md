# MarkQml

[简体中文](./README.md)

A native **Qt 6 + QML** Markdown renderer: `cmark-gfm` parses the text into a layered node data model, which is then projected into an ordered list of render blocks that QML components render by role; both dynamic and full rendering modes are supported, with no WebEngine involved. The repository ships a reusable `RenderMark` library (`find_package(RenderMark)`) plus a demo application.

![Screenshot](./readme_res/run.png)

## Features

- **Pure QML rendering** — no embedded browser, low memory and startup cost
- **Data model → render model** — `MarkTree` keeps the complete layered structure; `MarkRenderModel` projects it into an ordered block list that views can traverse linearly, decoupling views from the AST shape
- **Dual render views** — dynamic rendering (`MarkBlockView`) lazily creates visible blocks and owns scrolling; full rendering (`MarkBlockRepeater`) creates every block and sizes to content; both share one render model and node dispatch
- **GFM extensions** — tables, strikethrough, task lists, autolinks, and footnotes (enabled by default, numbered in reference order with clickable jumps)
- **Math (optional)** — block `$$...$$` / `\[...\]`, inline `$...$` / `\(...\)`, `math` fenced blocks and MathML `<math>` are typeset by JKQTMathText, with text fallback when disabled or invalid. Block formulas default to content width and left alignment; macros (including optional default arguments), cross-formula macro state and common MathJax structures are supported, while code, link targets and currency are protected
- **Remote images and resource policy** — relative local paths, `file:`, `qrc:`, `data:image/` and HTTP(S) images are supported; identical remote URLs share a request and `allowRemoteImages` can disable network loads
- **Mermaid flowcharts (native)** — `mermaid` fenced `flowchart`/`graph` blocks support `LR`, `RL`, `TD`/`TB`, `BT`, common node shapes, chained edges and edge labels, drawn with native Qt Quick items and Canvas (no WebEngine or external process). Incomplete or unsupported input falls back to its source code block
- **Inline rich-text layer** — C++ `MarkdownInlineRenderer` handles inline nodes, inline images (local / `data:` / remote resources), footnote superscripts and formulas while keeping node callbacks and `inlineHooks`
- **HTML policy** — `htmlPolicy` defaults to the sanitized safe subset (renders raw HTML with CommonMark semantics while stripping scripts, event handlers and dangerous styles), with escaped text and raw rich text available explicitly
- **CJK-friendly parsing (default)** — a cmark-gfm fork with corrected emphasis/strikethrough flanking rules
- **Six themes** — Daylight / Midnight / Glacier / Caramel / Forest / Neon, switched at runtime
- **Component overrides** — replace any node renderer through `nodeSources`
- **Adaptive embedding** — `fitContent` hands scrolling to the outer list
- **Desktop + Android** — one code base, native file picking and static linking on Android

## Quick Start

### Dependencies

| Dependency | Source | Notes |
|---|---|---|
| Qt 6.8+ | local install | Quick module required |
| CMake 3.16+ | local install | |
| vcpkg | local instance (recommended on Windows) | auto-detected, see below; GNU/Linux can use system packages or `CMARK_GFM_ROOT` |
| cmark-gfm | vcpkg manifest feature / system dev package | in-repo CJK fork by default, upstream selectable |
| JKQTMathText | vcpkg manifest feature | in-repo overlay port, built against local / Android Qt |

### Build

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH=C:/Qt/6.8.3/msvc2022_64
cmake --build build
```

In Qt Creator, just open the project and configure a kit. `CMakeLists.txt` includes the vcpkg toolchain itself, so neither the command line nor the IDE needs `CMAKE_TOOLCHAIN_FILE`. Qt Creator's own vcpkg auto-setup is disabled via `QT_CREATOR_SKIP_VCPKG_SETUP`: it copies `ANDROID_NDK_HOME` verbatim into the generated toolchain, and a backslash path makes CMake fail on an invalid escape.

vcpkg instances are probed in order: `C:/Qt/Tools/vcpkg` → `$ENV{VCPKG_ROOT}` → `C:/vcpkg` → in-tree `vcpkg/` and `3rdparty/vcpkg/`. If none is found, system packages are used.

### GNU/Linux (GCC / Clang)

GNU/Linux does not require vcpkg: when no CMake CONFIG package for `cmark-gfm` is available, the build falls back to pkg-config / `find_path + find_library`, or accepts `CMARK_GFM_ROOT` as an install prefix. Installation also bundles the cmark-gfm runtime libraries into `lib/` (or the distro's `lib64/`).

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMARK_GFM_ROOT=/path/to/cmark-gfm-cjk/prefix
cmake --build build
ctest --test-dir build --output-on-failure

# LLVM/Clang is supported as well
CC=clang CXX=clang++ cmake -S . -B build-clang -G Ninja \
  -DCMAKE_BUILD_TYPE=Release -DCMARK_GFM_ROOT=/path/to/cmark-gfm-cjk/prefix
```

Without a CMake CONFIG package, install the system `cmark-gfm` development package (headers + `libcmark-gfm` / `libcmark-gfm-extensions`) or build/install the CJK fork into a prefix.

### Dependency switches

| CMake option | Default | When off |
|---|---|---|
| `MARKQML_USE_CMARK_CJK` | ON | use upstream `cmark-gfm` from the registry |
| `MARKQML_ENABLE_MATH` | ON | formulas fall back to plain text, JKQTMathText not needed |

```bash
cmake -S . -B build -DMARKQML_USE_CMARK_CJK=OFF -DCMAKE_PREFIX_PATH=C:/Qt/6.8.3/msvc2022_64
cmake -S . -B build -DMARKQML_ENABLE_MATH=OFF -DCMAKE_PREFIX_PATH=C:/Qt/6.8.3/msvc2022_64
```

Both options map to vcpkg manifest features (`cmark-cjk` / `cmark` / `math`); reconfigure after changing them, no cache cleanup needed.

### Android

Configure a build with an Android kit in Qt Creator; everything else is the same:

- vcpkg triplet is derived from `ANDROID_ABI`: `arm64-v8a → arm64-android`, `armeabi-v7a → arm-neon-android`, and so on
- `cmark-gfm` and JKQTMathText are static on Android and linked into `libappMarkQml_<abi>.so`, so no extra DLLs to deploy
- "Open file" uses native `ACTION_OPEN_DOCUMENT`, so `content://` documents work

## How the Dependencies Are Wired

Both third-party libraries are pinned as in-repo overlay ports, mounted by `vcpkg-configuration.json`:

```
  vcpkg.json (manifest)
     ├─ feature cmark-cjk ─▶ vcpkg-ports/cmark-gfm-cjk ─▶ CJK fork
     ├─ feature cmark     ─▶ upstream cmark-gfm (registry)
     └─ feature math      ─▶ vcpkg-ports/jkqtplotter
                              └─ built against local / Android Qt
```

### cmark-gfm-cjk: corrected CJK emphasis rules

Upstream cmark-gfm decides emphasis/strikethrough flanking from Western whitespace rules, so `例子例子**"加粗"**例子例子` or `a~~a()~~あ` would not become bold or struck through when CJK text touches punctuation. The fork <https://github.com/LFRon/cmark-gfm-cjk> (0.29.0.gfm.14) fixes those rules.

- The port pins commit + SHA512 and installs under the names `cmark-gfm` / `cmark-gfm-extensions`, so the project does not care which implementation it gets
- `cmark` and `cmark-cjk` are mutually exclusive (same package name); vcpkg swaps them automatically
- The portfile bakes in two compile fixes: the sources are UTF-8 and need `/utf-8` (otherwise C4819 becomes an error under `/WX`); the extensions library needs `libcmark_gfm_EXPORTS` (otherwise it compiles as dllimport and trips C4273)
- Its exported config predates the `find_package` convention, so the portfile adds a config wrapper, include directories and a tools install

### jkqtplotter: built against the local Qt, no qtbase

JKQTPlotter is not in the vcpkg registry, and the port deliberately does not depend on vcpkg's `qtbase` / `qtsvg` — a process can only load one Qt, and this project links the Qt installed on the machine (or the Android Qt):

```
  vcpkg feature:math
          │
          ▼
  vcpkg-ports/jkqtplotter ──find_package(Qt6)──▶ target Qt 6.8.3
          │                                              │
          ▼                                              │ artifacts
  vcpkg_installed/…/JKQTMathText6  ◀─────────────────────┘
          │ POST_BUILD (Windows only)
          ▼
  build dir (JKQT*.dll in place)      Android: static .a linked into .so
```

- The Qt prefix is not hardcoded: `CMakeLists.txt` generates an overlay triplet under the build directory from the kit's `CMAKE_PREFIX_PATH` (named after platform/arch, e.g. `x64-windows`, `arm64-android`), and the port reads `${LOCAL_QT_PREFIX}`. Changing machines or Qt versions only touches the kit; the portfile default is a last resort
- The first Windows build produces both release and debug, roughly doubling time and install size; after a Qt upgrade, delete `vcpkg_installed` in the build directory and reconfigure
- Android triplets link statically and produce a single `.a`, nothing to deploy
- Without a local Qt the project cannot be built; use `-DMARKQML_ENABLE_MATH=OFF` only to skip this dependency

## Installing RenderMark for Other Projects

```bash
cmake --install <configured-and-built-directory> --prefix D:/temp --config RelWithDebInfo
```

See [`RenderMark/INSTALL_GUIDE.md`](RenderMark/INSTALL_GUIDE.md) for the installed tree and `qmldir` layout rules.

```
D:/temp/
├─ bin/     RenderMark.dll, cmark-gfm*.dll, JKQT*.dll
├─ lib/     cmake/RenderMark/, qml/RenderMark/, import library
└─ include/RenderMark/   C++ headers
```

The cmark-gfm and JKQT runtime libraries are installed alongside, so **consumers do not need their own vcpkg manifest**.

**CMake**:

```cmake
list(APPEND CMAKE_PREFIX_PATH "D:/temp")
find_package(Qt6 REQUIRED COMPONENTS Quick)
find_package(RenderMark CONFIG REQUIRED)

# Let Qt Creator's QML Language Server find the module
set(QML_IMPORT_PATH "${RenderMark_QML_IMPORT_PATH}" CACHE STRING "")

qt_add_executable(MyApp main.cpp)
qt_add_qml_module(MyApp URI MyApp QML_FILES Main.qml)

target_link_libraries(MyApp PRIVATE Qt6::Quick RenderMark::RenderMark)
```

**C++** (the import path is only needed when QML is loaded from the filesystem; on Android `androiddeployqt` packages everything into the APK):

```cpp
QQmlApplicationEngine engine;
engine.addImportPath("D:/temp/lib/qml");
engine.loadFromModule("MyApp", "Main");
```

Notes:

- On Windows, add `D:/temp/bin` to `PATH` at runtime
- RenderMark and its dependencies must share one MSVC runtime: do not mix `Release` / `RelWithDebInfo` (`/MD`) with `Debug` (`/MDd`), or the DLL boundary will hit CRT heap errors

## QML API

### Minimal example

```qml
import QtQuick
import RenderMark

RenderMark {
    anchors.fill: parent
    markdown: "# Hello\n\nThis is **bold** and *italic*."
}
```

### Main properties and methods

| Name | Description |
|---|---|
| `markdown` | Markdown string, re-parsed on change |
| `source` | local path, `file://` URL or Android `content://` URI, loaded on change |
| `baseUrl` | base directory for relative images, derived from `source` |
| `tree` | top-level `MarkTree` data model (from `parser.parse()`); each row carries roles and `childModel` |
| `renderModel` | ordered render-block model (`MarkRenderModel`) projected from `tree`; the model views actually consume |
| `transparentTypes` | container types expanded during projection (empty by default, keeping whole top-level blocks), e.g. `["block_quote"]` |
| `parser` | built-in parser: `parse()` / `parseFile()` / `toHtml()`; `parse()` returns the model tree |
| `style` | style object (`QtObject`), theme changes apply live |
| `baseFontSize` / `bgColor` | base font size / background color |
| `footnotes` | parse GFM footnotes (default `true`) |
| `smartPunctuation` / `hardBreaks` / `validateUtf8` | cmark parser options, off by default |
| `preserveSoftBreaks` | render soft line breaks as visible breaks (default `false`, rendered as a space) |
| `wrapContent` | wrap content to the host width (`false` by default; long lines can expand content width and scroll horizontally) |
| `allowRemoteImages` | allow HTTP(S) remote images (default `true`) |
| `htmlPolicy` | `htmlPolicyEscape` (0) / `htmlPolicySafeSubset` (1, default) / `htmlPolicyRaw` (2, trusted documents only) |
| `inlineHooks` | inline node hooks: `{ type: function(node, defaultHtml) => html }` |
| `openLinksExternally` | hand `http`, `https` and `mailto` links to the system browser by default (`true`) |
| `fitContent` | `false` (default) uses the dynamic block view with lazy creation and owned scrolling; `true` uses the full block view sized to content, handing scrolling to the outer container |
| `animate` | per-block fade-in shared by both views; turn off for token streaming |

### Themes

```qml
renderMark.setDaylightTheme()   // default
renderMark.setMidnightTheme()
renderMark.setGlacierTheme()
renderMark.setCaramelTheme()
renderMark.setForestTheme()
renderMark.setNeonTheme()
```

### Replacing node components

`nodeSources` maps node types to renderer files; assign to override:

```qml
Component.onCompleted: {
    renderMark.nodeSources.code_block = "MyCodeBlock.qml"
}
```

A custom file follows the same contract: declare `required property markNodeRow node` and `required property MarkRenderHost renderMark`. `node` is a value-type copy of the model row (the QML mapping of C++ `MarkNodeRow`, fields named after the roles); `renderMark` is the render host `MarkRenderHost`, exposing `style`, `nodeSources`, `baseUrl` and the link-safety policy. Relative paths resolve against the `MarkNodeComponent.qml` directory (built-in mappings use `nodes/...` and `views/...`); use absolute URLs for files outside this module. Overrides only affect nodes created afterwards — reassign `markdown` / `tree` to rebuild what is already on screen. The built-in block-math component exposes `centered`, default `false`; a custom wrapper can set `centered: true`.

Replaceable keys are cmark type strings: `document`, `paragraph`, `heading`, `text`, `link`, `image`, `list`, `item`, `tasklist`, `code_block`, `code`, `block_quote`, `thematic_break`, `table`, `table_header`, `table_row`, `table_cell`, `strong`, `emph`, `strikethrough`, `html_block`, `mermaid_block`, `html_inline`, `footnote_definition`, `footnote_reference`, `softbreak`, `linebreak`, `math_inline`, `math_block`, `unknown`.

### Node callbacks and interaction signals

`RenderMark` (via `MarkRenderHost`) provides block and inline node callbacks again: block callbacks receive the rendered item and inline callbacks receive a `markNodeRow` value, for example `paragraphNodeCallback`, `linkNodeCallback`, `tableCellNodeCallback` and `footnoteDefinitionNodeCallback`. Inline nodes also support `inlineHooks` returning custom HTML fragments.

```qml
RenderMark {
    onLinkActivated: function(node, url) { /* custom handler */ }
    onImageClicked: function(node, url) { }
    onFootnoteActivated: function(index, node) { }
    onTasklistToggled: function(node, checked) { }
}
```

`linkActivated(node, url)`, `imageClicked(node, url)`, `footnoteActivated(index, node)` and `tasklistToggled(node, checked)` are the interaction signals; safe links are still opened externally by default, and `openLinksExternally: false` lets the host take full control.

## Rendering Architecture

The core is a one-way chain: **data model → render model → view**. The parser only builds the complete tree, projection only turns that tree into a block list views can consume linearly, and views only draw those blocks.

```
  Markdown ──▶ Mark::parse / parseFile
     │
     ▼
  MarkTree        data model: full tree, rows carry roles + childModel
     │
     │ MarkRenderProjection (expand transparentTypes)
     ▼
  MarkRenderModel render model: ordered blocks, single node role
     │
     ▼
  RenderMark
     ├─ fitContent=false ─▶ MarkBlockView (ListView)
     │                      lazy blocks, owns scrolling, outputs size
     └─ fitContent=true  ─▶ MarkBlockRepeater (Column+Repeater)
                            all blocks, content-sized, outer scrolling
                               │
                               │ shared by both views
                               ▼
                       MarkNodeComponent (Loader)
                         ├─ inline ─▶ MarkInlineText
                         ├─ block  ─▶ MarkColumnNodeComponent
                         └─ table  ─▶ MarkNodeTable
```

- **Why two model layers (the core design)** — `MarkTree` (`MarkNodeModel`) faithfully keeps the nested Markdown structure, is produced directly by the parser, and exposes semantic queries (`depth`/`flatten`/`findAll`/`findFirst`). `MarkRenderModel` is view-facing only and projects the tree into a block list a view can walk linearly. View components do not need to understand AST nesting or maintain parent pointers; changing view strategy later only changes how the model is consumed, not the data model.
- **Projection rules** — `MarkRenderProjection` walks `MarkNodeModel` in pre-order: by default (`transparentTypes` empty) each top-level block plus its subtree becomes one render block; containers listed in `transparentTypes` (e.g. `block_quote`) do not become blocks themselves and their children are expanded recursively. Projection only reads the data model and never mutates the tree; `childModel` in each block row still belongs to the original model.
- **Render model** — `MarkRenderModel` is a `QAbstractListModel`; rows expose a single `node` role carrying a `markNodeRow` value-type copy, with `count` and `at(row)`. It rebuilds when `tree` is replaced or destroyed or `transparentTypes` changes. It references the data model without taking ownership of its child models.
- **Dynamic view** — with `fitContent: false`, `MarkBlockView` renders: a `ListView` that creates `MarkNodeComponent` only near the visible area and owns both scroll axes; `contentWidth` is the maximum block width so long code blocks or CJK paragraphs can pan horizontally.
- **Full view** — with `fitContent: true`, `MarkBlockRepeater` renders: a `Column` + `Repeater` creates every block at once, sizes to `childrenRect`, and `RenderMark` binds its height to the content height while the outer container scrolls.
- **Mode switching** — both views share the same `MarkRenderModel`, the same `MarkNodeComponent` dispatch and one fade-in animation; toggling `fitContent` only swaps the content loader, without reparsing.
- **Dispatch and in-block recursion** — `MarkNodeComponent` is a `Loader`; it looks up `node.type` in `nodeSources` and calls `setSource(url, { node, renderMark })`, injecting properties at creation. Inside a block, `childModel` keeps recursing through `MarkColumnNodeComponent`; inline nodes are merged into one rich-text run by `MarkInlineText`; tables are flattened into a `GridLayout` so columns stay aligned.
- **Initialization**: components declare `required property`, so properties arrive at creation — no `init()` and no null guards; `node` is a `markNodeRow` value-type copy with no parent chain, and inherited state is computed when the model is built
- **Type boundary**: node components depend only on `MarkRenderHost` (the style / link / node-source contract); `RenderMark` derives from it and owns parsing, mode switching and scrolling. Referencing `RenderMark` from a node component would create a QML file-type cycle with the dispatcher it instantiates, and the module would fail to load
- **Styling**: `style` is a `QtObject`, so property changes notify every binding and theme switches avoid rebuilding components

## Project Structure

```
MarkQml/
├─ CMakeLists.txt            root config (vcpkg, switches, triplets, tests)
├─ Doxyfile                  Doxygen configuration
├─ vcpkg.json / vcpkg-configuration.json
├─ vcpkg-ports/              cmark-gfm-cjk and jkqtplotter overlay ports
├─ main.cpp / Main.qml       demo application
├─ AndroidFilePicker.*       Android content:// file picker
├─ RenderMark/
│  ├─ CMakeLists.txt         QML module, install and export rules
│  ├─ cmake/                 RenderMarkConfig.cmake.in
│  ├─ src/
│  │  ├─ document/           DocumentSource and document base URLs
│  │  ├─ parser/             Mark, cmark session, preprocessing and AST builder
│  │  ├─ model/              node model, tree, projection and render model
│  │  ├─ math/               math typesetting and MathTextItem
│  │  ├─ inline/             MarkdownInlineRenderer
│  │  └─ support/            URL/HTML policy and QML wrappers
│  └─ qml/
│     ├─ RenderMark.qml      root component and render-mode switching
│     ├─ MarkRenderHost.qml  style, themes, signals and node map
│     ├─ MarkNodeComponent.qml
│     ├─ views/              dynamic/full views and recursive containers
│     ├─ inline/             MarkInlineText
│     └─ nodes/              AST node renderers
├─ tests/                    QML tests, install-consumer test and fixtures
└─ docs/                     parity, review records and historical archives
```

## Tests

```bash
ctest --test-dir build --output-on-failure
```

When `qmltestrunner` is found, CTest registers the whole QML regression suite automatically; it can also be invoked manually:

```bash
qmltestrunner -input tests/tst_render_mark.qml \
  -import build -import build/RenderMark
```

CTest registers `RenderMarkQmlTests` for the seven QML suites (layout, inline rendering, block components, CJK, math, models and the dynamic block view) and `RenderMarkInstallConsumerTests` for installation, external `find_package(RenderMark)`, compilation, linking and QML startup. Platforms such as Android that cannot run a separate consumer process only register the applicable QML tests. See `tests/README.md` for details and `tests/fixtures/feature-tour.md` for the manual acceptance fixture.

## API Documentation

Run Doxygen from the repository root:

```bash
doxygen Doxyfile
```

HTML output is written to `build/doxygen/html/index.html`. The configuration documents the 11 public headers, both README files and the installation guide; source comments are written in Chinese and use Doxygen tags for files, classes, public functions, signals, enums and public fields.

## 2.0 API Changes

- `MarkNode` is gone: row data comes from `MarkNodeModel` roles, and `MarkTree` itself is the top-level model
- `MarkTree.root` and `MarkNode.children` are removed: child nodes use `childModel` (`count` + `at(row)`)
- `item.astNode` → `item.node`: node components receive a `markNodeRow` value-type copy
- `plainText()` → the `plainText` role; `isXxx()` methods become `node.type` comparisons
- The `MarkOutline` component, `scrollToHeading()` and the `treeReady` signal are removed; node callbacks are provided again on `MarkRenderHost` (block callbacks receive items, inline callbacks receive `markNodeRow`)
- `MarkTree.depthOf/contains/removeNode/replaceNode` are removed; `flatten/findAll` return `markNodeRow` lists and `findFirst` returns a single value type (empty `type` when not found)
- Node component properties are typed: `node` as `markNodeRow`, `renderMark` as `MarkRenderHost`; `RenderMark` derives from `MarkRenderHost`
- New inherited-state roles: `bold`, `italic`, `strikeout`, `underline`, `headingLevel`, `colorKind`, `indexInParent`, `listOrdered`, `listStart`, `blockQuoteDepth`
- Layered view model: the C++ projection `MarkRenderProjection` and QML derived model `MarkRenderModel` are added; `RenderMark` exposes `renderModel` and `transparentTypes`, and views consume derived blocks instead of the tree directly
- `fitContent` becomes a render-mode switch: `false` uses the dynamic block view `MarkBlockView` (lazy creation, owned scrolling), `true` uses the full block view `MarkBlockRepeater` (all blocks, content-sized)

## License

MIT
