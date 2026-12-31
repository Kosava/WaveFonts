import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: page

    function categoryLabel(c) {
        const map = {
            "sans-serif": "Sans Serif",
            "serif": "Serif",
            "display": "Display",
            "handwriting": "Handwriting",
            "monospace": "Monospace",
            "icons": "Icons",
            "other": "Ostalo"
        }
        return map[c] !== undefined ? map[c] : c
    }

    // izbor za grupnu instalaciju: fontId -> podaci fonta
    property var selected: ({})
    property int selectedCount: 0

    function toggleSelected(f) {
        const s = selected
        if (s[f.fontId]) delete s[f.fontId]
        else s[f.fontId] = f
        selected = s
        selectedCount = Object.keys(s).length
    }
    function clearSelection() {
        selected = ({})
        selectedCount = 0
    }
    function installSelected() {
        installer.installMany(Object.values(selected))
        clearSelection()
    }

    function openFont(f) {
        stack.push(detailComponent, { font: f })
    }

    StackView {
        id: stack
        anchors.fill: parent
        initialItem: listPage

        pushEnter: Transition {
            NumberAnimation { property: "opacity"; from: 0; to: 1; duration: 140 }
        }
        pushExit: Transition {
            NumberAnimation { property: "opacity"; from: 1; to: 0; duration: 140 }
        }
        popEnter: Transition {
            NumberAnimation { property: "opacity"; from: 0; to: 1; duration: 140 }
        }
        popExit: Transition {
            NumberAnimation { property: "opacity"; from: 1; to: 0; duration: 140 }
        }
    }

    Component {
        id: detailComponent
        FontDetail {
            onBack: stack.pop()
            focus: true
        }
    }

    Item {
        id: listPage

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 20
            spacing: Theme.spacing

            // ---------- Naslov ----------
            RowLayout {
                Layout.fillWidth: true
                Label {
                    text: "Discover"
                    color: Theme.text
                    font.pixelSize: Theme.fontTitle
                    font.bold: true
                }
                Label {
                    text: fontProxy.count + " / " + catalogModel.count + " fontova"
                    color: Theme.textDim
                    font.pixelSize: Theme.fontNormal
                    Layout.leftMargin: 8
                    Layout.alignment: Qt.AlignBottom
                    Layout.bottomMargin: 3
                }
                Item { Layout.fillWidth: true }
                CheckBox {
                    id: favorites
                    text: "Omiljeni"
                    onCheckedChanged: fontProxy.filterFavorites(checked, appSettings.favorites)
                    Connections {
                        target: appSettings
                        function onFavoritesChanged() {
                            if (favorites.checked) fontProxy.filterFavorites(true, appSettings.favorites)
                        }
                    }
                }
                BusyIndicator {
                    running: catalog.loading
                    visible: running
                    implicitWidth: 28
                    implicitHeight: 28
                }
                Button {
                    text: "Osveži katalog"
                    enabled: !catalog.loading
                    onClicked: catalog.refresh()
                }
            }

            // ---------- Filteri ----------
            RowLayout {
                Layout.fillWidth: true
                spacing: 10

                TextField {
                    id: searchField
                    Layout.fillWidth: true
                    Layout.minimumWidth: 200
                    placeholderText: "Pretraži fontove…"
                    color: Theme.text
                    selectByMouse: true
                    background: Rectangle {
                        radius: Theme.radiusSmall
                        color: Theme.surface
                        border.color: searchField.activeFocus ? Theme.accent : Theme.border
                    }
                    onTextChanged: searchTimer.restart()
                    Timer {
                        id: searchTimer
                        interval: 180
                        onTriggered: fontProxy.search = searchField.text
                    }
                }

                ComboBox {
                    id: categoryBox
                    Layout.preferredWidth: 160
                    model: ["Sve kategorije"].concat(catalogModel.categories.map(page.categoryLabel))
                    onActivated: (i) => fontProxy.category = i === 0 ? "" : catalogModel.categories[i - 1]
                }

                ComboBox {
                    id: scriptBox
                    Layout.preferredWidth: 200
                    model: ["Sva pisma", "Srpska latinica", "Ćirilica", "Latinica + ćirilica"]
                    onActivated: (i) => fontProxy.scriptFilter = i
                }

                CheckBox {
                    id: varBox
                    text: "Samo variable"
                    onToggled: fontProxy.variableOnly = checked
                }

                Button {
                    text: "Reset"
                    flat: true
                    onClicked: {
                        searchField.text = ""
                        categoryBox.currentIndex = 0
                        scriptBox.currentIndex = 0
                        varBox.checked = false
                        favorites.checked = false
                        fontProxy.resetFilters()
                    }
                }
            }

            // ---------- Grid ----------
            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true

                GridView {
                    id: grid
                    anchors.fill: parent
                    clip: true
                    model: fontProxy
                    cacheBuffer: 300
                    boundsBehavior: Flickable.StopAtBounds

                    readonly property int minCardWidth: 300
                    readonly property int columns: Math.max(1, Math.floor(width / minCardWidth))
                    cellWidth: Math.floor(width / columns)
                    cellHeight: 150

                    delegate: Item {
                        id: cell
                        required property string fontId
                        required property string family
                        required property string category
                        required property string license
                        required property string weightsText
                        required property string lastModified
                        required property var weights
                        required property var styles
                        required property var subsets
                        required property string previewSubsets
                        required property string cardSubset
                        required property int cardWeight
                        required property string cardStyle
                        required property bool isVariable
                        required property bool hasItalic
                        required property bool serbianLatin
                        required property bool cyrillic
                        required property string sourceType

                        readonly property var fontData: ({
                            fontId: fontId,
                            family: family,
                            category: page.categoryLabel(category),
                            license: license,
                            sourceType: sourceType,
                            lastModified: lastModified,
                            weights: weights,
                            styles: styles,
                            subsets: subsets,
                            previewSubsets: previewSubsets,
                            cardWeight: cardWeight,
                            cardStyle: cardStyle,
                            isVariable: isVariable
                        })

                        width: grid.cellWidth
                        height: grid.cellHeight

                        FontCard {
                            anchors.fill: parent
                            anchors.margins: 6
                            fontId: cell.fontId
                            entry: cell.fontData
                            family: cell.family
                            category: page.categoryLabel(cell.category)
                            license: cell.license
                            weightsText: cell.weightsText
                            isVariable: cell.isVariable
                            hasItalic: cell.hasItalic
                            serbianLatin: cell.serbianLatin
                            cyrillic: cell.cyrillic
                            cardSubset: cell.cardSubset
                            cardWeight: cell.cardWeight
                            cardStyle: cell.cardStyle
                            selectable: cell.sourceType === "google"
                            selectionMode: page.selectedCount > 0
                            selected: page.selectedCount >= 0 && page.selected[cell.fontId] !== undefined
                            installState: installer.revision >= 0 ? installer.stateOf(cell.fontId) : ""
                            onActivated: page.openFont(cell.fontData)
                            onToggleSelected: page.toggleSelected(cell.fontData)
                        }
                    }

                    ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
                }

                Label {
                    anchors.centerIn: parent
                    visible: grid.count === 0
                    horizontalAlignment: Text.AlignHCenter
                    color: Theme.textDim
                    font.pixelSize: Theme.fontLarge
                    text: catalog.loading ? "Učitavam katalog…"
                         : catalogModel.count === 0 ? (catalog.status || "Katalog je prazan")
                         : "Nijedan font ne odgovara filterima"
                }
            }

            SelectionBar {
                Layout.fillWidth: true
                visible: page.selectedCount > 0
                count: page.selectedCount
                onInstallClicked: page.installSelected()
                onClearClicked: page.clearSelection()
            }

            Label {
                visible: page.selectedCount === 0
                text: catalog.status
                color: Theme.textDim
                font.pixelSize: Theme.fontSmall
            }
        }
    }
}
