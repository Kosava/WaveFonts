import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: window
    width: 1200
    height: 800
    minimumWidth: 860
    minimumHeight: 560
    visible: true
    title: "WaveFonts"
    color: Theme.bg

    Binding {
        target: Theme
        property: "dark"
        value: appSettings.darkTheme
    }

    palette.window: Theme.bg
    palette.base: Theme.surface
    palette.alternateBase: Theme.surfaceAlt
    palette.text: Theme.text
    palette.windowText: Theme.text
    palette.buttonText: Theme.text
    palette.button: Theme.surfaceAlt
    palette.mid: Theme.border
    palette.dark: Theme.accent      // Basic stil: pozadina "highlighted" dugmadi
    palette.light: Theme.surface
    palette.midlight: Theme.surfaceHover
    palette.highlight: Theme.accent
    palette.highlightedText: "white"
    palette.placeholderText: Theme.textDim
    palette.toolTipBase: Theme.surfaceAlt
    palette.toolTipText: Theme.text

    RowLayout {
        anchors.fill: parent
        spacing: 0

        Sidebar {
            id: sidebar
            Layout.fillHeight: true
            Layout.preferredWidth: Theme.sidebarWidth
        }

        Rectangle {
            Layout.fillHeight: true
            Layout.preferredWidth: 1
            color: Theme.border
        }

        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: sidebar.currentIndex

            DiscoverPage {}
            InstalledPage {}
            SystemPage {}
            ComparePage {}
        }
    }

    StatusBar {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.horizontalCenterOffset: Theme.sidebarWidth / 2
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 18
        z: 10
    }
}
