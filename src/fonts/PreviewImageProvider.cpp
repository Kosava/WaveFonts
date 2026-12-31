#include "fonts/PreviewImageProvider.h"

#include "core/FontAssets.h"
#include "core/Installer.h"
#include "fonts/GlyphRenderer.h"

#include <QQuickTextureFactory>
#include <QFileInfo>
#include <QRunnable>
#include <QUrl>
#include <QUrlQuery>

#include <algorithm>
#include <atomic>

namespace {

struct PreviewParams {
    QString fontId;
    QStringList subsets;
    int weight = 400;
    QString style = QStringLiteral("normal");
    QStringList localFiles;
    GlyphRenderer::Request render;
};

// Lokalni fajlovi se primaju samo iz našeg foldera za fontove. Obe putanje su
// kanonske, da radi i kad je ~/.local ili ceo home simbolička veza.
bool allowedLocal(const QString &path)
{
    const QString root = QFileInfo(Installer::fontsRoot()).canonicalFilePath() + QLatin1Char('/');
    const QString abs = QFileInfo(path).canonicalFilePath();
    return !abs.isEmpty() && abs.startsWith(root);
}

PreviewParams parse(const QString &id)
{
    PreviewParams p;
    const qsizetype q = id.indexOf(QLatin1Char('?'));
    p.fontId = q < 0 ? id : id.left(q);
    if (q < 0)
        return p;

    const QUrlQuery query(id.mid(q + 1));
    auto val = [&](const char *key) {
        return query.queryItemValue(QLatin1String(key), QUrl::FullyDecoded);
    };

    p.weight = std::clamp(val("w").toInt(), 1, 1000);
    if (!val("s").isEmpty())
        p.style = val("s");
    p.render.wrap = val("wrap") == QLatin1String("1");
    // lokalni (instalirani) fajlovi: image://preview/local?files=a.ttf|b.ttf
    p.localFiles = val("files").split(QLatin1Char('|'), Qt::SkipEmptyParts);
    p.subsets = val("sub").split(QLatin1Char(','), Qt::SkipEmptyParts);
    if (p.subsets.isEmpty())
        p.subsets << QStringLiteral("latin");

    p.render.text = val("t");
    p.render.pixelSize = std::clamp(val("px").toDouble(), 6.0, 300.0);
    p.render.dpr = std::clamp(val("dpr").toDouble(), 1.0, 4.0);
    const int mw = val("mw").toInt();
    if (mw > 0)
        p.render.maxWidth = mw;
    const QString c = val("c");
    p.render.color = QColor(c.startsWith(QLatin1Char('#')) ? c : QLatin1Char('#') + c);
    if (!p.render.color.isValid())
        p.render.color = Qt::white;
    return p;
}

class PreviewResponse : public QQuickImageResponse, public QRunnable
{
public:
    explicit PreviewResponse(PreviewParams params)
        : m_params(std::move(params))
    {
        setAutoDelete(false);
    }

    QQuickTextureFactory *textureFactory() const override
    {
        return QQuickTextureFactory::textureFactoryForImage(m_image);
    }

    QString errorString() const override { return m_error; }

    void cancel() override { m_cancelled = true; }

    void run() override
    {
        FontAssets *assets = FontAssets::instance();
        if (!m_cancelled && !m_params.localFiles.isEmpty()) {
            QStringList files;
            for (const QString &f : std::as_const(m_params.localFiles))
                if (allowedLocal(f))
                    files << f;
            m_params.render.files = files;
            m_image = files.isEmpty() ? QImage() : GlyphRenderer::render(m_params.render);
            if (m_image.isNull())
                m_error = QStringLiteral("Lokalni font nije dostupan");
        } else if (!m_cancelled && assets) {
            QStringList files;
            bool unavailable = false;
            for (const QString &sub : std::as_const(m_params.subsets)) {
                if (m_cancelled)
                    break;
                const FontAssets::File f = assets->fetchBlocking(
                    m_params.fontId, sub, m_params.weight, m_params.style, &m_cancelled);
                if (f.status == FontAssets::Status::Ok)
                    files << f.path;
                else if (f.status == FontAssets::Status::Unavailable)
                    unavailable = true;
            }
            if (!m_cancelled) {
                // Ako deo fonta nije stigao zbog mreže, slova koja fale nisu dokaz da ih
                // font nema. Tada je bolje prijaviti grešku nego nacrtati kvadratiće.
                if (files.isEmpty()
                    || (unavailable
                        && !GlyphRenderer::missingChars(files, m_params.render.text).isEmpty())) {
                    m_error = QStringLiteral("Font nije dostupan");
                } else {
                    m_params.render.files = files;
                    m_image = GlyphRenderer::render(m_params.render);
                    if (m_image.isNull())
                        m_error = QStringLiteral("Prazan prikaz");
                }
            }
        }
        emit finished();
    }

private:
    PreviewParams m_params;
    QImage m_image;
    QString m_error;
    std::atomic_bool m_cancelled{ false };
};

} // namespace

PreviewImageProvider::PreviewImageProvider()
{
    // preuzimanje je ograničeno u FontAssets; ovde ograničavamo crtanje/čekanje
    m_pool.setMaxThreadCount(8);
}

PreviewImageProvider::~PreviewImageProvider()
{
    FontAssets::beginShutdown();
    m_pool.waitForDone();
}

QQuickImageResponse *PreviewImageProvider::requestImageResponse(const QString &id, const QSize &)
{
    auto *resp = new PreviewResponse(parse(id));
    m_pool.start(resp);
    return resp;
}
