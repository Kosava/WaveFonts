#include "fonts/FontInspector.h"

#include "core/FontAssets.h"
#include "fonts/GlyphRenderer.h"

#include <QtConcurrent/QtConcurrentRun>

FontInspector::FontInspector(QObject *parent)
    : QObject(parent)
{
    connect(&m_watcher, &QFutureWatcher<Result>::finished, this, [this] {
        const Result r = m_watcher.result();
        if (r.generation != m_generation)
            return; // zastareo rezultat (korisnik je već otvorio drugi font)
        m_busy = false;
        m_latinChecked = r.latinChecked;
        m_cyrChecked = r.cyrChecked;
        m_downloadFailed = r.downloadFailed;
        m_latinMissing = r.latinMissing;
        m_cyrMissing = r.cyrMissing;
        emit changed();
    });
}

FontInspector::~FontInspector()
{
    FontAssets::beginShutdown();
    m_watcher.waitForFinished();
}

QString FontInspector::serbianLatin()
{
    return QStringLiteral("ABCČĆDĐEFGHIJKLMNOPRSŠTUVZŽabcčćdđefghijklmnoprsštuvzž");
}

QString FontInspector::serbianCyrillic()
{
    return QStringLiteral("АБВГДЂЕЖЗИЈКЛЉМНЊОПРСТЋУФХЦЧЏШ"
                          "абвгдђежзијклљмнњопрстћуфхцчџш");
}

void FontInspector::inspect(const QString &fontId, const QStringList &subsets,
                            int weight, const QString &style)
{
    const quint64 gen = ++m_generation;
    m_fontId = fontId;
    m_busy = true;
    m_latinChecked = false;
    m_cyrChecked = false;
    m_downloadFailed = false;
    m_latinMissing.clear();
    m_cyrMissing.clear();
    emit changed();

    static const QStringList relevant = { QStringLiteral("latin"),
                                          QStringLiteral("latin-ext"),
                                          QStringLiteral("cyrillic") };
    QStringList wanted;
    for (const QString &s : relevant)
        if (subsets.contains(s))
            wanted << s;

    m_watcher.setFuture(QtConcurrent::run([=]() -> Result {
        Result r;
        r.generation = gen;
        FontAssets *assets = FontAssets::instance();
        QStringList files;
        QStringList failed;
        for (const QString &s : wanted) {
            const FontAssets::File f = assets ? assets->fetchBlocking(fontId, s, weight, style)
                                              : FontAssets::File{};
            if (f.status == FontAssets::Status::Ok)
                files << f.path;
            else
                failed << s;
        }
        r.latinMissing = GlyphRenderer::missingChars(files, serbianLatin());
        r.cyrMissing = GlyphRenderer::missingChars(files, serbianCyrillic());

        // Ako fajl koji bi mogao da sadrži ta slova nije preuzet, rezultat je
        // nepoznat, a ne "fale slova".
        r.latinChecked = r.latinMissing.isEmpty()
                         || (!failed.contains(QStringLiteral("latin"))
                             && !failed.contains(QStringLiteral("latin-ext")));
        r.cyrChecked = r.cyrMissing.isEmpty() || !failed.contains(QStringLiteral("cyrillic"));
        r.downloadFailed = !failed.isEmpty();
        return r;
    }));
}
