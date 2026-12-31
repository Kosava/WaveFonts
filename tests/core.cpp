#include "core/Installer.h"
#include "core/Util.h"
#include "fonts/FontInspector.h"

#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QTemporaryDir>

#define CHECK(expr) do { if (!(expr)) { qCritical("Failed: %s", #expr); return 1; } } while (false)

int main(int argc, char **argv)
{
    QTemporaryDir home;
    CHECK(home.isValid());
    CHECK(qputenv("XDG_DATA_HOME", home.path().toUtf8()));
    QGuiApplication app(argc, argv);
    QDir root(home.filePath("fonts/WaveFonts"));
    CHECK(root.mkpath(".demo.old"));
    CHECK(root.mkpath(".empty.old"));
    CHECK(root.mkpath("empty"));
    CHECK(root.mkpath(".unfinished.part"));
    QFile backup(root.filePath(".demo.old/marker"));
    CHECK(backup.open(QIODevice::WriteOnly));
    CHECK(backup.write("saved") == 5);
    backup.close();
    QFile obstacle(root.filePath("demo"));
    CHECK(obstacle.open(QIODevice::WriteOnly));
    obstacle.close();
    {
        Installer installer;
        CHECK(backup.exists());
        CHECK(obstacle.exists());
        CHECK(root.exists(".empty.old"));
        CHECK(!root.exists(".unfinished.part"));
    }
    CHECK(obstacle.remove());
    {
        Installer installer;
        QFile restored(root.filePath("demo/marker"));
        CHECK(restored.open(QIODevice::ReadOnly));
        CHECK(restored.readAll() == "saved");
        CHECK(!root.exists(".demo.old"));
    }
    CHECK(Util::isSafeId("roboto-mono"));
    CHECK(!Util::isSafeId("../demo"));
    const QString letters = FontInspector::serbianLatin();
    for (const QChar c : QStringLiteral("abcčćdđefghijklmnoprsštuvzž"))
        CHECK(letters.contains(c) && letters.contains(c.toUpper()));
    return 0;
}
