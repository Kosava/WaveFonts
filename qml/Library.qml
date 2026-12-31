pragma Singleton
import QtQuick

QtObject {
    property var items: []
    function toggleFavorite(id) {
        const ids = Array.from(appSettings.favorites)
        appSettings.favorites = ids.includes(id) ? ids.filter(x => x !== id) : ids.concat(id)
    }
    function toggle(entry) {
        const rest = items.filter(x => x.fontId !== entry.fontId)
        if (rest.length !== items.length)
            items = rest
        else if (items.length < 4)
            items = items.concat([JSON.parse(JSON.stringify(entry))])
    }
}
