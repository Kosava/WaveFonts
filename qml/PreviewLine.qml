import QtQuick
import QtQuick.Controls

// Tekst nacrtan stvarnim fontom (image://preview).
// Izvor: ili Fontsource subseti (fontId + subsets), ili lokalni fajlovi (files).
// Dok se učitava prikazuje sistemski font, bledo.
Item {
    id: root
    property string fontId
    property string subsets: "latin"
    property var files: []            // ako nije prazno -> lokalni fajlovi
    property int weight: 400
    property string style: "normal"
    property real pixelSize: 24
    property color color: Theme.text
    property string text
    property bool wrap: false
    property int attempt: 0           // menja URL, pa Image ponovo traži sliku

    readonly property bool ready: img.status === Image.Ready
    readonly property bool failed: img.status === Image.Error

    // kod prelamanja širina mora tačno da prati prostor, inače se zaokružuje naviše
    readonly property int renderWidth: wrap ? Math.max(50, Math.floor(width / 25) * 25)
                                            : Math.ceil(width / 100) * 100

    implicitHeight: ready ? Math.max(img.implicitHeight, 1)
                          : Math.ceil(pixelSize * 1.45)
    clip: true

    Image {
        id: img
        anchors.left: parent.left
        anchors.top: parent.top
        asynchronous: true
        cache: true
        smooth: true
        source: !root.visible || root.width <= 0 ? ""
              : (root.files && root.files.length > 0
                ? Preview.localUrl(root.files, root.pixelSize, root.color, root.text,
                                   Screen.devicePixelRatio, root.renderWidth, root.wrap)
                : Preview.url(root.fontId, root.subsets, root.weight, root.style,
                              root.pixelSize, root.color, root.text,
                              Screen.devicePixelRatio, root.renderWidth, root.wrap))
                + (root.attempt > 0 ? "&r=" + root.attempt : "")
    }

    Connections {
        target: fontAssets
        function onRetryRequested() { if (root.failed) root.attempt++ }
    }

    Label {
        anchors.left: parent.left
        anchors.verticalCenter: parent.verticalCenter
        visible: !root.ready
        text: root.text
        color: root.color
        opacity: root.failed ? 0.35 : 0.18
        font.pixelSize: root.pixelSize
        elide: Text.ElideRight
        width: root.width
    }
}
