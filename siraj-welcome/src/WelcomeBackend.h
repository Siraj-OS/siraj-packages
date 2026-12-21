#pragma once

#include "PrayerCalculator.h"
#include "SystemConfigHelper.h"

#include <QObject>
#include <QPointer>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>

class QNetworkAccessManager;
class QProcess;

namespace SirajWelcome {

class WelcomeBackend : public QObject {
    Q_OBJECT

    Q_PROPERTY(QString uiLanguage READ uiLanguage NOTIFY uiLanguageChanged)
    Q_PROPERTY(bool isArabic READ isArabic NOTIFY uiLanguageChanged)
    Q_PROPERTY(bool isLiveSession READ isLiveSession CONSTANT)
    Q_PROPERTY(int currentStep READ currentStep NOTIFY currentStepChanged)
    Q_PROPERTY(bool showOnStartup READ showOnStartup NOTIFY showOnStartupChanged)
    Q_PROPERTY(bool completed READ completed NOTIFY completedChanged)

    Q_PROPERTY(QString currentTimezone READ currentTimezone NOTIFY deviceSettingsChanged)
    Q_PROPERTY(QStringList availableTimezones READ availableTimezones CONSTANT)
    Q_PROPERTY(QString currentSystemLocale READ currentSystemLocale NOTIFY deviceSettingsChanged)
    Q_PROPERTY(QString keyboardPreset READ keyboardPreset NOTIFY deviceSettingsChanged)
    Q_PROPERTY(QVariantList keyboardPresets READ keyboardPresets CONSTANT)

    Q_PROPERTY(QVariantList presetCities READ presetCities CONSTANT)
    Q_PROPERTY(QVariantList prayerMethods READ prayerMethods CONSTANT)
    Q_PROPERTY(QVariantList asrSchools READ asrSchools CONSTANT)
    Q_PROPERTY(QString prayerCity READ prayerCity NOTIFY prayerConfigChanged)
    Q_PROPERTY(QString prayerCountry READ prayerCountry NOTIFY prayerConfigChanged)
    Q_PROPERTY(QString prayerLatitude READ prayerLatitude NOTIFY prayerConfigChanged)
    Q_PROPERTY(QString prayerLongitude READ prayerLongitude NOTIFY prayerConfigChanged)
    Q_PROPERTY(bool prayerUseCoordinates READ prayerUseCoordinates NOTIFY prayerConfigChanged)
    Q_PROPERTY(int prayerMethod READ prayerMethod NOTIFY prayerConfigChanged)
    Q_PROPERTY(int prayerSchool READ prayerSchool NOTIFY prayerConfigChanged)
    Q_PROPERTY(bool prayerAddToPanel READ prayerAddToPanel NOTIFY prayerConfigChanged)
    Q_PROPERTY(bool prayerWidgetPresent READ prayerWidgetPresent NOTIFY prayerConfigChanged)
    Q_PROPERTY(QVariantMap prayerPreviewTimes READ prayerPreviewTimes NOTIFY prayerConfigChanged)
    Q_PROPERTY(bool isDetectingLocation READ isDetectingLocation NOTIFY isDetectingLocationChanged)

    Q_PROPERTY(QVariantList lookAndFeels READ lookAndFeels CONSTANT)
    Q_PROPERTY(QVariantList colorSchemes READ colorSchemes CONSTANT)
    Q_PROPERTY(QVariantList wallpapers READ wallpapers CONSTANT)
    Q_PROPERTY(QString selectedLookAndFeel READ selectedLookAndFeel NOTIFY appearanceChanged)
    Q_PROPERTY(QString selectedColorScheme READ selectedColorScheme NOTIFY appearanceChanged)
    Q_PROPERTY(QString selectedWallpaper READ selectedWallpaper NOTIFY appearanceChanged)
    Q_PROPERTY(int selectedFontSize READ selectedFontSize NOTIFY appearanceChanged)

