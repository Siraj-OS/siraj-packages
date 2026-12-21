#include "PrayerCalculator.h"
#include "SystemConfigHelper.h"

#include <KConfig>
#include <KConfigGroup>
#include <QDate>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QProcessEnvironment>
#include <QQmlApplicationEngine>
#include <QTemporaryDir>
#include <QtTest>

using namespace SirajWelcome;

class TestSirajWelcome : public QObject {
    Q_OBJECT

private Q_SLOTS:
    void testWelcomeStatePersistence() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString cfgPath = tmp.filePath(QStringLiteral("siraj-welcomerc"));

        // Defaults when missing
        WelcomeState initial = SystemConfigHelper::loadWelcomeState(cfgPath, QStringLiteral("ar"));
        QCOMPARE(initial.showOnStartup, true);
        QCOMPARE(initial.completed, false);
        QCOMPARE(initial.currentStep, 0);
        QCOMPARE(initial.uiLanguage, QStringLiteral("ar"));

        // Save and reload
        initial.showOnStartup = false;
        initial.completed = true;
        initial.currentStep = 4;
        initial.uiLanguage = QStringLiteral("en");
        initial.prayerApplied = true;
        QVERIFY(SystemConfigHelper::saveWelcomeState(cfgPath, initial));

        WelcomeState reloaded = SystemConfigHelper::loadWelcomeState(cfgPath, QStringLiteral("ar"));
        QCOMPARE(reloaded.showOnStartup, false);
        QCOMPARE(reloaded.completed, true);
        QCOMPARE(reloaded.currentStep, 4);
        QCOMPARE(reloaded.uiLanguage, QStringLiteral("en"));
        QCOMPARE(reloaded.prayerApplied, true);
    }

    void testLocaleAndKeyboardConfig() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString localePath = tmp.filePath(QStringLiteral("plasma-localerc"));
        const QString kxkbPath = tmp.filePath(QStringLiteral("kxkbrc"));

        QVERIFY(SystemConfigHelper::writeSystemLocale(localePath, QStringLiteral("ar")));
        QCOMPARE(SystemConfigHelper::readSystemLocale(localePath), QStringLiteral("ar_EG.UTF-8"));

        QVERIFY(SystemConfigHelper::writeSystemLocale(localePath, QStringLiteral("en")));
        QCOMPARE(SystemConfigHelper::readSystemLocale(localePath), QStringLiteral("en_US.UTF-8"));

        QVERIFY(SystemConfigHelper::writeKeyboardConfig(
            kxkbPath, QStringLiteral("us,ara"), QStringLiteral("grp:win_space_toggle")));
        const KeyboardState kb = SystemConfigHelper::readKeyboardConfig(kxkbPath);
        QCOMPARE(kb.layoutList, QStringLiteral("us,ara"));
        QCOMPARE(kb.presetId, QStringLiteral("ar_en_win_space"));
    }

    void testPrayerCalculatorAndCountryMethodMapping() {
        const PrayerTimesResult cairo = PrayerCalculator::calculate(
            QDate(2026, 12, 18), 30.0444, 31.2357, 2.0, 5, 0);
        QVERIFY(cairo.valid);
        QVERIFY(cairo.fajr < cairo.sunrise);
        QVERIFY(cairo.sunrise < cairo.dhuhr);
        QVERIFY(cairo.dhuhr < cairo.asr);
        QVERIFY(cairo.asr < cairo.maghrib);
        QVERIFY(cairo.maghrib < cairo.isha);

        const PrayerTimesResult invalid = PrayerCalculator::calculate(
            QDate(2026, 12, 18), 120.0, 31.2357, 2.0, 5, 0);
        QVERIFY(!invalid.valid);

        QCOMPARE(PrayerCalculator::methodIndexForCountry(QStringLiteral("Egypt")), 5);
        QCOMPARE(PrayerCalculator::methodIndexForCountry(QStringLiteral("Saudi Arabia")), 4);
        QCOMPARE(PrayerCalculator::methodIndexForCountry(QStringLiteral("Turkey")), 12);
        QCOMPARE(PrayerCalculator::methodIndexForCountry(QStringLiteral("Jordan")), 21);
    }

    void testPrayerWidgetConfigAndSafeScript() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString appletsPath = tmp.filePath(QStringLiteral("plasma-org.kde.plasma.desktop-appletsrc"));
        const QString welcomePath = tmp.filePath(QStringLiteral("siraj-welcomerc"));

        {
            KConfig cfg(appletsPath, KConfig::SimpleConfig);
            KConfigGroup applet = cfg.group(QStringLiteral("Containments"))
                                      .group(QStringLiteral("40"))
                                      .group(QStringLiteral("Applets"))
                                      .group(QStringLiteral("69"));
            applet.writeEntry(QStringLiteral("plugin"), QStringLiteral("com.github.mazen.salatprayertime"));
#if defined(SIRAJ_KF6CONFIG_MAJOR) && defined(SIRAJ_KF6CONFIG_MINOR) && \
    (SIRAJ_KF6CONFIG_MAJOR > 6 || (SIRAJ_KF6CONFIG_MAJOR == 6 && SIRAJ_KF6CONFIG_MINOR >= 33))
            cfg.syncNow();
#else
            cfg.sync();
#endif
        }

        PrayerWidgetConfig wcfg;
        wcfg.city = QStringLiteral("Makkah 'Test\"");
        wcfg.country = QStringLiteral("Saudi Arabia");
        wcfg.latitude = QStringLiteral("21.3891");
        wcfg.longitude = QStringLiteral("39.8579");
        wcfg.useCoordinates = true;
        wcfg.method = 4;
        wcfg.school = 0;
        wcfg.languageIndex = 1;

        QVERIFY(SystemConfigHelper::writePrayerWidgetConfig(appletsPath, welcomePath, wcfg));
        const PrayerWidgetConfig readBack = SystemConfigHelper::readPrayerWidgetConfig(appletsPath, welcomePath);
        QVERIFY(readBack.found);
        QCOMPARE(readBack.city, wcfg.city);
        QCOMPARE(readBack.method, 4);
        QCOMPARE(readBack.latitude, QStringLiteral("21.3891"));

        const QString js = SystemConfigHelper::buildPlasmaShellPrayerScript(wcfg, true);
        QVERIFY(js.contains(QStringLiteral("com.github.mazen.salatprayertime")));
        QVERIFY(js.contains(QStringLiteral("addIfMissing")));
    }

    void testFontScalingAndAppearanceScan() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString kdeGlobals = tmp.filePath(QStringLiteral("kdeglobals"));
        {
            KConfig cfg(kdeGlobals, KConfig::SimpleConfig);
            KConfigGroup g(&cfg, QStringLiteral("General"));
            g.writeEntry(QStringLiteral("ColorScheme"), QStringLiteral("SirajZumurrud"));
            g.writeEntry(QStringLiteral("font"), QStringLiteral("IBM Plex Sans,10,-1,5,400,0,0,0,0,0,0,0,0,0,0,1"));
#if defined(SIRAJ_KF6CONFIG_MAJOR) && defined(SIRAJ_KF6CONFIG_MINOR) && \
    (SIRAJ_KF6CONFIG_MAJOR > 6 || (SIRAJ_KF6CONFIG_MAJOR == 6 && SIRAJ_KF6CONFIG_MINOR >= 33))
            cfg.syncNow();
#else
            cfg.sync();
#endif
        }

        QVERIFY(SystemConfigHelper::writeFontPointSize(kdeGlobals, 12));
        const AppearanceState st = SystemConfigHelper::readAppearanceState(kdeGlobals);
        QCOMPARE(st.colorScheme, QStringLiteral("SirajZumurrud"));
        QCOMPARE(st.fontFamily, QStringLiteral("IBM Plex Sans"));
        QCOMPARE(st.fontPointSize, 12);

        const QString lafDir = tmp.filePath(QStringLiteral("look-and-feel"));
        const QString breezeSoftDir = QDir(lafDir).filePath(QStringLiteral("org.morzilla.breezeng.soft"));
        const QString zumurrudDir = QDir(lafDir).filePath(QStringLiteral("Zumurrud"));
        QDir().mkpath(breezeSoftDir);
        QDir().mkpath(zumurrudDir);
        QFile fSoft(QDir(breezeSoftDir).filePath(QStringLiteral("metadata.json")));
        QVERIFY(fSoft.open(QIODevice::WriteOnly));
        fSoft.write("{}\n");
        fSoft.close();
        QFile fZum(QDir(zumurrudDir).filePath(QStringLiteral("metadata.json")));
        QVERIFY(fZum.open(QIODevice::WriteOnly));
        fZum.write("{}\n");
        fZum.close();

        const auto lafs = SystemConfigHelper::scanLookAndFeels({lafDir});
        QCOMPARE(lafs.size(), 2);
        QCOMPARE(lafs.at(0).id, QStringLiteral("Zumurrud"));
        QCOMPARE(lafs.at(1).id, QStringLiteral("org.morzilla.breezeng.soft"));
        QCOMPARE(lafs.at(1).colorSchemeId, QStringLiteral("BreezeNG"));

        const QString schemesDir = tmp.filePath(QStringLiteral("color-schemes"));
        QDir().mkpath(schemesDir);
        QFile fScheme(QDir(schemesDir).filePath(QStringLiteral("BreezeNG.colors")));
        QVERIFY(fScheme.open(QIODevice::WriteOnly));
        fScheme.write("[General]\nName=Breeze NG\n[Colors:Window]\nBackgroundNormal=32,35,40\n");
        fScheme.close();
        const auto schemes = SystemConfigHelper::scanColorSchemes({schemesDir});
        QCOMPARE(schemes.size(), 1);
        QCOMPARE(schemes.at(0).id, QStringLiteral("BreezeNG"));
    }

    void testLiveSessionAndAppScan() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString conf = tmp.filePath(QStringLiteral("settings.conf"));
        const QString exec = tmp.filePath(QStringLiteral("siraj-calamares"));

        QVERIFY(!SystemConfigHelper::isLiveSession(conf, exec));

        QFile fConf(conf);
        QVERIFY(fConf.open(QIODevice::WriteOnly));
        fConf.write("---\n");
        fConf.close();

        QFile fExec(exec);
        QVERIFY(fExec.open(QIODevice::WriteOnly));
        fExec.write("#!/bin/sh\n");
        fExec.close();
        QVERIFY(fExec.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner));

        QVERIFY(SystemConfigHelper::isLiveSession(conf, exec));

        // Create mock desktop entry for siraj-terminal
        const QString appsDir = tmp.filePath(QStringLiteral("applications"));
        QDir().mkpath(appsDir);
        QFile fDesktop(QDir(appsDir).filePath(QStringLiteral("org.sirajos.terminal.desktop")));
        QVERIFY(fDesktop.open(QIODevice::WriteOnly));
        fDesktop.write("[Desktop Entry]\nName=Siraj Terminal\nIcon=utilities-terminal\n");
        fDesktop.close();

        const auto apps = SystemConfigHelper::scanCuratedApps(
            {appsDir}, {tmp.path()}, {QStringLiteral("breeze-ng")});
        bool foundTerm = false;
        bool foundDesktopNg = false;
        for (const auto &app : apps) {
            if (app.id == QStringLiteral("siraj-terminal")) {
                foundTerm = true;
                QVERIFY(app.installed);
            }
            if (app.id == QStringLiteral("desktop-ng")) {
                foundDesktopNg = true;
                QVERIFY(!app.installed); // Only breeze-ng is installed, not the full suite
                QCOMPARE(app.coprRepo, QStringLiteral("morzilla/desktop-ng"));
                QCOMPARE(app.installCommand,
                         QStringLiteral("sudo dnf copr enable morzilla/desktop-ng && sudo dnf install dolphin-ng breeze-ng kwin-ng dialog-ng ng-recent neoline-icons"));
            }
        }
        QVERIFY(foundTerm);
        QVERIFY(foundDesktopNg);

        const auto fullSuiteApps = SystemConfigHelper::scanCuratedApps(
            {appsDir}, {tmp.path()}, SystemConfigHelper::defaultRpmPackagesToCheck());
        bool desktopNgInstalled = false;
        for (const auto &app : fullSuiteApps) {
            if (app.id == QStringLiteral("desktop-ng")) {
                desktopNgInstalled = app.installed;
            }
        }
        QVERIFY(desktopNgInstalled);
        QVERIFY(SystemConfigHelper::buildCoprInstallCommand(
                    QStringLiteral("bad;repo"), {QStringLiteral("breeze-ng")}).isEmpty());
        QVERIFY(SystemConfigHelper::buildCoprInstallCommand(
                    QStringLiteral("morzilla/desktop-ng"), {QStringLiteral("breeze-ng && id")}).isEmpty());

        bool foundQuranWebApp = false;
        for (const auto &app : apps) {
            if (app.id == QStringLiteral("siraj-webapp-quran")) {
                foundQuranWebApp = true;
                QVERIFY(app.discoverPackage.isEmpty());
                QCOMPARE(app.webAppId, QStringLiteral("quran"));
                QCOMPARE(app.webAppUrl, QStringLiteral("https://quran.com/ar"));
                QVERIFY(app.installCommand.startsWith(QStringLiteral("siraj-webapp --install --id quran")));
            }
        }
        QVERIFY(foundQuranWebApp);
        QVERIFY(SystemConfigHelper::buildWebAppInstallCommand(
                    QStringLiteral("../bad"), QStringLiteral("https://quran.com/ar"),
                    QStringLiteral("Quran"), QString(), QString(), QString()).isEmpty());
        QVERIFY(SystemConfigHelper::buildWebAppInstallCommand(
                    QStringLiteral("quran"), QStringLiteral("javascript:alert(1)"),
                    QStringLiteral("Quran"), QString(), QString(), QString()).isEmpty());

        // End-to-end test of the standalone POSIX web app installer script in a temp XDG_DATA_HOME
        const QString fakeDataHome = tmp.filePath(QStringLiteral("xdg-data"));
        const QString fakeCacheHome = tmp.filePath(QStringLiteral("xdg-cache"));
        QProcess proc;
        QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
        env.insert(QStringLiteral("XDG_DATA_HOME"), fakeDataHome);
        env.insert(QStringLiteral("XDG_CACHE_HOME"), fakeCacheHome);
        proc.setProcessEnvironment(env);
        proc.start(QStringLiteral("/bin/sh"), {
            QStringLiteral("-c"),
            SystemConfigHelper::webAppInstallScript(),
            QStringLiteral("_"),
            QStringLiteral("quran"),
            QStringLiteral("Quran.com"),
            QStringLiteral("القرآن الكريم"),
            QStringLiteral("Read the Noble Quran"),
            QStringLiteral("قراءة القرآن الكريم"),
            QStringLiteral("https://quran.com/ar"),
            QStringLiteral("Network;Education;"),
            QStringLiteral("siraj-webapp-quran"),
        });
        QVERIFY(proc.waitForFinished(5000));
        QCOMPARE(proc.exitCode(), 0);
        const QString installedDesktop = QDir(fakeDataHome).filePath(QStringLiteral("applications/siraj-webapp-quran.desktop"));
        QVERIFY(QFileInfo::exists(installedDesktop));
        QFile fInstalled(installedDesktop);
        QVERIFY(fInstalled.open(QIODevice::ReadOnly));
        const QString content = QString::fromUtf8(fInstalled.readAll());
        QVERIFY(content.contains(QStringLiteral("Name=Quran.com")));
        QVERIFY(content.contains(QStringLiteral("https://quran.com/ar")));
        QVERIFY(content.contains(QStringLiteral("StartupWMClass=siraj-webapp-quran")));
    }
};

QTEST_MAIN(TestSirajWelcome)
#include "test_siraj_welcome.moc"
