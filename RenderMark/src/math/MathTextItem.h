#pragma once

/**
 * @file MathTextItem.h
 * @brief 定义基于 JKQTMathText 的 QML 数学公式绘制项 MathTextItem。
 */

#include "rendermark_export.h"

#include <QColor>
#include <QImage>
#include <QQuickPaintedItem>
#include <QString>
#include <QtQml/qqmlregistration.h>

/**
 * @brief 基于 JKQTMathText 的原生数学公式 QML 渲染项（QML 类型 MathTextItem）。
 *
 * 对外暴露少量 QML 属性（latex、fontSize、color、padding）以及只读错误文本 error，
 * 内部缓存光栅化后的 QImage。构建时未启用 JKQTMathText 后端或公式解析/安全限制校验失败时，
 * 由 MathRenderer::renderFormula() 回退把公式源码绘制为纯文本图像，使 QML 模块在缺少可选依赖时仍可用。
 *
 * @note 生命周期与线程：实例由 Qt Quick 父项或 QML 引擎管理，缓存图像随实例销毁；
 * 属性修改与 paint() 须在 UI（GUI）线程进行。窗口设备像素比变化时会自动重新光栅化。
 */
class RENDERMARK_EXPORT MathTextItem : public QQuickPaintedItem
{
    Q_OBJECT
    QML_ELEMENT

    /// LaTeX 公式源码 QML 属性（默认空串）。
    Q_PROPERTY(QString latex READ latex WRITE setLatex NOTIFY latexChanged)
    /// 逻辑字号 QML 属性，像素值范围 6~160，默认 20。
    Q_PROPERTY(int fontSize READ fontSize WRITE setFontSize NOTIFY fontSizeChanged)
    /// 公式前景色 QML 属性，默认黑色。
    Q_PROPERTY(QColor color READ color WRITE setColor NOTIFY colorChanged)
    /// 公式内边距 QML 属性，逻辑像素范围 0~64，默认 4。
    Q_PROPERTY(int padding READ padding WRITE setPadding NOTIFY paddingChanged)
    /// 最近一次重绘错误信息的只读 QML 属性。
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)

public:
    /**
     * @brief 构造公式渲染项，默认开启抗锯齿并标记为有内容项。
     * @param parent 父 QQuickItem，默认 nullptr；生命周期遵循 Qt Quick 对象树与 QML 引擎规则。
     */
    explicit MathTextItem(QQuickItem *parent = nullptr);

    /// 获取 LaTeX 公式源码。
    /// @return 当前公式源码（不含定界符），默认空串。
    QString latex() const;

    /**
     * @brief 设置 LaTeX 公式源码并重新生成缓存图像与隐式尺寸。
     * @param latex 公式源码（不含外层数学定界符），可为空串；值变化时发出 latexChanged() 并触发重绘。
     */
    void setLatex(const QString &latex);

    /// 获取逻辑字号（像素）。
    /// @return 当前字号，范围 6~160，默认 20。
    int fontSize() const;

    /**
     * @brief 设置逻辑字号并重新生成缓存图像。
     * @param fontSize 期望字号（像素），会被钳制到 6~160；生效值变化时发出 fontSizeChanged()。
     */
    void setFontSize(int fontSize);

    /// 获取公式前景色。
    /// @return 当前前景颜色，默认黑色（Qt::black）。
    QColor color() const;

    /**
     * @brief 设置公式前景色并重新生成缓存图像。
     * @param color 前景颜色，传入 QColor 副本，内部不共享外部对象。
     */
    void setColor(const QColor &color);

    /// 获取公式四周内边距（逻辑像素）。
    /// @return 当前内边距，范围 0~64，默认 4。
    int padding() const;

    /**
     * @brief 设置公式四周内边距并重新生成缓存图像。
     * @param padding 期望内边距（逻辑像素），会被钳制到 0~64；生效值变化时发出 paddingChanged()。
     */
    void setPadding(int padding);

    /// 获取最近一次公式光栅化的错误信息。
    /// @return 错误描述字符串；成功时为空串，解析失败或超出限制等触发回退时记录原因。
    QString error() const;

    /**
     * @brief 把缓存公式图像绘制到当前项的矩形区域。
     * @param painter 目标画笔，不可为 nullptr，通常由 Qt Quick 绘制流程传入。
     * @note 通常由框架自动调用，无需业务代码直接调用；图像会拉伸适配 width() × height()，
     * 建议界面保持项尺寸与 implicitWidth/implicitHeight 同步以维持宽高比。
     */
    void paint(QPainter *painter) override;

signals:
    /// latex 值实际变化时发出（在重新生成图像之前发出）。
    void latexChanged();
    /// 钳制后的 fontSize 值变化时发出。
    void fontSizeChanged();
    /// color 值变化时发出。
    void colorChanged();
    /// 钳制后的 padding 值变化时发出。
    void paddingChanged();
    /// 每次执行公式重绘（rebuild）后发出；即使 error 文本与上次相同也会发出。
    void errorChanged();

protected:
    /// 处理项状态变化；切换到新场景且设备像素比改变时重新生成缓存图像。
    void itemChange(ItemChange change, const ItemChangeData &data) override;

private:
    void rebuild();
    void rebuildFallback();

    QString _latex;
    int _fontSize = 20;
    QColor _color = Qt::black;
    int _padding = 4;
    QString _error;
    QImage _image;
    qreal _lastDpr = 1.0;
};
