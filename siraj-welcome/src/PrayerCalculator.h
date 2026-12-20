#pragma once

#include <QDate>
#include <QList>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

namespace SirajWelcome {

struct PrayerTimesResult {
    bool valid = false;
    QString fajr = QStringLiteral("--:--");
    QString sunrise = QStringLiteral("--:--");
    QString dhuhr = QStringLiteral("--:--");
    QString asr = QStringLiteral("--:--");
    QString maghrib = QStringLiteral("--:--");
    QString isha = QStringLiteral("--:--");

    QVariantMap toVariantMap() const;
};

struct CityPreset {
    QString id;
    QString nameAr;
    QString nameEn;
    QString countryAr;
    QString countryEn;
    double latitude = 0.0;
    double longitude = 0.0;
    int methodIndex = 3;
    QString timezone;
};

class PrayerCalculator {
public:
    static PrayerTimesResult calculate(const QDate &date,
                                       double latitude,
                                       double longitude,
                                       double timeZoneOffsetHours,
                                       int methodIndex,
                                       int asrSchool);

    static QList<CityPreset> presetCities();
    static QVariantList presetCitiesVariant();
    static QVariantList calculationMethodsVariant();
    static QVariantList asrSchoolsVariant();
    static int methodIndexForCountry(const QString &country);
};

} // namespace SirajWelcome
