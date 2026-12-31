import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Jedan red provere pisma: "Srpska latinica  ✓ sva slova" / "✗ fali: đ Đ"
RowLayout {
    id: root
    property string title
    property string sample        // npr. "č ć š ž đ"
    property bool hasSubset: true // da li katalog uopšte navodi subset
    property bool busy: false
    property bool checked: false
    property bool ok: false
    property string missing

    spacing: 12

    Label {
        text: root.title
        color: Theme.text
        font.pixelSize: Theme.fontNormal
        font.bold: true
        Layout.preferredWidth: 150
    }

    Badge {
        text: !root.hasSubset ? "nema subset"
            : root.busy ? "proveravam…"
            : !root.checked ? "—"
            : root.ok ? "✓ podržano" : "✗ nepotpuno"
        fg: !root.hasSubset ? Theme.textDim
          : root.busy || !root.checked ? Theme.textDim
          : root.ok ? Theme.ok : Theme.danger
        bgColor: !root.hasSubset || root.busy || !root.checked ? Theme.surfaceAlt
               : root.ok ? Theme.okSoft : Theme.dangerSoft
    }

    Label {
        Layout.fillWidth: true
        elide: Text.ElideRight
        color: Theme.textDim
        font.pixelSize: Theme.fontNormal
        text: !root.hasSubset ? "Font ne pokriva ovo pismo"
            : root.checked && !root.ok && root.missing.length
              ? "Fali: " + root.missing.split("").join(" ")
              : root.sample
    }
}
