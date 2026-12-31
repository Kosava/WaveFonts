import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ColumnLayout {
    spacing: Theme.spacing
    RowLayout {
        Layout.margins: 20
        Layout.bottomMargin: 0
        Label { text: "Poređenje"; font.pixelSize: Theme.fontTitle; font.bold: true }
        Label { text: Library.items.length + " / 4"; color: Theme.textDim }
        Item { Layout.fillWidth: true }
        Button { text: "Očisti"; enabled: Library.items.length > 0; onClicked: Library.items = [] }
    }
    TextField {
        Layout.leftMargin: 20
        Layout.rightMargin: 20
        Layout.fillWidth: true
        text: appSettings.previewText
        onTextEdited: appSettings.previewText = text
        placeholderText: "Upiši zajednički tekst…"
    }
    RowLayout {
        Layout.leftMargin: 20
        Layout.rightMargin: 20
        Label { text: "Veličina" }
        Slider {
            id: size
            Layout.fillWidth: true
            from: 12
            to: 96
            stepSize: 1
            value: 34
        }
        Label { text: Math.round(size.value) + " px"; Layout.preferredWidth: 60 }
        Label { text: "Težina" }
        ComboBox { id: weight; model: [100,200,300,400,500,600,700,800,900]; currentIndex: 3 }
    }
    Label {
        visible: Library.items.length === 0
        Layout.fillHeight: true
        Layout.alignment: Qt.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        color: Theme.textDim
        text: "Klikni na ⇄ u katalogu ili sistemskim fontovima da dodaš do četiri porodice."
    }
    Flickable {
        id: scroll
        visible: Library.items.length > 0
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.margins: 20
        Layout.topMargin: 0
        clip: true
        contentWidth: width
        contentHeight: grid.height
        ScrollBar.vertical: ScrollBar {}
        GridLayout {
            id: grid
            width: scroll.width - 12
            columns: Library.items.length > 1 ? 2 : 1
            columnSpacing: 12
            rowSpacing: 12
            Repeater {
                model: Library.items
                delegate: Rectangle {
                    id: card
                    required property var modelData
                    readonly property int requested: Number(weight.currentText) || 400
                    readonly property int actual: {
                        const choices = modelData.weights
                        if (!choices || !choices.length) return requested
                        return Array.from(choices).reduce((a,b) =>
                            Math.abs(b-requested) < Math.abs(a-requested) ? b : a)
                    }
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    Layout.minimumWidth: 0
                    Layout.fillHeight: true
                    Layout.minimumHeight: content.implicitHeight + 32
                    color: Theme.surface
                    radius: Theme.radius
                    ColumnLayout {
                        id: content
                        anchors.top: parent.top
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.margins: 16
                        spacing: 12
                        RowLayout {
                            Label {
                                Layout.fillWidth: true
                                elide: Text.ElideRight
                                textFormat: Text.PlainText
                                font.bold: true
                                text: card.modelData.family
                            }
                            Label {
                                text: card.modelData.local ? "Sistem" : String(card.actual)
                                color: Theme.textDim
                            }
                            ToolButton {
                                text: "×"
                                Accessible.name: "Ukloni iz poređenja"
                                onClicked: Library.toggle(card.modelData)
                            }
                        }
                        Label {
                            visible: !!card.modelData.local
                            Layout.fillWidth: true
                            Layout.minimumWidth: 0
                            text: appSettings.previewText || card.modelData.family
                            textFormat: Text.PlainText
                            wrapMode: Text.Wrap
                            font.family: card.modelData.family
                            font.pixelSize: Math.round(size.value)
                            font.weight: card.requested
                        }
                        PreviewLine {
                            id: preview
                            visible: !card.modelData.local
                            Layout.fillWidth: true
                            fontId: card.modelData.fontId
                            subsets: card.modelData.previewSubsets || "latin"
                            style: card.modelData.cardStyle || "normal"
                            weight: card.actual
                            pixelSize: Math.round(size.value)
                            text: appSettings.previewText || card.modelData.family
                            wrap: true
                        }
                        Label {
                            visible: preview.visible && preview.failed
                            color: Theme.warn
                            text: "Pregled nije dostupan"
                        }
                    }
                }
            }
        }
    }
}
