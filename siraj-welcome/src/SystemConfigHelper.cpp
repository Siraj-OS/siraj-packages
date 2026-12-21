#include "SystemConfigHelper.h"

#include <KConfig>
#include <KConfigGroup>
#include <QColor>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QRegularExpression>
#include <QSet>
#include <QStandardPaths>
#include <QTextStream>
#include <algorithm>

namespace SirajWelcome {

namespace {

bool syncKConfig(KConfig &cfg) {
#if defined(SIRAJ_KF6CONFIG_MAJOR) && defined(SIRAJ_KF6CONFIG_MINOR) && \
    (SIRAJ_KF6CONFIG_MAJOR > 6 || (SIRAJ_KF6CONFIG_MAJOR == 6 && SIRAJ_KF6CONFIG_MINOR >= 33))
    return cfg.syncNow();
#else
    return cfg.sync();
#endif
}

QString configDirPath() {
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
}

QString rgbStringToHex(const QString &rgb, const QString &fallback) {
    const QStringList parts = rgb.split(QLatin1Char(','));
    if (parts.size() < 3) {
        return fallback;
    }
    bool okR = false, okG = false, okB = false;
    const int r = parts[0].trimmed().toInt(&okR);
    const int g = parts[1].trimmed().toInt(&okG);
    const int b = parts[2].trimmed().toInt(&okB);
    if (!okR || !okG || !okB) {
        return fallback;
    }
    return QColor(std::clamp(r, 0, 255), std::clamp(g, 0, 255), std::clamp(b, 0, 255)).name(QColor::HexRgb);
}

QString updateFontSpecSize(const QString &spec, const QString &fallbackFamily, int pointSize) {
    const int clamped = std::clamp(pointSize, 7, 20);
    if (spec.trimmed().isEmpty()) {
        return QStringLiteral("%1,%2,-1,5,400,0,0,0,0,0,0,0,0,0,0,1").arg(fallbackFamily).arg(clamped);
    }
    QStringList parts = spec.split(QLatin1Char(','));
    if (parts.size() < 2) {
        return QStringLiteral("%1,%2,-1,5,400,0,0,0,0,0,0,0,0,0,0,1").arg(fallbackFamily).arg(clamped);
    }
    parts[1] = QString::number(clamped);
    return parts.join(QLatin1Char(','));
}

int parseFontPointSize(const QString &spec, int fallbackSize) {
    const QStringList parts = spec.split(QLatin1Char(','));
    if (parts.size() < 2) {
        return fallbackSize;
    }
    bool ok = false;
    const int pt = qRound(parts[1].trimmed().toDouble(&ok));
    return ok && pt >= 6 && pt <= 32 ? pt : fallbackSize;
}

QString parseFontFamily(const QString &spec, const QString &fallbackFamily) {
    const QStringList parts = spec.split(QLatin1Char(','));
    if (parts.isEmpty() || parts[0].trimmed().isEmpty()) {
        return fallbackFamily;
    }
    return parts[0].trimmed();
}

QString resolveDesktopFile(const QStringList &candidateDesktopIds, const QStringList &desktopDirs, QString *outIcon) {
    for (const QString &desktopId : candidateDesktopIds) {
        for (const QString &dir : desktopDirs) {
            const QString candidate = QDir(dir).filePath(desktopId);
            if (!QFileInfo::exists(candidate)) {
                continue;
            }
            if (outIcon) {
                QFile f(candidate);
                if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
                    QTextStream in(&f);
                    bool inDesktopEntry = false;
                    while (!in.atEnd()) {
                        const QString line = in.readLine().trimmed();
                        if (line.startsWith(QLatin1Char('['))) {
                            inDesktopEntry = (line == QStringLiteral("[Desktop Entry]"));
                            continue;
                        }
                        if (inDesktopEntry && line.startsWith(QStringLiteral("Icon="))) {
                            *outIcon = line.mid(5).trimmed();
                            break;
                        }
                    }
                }
            }
            return candidate;
        }
    }
    return {};
}

bool findExecutableInDirs(const QString &cmd, const QStringList &binDirs) {
    if (cmd.isEmpty()) {
        return false;
    }
    if (binDirs.isEmpty()) {
        return !QStandardPaths::findExecutable(cmd).isEmpty();
    }
    return !QStandardPaths::findExecutable(cmd, binDirs).isEmpty();
}

QString escapeForJsLiteral(const QByteArray &utf8Json) {
    QString s = QString::fromUtf8(utf8Json);
    s.replace(QChar(0x2028), QStringLiteral("\\u2028"));
    s.replace(QChar(0x2029), QStringLiteral("\\u2029"));
    return s;
}

bool isValidCoprRepo(const QString &repo) {
    static const QRegularExpression re(QStringLiteral("^[A-Za-z0-9._-]+/[A-Za-z0-9._-]+$"));
    return re.match(repo).hasMatch();
}

bool isValidRpmPackageName(const QString &pkg) {
    static const QRegularExpression re(QStringLiteral("^[A-Za-z0-9._+-]+$"));
    return re.match(pkg).hasMatch();
}

bool isValidWebAppId(const QString &id) {
    static const QRegularExpression re(QStringLiteral("^[A-Za-z0-9._-]+$"));
    return re.match(id).hasMatch();
}

bool isValidWebAppUrl(const QString &url) {
    if (url.isEmpty()) {
        return false;
    }
    static const QRegularExpression wsRe(QStringLiteral("[\\s\\x00-\\x1F\\x7F]"));
    if (wsRe.match(url).hasMatch()) {
        return false;
    }
    return url.startsWith(QStringLiteral("https://")) || url.startsWith(QStringLiteral("http://"));
}

QString shellQuoteSingle(const QString &value) {
    QString clean = value;
    clean.remove(QLatin1Char('\r'));
    clean.remove(QLatin1Char('\n'));
    clean.replace(QLatin1Char('\''), QStringLiteral("'\\''"));
    return QStringLiteral("'") + clean + QStringLiteral("'");
}

} // namespace

QString SystemConfigHelper::defaultWelcomeConfigPath() {
    return QDir(configDirPath()).filePath(QStringLiteral("siraj-welcomerc"));
}

QString SystemConfigHelper::defaultLocaleConfigPath() {
    return QDir(configDirPath()).filePath(QStringLiteral("plasma-localerc"));
}

QString SystemConfigHelper::defaultKeyboardConfigPath() {
    return QDir(configDirPath()).filePath(QStringLiteral("kxkbrc"));
}

QString SystemConfigHelper::defaultKdeGlobalsPath() {
    return QDir(configDirPath()).filePath(QStringLiteral("kdeglobals"));
}

QString SystemConfigHelper::defaultAppletsConfigPath() {
    return QDir(configDirPath()).filePath(QStringLiteral("plasma-org.kde.plasma.desktop-appletsrc"));
}

WelcomeState SystemConfigHelper::loadWelcomeState(const QString &configPath, const QString &fallbackLang) {
    WelcomeState st;
    st.uiLanguage = (fallbackLang == QStringLiteral("en")) ? QStringLiteral("en") : QStringLiteral("ar");

    if (!QFileInfo::exists(configPath)) {
        return st;
    }

    KConfig cfg(configPath, KConfig::SimpleConfig);
    KConfigGroup general(&cfg, QStringLiteral("General"));
    st.showOnStartup = general.readEntry(QStringLiteral("ShowOnStartup"), true);
    st.completed = general.readEntry(QStringLiteral("Completed"), false);
    st.currentStep = std::clamp(general.readEntry(QStringLiteral("CurrentStep"), 0), 0, 4);
    const QString lang = general.readEntry(QStringLiteral("UiLanguage"), st.uiLanguage);
    st.uiLanguage = (lang == QStringLiteral("en")) ? QStringLiteral("en") : QStringLiteral("ar");
    st.localeApplied = general.readEntry(QStringLiteral("LocaleApplied"), false);
    st.timezoneApplied = general.readEntry(QStringLiteral("TimezoneApplied"), false);
    st.keyboardApplied = general.readEntry(QStringLiteral("KeyboardApplied"), false);
    st.prayerApplied = general.readEntry(QStringLiteral("PrayerApplied"), false);
    st.appearanceApplied = general.readEntry(QStringLiteral("AppearanceApplied"), false);
    return st;
}

