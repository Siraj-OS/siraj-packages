#include "WelcomeBackend.h"

#include <QClipboard>
#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QDBusReply>
#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QStandardPaths>
#include <QTimeZone>
#include <QTimer>
#include <algorithm>

namespace SirajWelcome {

namespace {

QString detectInitialLanguage(const QString &localercPath) {
    const QString sysLoc = SystemConfigHelper::readSystemLocale(localercPath);
    if (sysLoc.startsWith(QStringLiteral("ar"), Qt::CaseInsensitive)) {
        return QStringLiteral("ar");
    }
    const QString qloc = QLocale::system().name();
    if (qloc.startsWith(QStringLiteral("ar"), Qt::CaseInsensitive)) {
        return QStringLiteral("ar");
    }
    return QStringLiteral("ar"); // Siraj OS defaults to Arabic-first bilingual UX
}

QString queryTimedatectlTimezone() {
    QProcess proc;
    proc.start(QStringLiteral("timedatectl"), {QStringLiteral("show"), QStringLiteral("-p"), QStringLiteral("Timezone"), QStringLiteral("--value")});
    if (proc.waitForFinished(1500) && proc.exitCode() == 0) {
        const QString out = QString::fromUtf8(proc.readAllStandardOutput()).trimmed();
        if (!out.isEmpty()) {
            return out;
        }
    }
    return QString::fromUtf8(QTimeZone::systemTimeZoneId());
}

} // namespace

WelcomeBackend::WelcomeBackend(const QString &devBrandingDir,
                               int initialStepOverride,
                               bool ephemeralState,
                               QObject *parent)
    : QObject(parent)
    , m_welcomeConfigPath(SystemConfigHelper::defaultWelcomeConfigPath())
    , m_localeConfigPath(SystemConfigHelper::defaultLocaleConfigPath())
    , m_keyboardConfigPath(SystemConfigHelper::defaultKeyboardConfigPath())
    , m_kdeGlobalsPath(SystemConfigHelper::defaultKdeGlobalsPath())
    , m_appletsConfigPath(SystemConfigHelper::defaultAppletsConfigPath())
    , m_netManager(new QNetworkAccessManager(this))
    , m_ephemeralState(ephemeralState) {
    const QString fallbackLang = detectInitialLanguage(m_localeConfigPath);
    m_state = SystemConfigHelper::loadWelcomeState(m_welcomeConfigPath, fallbackLang);
    if (initialStepOverride >= 0 && initialStepOverride <= 4) {
        m_state.currentStep = initialStepOverride;
    }

    m_isLiveSession = SystemConfigHelper::isLiveSession();
    m_currentSystemLocale = SystemConfigHelper::readSystemLocale(m_localeConfigPath);
    m_keyboard = SystemConfigHelper::readKeyboardConfig(m_keyboardConfigPath);

    loadTimezones();
    m_currentTimezone = queryTimedatectlTimezone();

    m_prayer = SystemConfigHelper::readPrayerWidgetConfig(m_appletsConfigPath, m_welcomeConfigPath);
    if (m_prayer.city.isEmpty() && m_prayer.latitude.isEmpty()) {
        // Pre-populate preview suggestion matching timezone without saving until user applies
        const QList<CityPreset> presets = PrayerCalculator::presetCities();
        for (const CityPreset &p : presets) {
            if (p.timezone == m_currentTimezone) {
                m_prayer.city = p.nameEn;
                m_prayer.country = p.countryEn;
                m_prayer.latitude = QString::number(p.latitude, 'f', 4);
                m_prayer.longitude = QString::number(p.longitude, 'f', 4);
                m_prayer.method = p.methodIndex;
                m_prayer.useCoordinates = true;
                break;
            }
        }
        if (m_prayer.latitude.isEmpty()) {
            m_prayer.city = QStringLiteral("Cairo");
            m_prayer.country = QStringLiteral("Egypt");
            m_prayer.latitude = QStringLiteral("30.0444");
            m_prayer.longitude = QStringLiteral("31.2357");
            m_prayer.method = 5;
            m_prayer.useCoordinates = true;
        }
    }
    m_prayer.languageIndex = isArabic() ? 1 : 0;
    recomputePrayerPreview();

    loadAppearanceCatalog(devBrandingDir);
    const AppearanceState appState = SystemConfigHelper::readAppearanceState(m_kdeGlobalsPath);
    m_selectedLookAndFeel = appState.lookAndFeel;
    const bool lafAvailable = std::any_of(
        m_lookAndFeels.begin(), m_lookAndFeels.end(),
        [this](const LookAndFeelInfo &info) { return info.id == m_selectedLookAndFeel; });
    if (!lafAvailable && !m_lookAndFeels.isEmpty()) {
        m_selectedLookAndFeel = m_lookAndFeels.first().id;
    }
    m_selectedColorScheme = appState.colorScheme;
    if (m_selectedColorScheme.isEmpty() && !m_colorSchemes.isEmpty()) {
        m_selectedColorScheme = m_colorSchemes.first().id;
    }
    m_selectedFontSize = std::clamp(appState.fontPointSize, 9, 13);
    if (!m_wallpapers.isEmpty()) {
        m_selectedWallpaper = m_wallpapers.first().path;
    }

    refreshApps();
}

WelcomeBackend::~WelcomeBackend() = default;

QString WelcomeBackend::trText(const QString &ar, const QString &en) const {
    return isArabic() ? ar : en;
}

void WelcomeBackend::setStatus(const QString &message, bool isError) {
    m_statusMessage = message;
    m_statusIsError = isError;
    Q_EMIT statusChanged();
}

void WelcomeBackend::clearStatus() {
    if (!m_statusMessage.isEmpty() || m_statusIsError) {
        m_statusMessage.clear();
        m_statusIsError = false;
        Q_EMIT statusChanged();
    }
}

void WelcomeBackend::persistState() {
    if (m_ephemeralState) {
        return;
    }
    SystemConfigHelper::saveWelcomeState(m_welcomeConfigPath, m_state);
}

void WelcomeBackend::loadTimezones() {
    QProcess proc;
    proc.start(QStringLiteral("timedatectl"), {QStringLiteral("list-timezones")});
    if (proc.waitForFinished(1800) && proc.exitCode() == 0) {
        const QString out = QString::fromUtf8(proc.readAllStandardOutput());
        const QStringList lines = out.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
        if (!lines.isEmpty()) {
            m_availableTimezones = lines;
            return;
        }
    }

    const QList<QByteArray> raw = QTimeZone::availableTimeZoneIds();
    QStringList list;
    list.reserve(raw.size());
    for (const QByteArray &id : raw) {
        const QString s = QString::fromUtf8(id);
        if (s.contains(QLatin1Char('/')) && !s.startsWith(QStringLiteral("Etc/"))) {
            list.append(s);
        }
    }
    list.sort();
    m_availableTimezones = list;
}

void WelcomeBackend::loadAppearanceCatalog(const QString &devBrandingDir) {
    QStringList lafDirs;
    QStringList schemeDirs;
    const QStringList dataLocs = QStandardPaths::standardLocations(QStandardPaths::GenericDataLocation);
    for (const QString &loc : dataLocs) {
        lafDirs.append(QDir(loc).filePath(QStringLiteral("plasma/look-and-feel")));
        schemeDirs.append(QDir(loc).filePath(QStringLiteral("color-schemes")));
    }
    if (!devBrandingDir.isEmpty()) {
        const QString devThemesRoot = QDir(devBrandingDir).filePath(QStringLiteral("themes"));
        if (QDir(devThemesRoot).exists()) {
            lafDirs.prepend(devThemesRoot);
        }
        const QString devThemeDir = QDir(devBrandingDir).filePath(QStringLiteral("themes/Zumurrud"));
        if (QDir(devThemeDir).exists()) {
            schemeDirs.prepend(devThemeDir);
        }
    }
    m_lookAndFeels = SystemConfigHelper::scanLookAndFeels(lafDirs);
    m_colorSchemes = SystemConfigHelper::scanColorSchemes(schemeDirs);

    QStringList wallpaperDirs = {
        QStringLiteral("/usr/share/wallpapers/Siraj/contents/images"),
    };
    if (!devBrandingDir.isEmpty()) {
        const QString devWallDir = QDir(devBrandingDir).filePath(QStringLiteral("wallpapers"));
        if (QDir(devWallDir).exists()) {
            wallpaperDirs.append(devWallDir);
        }
    }
    m_wallpapers = SystemConfigHelper::scanWallpapers(wallpaperDirs);
}

void WelcomeBackend::recomputePrayerPreview() {
    bool okLat = false;
    bool okLng = false;
    const double lat = m_prayer.latitude.toDouble(&okLat);
    const double lng = m_prayer.longitude.toDouble(&okLng);

    double tzHours = 2.0;
    QTimeZone tz(m_currentTimezone.toUtf8());
    if (tz.isValid()) {
        tzHours = tz.offsetFromUtc(QDateTime::currentDateTimeUtc()) / 3600.0;
    } else {
        tzHours = QDateTime::currentDateTime().offsetFromUtc() / 3600.0;
    }

    if (okLat && okLng) {
        const PrayerTimesResult res = PrayerCalculator::calculate(
            QDate::currentDate(), lat, lng, tzHours, m_prayer.method, m_prayer.school);
        m_prayerPreview = res.toVariantMap();
    } else {
        m_prayerPreview = PrayerTimesResult{}.toVariantMap();
    }
}

bool WelcomeBackend::startDetachedDesktopOrCommand(const QString &desktopPath,
                                                  const QString &fallbackCmd,
                                                  const QStringList &args) {
    if (!desktopPath.isEmpty() && QFileInfo::exists(desktopPath)) {
        if (!QStandardPaths::findExecutable(QStringLiteral("kioclient")).isEmpty()) {
            return QProcess::startDetached(QStringLiteral("kioclient"), {QStringLiteral("exec"), desktopPath});
        }
        if (!QStandardPaths::findExecutable(QStringLiteral("gio")).isEmpty()) {
            return QProcess::startDetached(QStringLiteral("gio"), {QStringLiteral("launch"), desktopPath});
        }
    }
    if (!fallbackCmd.isEmpty() && !QStandardPaths::findExecutable(fallbackCmd).isEmpty()) {
        return QProcess::startDetached(fallbackCmd, args);
    }
    return false;
}

QVariantList WelcomeBackend::lookAndFeels() const {
    QVariantList out;
    for (const LookAndFeelInfo &l : m_lookAndFeels) {
        out.append(QVariantMap{
            {QStringLiteral("id"), l.id},
            {QStringLiteral("nameAr"), l.nameAr},
            {QStringLiteral("nameEn"), l.nameEn},
            {QStringLiteral("descAr"), l.descAr},
            {QStringLiteral("descEn"), l.descEn},
            {QStringLiteral("colorSchemeId"), l.colorSchemeId},
            {QStringLiteral("iconTheme"), l.iconTheme},
            {QStringLiteral("isDark"), l.isDark},
        });
    }
    return out;
}

QVariantList WelcomeBackend::colorSchemes() const {
    QVariantList out;
    for (const ColorSchemeInfo &s : m_colorSchemes) {
        out.append(QVariantMap{
            {QStringLiteral("id"), s.id},
            {QStringLiteral("nameAr"), s.nameAr},
            {QStringLiteral("nameEn"), s.nameEn},
            {QStringLiteral("backgroundHex"), s.backgroundHex},
            {QStringLiteral("surfaceHex"), s.surfaceHex},
            {QStringLiteral("accentHex"), s.accentHex},
            {QStringLiteral("textHex"), s.textHex},
            {QStringLiteral("isDark"), s.isDark},
        });
    }
    return out;
}

QVariantList WelcomeBackend::wallpapers() const {
    QVariantList out;
    for (const WallpaperInfo &w : m_wallpapers) {
        out.append(QVariantMap{
            {QStringLiteral("id"), w.id},
            {QStringLiteral("nameAr"), w.nameAr},
            {QStringLiteral("nameEn"), w.nameEn},
            {QStringLiteral("path"), w.path},
            {QStringLiteral("url"), QUrl::fromLocalFile(w.path).toString()},
        });
    }
    return out;
}

QVariantList WelcomeBackend::curatedApps() const {
    QVariantList out;
    for (const CuratedAppInfo &app : m_curatedApps) {
        if (m_selectedAppCategory != QStringLiteral("all") && app.category != m_selectedAppCategory) {
            continue;
        }
        out.append(QVariantMap{
            {QStringLiteral("id"), app.id},
            {QStringLiteral("category"), app.category},
            {QStringLiteral("nameAr"), app.nameAr},
            {QStringLiteral("nameEn"), app.nameEn},
            {QStringLiteral("descAr"), app.descAr},
            {QStringLiteral("descEn"), app.descEn},
            {QStringLiteral("iconName"), app.iconName},
            {QStringLiteral("fallbackIcon"), app.fallbackIcon},
            {QStringLiteral("installed"), app.installed},
            {QStringLiteral("canInstall"), !app.installed && (!app.discoverPackage.isEmpty() || (!app.coprRepo.isEmpty() && !app.rpmPackages.isEmpty()) || (!app.webAppId.isEmpty() && !app.webAppUrl.isEmpty()))},
            {QStringLiteral("isCoprSuite"), !app.coprRepo.isEmpty() && !app.rpmPackages.isEmpty()},
            {QStringLiteral("isWebApp"), !app.webAppId.isEmpty() && !app.webAppUrl.isEmpty()},
            {QStringLiteral("installCommand"), app.installCommand},
        });
    }
    return out;
}

QVariantList WelcomeBackend::summaryItems() const {
    const QString langVal = m_currentSystemLocale.startsWith(QStringLiteral("ar"))
        ? trText(QStringLiteral("العربية (مصر / قياسي)"), QStringLiteral("Arabic (ar_EG.UTF-8)"))
        : trText(QStringLiteral("الإنجليزية (en_US)"), QStringLiteral("English (en_US.UTF-8)"));

    QString kbVal = m_keyboard.layoutList;
    for (const QVariant &v : keyboardPresets()) {
        const QVariantMap m = v.toMap();
        if (m.value(QStringLiteral("id")).toString() == m_keyboard.presetId) {
            kbVal = isArabic() ? m.value(QStringLiteral("nameAr")).toString()
                               : m.value(QStringLiteral("nameEn")).toString();
            break;
        }
    }

    QString prayerVal;
    if (!m_prayer.city.isEmpty()) {
        prayerVal = m_prayer.country.isEmpty()
            ? m_prayer.city
            : QStringLiteral("%1 (%2)").arg(m_prayer.city, m_prayer.country);
    } else if (!m_prayer.latitude.isEmpty() && !m_prayer.longitude.isEmpty()) {
        prayerVal = QStringLiteral("%1, %2").arg(m_prayer.latitude, m_prayer.longitude);
    } else {
        prayerVal = trText(QStringLiteral("غير مضبوط بعد"), QStringLiteral("Not configured yet"));
    }

    QString lafLabel = m_selectedLookAndFeel;
    for (const LookAndFeelInfo &l : m_lookAndFeels) {
        if (l.id == m_selectedLookAndFeel) {
            lafLabel = isArabic() ? l.nameAr : l.nameEn;
            break;
        }
    }

    QString schemeLabel = m_selectedColorScheme;
    for (const ColorSchemeInfo &c : m_colorSchemes) {
        if (c.id == m_selectedColorScheme) {
            schemeLabel = isArabic() ? c.nameAr : c.nameEn;
            break;
        }
    }

    QString wallLabel = trText(QStringLiteral("الخلفية الحالية"), QStringLiteral("Current wallpaper"));
    for (const WallpaperInfo &w : m_wallpapers) {
        if (w.path == m_selectedWallpaper) {
            wallLabel = isArabic() ? w.nameAr : w.nameEn;
            break;
        }
    }

    return {
        QVariantMap{
            {QStringLiteral("icon"), QStringLiteral("preferences-desktop-locale")},
            {QStringLiteral("labelAr"), QStringLiteral("لغة النظام")},
            {QStringLiteral("labelEn"), QStringLiteral("System Locale")},
            {QStringLiteral("value"), langVal},
            {QStringLiteral("applied"), m_state.localeApplied},
        },
        QVariantMap{
            {QStringLiteral("icon"), QStringLiteral("preferences-system-time")},
            {QStringLiteral("labelAr"), QStringLiteral("المنطقة الزمنية")},
            {QStringLiteral("labelEn"), QStringLiteral("Timezone")},
            {QStringLiteral("value"), m_currentTimezone},
            {QStringLiteral("applied"), m_state.timezoneApplied},
        },
        QVariantMap{
            {QStringLiteral("icon"), QStringLiteral("preferences-desktop-keyboard")},
            {QStringLiteral("labelAr"), QStringLiteral("لوحة المفاتيح")},
            {QStringLiteral("labelEn"), QStringLiteral("Keyboard")},
            {QStringLiteral("value"), kbVal},
            {QStringLiteral("applied"), m_state.keyboardApplied},
        },
        QVariantMap{
            {QStringLiteral("icon"), QStringLiteral("qrc:/org/sirajos/welcome/assets/mosque.svg")},
            {QStringLiteral("labelAr"), QStringLiteral("مواقيت الصلاة")},
            {QStringLiteral("labelEn"), QStringLiteral("Prayer Location")},
            {QStringLiteral("value"), prayerVal},
            {QStringLiteral("applied"), m_state.prayerApplied || m_prayer.found},
        },
        QVariantMap{
            {QStringLiteral("icon"), QStringLiteral("preferences-desktop-theme-global")},
            {QStringLiteral("labelAr"), QStringLiteral("المظهر والخط")},
            {QStringLiteral("labelEn"), QStringLiteral("Theme & Text")},
            {QStringLiteral("value"), lafLabel.isEmpty()
                ? QStringLiteral("%1 • %2 • %3 pt").arg(schemeLabel, wallLabel).arg(m_selectedFontSize)
                : QStringLiteral("%1 • %2 • %3 • %4 pt").arg(lafLabel, schemeLabel, wallLabel).arg(m_selectedFontSize)},
            {QStringLiteral("applied"), m_state.appearanceApplied},
        },
    };
}

void WelcomeBackend::setUiLanguage(const QString &lang) {
    const QString norm = (lang == QStringLiteral("en")) ? QStringLiteral("en") : QStringLiteral("ar");
    if (m_state.uiLanguage == norm) {
        return;
    }
    m_state.uiLanguage = norm;
    m_prayer.languageIndex = isArabic() ? 1 : 0;
    persistState();
    Q_EMIT uiLanguageChanged();
    Q_EMIT prayerConfigChanged();
    Q_EMIT summaryChanged();
}

void WelcomeBackend::setCurrentStep(int step) {
    const int clamped = std::clamp(step, 0, 4);
    if (m_state.currentStep == clamped) {
        return;
    }
    m_state.currentStep = clamped;
    persistState();
    clearStatus();
    Q_EMIT currentStepChanged();
}

void WelcomeBackend::setShowOnStartup(bool show) {
    if (m_state.showOnStartup == show) {
        return;
    }
    m_state.showOnStartup = show;
    persistState();
    Q_EMIT showOnStartupChanged();
}

void WelcomeBackend::applySystemLocale(const QString &lang) {
    const QString norm = (lang == QStringLiteral("en")) ? QStringLiteral("en") : QStringLiteral("ar");
    if (SystemConfigHelper::writeSystemLocale(m_localeConfigPath, norm)) {
        m_currentSystemLocale = SystemConfigHelper::readSystemLocale(m_localeConfigPath);
        m_state.localeApplied = true;
        persistState();
        Q_EMIT deviceSettingsChanged();
        Q_EMIT summaryChanged();
        setStatus(trText(
            QStringLiteral("تم حفظ لغة النظام في plasma-localerc؛ ستُطبَّق بالكامل عند إعادة تسجيل الدخول."),
            QStringLiteral("System locale saved to plasma-localerc; full session translation applies on next login.")));
    } else {
        setStatus(trText(QStringLiteral("تعذر حفظ إعدادات اللغة."), QStringLiteral("Failed to write plasma-localerc.")), true);
    }
}

void WelcomeBackend::applyTimezone(const QString &timezone) {
    if (!m_availableTimezones.contains(timezone)) {
        setStatus(trText(QStringLiteral("المنطقة الزمنية غير صالحة."), QStringLiteral("Invalid timezone identifier.")), true);
        return;
    }
    if (m_tzProcess) {
        return;
    }

    m_isBusy = true;
    Q_EMIT busyChanged();
    clearStatus();

    m_tzProcess = new QProcess(this);
    connect(m_tzProcess, &QProcess::finished, this, [this, timezone](int exitCode, QProcess::ExitStatus status) {
        m_isBusy = false;
        Q_EMIT busyChanged();

        const QString errOut = m_tzProcess ? QString::fromUtf8(m_tzProcess->readAllStandardError()).trimmed() : QString();
        if (m_tzProcess) {
            m_tzProcess->deleteLater();
            m_tzProcess = nullptr;
        }

        if (status == QProcess::NormalExit && exitCode == 0) {
            m_currentTimezone = timezone;
            m_state.timezoneApplied = true;
            persistState();
            recomputePrayerPreview();
            Q_EMIT deviceSettingsChanged();
            Q_EMIT prayerConfigChanged();
            Q_EMIT summaryChanged();
            setStatus(trText(
                QStringLiteral("تم تحديث المنطقة الزمنية إلى %1.").arg(timezone),
                QStringLiteral("Timezone updated to %1.").arg(timezone)));
        } else {
            setStatus(trText(
                QStringLiteral("لم يتم تغيير المنطقة الزمنية%1").arg(errOut.isEmpty() ? QString() : QStringLiteral(": ") + errOut),
                QStringLiteral("Timezone was not changed%1").arg(errOut.isEmpty() ? QString() : QStringLiteral(": ") + errOut)),
                true);
        }
    });
    m_tzProcess->start(QStringLiteral("timedatectl"), {QStringLiteral("set-timezone"), timezone});
}

void WelcomeBackend::applyKeyboardPreset(const QString &presetId) {
    QString layouts = QStringLiteral("us,ara");
    QString opts = QStringLiteral("grp:alt_shift_toggle");
    bool matched = false;
    for (const QVariant &v : keyboardPresets()) {
        const QVariantMap m = v.toMap();
        if (m.value(QStringLiteral("id")).toString() == presetId) {
            layouts = m.value(QStringLiteral("layoutList")).toString();
            opts = m.value(QStringLiteral("options")).toString();
            matched = true;
            break;
        }
    }
    if (!matched) {
        return;
    }

    if (SystemConfigHelper::writeKeyboardConfig(m_keyboardConfigPath, layouts, opts)) {
        m_keyboard = SystemConfigHelper::readKeyboardConfig(m_keyboardConfigPath);
        m_state.keyboardApplied = true;
        persistState();

        // Notify KDE Plasma 6 keyboard daemon & KWin
        QDBusMessage sig = QDBusMessage::createSignal(
            QStringLiteral("/kxkb"), QStringLiteral("org.kde.keyboard"), QStringLiteral("reloadConfig"));
        QDBusConnection::sessionBus().send(sig);
        QDBusInterface kwin(QStringLiteral("org.kde.KWin"), QStringLiteral("/KWin"), QStringLiteral("org.kde.KWin"));
        if (kwin.isValid()) {
            kwin.asyncCall(QStringLiteral("reconfigure"));
        }

        Q_EMIT deviceSettingsChanged();
        Q_EMIT summaryChanged();
        setStatus(trText(
            QStringLiteral("تم تطبيق تخطيط لوحة المفاتيح بنجاح."),
            QStringLiteral("Keyboard layout applied.")));
    } else {
        setStatus(trText(QStringLiteral("تعذر حفظ ملف kxkbrc."), QStringLiteral("Could not save kxkbrc.")), true);
    }
}

void WelcomeBackend::selectPresetCity(const QString &cityId) {
    for (const CityPreset &c : PrayerCalculator::presetCities()) {
        if (c.id == cityId) {
            m_prayer.city = c.nameEn;
            m_prayer.country = c.countryEn;
            m_prayer.latitude = QString::number(c.latitude, 'f', 4);
            m_prayer.longitude = QString::number(c.longitude, 'f', 4);
            m_prayer.method = c.methodIndex;
            m_prayer.useCoordinates = true;
            recomputePrayerPreview();
            Q_EMIT prayerConfigChanged();
            Q_EMIT summaryChanged();
            return;
        }
    }
}

void WelcomeBackend::setPrayerCityCountry(const QString &city, const QString &country) {
    m_prayer.city = city.trimmed();
    m_prayer.country = country.trimmed();
    if (!m_prayer.country.isEmpty()) {
        const int suggested = PrayerCalculator::methodIndexForCountry(m_prayer.country);
        if (suggested != 3) {
            m_prayer.method = suggested;
        }
    }
    Q_EMIT prayerConfigChanged();
    Q_EMIT summaryChanged();
}

void WelcomeBackend::setPrayerCoordinates(const QString &latitude, const QString &longitude) {
    m_prayer.latitude = latitude.trimmed();
    m_prayer.longitude = longitude.trimmed();
    recomputePrayerPreview();
    Q_EMIT prayerConfigChanged();
    Q_EMIT summaryChanged();
}

void WelcomeBackend::setPrayerUseCoordinates(bool useCoords) {
    if (m_prayer.useCoordinates == useCoords) {
        return;
    }
    m_prayer.useCoordinates = useCoords;
    Q_EMIT prayerConfigChanged();
}

void WelcomeBackend::setPrayerMethod(int methodIndex) {
    if (methodIndex < 0 || methodIndex > 21 || m_prayer.method == methodIndex) {
        return;
    }
    m_prayer.method = methodIndex;
    recomputePrayerPreview();
    Q_EMIT prayerConfigChanged();
}

void WelcomeBackend::setPrayerSchool(int schoolIndex) {
    const int norm = (schoolIndex == 1) ? 1 : 0;
    if (m_prayer.school == norm) {
        return;
    }
    m_prayer.school = norm;
    recomputePrayerPreview();
    Q_EMIT prayerConfigChanged();
}

void WelcomeBackend::setPrayerAddToPanel(bool add) {
    if (m_prayerAddToPanel == add) {
        return;
    }
    m_prayerAddToPanel = add;
    Q_EMIT prayerConfigChanged();
}

void WelcomeBackend::detectLocationByIp() {
    if (m_isDetectingLocation) {
        return;
    }
    m_isDetectingLocation = true;
    Q_EMIT isDetectingLocationChanged();
    clearStatus();

    QNetworkRequest req{QUrl(QStringLiteral("https://freeipapi.com/api/json"))};
    req.setTransferTimeout(6000);
    req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("SirajWelcome/1.0"));

