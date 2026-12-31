#include "models/FontCatalogModel.h"

#include <QSet>
#include <cstdlib>
#include <algorithm>

FontCatalogModel::FontCatalogModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int FontCatalogModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_fonts.size());
}

const FontEntry *FontCatalogModel::entryAt(int row) const
{
    if (row < 0 || row >= m_fonts.size())
        return nullptr;
    return &m_fonts.at(row);
}

QVariant FontCatalogModel::data(const QModelIndex &index, int role) const
{
    const FontEntry *e = entryAt(index.row());
    if (!e)
        return {};

    switch (role) {
    case Qt::DisplayRole:
    case FamilyRole:       return e->family;
    case IdRole:           return e->id;
    case CategoryRole:     return e->category;
    case LicenseRole:      return e->license;
    case TypeRole:         return e->type;
    case SubsetsRole:      return e->subsets;
    case StylesRole:       return e->styles;
    case HasItalicRole:    return e->styles.contains(QStringLiteral("italic"));
    case VariableRole:     return e->variable;
    case SerbianLatinRole: return e->hasSerbianLatin();
    case CyrillicRole:     return e->hasCyrillic();
    case LastModifiedRole: return e->lastModified;
    case DefSubsetRole:    return e->defSubset;
    case CardSubsetRole:
        if (e->subsets.contains(QStringLiteral("latin")) || e->subsets.isEmpty())
            return QStringLiteral("latin");
        return e->defSubset.isEmpty() ? e->subsets.first() : e->defSubset;
    case CardWeightRole: {
        if (e->weights.isEmpty() || e->weights.contains(400))
            return 400;
        return *std::min_element(e->weights.begin(), e->weights.end(), [](int a, int b) {
            return std::abs(a - 400) < std::abs(b - 400);
        });
    }
    case CardStyleRole:
        if (e->styles.isEmpty() || e->styles.contains(QStringLiteral("normal")))
            return QStringLiteral("normal");
        return e->styles.first();
    case PreviewSubsetsRole: {
        QStringList out;
        for (const char *s : { "latin", "latin-ext", "cyrillic" })
            if (e->subsets.contains(QLatin1String(s)))
                out << QLatin1String(s);
        if (out.isEmpty())
            out << (e->defSubset.isEmpty() ? QStringLiteral("latin") : e->defSubset);
        return out.join(QLatin1Char(','));
    }
    case WeightsRole: {
        QVariantList l;
        for (int w : e->weights) l << w;
        return l;
    }
    case WeightsTextRole: {
        if (e->weights.isEmpty())
            return QString();
        if (e->weights.size() == 1)
            return QString::number(e->weights.first());
        const auto [mn, mx] = std::minmax_element(e->weights.begin(), e->weights.end());
        return QStringLiteral("%1–%2 · %3 %4")
            .arg(*mn).arg(*mx).arg(e->weights.size())
            .arg(e->weights.size() < 5 ? QStringLiteral("težine") : QStringLiteral("težina"));
    }
    default:
        return {};
    }
}

QHash<int, QByteArray> FontCatalogModel::roleNames() const
{
    return {
        { IdRole,           "fontId" },
        { FamilyRole,       "family" },
        { CategoryRole,     "category" },
        { LicenseRole,      "license" },
        { TypeRole,         "sourceType" },
        { SubsetsRole,      "subsets" },
        { WeightsRole,      "weights" },
        { WeightsTextRole,  "weightsText" },
        { StylesRole,       "styles" },
        { HasItalicRole,    "hasItalic" },
        { VariableRole,     "isVariable" },
        { SerbianLatinRole, "serbianLatin" },
        { CyrillicRole,     "cyrillic" },
        { LastModifiedRole, "lastModified" },
        { DefSubsetRole,    "defSubset" },
        { CardSubsetRole,   "cardSubset" },
        { CardWeightRole,   "cardWeight" },
        { CardStyleRole,    "cardStyle" },
        { PreviewSubsetsRole, "previewSubsets" },
    };
}

void FontCatalogModel::setFonts(const FontList &fonts)
{
    beginResetModel();
    m_fonts = fonts;
    std::sort(m_fonts.begin(), m_fonts.end(), [](const FontEntry &a, const FontEntry &b) {
        return a.family.compare(b.family, Qt::CaseInsensitive) < 0;
    });

    QSet<QString> cats;
    for (const FontEntry &e : std::as_const(m_fonts))
        if (!e.category.isEmpty())
            cats.insert(e.category);
    m_categories = QStringList(cats.begin(), cats.end());
    m_categories.sort();

    endResetModel();
    emit countChanged();
}
