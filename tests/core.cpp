#include "app/AppSettings.h"
#include "models/FontCatalogModel.h"
#include "models/FontFilterProxy.h"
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
    CHECK(qputenv("XDG_CONFIG_HOME", home.path().toUtf8()));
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
    QCoreApplication::setOrganizationName("WaveTests");
    FontEntry first, second;
    first.id = "first";
    first.family = "First";
    second.id = "second";
    second.family = "Second";
    FontCatalogModel catalog;
    catalog.setFonts({first, second});
    FontFilterProxy proxy;
    proxy.setSourceModel(&catalog);
    {
        AppSettings settings;
        settings.setFavorites({"second", "system:First"});
    }
    AppSettings restored;
    CHECK(restored.favorites().size() == 2);
    proxy.filterFavorites(true, restored.favorites());
    CHECK(proxy.count() == 1);
    CHECK(proxy.index(0, 0).data(FontCatalogModel::IdRole).toString() == "second");
    proxy.setSearch("First");
    CHECK(proxy.count() == 0);
    proxy.filterFavorites(false, {});
    CHECK(proxy.count() == 1);
    proxy.resetFilters();
    CHECK(proxy.count() == 2);
    return 0;
}