    Q_PROPERTY(QVariantList curatedApps READ curatedApps NOTIFY curatedAppsChanged)
    Q_PROPERTY(QString selectedAppCategory READ selectedAppCategory NOTIFY selectedAppCategoryChanged)
    Q_PROPERTY(QVariantList summaryItems READ summaryItems NOTIFY summaryChanged)

    Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY statusChanged)
    Q_PROPERTY(bool statusIsError READ statusIsError NOTIFY statusChanged)
    Q_PROPERTY(bool isBusy READ isBusy NOTIFY busyChanged)
    Q_PROPERTY(QString installingAppId READ installingAppId NOTIFY installingAppIdChanged)

public:
    explicit WelcomeBackend(const QString &devBrandingDir = QString(),
                            int initialStepOverride = -1,
                            bool ephemeralState = false,
                            QObject *parent = nullptr);
    ~WelcomeBackend() override;

    QString uiLanguage() const { return m_state.uiLanguage; }
    bool isArabic() const { return m_state.uiLanguage == QStringLiteral("ar"); }
    bool isLiveSession() const { return m_isLiveSession; }
    int currentStep() const { return m_state.currentStep; }
    bool showOnStartup() const { return m_state.showOnStartup; }
    bool completed() const { return m_state.completed; }

    QString currentTimezone() const { return m_currentTimezone; }
    QStringList availableTimezones() const { return m_availableTimezones; }
    QString currentSystemLocale() const { return m_currentSystemLocale; }
    QString keyboardPreset() const { return m_keyboard.presetId; }
    QVariantList keyboardPresets() const { return SystemConfigHelper::keyboardPresetsVariant(); }

    QVariantList presetCities() const { return PrayerCalculator::presetCitiesVariant(); }
    QVariantList prayerMethods() const { return PrayerCalculator::calculationMethodsVariant(); }
    QVariantList asrSchools() const { return PrayerCalculator::asrSchoolsVariant(); }

    QString prayerCity() const { return m_prayer.city; }
    QString prayerCountry() const { return m_prayer.country; }
    QString prayerLatitude() const { return m_prayer.latitude; }
    QString prayerLongitude() const { return m_prayer.longitude; }
    bool prayerUseCoordinates() const { return m_prayer.useCoordinates; }
    int prayerMethod() const { return m_prayer.method; }
    int prayerSchool() const { return m_prayer.school; }
    bool prayerAddToPanel() const { return m_prayerAddToPanel; }
    bool prayerWidgetPresent() const { return m_prayer.found; }
    QVariantMap prayerPreviewTimes() const { return m_prayerPreview; }
    bool isDetectingLocation() const { return m_isDetectingLocation; }

    QVariantList lookAndFeels() const;
    QVariantList colorSchemes() const;
    QVariantList wallpapers() const;
    QString selectedLookAndFeel() const { return m_selectedLookAndFeel; }
    QString selectedColorScheme() const { return m_selectedColorScheme; }
    QString selectedWallpaper() const { return m_selectedWallpaper; }
    int selectedFontSize() const { return m_selectedFontSize; }

    QVariantList curatedApps() const;
    QString selectedAppCategory() const { return m_selectedAppCategory; }
    QVariantList summaryItems() const;

    QString statusMessage() const { return m_statusMessage; }
    bool statusIsError() const { return m_statusIsError; }
    bool isBusy() const { return m_isBusy; }
    QString installingAppId() const { return m_installingAppId; }

    Q_INVOKABLE void setUiLanguage(const QString &lang);
    Q_INVOKABLE void setCurrentStep(int step);
    Q_INVOKABLE void setShowOnStartup(bool show);

    Q_INVOKABLE void applySystemLocale(const QString &lang);
    Q_INVOKABLE void applyTimezone(const QString &timezone);
    Q_INVOKABLE void applyKeyboardPreset(const QString &presetId);

