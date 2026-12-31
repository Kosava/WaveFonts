import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Traka na dnu Discover stranice kad je označen bar jedan font
Rectangle {
    id: bar
    property int count: 0
    signal installClicked()
    signal clearClicked()

    implicitHeight: 52
    radius: Theme.radius
    color: Theme.surface
    border.color: Theme.accent

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 16
        anchors.rightMargin: 10
        spacing: 10

        Label {
            text: bar.count === 1 ? "Označen 1 font"
                : "Označeno " + bar.count + (bar.count % 10 >= 2 && bar.count % 10 <= 4
                                             && (bar.count % 100 < 12 || bar.count % 100 > 14)
                                             ? " fonta" : " fontova")
            color: Theme.text
            font.pixelSize: Theme.fontNormal
            font.bold: true
        }
        Label {
            text: "Ctrl+klik ili klik na karticu menja izbor"
            color: Theme.textDim
            font.pixelSize: Theme.fontSmall
            Layout.fillWidth: true
            elide: Text.ElideRight
        }
        Button {
            text: "Poništi"
            flat: true
            onClicked: bar.clearClicked()
        }
        Button {
            text: "Instaliraj označene"
            highlighted: true
            onClicked: bar.installClicked()
        }
    }
}
