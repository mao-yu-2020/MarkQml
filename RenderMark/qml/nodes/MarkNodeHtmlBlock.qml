pragma ComponentBehavior: Bound

import QtQuick
import RenderMark

/**
 * @file MarkNodeHtmlBlock.qml
 * @brief 带可配置安全策略的 HTML 块渲染组件。
 *
 * 策略 0（Escape）：原始标记转义后作为可见纯文本显示。
 * 策略 1（SafeSubset，默认）：按富文本白名单清理后渲染。
 * 策略 2（Raw）：把原始 HTML 交给 Qt 富文本（脚本仍不会执行）。
 */
Item {
    id: root

    required property markNodeRow node
    required property MarkRenderHost renderMark
    readonly property var astStyle: renderMark.style
    property real availableWidth: -1
    readonly property bool wraps: renderMark && renderMark.wrapContent
        && root.availableWidth > 0
    readonly property int htmlPolicy: renderMark ? renderMark.htmlPolicy : 1
    readonly property string rawContent: node.content
    readonly property string sanitizedContent: htmlPolicy === 1 && renderMark
        && renderMark.sanitizeHtml
        ? renderMark.sanitizeHtml(rawContent, renderMark.allowRemoteImages)
        : rawContent

    readonly property real topMargin: astStyle.htmlBlockStyle.topMargin !== undefined
        ? astStyle.htmlBlockStyle.topMargin : 0
    readonly property real bottomMargin: astStyle.htmlBlockStyle.bottomMargin !== undefined
        ? astStyle.htmlBlockStyle.bottomMargin : 8

    width: root.wraps ? root.availableWidth : contentText.implicitWidth
    implicitHeight: topMargin + contentText.implicitHeight + bottomMargin
    height: implicitHeight

    Text {
        id: contentText
        y: root.topMargin
        width: root.wraps ? root.availableWidth : implicitWidth
        height: implicitHeight
        text: root.htmlPolicy === 1 ? root.sanitizedContent : root.rawContent
        textFormat: root.htmlPolicy === 0 ? Text.PlainText : Text.RichText
        wrapMode: root.wraps ? Text.Wrap : Text.NoWrap
        color: root.astStyle.htmlBlockStyle.color
        font.pixelSize: root.astStyle.htmlBlockStyle.fontSize
        onLinkActivated: function(link) {
            if (root.renderMark && root.renderMark.activateLink)
                root.renderMark.activateLink(link, root.node)
        }
    }
}
