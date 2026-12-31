#pragma once

#include <QHash>
#include <QObject>
#include <QQueue>
#include <QString>
#include <QTimer>
#include <QUrl>

#include <atomic>
#include <future>
#include <memory>
#include <vector>

class QNetworkAccessManager;

// Preuzima pojedinačne TTF fajlove (po subsetu) sa Fontsource CDN-a i kešira ih:
//   ~/.cache/wavefonts/files/<id>/<subset>-<weight>-<style>.ttf
//
// Živi u glavnom (GUI) threadu. fetchBlocking() se sme zvati iz bilo kog
// RADNOG threada (image provider, QtConcurrent) — nikad iz GUI threada.
class FontAssets : public QObject
{
    Q_OBJECT

public:
    enum class Status {
        Ok,
        NotFound,     // server kaže da fajl ne postoji (404)
        Unavailable   // mreža, server ili prekid: vredi probati ponovo
    };
    struct File {
        Status status = Status::Unavailable;
        QString path;
    };

    explicit FontAssets(QObject *parent = nullptr);
    ~FontAssets() override;

    static FontAssets *instance();

    // Odmah oslobađa sve threadove koji čekaju preuzimanje; zove se pri gašenju
    static void beginShutdown();

    static QString cacheRoot();
    static QString localPath(const QString &id, const QString &subset, int weight, const QString &style);
    static QUrl remoteUrl(const QString &id, const QString &subset, int weight, const QString &style);

    // Blokira radni thread dok fajl ne bude na disku, ili do prekida, gašenja ili isteka vremena.
    File fetchBlocking(const QString &id, const QString &subset, int weight, const QString &style,
                       const std::atomic_bool *cancelled = nullptr, int timeoutMs = 30000);

    // Zaboravlja mrežne greške, pa prikazi koji nisu uspeli mogu ponovo da se traže
    Q_INVOKABLE void retryFailed();

    Q_INVOKABLE qint64 cacheSizeBytes() const;
    Q_INVOKABLE void clearFileCache();

signals:
    void retryRequested();

private:
    struct Job {
        QString path;
        QUrl url;
    };
    using Promise = std::shared_ptr<std::promise<Status>>;

    void enqueue(const Job &job, const Promise &promise);
    void startNext();
    void finishJob(const QString &path, Status status);

    QNetworkAccessManager *m_net = nullptr;
    QQueue<Job> m_queue;
    QHash<QString, std::vector<Promise>> m_waiters; // path -> čekaoci
    QHash<QString, Status> m_failed;                 // da ne pokušavamo stalno isto
    QTimer m_retryTimer;
    int m_retryDelayMs = kFirstRetryMs;
    int m_active = 0;

    static constexpr int kMaxParallel = 6;
    static constexpr int kFirstRetryMs = 15000;
    static constexpr int kMaxRetryMs = 300000;
    static std::atomic_bool s_shutdown;
    static FontAssets *s_instance;
};