bool SystemConfigHelper::saveWelcomeState(const QString &configPath, const WelcomeState &state) {
    QFileInfo fi(configPath);
    QDir().mkpath(fi.absolutePath());

    KConfig cfg(configPath, KConfig::SimpleConfig);
    KConfigGroup general(&cfg, QStringLiteral("General"));
    general.writeEntry(QStringLiteral("ShowOnStartup"), state.showOnStartup);
    general.writeEntry(QStringLiteral("Completed"), state.completed);
    general.writeEntry(QStringLiteral("CurrentStep"), std::clamp(state.currentStep, 0, 4));
    general.writeEntry(QStringLiteral("UiLanguage"), state.uiLanguage == QStringLiteral("en") ? QStringLiteral("en") : QStringLiteral("ar"));
    general.writeEntry(QStringLiteral("LocaleApplied"), state.localeApplied);
    general.writeEntry(QStringLiteral("TimezoneApplied"), state.timezoneApplied);
    general.writeEntry(QStringLiteral("KeyboardApplied"), state.keyboardApplied);
    general.writeEntry(QStringLiteral("PrayerApplied"), state.prayerApplied);
    general.writeEntry(QStringLiteral("AppearanceApplied"), state.appearanceApplied);
    return syncKConfig(cfg);
}

bool SystemConfigHelper::isLiveSession(const QString &calamaresConfPath, const QString &calamaresExecPath) {
    const QFileInfo execInfo(calamaresExecPath);
    return QFileInfo::exists(calamaresConfPath) && execInfo.exists() && execInfo.isExecutable();
}

QString SystemConfigHelper::readSystemLocale(const QString &localercPath) {
    if (!QFileInfo::exists(localercPath)) {
        return QStringLiteral("ar_EG.UTF-8");
    }
    KConfig cfg(localercPath, KConfig::SimpleConfig);
    KConfigGroup formats(&cfg, QStringLiteral("Formats"));
    const QString lang = formats.readEntry(QStringLiteral("LANG"), QStringLiteral("ar_EG.UTF-8"));
    return lang.isEmpty() ? QStringLiteral("ar_EG.UTF-8") : lang;
}

bool SystemConfigHelper::writeSystemLocale(const QString &localercPath, const QString &langCode) {
    QFileInfo fi(localercPath);
    QDir().mkpath(fi.absolutePath());

    KConfig cfg(localercPath, KConfig::SimpleConfig);
    KConfigGroup formats(&cfg, QStringLiteral("Formats"));
    KConfigGroup translations(&cfg, QStringLiteral("Translations"));

    if (langCode == QStringLiteral("en")) {
        formats.writeEntry(QStringLiteral("LANG"), QStringLiteral("en_US.UTF-8"));
        formats.deleteEntry(QStringLiteral("LC_NUMERIC"));
        formats.deleteEntry(QStringLiteral("LC_MONETARY"));
        formats.deleteEntry(QStringLiteral("LC_MEASUREMENT"));
        formats.writeEntry(QStringLiteral("useDetailed"), false);
        translations.writeEntry(QStringLiteral("LANGUAGE"), QStringLiteral("en_US"));
    } else {
        formats.writeEntry(QStringLiteral("LANG"), QStringLiteral("ar_EG.UTF-8"));
        formats.writeEntry(QStringLiteral("LC_NUMERIC"), QStringLiteral("en_US.UTF-8"));
        formats.writeEntry(QStringLiteral("LC_MONETARY"), QStringLiteral("en_US.UTF-8"));
        formats.writeEntry(QStringLiteral("LC_MEASUREMENT"), QStringLiteral("en_US.UTF-8"));
        formats.writeEntry(QStringLiteral("useDetailed"), true);
        translations.writeEntry(QStringLiteral("LANGUAGE"), QStringLiteral("ar:en_US"));
    }
    return syncKConfig(cfg);
}

KeyboardState SystemConfigHelper::readKeyboardConfig(const QString &kxkbrcPath) {
    KeyboardState st;
    if (!QFileInfo::exists(kxkbrcPath)) {
        return st;
    }
    KConfig cfg(kxkbrcPath, KConfig::SimpleConfig);
    KConfigGroup layout(&cfg, QStringLiteral("Layout"));
    st.layoutList = layout.readEntry(QStringLiteral("LayoutList"), st.layoutList);
    st.options = layout.readEntry(QStringLiteral("Options"), st.options);
    st.presetId = presetIdForKeyboard(st.layoutList, st.options);
    return st;
}

bool SystemConfigHelper::writeKeyboardConfig(const QString &kxkbrcPath,
                                             const QString &layoutList,
                                             const QString &options) {
    QFileInfo fi(kxkbrcPath);
    QDir().mkpath(fi.absolutePath());

    KConfig cfg(kxkbrcPath, KConfig::SimpleConfig);
    KConfigGroup layout(&cfg, QStringLiteral("Layout"));
    layout.writeEntry(QStringLiteral("DisplayNames"), QStringLiteral(","));
    layout.writeEntry(QStringLiteral("LayoutList"), layoutList);
    layout.writeEntry(QStringLiteral("Options"), options);
    layout.writeEntry(QStringLiteral("ResetOldOptions"), true);
    layout.writeEntry(QStringLiteral("Use"), true);
    layout.writeEntry(QStringLiteral("VariantList"), QStringLiteral(","));
    return syncKConfig(cfg);
}

QString SystemConfigHelper::presetIdForKeyboard(const QString &layoutList, const QString &options) {
    const QString normLayout = layoutList.trimmed().toLower();
    const QString normOpt = options.trimmed().toLower();
    if (normLayout == QStringLiteral("us,ara") && normOpt.contains(QStringLiteral("grp:win_space_toggle"))) {
        return QStringLiteral("ar_en_win_space");
    }
    if (normLayout == QStringLiteral("us,ara")) {
        return QStringLiteral("ar_en_alt_shift");
    }
    if (normLayout == QStringLiteral("ara,us")) {
        return QStringLiteral("ara_primary_alt_shift");
    }
    if (normLayout == QStringLiteral("us")) {
        return QStringLiteral("en_only");
    }
    return QStringLiteral("custom");
}

QVariantList SystemConfigHelper::keyboardPresetsVariant() {
    return {
        QVariantMap{
            {QStringLiteral("id"), QStringLiteral("ar_en_alt_shift")},
            {QStringLiteral("layoutList"), QStringLiteral("us,ara")},
            {QStringLiteral("options"), QStringLiteral("grp:alt_shift_toggle")},
            {QStringLiteral("nameAr"), QStringLiteral("العربية والإنجليزية (التبديل بـ Alt + Shift)")},
            {QStringLiteral("nameEn"), QStringLiteral("English + Arabic (Toggle with Alt + Shift)")},
        },
        QVariantMap{
            {QStringLiteral("id"), QStringLiteral("ar_en_win_space")},
            {QStringLiteral("layoutList"), QStringLiteral("us,ara")},
            {QStringLiteral("options"), QStringLiteral("grp:win_space_toggle")},
            {QStringLiteral("nameAr"), QStringLiteral("العربية والإنجليزية (التبديل بـ Super + Space)")},
            {QStringLiteral("nameEn"), QStringLiteral("English + Arabic (Toggle with Super + Space)")},
        },
        QVariantMap{
            {QStringLiteral("id"), QStringLiteral("ara_primary_alt_shift")},
            {QStringLiteral("layoutList"), QStringLiteral("ara,us")},
            {QStringLiteral("options"), QStringLiteral("grp:alt_shift_toggle")},
            {QStringLiteral("nameAr"), QStringLiteral("العربية أولاً + الإنجليزية (Alt + Shift)")},
            {QStringLiteral("nameEn"), QStringLiteral("Arabic primary + English (Alt + Shift)")},
        },
        QVariantMap{
            {QStringLiteral("id"), QStringLiteral("en_only")},
            {QStringLiteral("layoutList"), QStringLiteral("us")},
            {QStringLiteral("options"), QString()},
            {QStringLiteral("nameAr"), QStringLiteral("الإنجليزية فقط (US)")},
            {QStringLiteral("nameEn"), QStringLiteral("English only (US)")},
        },
    };
}

