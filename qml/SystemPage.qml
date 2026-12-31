import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ColumnLayout {
    id: page
    spacing: Theme.spacing
    property var families: visible ? Qt.fontFamilies() : []

    RowLayout {
        Layout.topMargin: 20
        Layout.leftMargin: 20
        Layout.rightMargin: 20
        Label {
            text: "Sistemski fontovi"
            font.pixelSize: Theme.fontTitle
            font.bold: true
        }
        Label { text: list.count; color: Theme.textDim }
        Item { Layout.fillWidth: true }
        CheckBox { id: favorites; text: "Omiljeni" }
        TextField { id: query; placeholderText: "Pretraži porodice…"; Layout.preferredWidth: 200 }
    }
    TextField {
        Layout.fillWidth: true
        Layout.leftMargin: 20
        Layout.rightMargin: 20
        text: appSettings.previewText
        placeholderText: "Upiši tekst za probu…"
        onTextEdited: appSettings.previewText = text
    }
    ListView {
        id: list
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.margins: 20
        Layout.topMargin: 0
        clip: true
        spacing: 8
        model: {
            const needle = query.text.toLowerCase().trim()
            const ids = favorites.checked ? Array.from(appSettings.favorites) : []
            return page.families.filter(name => name.toLowerCase().includes(needle)
                && (!favorites.checked || ids.includes("system:" + name)))
        }
        ScrollBar.vertical: ScrollBar {}
        Label {
            anchors.centerIn: parent
            visible: list.count === 0
            text: "Nema fontova za izabrane filtere."
            color: Theme.textDim
        }
        delegate: Rectangle {
            id: row
            required property string modelData
            width: list.width
            height: 100
            color: Theme.surface
            radius: Theme.radius
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 12
                RowLayout {
                    Label {
                        Layout.fillWidth: true
                        text: row.modelData
                        textFormat: Text.PlainText
                        elide: Text.ElideRight
                        font.bold: true
                    }
                    LibraryActions {
                        entry: ({fontId: "system:" + row.modelData, family: row.modelData, local: true})
                    }
                }
                Label {
                    Layout.fillWidth: true
                    text: appSettings.previewText || row.modelData
                    textFormat: Text.PlainText
                    font.family: row.modelData
                    font.pixelSize: 26
                    elide: Text.ElideRight
                }
            }
        }
    }
}
