#include "SystemConfigHelper.h"
#include "WelcomeBackend.h"

#include <QApplication>
#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QDir>
#include <QFileInfo>
#include <QIcon>
#include <QLocale>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QStandardPaths>
#include <QTimer>
#include <QUrl>
#include <algorithm>
#include <iostream>

int main(int argc, char *argv[]) {
    if (qEnvironmentVariableIsEmpty("QT_QUICK_CONTROLS_STYLE")) {
        QQuickStyle::setStyle(QStringLiteral("org.kde.desktop"));
    }

    QApplication app(argc, argv);
    QApplication::setOrganizationName(QStringLiteral("SirajOS"));
    QApplication::setApplicationName(QStringLiteral("siraj-welcome"));
    QApplication::setApplicationDisplayName(QStringLiteral("مركز ترحيب سراج"));
    QApplication::setApplicationVersion(QStringLiteral("1.0.0"));
    if (!QStandardPaths::locate(QStandardPaths::ApplicationsLocation,
                                QStringLiteral("org.sirajos.welcome.desktop")).isEmpty()) {
        QApplication::setDesktopFileName(QStringLiteral("org.sirajos.welcome"));
    }

    QIcon appIcon = QIcon::fromTheme(QStringLiteral("siraj-logo-icon"));
    if (appIcon.isNull()) {
        appIcon = QIcon(QStringLiteral(":/org/sirajos/welcome/assets/siraj-badge-blue.svg"));
    }
    QApplication::setWindowIcon(appIcon);

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Siraj OS 1.0 (Noor) Welcome Center"));
    parser.addHelpOption();
    parser.addVersionOption();

    QCommandLineOption autostartOpt(QStringLiteral("autostart"), QStringLiteral("Respect ShowOnStartup preference when launched at login."));
    QCommandLineOption stepOpt(QStringLiteral("step"), QStringLiteral("Open directly on wizard step (0..4)."), QStringLiteral("index"));
    QCommandLineOption langOpt(QStringLiteral("lang"), QStringLiteral("Temporarily override UI language (ar or en)."), QStringLiteral("code"));
    QCommandLineOption screenshotOpt(QStringLiteral("screenshot"), QStringLiteral("Render window to PNG path and exit (for verification)."), QStringLiteral("file"));
    parser.addOption(autostartOpt);
    parser.addOption(stepOpt);
    parser.addOption(langOpt);
    parser.addOption(screenshotOpt);
    parser.process(app);

    if (parser.isSet(autostartOpt)) {
        const auto state = SirajWelcome::SystemConfigHelper::loadWelcomeState(
            SirajWelcome::SystemConfigHelper::defaultWelcomeConfigPath(), QStringLiteral("ar"));
        if (!state.showOnStartup) {
            return 0;
        }
    }

    int stepOverride = -1;
    if (parser.isSet(stepOpt)) {
        bool ok = false;
        const int parsed = parser.value(stepOpt).toInt(&ok);
        if (ok) {
            stepOverride = std::clamp(parsed, 0, 4);
        }
    }

    QString devBrandingDir;
#ifdef SIRAJ_DEV_BRANDING_DIR
    if (QDir(QStringLiteral(SIRAJ_DEV_BRANDING_DIR)).exists()) {
        devBrandingDir = QStringLiteral(SIRAJ_DEV_BRANDING_DIR);
    }
#endif

    const bool ephemeral = parser.isSet(screenshotOpt) || parser.isSet(langOpt) || parser.isSet(stepOpt);
    SirajWelcome::WelcomeBackend backend(devBrandingDir, stepOverride, ephemeral);
    if (parser.isSet(langOpt)) {
        const QString l = parser.value(langOpt).trimmed().toLower();
        if (l == QStringLiteral("ar") || l == QStringLiteral("en")) {
            backend.setUiLanguage(l);
        }
    }

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("welcomeBackend"), &backend);

    const QUrl url(QStringLiteral("qrc:/org/sirajos/welcome/qml/Main.qml"));
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() {
            std::cerr << "siraj-welcome: failed to load QML root object.\n";
            QCoreApplication::exit(1);
        },
        Qt::QueuedConnection);
    engine.load(url);

    if (engine.rootObjects().isEmpty()) {
        return 1;
    }

    if (parser.isSet(screenshotOpt)) {
        const QString targetPng = parser.value(screenshotOpt);
        QObject *rootObj = engine.rootObjects().first();
        QTimer::singleShot(500, rootObj, [rootObj, targetPng]() {
            QVariant returned;
            QMetaObject::invokeMethod(rootObj, "grabAndSavePng",
                                      Q_RETURN_ARG(QVariant, returned),
                                      Q_ARG(QVariant, targetPng));
            QTimer::singleShot(450, qApp, &QCoreApplication::quit);
        });
    }

    return app.exec();
}