PrayerWidgetConfig SystemConfigHelper::readPrayerWidgetConfig(const QString &appletsRcPath,
                                                              const QString &welcomeConfigPath) {
    PrayerWidgetConfig res;

    if (QFileInfo::exists(appletsRcPath)) {
        KConfig cfg(appletsRcPath, KConfig::SimpleConfig);
        KConfigGroup containments(&cfg, QStringLiteral("Containments"));
        const QStringList containmentIds = containments.groupList();
        for (const QString &cid : containmentIds) {
            KConfigGroup containment = containments.group(cid);
            KConfigGroup applets = containment.group(QStringLiteral("Applets"));
            const QStringList appletIds = applets.groupList();
            for (const QString &aid : appletIds) {
                KConfigGroup applet = applets.group(aid);
                if (applet.readEntry(QStringLiteral("plugin"), QString()) == QStringLiteral("com.github.mazen.salatprayertime")) {
                    res.found = true;
                    KConfigGroup general = applet.group(QStringLiteral("Configuration")).group(QStringLiteral("General"));
                    res.city = general.readEntry(QStringLiteral("city"), QString());
                    res.country = general.readEntry(QStringLiteral("country"), QString());
                    res.latitude = general.readEntry(QStringLiteral("latitude"), QString());
                    res.longitude = general.readEntry(QStringLiteral("longitude"), QString());
                    res.useCoordinates = general.readEntry(QStringLiteral("useCoordinates"), !res.latitude.isEmpty() && !res.longitude.isEmpty());
                    res.method = general.readEntry(QStringLiteral("method"), 3);
                    res.school = general.readEntry(QStringLiteral("school"), 0);
                    res.languageIndex = general.readEntry(QStringLiteral("languageIndex"), 1);
                    return res;
                }
            }
        }
    }

    if (QFileInfo::exists(welcomeConfigPath)) {
        KConfig wcfg(welcomeConfigPath, KConfig::SimpleConfig);
        KConfigGroup prayer(&wcfg, QStringLiteral("PrayerSetup"));
        if (prayer.exists()) {
            res.city = prayer.readEntry(QStringLiteral("City"), QString());
            res.country = prayer.readEntry(QStringLiteral("Country"), QString());
            res.latitude = prayer.readEntry(QStringLiteral("Latitude"), QString());
            res.longitude = prayer.readEntry(QStringLiteral("Longitude"), QString());
            res.useCoordinates = prayer.readEntry(QStringLiteral("UseCoordinates"), true);
            res.method = prayer.readEntry(QStringLiteral("Method"), 3);
            res.school = prayer.readEntry(QStringLiteral("School"), 0);
            res.languageIndex = prayer.readEntry(QStringLiteral("LanguageIndex"), 1);
        }
    }
    return res;
}

bool SystemConfigHelper::writePrayerWidgetConfig(const QString &appletsRcPath,
                                                 const QString &welcomeConfigPath,
                                                 const PrayerWidgetConfig &cfg) {
    // Save user's chosen prayer settings in siraj-welcomerc for resume/reference
    {
        QFileInfo fi(welcomeConfigPath);
        QDir().mkpath(fi.absolutePath());
        KConfig wcfg(welcomeConfigPath, KConfig::SimpleConfig);
        KConfigGroup prayer(&wcfg, QStringLiteral("PrayerSetup"));
        prayer.writeEntry(QStringLiteral("City"), cfg.city);
        prayer.writeEntry(QStringLiteral("Country"), cfg.country);
        prayer.writeEntry(QStringLiteral("Latitude"), cfg.latitude);
        prayer.writeEntry(QStringLiteral("Longitude"), cfg.longitude);
        prayer.writeEntry(QStringLiteral("UseCoordinates"), cfg.useCoordinates);
        prayer.writeEntry(QStringLiteral("Method"), cfg.method);
        prayer.writeEntry(QStringLiteral("School"), cfg.school);
        prayer.writeEntry(QStringLiteral("LanguageIndex"), cfg.languageIndex);
        syncKConfig(wcfg);
    }

    if (!QFileInfo::exists(appletsRcPath)) {
        return false;
    }

    KConfig appletsCfg(appletsRcPath, KConfig::SimpleConfig);
    KConfigGroup containments(&appletsCfg, QStringLiteral("Containments"));
    bool updatedAny = false;
    const QStringList containmentIds = containments.groupList();
    for (const QString &cid : containmentIds) {
        KConfigGroup containment = containments.group(cid);
        KConfigGroup applets = containment.group(QStringLiteral("Applets"));
        const QStringList appletIds = applets.groupList();
        for (const QString &aid : appletIds) {
            KConfigGroup applet = applets.group(aid);
            if (applet.readEntry(QStringLiteral("plugin"), QString()) == QStringLiteral("com.github.mazen.salatprayertime")) {
                KConfigGroup general = applet.group(QStringLiteral("Configuration")).group(QStringLiteral("General"));
                general.writeEntry(QStringLiteral("city"), cfg.city);
                general.writeEntry(QStringLiteral("country"), cfg.country);
                general.writeEntry(QStringLiteral("latitude"), cfg.latitude);
                general.writeEntry(QStringLiteral("longitude"), cfg.longitude);
                general.writeEntry(QStringLiteral("useCoordinates"), cfg.useCoordinates);
                general.writeEntry(QStringLiteral("method"), cfg.method);
                general.writeEntry(QStringLiteral("school"), cfg.school);
                general.writeEntry(QStringLiteral("languageIndex"), cfg.languageIndex);
                updatedAny = true;
            }
        }
    }
    if (updatedAny) {
        syncKConfig(appletsCfg);
    }
    return updatedAny;
}

QString SystemConfigHelper::buildPlasmaShellPrayerScript(const PrayerWidgetConfig &cfg, bool addIfMissing) {
    QJsonObject payload{
        {QStringLiteral("city"), cfg.city},
        {QStringLiteral("country"), cfg.country},
        {QStringLiteral("latitude"), cfg.latitude},
        {QStringLiteral("longitude"), cfg.longitude},
        {QStringLiteral("useCoordinates"), cfg.useCoordinates},
        {QStringLiteral("method"), cfg.method},
        {QStringLiteral("school"), cfg.school},
        {QStringLiteral("languageIndex"), cfg.languageIndex},
        {QStringLiteral("addIfMissing"), addIfMissing},
    };
    const QString jsonStr = escapeForJsLiteral(QJsonDocument(payload).toJson(QJsonDocument::Compact));

    return QStringLiteral(
        "var cfg = %1;\n"
        "var pluginId = 'com.github.mazen.salatprayertime';\n"
        "var updated = 0;\n"
        "function applyToWidget(w) {\n"
        "  w.currentConfigGroup = ['General'];\n"
        "  w.writeConfig('city', cfg.city);\n"
        "  w.writeConfig('country', cfg.country);\n"
        "  w.writeConfig('latitude', cfg.latitude);\n"
        "  w.writeConfig('longitude', cfg.longitude);\n"
        "  w.writeConfig('useCoordinates', cfg.useCoordinates);\n"
        "  w.writeConfig('method', cfg.method);\n"
        "  w.writeConfig('school', cfg.school);\n"
        "  w.writeConfig('languageIndex', cfg.languageIndex);\n"
        "  updated += 1;\n"
        "}\n"
        "var allPanels = panels();\n"
        "for (var i = 0; i < allPanels.length; ++i) {\n"
        "  var ws = allPanels[i].widgets();\n"
        "  for (var j = 0; j < ws.length; ++j) {\n"
        "    if (ws[j].type === pluginId) applyToWidget(ws[j]);\n"
        "  }\n"
        "}\n"
        "var allDesktops = desktops();\n"
        "for (var i = 0; i < allDesktops.length; ++i) {\n"
        "  var ws = allDesktops[i].widgets();\n"
        "  for (var j = 0; j < ws.length; ++j) {\n"
        "    if (ws[j].type === pluginId) applyToWidget(ws[j]);\n"
        "  }\n"
        "}\n"
        "if (updated === 0 && cfg.addIfMissing && allPanels.length > 0) {\n"
        "  var added = allPanels[0].addWidget(pluginId);\n"
        "  if (added) applyToWidget(added);\n"
        "}\n"
        "String(updated);\n").arg(jsonStr);
}

