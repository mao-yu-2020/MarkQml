import QtQuick
import RenderMark

/**
 * @file Main.qml
 * @brief RenderMark 外部消费者冒烟测试窗口。
 */
Window {
    width: 480
    height: 360
    visible: true

    RenderMark {
        anchors.fill: parent
        markdown: "# Consumer\n\n$$E=mc^2$$"
    }
}
