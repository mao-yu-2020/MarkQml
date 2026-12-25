# RenderMark 全功能验收夹具

> 本文件用于手动验收当前 Markdown 解析、原生渲染、资源加载与宿主交互能力。
> 每节末尾的「预期」是验收标准；需要修改 QML 属性或接入回调的项目会单独注明。
> 默认构建启用 JKQTMathText；关闭 `MARKQML_ENABLE_MATH` 时，公式应回退为源码文本。

本文按下面的结构验收，不只看文档能否打开，还要检查各类节点是否进入正确渲染路径：

```text
  Markdown 输入
       │
       ├─ 基础块：标题、段落、列表、表格、引用、代码
       ├─ 行内内容：样式、链接、图片、公式、脚注、HTML
       ├─ 扩展内容：MathML、宏、Mermaid、CJK
       └─ 宿主能力：布局、主题、回调、资源与解析选项
       │
       ▼
  对照每节「预期」及宿主集成清单
```

## 1. 标题层级

# 一级标题
## 二级标题
### 三级标题
#### 四级标题
##### 五级标题
###### 六级标题

> 预期：H1–H6 字号依次减小；标题与段落共用行内富文本渲染，标题中的链接、强调和代码保持各自样式。

## 2. 段落、软换行、硬换行与 CJK

这是一段很长的中文段落，用来验证整段作为一个文本流自动换行。这里继续补充足够多的文字，让它在常见窗口宽度下至少占据三到四行，观察右边界是否稳定、不会被某个行内组件撑出容器。结尾再补一句：换行应当发生在字符之间，而不是把整段截断。

这一段包含软换行，下一行紧接上一行
这一句仍然属于同一个段落。

这一段包含硬换行（行尾两个空格），  
因此这一句会另起一行显示。

中文**粗体**测试、中文*斜体*测试、中文~~删除线~~测试，以及**中文 bold 混排**和*中文 emph 混排*。

> 预期：段落整体换行；软换行默认显示为空格；硬换行显示为换行；CJK 前后的粗体、斜体、删除线均正确，不吞字、不额外插入空格。
>
> 宿主选项：`preserveSoftBreaks=true` 或 `hardBreaks=true` 时，软换行也应显示为换行。

## 3. 行内样式、嵌套与转义

行内样式：**粗体**、*斜体*、~~删除线~~、`inline code`、[Qt 链接](https://www.qt.io)。

嵌套样式：**粗体中的 *斜体与 `code`* 以及 [链接文字]**。

`<script>alert("xss")</script>` 应当作为代码文本显示。

`a < b && c > d` 中的小于号、与号、大于号不应被吞掉。

反斜杠转义：\*不是斜体\*、\[不是链接\]、\`不是代码\`。

> 预期：所有样式按源码层级嵌套；代码保留字面量；被转义的 Markdown 标点以普通文本显示，不生成对应节点。

## 4. 链接、自动链接与 scheme 白名单

- [HTTPS 链接](https://www.qt.io)
- [HTTP 链接](http://example.com)
- [Mailto 链接](mailto:test@example.com)
- [相对链接](../../docs/markdown-it-parity.md)
- [JavaScript 链接](javascript:alert(1))
- [VBScript 链接](vbscript:msgbox(1))
- [File 链接](file:///tmp/example.txt)
- [Data 链接](data:text/html,hello)

自动链接：https://www.qt.io 和 www.example.com。

带公式占位符的链接目标：[公式链接](https://example.com/$$a$$)。

> 预期：http、https、mailto 可点击并交给系统浏览器；相对链接渲染但不自动打开；javascript、vbscript、file、data 不作为可打开链接；裸 URL 与 www 自动变成链接；链接目标中的 `$$a$$` 原样保留，不被当成公式。
>
> 宿主选项：`openLinksExternally=false` 时仍发出 `linkActivated`，但不调用桌面打开器。

## 5. 列表、编号与任务列表

- 无序列表项
  - 嵌套无序项
    1. 嵌套有序项
    2. 第二项
- 回到第一层

1. 有序列表项
2. 第二项
3. 第三项

5. 从 5 开始的有序列表
6. 下一项

0) 从零开始且使用右括号分隔
1) 下一项

- [x] 已完成任务
- [ ] 未完成任务
- 普通列表项（非任务）

1. [x] 有序任务保留编号与复选框
2. [ ] 第二项

松列表（段间有空行）：

- 第一项中的第一段。

  第一项中的第二段，上下外边距应比紧凑列表明显。
- 第二项。

> 预期：嵌套符号依次使用 •、◦、▪；有序列表支持 `.` 与 `)`，并支持从 0 或 5 开始；有序任务同时显示编号与复选框；紧凑/松列表间距不同；点击任务项发出 `tasklistToggled`，是否更新文档由宿主决定。

## 6. 引用块与分隔线

> 第一层引用。
>
> > 第二层引用，内部还有 **粗体** 和 `code`。
>
> - 引用中的列表项
> - 第二项

---

> 预期：引用显示左侧竖线和背景；嵌套引用逐层缩进；引用内列表正常渲染；分隔线横贯内容宽度。

## 7. 表格与列对齐

| 左对齐 | 居中 | 右对齐 |
|:-------|:----:|-------:|
| a | b | c |
| 一段较长的单元格文本，用来验证单元格内换行 | `code` | **bold** |
|  | 空单元格 | 42 |
| 行内公式 $x+y$ | [链接](https://www.qt.io) | ![小图](test-image.png) |

> 预期：三列分别左、中、右对齐；表头加粗；长文本、公式、链接和图片均在单元格内正确排版，不撑破列宽。

## 8. 代码块、语言标签与复制

```cpp extra-info-is-not-language
#include <QString>

