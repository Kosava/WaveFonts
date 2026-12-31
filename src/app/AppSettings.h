#pragma once

#include <QObject>
#include <QSettings>

// Trajna podešavanja: ~/.config/Wave/WaveFonts.conf
class AppSettings : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool darkTheme READ darkTheme WRITE setDarkTheme NOTIFY darkThemeChanged)
    Q_PROPERTY(QString previewText READ previewText WRITE setPreviewText NOTIFY previewTextChanged)
    Q_PROPERTY(int previewSize READ previewSize WRITE setPreviewSize NOTIFY previewSizeChanged)

public:
    explicit AppSettings(QObject *parent = nullptr);

    bool darkTheme() const { return m_dark; }
    void setDarkTheme(bool v);

    QString previewText() const { return m_text; }
    void setPreviewText(const QString &t);

    int previewSize() const { return m_size; }
    void setPreviewSize(int s);

signals:
    void darkThemeChanged();
    void previewTextChanged();
    void previewSizeChanged();

private:
    QSettings m_s;
    bool m_dark = true;
    QString m_text;
    int m_size = 36;
};
