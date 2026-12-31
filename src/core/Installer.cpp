#include "core/Installer.h"
#include "core/Util.h"

#include <QDesktopServices>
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
#include <QProcess>
#include <QRawFont>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QUrl>

#include <algorithm>

namespace {

const QString kRawBase = QStringLiteral("https://raw.githubusercontent.com/google/fonts/main/");

// Ime fajla iz METADATA.pb ne sme da izađe iz foldera
bool safeFileName(const QString &n)
{
    return !n.isEmpty() && !n.contains(QLatin1Char('/')) && !n.contains(QLatin1Char('\\'))
           && n != QLatin1String(".") && n != QLatin1String("..");
}

// Radni folderi počinju tačkom, pa ih fontconfig ne skenira
QString partDir(const QString &id) { return Installer::fontsRoot() + QStringLiteral("/.%1.part").arg(id); }
QString oldDir(const QString &id)  { return Installer::fontsRoot() + QStringLiteral("/.%1.old").arg(id); }

} // namespace

Installer::Installer(QObject *parent)
    : QObject(parent)
    , m_net(new QNetworkAccessManager(this))
{
    cleanLeftovers();
    loadRegistry();
    recoverFromDisk();
}

Installer::~Installer()
{
    // zatvaranje usred grupne instalacije: ono što je već instalirano mora biti vidljivo
    if (m_fontsDirty)
        runFcCache();
}

QString Installer::fontsRoot()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)
           + QStringLiteral("/fonts/WaveFonts");
}

QString Installer::registryPath()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)
           + QStringLiteral("/wavefonts/installed.json");
}

// "Fira Code" -> "firacode", "Roboto Slab" -> "robotoslab"
QString Installer::repoName(const QString &family)
{
    QString out;
    for (const QChar c : family.toLower())
        if (c.isLetterOrNumber() && c.unicode() < 128)
            out += c;
    return out;
}

QStringList Installer::candidateDirs(const QString &license, const QString &family)
{
    const QString name = repoName(family);
    QStringList order;
    const QString l = license.toLower();
    if (l.startsWith(QLatin1String("apache")))
        order = { QStringLiteral("apache"), QStringLiteral("ofl"), QStringLiteral("ufl") };
    else if (l.startsWith(QLatin1String("ufl")))
        order = { QStringLiteral("ufl"), QStringLiteral("ofl"), QStringLiteral("apache") };
    else
        order = { QStringLiteral("ofl"), QStringLiteral("apache"), QStringLiteral("ufl") };

    QStringList out;
    for (const QString &d : order)
        out << d + QLatin1Char('/') + name;
    return out;
}

// ------------------------------------------------------------------ javni API

bool Installer::canInstall(const QVariantMap &font) const
{
    // Za sada samo fontovi koji postoje u google/fonts repou
    return Util::isSafeId(font.value(QStringLiteral("fontId")).toString())
           && font.value(QStringLiteral("sourceType")).toString() == QLatin1String("google")
           && !repoName(font.value(QStringLiteral("family")).toString()).isEmpty();
}

void Installer::install(const QVariantMap &font)
{
    const QString id = font.value(QStringLiteral("fontId")).toString();
    if (id.isEmpty() || !stateOf(id).isEmpty())
        return;

    if (!canInstall(font)) {
        setMessage(tr("%1: za sada se instaliraju samo Google fontovi")
                       .arg(font.value(QStringLiteral("family")).toString()), true);
        return;
    }

    Job job;
    job.id = id;
    job.family = font.value(QStringLiteral("family")).toString();
    job.license = font.value(QStringLiteral("license")).toString();
    job.candidates = candidateDirs(job.license, job.family);
    m_queue.enqueue(job);
    bump();
    startNext();
}

void Installer::installMany(const QVariantList &fonts)
{
    int skipped = 0;
    for (const QVariant &v : fonts) {
        const QVariantMap m = v.toMap();
        if (!canInstall(m)) {
            ++skipped;
            continue;
        }
        install(m);
    }
    if (skipped > 0)
        setMessage(tr("Preskočeno %1 fontova koji nisu iz Google kataloga").arg(skipped), true);
}

void Installer::cancelPending()
{
    if (m_queue.isEmpty())
        return;
    m_queue.clear();
    bump();
    setMessage(tr("Red čekanja je očišćen"));
}