int main()
{
    const QString text = QStringLiteral("hello, RenderMark");
    return text.isEmpty() ? 1 : 0;
}
```

无语言标识的代码块：

```
plain code block
line two
```

超长单行：

```text
this_is_a_very_long_line_that_should_wrap_by_default_and_scroll_horizontally_when_code_wrap_is_disabled_0123456789_0123456789
```

缩进代码块：

    // indented code
    $$x^2 + y^2 = z^2$$

> 预期：语言标签只取 info string 第一个单词，示例显示 `cpp`；复制按钮复制完整代码体；代码保持等宽字体与原始换行。
>
> 布局选项：`wrapContent=false` 时长代码扩展内容宽度；`wrapContent=true` 时代码区域保持视口宽，并可横向查看超长行。数学公式在代码块中只按代码显示。

## 9. 块级图片、行内图片与 data URI

本地相对路径大图：

![运行截图](../../readme_res/run.png)

同一行中的多张图片与链接图片：before ![第一张](test-image.png) and [![链接图片](test-image.png)](https://www.qt.io) after。

data URI 图片：

![data URI](data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAGQAAABkCAIAAAD/gAIDAAAAtUlEQVR4nO3QUQkAIBTAQJO8/lGMZQV/ZAgHCzBu7RldtvKDj4IFC1YeLFiw8mDBgpUHCxasPFiwYOXBggUrDxYsWHmwYMHKgwULVh4sWLDyYMGClQcLFqw8WLBg5cGCBSsPFixYebBgwcqDBQtWHixYsPJgwYKVBwsWrDxYsGDlwYIFKw8WLFh5sGDByoMFC1YeLFiw8mDBgpUHCxasPFiwYOXBggUrDxYsWHmwYMHKgwXrTQeDLa6K6liVDwAAAABJRU5ErkJggg==)

不存在的图片：

![缺失的图片](../../readme_res/does-not-exist.png)

不安全的 scheme：

![不安全图片](javascript:alert(1))

Windows 盘符路径（验收时可替换为本机真实文件）：

![Windows 盘符图片](C:/docs/demo.png)

> 预期：相对路径按 `baseUrl` 解析；本地与 data URI 图片正常显示并保持宽高比；行内多图和链接图片不拆成多个段落；缺失图片显示占位与路径；javascript 图片不加载；真实 Windows 盘符图片可加载，不会误把盘符当成未知 URI scheme。
>
> 宿主选项：`allowRemoteImages=false` 时，http(s) 图片显示替代文本，不发起网络请求；file、qrc、data URI 图片不受影响。点击图片发出 `imageClicked`。

## 10. 脚注

首次引用 B[^b]，再次引用 B[^b]，然后引用 A[^a]。

[^a]: 后定义的脚注 A，包含 **粗体** 和 `code`。
[^b]: 先引用的脚注 B，包含行内公式 $x+y$。

> 预期：脚注按首次引用顺序编号；同一脚注的重复引用指向同一定义；上标链接可滚动到对应定义；定义中的行内样式与公式正常渲染。
>
> 宿主选项：`footnotes=false` 时，上述语法按普通文本处理，不生成脚注节点。

## 11. 原始 HTML 与 HTML 策略

安全子集：

<div style="color:red;font-size:18px">允许的 div、颜色与字号</div>

行内 <b>粗体 HTML</b>、<span style="color:blue">蓝色 span</span> 和 <a href="https://www.qt.io">HTML 链接</a>。

应移除事件属性与危险 URL：<img src=x onerror=alert(1)>，<a href="javascript:alert(1)">危险链接</a>。

<script>alert("这段文本不能作为脚本执行")</script>

> 预期：默认 `htmlPolicy=1` 使用安全子集，允许的排版生效；事件属性、危险 URL 与不支持的标签被移除；script 不作为代码执行。
>
> 宿主选项：`htmlPolicy=0` 时 HTML 全部按字面文本显示；`htmlPolicy=2` 时原始 rich text 直接交给 Qt，仅用于可信文档。

## 12. 行内数学公式

行内美元写法：$x+y$ 与 $E=mc^2$。

行内括号写法：\(a^2+b^2=c^2\)。

货币与代码保护：$5 and $10、`$x^2$`、$$a+b$$。

链接中的公式不作为行内公式：[x](https://example.com/$x$)。

> 预期：两种行内定界符均生成排版后的行内公式；货币、行内代码和链接目标保持原文；公式与前后文字保持同一文本流。

## 13. 块级数学公式与 fenced math

单行公式：

$$E = mc^2$$

独立段落公式：

$$
\int_0^\infty e^{-x^2}\,dx = \frac{\sqrt{\pi}}{2}
$$

方括号写法：

\[
\begin{aligned}
a^2 + b^2 &= c^2 \\
\sin^2\theta + \cos^2\theta &= 1
\end{aligned}
\]

引用块中的公式（不应残留 `>` 标记）：

> $$
> \sum_{i=1}^{n} i = \frac{n(n+1)}{2}
> $$

fenced math：

```math
\frac{1}{2}
```

fenced code 中的公式（应作为代码显示）：

```text
$$
x^2 + y^2 = z^2
$$
```

缩进代码中的公式（同样应作为代码显示）：

    $$x^2$$

> 预期：块级公式默认按内容宽度左对齐，不随容器宽度自动居中；内置公式组件设置 `centered: true` 时居中。引用块公式不带 `>`；fenced math 进入数学渲染，fenced code 与缩进代码保留源码；启用 JKQTMathText 时显示排版公式，关闭时回退为公式源码文本。

## 14. MathJax 兼容语法与文档宏

花括号与矩阵：

\[
\overbrace{1+2}^{n} = 3,\qquad
\underbrace{x+x}_{2x} = 2x
\]

\[
\begin{smallmatrix}1&2\\3&4\end{smallmatrix},
\qquad A \xrightarrow{f} B
\]

逻辑符号、范数与颜色：

\[
\neg(P\land Q) \equiv \neg P \lor \neg Q,
\qquad \left\lVert x \right\rVert_2,
\qquad \color{red}{x} + \color{blue}{y}
\]

文档宏：

$$
\newcommand{\vect}[1]{\mathbf{#1}}
\providecommand{\RR}{\mathbb{R}}
\DeclareMathOperator{\argmax}{arg\,max}
\vect{x}\in\RR^n,\quad \argmax_{x}\in\RR f(x)
$$

后续行内公式仍使用同一组宏：\(\vect{z}\in\RR^3\)。下面两组公式分别验证首个参数的可选默认值与三种定义命令的覆盖顺序：

$$
\newcommand{\greet}[2][D]{#1#2}
\greet{X} \quad \greet[Y]{X}
$$

$$
\newcommand{\tone}{first}
\renewcommand{\tone}{third}
\providecommand{\tone}{second}
\tone
$$

> 预期：overbrace、underbrace、smallmatrix、可扩展箭头、逻辑符号、范数和 scoped color 正确渲染；`newcommand`、`renewcommand`、`providecommand` 与 `DeclareMathOperator` 定义本身不显示，宏可跨后续公式使用。可选参数公式依次显示 `DX` 与 `YX` 的数学文本；宏定义顺序公式最终显示 `third`，说明 `providecommand` 未覆盖已有定义。

## 15. MathML

<math xmlns="http://www.w3.org/1998/Math/MathML" display="block">
  <mrow>
    <mi>f</mi><mo>(</mo><mi>x</mi><mo>)</mo><mo>=</mo>
    <msubsup><mo>∫</mo><mn>0</mn><mi>∞</mi></msubsup>
    <msup><mi>e</mi><mrow><mo>−</mo><mi>x</mi></mrow></msup>
    <mi>d</mi><mi>x</mi>
  </mrow>
</math>

<math xmlns="http://www.w3.org/1998/Math/MathML">
  <mfrac><mrow><mi>a</mi></mrow><mrow><mi>b</mi></mrow></mfrac>
</math>

> 预期：MathML `<math>` 块转换为对应 LaTeX 并排版；积分上下限、指数与分数结构正确；DOCTYPE、ENTITY 与外部实体不会被解析。

## 16. Mermaid 流程图与回退

左右布局、节点文本与边标签：

```mermaid
flowchart LR
  A[开始] -->|处理| B[结束]
