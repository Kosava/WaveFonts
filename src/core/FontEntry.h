#pragma once

#include <QList>
#include <QString>
#include <QStringList>

// Jedan font iz Fontsource kataloga (api.fontsource.org/v1/fonts)
struct FontEntry {
    QString     id;            // "advent-pro"
    QString     family;        // "Advent Pro"
    QString     category;      // "sans-serif", "serif", "display", "handwriting", "monospace"
    QString     license;       // "OFL-1.1"
    QString     type;          // "google", "other"...
    QString     lastModified;  // "2025-09-16"
    QString     defSubset;     // "latin"
    QStringList subsets;       // "latin", "latin-ext", "cyrillic", ...
    QStringList styles;        // "normal", "italic"
    QList<int>  weights;       // 100..900
    bool        variable = false;

    // Brza procena na osnovu subseta; tačna provera glifova dolazi u fazi 2
    bool hasSerbianLatin() const { return subsets.contains(QStringLiteral("latin-ext")); }
    bool hasCyrillic() const     { return subsets.contains(QStringLiteral("cyrillic")); }
};

using FontList = QList<FontEntry>;
