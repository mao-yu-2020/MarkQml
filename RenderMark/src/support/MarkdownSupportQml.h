#pragma once

/**
 * @file MarkdownSupportQml.h
 * @brief 声明面向 QML 的资源 URL 解析与 HTML 清洗封装类 MarkdownResourceResolver。
 */

#include "rendermark_export.h"

#include <QObject>
#include <QString>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

/**
 * @brief MarkdownSupport 辅助函数的 QML 封装，QML 元素名为 MarkdownResourceResolver。
 *
 * MarkRenderHost 是纯 QML 组件，内部持有该类的一个实例，用于在 QML 侧解析相对资源路径
 * 和清洗原始 HTML，避免在 JavaScript 中重复实现平台路径规则。
 *
 * @note 生命周期：本类无业务状态，实例由 QObject 父对象或 QML 引擎持有和销毁。
 */
class RENDERMARK_EXPORT MarkdownResourceResolver : public QObject
{
    Q_OBJECT
    QML_ELEMENT

public:
    /**
     * @brief 构造无状态资源解析器。
     * @param parent 父 QObject，默认 nullptr；非空时由父对象销毁，QML 中由引擎管理。
     */
    explicit MarkdownResourceResolver(QObject *parent = nullptr);

    /**
     * @brief 判断链接是否允许交给系统/桌面程序打开（仅 http、https、mailto）。
     * @param url 原始链接字符串。
     * @return 安全可打开返回 true，否则返回 false。
     * @see MarkdownSupport::isSafeLinkUrl()
     */
    Q_INVOKABLE bool isSafeLinkUrl(const QString &url) const;

    /**
     * @brief 判断图片 URL 的来源协议或路径形式是否安全受支持。
     * @param url 原始图片 URL 或路径字符串。
     * @return 形式安全返回 true，否则返回 false；不判断远程图片加载开关。
     * @see MarkdownSupport::isSafeImageUrl()
     */
    Q_INVOKABLE bool isSafeImageUrl(const QString &url) const;

    /**
     * @brief 基于 baseUrl 把原始资源地址解析为字符串形式的 URL。
     * @param url 原始资源地址（相对路径、本地路径或受支持的协议 URL）。
     * @param baseUrl 基准目录 URL，默认 QUrl() 表示相对路径按当前工作目录解析。
     * @return 解析后 QUrl 的字符串形式；url 无效或协议不受支持时返回空字符串。
     */
    Q_INVOKABLE QString resolveResourceUrl(const QString &url,
                                           const QUrl &baseUrl = QUrl()) const;

    /**
     * @brief 清洗原始 HTML 为 Qt 富文本支持的保守标签与属性子集。
     * @param html 原始 HTML 字符串。
     * @param baseUrl 图片相对地址的解析基准目录，默认 QUrl()。
     * @param allowRemoteImages 是否允许保留 http/https 远程图片，默认 true；false 时远程图片转为 alt 文本。
     * @return 清洗后的 HTML 片段字符串。
     * @see MarkdownSupport::sanitizeHtml()
     */
    Q_INVOKABLE QString sanitizeHtml(const QString &html,
                                     const QUrl &baseUrl = QUrl(),
                                     bool allowRemoteImages = true) const;
};
