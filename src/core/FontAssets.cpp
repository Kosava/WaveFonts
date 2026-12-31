#include "core/FontAssets.h"
#include "core/Util.h"

#include <QDeadlineTimer>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSaveFile>
#include <QStandardPaths>
#include <QThread>

#include <algorithm>
#include <chrono>

FontAssets *FontAssets::s_instance = nullptr;

std::atomic_bool FontAssets::s_shutdown{ false };

FontAssets::FontAssets(QObject *parent)
    : QObject(parent)
    , m_net(new QNetworkAccessManager(this))
{
    s_instance = this;
    m_retryTimer.setSingleShot(true);
    connect(&m_retryTimer, &QTimer::timeout, this, &FontAssets::retryFailed);
}

FontAssets::~FontAssets()
{
    // probudi sve koji još čekaju
    for (auto &list : m_waiters)
        for (auto &p : list)
            p->set_value(Status::Unavailable);
    s_instance = nullptr;
}

FontAssets *FontAssets::instance()
{
    return s_instance;
}

QString FontAssets::cacheRoot()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation)
           + QStringLiteral("/wavefonts/files");
}

QString FontAssets::localPath(const QString &id, const QString &subset, int weight, const QString &style)
{
    return QStringLiteral("%1/%2/%3-%4-%5.ttf")
        .arg(cacheRoot(), id, subset, QString::number(weight), style);
}

QUrl FontAssets::remoteUrl(const QString &id, const QString &subset, int weight, const QString &style)
{
    // isti obrazac koji vraća /v1/fonts/<id> u variants[w][style][subset].url.ttf
    return QUrl(QStringLiteral("https://cdn.jsdelivr.net/fontsource/fonts/%1@latest/%2-%3-%4.ttf")
                    .arg(id, subset, QString::number(weight), style));
}

void FontAssets::beginShutdown()
{
    s_shutdown = true;
}

FontAssets::File FontAssets::fetchBlocking(const QString &id, const QString &subset, int weight,
                                           const QString &style, const std::atomic_bool *cancelled,
                                           int timeoutMs)
{
    Q_ASSERT(QThread::currentThread() != thread());

    if (!Util::isSafeId(id) || !Util::isSafeId(subset) || !Util::isSafeId(style))
        return { Status::NotFound, {} };

    const QString path = localPath(id, subset, weight, style);
    if (QFileInfo::exists(path))
        return { Status::Ok, path };

    auto promise = std::make_shared<std::promise<Status>>();
    std::future<Status> fut = promise->get_future();
    const Job job{ path, remoteUrl(id, subset, weight, style) };

    QMetaObject::invokeMethod(this, [this, job, p = std::move(promise)] { enqueue(job, p); },
                              Qt::QueuedConnection);

    // Čeka se u malim koracima: kartica je možda već van ekrana, ili se program gasi
    QDeadlineTimer deadline(timeoutMs);
    while (fut.wait_for(std::chrono::milliseconds(40)) != std::future_status::ready) {
        if (s_shutdown || (cancelled && *cancelled) || deadline.hasExpired())
            return { Status::Unavailable, {} };
    }
    try {
        const Status st = fut.get();
        return { st, st == Status::Ok ? path : QString() };
    } catch (const std::future_error &) {
        return { Status::Unavailable, {} }; // zahtev odbačen pri gašenju
    }
}

void FontAssets::enqueue(const Job &job, const Promise &promise)
{
    if (QFileInfo::exists(job.path)) {
        promise->set_value(Status::Ok);
        return;
    }
    const auto failed = m_failed.constFind(job.path);
    if (failed != m_failed.constEnd()) {
        promise->set_value(*failed);
        return;
    }

    const bool alreadyQueued = m_waiters.contains(job.path);
    m_waiters[job.path].push_back(promise);
    if (alreadyQueued)
        return;

    m_queue.enqueue(job);
    startNext();
}

void FontAssets::startNext()
{
    while (m_active < kMaxParallel && !m_queue.isEmpty()) {
        const Job job = m_queue.dequeue();
        ++m_active;

        QNetworkRequest req(job.url);
        req.setHeader(QNetworkRequest::UserAgentHeader,
                      QStringLiteral("WaveFonts/" WAVEFONTS_VERSION));
        req.setTransferTimeout(25000);
        req.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);

        QNetworkReply *reply = m_net->get(req);
        connect(reply, &QNetworkReply::finished, this, [this, reply, path = job.path] {
            reply->deleteLater();
            --m_active;

            const int http = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            Status status = (http == 404 || http == 410) ? Status::NotFound : Status::Unavailable;
            if (reply->error() == QNetworkReply::NoError) {
                const QByteArray data = reply->readAll();
                if (Util::looksLikeFont(data)) {
                    QDir().mkpath(QFileInfo(path).absolutePath());
                    QSaveFile f(path);
                    if (f.open(QIODevice::WriteOnly)) {
                        f.write(data);
                        if (f.commit())
                            status = Status::Ok;
                    }
                }
            }
            finishJob(path, status);
            startNext();
        });
    }
}

void FontAssets::finishJob(const QString &path, Status status)
{
    if (status == Status::Ok) {
        m_retryDelayMs = kFirstRetryMs;
    } else {
        m_failed.insert(path, status);
        // 404 je konačan; prekid mreže nije, pa se posle pauze proba ponovo
        if (status == Status::Unavailable && !m_retryTimer.isActive()) {
            m_retryTimer.start(m_retryDelayMs);
            m_retryDelayMs = std::min(m_retryDelayMs * 2, kMaxRetryMs);
        }
    }

    const auto waiters = m_waiters.take(path);
    for (const auto &p : waiters)
        p->set_value(status);
}

void FontAssets::retryFailed()
{
    m_retryTimer.stop();
    const auto removed = m_failed.removeIf(
        [](const QHash<QString, Status>::iterator &it) { return it.value() == Status::Unavailable; });
    if (removed > 0)
        emit retryRequested();
}

qint64 FontAssets::cacheSizeBytes() const
{
    qint64 total = 0;
    QDirIterator it(cacheRoot(), QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        it.next();
        total += it.fileInfo().size();
    }
    return total;
}

void FontAssets::clearFileCache()
{
    QDir(cacheRoot()).removeRecursively();
    m_failed.clear();
}
