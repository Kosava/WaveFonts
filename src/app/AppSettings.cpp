#include "app/AppSettings.h"

#include <algorithm>

AppSettings::AppSettings(QObject *parent)
    : QObject(parent)
{
    m_favorites = m_s.value(QStringLiteral("library/favorites")).toStringList();
    m_dark = m_s.value(QStringLiteral("ui/darkTheme"), true).toBool();
    m_text = m_s.value(QStringLiteral("preview/text"),
                       QStringLiteral("Ljubazni fenjerdžija čađavog lica hoće da mi pokaže štos."))
                 .toString();
    m_size = std::clamp(m_s.value(QStringLiteral("preview/size"), 36).toInt(), 10, 160);
}

void AppSettings::setDarkTheme(bool v)
{
    if (v == m_dark)
        return;
    m_dark = v;
    m_s.setValue(QStringLiteral("ui/darkTheme"), v);
    emit darkThemeChanged();
}

void AppSettings::setPreviewText(const QString &t)
{
    if (t == m_text)
        return;
    m_text = t;
    m_s.setValue(QStringLiteral("preview/text"), t);
    emit previewTextChanged();
}

void AppSettings::setPreviewSize(int s)
{
    s = std::clamp(s, 10, 160);
    if (s == m_size)
        return;
    m_size = s;
    m_s.setValue(QStringLiteral("preview/size"), s);
    emit previewSizeChanged();
}

void AppSettings::setFavorites(const QStringList &ids)
{
    if (ids == m_favorites)
        return;
    m_favorites = ids;
    m_s.setValue(QStringLiteral("library/favorites"), ids);
    emit favoritesChanged();
}
