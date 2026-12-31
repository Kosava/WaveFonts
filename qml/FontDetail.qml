import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Detalji fonta: provera srpskih slova, sopstveni tekst, sve težine, skupovi znakova
Item {
    id: page
    // { fontId, family, category, license, lastModified, weights[], styles[], subsets[],
    //   previewSubsets, isVariable, cardWeight }
    required property var font
    signal back()

    property string style: "normal"
    readonly property bool hasItalic: font.styles.indexOf("italic") >= 0
    readonly property bool hasNormal: font.styles.indexOf("normal") >= 0
    property bool confirmRemove: false

    function inspect() {
        inspector.inspect(font.fontId, font.subsets, font.cardWeight, style)
    }

    Component.onCompleted: {
        style = hasNormal ? "normal" : font.styles[0]
        inspect()
    }

    Connections {
        target: fontAssets
        function onRetryRequested() { if (inspector.downloadFailed) page.inspect() }
    }

    Timer {
        id: confirmTimer
        interval: 4000
        onTriggered: page.confirmRemove = false
    }

    Keys.onEscapePressed: page.back()

    ScrollView {
        id: scroll
        anchors.fill: parent
        contentWidth: availableWidth
        clip: true

        ColumnLayout {
            id: content
            width: scroll.availableWidth - 40
            x: 20
            spacing: 16

            Item { Layout.preferredHeight: 4 }

            // ---------- Zaglavlje ----------
            RowLayout {
                Layout.fillWidth: true
                spacing: 10

                ToolButton {
                    text: "←"
                    font.pixelSize: 20
                    onClicked: page.back()
                    ToolTip.visible: hovered
                    ToolTip.text: "Nazad (Esc)"
                }

                ColumnLayout {
                    spacing: 2
                    Label {
                        text: page.font.family
                        color: Theme.text
                        font.pixelSize: Theme.fontTitle + 4
                        font.bold: true
                    }
                    Label {
                        color: Theme.textDim
                        font.pixelSize: Theme.fontSmall
                        text: [page.font.category,
                               page.font.weights.length + (page.font.weights.length === 1 ? " težina" : page.font.weights.length < 5 ? " težine" : " težina"),
                               page.hasItalic ? "italic" : "",
                               page.font.license,
                               page.font.lastModified ? "ažurirano " + page.font.lastModified : ""]
                              .filter(s => s.length).join("  ·  ")
                    }
                }

                Item { Layout.fillWidth: true }

                Badge {
                    visible: page.font.isVariable
                    text: "VARIABLE"
                    fg: Theme.accent
                    bgColor: Theme.accentSoft
                }

                Button {
                    readonly property string st: installer.revision >= 0 ? installer.stateOf(page.font.fontId) : ""
                    readonly property bool can: installer.canInstall(page.font)
                    text: st === "installed" ? (page.confirmRemove ? "Potvrdi brisanje" : "Ukloni")
                        : st === "installing" ? "Instaliram…"
                        : st === "queued" ? "U redu…" : "Instaliraj"
                    highlighted: st === ""
                    enabled: (st === "" && can) || st === "installed"
                    palette.buttonText: st === "installed" ? Theme.danger : (highlighted ? "white" : Theme.text)
                    onClicked: {
                        if (st !== "installed") {
                            installer.install(page.font)
                        } else if (page.confirmRemove) {
                            page.confirmRemove = false
                            installer.uninstall(page.font.fontId)
                        } else {
                            page.confirmRemove = true
                            confirmTimer.restart()
                        }
                    }
                    ToolTip.visible: hovered && !can
                    ToolTip.text: "Za sada se instaliraju samo fontovi iz Google kataloga"
                }
            }

            // ---------- Provera pisma ----------
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: coverageCol.implicitHeight + 28
                radius: Theme.radius
                color: Theme.surface
                border.color: Theme.border

                ColumnLayout {
                    id: coverageCol
                    anchors.fill: parent
                    anchors.margins: 14
                    spacing: 10

                    CoverageRow {
                        Layout.fillWidth: true
                        title: "Srpska latinica"
                        sample: "č ć š ž đ  Č Ć Š Ž Đ"
                        hasSubset: page.font.subsets.indexOf("latin-ext") >= 0
                        busy: inspector.busy
                        checked: inspector.latinChecked && inspector.fontId === page.font.fontId
                        ok: inspector.latinOk
                        missing: inspector.latinMissing
                    }
                    CoverageRow {
                        Layout.fillWidth: true
                        title: "Srpska ćirilica"
                        sample: "ђ ј љ њ ћ џ  Ђ Ј Љ Њ Ћ Џ"
                        hasSubset: page.font.subsets.indexOf("cyrillic") >= 0
                        busy: inspector.busy
                        checked: inspector.cyrillicChecked && inspector.fontId === page.font.fontId
                        ok: inspector.cyrillicOk
                        missing: inspector.cyrillicMissing
                    }
                    RowLayout {
                        visible: inspector.downloadFailed
                        spacing: 10
                        Label {
                            color: Theme.warn
                            font.pixelSize: Theme.fontSmall
                            text: "Neki fajlovi fonta nisu mogli da se preuzmu."
                        }
                        Button {
                            text: "Probaj ponovo"
                            flat: true
                            onClicked: fontAssets.retryFailed()
                        }
                    }
                }
            }

            // ---------- Kontrole ----------
            RowLayout {
                Layout.fillWidth: true
                spacing: 10

                TextField {
                    id: textField
                    Layout.fillWidth: true
                    text: appSettings.previewText
                    placeholderText: "Upiši tekst za probu…"
                    color: Theme.text
                    selectByMouse: true
                    background: Rectangle {
                        radius: Theme.radiusSmall
                        color: Theme.surface
                        border.color: textField.activeFocus ? Theme.accent : Theme.border
                    }
                    onTextChanged: textTimer.restart()
                    Timer {
                        id: textTimer
                        interval: 300
                        onTriggered: appSettings.previewText = textField.text
                    }
                }

                Button {
                    text: "Lat"
                    onClicked: textField.text = "Ljubazni fenjerdžija čađavog lica hoće da mi pokaže štos."
                    ToolTip.visible: hovered
                    ToolTip.text: "Pangram – latinica"
                }
                Button {
                    text: "Ћир"
                    onClicked: textField.text = "Љубазни фењерџија чађавог лица хоће да ми покаже штос."
                    ToolTip.visible: hovered
                    ToolTip.text: "Pangram – ćirilica"
                }

                ComboBox {
                    visible: page.hasItalic && page.hasNormal
                    model: ["Normal", "Italic"]
                    currentIndex: page.style === "italic" ? 1 : 0
                    onActivated: (i) => page.style = i === 1 ? "italic" : "normal"
                    Layout.preferredWidth: 110
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 10
                Label {
                    text: "Veličina"
                    color: Theme.textDim
                    font.pixelSize: Theme.fontNormal
                }
                Slider {
                    id: sizeSlider
                    Layout.fillWidth: true
                    from: 12
                    to: 120
                    stepSize: 1
                    value: appSettings.previewSize
                    onMoved: sizeTimer.restart()
                    Timer {
                        id: sizeTimer
                        interval: 150
                        onTriggered: appSettings.previewSize = sizeSlider.value
                    }
                }
                Label {
                    text: Math.round(sizeSlider.value) + " px"
                    color: Theme.text
                    font.pixelSize: Theme.fontNormal
                    Layout.preferredWidth: 50
                }
            }

            // ---------- Težine ----------
            Label {
                text: "Težine"
                color: Theme.text
                font.pixelSize: Theme.fontLarge
                font.bold: true
                Layout.topMargin: 4
            }

            Repeater {
                model: page.font.weights
                delegate: RowLayout {
                    required property int modelData
                    Layout.fillWidth: true
                    spacing: 12

                    ColumnLayout {
                        Layout.preferredWidth: 110
                        Layout.alignment: Qt.AlignTop
                        spacing: 0
                        Label {
                            text: Preview.weightName(modelData)
                            color: Theme.text
                            font.pixelSize: Theme.fontNormal
                        }
                        Label {
                            text: modelData
                            color: Theme.textDim
                            font.pixelSize: Theme.fontSmall
                        }
                    }

                    PreviewLine {
                        Layout.fillWidth: true
                        fontId: page.font.fontId
                        subsets: page.font.previewSubsets
                        weight: modelData
                        style: page.style
                        pixelSize: appSettings.previewSize
                        color: Theme.text
                        text: appSettings.previewText
                        wrap: true
                    }
                }
            }

            // ---------- Znakovi ----------
            Label {
                text: "Znakovi"
                color: Theme.text
                font.pixelSize: Theme.fontLarge
                font.bold: true
                Layout.topMargin: 8
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: charsCol.implicitHeight + 28
                radius: Theme.radius
                color: Theme.surface
                border.color: Theme.border

                ColumnLayout {
                    id: charsCol
                    anchors.fill: parent
                    anchors.margins: 14
                    spacing: 6

                    Repeater {
                        model: [
                            "ABCČĆDDžĐEFGHIJKLLjMNNjOPRSŠTUVZŽ",
                            "abcčćddžđefghijklljmnnjoprsštuvzž",
                            "АБВГДЂЕЖЗИЈКЛЉМНЊОПРСТЋУФХЦЧЏШ",
                            "абвгдђежзијклљмнњопрстћуфхцчџш",
                            "0123456789  ½ ¼ ¾ %  € $ £ ¥",
                            "! ? . , : ; … – — „ “ ” ‘ ’ « » ( ) [ ] { } @ # & * + − = / \\ |"
                        ]
                        delegate: PreviewLine {
                            required property string modelData
                            Layout.fillWidth: true
                            fontId: page.font.fontId
                            subsets: page.font.previewSubsets
                            weight: page.font.cardWeight
                            style: page.style
                            pixelSize: 28
                            color: Theme.text
                            text: modelData
                            wrap: true
                        }
                    }
                }
            }

            Label {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                color: Theme.textDim
                font.pixelSize: Theme.fontSmall
                text: "Kvadratići (□) označavaju znakove koje font nema."
            }

            Item { Layout.preferredHeight: 16 }
        }
    }
}