QList<LookAndFeelInfo> SystemConfigHelper::scanLookAndFeels(const QStringList &searchDirs) {
    struct LafMeta {
        const char *id;
        const char *nameAr;
        const char *nameEn;
        const char *descAr;
        const char *descEn;
        const char *colorSchemeId;
        const char *iconTheme;
        bool isDark;
    };
    static const LafMeta curated[] = {
        {
            "Zumurrud",
            "زمرد سراج (الافتراضي)", "Siraj Zumurrud (Default)",
            "Darkly + أيقونات Papirus-Dark", "Darkly + Papirus-Dark icons",
            "SirajZumurrud", "Papirus-Dark", true
        },
        {
            "org.morzilla.breezeng.soft",
            "Breeze NG Soft (داكن)", "Breeze NG Soft (Dark)",
            "ناعم وهادئ + NeoLine-White", "Soft look + NeoLine-White icons",
            "BreezeNG", "NeoLine-White", true
        },
        {
            "org.morzilla.breezeng.soft.light",
            "Breeze NG Soft (فاتح)", "Breeze NG Soft (Light)",
            "ناعم فاتح + أيقونات NeoLine", "Light soft look + NeoLine icons",
            "BreezeNGLight", "NeoLine", false
        },
        {
            "org.morzilla.breezeng.glass",
            "Breeze NG Glass (داكن)", "Breeze NG Glass (Dark)",
            "زجاجي داكن + NeoLine-White", "Dark glass look + NeoLine-White icons",
            "BreezeNG", "NeoLine-White", true
        },
        {
            "org.morzilla.breezeng.glass.light",
            "Breeze NG Glass (فاتح)", "Breeze NG Glass (Light)",
            "زجاجي فاتح + أيقونات NeoLine", "Light glass look + NeoLine icons",
            "BreezeNGLight", "NeoLine", false
        },
        {
            "org.morzilla.breezeng.aurora",
            "Breeze NG Aurora (داكن)", "Breeze NG Aurora (Dark)",
            "إضاءة Aurora + NeoLine-White", "Aurora glass + NeoLine-White icons",
            "BreezeNG", "NeoLine-White", true
        },
        {
            "org.morzilla.breezeng.aurora.light",
            "Breeze NG Aurora (فاتح)", "Breeze NG Aurora (Light)",
            "إضاءة فاتحة + أيقونات NeoLine", "Light Aurora + NeoLine icons",
            "BreezeNGLight", "NeoLine", false
        },
        {
            "org.morzilla.breezeng.aurora.code",
            "Breeze NG Aurora Code", "Breeze NG Aurora Code",
            "رمادي محايد للمبرمجين + NeoLine-White", "Neutral dark code look + NeoLine-White",
            "BreezeNGCode", "NeoLine-White", true
        },
        {
            "org.morzilla.breezeng.grey",
            "Breeze NG Grey", "Breeze NG Grey",
            "رمادي هادئ + أيقونات NeoLine", "Soft opaque grey + NeoLine icons",
            "BreezeNGGrey", "NeoLine", false
        },
    };

    QList<LookAndFeelInfo> result;
    QStringList seenIds;
    for (const auto &meta : curated) {
        const QString id = QString::fromUtf8(meta.id);
        for (const QString &dir : searchDirs) {
            const QString metaPath = QDir(dir).filePath(id + QStringLiteral("/metadata.json"));
            if (QFileInfo::exists(metaPath) && !seenIds.contains(id)) {
                seenIds.append(id);
                result.append(LookAndFeelInfo{
                    id,
                    QString::fromUtf8(meta.nameAr),
                    QString::fromUtf8(meta.nameEn),
                    QString::fromUtf8(meta.descAr),
                    QString::fromUtf8(meta.descEn),
                    QString::fromUtf8(meta.colorSchemeId),
                    QString::fromUtf8(meta.iconTheme),
                    meta.isDark,
                });
                break;
            }
        }
    }
    return result;
}

QList<ColorSchemeInfo> SystemConfigHelper::scanColorSchemes(const QStringList &searchDirs) {
    struct CuratedMeta {
        const char *id;
        const char *nameAr;
        const char *nameEn;
    };
    static const CuratedMeta curated[] = {
        {"SirajZumurrud", "زمرد سراج (داكن)", "Siraj Zumurrud (Dark)"},
        {"BreezeNG", "Breeze NG (داكن)", "Breeze NG (Dark)"},
        {"BreezeNGLight", "Breeze NG (فاتح)", "Breeze NG (Light)"},
        {"BreezeNGBlack", "Breeze NG (أسود)", "Breeze NG (Black)"},
        {"BreezeNGCode", "Breeze NG (كود)", "Breeze NG (Code)"},
        {"BreezeNGGrey", "Breeze NG (رمادي)", "Breeze NG (Grey)"},
        {"BreezeDark", "نسيم داكن (Breeze Dark)", "Breeze Dark"},
        {"BreezeLight", "نسيم فاتح (Breeze Light)", "Breeze Light"},
        {"BreezeClassic", "نسيم كلاسيكي (Breeze Classic)", "Breeze Classic"},
        {"Darkly", "داكن ناعم (Darkly)", "Darkly"},
    };

    QList<ColorSchemeInfo> result;
    QStringList seenIds;

    auto findSchemeFile = [&searchDirs](const QString &id) -> QString {
        for (const QString &dir : searchDirs) {
            const QString candidate = QDir(dir).filePath(id + QStringLiteral(".colors"));
            if (QFileInfo::exists(candidate)) {
                return candidate;
            }
        }
        return {};
    };

    auto parseScheme = [](const QString &id, const QString &filePath, const QString &nameAr, const QString &nameEn) -> ColorSchemeInfo {
        KConfig cfg(filePath, KConfig::SimpleConfig);
        KConfigGroup general(&cfg, QStringLiteral("General"));
        KConfigGroup win(&cfg, QStringLiteral("Colors:Window"));
        KConfigGroup view(&cfg, QStringLiteral("Colors:View"));
        KConfigGroup sel(&cfg, QStringLiteral("Colors:Selection"));

        const QString bgHex = rgbStringToHex(win.readEntry(QStringLiteral("BackgroundNormal"), QStringLiteral("34,34,34")), QStringLiteral("#222222"));
        const QString surfaceHex = rgbStringToHex(view.readEntry(QStringLiteral("BackgroundNormal"), QStringLiteral("44,44,44")), QStringLiteral("#2C2C2C"));
        QString accentRaw = general.readEntry(QStringLiteral("AccentColor"), QString());
        if (accentRaw.isEmpty()) {
            accentRaw = sel.readEntry(QStringLiteral("BackgroundNormal"), QStringLiteral("61,174,233"));
        }
        const QString accentHex = rgbStringToHex(accentRaw, QStringLiteral("#59CD90"));
        const QString textHex = rgbStringToHex(win.readEntry(QStringLiteral("ForegroundNormal"), QStringLiteral("239,240,241")), QStringLiteral("#EFF0F1"));
        const QColor bgCol(bgHex);
        const bool isDark = bgCol.lightness() < 128;

        const QString displayName = general.readEntry(QStringLiteral("Name"), id);
        return ColorSchemeInfo{
            id,
            nameAr.isEmpty() ? displayName : nameAr,
            nameEn.isEmpty() ? displayName : nameEn,
            bgHex,
            surfaceHex,
            accentHex,
            textHex,
            isDark,
        };
    };

    for (const auto &meta : curated) {
        const QString id = QString::fromUtf8(meta.id);
        const QString path = findSchemeFile(id);
        if (!path.isEmpty() && !seenIds.contains(id)) {
            seenIds.append(id);
            result.append(parseScheme(id, path, QString::fromUtf8(meta.nameAr), QString::fromUtf8(meta.nameEn)));
        }
    }

    return result;
}

