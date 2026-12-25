#pragma once

/**
 * @file DocumentSource.h
 * @brief 定义文档来源值类型 DocumentSource，统一描述文档位置与相对资源基准。
 */

#include "rendermark_export.h"

#include <QObject>
#include <QString>
#include <QUrl>
#include <QtQmlIntegration/qqmlintegration.h>

/**
 * @brief 文档来源值对象：url 表达身份与读取位置，baseUrl 只用于相对资源解析。
 *
 * 作为 QML 值类型 documentSource 暴露，按值传递与复制。
 *
 * @note 生命周期与所有权：纯值类型，不持有外部对象；复制、赋值和销毁均只影响自身字段。
 */
struct RENDERMARK_EXPORT DocumentSource
{
    Q_GADGET
    QML_VALUE_TYPE(documentSource)
    QML_STRUCTURED_VALUE

    /// 文档身份与读取位置 URL（QML 属性 url）。
    Q_PROPERTY(QUrl url MEMBER url)
    Q_PROPERTY(QUrl baseUrl MEMBER baseUrl)

public:
    /**
     * @brief 从 URL 构造文档来源。
     * @param url 文档地址；scheme 为 file 时会据此推导所在目录作为 baseUrl。
     * @return 包含 url 的文档来源；非 file 地址（如 content:）的 baseUrl 为空。
     */
    static DocumentSource fromUrl(const QUrl &url);

    /**
     * @brief 从用户输入字符串构造文档来源。
     * @param input file: 或 content: URI，或本地文件路径；其他字符串按本地路径处理。
     * @return 转换后的文档来源；本地路径通过 QUrl::fromLocalFile() 转为 file: URL。
     */
    static DocumentSource fromUserInput(const QString &input);

    QUrl url;     ///< 文档身份与读取位置 URL。
    QUrl baseUrl; ///< 相对资源解析基准目录；无天然目录语义（如 content: URI）时为空。
};

Q_DECLARE_METATYPE(DocumentSource)
