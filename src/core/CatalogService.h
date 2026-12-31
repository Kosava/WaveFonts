#pragma once

#include "core/FontEntry.h"

#include <QDateTime>
#include <QObject>

class QNetworkAccessManager;
class QNetworkReply;

// Preuzima i kešira Fontsource katalog.
// Keš: ~/.cache/wavefonts/catalog.json, važi 24h.
// Ako mreža ne radi, koristi stari keš ako postoji.
class CatalogService : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool loading READ isLoading NOTIFY loadingChanged)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(QString lastUpdated READ lastUpdated NOTIFY statusChanged)

public:
    explicit CatalogService(QObject *parent = nullptr);

    bool isLoading() const { return m_loading; }
    QString status() const { return m_status; }
    QString lastUpdated() const;

    Q_INVOKABLE void load();          // keš ako je svež, inače mreža
    Q_INVOKABLE void refresh();       // uvek mreža

signals:
    void catalogReady(const FontList &fonts);
    void fetched();
    void loadingChanged();
    void statusChanged();

private:
    void fetchFromNetwork();
    void onReplyFinished(QNetworkReply *reply);
    void onFetchFailed(const QString &error);
    bool loadFromCache(bool allowStale);
    bool parseAndEmit(const QByteArray &json);
    void setLoading(bool v);
    void setStatus(const QString &s);

    QString cacheFilePath() const;

    QNetworkAccessManager *m_net = nullptr;
    QNetworkReply *m_reply = nullptr;
    bool m_loading = false;
    bool m_haveCatalog = false;
    QString m_status;
    QDateTime m_cacheTime;

    static constexpr int kCacheMaxAgeSecs = 24 * 60 * 60;
};