QList<WallpaperInfo> SystemConfigHelper::scanWallpapers(const QStringList &searchDirs) {
    struct WallpaperMeta {
        const char *filename;
        const char *id;
        const char *nameAr;
        const char *nameEn;
    };
    static const WallpaperMeta known[] = {
        {"siraj-wallpaper-greenmoon.png", "greenmoon", "القمر الأخضر (الافتراضية)", "Green Moon (Default)"},
        {"siraj-wallpaper-masjid.png", "masjid", "المسجد", "Masjid"},
        {"siraj-wallpaper-pyramids.png", "pyramids", "الأهرامات", "Pyramids"},
    };

    QList<WallpaperInfo> result;
    QStringList seenIds;

    for (const auto &meta : known) {
        const QString fn = QString::fromUtf8(meta.filename);
        for (const QString &dir : searchDirs) {
            const QString candidate = QDir(dir).filePath(fn);
            if (QFileInfo::exists(candidate) && !seenIds.contains(QString::fromUtf8(meta.id))) {
                seenIds.append(QString::fromUtf8(meta.id));
                result.append(WallpaperInfo{
                    QString::fromUtf8(meta.id),
                    QString::fromUtf8(meta.nameAr),
                    QString::fromUtf8(meta.nameEn),
                    candidate,
                });
                break;
            }
        }
    }
    return result;
}

AppearanceState SystemConfigHelper::readAppearanceState(const QString &kdeGlobalsPath) {
    AppearanceState st;
    if (!QFileInfo::exists(kdeGlobalsPath)) {
        return st;
    }
    KConfig cfg(kdeGlobalsPath, KConfig::SimpleConfig);
    KConfigGroup general(&cfg, QStringLiteral("General"));
    KConfigGroup kde(&cfg, QStringLiteral("KDE"));
    st.colorScheme = general.readEntry(QStringLiteral("ColorScheme"), st.colorScheme);
    st.lookAndFeel = kde.readEntry(QStringLiteral("LookAndFeelPackage"), st.lookAndFeel);
    const QString fontSpec = general.readEntry(QStringLiteral("font"), QString());
    st.fontFamily = parseFontFamily(fontSpec, st.fontFamily);
    st.fontPointSize = parseFontPointSize(fontSpec, st.fontPointSize);
    return st;
}

bool SystemConfigHelper::writeFontPointSize(const QString &kdeGlobalsPath, int pointSize) {
    QFileInfo fi(kdeGlobalsPath);
    QDir().mkpath(fi.absolutePath());

    const int clamped = std::clamp(pointSize, 8, 16);
    const int smallPt = std::max(7, clamped - 2);

    KConfig cfg(kdeGlobalsPath, KConfig::SimpleConfig);
    KConfigGroup general(&cfg, QStringLiteral("General"));
    general.writeEntry(QStringLiteral("font"), updateFontSpecSize(general.readEntry(QStringLiteral("font"), QString()), QStringLiteral("IBM Plex Sans"), clamped));
    general.writeEntry(QStringLiteral("menuFont"), updateFontSpecSize(general.readEntry(QStringLiteral("menuFont"), QString()), QStringLiteral("IBM Plex Sans"), clamped));
    general.writeEntry(QStringLiteral("toolBarFont"), updateFontSpecSize(general.readEntry(QStringLiteral("toolBarFont"), QString()), QStringLiteral("IBM Plex Sans"), clamped));
    general.writeEntry(QStringLiteral("smallestReadableFont"), updateFontSpecSize(general.readEntry(QStringLiteral("smallestReadableFont"), QString()), QStringLiteral("IBM Plex Sans"), smallPt));
    general.writeEntry(QStringLiteral("fixed"), updateFontSpecSize(general.readEntry(QStringLiteral("fixed"), QString()), QStringLiteral("JetBrainsMono Nerd Font"), clamped));
    return syncKConfig(cfg);
}

QStringList SystemConfigHelper::defaultDesktopDirs() {
    QStringList dirs = QStandardPaths::standardLocations(QStandardPaths::ApplicationsLocation);
    const QStringList flatpakDirs = {
        QDir::homePath() + QStringLiteral("/.local/share/flatpak/exports/share/applications"),
        QStringLiteral("/var/lib/flatpak/exports/share/applications"),
    };
    for (const QString &d : flatpakDirs) {
        if (!dirs.contains(d)) {
            dirs.append(d);
        }
    }
    return dirs;
}

QString SystemConfigHelper::buildCoprInstallCommand(const QString &coprRepo, const QStringList &packages) {
    if (!isValidCoprRepo(coprRepo) || packages.isEmpty()) {
        return {};
    }
    for (const QString &pkg : packages) {
        if (!isValidRpmPackageName(pkg)) {
            return {};
        }
    }
    return QStringLiteral("sudo dnf copr enable %1 && sudo dnf install %2")
        .arg(coprRepo, packages.join(QLatin1Char(' ')));
}

QString SystemConfigHelper::coprInstallScript() {
    return QStringLiteral(
        "set -eu\n"
        "copr_repo=\"$1\"\n"
        "shift\n"
        "dnf_bin=\"$(command -v dnf5 || command -v dnf)\"\n"
        "repo_owner=\"${copr_repo%%/*}\"\n"
        "repo_name=\"${copr_repo#*/}\"\n"
        "repo_file=\"$(grep -Rls \"copr\\.fedorainfracloud\\.org/results/${repo_owner}/${repo_name}/\" /etc/yum.repos.d 2>/dev/null | head -n 1 || true)\"\n"
        "if [ -z \"${repo_file}\" ]; then\n"
        "  \"${dnf_bin}\" copr enable -y \"${copr_repo}\"\n"
        "elif grep -Eq '^[[:space:]]*enabled[[:space:]]*=[[:space:]]*0' \"${repo_file}\"; then\n"
        "  repo_id=\"$(sed -n 's/^\\[\\([^]]*\\)\\].*/\\1/p' \"${repo_file}\" | head -n 1)\"\n"
        "  if [ -n \"${repo_id}\" ]; then\n"
        "    \"${dnf_bin}\" install -y --enablerepo=\"${repo_id}\" \"$@\"\n"
        "    exit 0\n"
        "  fi\n"
        "fi\n"
        "\"${dnf_bin}\" install -y \"$@\"\n");
}

QStringList SystemConfigHelper::queryInstalledRpmPackages(const QStringList &packages) {
    if (packages.isEmpty() || QStandardPaths::findExecutable(QStringLiteral("rpm")).isEmpty()) {
        return {};
    }
    QStringList validPkgs;
    QSet<QString> wanted;
    for (const QString &pkg : packages) {
        if (isValidRpmPackageName(pkg) && !wanted.contains(pkg)) {
            validPkgs.append(pkg);
            wanted.insert(pkg);
        }
    }
    if (validPkgs.isEmpty()) {
        return {};
    }

    QProcess proc;
    QStringList args = {QStringLiteral("-q"), QStringLiteral("--qf"), QStringLiteral("%{NAME}\\n")};
    args.append(validPkgs);
    proc.start(QStringLiteral("rpm"), args);
    if (!proc.waitForFinished(3000)) {
        proc.kill();
        return {};
    }

    QStringList installed;
    const QString out = QString::fromUtf8(proc.readAllStandardOutput());
    for (const QString &rawLine : out.split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
        const QString name = rawLine.trimmed();
        if (wanted.contains(name) && !installed.contains(name)) {
            installed.append(name);
        }
    }
    return installed;
}

