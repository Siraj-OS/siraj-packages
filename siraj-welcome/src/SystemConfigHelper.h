#pragma once

#include <QList>
#include <QString>
#include <QStringList>
#include <QVariantList>

namespace SirajWelcome {

struct WelcomeState {
    bool showOnStartup = true;
    bool completed = false;
    int currentStep = 0;
    QString uiLanguage = QStringLiteral("ar");
    bool localeApplied = false;
    bool timezoneApplied = false;
    bool keyboardApplied = false;
    bool prayerApplied = false;
    bool appearanceApplied = false;
};

struct KeyboardState {
    QString layoutList = QStringLiteral("us,ara");
    QString options = QStringLiteral("grp:alt_shift_toggle");
    QString presetId = QStringLiteral("ar_en_alt_shift");
};

struct PrayerWidgetConfig {
    bool found = false;
    QString city;
    QString country;
    QString latitude;
    QString longitude;
    bool useCoordinates = true;
    int method = 3;
    int school = 0;
    int languageIndex = 1; // 0=en, 1=ar, 2=tr in siraj-prayertimeswidget
};

struct LookAndFeelInfo {
    QString id;
    QString nameAr;
    QString nameEn;
    QString descAr;
    QString descEn;
    QString colorSchemeId;
    QString iconTheme;
    bool isDark = true;
};

struct ColorSchemeInfo {
    QString id;
    QString nameAr;
    QString nameEn;
    QString backgroundHex;
    QString surfaceHex;
    QString accentHex;
    QString textHex;
    bool isDark = true;
};

struct WallpaperInfo {
    QString id;
    QString nameAr;
    QString nameEn;
    QString path;
};

struct AppearanceState {
    QString colorScheme = QStringLiteral("SirajZumurrud");
    QString lookAndFeel = QStringLiteral("Zumurrud");
    QString fontFamily = QStringLiteral("IBM Plex Sans");
    int fontPointSize = 10;
};

struct CuratedAppInfo {
    QString id;
    QString category; // "islamic", "productivity", "compat"
    QString nameAr;
    QString nameEn;
    QString descAr;
    QString descEn;
    QString iconName;
    QString fallbackIcon;
    QString desktopFilePath;
    QString fallbackCommand;
    QString discoverPackage;
    QString coprRepo;
    QStringList rpmPackages;
    QString webAppId;
    QString webAppUrl;
    QString webAppCategories;
    QString webAppIconResource;
    QString installCommand;
    bool installed = false;
};

class SystemConfigHelper {
public:
    static QString defaultWelcomeConfigPath();
    static QString defaultLocaleConfigPath();
    static QString defaultKeyboardConfigPath();
    static QString defaultKdeGlobalsPath();
    static QString defaultAppletsConfigPath();

    static WelcomeState loadWelcomeState(const QString &configPath, const QString &fallbackLang);
    static bool saveWelcomeState(const QString &configPath, const WelcomeState &state);

    static bool isLiveSession(const QString &calamaresConfPath = QStringLiteral("/etc/calamares/settings.conf"),
                              const QString &calamaresExecPath = QStringLiteral("/usr/bin/siraj-calamares"));

    static QString readSystemLocale(const QString &localercPath);
    static bool writeSystemLocale(const QString &localercPath, const QString &langCode);

    static KeyboardState readKeyboardConfig(const QString &kxkbrcPath);
    static bool writeKeyboardConfig(const QString &kxkbrcPath, const QString &layoutList, const QString &options);
    static QString presetIdForKeyboard(const QString &layoutList, const QString &options);
    static QVariantList keyboardPresetsVariant();

    static PrayerWidgetConfig readPrayerWidgetConfig(const QString &appletsRcPath, const QString &welcomeConfigPath);
    static bool writePrayerWidgetConfig(const QString &appletsRcPath,
                                        const QString &welcomeConfigPath,
                                        const PrayerWidgetConfig &cfg);
    static QString buildPlasmaShellPrayerScript(const PrayerWidgetConfig &cfg, bool addIfMissing);

    static QList<LookAndFeelInfo> scanLookAndFeels(const QStringList &searchDirs);
    static QList<ColorSchemeInfo> scanColorSchemes(const QStringList &searchDirs);
    static QList<WallpaperInfo> scanWallpapers(const QStringList &searchDirs);
    static AppearanceState readAppearanceState(const QString &kdeGlobalsPath);
    static bool writeFontPointSize(const QString &kdeGlobalsPath, int pointSize);

    static QStringList defaultDesktopDirs();
    static QStringList defaultRpmPackagesToCheck();
    static QStringList queryInstalledRpmPackages(const QStringList &packages);
    static QString buildCoprInstallCommand(const QString &coprRepo, const QStringList &packages);
    static QString coprInstallScript();
    static QString buildWebAppInstallCommand(const QString &webAppId,
                                             const QString &url,
                                             const QString &nameEn,
                                             const QString &nameAr,
                                             const QString &categories,
                                             const QString &iconName);
    static QString webAppInstallScript();
    static QList<CuratedAppInfo> scanCuratedApps(const QStringList &desktopDirs,
                                                 const QStringList &binDirs = {},
                                                 const QStringList &installedRpmPackages = {});
};

} // namespace SirajWelcome