void Installer::uninstall(const QString &fontId)
{
    auto it = m_records.find(fontId);
    if (it == m_records.end() || !Util::isSafeId(fontId))
        return;

    const QString family = it->family;
    const QString dir = fontsRoot() + QLatin1Char('/') + fontId;
    if (QFileInfo(dir).isSymLink() || (QFileInfo(dir).isDir() && !QDir(dir).removeRecursively())) {
        setMessage(tr("Ne mogu da obrišem %1").arg(dir), true);
        return;
    }
    m_records.erase(it);
    m_fontsDirty = true;
    const bool saved = saveRegistry();
    emit installedChanged();
    bump();
    if (!m_current)
        runFcCache();
    if (saved)
        setMessage(tr("%1 je uklonjen").arg(family));
}

QString Installer::stateOf(const QString &fontId) const
{
    if (m_current && m_current->id == fontId)
        return QStringLiteral("installing");
    for (const Job &j : m_queue)
        if (j.id == fontId)
            return QStringLiteral("queued");
    if (m_records.contains(fontId))
        return QStringLiteral("installed");
    return {};
}

QStringList Installer::filesOf(const QString &fontId) const
{
    return m_records.value(fontId).files;
}

void Installer::openFolder(const QString &fontId) const
{
    const QString dir = fontId.isEmpty() ? fontsRoot() : fontsRoot() + QLatin1Char('/') + fontId;
    QDir().mkpath(dir);
    QDesktopServices::openUrl(QUrl::fromLocalFile(dir));
}

QVariantList Installer::installedList() const
{
    QList<Record> recs = m_records.values();
    std::sort(recs.begin(), recs.end(), [](const Record &a, const Record &b) {
        return a.family.compare(b.family, Qt::CaseInsensitive) < 0;
    });

    QVariantList out;
    for (const Record &r : std::as_const(recs)) {
        qint64 size = 0;
        for (const QString &f : r.files)
            size += QFileInfo(f).size();
        // za prikaz: prvo Regular, pa ostale uspravne, italic na kraju
        QStringList preview = r.files;
        auto rank = [](const QString &path) {
            const QString n = QFileInfo(path).fileName().toLower();
            int score = 0;
            if (n.contains(QLatin1String("italic")) || n.contains(QLatin1String("oblique")))
                score += 10;
            static const char *heavy[] = { "thin", "extralight", "light", "medium", "semibold",
                                           "bold", "extrabold", "black" };
            for (const char *h : heavy)
                if (n.contains(QLatin1String(h))) { score += 1; break; }
            return score;
        };
        std::stable_sort(preview.begin(), preview.end(),
                         [&](const QString &a, const QString &b) { return rank(a) < rank(b); });

        out << QVariantMap{
            { QStringLiteral("fontId"), r.id },
            { QStringLiteral("previewFiles"), preview },
            { QStringLiteral("family"), r.family },
            { QStringLiteral("license"), r.license },
            { QStringLiteral("repoPath"), r.repoPath },
            { QStringLiteral("files"), r.files },
            { QStringLiteral("fileCount"), r.files.size() },
            { QStringLiteral("sizeKb"), int(size / 1024) },
            { QStringLiteral("installedAt"),
              QLocale().toString(r.installedAt.toLocalTime(), QLocale::ShortFormat) },
        };
    }
    return out;
}

// ------------------------------------------------------------------ tok posla

QNetworkReply *Installer::get(const QString &repoRelPath)
{
    // putanja se kodira deo po deo: "[" i "]" u imenima variable fontova
    QStringList parts = repoRelPath.split(QLatin1Char('/'));
    for (QString &p : parts)
        p = QString::fromLatin1(QUrl::toPercentEncoding(p));

    QNetworkRequest req(QUrl(kRawBase + parts.join(QLatin1Char('/'))));
    req.setHeader(QNetworkRequest::UserAgentHeader,
                  QStringLiteral("WaveFonts/" WAVEFONTS_VERSION));
    req.setTransferTimeout(60000);
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                     QNetworkRequest::NoLessSafeRedirectPolicy);
    return m_net->get(req);
}

