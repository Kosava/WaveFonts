#pragma once

#include <QColor>
#include <QImage>
#include <QString>
#include <QStringList>

// Crtanje teksta direktno iz TTF fajlova preko QRawFont-a.
//
// Fontsource deli fontove po subsetima (latin, latin-ext, cyrillic...), pa
// jedan tekst može da traži više fajlova. Za svako slovo se bira prvi fajl
// koji ga ima; slova kojih nema nigde crtaju se kao prazan kvadratić (tofu).
//
// Fontovi se NE registruju u aplikaciji, pa nema sudara imena familija.
namespace GlyphRenderer {

struct Request {
    QStringList files;
    QString text;
    qreal pixelSize = 24;
    QColor color = Qt::white;
    qreal dpr = 1.0;
    int maxWidth = 2000;   // logički pikseli
    bool wrap = false;     // prelamanje po rečima umesto sečenja
    int maxLines = 6;
};

QImage render(const Request &req);

// Vraća znakove iz `chars` koje nijedan od fajlova ne sadrži
QString missingChars(const QStringList &files, const QString &chars);

}