    QNetworkReply *reply = m_netManager->get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        m_isDetectingLocation = false;
        Q_EMIT isDetectingLocationChanged();
        reply->deleteLater();

        if (reply->error() != QNetworkReply::NoError) {
            setStatus(trText(
                QStringLiteral("تعذر تحديد الموقع عبر الإنترنت. يمكنك اختيار المدينة من القائمة أو إدخال الإحداثيات يدوياً."),
                QStringLiteral("Could not detect location online. Pick a preset city or enter coordinates manually.")),
                true);
            return;
        }

        const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        const QJsonObject obj = doc.object();
        const QString city = obj.value(QStringLiteral("cityName")).toString();
        const QString country = obj.value(QStringLiteral("countryName")).toString();
        const double lat = obj.value(QStringLiteral("latitude")).toDouble(0.0);
        const double lon = obj.value(QStringLiteral("longitude")).toDouble(0.0);

        if (city.isEmpty() && lat == 0.0 && lon == 0.0) {
            setStatus(trText(
                QStringLiteral("لم يرجع الخادم بيانات موقع صالحة؛ استخدم الإدخال اليدوي."),
                QStringLiteral("Location service returned empty coordinates; use manual input.")),
                true);
            return;
        }

        if (!city.isEmpty()) m_prayer.city = city;
        if (!country.isEmpty()) {
            m_prayer.country = country;
            m_prayer.method = PrayerCalculator::methodIndexForCountry(country);
        }
        m_prayer.latitude = QString::number(lat, 'f', 4);
        m_prayer.longitude = QString::number(lon, 'f', 4);
        m_prayer.useCoordinates = true;
        recomputePrayerPreview();
        Q_EMIT prayerConfigChanged();
        Q_EMIT summaryChanged();
        setStatus(trText(
            QStringLiteral("تم اكتشاف الموقع (%1). راجع القيم ثم اضغط «حفظ في ويدجت الصلاة».").arg(m_prayer.city),
            QStringLiteral("Detected location (%1). Review and click 'Save to Prayer Widget'.").arg(m_prayer.city)));
    });
}

