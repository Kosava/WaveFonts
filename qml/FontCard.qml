import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Kartica fonta u gridu — ime familije je nacrtano samim fontom
Rectangle {
    id: card
    required property string fontId
    required property var entry
    required property string family
    required property string category
    required property string license
    required property string weightsText
    required property bool isVariable
    required property bool hasItalic
    required property bool serbianLatin
    required property bool cyrillic
    required property string cardSubset
    required property int cardWeight
    required property string cardStyle

    property bool selectable: true      // false za fontove koji se (još) ne mogu instalirati
    property bool selected: false
    property bool selectionMode: false  // kad je bar jedan označen, checkbox je uvek vidljiv
    property string installState: ""   // "installed" | "installing" | "queued" | ""

    property bool hovered: mouse.containsMouse || check.hovered
    signal activated()
    signal toggleSelected()

    radius: Theme.radius
    color: selected ? Theme.accentSoft : hovered ? Theme.surfaceHover : Theme.surface
    border.color: selected || hovered ? Theme.accent : Theme.border
    border.width: 1

    Behavior on color { ColorAnimation { duration: 120 } }

    MouseArea {
        id: mouse
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        acceptedButtons: Qt.LeftButton
        onClicked: (ev) => {
            // Ctrl+klik ili aktivan režim izbora -> označavanje
            if (card.selectable && card.installState === "" && (card.selectionMode || (ev.modifiers & Qt.ControlModifier)))
                card.toggleSelected()
            else
                card.activated()
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 14
        spacing: 4

        RowLayout {
            Layout.fillWidth: true
            spacing: 6

            CheckBox {
                id: check
                visible: card.selectable && card.installState === ""
                         && (card.selectionMode || card.hovered)
                checked: card.selected
                padding: 0
                implicitHeight: 18
                onClicked: card.toggleSelected()
                ToolTip.visible: hovered
                ToolTip.text: "Označi za instalaciju (Ctrl+klik)"
            }

            Label {
                text: card.category + "  ·  " + card.weightsText + (card.hasItalic ? "  ·  italic" : "")
                color: Theme.textDim
                font.pixelSize: Theme.fontSmall
                elide: Text.ElideRight
                Layout.fillWidth: true
            }
            Badge {
                visible: card.isVariable
                text: "VAR"
                fg: Theme.accent
                bgColor: Theme.accentSoft
            }
            LibraryActions { entry: card.entry }
        }

        Item { Layout.fillHeight: true }

        PreviewLine {
            Layout.fillWidth: true
            fontId: card.fontId
            subsets: card.cardSubset
            weight: card.cardWeight
            style: card.cardStyle
            pixelSize: 30
            color: Theme.text
            text: card.family
        }

        Item { Layout.fillHeight: true }

        RowLayout {
            spacing: 6
            Badge {
                text: card.serbianLatin ? "Latinica ✓" : "Latinica ✗"
                fg: card.serbianLatin ? Theme.ok : Theme.textDim
                bgColor: card.serbianLatin ? Theme.okSoft : Theme.surfaceAlt
            }
            Badge {
                text: card.cyrillic ? "Ćirilica ✓" : "Ćirilica ✗"
                fg: card.cyrillic ? Theme.ok : Theme.textDim
                bgColor: card.cyrillic ? Theme.okSoft : Theme.surfaceAlt
            }
            Item { Layout.fillWidth: true }
            Badge {
                visible: card.installState !== ""
                text: card.installState === "installed" ? "Instaliran"
                    : card.installState === "installing" ? "Instaliram…" : "U redu"
                fg: card.installState === "installed" ? "white" : Theme.accent
                bgColor: card.installState === "installed" ? Theme.accent : Theme.accentSoft
            }
            Label {
                visible: card.installState === ""
                text: card.license
                color: Theme.textDim
                font.pixelSize: Theme.fontSmall
            }
        }
    }
}
