#pragma once

/**
 * @file MarkdownSupport.h
 * @brief 声明解析器与渲染器共用的跨平台转义、URL 安全校验和资源路径解析工具。
 */

#include "rendermark_export.h"

#include <QString>
#include <QUrl>

/**
 * @brief 解析器与各渲染器共用的跨平台辅助函数命名空间。
 *
 * 这里的实现刻意不依赖平台专有 API，使同一代码路径适用于 Linux、macOS、Windows、Android 和 iOS。
 * 所有函数均无内部可变状态（除只读常量外），返回值为 Qt 隐式共享的值副本。
 */
namespace MarkdownSupport {

/**
 * @brief 转义用于 HTML 文本节点的特殊字符。
 * @param text 原始文本，可包含 HTML 特殊字符或中文。
 * @return 将 `&`、`<`、`>`、双引号、单引号分别转义为对应 HTML 实体后的字符串。
 */
RENDERMARK_EXPORT QString escapeHtml(const QString &text);

/**
 * @brief 转义用于双引号 HTML 属性值的文本。
 * @param text 原始属性值文本。
 * @return 在 escapeHtml() 基础上进一步把换行、回车、制表符转为数字实体的字符串。
 */
RENDERMARK_EXPORT QString escapeAttr(const QString &text);

/**
 * @brief 判断链接是否允许交给系统/桌面默认程序打开。
 *
 * 采用严格白名单：去除首尾空白后仅允许 http、https 和 mailto 协议，且不含控制字符。
 *
 * @param url 待检查的原始链接字符串。
 * @return 符合外链打开安全规则返回 true；空串、控制字符或其他协议返回 false。
 */
RENDERMARK_EXPORT bool isSafeLinkUrl(const QString &url);

/**
 * @brief 判断链接目标是否允许写入 Qt 富文本 HTML。
 *
 * CommonMark（通用 Markdown 规范）允许相对链接、页内锚点和自定义 URI 协议名（scheme）。
 * 本接口接受相对链接与常规协议名，但拒绝 javascript、vbscript、file、data 以及含控制字符的目标。
 * 点击后在桌面浏览器打开链接仍由更严格的 isSafeLinkUrl() 把关。
 *
 * @param url 待检查的原始链接目标字符串；允许首尾存在空白，检查前会去除首尾空白。
 * @return 可作为富文本链接输出时返回 true；空串、控制字符或危险协议返回 false。
 * @see isSafeLinkUrl()
 */
RENDERMARK_EXPORT bool isRenderableLinkUrl(const QString &url);

/**
 * @brief 判断图片 URL 是否使用安全且受支持的来源形式。
 *
 * 允许 http、https、file、qrc、`data:image/` 形式、Windows 盘符绝对路径以及无 scheme 的相对路径；
 * 拒绝空串、控制字符及其他协议（如 javascript:）。
 *
 * @param url 原始图片 URL 或路径字符串。
 * @return 来源形式安全时返回 true，否则返回 false（注意本函数不限制远程 http 图片的开关）。
 */
RENDERMARK_EXPORT bool isSafeImageUrl(const QString &url);

/**
 * @brief 基于 baseUrl 解析可能为相对路径的资源 URL。
 *
 * 支持 Windows 盘符路径、UNC/本地路径以及 http、https、file、qrc、data 协议 URL。
 * 若 rawUrl 带协议但不是上述允许的网络/资源协议，返回空 QUrl()；相对路径且 baseUrl 非空时，
 * 会把 baseUrl 强制视为目录（末尾无斜杠则补上）后解析，避免 QUrl::resolved() 替换掉目录最后一段。
 *
 * @param rawUrl 原始资源地址字符串，允许首尾空白；含控制字符时视为无效。
 * @param baseUrl 基准目录 URL，默认空 QUrl()；为空时相对路径按当前工作目录经 QUrl::fromLocalFile() 解析。
 * @return 解析后的 QUrl；rawUrl 为空、含控制字符或包含不允许的协议时返回空 QUrl。
 */
RENDERMARK_EXPORT QUrl resolveResourceUrl(const QString &rawUrl, const QUrl &baseUrl);

/**
 * @brief 把原始 HTML 清洗为 Qt 富文本可理解的保守子集。
 *
 * 仅保留白名单内的排版、链接、表格与图片标签；script、style、iframe 等 GFM tagfilter 标签的
 * 起始尖括号会被转义为可见文本，其他非白名单标签只去掉标签本身而保留内部文本。
 * 事件处理器等未授权属性被丢弃，style 仅保留白名单属性并剔除危险表达式，链接和图片分别经
 * isRenderableLinkUrl() 与 isSafeImageUrl() 校验；注释、doctype 和处理指令会被丢弃。
 *
 * @param html 原始 HTML 字符串。
 * @param baseUrl 用于解析图片相对地址的基准目录，默认 QUrl()（按当前工作目录解析）。
 * @param allowRemoteImages 是否允许保留 http/https 远程图片，默认 true；为 false 时远程图片标签替换为 alt 纯文本。
 * @return 清洗后的 HTML 片段字符串；输入为空时返回空串。
 */
RENDERMARK_EXPORT QString sanitizeHtml(const QString &html,
                                      const QUrl &baseUrl = QUrl(),
                                      bool allowRemoteImages = true);

} // namespace MarkdownSupport