void WelcomeBackend::applyPrayerSettings() {
    bool okLat = false, okLng = false;
    const double lat = m_prayer.latitude.toDouble(&okLat);
    const double lng = m_prayer.longitude.toDouble(&okLng);
    if (m_prayer.useCoordinates && (!okLat || !okLng || lat < -90.0 || lat > 90.0 || lng < -180.0 || lng > 180.0)) {
        setStatus(trText(
            QStringLiteral("الرجاء إدخال خط عرض وطول صحيحين قبل الحفظ."),
            QStringLiteral("Please enter valid latitude (-90..90) and longitude (-180..180).")),
            true);
        return;
    }

    m_prayer.languageIndex = isArabic() ? 1 : 0;

    bool updatedLive = false;
    QDBusInterface plasmaShell(QStringLiteral("org.kde.plasmashell"),
                               QStringLiteral("/PlasmaShell"),
                               QStringLiteral("org.kde.PlasmaShell"));
    if (plasmaShell.isValid()) {
        const QString script = SystemConfigHelper::buildPlasmaShellPrayerScript(m_prayer, m_prayerAddToPanel);
        const QDBusReply<QString> reply = plasmaShell.call(QStringLiteral("evaluateScript"), script);
        if (reply.isValid()) {
            const int count = reply.value().toInt();
            updatedLive = (count > 0 || m_prayerAddToPanel);
            if (count > 0) {
                m_prayer.found = true;
            }
        }
    }

    const bool updatedFile = SystemConfigHelper::writePrayerWidgetConfig(
        m_appletsConfigPath, m_welcomeConfigPath, m_prayer);
    if (updatedFile) {
        m_prayer.found = true;
    }

    m_state.prayerApplied = true;
    persistState();
    Q_EMIT prayerConfigChanged();
    Q_EMIT summaryChanged();

    if (updatedLive || updatedFile) {
        setStatus(trText(
            QStringLiteral("تم حفظ موقع وطريقة حساب الصلاة وتحديث الويدجت."),
            QStringLiteral("Prayer location and calculation settings saved to the widget.")));
    } else {
        setStatus(trText(
            QStringLiteral("تم حفظ إعدادات الصلاة. عند إضافة ويدجت «ساعة الصلاة» للشريط سيستخدمها مباشرة."),
            QStringLiteral("Prayer preferences saved locally for when the Prayer Times widget is added.")));
    }
}

