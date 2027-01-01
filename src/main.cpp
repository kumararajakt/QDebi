#include "controller/PackageController.h"
#include "core/AppInfo.h"
#include "core/AptCliBackend.h"
#include "core/MockPackageBackend.h"

#include <QApplication>
#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>

#include <memory>

int main(int argc, char *argv[]) {
    // Use QApplication so desktop QStyle-backed Qt Quick Controls styles
    // (such as org.kde.desktop) and system palettes work seamlessly.
    QApplication app(argc, argv);
    QApplication::setApplicationName(QDebi::AppInfo::name());
    QApplication::setApplicationVersion(QDebi::AppInfo::version());
    QApplication::setOrganizationName(QStringLiteral("QDebi"));
    QApplication::setWindowIcon(QIcon::fromTheme(
        QStringLiteral("qdebi"),
        QIcon(QStringLiteral(":/data/icons/qdebi.svg"))));

    // Respect desktop style if configured; fall back to Fusion otherwise.
    if (qEnvironmentVariableIsEmpty("QT_QUICK_CONTROLS_STYLE")) {
        QQuickStyle::setStyle(QStringLiteral("Fusion"));
    }

    QCommandLineParser parser;
    parser.setApplicationDescription(QDebi::AppInfo::description());
    parser.addHelpOption();
    parser.addVersionOption();

    const QCommandLineOption mockOption(
        QStringLiteral("mock"),
        QStringLiteral("Use the mock package backend instead of system APT/dpkg."));
    const QCommandLineOption mockScenarioOption(
        QStringLiteral("mock-scenario"),
        QStringLiteral("Mock scenario: install, upgrade, reinstall, downgrade, missing-deps, fail, cancel."),
        QStringLiteral("scenario"),
        QStringLiteral("install"));

    parser.addOption(mockOption);
    parser.addOption(mockScenarioOption);
    parser.addPositionalArgument(QStringLiteral("package"),
                                 QStringLiteral("Path to a local .deb package file."),
                                 QStringLiteral("[package.deb]"));
    parser.process(app);

    std::unique_ptr<QDebi::IPackageBackend> backend;
    if (parser.isSet(mockOption) || parser.isSet(mockScenarioOption)) {
        const auto scenario = QDebi::MockPackageBackend::scenarioFromString(
            parser.value(mockScenarioOption));
        backend = std::make_unique<QDebi::MockPackageBackend>(scenario);
    } else {
        backend = std::make_unique<QDebi::AptCliBackend>();
    }

    QDebi::PackageController controller(backend.get());

    qmlRegisterUncreatableType<QDebi::PackageController>(
        "QDebi", 1, 0, "PackageController",
        QStringLiteral("PackageController is exposed as the 'packageController' context property."));

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("packageController"), &controller);

    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);

#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    engine.loadFromModule(QStringLiteral("QDebi"), QStringLiteral("Main"));
#else
    engine.load(QUrl(QStringLiteral("qrc:/QDebi/qml/Main.qml")));
#endif

    const QStringList args = parser.positionalArguments();
    if (!args.isEmpty()) {
        controller.openFile(args.first());
    }

    return app.exec();
}
