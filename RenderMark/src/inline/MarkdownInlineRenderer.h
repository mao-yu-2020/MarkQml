#pragma once

/**
 * @file MarkdownInlineRenderer.h
 * @brief 声明单个 Markdown 行内容器的 C++ 行内富文本渲染器 MarkdownInlineRenderer。
 */

#include "MarkNodeModel.h"
#include "rendermark_export.h"

#include <QHash>
#include <QImage>
#include <QObject>
#include <QPointer>
#include <QQuickTextDocument>
#include <QString>
#include <QStringList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

class QNetworkAccessManager;

/**
 * @brief 单个 Markdown 行内容器的 C++ 富文本渲染器，QML 元素名为 MarkdownInlineRenderer。
 *
 * 遍历 node 的行内子模型（node 无 childModel 时渲染 node 自身），覆盖文本、链接、图片、代码、
 * 强调、脚注引用、行内公式和 HTML，生成 Qt 富文本 HTML 片段并通过 html 属性输出。
 * 在生成 HTML 的同时，把本地、qrc、`data:` 和远程图片以及行内公式渲染成 QImage，以
 * QTextDocument::ImageResource 形式写入目标 textDocument 的 QTextDocument，因此 QML TextEdit
 * 无需 WebEngine 即可把 html 赋给文本内容并显示混合图片与公式。调用方通常把 html 绑定到 TextEdit.text。
 *
 * 若 renderMark 提供 inlineHooks 或节点回调属性，会调用对应 JavaScript 钩子定制 HTML 或响应事件；
 * 钩子抛错或未返回字符串时回退使用默认 HTML。
 *
 * @note 生命周期与所有权：本对象由 QObject 父对象或 QML 引擎销毁。node 为值副本，但其 childModel、
 * renderMark 与 textDocument 均为非拥有指针（后两者用 QPointer 自动跟踪销毁）；调用方须保证
 * node.childModel 指向的原型模型在渲染完成前存活。QTextDocument 中的图像资源由目标文档持有。
 * @note 渲染调度：输入属性变化、rerender() 或异步远程图片下载完成时，通过事件循环下一轮定时器
 * 异步执行渲染并合并重复调度；析构或更换 node/renderMark 时会取消本实例订阅的未完成下载，
 * 若某请求已无其他订阅者会中止该网络请求。所有接口须在 UI（GUI）线程调用。
 */
class RENDERMARK_EXPORT MarkdownInlineRenderer : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    /// 待渲染行节点的 QML 值类型属性。
    Q_PROPERTY(MarkNodeRow node READ node WRITE setNode NOTIFY nodeChanged)
    /// 提供宿主策略与钩子的对象 QML 属性（非拥有指针）。
    Q_PROPERTY(QObject *renderMark READ renderMark WRITE setRenderMark NOTIFY renderMarkChanged)
    /// 接收图像资源的富文本文档 QML 属性（非拥有指针）。
    Q_PROPERTY(QQuickTextDocument *textDocument READ textDocument WRITE setTextDocument NOTIFY textDocumentChanged)
    /// 标题级别的 QML 属性，0 表示非标题，默认 0。
    Q_PROPERTY(int headingLevel READ headingLevel WRITE setHeadingLevel NOTIFY headingLevelChanged)
    /// 是否位于表格单元格的 QML 属性，默认 false。
    Q_PROPERTY(bool isTableCell READ isTableCell WRITE setIsTableCell NOTIFY isTableCellChanged)
    /// 是否位于表头单元格的 QML 属性，默认 false。
    Q_PROPERTY(bool isHeaderCell READ isHeaderCell WRITE setIsHeaderCell NOTIFY isHeaderCellChanged)
    /// 行内样式配置映射表的 QML 属性。
    Q_PROPERTY(QVariantMap styleConfig READ styleConfig WRITE setStyleConfig NOTIFY styleConfigChanged)
    /// 图片排版可用宽度的 QML 属性，默认 0。
    Q_PROPERTY(qreal availableWidth READ availableWidth WRITE setAvailableWidth NOTIFY availableWidthChanged)
    /// 渲染生成的 HTML 片段只读 QML 属性。
    Q_PROPERTY(QString html READ html NOTIFY htmlChanged)