void WelcomeBackend::selectLookAndFeel(const QString &lookAndFeelId) {
    if (m_selectedLookAndFeel == lookAndFeelId) {
        return;
    }
    for (const LookAndFeelInfo &info : m_lookAndFeels) {
        if (info.id == lookAndFeelId) {
            m_selectedLookAndFeel = info.id;
            const bool schemeExists = std::any_of(
                m_colorSchemes.begin(), m_colorSchemes.end(),
                [&info](const ColorSchemeInfo &c) { return c.id == info.colorSchemeId; });
            if (schemeExists) {
                m_selectedColorScheme = info.colorSchemeId;
            }
            Q_EMIT appearanceChanged();
            Q_EMIT summaryChanged();
            return;
        }
    }
}

void WelcomeBackend::selectColorScheme(const QString &schemeId) {
    if (m_selectedColorScheme == schemeId) {
        return;
    }
    m_selectedColorScheme = schemeId;
    Q_EMIT appearanceChanged();
    Q_EMIT summaryChanged();
}

void WelcomeBackend::selectWallpaper(const QString &wallpaperPath) {
    if (m_selectedWallpaper == wallpaperPath) {
        return;
    }
    m_selectedWallpaper = wallpaperPath;
    Q_EMIT appearanceChanged();
    Q_EMIT summaryChanged();
}

