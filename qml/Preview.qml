pragma Singleton
import QtQuick

// Pravi URL-ove za image://preview provider
QtObject {
    readonly property var weightNames: ({
        100: "Thin", 200: "ExtraLight", 300: "Light", 400: "Regular",
        500: "Medium", 600: "SemiBold", 700: "Bold", 800: "ExtraBold", 900: "Black"
    })

    function weightName(w) {
        return weightNames[w] !== undefined ? weightNames[w] : String(w)
    }

    // subsets: string "latin,latin-ext" ili niz
    function url(fontId, subsets, weight, style, px, color, text, dpr, maxWidth, wrap) {
        if (!fontId || !text)
            return ""
        const sub = Array.isArray(subsets) ? subsets.join(",") : subsets
        return "image://preview/" + fontId
             + "?w=" + weight
             + "&s=" + style
             + "&sub=" + encodeURIComponent(sub)
             + "&px=" + Math.round(px)
             + "&c=" + String(color).replace("#", "")
             + "&dpr=" + (dpr || 1)
             + "&mw=" + Math.max(50, Math.round(maxWidth || 1600))
             + (wrap ? "&wrap=1" : "")
             + "&t=" + encodeURIComponent(text)
    }

    // instalirani fontovi: crta direktno iz fajlova na disku
    function localUrl(files, px, color, text, dpr, maxWidth, wrap) {
        if (!files || files.length === 0 || !text)
            return ""
        return "image://preview/local"
             + "?files=" + encodeURIComponent(files.join("|"))
             + "&px=" + Math.round(px)
             + "&c=" + String(color).replace("#", "")
             + "&dpr=" + (dpr || 1)
             + "&mw=" + Math.max(50, Math.round(maxWidth || 1600))
             + (wrap ? "&wrap=1" : "")
             + "&t=" + encodeURIComponent(text)
    }
}
