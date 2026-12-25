pragma ComponentBehavior: Bound

import QtQuick
import RenderMark

/**
 * @file MarkNodeTableCell.qml
 * @brief 表格单元格渲染组件。
 *
 * 单元格文字与段落共用行内富文本排版，以支持行内格式、图片和公式。列宽由 MarkNodeTable
 * 指定，对齐方式与表头状态来自模型行。
 */
Rectangle {
    id: root

    required property markNodeRow node
    required property MarkRenderHost renderMark
    property bool isHeaderRow: node.isHeader
    property int alignment: node.alignment

    readonly property var astStyle: renderMark.style
    readonly property real cellPadding: astStyle.tableStyle.cellPadding

    width: implicitWidth
    height: implicitHeight
    implicitWidth: Math.max(0, cellText.implicitWidth) + cellPadding * 2
    implicitHeight: cellText.height + cellPadding * 2

    color: root.isHeaderRow ? astStyle.tableStyle.headerBg : astStyle.tableStyle.cellBg
    border.color: astStyle.tableStyle.borderColor
    border.width: astStyle.tableStyle.borderWidth

    MarkInlineText {
        id: cellText
        x: root.cellPadding
        y: root.cellPadding
        width: Math.max(0, root.width - x * 2)
        node: root.node
        renderMark: root.renderMark
        isTableCell: true
        isHeaderCell: root.isHeaderRow
        wrapLines: true
        horizontalAlignment: root.alignment === 1
            ? Text.AlignHCenter
            : (root.alignment === 2 ? Text.AlignRight : Text.AlignLeft)
    }
}
