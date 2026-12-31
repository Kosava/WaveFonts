import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root
    color: Theme.surface
    property int currentIndex: 0

    readonly property var pages: [
        { title: "Discover",  icon: "◎" },
        { title: "Installed", icon: "▤" },
        { title: "Sistemski", icon: "Aa" },
        { title: "Poređenje (" + Library.items.length + ")", icon: "⇄" }
    ]

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.spacing
        spacing: 4

        RowLayout {
            Layout.bottomMargin: Theme.spacing
            Layout.leftMargin: 4
            spacing: 8
            Image {
                source: "qrc:/data/wavefonts.svg"
                sourceSize: Qt.size(28, 28)
                Layout.preferredWidth: 28
                Layout.preferredHeight: 28
            }
            Label {
                text: "WaveFonts"
                color: Theme.text
                font.pixelSize: Theme.fontTitle - 2
                font.bold: true
            }
        }

        Repeater {
            model: root.pages
            delegate: ItemDelegate {
                required property var modelData
                required property int index
                Layout.fillWidth: true
                Layout.preferredHeight: 38
                highlighted: root.currentIndex === index
                onClicked: root.currentIndex = index

                background: Rectangle {
                    radius: Theme.radiusSmall
                    color: parent.highlighted ? Theme.accentSoft
                         : parent.hovered ? Theme.surfaceHover : "transparent"
                }
                contentItem: RowLayout {
                    spacing: 10
                    Label {
                        text: modelData.icon
                        color: highlighted ? Theme.accent : Theme.textDim
                        font.pixelSize: Theme.fontLarge
                    }
                    Label {
                        text: modelData.title
                        color: highlighted ? Theme.text : Theme.textDim
                        font.pixelSize: Theme.fontNormal
                        font.bold: highlighted
                        Layout.fillWidth: true
                    }
                }
            }
        }

        Item { Layout.fillHeight: true }

        // ---- prekidač teme ----
        ItemDelegate {
            Layout.fillWidth: true
            Layout.preferredHeight: 36
            onClicked: appSettings.darkTheme = !appSettings.darkTheme
            background: Rectangle {
                radius: Theme.radiusSmall
                color: parent.hovered ? Theme.surfaceHover : Theme.surfaceAlt
            }
            contentItem: RowLayout {
                spacing: 8
                Label {
                    text: appSettings.darkTheme ? "☾" : "☀"
                    color: Theme.accent
                    font.pixelSize: Theme.fontLarge
                }
                Label {
                    text: appSettings.darkTheme ? "Tamna tema" : "Svetla tema"
                    color: Theme.text
                    font.pixelSize: Theme.fontNormal
                    Layout.fillWidth: true
                }
            }
        }

        Label {
            Layout.fillWidth: true
            Layout.topMargin: 6
            Layout.leftMargin: 6
            wrapMode: Text.WordWrap
            color: Theme.textDim
            font.pixelSize: Theme.fontSmall
            text: catalog.lastUpdated.length ? "Katalog: " + catalog.lastUpdated : ""
        }
        Label {
            Layout.leftMargin: 6
            color: Theme.textDim
            font.pixelSize: Theme.fontSmall
            text: "Izvor: Fontsource · v" + Qt.application.version
        }
    }
}
