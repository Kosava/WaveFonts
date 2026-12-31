#pragma once

#include <QFutureWatcher>
#include <QObject>
#include <QStringList>

// Proverava da li font zaista ima srpska slova (po glifovima, ne po imenu subseta).
class FontInspector : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString fontId READ fontId NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(bool latinChecked READ latinChecked NOTIFY changed)
    Q_PROPERTY(bool cyrillicChecked READ cyrillicChecked NOTIFY changed)
    Q_PROPERTY(bool latinOk READ latinOk NOTIFY changed)
    Q_PROPERTY(bool cyrillicOk READ cyrillicOk NOTIFY changed)
    Q_PROPERTY(QString latinMissing READ latinMissing NOTIFY changed)
    Q_PROPERTY(QString cyrillicMissing READ cyrillicMissing NOTIFY changed)
    Q_PROPERTY(bool downloadFailed READ downloadFailed NOTIFY changed)

public:
    explicit FontInspector(QObject *parent = nullptr);
    ~FontInspector() override;

    static QString serbianLatin();
    static QString serbianCyrillic();

    QString fontId() const { return m_fontId; }
    bool busy() const { return m_busy; }
    bool latinChecked() const { return m_latinChecked; }
    bool cyrillicChecked() const { return m_cyrChecked; }
    bool latinOk() const { return m_latinChecked && m_latinMissing.isEmpty(); }
    bool cyrillicOk() const { return m_cyrChecked && m_cyrMissing.isEmpty(); }
    QString latinMissing() const { return m_latinMissing; }
    QString cyrillicMissing() const { return m_cyrMissing; }
    bool downloadFailed() const { return m_downloadFailed; }

    // subsets: oni koje font ima (iz kataloga); proveravaju se samo relevantni
    Q_INVOKABLE void inspect(const QString &fontId, const QStringList &subsets,
                             int weight, const QString &style);

signals:
    void changed();

private:
    struct Result {
        quint64 generation = 0;
        bool latinChecked = false;
        bool cyrChecked = false;
        bool downloadFailed = false;
        QString latinMissing;
        QString cyrMissing;
    };

    QString m_fontId;
    bool m_busy = false;
    bool m_latinChecked = false;
    bool m_cyrChecked = false;
    bool m_downloadFailed = false;
    QString m_latinMissing;
    QString m_cyrMissing;
    quint64 m_generation = 0;
    QFutureWatcher<Result> m_watcher;
};
