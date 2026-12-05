#include <QCoreApplication>
#include <QGuiApplication>
#include <QQmlApplicationEngine>

#include <cstdlib>

/**
 * Sets the application identity before loading the desktop window.
 * A failure to create the QML window exits with a nonzero status.
 */
int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("aysommer"));
    QCoreApplication::setApplicationName(QStringLiteral("notick"));

    QQmlApplicationEngine engine;
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed,
                     &app, [] { QCoreApplication::exit(EXIT_FAILURE); },
                     Qt::QueuedConnection);
    engine.loadFromModule("Notick", "Main");

    return app.exec();
}