public:
    /**
     * @brief 构造行内渲染器，初始 html 为空、内部各开关为默认值。
     * @param parent 父 QObject，默认 nullptr；非空时由父对象销毁，QML 中由引擎管理。
     */
    explicit MarkdownInlineRenderer(QObject *parent = nullptr);

    /// 析构渲染器并取消本实例所有未完成的远程图片订阅，不影响目标 QTextDocument 生命周期。
    ~MarkdownInlineRenderer() override;

    /// 获取当前行节点数据副本。
    /// @return 当前 MarkNodeRow 值副本；副本内 childModel 仍为非拥有指针，默认 type 为空串。
    MarkNodeRow node() const;

    /**
     * @brief 设置要渲染的行节点副本，取消旧节点相关的下载订阅并调度异步重绘。
     * @param node 行节点值副本；其 childModel 指针不被本类接管所有权。重复设置也会发出通知并调度重绘。
     */
    void setNode(const MarkNodeRow &node);

    /// 获取渲染宿主对象（通常为 QML MarkRenderHost）。
    /// @return 宿主 QObject 指针（非拥有），未设置或已销毁时为 nullptr。
    QObject *renderMark() const;

    /**
     * @brief 设置提供 baseUrl、htmlPolicy、样式策略、inlineHooks 与节点回调的宿主对象。
     * @param mark 宿主 QObject 指针，不接管所有权，可为 nullptr（使用默认 HTML 策略与样式回退值）。
     * 宿主销毁时内部 QPointer 自动置空，但不会因此自动重绘。
     */
    void setRenderMark(QObject *mark);

    /// 获取接收图像资源的富文本文档包装对象。
    /// @return QQuickTextDocument 指针（非拥有），未设置或已销毁时为 nullptr。
    QQuickTextDocument *textDocument() const;

    /**
     * @brief 设置用于接收图片与公式 ImageResource 的目标 QQuickTextDocument。
     * @param document 目标文档指针，不接管所有权，可为 nullptr（仅生成 html 字符串，不注入图像资源）。
     * @note 本类只向该文档注入图像资源并维护 html 属性，不会直接给文档赋 HTML 文本；
     * 文本赋值由 QML 侧把 html 绑定到 TextEdit.text 完成。
     */
    void setTextDocument(QQuickTextDocument *document);

    /// 获取外部传入的标题级别（用于行内字体字号等样式）。
    /// @return 标题级别，默认 0 表示非标题；大于 0 时按对应标题级别处理。
    int headingLevel() const;

    /// 设置标题级别并调度重绘；值变化时发出 headingLevelChanged()。
    void setHeadingLevel(int level);

    /// 获取当前节点是否位于表格单元格内。
    /// @return true 表示在表格单元格内，默认 false。
    bool isTableCell() const;

    /// 设置是否位于表格单元格内并调度重绘；值变化时发出 isTableCellChanged()。
    void setIsTableCell(bool value);

    /// 获取当前节点是否位于表头单元格内（如影响表头粗体等样式）。
    /// @return true 表示在表头单元格内，默认 false。
    bool isHeaderCell() const;

    /// 设置是否位于表头单元格内并调度重绘；值变化时发出 isHeaderCellChanged()。
    void setIsHeaderCell(bool value);

    /// 获取行内样式配置映射表。
    /// @return QVariantMap 副本，常见键含 textColor、imageMaxWidth、imageMaxHeight 等，默认空表。
    QVariantMap styleConfig() const;

    /**
     * @brief 设置行内样式快照并调度重绘。
     * @param config 样式键值表，缺失键使用内部默认值；值变化时发出 styleConfigChanged()。
     */
    void setStyleConfig(const QVariantMap &config);

    /// 获取图片排版可用的最大宽度。
    /// @return 可用宽度（逻辑像素），默认 0；小于等于 0 时图片默认按 600 宽度上限缩放（除非 styleConfig 另指定）。
    qreal availableWidth() const;

    /// 设置图片可用宽度并调度重绘；数值实际变化时发出 availableWidthChanged()。
    void setAvailableWidth(qreal width);

    /// 获取最近一次渲染生成的 HTML 片段。
    /// @return 当前 HTML 字符串；初始为空串，完成一轮渲染后等于最新渲染结果（node.type 为空时结果为空串）。
    QString html() const;

    /**
     * @brief 手动请求重新渲染。
     *
     * 通常无需手动调用：输入属性变化或异步图片下载完成会自动调度。渲染在事件循环下一轮异步执行，
     * 若已有待执行的调度则直接合并；若 node.type 为空则立即忽略本次请求。
     */
    Q_INVOKABLE void rerender();

    /**
     * @brief 对目标 QTextDocument 中的所有文本块应用比例行高。
     *
     * TextEdit 未暴露统一的 QML 行高倍数接口，MarkInlineText 在把 html 赋给 TextEdit 后调用此辅助函数。
     * 行高按 ProportionalHeight（百分比行高）方式写入每个块的格式。
     *
     * @param multiplier 行高倍数，例如 1.2 表示 120%（内部按四舍五入转为百分比整数）。
     * @note textDocument 为空、底层 QTextDocument 为空、multiplier 小于等于 0 或换算后的百分比为 0 时不做任何事。
     */
    Q_INVOKABLE void applyLineHeight(qreal multiplier);

