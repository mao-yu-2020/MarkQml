#pragma once

/**
 * @file MathRenderer.h
 * @brief 声明公式宏展开、LaTeX 规范化、MathML 转换与公式光栅化接口。
 */

#include "rendermark_export.h"

#include <QColor>
#include <QHash>
#include <QImage>
#include <QSizeF>
#include <QString>

/**
 * @brief 块级与行内公式共用的公式处理与光栅化工具命名空间。
 *
 * 把输入校验、复杂度/尺寸上限和失败回退集中在同一处，保证不可信公式在块级与行内场景下
 * 采用一致的边界约束。构建时未启用 JKQTMathText 时，renderFormula() 回退渲染公式源码纯文本，
 * 使精简构建仍可使用公式渲染链路。
 */
namespace MathRenderer {

constexpr int kMaxFormulaChars = 8192;          ///< 单条公式源码或展开结果允许的最大字符数。
constexpr int kMaxFormulaDepth = 64;            ///< 公式分组/花括号允许的最大嵌套深度。
constexpr int kMaxFormulaCommands = 1024;       ///< 单条公式允许的最大命令（控制序列）数量。
constexpr int kMaxRenderedDimension = 4096;     ///< 光栅化图像允许的最大单边像素数。
constexpr qint64 kMaxRenderedPixels = 8 * 1024 * 1024; ///< 光栅化图像允许的最大总像素数（800 万级）。

/**
 * @brief 单条 TeX 宏的定义数据（纯值结构体）。
 *
 * 由 expandDocumentMacros() 解析产生，保存在调用方提供的宏表中跨公式复用。
 */
struct MacroDefinition
{
    QString body;                 ///< 宏替换体文本，其中含参数占位符。
    int argumentCount = 0;        ///< 参数个数（0~9），0 表示无参数宏。
    QString defaultArgument;      ///< 首个参数的默认实参文本，仅 hasDefaultArgument 为 true 时有效。
    bool hasDefaultArgument = false; ///< 是否提供了可选默认实参。
};

/**
 * @brief 提取文档级宏定义语句并从公式中移除，再展开公式中的宏调用。
 *
 * 支持 newcommand、renewcommand、providecommand 与 DeclareMathOperator（含星号形式）等定义。
 * 宏定义本身不会出现在返回的公式字符串中，而是写入 macros 以便同一 Markdown 文档的后续公式复用。
 *
 * @param latex 原始公式文本（不含外层数学定界符），可包含宏定义语句。
 * @param macros 宏定义表，调用方传入并保证在调用期间有效；函数在其上就地读取与新增条目。
 * 传入同一实例跨多次调用即可共享宏；renewcommand 会覆盖同名项，其他定义命令不覆盖已有项。
 * @return 去掉定义语句并在内部展开深度与长度预算内递归展开宏后的公式字符串。
 */
RENDERMARK_EXPORT QString expandDocumentMacros(const QString &latex,
                                               QHash<QString, MacroDefinition> &macros);

/**
 * @brief 把常见 TeX/MathJax（数学排版兼容层）语法转换为 JKQTMathText 支持的子集。
 *
 * 转换可伸缩箭头、括号变体、常用矩阵/对齐环境、颜色命令与上下标命令顺序差异等，
 * 不执行宏表查询，也不做安全上限校验。
 *
 * @param latex 已完成宏展开的 LaTeX 字符串。
 * @return 规范化并去除首尾空白后的 LaTeX 字符串。
 */
RENDERMARK_EXPORT QString normalizeLatex(const QString &latex);

/**
 * @brief 把 MathML（数学标记语言，一种描述公式结构的 XML）中的 `<math>` 根元素转换为 LaTeX。
 *
 * 解析过程有输入长度、节点数、嵌套深度和输出长度上限；拒绝 DOCTYPE、ENTITY 声明及实体引用，
 * 不解析外部实体或外部资源。
 *
 * @param xml 完整的 MathML XML 文本，根元素须为 `math`（忽略大小写）。
 * @return 转换得到的 LaTeX 字符串；输入为空、超限、格式错误或包含不支持的元素时返回空 QString。
 */
RENDERMARK_EXPORT QString mathMlToLatex(const QString &xml);

/**
 * @brief 把 LaTeX 公式光栅化为 ARGB 图像，供块级与行内渲染共用。
 *
 * 内部依次执行长度/复杂度检查、内嵌宏定义展开（每次调用使用独立的新宏表）、normalizeLatex()
 * 和排版绘制，不会跨公式复用外部宏表。字体大小、内边距与设备像素比会被限制在安全范围内。
 *
 * @param latex 公式源码（不含定界符）；空串或全空白直接返回空图像。
 * @param fontSize 逻辑字号（像素），内部钳制到 6~160。
 * @param color 公式前景色，传入 QColor 值。
 * @param padding 四周内边距（逻辑像素），内部钳制到 0~64。
 * @param dpr 光栅化目标设备像素比，内部钳制到 0.5~4.0；回退纯文本路径不乘此倍率。
 * @param logicalSize 可选输出参数，接收图像的逻辑尺寸；传 nullptr 表示不需要，指针由调用方持有。
 * @param error 可选输出参数，进入函数时先清空；传 nullptr 表示不需要，回退或失败原因会写入此处。
 * @param displayStyle true（默认）使用展示样式排版；false 时在公式前补充文本样式标记（行内紧凑样式）。
 * @return 排版成功返回公式图像；输入为空或展开规范化后为空时返回空 QImage（error 保持清空）。
 * 解析失败、超出长度/复杂度/像素上限、排版结果为空或未编译 JKQTMathText 时，回退把原始公式源码
 * 绘制为纯文本图像返回（非空图像），同时通过 error 给出原因。
 * @note 线程约束：涉及字体度量与图像绘制，请在已创建 QGuiApplication 的 UI（GUI）线程调用。
 */
RENDERMARK_EXPORT QImage renderFormula(const QString &latex, int fontSize, const QColor &color,
                                       int padding, qreal dpr, QSizeF *logicalSize = nullptr,
                                       QString *error = nullptr, bool displayStyle = true);

} // namespace MathRenderer
