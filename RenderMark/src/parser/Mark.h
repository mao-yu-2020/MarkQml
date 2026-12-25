#pragma once

/**
 * @file Mark.h
 * @brief 定义 Markdown 解析器 Mark，封装 cmark-gfm 并提供 HTML 与语法树解析接口。
 */

#include "rendermark_export.h"

#include "DocumentSource.h"
#include "MarkTree.h"

#include <QObject>
#include <QQmlEngine>
#include <QString>

/**
 * @brief Markdown 解析器主类，封装 cmark-gfm 并注册为可在 QML 中实例化的元素。
 *
 * 主要提供三类能力：
 * - toHtml()：将 Markdown 一次性转换为 HTML 字符串；
 * - documentSource() / parseDocument() / parseFile()：从文档来源或本地文件读取并解析；
 * - parse()：直接解析 Markdown 字符串，输出供 QML 遍历的 AST（抽象语法树）MarkTree。
 *
 * @note 使用约束：默认 footnotes 为 true，smartPunctuation、hardBreaks、validateUtf8 均为 false；
 * 这些布尔开关在解析时叠加到 setOptions() 设置的位掩码上（footnotes 还需编译期启用对应宏）。
 * @note 生命周期：由 QObject 父对象或 QML 引擎管理；实例本身不持有解析结果的所有权。
 */
class RENDERMARK_EXPORT Mark : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    /// 是否启用脚注解析的 QML 属性（默认 true）。
    Q_PROPERTY(bool footnotes READ footnotes WRITE setFootnotes NOTIFY footnotesChanged)
    /// 智能标点替换开关的 QML 属性（默认 false）。
    Q_PROPERTY(bool smartPunctuation READ smartPunctuation WRITE setSmartPunctuation NOTIFY smartPunctuationChanged)
    /// 软换行转为硬换行开关的 QML 属性（默认 false）。
    Q_PROPERTY(bool hardBreaks READ hardBreaks WRITE setHardBreaks NOTIFY hardBreaksChanged)
    /// UTF-8 输入校验开关的 QML 属性（默认 false）。
    Q_PROPERTY(bool validateUtf8 READ validateUtf8 WRITE setValidateUtf8 NOTIFY validateUtf8Changed)
public:
    /**
     * @brief 构造 Markdown 解析器，初始选项为 cmark-gfm 默认选项。
     * @param parent 父 QObject；非空时由父对象负责销毁，默认 nullptr 表示由调用方或 QML 管理。
     */
    explicit Mark(QObject *parent = nullptr);

    /// 析构解析器并释放自身资源，不影响已返回给调用方的 MarkTree。
    ~Mark() override;

    /**
     * @brief 将 Markdown 文本一次性转换为 HTML。
     * @param markdown 输入的 Markdown 文本；空字符串直接返回空串。
     * @return 渲染后的 HTML 字符串；输入为空或底层解析失败时返回空 QString。
     */
    Q_INVOKABLE QString toHtml(const QString &markdown) const;

    /**
     * @brief 将 Markdown 文本一次性解析为 AST。
     * @param markdown 输入的 Markdown 文本；数学公式会先保护再还原到模型字段中。
     * @return 新建的无父对象 MarkTree（根层行为 document 的直接子块）；输入为空或解析失败时返回行数为 0 的空树。
     * @note 生命周期：C++ 调用方负责释放返回指针（可 delete 或设置父对象转移所有权）；QML 中由引擎接管。
     */
    Q_INVOKABLE MarkTree *parse(const QString &markdown) const;

    /**
     * @brief 从 URL 构造跨平台文档来源。
     * @param url file:、content: URI 或本地路径对应的 QUrl。
     * @return 包含文档身份与可选相对资源基准的 DocumentSource 值对象。
     * @see DocumentSource::fromUserInput()
     */
    Q_INVOKABLE DocumentSource documentSource(const QUrl &url) const;

    /**
     * @brief 读取文档来源并解析为 AST，文本按 UTF-8 解码。
     * @param source 由 file:、content: URI 或本地路径构造的文档来源；按 source.url 定位文件。
     * @return 新建的 MarkTree；文件打开失败时返回行数为 0 的空树（非空指针）。
     * @note 生命周期同 parse()：返回对象初始无父对象，由 C++ 调用方释放或交由 QML 引擎接管。
     * @note 当前按本地文件路径打开（file: 转为本地路径），非本地协议若 QFile 无法打开则返回空树。
     */
    Q_INVOKABLE MarkTree *parseDocument(const DocumentSource &source) const;

    /**
     * @brief 从本地文件读取 Markdown 并解析为 AST。
     * @param filePath 本地路径或 file: URL；盘符、UNC 路径与百分号编码按平台规则解析。
     * @return 新建的 MarkTree；文件打开失败时返回行数为 0 的空树（非空指针）。
     * @note 生命周期同 parse()：C++ 调用方负责释放，QML 中由引擎接管。
     */
    Q_INVOKABLE MarkTree *parseFile(const QString &filePath) const;

    /**
     * @brief 设置传给 cmark 的基础选项位掩码。
     * @param options cmark 选项位掩码；布尔属性对应的选项会在解析时继续叠加，不会被此接口清除。
     * @note 该接口只更新基础位掩码，不发出变更信号，也不改变各布尔属性的开关状态。
     */
    void setOptions(int options);

    /**
     * @brief 获取 setOptions() 设置的基础选项位掩码。
     * @return 当前基础选项位掩码（不含布尔属性在解析时叠加的部分）。
     */
    int options() const;

    /// 获取是否启用脚注解析。
    /// @return 脚注开关状态，默认 true（仅在编译支持 CMARK_OPT_FOOTNOTES 时生效）。
    bool footnotes() const;

    /// 设置脚注开关；值变化时发出 footnotesChanged()。
    void setFootnotes(bool enabled);

    /// 获取是否启用智能标点替换。
    /// @return 智能标点开关状态，默认 false。
    bool smartPunctuation() const;

    /// 设置智能标点开关；值变化时发出 smartPunctuationChanged()。
    void setSmartPunctuation(bool enabled);

    /// 获取是否将软换行渲染为硬换行。
    /// @return 硬换行开关状态，默认 false。
    bool hardBreaks() const;

    /// 设置硬换行开关；值变化时发出 hardBreaksChanged()。
    void setHardBreaks(bool enabled);

    /// 获取是否让 cmark 校验 UTF-8 输入。
    /// @return UTF-8 校验开关状态，默认 false。
    bool validateUtf8() const;

    /// 设置 UTF-8 校验开关；值变化时发出 validateUtf8Changed()。
    void setValidateUtf8(bool enabled);

signals:
    /// 设置脚注开关导致值变化时发出。
    void footnotesChanged();
    /// 智能标点开关值变化时发出。
    void smartPunctuationChanged();
    /// 硬换行开关值变化时发出。
    void hardBreaksChanged();
    /// UTF-8 校验开关值变化时发出。
    void validateUtf8Changed();

private:
    int effectiveOptions() const;

    int _options = 0;
    bool _footnotes = true;
    bool _smartPunctuation = false;
    bool _hardBreaks = false;
    bool _validateUtf8 = false;
};
