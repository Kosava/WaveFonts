import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Poruke instalera: pojavi se na dnu prozora i nestane posle par sekundi
Rectangle {
    id: bar
    property string text: installer.message
    property bool error: installer.messageIsError
    readonly property bool working: installer.busy

    implicitHeight: 40
    implicitWidth: Math.min(row.implicitWidth + 32, 640)
    radius: Theme.radius
    color: error ? Theme.dangerSoft : Theme.surfaceAlt
    border.color: error ? Theme.danger : Theme.border
    opacity: shown ? 1 : 0
    visible: opacity > 0

    property bool shown: false
    Behavior on opacity { NumberAnimation { duration: 180 } }

    Connections {
        target: installer
        function onMessageChanged() {
            bar.shown = installer.message.length > 0
            hideTimer.restart()
        }
    }

    Timer {
        id: hideTimer
        interval: bar.error ? 7000 : 3500
        onTriggered: if (!bar.working) bar.shown = false; else restart()
    }

    RowLayout {
        id: row
        anchors.centerIn: parent
        spacing: 10
        BusyIndicator {
            running: bar.working
            visible: running
            implicitWidth: 20
            implicitHeight: 20
        }
        Label {
            text: bar.text
            color: bar.error ? Theme.danger : Theme.text
            font.pixelSize: Theme.fontNormal
            elide: Text.ElideRight
            Layout.maximumWidth: 560
        }
        Label {
            visible: installer.pendingCount > 1
            text: "· " + installer.pendingCount + " u redu"
            color: Theme.textDim
            font.pixelSize: Theme.fontSmall
        }
    }

    MouseArea {
        anchors.fill: parent
        onClicked: bar.shown = false
    }
}
