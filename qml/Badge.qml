import QtQuick
import QtQuick.Controls

Rectangle {
    id: root
    property alias text: label.text
    property color fg: Theme.textDim
    property color bgColor: Theme.surfaceAlt

    implicitWidth: label.implicitWidth + 14
    implicitHeight: 20
    radius: height / 2
    color: bgColor

    Label {
        id: label
        anchors.centerIn: parent
        color: root.fg
        font.pixelSize: Theme.fontSmall
        font.bold: true
    }
}
