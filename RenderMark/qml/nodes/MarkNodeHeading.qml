pragma ComponentBehavior: Bound

import QtQuick
import RenderMark

/**
 * @file MarkNodeHeading.qml
 * @brief 标题渲染组件。
 *
 * 标题文字与段落一样是行内文本流，复用富文本渲染器使链接、强调、代码和换行行为一致；
 * 外层薄容器负责应用 MarkStyle 中的标题边距。
 */
Item {
    id: root

    required property markNodeRow node
    required property MarkRenderHost renderMark
    readonly property var astStyle: renderMark.style
    property real availableWidth: -1
    readonly property real layoutWidth: root.availableWidth > 0
        ? root.availableWidth
        : (root.renderMark && root.renderMark.wrapContent ? root.renderMark.width : -1)
    readonly property bool wraps: root.renderMark && root.renderMark.wrapContent
        && root.layoutWidth > 0
    readonly property int headingLevel: node.level > 0 ? node.level : 1
    readonly property real topMargin: node.inTightList ? 0 : astStyle.headingStyle.topMargin
    readonly property real bottomMargin: node.inTightList ? 0 : astStyle.headingStyle.bottomMargin

    width: root.wraps ? root.layoutWidth : inlineHeading.width
    implicitHeight: topMargin + inlineHeading.height + bottomMargin
    height: implicitHeight

    MarkInlineText {
        id: inlineHeading
        y: root.topMargin
        node: root.node
        renderMark: root.renderMark
        headingLevel: root.headingLevel
        availableWidth: root.wraps ? root.layoutWidth : -1
    }
}
