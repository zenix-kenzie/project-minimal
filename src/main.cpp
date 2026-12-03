#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QFontDatabase>
#include <QQmlContext>
#include <QDebug>
#include <QDir>
#include <QStandardPaths>
#include <QUrl>

#include "database/DatabaseManager.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    app.setApplicationName("Project Minimal");
    app.setOrganizationName("ProjectMinimal");
    app.setApplicationVersion(QStringLiteral("0.0.1-Testing"));

    // Register bundled Ubuntu fonts.
    const QStringList fontFiles = {
        ":/fonts/assets/fonts/Ubuntu[wdth,wght].ttf",
        ":/fonts/assets/fonts/Ubuntu-Italic[wdth,wght].ttf",
        ":/fonts/assets/fonts/UbuntuMono[wght].ttf",
        ":/fonts/assets/fonts/UbuntuMono-Italic[wght].ttf",
        ":/fonts/assets/fonts/UbuntuSans[wdth,wght].ttf",
        ":/fonts/assets/fonts/UbuntuSans-Italic[wdth,wght].ttf",
        ":/fonts/assets/fonts/UbuntuSansMono[wght].ttf",
        ":/fonts/assets/fonts/UbuntuSansMono-Italic[wght].ttf"
    };

    for (const QString &fontFile : fontFiles) {
        int fontId = QFontDatabase::addApplicationFont(fontFile);

        if (fontId < 0) {
            qWarning() << "Failed to load font:" << fontFile;
        } else {
            qDebug() << "Loaded font:"
                     << QFontDatabase::applicationFontFamilies(fontId);
        }
    }

    // Prepare local application data directory.
    QString dataDirectory =
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);

    if (!QDir().mkpath(dataDirectory)) {
        qCritical() << "Could not create application data directory:"
                    << dataDirectory;
        return -1;
    }

    // Initialize local database.
    DatabaseManager database;

    QString databasePath = dataDirectory + "/project-minimal.db";

    if (!database.open(databasePath)) {
        qCritical() << "Database initialization failed:"
                    << database.lastError();
        return -1;
    }

    qDebug() << "Database opened successfully:" << databasePath;

    QQmlApplicationEngine engine;

        engine.rootContext()->setContextProperty("databaseManager", &database);
engine.load(QUrl(QStringLiteral("qrc:/ProjectMinimal/qml/Main.qml")));

    if (engine.rootObjects().isEmpty())
        return -1;

    return app.exec();
}
