pragma ComponentBehavior: Bound

import QtQuick
import RenderMark

/**
 * @file MarkNodeParagraph.qml
 * @brief 段落渲染组件。
 *
 * 段落通常是一整条行内文本流；当段落只包含一张图片（常见的 Markdown 图片块形式）或
 * 一条显示公式时，改用块级图片或公式组件。紧凑列表中的段落会取消垂直边距。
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
    readonly property string soleMathFormula: root.node.soleMathFormula
    readonly property string soleImageUrl: root.node.soleImageUrl
    readonly property real topMargin: root.node.inTightList ? 0 : astStyle.paragraphStyle.topMargin
    readonly property real bottomMargin: root.node.inTightList ? 0 : astStyle.paragraphStyle.bottomMargin

    readonly property Item contentItem: root.soleMathFormula !== ""
        ? mathLoader.item : (root.soleImageUrl !== "" ? imageLoader.item : inlineItem)

    width: root.wraps ? root.layoutWidth : (contentItem ? contentItem.width : 0)
    implicitHeight: topMargin + (contentItem ? contentItem.height : 0) + bottomMargin
    height: implicitHeight

    MarkInlineText {
        id: inlineItem
        visible: root.soleMathFormula === "" && root.soleImageUrl === ""
        y: root.topMargin
        node: root.node
        renderMark: root.renderMark
        availableWidth: root.wraps ? root.layoutWidth : -1
    }

    Loader {
        id: mathLoader
        active: root.soleMathFormula !== ""
        y: root.topMargin
        sourceComponent: Component {
            MarkNodeMathBlock {
                node: root.node
                renderMark: root.renderMark
                formula: root.soleMathFormula
                availableWidth: root.wraps ? root.layoutWidth : -1
            }
        }
    }

    Loader {
        id: imageLoader
        active: root.soleImageUrl !== ""
        y: root.topMargin
        sourceComponent: Component {
            MarkNodeImage {
                node: ({ type: "image", url: root.soleImageUrl,
                         plainText: root.node.plainText })
                renderMark: root.renderMark
                availableWidth: root.wraps ? root.layoutWidth : -1
            }
        }
    }
}