```

上下布局与紧凑箭头：

```mermaid
flowchart TD
  Start[开始]-->End[结束]
```

右到左布局：

```mermaid
graph RL
  A[第一] --> B[第二]
```

不支持的图类型应回退到源码：

```mermaid
sequenceDiagram
  A->>B: hello
```

> 预期：flowchart/graph 的 LR、RL、TD/TB/BT 进入原生节点布局；节点标签、连线与箭头可见；紧凑箭头同样有效；sequenceDiagram、pie 等不支持的类型显示完整源码，不生成零散节点。

## 17. 综合混排与动态内容更新

一段同时包含 **粗体**、*斜体*、~~删除线~~、`inline code`、[链接](https://www.qt.io)、![小图](test-image.png) 和行内公式 $x+y$ 的正文，用来观察多种行内样式共存时的换行与行高是否稳定。第二句继续补充内容，RenderMark 应当保持单一文本流，不因为行内节点切换而断开基线对齐。

> 预期：文本、链接、图片与公式作为同一文本流换行，基线一致，没有明显断层。
>
> 动态更新：连续两次设置 `markdown` 或 `source`，旧树被替换，新文档完整显示；清空后不再保留旧内容；切换 source 时相对资源仍按新的 `baseUrl` 解析。

## 18. 动态渲染、全量自适应与宽度变化

本文同时用于以下两种模式的对照：

```text
  动态渲染
    视口内创建节点 ──▶ 滚动时按需创建后续节点

  全量自适应
    创建完整内容 ──▶ 高度跟随内容 ──▶ 外层容器负责滚动
