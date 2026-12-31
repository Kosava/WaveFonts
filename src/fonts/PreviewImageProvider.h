#pragma once

#include <QQuickAsyncImageProvider>
#include <QThreadPool>

// image://preview/<fontId>?w=400&s=normal&sub=latin,latin-ext&px=24&c=e6e8ee&dpr=1&mw=800&t=<tekst>
//
// Preuzima potrebne subset fajlove (ako nisu u kešu) i crta tekst u radnom threadu.
class PreviewImageProvider : public QQuickAsyncImageProvider
{
public:
    PreviewImageProvider();
    ~PreviewImageProvider() override;

    QQuickImageResponse *requestImageResponse(const QString &id, const QSize &requestedSize) override;

private:
    QThreadPool m_pool;
};