QStringList SystemConfigHelper::defaultRpmPackagesToCheck() {
    return {
        QStringLiteral("dolphin-ng"),
        QStringLiteral("breeze-ng"),
        QStringLiteral("kwin-ng"),
        QStringLiteral("dialog-ng"),
        QStringLiteral("ng-recent"),
        QStringLiteral("neoline-icons"),
    };
}

QString SystemConfigHelper::buildWebAppInstallCommand(const QString &webAppId,
                                                      const QString &url,
                                                      const QString &nameEn,
                                                      const QString &nameAr,
                                                      const QString &categories,
                                                      const QString &iconName) {
    if (!isValidWebAppId(webAppId) || !isValidWebAppUrl(url)) {
        return {};
    }
    QString cmd = QStringLiteral("siraj-webapp --install --id %1 --url %2")
                      .arg(webAppId, shellQuoteSingle(url));
    if (!nameEn.trimmed().isEmpty()) {
        cmd += QStringLiteral(" --name %1").arg(shellQuoteSingle(nameEn.trimmed()));
    }
    if (!nameAr.trimmed().isEmpty()) {
        cmd += QStringLiteral(" --name-ar %1").arg(shellQuoteSingle(nameAr.trimmed()));
    }
    if (!categories.trimmed().isEmpty()) {
        cmd += QStringLiteral(" --categories %1").arg(shellQuoteSingle(categories.trimmed()));
    }
    if (!iconName.trimmed().isEmpty()) {
        cmd += QStringLiteral(" --icon %1").arg(shellQuoteSingle(iconName.trimmed()));
    }
    return cmd;
}

QString SystemConfigHelper::webAppInstallScript() {
    return QStringLiteral(
        "set -eu\n"
        "app_id=\"$1\"\n"
        "app_name=\"$2\"\n"
        "app_name_ar=\"$3\"\n"
        "app_comment=\"$4\"\n"
        "app_comment_ar=\"$5\"\n"
        "app_url=\"$6\"\n"
        "app_categories=\"$7\"\n"
        "app_icon=\"$8\"\n"
        "app_class=\"siraj-webapp-${app_id}\"\n"
        "data_home=\"${XDG_DATA_HOME:-$HOME/.local/share}\"\n"
        "apps_dir=\"${data_home}/applications\"\n"
        "mkdir -p \"${apps_dir}\"\n"
        "escape_exec() {\n"
        "  printf '%s' \"$1\" | sed -e 's/%/%%/g' -e 's/\\\\/\\\\\\\\/g' -e 's/\"/\\\\\"/g' -e 's/\\$/\\\\$/g' -e 's/`/\\\\`/g'\n"
        "}\n"
        "write_gecko_profile() {\n"
        "  profile_dir=\"${data_home}/siraj-webapps/${app_id}\"\n"
        "  mkdir -p \"${profile_dir}/chrome\"\n"
        "  if [ -f /usr/share/siraj-webapp/userChrome.css ]; then\n"
        "    cp -f /usr/share/siraj-webapp/userChrome.css \"${profile_dir}/chrome/userChrome.css\"\n"
        "  elif [ ! -f \"${profile_dir}/chrome/userChrome.css\" ]; then\n"
        "    cat > \"${profile_dir}/chrome/userChrome.css\" << 'CSS_EOF'\n"
        "#TabsToolbar, #nav-bar, #PersonalToolbar, #titlebar > #toolbar-menubar {\n"
        "  visibility: collapse !important;\n"
        "  min-height: 0 !important;\n"
        "  max-height: 0 !important;\n"
        "  overflow: hidden !important;\n"
        "}\n"
        "#navigator-toolbox { border-bottom: none !important; }\n"
        "CSS_EOF\n"
        "  fi\n"
        "  if [ -f /usr/share/siraj-webapp/user.js ]; then\n"
        "    cp -f /usr/share/siraj-webapp/user.js \"${profile_dir}/user.js\"\n"
        "  elif [ ! -f \"${profile_dir}/user.js\" ]; then\n"
        "    cat > \"${profile_dir}/user.js\" << 'JS_EOF'\n"
        "user_pref(\"toolkit.legacyUserProfileCustomizations.stylesheets\", true);\n"
        "user_pref(\"browser.tabs.inTitlebar\", 0);\n"
        "user_pref(\"browser.shell.checkDefaultBrowser\", false);\n"
        "user_pref(\"browser.startup.homepage_override.mstone\", \"ignore\");\n"
        "user_pref(\"browser.sessionstore.resume_from_crash\", false);\n"
        "user_pref(\"browser.tabs.warnOnClose\", false);\n"
        "user_pref(\"trailhead.firstrun.didSeeAboutWelcome\", true);\n"
        "user_pref(\"datareporting.policy.firstRunURL\", \"\");\n"
        "JS_EOF\n"
        "  fi\n"
        "  printf '%s' \"${profile_dir}\"\n"
        "}\n"
        "exec_url=\"$(escape_exec \"${app_url}\")\"\n"
        "if command -v siraj-webapp >/dev/null 2>&1; then\n"
        "  exec_line=\"siraj-webapp --id ${app_id} --url \\\"${exec_url}\\\" --class ${app_class}\"\n"
        "elif command -v waterfox >/dev/null 2>&1; then\n"
        "  pdir=\"$(escape_exec \"$(write_gecko_profile)\")\"\n"
        "  exec_line=\"waterfox --no-remote --new-instance --profile \\\"${pdir}\\\" --class ${app_class} --name ${app_class} -- \\\"${exec_url}\\\"\"\n"
        "else\n"
        "  chromium_bin=\"\"\n"
        "  for b in chromium chromium-browser google-chrome brave-browser vivaldi microsoft-edge; do\n"
        "    if command -v \"$b\" >/dev/null 2>&1; then chromium_bin=\"$b\"; break; fi\n"
        "  done\n"
        "  if [ -n \"${chromium_bin}\" ]; then\n"
        "    exec_line=\"${chromium_bin} \\\"--app=${exec_url}\\\" --class=${app_class}\"\n"
        "  elif command -v firefox >/dev/null 2>&1; then\n"
        "    pdir=\"$(escape_exec \"$(write_gecko_profile)\")\"\n"
        "    exec_line=\"firefox --no-remote --new-instance --profile \\\"${pdir}\\\" --class ${app_class} --name ${app_class} --new-window \\\"${exec_url}\\\"\"\n"
        "  elif command -v xdg-open >/dev/null 2>&1; then\n"
        "    exec_line=\"xdg-open \\\"${exec_url}\\\"\"\n"
        "  else\n"
        "    echo \"No supported browser found to install web app\" >&2\n"
        "    exit 1\n"
        "  fi\n"
        "fi\n"
        "desktop_file=\"${apps_dir}/siraj-webapp-${app_id}.desktop\"\n"
        "tmp_file=\"$(mktemp \"${apps_dir}/.siraj-webapp-${app_id}.XXXXXX\")\"\n"
        "trap 'rm -f \"${tmp_file}\"' EXIT\n"
        "{\n"
        "  printf '[Desktop Entry]\\n'\n"
        "  printf 'Version=1.0\\n'\n"
        "  printf 'Type=Application\\n'\n"
        "  printf 'Name=%s\\n' \"$(printf '%s' \"${app_name}\" | tr -d '\\r\\n')\"\n"
        "  [ -n \"${app_name_ar}\" ] && printf 'Name[ar]=%s\\n' \"$(printf '%s' \"${app_name_ar}\" | tr -d '\\r\\n')\"\n"
        "  [ -n \"${app_comment}\" ] && printf 'Comment=%s\\n' \"$(printf '%s' \"${app_comment}\" | tr -d '\\r\\n')\"\n"
        "  [ -n \"${app_comment_ar}\" ] && printf 'Comment[ar]=%s\\n' \"$(printf '%s' \"${app_comment_ar}\" | tr -d '\\r\\n')\"\n"
        "  printf 'Exec=%s\\n' \"${exec_line}\"\n"
        "  printf 'Icon=%s\\n' \"$(printf '%s' \"${app_icon}\" | tr -d '\\r\\n')\"\n"
        "  printf 'Terminal=false\\n'\n"
        "  printf 'Categories=%s\\n' \"$(printf '%s' \"${app_categories}\" | tr -d '\\r\\n')\"\n"
        "  printf 'StartupNotify=true\\n'\n"
        "  printf 'StartupWMClass=%s\\n' \"${app_class}\"\n"
        "} > \"${tmp_file}\"\n"
        "chmod 0644 \"${tmp_file}\"\n"
        "mv -f \"${tmp_file}\" \"${desktop_file}\"\n"
        "trap - EXIT\n"
        "if command -v update-desktop-database >/dev/null 2>&1; then\n"
        "  update-desktop-database \"${apps_dir}\" >/dev/null 2>&1 || true\n"
        "fi\n"
        "if command -v kbuildsycoca6 >/dev/null 2>&1; then\n"
        "  kbuildsycoca6 --noincremental >/dev/null 2>&1 || true\n"
        "fi\n");
}

