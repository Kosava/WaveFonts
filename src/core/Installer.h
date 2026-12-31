#pragma once

#include <QDateTime>
#include <QHash>
#include <QObject>
#include <QQueue>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>

#include <optional>

class QNetworkAccessManager;
class QNetworkReply;

// Instalira cele (ne subset) fontove iz google/fonts repozitorijuma:
//   1) raw.githubusercontent.com/google/fonts/main/<ofl|apache|ufl>/<ime>/METADATA.pb
//   2) svi "filename:" fajlovi iz METADATA.pb + licenca
//   3) ~/.local/share/fonts/WaveFonts/<fontId>/  +  fc-cache
// Evidencija: ~/.local/share/wavefonts/installed.json
class Installer : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int revision READ revision NOTIFY revisionChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY revisionChanged)
    Q_PROPERTY(int pendingCount READ pendingCount NOTIFY revisionChanged)
    Q_PROPERTY(QString message READ message NOTIFY messageChanged)
    Q_PROPERTY(bool messageIsError READ messageIsError NOTIFY messageChanged)
    Q_PROPERTY(QVariantList installedList READ installedList NOTIFY installedChanged)

public:
    explicit Installer(QObject *parent = nullptr);
    ~Installer() override;

    static QString fontsRoot();     // ~/.local/share/fonts/WaveFonts
    static QString registryPath();  // ~/.local/share/wavefonts/installed.json

    int revision() const { return m_revision; }
    bool busy() const { return m_current.has_value(); }
    int pendingCount() const { return int(m_queue.size()) + (busy() ? 1 : 0); }
    QString message() const { return m_message; }
    bool messageIsError() const { return m_messageIsError; }
    QVariantList installedList() const;

    // font: { fontId, family, license, sourceType }
    Q_INVOKABLE bool canInstall(const QVariantMap &font) const;
    Q_INVOKABLE void install(const QVariantMap &font);
    Q_INVOKABLE void installMany(const QVariantList &fonts);
    Q_INVOKABLE void uninstall(const QString &fontId);
    Q_INVOKABLE void cancelPending();

    // "installed", "installing", "queued" ili ""
    Q_INVOKABLE QString stateOf(const QString &fontId) const;
    Q_INVOKABLE QStringList filesOf(const QString &fontId) const;
    Q_INVOKABLE void openFolder(const QString &fontId) const;

signals:
    void revisionChanged();
    void installedChanged();   // samo kad se promeni spisak instaliranih
    void messageChanged();
    void installed(const QString &fontId);
    void failed(const QString &fontId, const QString &error);

private:
    struct Record {
        QString id;
        QString family;
        QString license;
        QString repoPath;     // npr. "ofl/firacode"
        QStringList files;    // apsolutne putanje
        QDateTime installedAt;
    };

    struct Job {
        QString id;
        QString family;
        QString license;
        QStringList candidates;     // "ofl/firacode", "apache/firacode"...
        int candidateIndex = 0;
        QString repoPath;
        QStringList toDownload;     // imena fajlova u repou
        QStringList licenseFiles;
        QHash<QString, QByteArray> data;
        int pending = 0;
        bool failed = false;
    };

    void startNext();
    void finishBatch();
    void fetchMetadata();
    void onMetadata(QNetworkReply *reply);
    void downloadFiles();
    void onFile(QNetworkReply *reply, const QString &name, bool isLicense);
    void finalizeJob();
    void failJob(const QString &error);
    void runFcCache();

    QNetworkReply *get(const QString &repoRelPath);

    void loadRegistry();
    bool saveRegistry();
    void cleanLeftovers();
    void recoverFromDisk();
    void bump();
    void setMessage(const QString &m, bool error = false);

    static QString repoName(const QString &family);
    static QStringList candidateDirs(const QString &license, const QString &family);

    QNetworkAccessManager *m_net = nullptr;
    QHash<QString, Record> m_records;
    QQueue<Job> m_queue;
    std::optional<Job> m_current;
    QString m_message;
    bool m_messageIsError = false;
    int m_revision = 0;

    QStringList m_batchInstalled;                  // od poslednjeg praznog reda
    QList<QPair<QString, QString>> m_failures;     // familija, greška
    bool m_fontsDirty = false;                     // treba pokrenuti fc-cache
    bool m_registrySaved = true;
};
