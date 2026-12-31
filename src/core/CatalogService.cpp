#include "core/CatalogService.h"
#include "core/Util.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSaveFile>
#include <QStandardPaths>
#include <QUrl>

namespace {
const QUrl kCatalogUrl(QStringLiteral("https://api.fontsource.org/v1/fonts"));
}

CatalogService::CatalogService(QObject *parent)
    : QObject(parent)
    , m_net(new QNetworkAccessManager(this))
{
}

QString CatalogService::cacheFilePath() const
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation)
                        + QStringLiteral("/wavefonts");
    QDir().mkpath(dir);
    return dir + QStringLiteral("/catalog.json");
}

QString CatalogService::lastUpdated() const
{
    if (!m_cacheTime.isValid())
        return {};
    return QLocale().toString(m_cacheTime.toLocalTime(), QLocale::ShortFormat);
}

void CatalogService::load()
{
    if (loadFromCache(false))
        return;
    fetchFromNetwork();
}

void CatalogService::refresh()
{
    fetchFromNetwork();
}

bool CatalogService::loadFromCache(bool allowStale)
{
    const QFileInfo fi(cacheFilePath());
    if (!fi.exists())
        return false;

    const qint64 age = fi.lastModified().secsTo(QDateTime::currentDateTime());
    // negativna starost = sat je pomeren, pa ni takav keš nije pouzdano svež
    if (!allowStale && (age > kCacheMaxAgeSecs || age < 0))
        return false;

    QFile f(fi.absoluteFilePath());
    if (!f.open(QIODevice::ReadOnly))
        return false;

    m_cacheTime = fi.lastModified();
    if (!parseAndEmit(f.readAll()))
        return false;

    setStatus(allowStale && age > kCacheMaxAgeSecs
                  ? tr("Offline – prikazan stari keš")
                  : tr("Katalog učitan iz keša"));
    return true;
}

void CatalogService::fetchFromNetwork()
{
    if (m_reply)
        return; // već traje

    QNetworkRequest req(kCatalogUrl);
    req.setHeader(QNetworkRequest::UserAgentHeader,
                  QStringLiteral("WaveFonts/" WAVEFONTS_VERSION));
    req.setRawHeader("Accept", "application/json");
    req.setTransferTimeout(30000);
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                     QNetworkRequest::NoLessSafeRedirectPolicy);

    setLoading(true);
    setStatus(tr("Preuzimam katalog…"));

    m_reply = m_net->get(req);
    connect(m_reply, &QNetworkReply::finished, this, [this] {
        QNetworkReply *r = m_reply;
        m_reply = nullptr;
        onReplyFinished(r);
    });
}

void CatalogService::onReplyFinished(QNetworkReply *reply)
{
    reply->deleteLater();
    setLoading(false);

    if (reply->error() != QNetworkReply::NoError) {
        onFetchFailed(reply->errorString());
        return;
    }

    const QByteArray data = reply->readAll();
    if (!parseAndEmit(data)) {
        onFetchFailed(tr("neispravan odgovor servera"));
        return;
    }

    QSaveFile f(cacheFilePath());
    if (f.open(QIODevice::WriteOnly)) {
        f.write(data);
        f.commit();
    }
    m_cacheTime = QDateTime::currentDateTime();
    setStatus(tr("Katalog osvežen"));
    emit fetched();
}

void CatalogService::onFetchFailed(const QString &error)
{
    // katalog je već na ekranu: ostaje tu, ali se greška ne krije
    if (m_haveCatalog)
        setStatus(tr("Osvežavanje nije uspelo: %1").arg(error));
    else if (!loadFromCache(true))
        setStatus(tr("Greška: %1").arg(error));
}

bool CatalogService::parseAndEmit(const QByteArray &json)
{
    QJsonParseError perr;
    const QJsonDocument doc = QJsonDocument::fromJson(json, &perr);
    if (perr.error != QJsonParseError::NoError || !doc.isArray())
        return false;

    const QJsonArray arr = doc.array();
    FontList fonts;
    fonts.reserve(arr.size());

    for (const QJsonValue &v : arr) {
        const QJsonObject o = v.toObject();
        FontEntry e;
        e.id           = o.value(QStringLiteral("id")).toString();
        e.family       = o.value(QStringLiteral("family")).toString();
        if (!Util::isSafeId(e.id) || e.family.isEmpty())
            continue;
        e.category     = o.value(QStringLiteral("category")).toString();
        e.license      = o.value(QStringLiteral("license")).toString();
        e.type         = o.value(QStringLiteral("type")).toString();
        e.lastModified = o.value(QStringLiteral("lastModified")).toString();
        e.variable     = o.value(QStringLiteral("variable")).toBool();
        e.defSubset    = o.value(QStringLiteral("defSubset")).toString();

        for (const QJsonValue &s : o.value(QStringLiteral("subsets")).toArray())
            e.subsets << s.toString();
        for (const QJsonValue &s : o.value(QStringLiteral("styles")).toArray())
            e.styles << s.toString();
        for (const QJsonValue &w : o.value(QStringLiteral("weights")).toArray())
            e.weights << w.toInt();

        if (e.styles.isEmpty())
            e.styles << QStringLiteral("normal");
        if (e.weights.isEmpty())
            e.weights << 400;

        fonts << std::move(e);
    }

    if (fonts.isEmpty())
        return false;

    m_haveCatalog = true;
    emit statusChanged(); // osveži lastUpdated
    emit catalogReady(fonts);
    return true;
}

void CatalogService::setLoading(bool v)
{
    if (m_loading == v)
        return;
    m_loading = v;
    emit loadingChanged();
}

void CatalogService::setStatus(const QString &s)
{
    m_status = s;
    emit statusChanged();
}
