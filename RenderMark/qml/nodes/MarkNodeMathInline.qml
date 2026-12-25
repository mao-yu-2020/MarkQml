pragma ComponentBehavior: Bound

import QtQuick
import RenderMark

/**
 * @file MarkNodeMathInline.qml
 * @brief MarkInlineText 之外单独分发内联公式行时的回退渲染器。
 *
 * 段落、标题和表格单元格中的行内节点由 MarkdownInlineRenderer 统一处理，公式会作为
 * 富文本图片资源嵌入；本组件保证直接用 MarkNodeComponent 分发时也能完整渲染。
 */
Item {
    id: root

    required property markNodeRow node
    required property MarkRenderHost renderMark
    readonly property var astStyle: renderMark.style
    readonly property string formula: node.content

    width: mathItem.implicitWidth
    implicitWidth: mathItem.implicitWidth
    implicitHeight: mathItem.implicitHeight
    height: implicitHeight

    MathTextItem {
        id: mathItem
        latex: root.formula
        fontSize: Math.round(root.astStyle.baseFontSize)
        color: root.astStyle.textColor
        padding: 2
    }
}