void Installer::startNext()
{
    if (m_current)
        return;
    if (m_queue.isEmpty()) {
        finishBatch();
        return;
    }
    m_current = m_queue.dequeue();
    bump();
    setMessage(tr("Instaliram %1…").arg(m_current->family));
    fetchMetadata();
}

// Red je prazan: osveži fontconfig jednom za celu grupu i prijavi ukupan ishod
void Installer::finishBatch()
{
    if (m_fontsDirty)
        runFcCache();

    if (m_failures.size() == 1 && m_batchInstalled.isEmpty()) {
        setMessage(m_failures.first().second, true);
    } else if (!m_failures.isEmpty()) {
        QStringList names;
        for (const auto &f : std::as_const(m_failures))
            names << f.first;
        setMessage(tr("Instalirano: %1, nije uspelo: %2 (%3)")
                       .arg(m_batchInstalled.size()).arg(m_failures.size())
                       .arg(names.join(QStringLiteral(", "))), true);
    } else if (!m_registrySaved) {
        setMessage(tr("Fontovi su instalirani, ali evidencija nije sačuvana: %1").arg(registryPath()), true);
    } else if (m_batchInstalled.size() == 1) {
        setMessage(tr("%1 je instaliran").arg(m_batchInstalled.first()));
    } else if (!m_batchInstalled.isEmpty()) {
        setMessage(tr("Instalirano fontova: %1").arg(m_batchInstalled.size()));
    }
    m_failures.clear();
    m_batchInstalled.clear();
}

void Installer::fetchMetadata()
{
    Job &job = *m_current;
    if (job.candidateIndex >= job.candidates.size()) {
        failJob(tr("%1 nije pronađen u google/fonts repou").arg(job.family));
        return;
    }
    QNetworkReply *r = get(job.candidates.at(job.candidateIndex) + QStringLiteral("/METADATA.pb"));
    connect(r, &QNetworkReply::finished, this, [this, r] { onMetadata(r); });
}