void WelcomeBackend::selectFontSize(int pointSize) {
    const int clamped = std::clamp(pointSize, 9, 13);
    if (m_selectedFontSize == clamped) {
        return;
    }
    m_selectedFontSize = clamped;
    Q_EMIT appearanceChanged();
    Q_EMIT summaryChanged();
}

void WelcomeBackend::applyAppearanceSettings() {
    bool anyApplied = false;

    if (!m_selectedLookAndFeel.isEmpty()) {
        if (!QStandardPaths::findExecutable(QStringLiteral("plasma-apply-lookandfeel")).isEmpty()) {
            const int rc = QProcess::execute(QStringLiteral("plasma-apply-lookandfeel"),
                                             {QStringLiteral("-a"), m_selectedLookAndFeel});
            anyApplied = (rc == 0) || anyApplied;
        }
    }

    if (!m_selectedColorScheme.isEmpty()) {
        if (!QStandardPaths::findExecutable(QStringLiteral("plasma-apply-colorscheme")).isEmpty()) {
            const int rc = QProcess::execute(QStringLiteral("plasma-apply-colorscheme"), {m_selectedColorScheme});
            anyApplied = (rc == 0) || anyApplied;
        }
    }

    if (!m_selectedWallpaper.isEmpty() && QFileInfo::exists(m_selectedWallpaper)) {
        if (!QStandardPaths::findExecutable(QStringLiteral("plasma-apply-wallpaperimage")).isEmpty()) {
            const int rc = QProcess::execute(QStringLiteral("plasma-apply-wallpaperimage"), {m_selectedWallpaper});
            anyApplied = (rc == 0) || anyApplied;
        } else {
            QDBusInterface plasmaShell(QStringLiteral("org.kde.plasmashell"),
                                       QStringLiteral("/PlasmaShell"),
                                       QStringLiteral("org.kde.PlasmaShell"));
            if (plasmaShell.isValid()) {
                QVariantMap params;
                params.insert(QStringLiteral("Image"), m_selectedWallpaper);
                plasmaShell.call(QStringLiteral("setWallpaper"), QStringLiteral("org.kde.image"), params, uint(0));
                anyApplied = true;
            }
        }
    }

    if (SystemConfigHelper::writeFontPointSize(m_kdeGlobalsPath, m_selectedFontSize)) {
        anyApplied = true;
        QDBusMessage sig = QDBusMessage::createSignal(
            QStringLiteral("/KGlobalSettings"), QStringLiteral("org.kde.KGlobalSettings"), QStringLiteral("notifyChange"));
        sig << 1 << 0; // FontChanged
        QDBusConnection::sessionBus().send(sig);

        QDBusInterface kwin(QStringLiteral("org.kde.KWin"), QStringLiteral("/KWin"), QStringLiteral("org.kde.KWin"));
        if (kwin.isValid()) {
            kwin.asyncCall(QStringLiteral("reconfigure"));
        }
    }

    if (anyApplied) {
        m_state.appearanceApplied = true;
        persistState();
        Q_EMIT summaryChanged();
        setStatus(trText(
            QStringLiteral("تم تطبيق نمط سطح المكتب ونظام الألوان والخلفية وحجم الخط المختار."),
            QStringLiteral("Applied selected desktop style, color scheme, wallpaper, and text size.")));
    } else {
        setStatus(trText(
            QStringLiteral("تعذر تطبيق بعض إعدادات المظهر في هذه الجلسة."),
            QStringLiteral("Could not apply appearance settings in this session.")),
            true);
    }
}