signals:
    /// setNode() 被调用时发出（无论 node 内容是否与之前相同）。
    void nodeChanged();
    /// renderMark 指针值实际变化时发出。
    void renderMarkChanged();
    /// textDocument 指针值实际变化时发出。
    void textDocumentChanged();
    /// headingLevel 数值变化时发出。
    void headingLevelChanged();
    /// isTableCell 布尔值变化时发出。
    void isTableCellChanged();
    /// isHeaderCell 布尔值变化时发出。
    void isHeaderCellChanged();
    /// styleConfig 映射内容变化时发出。
    void styleConfigChanged();
    /// availableWidth 数值变化时发出（按 Qt 浮点模糊比较判断）。
    void availableWidthChanged();
    /// 一轮渲染完成后生成的 HTML 与当前 html 不同时发出；若 HTML 未变则不发出（仅刷新文档脏区域）。
    void htmlChanged();

private:
    struct RenderContext;

    void scheduleRender();
    void renderNow();
    QString renderNode(const MarkNodeRow &node, RenderContext &ctx, int depth = 0);
    QString renderChildren(const MarkNodeRow &node, RenderContext &ctx, int depth = 0);
    QString renderImage(const MarkNodeRow &node, RenderContext &ctx);
    QString renderMath(const MarkNodeRow &node, RenderContext &ctx);
    QString renderFootnoteReference(const MarkNodeRow &node, RenderContext &ctx);
    QString applyHook(const MarkNodeRow &node, const QString &typeKey,
                      const QString &defaultHtml, RenderContext &ctx);
    void notifyInlineCallback(const MarkNodeRow &node);
    QString effectiveFontSize(RenderContext &ctx) const;
    QString resourceKey(const QString &prefix, const QString &value) const;

    MarkNodeRow _node;
    QPointer<QObject> _renderMark;
    QPointer<QQuickTextDocument> _textDocument;
    int _headingLevel = 0;
    bool _isTableCell = false;
    bool _isHeaderCell = false;
    QVariantMap _styleConfig;
    qreal _availableWidth = 0;
    QString _html;
    bool _renderScheduled = false;
    QNetworkAccessManager *_network = nullptr;
};
