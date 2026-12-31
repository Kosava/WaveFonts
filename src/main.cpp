#include "app/AppSettings.h"
#include "core/CatalogService.h"
#include "core/FontAssets.h"
#include "core/Installer.h"
#include "fonts/FontInspector.h"
#include "fonts/PreviewImageProvider.h"
#include "models/FontCatalogModel.h"
#include "models/FontFilterProxy.h"

#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("WaveFonts"));
    app.setOrganizationName(QStringLiteral("Wave"));
    app.setApplicationVersion(QStringLiteral(WAVEFONTS_VERSION));
    app.setDesktopFileName(QStringLiteral("wavefonts"));
    app.setWindowIcon(QIcon::fromTheme(QStringLiteral("wavefonts"),
                                       QIcon(QStringLiteral(":/data/wavefonts.svg"))));

    // Basic je jedini stil koji se pouzdano da potpuno prefarbati
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    qRegisterMetaType<FontList>("FontList");

    AppSettings settings;
    FontAssets assets;
    CatalogService catalog;
    FontCatalogModel catalogModel;
    FontFilterProxy proxy;
    FontInspector inspector;
    Installer installer;
    proxy.setSourceModel(&catalogModel);

    QObject::connect(&catalog, &CatalogService::catalogReady,
                     &catalogModel, &FontCatalogModel::setFonts);

    // uspešno osvežen katalog = mreža radi, pa probaj i prikaze koji nisu uspeli
    QObject::connect(&catalog, &CatalogService::fetched, &assets, &FontAssets::retryFailed);
    QObject::connect(&app, &QCoreApplication::aboutToQuit, &app, [] { FontAssets::beginShutdown(); });

    QQmlApplicationEngine engine;
    engine.addImageProvider(QStringLiteral("preview"), new PreviewImageProvider);

    QQmlContext *ctx = engine.rootContext();
    ctx->setContextProperty(QStringLiteral("appSettings"), &settings);
    ctx->setContextProperty(QStringLiteral("fontAssets"), &assets);
    ctx->setContextProperty(QStringLiteral("catalog"), &catalog);
    ctx->setContextProperty(QStringLiteral("catalogModel"), &catalogModel);
    ctx->setContextProperty(QStringLiteral("fontProxy"), &proxy);
    ctx->setContextProperty(QStringLiteral("inspector"), &inspector);
    ctx->setContextProperty(QStringLiteral("installer"), &installer);

    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed,
                     &app, [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);

    engine.load(QUrl(QStringLiteral("qrc:/qml/Main.qml")));
    if (engine.rootObjects().isEmpty())
        return 1;

    catalog.load();
    return app.exec();
}
