import QtQuick
import QtQuick.Controls

Row {
    id: actions
    required property var entry
    readonly property string key: entry.fontId
    readonly property bool favorite: appSettings.favorites.indexOf(key) >= 0
    readonly property bool comparing: Library.items.some(x => x.fontId === key)
    ToolButton {
        width: 28
        height: 26
        text: actions.favorite ? "★" : "☆"
        font.pixelSize: 19
        palette.buttonText: actions.favorite ? Theme.warn : Theme.textDim
        Accessible.name: actions.favorite ? "Ukloni iz omiljenih" : "Dodaj u omiljene"
        ToolTip.visible: hovered
        ToolTip.text: Accessible.name
        onClicked: Library.toggleFavorite(actions.key)
    }
    ToolButton {
        width: 28
        height: 26
        text: "⇄"
        font.pixelSize: 18
        enabled: actions.comparing || Library.items.length < 4
        highlighted: actions.comparing
        Accessible.name: actions.comparing ? "Ukloni iz poređenja" : "Dodaj u poređenje"
        ToolTip.visible: hovered
        ToolTip.text: Accessible.name
        onClicked: Library.toggle(actions.entry)
    }
}
