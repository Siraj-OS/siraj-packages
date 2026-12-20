#include "PrayerCalculator.h"

#include <QtMath>
#include <cmath>

namespace SirajWelcome {

namespace {

struct MethodAngles {
    double fajrAngle;
    double ishaParam;
    bool ishaIsMinutes = false;
    double maghribMinutes = 0.0;
};

MethodAngles anglesForMethod(int methodIndex) {
    // Indices match siraj-prayertimeswidget/contents/ui/configGeneral.qml (0..21)
    switch (methodIndex) {
    case 0:  return {16.0, 14.0, false, 0.0}; // Shia Ithna-Ansari
    case 1:  return {18.0, 18.0, false, 0.0}; // Karachi
    case 2:  return {15.0, 15.0, false, 0.0}; // ISNA
    case 3:  return {18.0, 17.0, false, 0.0}; // Muslim World League
    case 4:  return {18.5, 90.0, true,  0.0}; // Umm Al-Qura, Makkah
    case 5:  return {19.5, 17.5, false, 0.0}; // Egyptian General Authority of Survey
    case 6:  return {17.7, 14.0, false, 0.0}; // Institute of Geophysics, Univ. of Tehran
    case 7:  return {19.5, 90.0, true,  0.0}; // Gulf Region
    case 8:  return {18.0, 17.5, false, 0.0}; // Kuwait
    case 9:  return {18.0, 90.0, true,  0.0}; // Qatar
    case 10: return {20.0, 18.0, false, 0.0}; // Singapore (MUIS)
    case 11: return {12.0, 12.0, false, 0.0}; // France (UOIF)
    case 12: return {18.0, 17.0, false, 0.0}; // Diyanet, Turkey
    case 13: return {16.0, 15.0, false, 0.0}; // Russia
    case 14: return {19.0, 17.0, false, 0.0}; // Morocco
    case 15: return {18.2, 18.2, false, 0.0}; // Dubai
    case 16: return {20.0, 18.0, false, 0.0}; // Malaysia (JAKIM)
    case 17: return {18.0, 18.0, false, 0.0}; // Tunisia
    case 18: return {18.0, 17.0, false, 0.0}; // Algeria
    case 19: return {20.0, 18.0, false, 0.0}; // Indonesia (Kemenag)
    case 20: return {18.0, 17.0, false, 0.0}; // Portugal
    case 21: return {18.0, 18.0, false, 0.0}; // Jordan
    default: return {18.0, 17.0, false, 0.0}; // MWL fallback
    }
}

double dtr(double deg) {
    return deg * M_PI / 180.0;
}

double rtd(double rad) {
    return rad * 180.0 / M_PI;
}

double sinDeg(double deg) {
    return std::sin(dtr(deg));
}

double cosDeg(double deg) {
    return std::cos(dtr(deg));
}

double tanDeg(double deg) {
    return std::tan(dtr(deg));
}

double fixAngle(double a) {
    a = a - 360.0 * std::floor(a / 360.0);
    return a < 0.0 ? a + 360.0 : a;
}

double fixHour(double a) {
    a = a - 24.0 * std::floor(a / 24.0);
    return a < 0.0 ? a + 24.0 : a;
}

double julianDate(int year, int month, int day) {
    if (month <= 2) {
        year -= 1;
        month += 12;
    }
    const int A = year / 100;
    const int B = 2 - A + (A / 4);
    return std::floor(365.25 * (year + 4716)) + std::floor(30.6001 * (month + 1)) + day + B - 1524.5;
}

struct SunPos {
    double declination;
    double equationOfTime;
};

SunPos sunPosition(double jd) {
    const double D = jd - 2451545.0;
    const double g = fixAngle(357.529 + 0.98560028 * D);
    const double q = fixAngle(280.459 + 0.98564736 * D);
    const double L = fixAngle(q + 1.915 * sinDeg(g) + 0.020 * sinDeg(2.0 * g));
    const double e = 23.439 - 0.00000036 * D;
    const double sinDecl = sinDeg(e) * sinDeg(L);
    const double d = rtd(std::asin(std::clamp(sinDecl, -1.0, 1.0)));
    const double cosD = cosDeg(d);
    double ratio = (std::abs(cosD) > 1e-9) ? (cosDeg(L) / cosD) : 0.0;
    ratio = std::clamp(ratio, -1.0, 1.0);
    double ra = fixAngle(rtd(std::acos(ratio)));
    if (sinDeg(L) < 0.0) {
        ra = 360.0 - ra;
    }
    const double eqt = q / 15.0 - ra / 15.0;
    return {d, eqt};
}

double computeTimeOffset(double jd, double lat, double angle, double t) {
    const double D = sunPosition(jd + t).declination;
    const double denom = cosDeg(lat) * cosDeg(D);
    if (std::abs(denom) < 1e-9) {
        return std::numeric_limits<double>::quiet_NaN();
    }
    const double val = (sinDeg(angle) - sinDeg(lat) * sinDeg(D)) / denom;
    if (val < -1.0 || val > 1.0) {
        return std::numeric_limits<double>::quiet_NaN();
    }
    const double Z = fixAngle(rtd(std::acos(val)));
    return Z / 15.0;
}

QString formatTime(double rawHours, double timeZoneOffsetHours) {
    if (std::isnan(rawHours) || std::isinf(rawHours)) {
        return QStringLiteral("--:--");
    }
    const double adjusted = fixHour(rawHours + timeZoneOffsetHours);
    int hours = static_cast<int>(std::floor(adjusted));
    int minutes = static_cast<int>(std::floor((adjusted - hours) * 60.0 + 0.5));
    if (minutes >= 60) {
        hours += 1;
        minutes -= 60;
    }
    hours = static_cast<int>(fixHour(hours));
    return QStringLiteral("%1:%2")
        .arg(hours, 2, 10, QLatin1Char('0'))
        .arg(minutes, 2, 10, QLatin1Char('0'));
}

} // namespace

QVariantMap PrayerTimesResult::toVariantMap() const {
    return {
        {QStringLiteral("valid"), valid},
        {QStringLiteral("fajr"), fajr},
        {QStringLiteral("sunrise"), sunrise},
        {QStringLiteral("dhuhr"), dhuhr},
        {QStringLiteral("asr"), asr},
        {QStringLiteral("maghrib"), maghrib},
        {QStringLiteral("isha"), isha},
    };
}

PrayerTimesResult PrayerCalculator::calculate(const QDate &date,
                                              double latitude,
                                              double longitude,
                                              double timeZoneOffsetHours,
                                              int methodIndex,
                                              int asrSchool) {
    PrayerTimesResult res;
    if (!date.isValid() || latitude < -90.0 || latitude > 90.0 || longitude < -180.0 || longitude > 180.0) {
        return res;
    }

    const MethodAngles m = anglesForMethod(methodIndex);
    const double jd = julianDate(date.year(), date.month(), date.day()) - longitude / (15.0 * 24.0);
    const double eqt = sunPosition(jd).equationOfTime;
    const double midDay = fixHour(12.0 - eqt - longitude / 15.0);

    const double sunrise = midDay - computeTimeOffset(jd, latitude, -0.833, -0.25);
    const double sunset = midDay + computeTimeOffset(jd, latitude, -0.833, 0.25);
    const double fajr = midDay - computeTimeOffset(jd, latitude, -m.fajrAngle, -0.3);

    double ishaRaw = 0.0;
    if (m.ishaIsMinutes) {
        ishaRaw = sunset + (m.ishaParam / 60.0);
    } else {
        ishaRaw = midDay + computeTimeOffset(jd, latitude, -m.ishaParam, 0.3);
    }

    const int asrFactor = (asrSchool == 1) ? 2 : 1;
    const double asrDecl = sunPosition(jd + 0.1).declination;
    const double asrAlt = rtd(std::atan(1.0 / (asrFactor + tanDeg(std::abs(latitude - asrDecl)))));
    const double asr = midDay + computeTimeOffset(jd, latitude, asrAlt, 0.1);

    res.valid = true;
    res.fajr = formatTime(fajr, timeZoneOffsetHours);
    res.sunrise = formatTime(sunrise, timeZoneOffsetHours);
    res.dhuhr = formatTime(midDay, timeZoneOffsetHours);
    res.asr = formatTime(asr, timeZoneOffsetHours);
    res.maghrib = formatTime(sunset, timeZoneOffsetHours);
    res.isha = formatTime(ishaRaw, timeZoneOffsetHours);
    return res;
}

QList<CityPreset> PrayerCalculator::presetCities() {
    return {
        {QStringLiteral("cairo"), QStringLiteral("القاهرة"), QStringLiteral("Cairo"), QStringLiteral("مصر"), QStringLiteral("Egypt"), 30.0444, 31.2357, 5, QStringLiteral("Africa/Cairo")},
        {QStringLiteral("giza"), QStringLiteral("الجيزة"), QStringLiteral("Giza"), QStringLiteral("مصر"), QStringLiteral("Egypt"), 30.0131, 31.2089, 5, QStringLiteral("Africa/Cairo")},
        {QStringLiteral("alexandria"), QStringLiteral("الإسكندرية"), QStringLiteral("Alexandria"), QStringLiteral("مصر"), QStringLiteral("Egypt"), 31.2001, 29.9187, 5, QStringLiteral("Africa/Cairo")},
        {QStringLiteral("makkah"), QStringLiteral("مكة المكرمة"), QStringLiteral("Makkah"), QStringLiteral("السعودية"), QStringLiteral("Saudi Arabia"), 21.3891, 39.8579, 4, QStringLiteral("Asia/Riyadh")},
        {QStringLiteral("madinah"), QStringLiteral("المدينة المنورة"), QStringLiteral("Madinah"), QStringLiteral("السعودية"), QStringLiteral("Saudi Arabia"), 24.5247, 39.5692, 4, QStringLiteral("Asia/Riyadh")},
        {QStringLiteral("riyadh"), QStringLiteral("الرياض"), QStringLiteral("Riyadh"), QStringLiteral("السعودية"), QStringLiteral("Saudi Arabia"), 24.7136, 46.6753, 4, QStringLiteral("Asia/Riyadh")},
        {QStringLiteral("jeddah"), QStringLiteral("جدة"), QStringLiteral("Jeddah"), QStringLiteral("السعودية"), QStringLiteral("Saudi Arabia"), 21.4858, 39.1925, 4, QStringLiteral("Asia/Riyadh")},
        {QStringLiteral("dubai"), QStringLiteral("دبي"), QStringLiteral("Dubai"), QStringLiteral("الإمارات"), QStringLiteral("United Arab Emirates"), 25.2048, 55.2708, 15, QStringLiteral("Asia/Dubai")},
        {QStringLiteral("abudhabi"), QStringLiteral("أبوظبي"), QStringLiteral("Abu Dhabi"), QStringLiteral("الإمارات"), QStringLiteral("United Arab Emirates"), 24.4539, 54.3773, 15, QStringLiteral("Asia/Dubai")},
        {QStringLiteral("doha"), QStringLiteral("الدوحة"), QStringLiteral("Doha"), QStringLiteral("قطر"), QStringLiteral("Qatar"), 25.2854, 51.5310, 9, QStringLiteral("Asia/Qatar")},
        {QStringLiteral("kuwait"), QStringLiteral("الكويت"), QStringLiteral("Kuwait City"), QStringLiteral("الكويت"), QStringLiteral("Kuwait"), 29.3759, 47.9774, 8, QStringLiteral("Asia/Kuwait")},
        {QStringLiteral("muscat"), QStringLiteral("مسقط"), QStringLiteral("Muscat"), QStringLiteral("عُمان"), QStringLiteral("Oman"), 23.5880, 58.3829, 7, QStringLiteral("Asia/Muscat")},
        {QStringLiteral("manama"), QStringLiteral("المنامة"), QStringLiteral("Manama"), QStringLiteral("البحرين"), QStringLiteral("Bahrain"), 26.2285, 50.5860, 7, QStringLiteral("Asia/Bahrain")},
        {QStringLiteral("amman"), QStringLiteral("عمّان"), QStringLiteral("Amman"), QStringLiteral("الأردن"), QStringLiteral("Jordan"), 31.9454, 35.9284, 21, QStringLiteral("Asia/Amman")},
        {QStringLiteral("jerusalem"), QStringLiteral("القدس"), QStringLiteral("Jerusalem"), QStringLiteral("فلسطين"), QStringLiteral("Palestine"), 31.7683, 35.2137, 21, QStringLiteral("Asia/Jerusalem")},
        {QStringLiteral("beirut"), QStringLiteral("بيروت"), QStringLiteral("Beirut"), QStringLiteral("لبنان"), QStringLiteral("Lebanon"), 33.8938, 35.5018, 3, QStringLiteral("Asia/Beirut")},
        {QStringLiteral("damascus"), QStringLiteral("دمشق"), QStringLiteral("Damascus"), QStringLiteral("سوريا"), QStringLiteral("Syria"), 33.5138, 36.2765, 3, QStringLiteral("Asia/Damascus")},
        {QStringLiteral("baghdad"), QStringLiteral("بغداد"), QStringLiteral("Baghdad"), QStringLiteral("العراق"), QStringLiteral("Iraq"), 33.3152, 44.3661, 3, QStringLiteral("Asia/Baghdad")},
        {QStringLiteral("rabat"), QStringLiteral("الرباط"), QStringLiteral("Rabat"), QStringLiteral("المغرب"), QStringLiteral("Morocco"), 34.0209, -6.8416, 14, QStringLiteral("Africa/Casablanca")},
        {QStringLiteral("casablanca"), QStringLiteral("الدار البيضاء"), QStringLiteral("Casablanca"), QStringLiteral("المغرب"), QStringLiteral("Morocco"), 33.5731, -7.5898, 14, QStringLiteral("Africa/Casablanca")},
        {QStringLiteral("tunis"), QStringLiteral("تونس"), QStringLiteral("Tunis"), QStringLiteral("تونس"), QStringLiteral("Tunisia"), 36.8065, 10.1815, 17, QStringLiteral("Africa/Tunis")},
        {QStringLiteral("algiers"), QStringLiteral("الجزائر"), QStringLiteral("Algiers"), QStringLiteral("الجزائر"), QStringLiteral("Algeria"), 36.7538, 3.0588, 18, QStringLiteral("Africa/Algiers")},
        {QStringLiteral("khartoum"), QStringLiteral("الخرطوم"), QStringLiteral("Khartoum"), QStringLiteral("السودان"), QStringLiteral("Sudan"), 15.5007, 32.5599, 5, QStringLiteral("Africa/Khartoum")},
        {QStringLiteral("istanbul"), QStringLiteral("إسطنبول"), QStringLiteral("Istanbul"), QStringLiteral("تركيا"), QStringLiteral("Turkey"), 41.0082, 28.9784, 12, QStringLiteral("Europe/Istanbul")},
        {QStringLiteral("kualalumpur"), QStringLiteral("كوالالمبور"), QStringLiteral("Kuala Lumpur"), QStringLiteral("ماليزيا"), QStringLiteral("Malaysia"), 3.1390, 101.6869, 16, QStringLiteral("Asia/Kuala_Lumpur")},
        {QStringLiteral("jakarta"), QStringLiteral("جاكرتا"), QStringLiteral("Jakarta"), QStringLiteral("إندونيسيا"), QStringLiteral("Indonesia"), -6.2088, 106.8456, 19, QStringLiteral("Asia/Jakarta")},
        {QStringLiteral("london"), QStringLiteral("لندن"), QStringLiteral("London"), QStringLiteral("المملكة المتحدة"), QStringLiteral("United Kingdom"), 51.5072, -0.1276, 3, QStringLiteral("Europe/London")},
        {QStringLiteral("paris"), QStringLiteral("باريس"), QStringLiteral("Paris"), QStringLiteral("فرنسا"), QStringLiteral("France"), 48.8566, 2.3522, 11, QStringLiteral("Europe/Paris")},
        {QStringLiteral("berlin"), QStringLiteral("برلين"), QStringLiteral("Berlin"), QStringLiteral("ألمانيا"), QStringLiteral("Germany"), 52.5200, 13.4050, 3, QStringLiteral("Europe/Berlin")},
        {QStringLiteral("newyork"), QStringLiteral("نيويورك"), QStringLiteral("New York"), QStringLiteral("الولايات المتحدة"), QStringLiteral("United States"), 40.7128, -74.0060, 2, QStringLiteral("America/New_York")},
        {QStringLiteral("toronto"), QStringLiteral("تورونتو"), QStringLiteral("Toronto"), QStringLiteral("كندا"), QStringLiteral("Canada"), 43.6532, -79.3832, 2, QStringLiteral("America/Toronto")},
    };
}

QVariantList PrayerCalculator::presetCitiesVariant() {
    QVariantList out;
    const auto list = presetCities();
    for (const CityPreset &c : list) {
        out.append(QVariantMap{
            {QStringLiteral("id"), c.id},
            {QStringLiteral("nameAr"), c.nameAr},
            {QStringLiteral("nameEn"), c.nameEn},
            {QStringLiteral("countryAr"), c.countryAr},
            {QStringLiteral("countryEn"), c.countryEn},
            {QStringLiteral("latitude"), c.latitude},
            {QStringLiteral("longitude"), c.longitude},
            {QStringLiteral("methodIndex"), c.methodIndex},
            {QStringLiteral("timezone"), c.timezone},
        });
    }
    return out;
}

QVariantList PrayerCalculator::calculationMethodsVariant() {
    struct Entry {
        int id;
        const char *ar;
        const char *en;
    };
    static const Entry methods[] = {
        {0,  "الشيعة الاثنا عشرية", "Shia Ithna-Ansari"},
        {1,  "جامعة العلوم الإسلامية بكراتشي", "University of Islamic Sciences, Karachi"},
        {2,  "الجمعية الإسلامية لأمريكا الشمالية (ISNA)", "Islamic Society of North America (ISNA)"},
        {3,  "رابطة العالم الإسلامي", "Muslim World League"},
        {4,  "جامعة أم القرى بمكة المكرمة", "Umm Al-Qura University, Makkah"},
        {5,  "الهيئة العامة المصرية للمساحة", "Egyptian General Authority of Survey"},
        {6,  "معهد الجيوفيزياء بجامعة طهران", "Institute of Geophysics, University of Tehran"},
        {7,  "منطقة الخليج", "Gulf Region"},
        {8,  "الكويت", "Kuwait"},
        {9,  "قطر", "Qatar"},
        {10, "مجلس الشؤون الإسلامية بسنغافورة", "Majlis Ugama Islam Singapura, Singapore"},
        {11, "اتحاد المنظمات الإسلامية بفرنسا", "Union Organization Islamic de France"},
        {12, "رئاسة الشؤون الدينية التركية", "Diyanet İşleri Başkanlığı, Turkey"},
        {13, "الإدارة الدينية لمسلمي روسيا", "Spiritual Administration of Muslims of Russia"},
        {14, "المغرب", "Morocco"},
        {15, "دبي", "Dubai"},
        {16, "إدارة التنمية الإسلامية الماليزية", "JAKIM, Malaysia"},
        {17, "تونس", "Tunisia"},
        {18, "الجزائر", "Algeria"},
        {19, "وزارة الشؤون الدينية في إندونيسيا", "Kementerian Agama, Indonesia"},
        {20, "الجماعة الإسلامية في لشبونة", "Comunidade Islâmica de Lisboa"},
        {21, "وزارة الأوقاف الأردنية", "Ministry of Awqaf, Jordan"},
    };
    QVariantList list;
    for (const auto &m : methods) {
        list.append(QVariantMap{
            {QStringLiteral("id"), m.id},
            {QStringLiteral("ar"), QString::fromUtf8(m.ar)},
            {QStringLiteral("en"), QString::fromUtf8(m.en)},
        });
    }
    return list;
}

QVariantList PrayerCalculator::asrSchoolsVariant() {
    return {
        QVariantMap{{QStringLiteral("id"), 0}, {QStringLiteral("ar"), QStringLiteral("الشافعي / المالكي / الحنبلي (القياسي)")}, {QStringLiteral("en"), QStringLiteral("Shafi / Maliki / Hanbali (Standard)")}},
        QVariantMap{{QStringLiteral("id"), 1}, {QStringLiteral("ar"), QStringLiteral("الحنفي")}, {QStringLiteral("en"), QStringLiteral("Hanafi")}},
    };
}

int PrayerCalculator::methodIndexForCountry(const QString &country) {
    const QString c = country.toLower();
    if (c.isEmpty()) return 3;
    if (c.contains(QStringLiteral("egypt")) || c.contains(QStringLiteral("مصر"))) return 5;
    if (c.contains(QStringLiteral("morocco")) || c.contains(QStringLiteral("المغرب"))) return 14;
    if (c.contains(QStringLiteral("pakistan")) || c.contains(QStringLiteral("bangladesh")) || c.contains(QStringLiteral("india")) || c.contains(QStringLiteral("afghanistan"))) return 1;
    if (c.contains(QStringLiteral("usa")) || c.contains(QStringLiteral("america")) || c.contains(QStringLiteral("canada")) || c.contains(QStringLiteral("united states"))) return 2;
    if (c.contains(QStringLiteral("saudi")) || c.contains(QStringLiteral("السعودية"))) return 4;
    if (c.contains(QStringLiteral("iran"))) return 6;
    if (c.contains(QStringLiteral("gulf")) || c.contains(QStringLiteral("bahrain")) || c.contains(QStringLiteral("oman")) || c.contains(QStringLiteral("yemen"))) return 7;
    if (c.contains(QStringLiteral("kuwait")) || c.contains(QStringLiteral("الكويت"))) return 8;
    if (c.contains(QStringLiteral("qatar")) || c.contains(QStringLiteral("قطر"))) return 9;
    if (c.contains(QStringLiteral("singapore"))) return 10;
    if (c.contains(QStringLiteral("france"))) return 11;
    if (c.contains(QStringLiteral("turkey")) || c.contains(QStringLiteral("turkiye")) || c.contains(QStringLiteral("تركيا"))) return 12;
    if (c.contains(QStringLiteral("russia"))) return 13;
    if (c.contains(QStringLiteral("uae")) || c.contains(QStringLiteral("united arab emirates")) || c.contains(QStringLiteral("dubai")) || c.contains(QStringLiteral("الإمارات"))) return 15;
    if (c.contains(QStringLiteral("malaysia"))) return 16;
    if (c.contains(QStringLiteral("tunisia")) || c.contains(QStringLiteral("تونس"))) return 17;
    if (c.contains(QStringLiteral("algeria")) || c.contains(QStringLiteral("الجزائر"))) return 18;
    if (c.contains(QStringLiteral("indonesia"))) return 19;
    if (c.contains(QStringLiteral("portugal"))) return 20;
    if (c.contains(QStringLiteral("jordan")) || c.contains(QStringLiteral("الأردن")) || c.contains(QStringLiteral("palestine")) || c.contains(QStringLiteral("فلسطين"))) return 21;
    return 3;
}

} // namespace SirajWelcome
