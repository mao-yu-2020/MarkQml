pragma ComponentBehavior: Bound

import QtQuick
import RenderMark

/**
 * @file MarkNodeMathBlock.qml
 * @brief 由 MathTextItem 渲染的独立显示公式块。
 *
 * MarkNodeParagraph 根据整段仅含 $$...$$ 包裹内容识别显示公式。只有预览宽度超过
 * 可用宽度时才缩小显示。
 */
Item {
    id: root

    required property markNodeRow node
    required property MarkRenderHost renderMark
    property string formula: root.node.soleMathFormula !== "" ? root.node.soleMathFormula : root.node.content
    property real availableWidth: -1

    readonly property var astStyle: renderMark.style
    readonly property bool wraps: renderMark && renderMark.wrapContent
        && root.availableWidth > 0
    readonly property real topMargin: astStyle.mathBlockStyle.topMargin
    readonly property real bottomMargin: astStyle.mathBlockStyle.bottomMargin
    property bool centered: false

    readonly property real fittedWidth: {
        if (!root.wraps || mathItem.implicitWidth <= 0)
            return mathItem.implicitWidth
        return Math.min(mathItem.implicitWidth, root.availableWidth)
    }
    width: root.centered
        ? (root.wraps ? root.availableWidth : Math.max(mathItem.implicitWidth, renderMark.width))
        : root.fittedWidth
    implicitHeight: topMargin + mathItem.height + bottomMargin
    height: implicitHeight

    MathTextItem {
        id: mathItem
        x: root.centered
            ? Math.max(0, (root.width - (root.wraps ? root.fittedWidth : implicitWidth)) / 2)
            : 0
        y: root.topMargin
        latex: root.formula
        fontSize: Math.round(root.astStyle.baseFontSize * 1.25)
        color: root.astStyle.textColor
        padding: 4
        width: root.wraps ? root.fittedWidth : implicitWidth
        height: {
            if (root.wraps && implicitWidth > 0 && root.fittedWidth < implicitWidth)
                return implicitHeight * root.fittedWidth / implicitWidth
            return implicitHeight
        }
    }
}