```

> 预期：动态渲染只创建可见块，滚动时继续创建；全量自适应高度随内容增长，外层容器可滚动；两种模式切换后内容不丢失。
>
> 宽度变化：缩小窗口后段落、标题、表格和公式按各自策略重新排版；恢复窗口后无残留旧宽度、重叠或裁切。
>
> 宿主选项：`wrapContent=true` 用于聊天气泡等固定列宽场景；`fitContent=true` 用于由父级列表管理滚动的场景；`animate=false` 可关闭块渐入动画。

## 19. 样式、主题与宿主回调

在应用工具栏切换 Daylight、Midnight、Glacier、Caramel、Forest、Neon 主题，并切换过渡动画。

> 预期：文本、代码、表格、引用、图片占位和 Mermaid 的颜色随主题同步变化；所有文本保持可读；动画开关立即生效。
>
> 宿主 API：`style` 可调整字号、颜色、边距、列宽与图片上限；`nodeSources` 可替换节点组件；`inlineHooks` 与各类型 `*NodeCallback` 接收对应节点；`linkActivated`、`imageClicked`、`footnoteActivated`、`tasklistToggled` 分别覆盖四类交互。

## 20. 解析器、文档来源与模型 API

> 预期：以下 API 在宿主自测中分别验证，结果与本文件显示一致。
>
> - `parse()` 返回可遍历 AST；`toHtml()` 输出包含 GFM 扩展的 HTML；`parseFile()` 与 `parseDocument()` 读取本地文档。
> - `documentSource()` 保留 file/content URI 身份，并为相对资源生成正确 `baseUrl`；Windows 盘符与 UNC 路径按本地路径处理。
> - `tree.printTree()` 输出节点树；`renderModel` 保持源码树不被修改，透明容器按阅读顺序展开，切换或销毁旧树后模型同步清空。
> - `smartPunctuation` 控制智能标点；`validateUtf8` 控制 UTF-8 校验；`hardBreaks` 与 `footnotes` 可直接在 parser 上设置。

## 21. 异常输入与资源边界

无效环境应回退，后续内容继续显示：

\[
\begin{unknown-env}
 x +
\end{unknown-env}
\]

After formula：这一段必须在公式之后显示。

空行分隔后的空内容段落：



表格中的空单元格、空任务项：

- [ ] 
- [x] 

> 预期：无效公式回退为源码文本，后续段落不丢失；空任务项仍显示复选框；空文档、畸形 file URL、未知节点、过深公式、超宽公式、过大图片与远程加载失败均不导致崩溃。
>
> 资源边界：图片下载有超时和字节上限，解码受尺寸与像素数限制；公式长度、嵌套、命令数、宏展开和 MathML 节点数受限；Mermaid 无法识别的内容回退为源码。

## 22. 验收收尾清单

完成本文后，按下面的路径确认没有漏项：

```text
  基础语法通过
       │
       ▼
  图片 / 脚注 / HTML 通过
       │
       ▼
  LaTeX / MathML / Mermaid 通过
       │
       ▼
  动态布局 / 主题 / 回调 / 模型与解析选项通过
```

> 预期：全文没有异常日志、空白节点、错误资源 URL 或旧文档残留；所有新增功能均有明确可观察结果，宿主集成项在对应 QML 自测中有可重复证据。
