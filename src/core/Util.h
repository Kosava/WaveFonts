#pragma once

#include <QByteArray>
#include <QRegularExpression>
#include <QString>

// Zajedničke provere za podatke koji stižu sa mreže
namespace Util {

// Id, subset i stil iz kataloga postaju delovi putanje na disku, pa smeju
// da sadrže samo slova, cifre, "-" i "_" (dakle nikad "/" ni "..").
inline bool isSafeId(const QString &s)
{
    static const QRegularExpression re(QStringLiteral("\\A[A-Za-z0-9][A-Za-z0-9_-]{0,127}\\z"));
    return re.match(s).hasMatch();
}

// TTF/OTF potpis, da se umesto fonta ne upiše HTML stranica greške
inline bool looksLikeFont(const QByteArray &d)
{
    if (d.size() < 4)
        return false;
    const QByteArray m = d.left(4);
    return m == QByteArray("\x00\x01\x00\x00", 4) || m == "true" || m == "OTTO" || m == "ttcf";
}

} // namespace Util
