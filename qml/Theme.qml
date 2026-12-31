pragma Singleton
import QtQuick

// Centralne boje i dimenzije. `dark` se vezuje za appSettings.darkTheme u Main.qml.
QtObject {
    property bool dark: true

    readonly property color bg:           dark ? "#15171c" : "#f3f4f7"
    readonly property color surface:      dark ? "#1d2027" : "#ffffff"
    readonly property color surfaceAlt:   dark ? "#252933" : "#eceef3"
    readonly property color surfaceHover: dark ? "#2c313d" : "#e4e8f0"
    readonly property color border:       dark ? "#2f3440" : "#d9dde5"
    readonly property color text:         dark ? "#e6e8ee" : "#1b1e25"
    readonly property color textDim:      dark ? "#8b92a3" : "#636a79"
    readonly property color accent:       dark ? "#4f8cff" : "#2f6fe8"
    readonly property color accentSoft:   dark ? "#24365a" : "#dfe8fd"
    readonly property color ok:           dark ? "#3fb67a" : "#1f8a55"
    readonly property color okSoft:       dark ? "#1e3a2d" : "#daf1e5"
    readonly property color warn:         dark ? "#e0a43a" : "#b7791f"
    readonly property color danger:       dark ? "#e45b5b" : "#c93b3b"
    readonly property color dangerSoft:   dark ? "#40242a" : "#fbe3e3"

    readonly property int radius: 10
    readonly property int radiusSmall: 6
    readonly property int spacing: 12
    readonly property int sidebarWidth: 200

    readonly property int fontSmall: 11
    readonly property int fontNormal: 13
    readonly property int fontLarge: 16
    readonly property int fontTitle: 22

    function hex(c) { return String(c).replace("#", "") }
}