QList<CuratedAppInfo> SystemConfigHelper::scanCuratedApps(const QStringList &desktopDirs,
                                                           const QStringList &binDirs,
                                                           const QStringList &installedRpmPackages) {
    struct AppDef {
        const char *id;
        const char *category;
        const char *nameAr;
        const char *nameEn;
        const char *descAr;
        const char *descEn;
        const char *iconName;
        const char *fallbackIcon;
        QStringList desktopIds;
        const char *fallbackCmd;
        const char *discoverPkg;
        const char *coprRepo;
        QStringList rpmPackages;
        const char *webAppId;
        const char *webAppUrl;
        const char *webAppCategories;
        const char *webAppIconResource;
    };

    const QList<AppDef> defs = {
        {
            "siraj-terminal", "productivity",
            "طرفية سراج", "Siraj Terminal",
            "طرفية مسرّعة بالعتاد مع صدفة Fish وأوامر عربية ودعم BiDi.",
            "GPU-accelerated KDE terminal with Fish shell, Arabic commands, and BiDi.",
            "utilities-terminal", "utilities-terminal",
            {QStringLiteral("org.sirajos.terminal.desktop")},
            "siraj-terminal", "", "", {}, "", "", "", ""
        },
        {
            "waterfox", "productivity",
            "متصفح Waterfox", "Waterfox Browser",
            "متصفح ويب مضبوط بإضافات حجب الإعلانات والتصفية ومصحف المتصفح.",
            "Default browser pre-configured with uBlock Origin, SponsorBlock, HaramBlur, and Quran Tab.",
            "waterfox", "internet-web-browser",
            {QStringLiteral("waterfox.desktop")},
            "waterfox", "", "", {}, "", "", "", ""
        },
        {
            "kwi", "productivity",
            "طرفية Kwi", "Kwi Terminal",
            "طرفية كيدي اختيارية مبنية على Kitty.",
            "Optional KDE terminal powered by Kitty.",
            "org.kde.kwi", "utilities-terminal",
            {QStringLiteral("org.kde.kwi.desktop")},
            "kwi", "org.kde.kwi", "", {}, "", "", "", ""
        },
        {
            "telegram", "productivity",
            "تيليجرام", "Telegram Desktop",
            "تطبيق تيليجرام لسطح المكتب.",
            "Telegram messaging app for the desktop.",
            "org.telegram.desktop", "internet-chat",
            {QStringLiteral("org.telegram.desktop.desktop")},
            "telegram-desktop", "org.telegram.desktop", "", {}, "", "", "", ""
        },
        {
            "altaqwaa", "islamic",
            "تطبيق التقوى", "Altaqwaa",
            "تطبيق سطح مكتب متكامل لمواقيت الصلاة والمصحف والأذكار دون اتصال.",
            "Offline desktop companion for prayer times, Noble Quran, and Adhkar.",
            "org.altaqwaa.Altaqwaa", "qrc:/org/sirajos/welcome/assets/mosque.svg",
            {QStringLiteral("org.altaqwaa.Altaqwaa.desktop")},
            "", "org.altaqwaa.Altaqwaa", "", {}, "", "", "", ""
        },
        {
            "siraj-webapp-quran", "islamic",
            "القرآن الكريم", "Quran.com",
            "قراءة وتلاوة وتدبر القرآن الكريم كتطبيق ويب مستقل في نافذة هادئة.",
            "Read, listen, and study the Noble Quran in a distraction-free desktop window.",
            "siraj-webapp-quran", "qrc:/org/sirajos/welcome/assets/siraj-webapp-quran.png",
            {QStringLiteral("siraj-webapp-quran.desktop")},
            "", "", "", {},
            "quran", "https://quran.com/ar", "Network;Education;",
            ":/org/sirajos/welcome/assets/siraj-webapp-quran.png"
        },
        {
            "siraj-webapp-qaf", "islamic",
            "مساعد قاف AI", "Qaf AI",
            "مساعد بحثي إسلامي ذكي مدعوم بالكتب والمصادر الإسلامية الموثوقة.",
            "Islamic research assistant grounded in authentic Islamic books.",
            "siraj-webapp-qaf", "qrc:/org/sirajos/welcome/assets/siraj-webapp-qaf.png",
            {QStringLiteral("siraj-webapp-qaf.desktop")},
            "", "", "", {},
            "qaf", "https://qaf.ai/", "Network;Education;",
            ":/org/sirajos/welcome/assets/siraj-webapp-qaf.png"
        },
        {
            "siraj-webapp-freequraneducation", "islamic",
            "تعليم القرآن الحر", "Free Quran Education",
            "دروس مرئية وتدبر للقرآن الكريم كتطبيق مستقل عبر متصفح النظام.",
            "Visual Quran education and tafsir lessons in an isolated web app window.",
            "siraj-webapp-freequraneducation", "qrc:/org/sirajos/welcome/assets/siraj-webapp-freequraneducation.png",
            {QStringLiteral("siraj-webapp-freequraneducation.desktop")},
            "", "", "", {},
            "freequraneducation", "https://www.youtube.com/@FreeQuranEducation/videos", "Network;AudioVideo;Education;",
            ":/org/sirajos/welcome/assets/siraj-webapp-freequraneducation.png"
        },
        {
            "vscodium", "productivity",
            "محرر الأكواد VSCodium", "VSCodium",
            "محرر برمجة مفتوح المصدر متاح للتثبيت من Discover.",
            "Open-source code editor available to install from Discover.",
            "vscodium", "accessories-text-editor",
            {QStringLiteral("com.vscodium.codium.desktop"), QStringLiteral("codium.desktop"), QStringLiteral("com.visualstudio.CodeOSS.desktop")},
            "codium", "com.vscodium.codium", "", {}, "", "", "", ""
        },
        {
            "libreoffice", "productivity",
            "مكتب LibreOffice", "LibreOffice Writer",
            "حزمة مكتبية متكاملة للمستندات والجداول والعروض مع دعم كامل للعربية.",
            "Full office suite for documents, spreadsheets, and slides with Arabic language pack.",
            "libreoffice-writer", "x-office-document",
            {QStringLiteral("org.libreoffice.LibreOffice.desktop"), QStringLiteral("libreoffice-writer.desktop")},
            "libreoffice", "org.libreoffice.LibreOffice", "", {}, "", "", "", ""
        },
        {
            "drion", "compat",
            "تطبيقات أندرويد (Drion)", "Drion Android Apps",
            "تشغيل وإدارة تطبيقات أندرويد بسلاسة على سطح مكتب سراج.",
            "Run and manage Android applications cleanly on your Siraj desktop.",
            "io.actinis.drion.launcher", "smartphone",
            {QStringLiteral("io.actinis.drion.launcher.desktop")},
            "", "io.actinis.drion.launcher", "", {}, "", "", "", ""
        },
        {
            "artcraft", "compat",
            "ArtCraft", "ArtCraft Launcher",
            "مشغّل اختياري لأدوات ArtCraft.",
            "Optional launcher for ArtCraft tools.",
            "ai.storyteller.artcraft-launcher", "applications-graphics",
            {QStringLiteral("ai.storyteller.artcraft-launcher.desktop")},
            "", "ai.storyteller.artcraft-launcher", "", {}, "", "", "", ""
        },
        {
            "bottles", "compat",
            "برامج ويندوز (Bottles)", "Bottles (Windows Apps)",
            "تشغيل برامج وتطبيقات ويندوز ببيئة معزولة مع طبقات التوافق.",
            "Run Windows applications in clean prefixes powered by Wine and DXVK.",
            "com.usebottles.bottles", "application-x-ms-dos-executable",
            {QStringLiteral("com.usebottles.bottles.desktop")},
            "", "com.usebottles.bottles", "", {}, "", "", "", ""
        },
        {
            "haruna", "productivity",
            "مشغل الوسائط Haruna", "Haruna Media Player",
            "مشغل فيديو ووسائط خفيف متكامل مع واجهة كيدي.",
            "Fast Qt/KDE video and media player built on mpv.",
            "haruna", "multimedia-video-player",
            {QStringLiteral("org.kde.haruna.desktop")},
            "haruna", "org.kde.haruna", "", {}, "", "", "", ""
        },
        {
            "parabolic", "productivity",
            "تنزيل الوسائط Parabolic", "Parabolic",
            "أداة بسيطة لتنزيل المقاطع والصوتيات بصيغ متعددة.",
            "Simple media downloader for saving offline audio and video.",
            "org.nickvision.tubeconverter", "folder-download",
            {QStringLiteral("org.nickvision.tubeconverter.desktop")},
            "", "org.nickvision.tubeconverter", "", {}, "", "", "", ""
        },
        {
            "zapzap", "productivity",
            "تطبيق واتساب ZapZap", "ZapZap",
            "عميل واتساب متكامل مع تنبيهات وواجهة سطح المكتب.",
            "Native-feeling WhatsApp desktop client integrated with KDE notifications.",
            "com.rtosta.zapzap", "internet-chat",
            {QStringLiteral("com.rtosta.zapzap.desktop")},
            "zapzap", "com.rtosta.zapzap", "", {}, "", "", "", ""
        },
        {
            "desktop-ng", "productivity",
            "حزمة Desktop NG", "Desktop NG Suite",
            "تضم dolphin-ng وbreeze-ng وkwin-ng وdialog-ng وng-recent وأيقونات neoline-icons من مستودع morzilla/desktop-ng. اختر مظهر Breeze NG من خطوة «المظهر».",
            "Includes dolphin-ng, breeze-ng, kwin-ng, dialog-ng, ng-recent, and neoline-icons from morzilla/desktop-ng. Choose Breeze NG looks in the Appearance step.",
            "preferences-desktop-theme-global", "preferences-desktop-theme-global",
            {QStringLiteral("dolphin-ng.desktop"), QStringLiteral("desktop-ng-setup.desktop")},
            "dolphin-ng", "", "morzilla/desktop-ng", defaultRpmPackagesToCheck(),
            "", "", "", ""
        },
    };

    const QSet<QString> installedSet(installedRpmPackages.begin(), installedRpmPackages.end());
    QList<CuratedAppInfo> out;
    for (const auto &d : defs) {
        QString parsedIcon;
        const QString desktopPath = resolveDesktopFile(d.desktopIds, desktopDirs, &parsedIcon);
        const QString fallbackCmd = QString::fromUtf8(d.fallbackCmd);
        const QString coprRepo = QString::fromUtf8(d.coprRepo);
        const QString webAppId = QString::fromUtf8(d.webAppId);
        const QString webAppUrl = QString::fromUtf8(d.webAppUrl);
        const QString webAppCategories = QString::fromUtf8(d.webAppCategories);
        const QString webAppIconResource = QString::fromUtf8(d.webAppIconResource);
        const QString baseIconName = QString::fromUtf8(d.iconName);
        bool isInstalled = false;
        if (!d.rpmPackages.isEmpty()) {
            isInstalled = std::all_of(d.rpmPackages.begin(), d.rpmPackages.end(),
                                      [&installedSet](const QString &pkg) { return installedSet.contains(pkg); });
        } else {
            isInstalled = !desktopPath.isEmpty() || findExecutableInDirs(fallbackCmd, binDirs);
        }

        CuratedAppInfo info;
        info.id = QString::fromUtf8(d.id);
        info.category = QString::fromUtf8(d.category);
        info.nameAr = QString::fromUtf8(d.nameAr);
        info.nameEn = QString::fromUtf8(d.nameEn);
        info.descAr = QString::fromUtf8(d.descAr);
        info.descEn = QString::fromUtf8(d.descEn);
        info.iconName = desktopPath.isEmpty() ? QString::fromUtf8(d.fallbackIcon)
                                              : (parsedIcon.isEmpty() ? baseIconName : parsedIcon);
        info.fallbackIcon = QString::fromUtf8(d.fallbackIcon);
        info.desktopFilePath = desktopPath;
        info.fallbackCommand = fallbackCmd;
        info.discoverPackage = QString::fromUtf8(d.discoverPkg);
        info.coprRepo = coprRepo;
        info.rpmPackages = d.rpmPackages;
        info.webAppId = webAppId;
        info.webAppUrl = webAppUrl;
        info.webAppCategories = webAppCategories;
        info.webAppIconResource = webAppIconResource;
        if (!coprRepo.isEmpty() && !d.rpmPackages.isEmpty()) {
            info.installCommand = buildCoprInstallCommand(coprRepo, d.rpmPackages);
        } else if (!webAppId.isEmpty() && !webAppUrl.isEmpty()) {
            info.installCommand = buildWebAppInstallCommand(
                webAppId, webAppUrl, info.nameEn, info.nameAr, webAppCategories, baseIconName);
        }
        info.installed = isInstalled;
        out.append(info);
    }
    return out;
}

