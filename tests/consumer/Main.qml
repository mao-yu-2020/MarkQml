import QtQuick
import RenderMark

Window {
    width: 480
    height: 360
    visible: true

    RenderMark {
        anchors.fill: parent
        markdown: "# Consumer\n\n$$E=mc^2$$"
    }
}
