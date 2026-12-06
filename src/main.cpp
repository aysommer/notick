#include "app/appsettings.h"
#include "searchworker.h"

#include <QCoreApplication>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>

#include <cstdlib>
#include <cstring>

/**
 * Sets the application identity before loading the desktop window.
 * A failure to create the QML window exits with a nonzero status.
 */
int main(int argc, char *argv[])
{
    if (argc == 5 && std::strcmp(argv[1], "--search-worker") == 0) {
        QCoreApplication app(argc, argv);
        const auto arguments = app.arguments();
        return runSearchWorker(arguments[2], arguments[3], arguments[4]);
    }

    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("aysommer"));
    QCoreApplication::setApplicationName(QStringLiteral("notick"));

    QQuickStyle::setStyle(QStringLiteral("Fusion"));
    QQmlApplicationEngine engine;
    auto *settings = engine.singletonInstance<AppSettings *>("Notick", "AppSettings");
    QObject::connect(settings, &AppSettings::languageModeChanged, &engine, &QQmlEngine::retranslate);
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed,
                     &app, [] { QCoreApplication::exit(EXIT_FAILURE); },
                     Qt::QueuedConnection);
    engine.loadFromModule("Notick", "Main");

    return app.exec();
}