void WelcomeBackend::setSelectedAppCategory(const QString &category) {
    if (m_selectedAppCategory == category) {
        return;
    }
    m_selectedAppCategory = category;
    Q_EMIT selectedAppCategoryChanged();
    Q_EMIT curatedAppsChanged();
}

void WelcomeBackend::refreshApps() {
    const QStringList installedRpms =
        SystemConfigHelper::queryInstalledRpmPackages(SystemConfigHelper::defaultRpmPackagesToCheck());
    m_curatedApps = SystemConfigHelper::scanCuratedApps(
        SystemConfigHelper::defaultDesktopDirs(), {}, installedRpms);
    Q_EMIT curatedAppsChanged();
}

void WelcomeBackend::copyAppCommand(const QString &appId) {
    for (const CuratedAppInfo &app : m_curatedApps) {
        if (app.id != appId || app.installCommand.isEmpty()) {
            continue;
        }
        if (QClipboard *clipboard = QGuiApplication::clipboard()) {
            clipboard->setText(app.installCommand);
            setStatus(trText(
                QStringLiteral("تم نسخ أمر التثبيت إلى الحافظة."),
                QStringLiteral("Install command copied to clipboard.")));
        }
        return;
    }
}

void WelcomeBackend::launchApp(const QString &appId) {
    for (const CuratedAppInfo &app : m_curatedApps) {
        if (app.id != appId) {
            continue;
        }
        if (app.installed) {
            if (startDetachedDesktopOrCommand(app.desktopFilePath, app.fallbackCommand)) {
                setStatus(trText(
                    QStringLiteral("جارٍ تشغيل %1...").arg(app.nameAr),
                    QStringLiteral("Launching %1...").arg(app.nameEn)));
            } else {
                setStatus(trText(
                    QStringLiteral("تعذر تشغيل %1.").arg(app.nameAr),
                    QStringLiteral("Could not launch %1.").arg(app.nameEn)),
                    true);
            }
            return;
        }
        if (!app.webAppId.isEmpty() && !app.webAppUrl.isEmpty()) {
            if (m_installProcess) {
                return;
            }
            if (app.installCommand.isEmpty()) {
                setStatus(trText(
                    QStringLiteral("إعدادات تطبيق الويب غير صالحة."),
                    QStringLiteral("Invalid web app configuration.")),
                    true);
                return;
            }

            QString iconArg = app.id;
            if (!app.webAppIconResource.isEmpty()) {
                const QString dataHome = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
                const QString iconDir = QDir(dataHome).filePath(QStringLiteral("icons/hicolor/256x256/apps"));
                QDir().mkpath(iconDir);
                const QString iconDst = QDir(iconDir).filePath(QStringLiteral("siraj-webapp-%1.png").arg(app.webAppId));
                if (QFile::exists(iconDst)) {
                    QFile::remove(iconDst);
                }
                if (QFile::copy(app.webAppIconResource, iconDst)) {
                    QFile::setPermissions(iconDst,
                                          QFileDevice::ReadOwner | QFileDevice::WriteOwner |
                                          QFileDevice::ReadGroup | QFileDevice::ReadOther);
                    iconArg = iconDst;
                }
            }

            m_isBusy = true;
            m_installingAppId = app.id;
            Q_EMIT busyChanged();
            Q_EMIT installingAppIdChanged();
            setStatus(trText(
                QStringLiteral("جارٍ تثبيت %1 كتطبيق سطح مكتب...").arg(app.nameAr),
                QStringLiteral("Installing %1 as a desktop web app...").arg(app.nameEn)));

            const QString appNameAr = app.nameAr;
            const QString appNameEn = app.nameEn;
            m_installProcess = new QProcess(this);
            connect(m_installProcess, &QProcess::finished, this, [this, appNameAr, appNameEn](int exitCode, QProcess::ExitStatus status) {
                const QString errOut = m_installProcess
                    ? QString::fromUtf8(m_installProcess->readAllStandardError()).trimmed()
                    : QString();
                if (m_installProcess) {
                    m_installProcess->deleteLater();
                    m_installProcess = nullptr;
                }
                m_isBusy = false;
                m_installingAppId.clear();
                Q_EMIT busyChanged();
                Q_EMIT installingAppIdChanged();
                refreshApps();

                if (status == QProcess::NormalExit && exitCode == 0) {
                    setStatus(trText(
                        QStringLiteral("تم تثبيت %1 كتطبيق سطح مكتب بنجاح. ستجده الآن في قائمة التطبيقات.").arg(appNameAr),
                        QStringLiteral("%1 installed as a desktop web app. It is now available in your app menu.").arg(appNameEn)));
                } else {
                    const QString shortErr = errOut.section(QLatin1Char('\n'), -2);
                    setStatus(trText(
                        QStringLiteral("تعذر تثبيت %1%2").arg(appNameAr, shortErr.isEmpty() ? QString() : QStringLiteral(": ") + shortErr),
                        QStringLiteral("Failed to install %1%2").arg(appNameEn, shortErr.isEmpty() ? QString() : QStringLiteral(": ") + shortErr)),
                        true);
                }
            });

            const QString sirajWebAppBin = QStandardPaths::findExecutable(QStringLiteral("siraj-webapp"));
            bool supportsInstallFlag = false;
            if (!sirajWebAppBin.isEmpty()) {
                QFile binFile(sirajWebAppBin);
                if (binFile.open(QIODevice::ReadOnly)) {
                    supportsInstallFlag = binFile.readAll().contains("--install");
                }
            }

            if (supportsInstallFlag) {
                m_installProcess->start(sirajWebAppBin, {
                    QStringLiteral("--install"),
                    QStringLiteral("--id"), app.webAppId,
                    QStringLiteral("--url"), app.webAppUrl,
                    QStringLiteral("--name"), app.nameEn,
                    QStringLiteral("--name-ar"), app.nameAr,
                    QStringLiteral("--comment"), app.descEn,
                    QStringLiteral("--comment-ar"), app.descAr,
                    QStringLiteral("--categories"), app.webAppCategories,
                    QStringLiteral("--icon"), iconArg,
                });
            } else {
                m_installProcess->start(QStringLiteral("/bin/sh"), {
                    QStringLiteral("-c"),
                    SystemConfigHelper::webAppInstallScript(),
                    QStringLiteral("_"),
                    app.webAppId,
                    app.nameEn,
                    app.nameAr,
                    app.descEn,
                    app.descAr,
                    app.webAppUrl,
                    app.webAppCategories,
                    iconArg,
                });
            }
            return;
        }
        if (!app.coprRepo.isEmpty() && !app.rpmPackages.isEmpty()) {
            if (m_installProcess) {
                return;
            }
            if (app.installCommand.isEmpty()) {
                setStatus(trText(
                    QStringLiteral("إعدادات مستودع الحزمة غير صالحة."),
                    QStringLiteral("Invalid package repository configuration.")),
                    true);
                return;
            }
            if (QStandardPaths::findExecutable(QStringLiteral("pkexec")).isEmpty()) {
                setStatus(trText(
                    QStringLiteral("أداة pkexec غير متاحة. انسخ الأمر وشغّله في الطرفية."),
                    QStringLiteral("pkexec is not available. Copy the command and run it in a terminal.")),
                    true);
                return;
            }

            m_isBusy = true;
            m_installingAppId = app.id;
            Q_EMIT busyChanged();
            Q_EMIT installingAppIdChanged();
            setStatus(trText(
                QStringLiteral("جارٍ تثبيت %1 عبر DNF... أدخل كلمة المرور عند الطلب.").arg(app.nameAr),
                QStringLiteral("Installing %1 via DNF... Enter your password if prompted.").arg(app.nameEn)));

            const QString appNameAr = app.nameAr;
            const QString appNameEn = app.nameEn;
            m_installProcess = new QProcess(this);
            connect(m_installProcess, &QProcess::finished, this, [this, appNameAr, appNameEn](int exitCode, QProcess::ExitStatus status) {
                const QString errOut = m_installProcess
                    ? QString::fromUtf8(m_installProcess->readAllStandardError()).trimmed()
                    : QString();
                if (m_installProcess) {
                    m_installProcess->deleteLater();
                    m_installProcess = nullptr;
                }
                m_isBusy = false;
                m_installingAppId.clear();
                Q_EMIT busyChanged();
                Q_EMIT installingAppIdChanged();
                refreshApps();

                if (status == QProcess::NormalExit && exitCode == 0) {
                    setStatus(trText(
                        QStringLiteral("تم تثبيت %1 بنجاح. يمكنك اختيار المظهر من إعدادات النظام.").arg(appNameAr),
                        QStringLiteral("%1 installed successfully. You can select the theme in System Settings.").arg(appNameEn)));
                } else if (status == QProcess::NormalExit && (exitCode == 126 || exitCode == 127)) {
                    setStatus(trText(
                        QStringLiteral("تم إلغاء تثبيت %1.").arg(appNameAr),
                        QStringLiteral("%1 installation was cancelled.").arg(appNameEn)));
                } else {
                    const QString shortErr = errOut.section(QLatin1Char('\n'), -2);
                    setStatus(trText(
                        QStringLiteral("تعذر تثبيت %1%2").arg(appNameAr, shortErr.isEmpty() ? QString() : QStringLiteral(": ") + shortErr),
                        QStringLiteral("Failed to install %1%2").arg(appNameEn, shortErr.isEmpty() ? QString() : QStringLiteral(": ") + shortErr)),
                        true);
                }
            });

            QStringList args = {
                QStringLiteral("/bin/sh"),
                QStringLiteral("-c"),
                SystemConfigHelper::coprInstallScript(),
                QStringLiteral("_"),
                app.coprRepo,
            };
            args.append(app.rpmPackages);
            m_installProcess->start(QStringLiteral("pkexec"), args);
            return;
        }
        if (!app.discoverPackage.isEmpty() && !QStandardPaths::findExecutable(QStringLiteral("plasma-discover")).isEmpty()) {
            QProcess::startDetached(QStringLiteral("plasma-discover"), {QStringLiteral("--application"), app.discoverPackage});
            setStatus(trText(
                QStringLiteral("تم فتح متجر Discover لتثبيت %1.").arg(app.nameAr),
                QStringLiteral("Opened Discover to install %1.").arg(app.nameEn)));
            return;
        }
    }
    setStatus(trText(QStringLiteral("التطبيق غير متاح في هذه الجلسة."), QStringLiteral("Application is not installed in this session.")), true);
}

