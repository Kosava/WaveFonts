import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Fontovi koje je instalirao WaveFonts (~/.local/share/fonts/WaveFonts).
// Svi sistemski fontovi preko fontconfig-a stižu u fazi 4.
Item {
    id: page
    property string pendingRemove: ""

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 20
        spacing: Theme.spacing

        RowLayout {
            Layout.fillWidth: true
            Label {
                text: "Installed"
                color: Theme.text
                font.pixelSize: Theme.fontTitle
                font.bold: true
            }
            Label {
                text: list.count + (list.count === 1 ? " font" : " fontova")
                color: Theme.textDim
                font.pixelSize: Theme.fontNormal
                Layout.leftMargin: 8
                Layout.alignment: Qt.AlignBottom
                Layout.bottomMargin: 3
            }
            Item { Layout.fillWidth: true }
            Button {
                text: "Otvori folder"
                onClicked: installer.openFolder("")
            }
        }

        ListView {
            id: list
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 8
            model: installer.installedList
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

            delegate: Rectangle {
                id: row
                required property var modelData
                width: list.width
                implicitHeight: col.implicitHeight + 24
                radius: Theme.radius
                color: Theme.surface
                border.color: Theme.border

                ColumnLayout {
                    id: col
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 12
                    spacing: 6

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10
                        Label {
                            text: row.modelData.family
                            color: Theme.text
                            font.pixelSize: Theme.fontLarge
                            font.bold: true
                        }
                        Label {
                            Layout.fillWidth: true
                            elide: Text.ElideRight
                            color: Theme.textDim
                            font.pixelSize: Theme.fontSmall
                            text: row.modelData.fileCount
                                  + (row.modelData.fileCount === 1 ? " fajl" : " fajla")
                                  + "  ·  " + row.modelData.sizeKb + " KB"
                                  + "  ·  " + row.modelData.license
                                  + "  ·  " + row.modelData.installedAt
                        }
                        Button {
                            text: "Folder"
                            flat: true
                            onClicked: installer.openFolder(row.modelData.fontId)
                        }
                        Button {
                            text: page.pendingRemove === row.modelData.fontId ? "Potvrdi brisanje" : "Ukloni"
                            palette.buttonText: Theme.danger
                            onClicked: {
                                if (page.pendingRemove === row.modelData.fontId) {
                                    page.pendingRemove = ""
                                    installer.uninstall(row.modelData.fontId)
                                } else {
                                    page.pendingRemove = row.modelData.fontId
                                    confirmTimer.restart()
                                }
                            }
                        }
                    }

                    PreviewLine {
                        Layout.fillWidth: true
                        files: row.modelData.previewFiles
                        pixelSize: 28
                        color: Theme.text
                        text: appSettings.previewText
                        wrap: true
                    }
                }
            }
        }

        Timer {
            id: confirmTimer
            interval: 4000
            onTriggered: page.pendingRemove = ""
        }

        Label {
            parent: list
            anchors.centerIn: parent
            visible: list.count === 0
            horizontalAlignment: Text.AlignHCenter
            color: Theme.textDim
            font.pixelSize: Theme.fontLarge
            text: "Još nijedan font nije instaliran preko WaveFonts-a.\nIzaberi font u Discover-u i klikni „Instaliraj”."
        }
    }
}