    Q_INVOKABLE void selectPresetCity(const QString &cityId);
    Q_INVOKABLE void setPrayerCityCountry(const QString &city, const QString &country);
    Q_INVOKABLE void setPrayerCoordinates(const QString &latitude, const QString &longitude);
    Q_INVOKABLE void setPrayerUseCoordinates(bool useCoords);
    Q_INVOKABLE void setPrayerMethod(int methodIndex);
    Q_INVOKABLE void setPrayerSchool(int schoolIndex);
    Q_INVOKABLE void setPrayerAddToPanel(bool add);
    Q_INVOKABLE void detectLocationByIp();
    Q_INVOKABLE void applyPrayerSettings();

    Q_INVOKABLE void selectLookAndFeel(const QString &lookAndFeelId);
    Q_INVOKABLE void selectColorScheme(const QString &schemeId);
    Q_INVOKABLE void selectWallpaper(const QString &wallpaperPath);
    Q_INVOKABLE void selectFontSize(int pointSize);
    Q_INVOKABLE void applyAppearanceSettings();

    Q_INVOKABLE void setSelectedAppCategory(const QString &category);
    Q_INVOKABLE void refreshApps();
    Q_INVOKABLE void launchApp(const QString &appId);
    Q_INVOKABLE void copyAppCommand(const QString &appId);

    Q_INVOKABLE void launchCalamares();
    Q_INVOKABLE void launchSystemSettings(const QString &kcmModule = QString());
    Q_INVOKABLE void launchDiscover();
    Q_INVOKABLE void finishOnboarding();
    Q_INVOKABLE void clearStatus();

Q_SIGNALS:
    void uiLanguageChanged();
    void currentStepChanged();
    void showOnStartupChanged();
    void completedChanged();
    void deviceSettingsChanged();
    void prayerConfigChanged();
    void isDetectingLocationChanged();
    void appearanceChanged();
    void curatedAppsChanged();
    void selectedAppCategoryChanged();
    void summaryChanged();
    void statusChanged();
    void busyChanged();
    void installingAppIdChanged();

private:
    QString trText(const QString &ar, const QString &en) const;
    void setStatus(const QString &message, bool isError = false);
    void persistState();
    void loadTimezones();
    void loadAppearanceCatalog(const QString &devBrandingDir);
    void recomputePrayerPreview();
    bool startDetachedDesktopOrCommand(const QString &desktopPath, const QString &fallbackCmd, const QStringList &args = {});

    QString m_welcomeConfigPath;
    QString m_localeConfigPath;
    QString m_keyboardConfigPath;
    QString m_kdeGlobalsPath;
    QString m_appletsConfigPath;

    WelcomeState m_state;
    bool m_isLiveSession = false;

    QString m_currentTimezone;
    QStringList m_availableTimezones;
    QString m_currentSystemLocale;
    KeyboardState m_keyboard;

    PrayerWidgetConfig m_prayer;
    bool m_prayerAddToPanel = true;
    QVariantMap m_prayerPreview;
    bool m_isDetectingLocation = false;
    QPointer<QNetworkAccessManager> m_netManager;

    QList<LookAndFeelInfo> m_lookAndFeels;
    QList<ColorSchemeInfo> m_colorSchemes;
    QList<WallpaperInfo> m_wallpapers;
    QString m_selectedLookAndFeel;
    QString m_selectedColorScheme;
    QString m_selectedWallpaper;
    int m_selectedFontSize = 10;

    QList<CuratedAppInfo> m_curatedApps;
    QString m_selectedAppCategory = QStringLiteral("all");

    QString m_statusMessage;
    bool m_statusIsError = false;
    bool m_isBusy = false;
    QString m_installingAppId;
    bool m_ephemeralState = false;
    QPointer<QProcess> m_tzProcess;
    QPointer<QProcess> m_installProcess;
};

} // namespace SirajWelcome
