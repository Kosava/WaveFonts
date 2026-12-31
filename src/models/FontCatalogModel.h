#pragma once

#include "core/FontEntry.h"

#include <QAbstractListModel>
#include <QStringList>

class FontCatalogModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)
    Q_PROPERTY(QStringList categories READ categories NOTIFY countChanged)

public:
    enum Roles {
        IdRole = Qt::UserRole + 1,
        FamilyRole,
        CategoryRole,
        LicenseRole,
        TypeRole,
        SubsetsRole,
        WeightsRole,
        WeightsTextRole,
        StylesRole,
        HasItalicRole,
        VariableRole,
        SerbianLatinRole,
        CyrillicRole,
        LastModifiedRole,
        DefSubsetRole,
        CardSubsetRole,     // subset za karticu (latin ili defSubset)
        CardWeightRole,     // 400 ili najbliža
        CardStyleRole,      // normal ili prvi dostupan
        PreviewSubsetsRole, // "latin,latin-ext,cyrillic" — ono što font ima od toga
    };
    Q_ENUM(Roles)

    explicit FontCatalogModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    QStringList categories() const { return m_categories; }
    const FontEntry *entryAt(int row) const;

public slots:
    void setFonts(const FontList &fonts);

signals:
    void countChanged();

private:
    FontList m_fonts;
    QStringList m_categories;
};
