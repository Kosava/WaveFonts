#pragma once

#include <QSet>
#include <QSortFilterProxyModel>

// Pretraga + filteri za Discover stranicu
class FontFilterProxy : public QSortFilterProxyModel
{
    Q_OBJECT
    Q_PROPERTY(QString search READ search WRITE setSearch NOTIFY filtersChanged)
    Q_PROPERTY(QString category READ category WRITE setCategory NOTIFY filtersChanged)
    Q_PROPERTY(int scriptFilter READ scriptFilter WRITE setScriptFilter NOTIFY filtersChanged)
    Q_PROPERTY(bool variableOnly READ variableOnly WRITE setVariableOnly NOTIFY filtersChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    // Filter po pismu
    enum ScriptFilter {
        AllScripts = 0,
        SerbianLatin,   // latin-ext (č ć š ž đ)
        Cyrillic,       // cyrillic
        BothScripts     // oba
    };
    Q_ENUM(ScriptFilter)

    explicit FontFilterProxy(QObject *parent = nullptr);

    QString search() const { return m_search; }
    void setSearch(const QString &s);

    QString category() const { return m_category; }
    void setCategory(const QString &c);

    int scriptFilter() const { return m_script; }
    void setScriptFilter(int f);

    bool variableOnly() const { return m_variableOnly; }
    void setVariableOnly(bool v);

    int count() const { return rowCount(); }

    Q_INVOKABLE void filterFavorites(bool enabled, const QStringList &ids);
    Q_INVOKABLE void resetFilters();

signals:
    void filtersChanged();
    void countChanged();

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;

private:
    void beginFilters();
    void applyFilters();

    QSet<QString> m_favorites;
    bool m_onlyFavorites = false;
    QString m_search;
    QString m_category;
    int m_script = AllScripts;
    bool m_variableOnly = false;
};