bool isValidCoprRepo(const QString &repo) {
    static const QRegularExpression re(QStringLiteral("^[A-Za-z0-9._-]+/[A-Za-z0-9._-]+$"));
    return re.match(repo).hasMatch();
}

bool isValidRpmPackageName(const QString &pkg) {
    static const QRegularExpression re(QStringLiteral("^[A-Za-z0-9._+-]+$"));
    return re.match(pkg).hasMatch();
}

bool isValidWebAppId(const QString &id) {
    static const QRegularExpression re(QStringLiteral("^[A-Za-z0-9._-]+$"));
    return re.match(id).hasMatch();
}

bool isValidWebAppUrl(const QString &url) {
    if (url.isEmpty()) {
        return false;
    }
    static const QRegularExpression wsRe(QStringLiteral("[\\s\\x00-\\x1F\\x7F]"));
    if (wsRe.match(url).hasMatch()) {
        return false;
    }
    return url.startsWith(QStringLiteral("https://")) || url.startsWith(QStringLiteral("http://"));
}

QString shellQuoteSingle(const QString &value) {
    QString clean = value;
    clean.remove(QLatin1Char('\r'));
    clean.remove(QLatin1Char('\n'));
    clean.replace(QLatin1Char('\''), QStringLiteral("'\\''"));
    return QStringLiteral("'") + clean + QStringLiteral("'");
}

} // namespace SirajWelcome
