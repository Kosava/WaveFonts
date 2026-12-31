#include "fonts/GlyphRenderer.h"

#include <QGlyphRun>
#include <QPainter>
#include <QRawFont>

#include <algorithm>
#include <cmath>
#include <vector>

namespace GlyphRenderer {

namespace {

std::vector<QRawFont> loadFonts(const QStringList &files, qreal px)
{
    std::vector<QRawFont> fonts;
    fonts.reserve(files.size());
    for (const QString &f : files) {
        QRawFont rf(f, px);
        if (rf.isValid())
            fonts.push_back(std::move(rf));
    }
    return fonts;
}

int pickFont(const std::vector<QRawFont> &fonts, uint cp)
{
    for (size_t i = 0; i < fonts.size(); ++i)
        if (fonts[i].supportsCharacter(cp))
            return int(i);
    return -1;
}

// Jedan nacrtan znak
struct Glyph {
    int font = -1;          // -1 = tofu
    quint32 index = 0;
    qreal advance = 0;
    bool isSpace = false;
};

struct Line {
    int begin = 0;
    int end = 0;            // ne uključuje
};

} // namespace

QImage render(const Request &req)
{
    const qreal px = req.pixelSize * req.dpr;
    const std::vector<QRawFont> fonts = loadFonts(req.files, px);
    if (fonts.empty() || req.text.isEmpty())
        return {};

    const qreal tofuW = px * 0.55;

    // 1) podela na delove po fontu -> glifovi sa širinama
    std::vector<Glyph> glyphs;
    {
        QList<uint> cps = req.text.toUcs4();
        int i = 0;
        while (i < cps.size()) {
            uint cp = cps[i];
            if (cp == '\n' || cp == '\r' || cp == '\t')
                cp = ' ';
            int fi = pickFont(fonts, cp);
            if (fi < 0 && cp == ' ')
                fi = 0;

            // skupi uzastopne znakove istog fonta (zbog kerninga)
            QList<uint> run{ cp };
            int j = i + 1;
            while (j < cps.size()) {
                uint c2 = cps[j];
                if (c2 == '\n' || c2 == '\r' || c2 == '\t')
                    c2 = ' ';
                int f2 = pickFont(fonts, c2);
                if (f2 < 0 && c2 == ' ')
                    f2 = 0;
                if (f2 != fi)
                    break;
                run << c2;
                ++j;
            }

            if (fi < 0) {
                for (int k = 0; k < run.size(); ++k)
                    glyphs.push_back({ -1, 0, tofuW, false });
            } else {
                const QRawFont &f = fonts[size_t(fi)];
                QString s;
                for (uint c : std::as_const(run)) {
                    const char32_t c32 = char32_t(c);
                    s += QString::fromUcs4(&c32, 1);
                }
                const QList<quint32> idx = f.glyphIndexesForString(s);
                const QList<QPointF> adv = f.advancesForGlyphIndexes(idx, QRawFont::KernedAdvances);
                for (int k = 0; k < idx.size(); ++k) {
                    const bool space = k < run.size() && run[k] == ' ';
                    glyphs.push_back({ fi, idx[k], adv.value(k).x(), space });
                }
            }
            i = j;
        }
    }

    // 2) raspored u redove
    const qreal maxW = req.maxWidth * req.dpr;
    std::vector<Line> lines;
    {
        int start = 0;
        int lastSpace = -1;
        qreal x = 0;
        for (int i = 0; i < int(glyphs.size()); ++i) {
            const Glyph &g = glyphs[size_t(i)];
            if (g.isSpace)
                lastSpace = i;
            if (req.wrap && x + g.advance > maxW && i > start) {
                const int breakAt = (lastSpace > start) ? lastSpace : i;
                lines.push_back({ start, breakAt });
                start = (breakAt == lastSpace) ? breakAt + 1 : breakAt;
                lastSpace = -1;
                x = 0;
                for (int k = start; k <= i; ++k)
                    x += glyphs[size_t(k)].advance;
                if (int(lines.size()) >= req.maxLines)
                    break;
                continue;
            }
            x += g.advance;
        }
        if (int(lines.size()) < req.maxLines && start < int(glyphs.size()))
            lines.push_back({ start, int(glyphs.size()) });
    }

    // 3) metrika
    qreal ascent = 0, descent = 0;
    for (const QRawFont &f : fonts) {
        ascent = std::max(ascent, f.ascent());
        descent = std::max(descent, f.descent());
    }
    const qreal lineH = std::ceil((ascent + descent) * (lines.size() > 1 ? 1.12 : 1.0));

    qreal widest = 0;
    for (const Line &l : lines) {
        qreal w = 0;
        for (int i = l.begin; i < l.end; ++i)
            w += glyphs[size_t(i)].advance;
        widest = std::max(widest, w);
    }

    const int w = std::max(1, int(std::ceil(std::min(widest, maxW))) + 2);
    const int h = std::max(1, int(std::ceil(lineH * qreal(lines.size()))) + 2);

    QImage img(w, h, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::transparent);

    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::TextAntialiasing);

    QColor tofuColor = req.color;
    tofuColor.setAlphaF(0.45f);
    const QPen glyphPen(req.color);
    const QPen tofuPen(tofuColor, std::max<qreal>(1.0, req.dpr));

    // 4) crtanje: po redu, grupisano po fontu
    for (size_t li = 0; li < lines.size(); ++li) {
        const Line &l = lines[li];
        const qreal baseline = 1 + ascent + lineH * qreal(li);
        qreal x = 0;
        int i = l.begin;
        while (i < l.end) {
            const int fi = glyphs[size_t(i)].font;
            if (fi < 0) {
                p.setPen(tofuPen);
                p.drawRect(QRectF(x + tofuW * 0.12, baseline - ascent * 0.72,
                                  tofuW * 0.76, ascent * 0.72));
                x += glyphs[size_t(i)].advance;
                ++i;
                continue;
            }
            QList<quint32> idx;
            QList<QPointF> pos;
            const qreal runStart = x;
            while (i < l.end && glyphs[size_t(i)].font == fi) {
                idx << glyphs[size_t(i)].index;
                pos << QPointF(x - runStart, 0);
                x += glyphs[size_t(i)].advance;
                ++i;
            }
            QGlyphRun run;
            run.setRawFont(fonts[size_t(fi)]);
            run.setGlyphIndexes(idx);
            run.setPositions(pos);
            p.setPen(glyphPen);
            p.drawGlyphRun(QPointF(runStart, baseline), run);
        }
    }
    p.end();

    img.setDevicePixelRatio(req.dpr);
    return img;
}

QString missingChars(const QStringList &files, const QString &chars)
{
    const std::vector<QRawFont> fonts = loadFonts(files, 12);
    QString missing;
    for (uint cp : chars.toUcs4()) {
        if (pickFont(fonts, cp) < 0) {
            const char32_t c32 = char32_t(cp);
            missing += QString::fromUcs4(&c32, 1);
        }
    }
    return missing;
}

} // namespace GlyphRenderer
