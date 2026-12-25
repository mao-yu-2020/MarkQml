pragma ComponentBehavior: Bound

import QtQuick
import RenderMark

/**
 * @file MarkNodeList.qml
 * @brief 无序、有序及任务列表渲染组件。
 *
 * 应用 MarkStyle 中的列表边距与间距，并把每个列表项交给 MarkNodeComponent，
 * 使 nodeSources 和 itemNodeCallback 保持生效。紧凑列表的段落和标题垂直边距分别在
 * MarkNodeParagraph 与 MarkNodeHeading 内取消。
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

    readonly property real topMargin: astStyle.listStyle.topMargin
    readonly property real bottomMargin: astStyle.listStyle.bottomMargin
    readonly property real itemSpacing: node.listTight
        ? Math.min(astStyle.listStyle.spacing, 2)
        : astStyle.listStyle.spacing

    width: root.wraps ? root.layoutWidth : contentColumn.width
    implicitHeight: topMargin + contentColumn.height + bottomMargin
    height: implicitHeight

    Column {
        id: contentColumn
        y: root.topMargin
        spacing: root.itemSpacing

        Repeater {
            model: root.node.childModel

            MarkNodeComponent {
                renderMark: root.renderMark
                availableWidth: root.wraps ? root.layoutWidth : -1
            }
        }
    }
}