void Installer::onMetadata(QNetworkReply *reply)
{
    reply->deleteLater();
    if (!m_current)
        return;
    Job &job = *m_current;

    const int http = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (http == 404) {
        ++job.candidateIndex;
        fetchMetadata();
        return;
    }
    if (reply->error() != QNetworkReply::NoError) {
        failJob(reply->errorString());
        return;
    }

    const QString meta = QString::fromUtf8(reply->readAll());
    static const QRegularExpression reFile(QStringLiteral(R"re(^\s*filename:\s*"([^"]+)")re"),
                                           QRegularExpression::MultilineOption);
    QStringList files;
    auto it = reFile.globalMatch(meta);
    while (it.hasNext()) {
        const QString f = it.next().captured(1);
        if (safeFileName(f) && !files.contains(f))
            files << f;
    }
    if (files.isEmpty()) {
        failJob(tr("METADATA.pb za %1 ne navodi fajlove").arg(job.family));
        return;
    }

    job.repoPath = job.candidates.at(job.candidateIndex);
    job.toDownload = files;
    const QString lic = job.repoPath.section(QLatin1Char('/'), 0, 0);
    job.licenseFiles = { lic == QLatin1String("ofl") ? QStringLiteral("OFL.txt")
                         : lic == QLatin1String("ufl") ? QStringLiteral("UFL.txt")
                                                       : QStringLiteral("LICENSE.txt") };
    downloadFiles();
}

void Installer::downloadFiles()
{
    Job &job = *m_current;
    job.pending = int(job.toDownload.size() + job.licenseFiles.size());

    for (const QString &name : std::as_const(job.toDownload)) {
        QNetworkReply *r = get(job.repoPath + QLatin1Char('/') + name);
        connect(r, &QNetworkReply::finished, this, [this, r, name] { onFile(r, name, false); });
    }
    for (const QString &name : std::as_const(job.licenseFiles)) {
        QNetworkReply *r = get(job.repoPath + QLatin1Char('/') + name);
        connect(r, &QNetworkReply::finished, this, [this, r, name] { onFile(r, name, true); });
    }
}

void Installer::onFile(QNetworkReply *reply, const QString &name, bool isLicense)
{
    reply->deleteLater();
    if (!m_current)
        return;
    Job &job = *m_current;

    if (!job.failed) {
        if (reply->error() == QNetworkReply::NoError) {
            const QByteArray d = reply->readAll();
            if (isLicense || Util::looksLikeFont(d))
                job.data.insert(name, d);
            else
                job.failed = true;
        } else if (!isLicense) {
            // licenca je poželjna, ali nije obavezna
            job.failed = true;
        }
    }

    if (--job.pending > 0)
        return;

    if (job.failed)
        failJob(tr("Preuzimanje fajlova za %1 nije uspelo").arg(job.family));
    else
        finalizeJob();
}

void Installer::finalizeJob()
{
    const Job job = *m_current;
    const QString dir = fontsRoot() + QLatin1Char('/') + job.id;
    const QString tmp = partDir(job.id);
    const QString old = oldDir(job.id);

    // Ne prepisuj sačuvanu kopiju posle neuspešnog oporavka.
    if (QFileInfo(old).isSymLink() || QFileInfo::exists(old) || QFileInfo(dir).isSymLink()
        || (QFileInfo::exists(dir) && !QFileInfo(dir).isDir()) || QFileInfo(tmp).isSymLink()
        || !QDir(tmp).removeRecursively() || !QDir().mkpath(tmp)) {
        failJob(tr("Ne mogu da napravim %1").arg(tmp));
        return;
    }

    QStringList finalFiles;
    for (auto it = job.data.cbegin(); it != job.data.cend(); ++it) {
        QSaveFile f(tmp + QLatin1Char('/') + it.key());
        if (!f.open(QIODevice::WriteOnly) || f.write(it.value()) != it.value().size() || !f.commit()) {
            QDir(tmp).removeRecursively();
            failJob(tr("%1: greška pri upisu na disk").arg(job.family));
            return;
        }
        if (job.toDownload.contains(it.key()))
            finalFiles << dir + QLatin1Char('/') + it.key();
    }

    // Stara instalacija se sklanja, a briše tek kad je nova na svom mestu
    const bool hadOld = QFileInfo::exists(dir);
    if ((hadOld && !QDir().rename(dir, old)) || !QDir().rename(tmp, dir)) {
        if (hadOld && !QFileInfo::exists(dir))
            QDir().rename(old, dir);
        QDir(tmp).removeRecursively();
        failJob(tr("Ne mogu da premestim fajlove u %1").arg(dir));
        return;
    }
    QDir(old).removeRecursively();

    m_current.reset();
    m_fontsDirty = true;
    finalFiles.sort();
    m_records.insert(job.id, Record{ job.id, job.family, job.license, job.repoPath,
                                     finalFiles, QDateTime::currentDateTimeUtc() });
    saveRegistry();
    m_batchInstalled << job.family;

    emit installed(job.id);
    emit installedChanged();
    bump();
    startNext();
}

void Installer::failJob(const QString &error)
{
    const QString id = m_current->id;
    m_failures.append({ m_current->family, error });
    m_current.reset();
    emit failed(id, error);
    bump();
    startNext();
}

void Installer::runFcCache()
{
    // Odvojen proces: ne blokira UI i završava posao i ako se program odmah zatvori
    m_fontsDirty = false;
    QDir().mkpath(fontsRoot());
    QProcess::startDetached(QStringLiteral("fc-cache"), { QStringLiteral("-f"), fontsRoot() });
}

// ------------------------------------------------------------------ evidencija

void Installer::loadRegistry()
{
    QFile f(registryPath());
    if (!f.open(QIODevice::ReadOnly))
        return;
    QJsonParseError perr;
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &perr);
    if (perr.error != QJsonParseError::NoError || !doc.isArray()) {
        // oštećen fajl se čuva sa strane; spisak obnavlja recoverFromDisk()
        f.close();
        const QString bad = registryPath() + QStringLiteral(".broken");
        QFile::remove(bad);
        QFile::rename(registryPath(), bad);
        return;
    }
    const QJsonArray arr = doc.array();
    for (const QJsonValue &v : arr) {
        const QJsonObject o = v.toObject();
        Record r;
        r.id = o.value(QStringLiteral("id")).toString();
        r.family = o.value(QStringLiteral("family")).toString();
        r.license = o.value(QStringLiteral("license")).toString();
        r.repoPath = o.value(QStringLiteral("repoPath")).toString();
        r.installedAt = QDateTime::fromString(o.value(QStringLiteral("installedAt")).toString(),
                                              Qt::ISODate);
        for (const QJsonValue &fv : o.value(QStringLiteral("files")).toArray())
            r.files << fv.toString();

        // fajlovi obrisani ručno -> zapis se ignoriše
        const bool present = std::any_of(r.files.cbegin(), r.files.cend(),
                                         [](const QString &p) { return QFileInfo::exists(p); });
        if (Util::isSafeId(r.id) && present)
            m_records.insert(r.id, r);
    }
}

// Ostaci prekinute instalacije iz prethodnog pokretanja
void Installer::cleanLeftovers()
{
    QDir root(fontsRoot());
    const QStringList dirs = root.entryList({ QStringLiteral(".*.part"), QStringLiteral(".*.old") },
                                            QDir::Dirs | QDir::Hidden | QDir::NoDotAndDotDot);
    for (const QString &d : dirs) {
        const bool backup = d.endsWith(QLatin1String(".old"));
        const QString id = d.mid(1, d.size() - (backup ? 5 : 6));
        if (!Util::isSafeId(id) || QFileInfo(root.filePath(d)).isSymLink())
            continue;
        if (backup) {
            const QFileInfo target(root.filePath(id));
            if (!target.exists() && !target.isSymLink() && root.rename(d, id))
                continue;
            // Ako je vraćanje blokirano, ne nagađaj koja kopija je ispravna.
            setMessage(tr("Sačuvana rezervna kopija: %1").arg(root.filePath(d)), true);
            continue;
        }
        QDir(root.filePath(d)).removeRecursively();
    }
}

// Folderi koji postoje na disku a nema ih u evidenciji (izgubljen ili oštećen JSON)
void Installer::recoverFromDisk()
{
    const QDir root(fontsRoot());
    bool changed = false;
    const QStringList dirs = root.entryList(QDir::Dirs | QDir::NoDotAndDotDot | QDir::NoSymLinks);
    for (const QString &id : dirs) {
        if (m_records.contains(id) || !Util::isSafeId(id))
            continue;
        const QDir d(root.filePath(id));
        const QFileInfoList files = d.entryInfoList({ QStringLiteral("*.ttf"), QStringLiteral("*.otf"),
                                                      QStringLiteral("*.ttc") }, QDir::Files, QDir::Name);
        if (files.isEmpty())
            continue;
        Record r;
        r.id = id;
        for (const QFileInfo &fi : files)
            r.files << fi.absoluteFilePath();
        r.family = QRawFont(r.files.first(), 12).familyName();
        if (r.family.isEmpty())
            r.family = id;
        r.license = d.exists(QStringLiteral("OFL.txt")) ? QStringLiteral("OFL-1.1")
                    : d.exists(QStringLiteral("LICENSE.txt")) ? QStringLiteral("Apache-2.0")
                    : d.exists(QStringLiteral("UFL.txt")) ? QStringLiteral("UFL-1.0") : QString();
        r.installedAt = files.first().lastModified().toUTC();
        m_records.insert(id, r);
        changed = true;
    }
    if (changed)
        saveRegistry();
}

bool Installer::saveRegistry()
{
    QJsonArray arr;
    for (const Record &r : std::as_const(m_records)) {
        arr.append(QJsonObject{
            { QStringLiteral("id"), r.id },
            { QStringLiteral("family"), r.family },
            { QStringLiteral("license"), r.license },
            { QStringLiteral("repoPath"), r.repoPath },
            { QStringLiteral("installedAt"), r.installedAt.toString(Qt::ISODate) },
            { QStringLiteral("files"), QJsonArray::fromStringList(r.files) },
        });
    }
    QDir().mkpath(QFileInfo(registryPath()).absolutePath());
    QSaveFile f(registryPath());
    m_registrySaved = false;
    if (f.open(QIODevice::WriteOnly)) {
        f.write(QJsonDocument(arr).toJson(QJsonDocument::Indented));
        m_registrySaved = f.commit();
    }
    if (!m_registrySaved)
        setMessage(tr("Evidencija nije sačuvana: %1").arg(registryPath()), true);
    return m_registrySaved;
}

void Installer::bump()
{
    ++m_revision;
    emit revisionChanged();
}

void Installer::setMessage(const QString &m, bool error)
{
    m_message = m;
    m_messageIsError = error;
    emit messageChanged();
}
