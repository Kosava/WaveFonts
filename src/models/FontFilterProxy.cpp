#include "models/FontFilterProxy.h"
#include "models/FontCatalogModel.h"

FontFilterProxy::FontFilterProxy(QObject *parent)
    : QSortFilterProxyModel(parent)
{
    setDynamicSortFilter(true);
    setFilterCaseSensitivity(Qt::CaseInsensitive);

    auto emitCount = [this] { emit countChanged(); };
    connect(this, &QAbstractItemModel::rowsInserted, this, emitCount);
    connect(this, &QAbstractItemModel::rowsRemoved, this, emitCount);
    connect(this, &QAbstractItemModel::modelReset, this, emitCount);
    connect(this, &QAbstractItemModel::layoutChanged, this, emitCount);
}

void FontFilterProxy::setSearch(const QString &s)
{
    const QString t = s.trimmed();
    if (t == m_search)
        return;
    beginFilters();
    m_search = t;
    applyFilters();
}

void FontFilterProxy::setCategory(const QString &c)
{
    if (c == m_category)
        return;
    beginFilters();
    m_category = c;
    applyFilters();
}

void FontFilterProxy::setScriptFilter(int f)
{
    if (f == m_script)
        return;
    beginFilters();
    m_script = f;
    applyFilters();
}

void FontFilterProxy::setVariableOnly(bool v)
{
    if (v == m_variableOnly)
        return;
    beginFilters();
    m_variableOnly = v;
    applyFilters();
}

void FontFilterProxy::resetFilters()
{
    beginFilters();
    m_search.clear();
    m_category.clear();
    m_script = AllScripts;
    m_variableOnly = false;
    applyFilters();
}

void FontFilterProxy::beginFilters()
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
    beginFilterChange();
#endif
}

void FontFilterProxy::applyFilters()
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
    endFilterChange(Direction::Rows);
#else
    invalidateFilter();
#endif
    emit filtersChanged();
    emit countChanged();
}

bool FontFilterProxy::filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const
{
    const QModelIndex idx = sourceModel()->index(sourceRow, 0, sourceParent);
    if (m_onlyFavorites && !m_favorites.contains(idx.data(FontCatalogModel::IdRole).toString()))
        return false;

    if (!m_search.isEmpty()) {
        const QString family = idx.data(FontCatalogModel::FamilyRole).toString();
        const QString id = idx.data(FontCatalogModel::IdRole).toString();
        if (!family.contains(m_search, Qt::CaseInsensitive)
            && !id.contains(m_search, Qt::CaseInsensitive))
            return false;
    }

    if (!m_category.isEmpty()
        && idx.data(FontCatalogModel::CategoryRole).toString() != m_category)
        return false;

    if (m_variableOnly && !idx.data(FontCatalogModel::VariableRole).toBool())
        return false;

    const bool lat = idx.data(FontCatalogModel::SerbianLatinRole).toBool();
    const bool cyr = idx.data(FontCatalogModel::CyrillicRole).toBool();
    switch (m_script) {
    case SerbianLatin: if (!lat) return false; break;
    case Cyrillic:     if (!cyr) return false; break;
    case BothScripts:  if (!lat || !cyr) return false; break;
    default: break;
    }

    return true;
}

void FontFilterProxy::filterFavorites(bool enabled, const QStringList &ids)
{
    beginFilters();
    m_onlyFavorites = enabled;
    m_favorites = QSet<QString>(ids.begin(), ids.end());
    applyFilters();
}
