#include "core/AppInfo.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QQmlApplicationEngine>
#include <QQuickStyle>

int main(int argc, char *argv[]) {
    // Use QApplication so desktop QStyle-backed Qt Quick Controls styles
    // (such as org.kde.desktop) and system palettes work seamlessly.
    QApplication app(argc, argv);
    QApplication::setApplicationName(QDebi::AppInfo::name());
    QApplication::setApplicationVersion(QDebi::AppInfo::version());
    QApplication::setOrganizationName(QStringLiteral("QDebi"));

    // Respect desktop style if configured; fall back to Fusion otherwise.
    if (qEnvironmentVariableIsEmpty("QT_QUICK_CONTROLS_STYLE")) {
        QQuickStyle::setStyle(QStringLiteral("Fusion"));
    }

    QCommandLineParser parser;
    parser.setApplicationDescription(QDebi::AppInfo::description());
    parser.addHelpOption();
    parser.addVersionOption();
    parser.addPositionalArgument(QStringLiteral("package"),
                                 QStringLiteral("Path to a local .deb package file."),
                                 QStringLiteral("[package.deb]"));
    parser.process(app);

    QQmlApplicationEngine engine;
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);

    engine.loadFromModule(QStringLiteral("QDebi"), QStringLiteral("Main"));

    return app.exec();
}