void WelcomeBackend::launchCalamares() {
    if (QFileInfo(QStringLiteral("/usr/bin/siraj-calamares")).isExecutable()) {
        if (QProcess::startDetached(QStringLiteral("/usr/bin/siraj-calamares"), {})) {
            setStatus(trText(QStringLiteral("جارٍ تشغيل مثبّت سراج (Calamares)..."), QStringLiteral("Starting Siraj Installer (Calamares)...")));
            return;
        }
    }
    setStatus(trText(QStringLiteral("مثبّت Calamares متاح في جلسة الـ Live ISO فقط."), QStringLiteral("Calamares installer is only available in the Live ISO session.")), true);
}

void WelcomeBackend::launchSystemSettings(const QString &kcmModule) {
    if (!kcmModule.isEmpty() && !QStandardPaths::findExecutable(QStringLiteral("kcmshell6")).isEmpty()) {
        if (QProcess::startDetached(QStringLiteral("kcmshell6"), {kcmModule})) {
            return;
        }
    }
    if (!QStandardPaths::findExecutable(QStringLiteral("systemsettings")).isEmpty()) {
        QStringList args;
        if (!kcmModule.isEmpty()) {
            args << kcmModule;
        }
        QProcess::startDetached(QStringLiteral("systemsettings"), args);
    }
}

void WelcomeBackend::launchDiscover() {
    if (!QStandardPaths::findExecutable(QStringLiteral("plasma-discover")).isEmpty()) {
        QProcess::startDetached(QStringLiteral("plasma-discover"), {});
    }
}

void WelcomeBackend::finishOnboarding() {
    m_state.completed = true;
    persistState();
    Q_EMIT completedChanged();
    QCoreApplication::quit();
}

} // namespace SirajWelcome
