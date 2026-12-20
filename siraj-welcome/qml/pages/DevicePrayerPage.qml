import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

Controls.ScrollView {
    id: page
    required property var rootWindow
    contentWidth: availableWidth
    leftPadding: 24
    rightPadding: 24
    clip: true

    property string tzFilterText: ""
    property string pendingTimezone: welcomeBackend.currentTimezone
    property string pendingKeyboardPreset: welcomeBackend.keyboardPreset

    readonly property var filteredTimezones: {
        const list = welcomeBackend.availableTimezones
        const q = tzFilterText.trim().toLowerCase()
        if (q.length === 0) {
            return list
        }
        const out = []
        for (let i = 0; i < list.length; ++i) {
            if (list[i].toLowerCase().indexOf(q) !== -1) {
                out.push(list[i])
            }
        }
        if (out.indexOf(pendingTimezone) === -1 && pendingTimezone.length > 0) {
            out.unshift(pendingTimezone)
        }
        return out
    }

    Connections {
        target: welcomeBackend
        function onDeviceSettingsChanged() {
            page.pendingTimezone = welcomeBackend.currentTimezone
            page.pendingKeyboardPreset = welcomeBackend.keyboardPreset
        }
    }

    ColumnLayout {
        width: Math.min(page.availableWidth - 48, 700)
        anchors.horizontalCenter: parent.horizontalCenter
        spacing: 8

        Item { Layout.preferredHeight: 0 }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 2

            Controls.Label {
                Layout.fillWidth: true
                text: rootWindow.tr("إعداد الجهاز ومواقيت الصلاة", "Device Setup & Prayer Times")
                font.pixelSize: 21
                font.bold: true
                color: rootWindow.textPrimary
                horizontalAlignment: rootWindow.isArabic ? Text.AlignRight : Text.AlignLeft
            }

            Controls.Label {
                Layout.fillWidth: true
                text: rootWindow.tr(
                    "راجع المنطقة الزمنية ولوحة المفاتيح، واضبط موقعك ليحسب ويدجت الصلاة الأوقات محلياً بدقة.",
                    "Confirm your timezone and keyboard layout, and set your location for the Prayer Times Plasma widget."
                )
                font.pixelSize: 12
                color: rootWindow.textSecondary
                wrapMode: Text.WordWrap
                horizontalAlignment: rootWindow.isArabic ? Text.AlignRight : Text.AlignLeft
            }
        }

        // Section 1: Timezone & Keyboard
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: regionCol.implicitHeight + 22
            radius: 12
            color: rootWindow.cardBg
            border.width: 1
            border.color: rootWindow.cardBorder

            ColumnLayout {
                id: regionCol
                anchors {
                    left: parent.left
                    right: parent.right
                    verticalCenter: parent.verticalCenter
                    margins: 12
                }
                spacing: 6

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 6

                    Kirigami.Icon {
                        Layout.preferredWidth: 20
                        Layout.preferredHeight: 20
                        source: "preferences-system-time"
                        color: rootWindow.skyBlue
                    }

                    Controls.Label {
                        Layout.fillWidth: true
                        text: rootWindow.tr("المنطقة الزمنية ولوحة المفاتيح", "Timezone & Keyboard Layout")
                        font.pixelSize: 15
                        font.bold: true
                        color: rootWindow.textPrimary
                        horizontalAlignment: rootWindow.isArabic ? Text.AlignRight : Text.AlignLeft
                    }

                    Controls.Button {
                        flat: true
                        icon.name: "configure"
                        text: rootWindow.tr("إعدادات المنطقة المتقدمة", "Region KCM")
                        onClicked: welcomeBackend.launchSystemSettings("kcm_regionandlang")
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 6

                    Controls.TextField {
                        Layout.preferredWidth: 180
                        placeholderText: rootWindow.tr("بحث: Cairo أو Riyadh", "Filter: Cairo, Riyadh")
                        text: page.tzFilterText
                        onTextChanged: page.tzFilterText = text
                    }

                    Controls.ComboBox {
                        id: tzCombo
                        Layout.fillWidth: true
                        model: page.filteredTimezones
                        currentIndex: Math.max(0, page.filteredTimezones.indexOf(page.pendingTimezone))
                        onActivated: index => {
                            if (index >= 0 && index < page.filteredTimezones.length) {
                                page.pendingTimezone = page.filteredTimezones[index]
                            }
                        }
                    }

                    Controls.Button {
                        enabled: !welcomeBackend.isBusy && page.pendingTimezone.length > 0
                        text: rootWindow.tr("تطبيق المنطقة", "Apply TZ")
                        icon.name: "dialog-ok-apply"
                        onClicked: welcomeBackend.applyTimezone(page.pendingTimezone)
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 6

                    Controls.Label {
                        text: rootWindow.tr("تخطيط لوحة المفاتيح:", "Keyboard layout:")
                        font.pixelSize: 13
                        color: rootWindow.textSecondary
                    }

                    Controls.ComboBox {
                        id: kbCombo
                        Layout.fillWidth: true
                        model: welcomeBackend.keyboardPresets
                        textRole: rootWindow.isArabic ? "nameAr" : "nameEn"
                        currentIndex: {
                            const arr = welcomeBackend.keyboardPresets
                            for (let i = 0; i < arr.length; ++i) {
                                if (arr[i].id === page.pendingKeyboardPreset) return i
                            }
                            return 0
                        }
                        onActivated: index => {
                            const arr = welcomeBackend.keyboardPresets
                            if (index >= 0 && index < arr.length) {
                                page.pendingKeyboardPreset = arr[index].id
                            }
                        }
                    }

                    Controls.Button {
                        text: rootWindow.tr("تطبيق التخطيط", "Apply Layout")
                        icon.name: "preferences-desktop-keyboard"
                        onClicked: welcomeBackend.applyKeyboardPreset(page.pendingKeyboardPreset)
                    }
                }
            }
        }

        // Section 2: Prayer Times Setup
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: prayerCol.implicitHeight + 22
            radius: 12
            color: rootWindow.cardBg
            border.width: 1
            border.color: rootWindow.cardBorder

            ColumnLayout {
                id: prayerCol
                anchors {
                    left: parent.left
                    right: parent.right
                    verticalCenter: parent.verticalCenter
                    margins: 12
                }
                spacing: 6

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 6

                    Kirigami.Icon {
                        Layout.preferredWidth: 22
                        Layout.preferredHeight: 22
                        source: "qrc:/org/sirajos/welcome/assets/mosque.svg"
                        isMask: true
                        color: rootWindow.amber
                    }

                    Controls.Label {
                        Layout.fillWidth: true
                        text: rootWindow.tr("إعداد موقع مواقيت الصلاة (ساعة الصلاة)", "Prayer Times Widget Location")
                        font.pixelSize: 15
                        font.bold: true
                        color: rootWindow.textPrimary
                        horizontalAlignment: rootWindow.isArabic ? Text.AlignRight : Text.AlignLeft
                    }

                    Controls.Button {
                        enabled: !welcomeBackend.isDetectingLocation
                        icon.name: "find-location"
                        text: welcomeBackend.isDetectingLocation
                            ? rootWindow.tr("جارٍ التحديد...", "Detecting...")
                            : rootWindow.tr("اكتشاف بالإنترنت", "Auto-Detect (IP)")
                        onClicked: welcomeBackend.detectLocationByIp()
                    }
                }

                Kirigami.InlineMessage {
                    Layout.fillWidth: true
                    visible: true
                    type: Kirigami.MessageType.Information
                    text: rootWindow.tr(
                        "تُحفظ إحداثياتك محلياً على جهازك لويدجت «ساعة الصلاة» فقط. اختيار المدينة أدناه يعمل بالكامل دون إنترنت؛ زر «اكتشاف بالإنترنت» يتصل بخدمة freeipapi.com فقط عند ضغطك عليه.",
                        "Your location is stored locally for the Prayer Times widget only. Choosing a city below works fully offline; 'Auto-Detect (IP)' queries freeipapi.com only when clicked."
                    )
                }

                // Quick Preset City + Method Row
                GridLayout {
                    Layout.fillWidth: true
                    columns: width > 560 ? 2 : 1
                    columnSpacing: 12
                    rowSpacing: 10

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 4

                        Controls.Label {
                            Layout.fillWidth: true
                            text: rootWindow.tr("اختر مدينة جاهزة (دون إنترنت):", "Quick City Preset (Offline):")
                            font.pixelSize: 12
                            color: rootWindow.textSecondary
                            horizontalAlignment: rootWindow.isArabic ? Text.AlignRight : Text.AlignLeft
                        }

                        Controls.ComboBox {
                            id: presetCityCombo
                            Layout.fillWidth: true
                            model: welcomeBackend.presetCities
                            textRole: rootWindow.isArabic ? "nameAr" : "nameEn"
                            currentIndex: {
                                const cities = welcomeBackend.presetCities
                                const cur = welcomeBackend.prayerCity.toLowerCase()
                                for (let i = 0; i < cities.length; ++i) {
                                    if (cities[i].nameEn.toLowerCase() === cur) return i
                                }
                                return 0
                            }
                            onActivated: index => {
                                const cities = welcomeBackend.presetCities
                                if (index >= 0 && index < cities.length) {
                                    welcomeBackend.selectPresetCity(cities[index].id)
                                }
                            }
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 4

                        Controls.Label {
                            Layout.fillWidth: true
                            text: rootWindow.tr("طريقة الحساب الفقهية:", "Calculation Method:")
                            font.pixelSize: 12
                            color: rootWindow.textSecondary
                            horizontalAlignment: rootWindow.isArabic ? Text.AlignRight : Text.AlignLeft
                        }

                        Controls.ComboBox {
                            id: methodCombo
                            Layout.fillWidth: true
                            model: welcomeBackend.prayerMethods
                            textRole: rootWindow.isArabic ? "ar" : "en"
                            currentIndex: welcomeBackend.prayerMethod
                            onActivated: index => welcomeBackend.setPrayerMethod(index)
                        }
                    }
                }

                // Manual City, Country, Coordinates, Asr School
                GridLayout {
                    Layout.fillWidth: true
                    columns: width > 560 ? 4 : 2
                    columnSpacing: 10
                    rowSpacing: 8

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 4
                        Controls.Label {
                            text: rootWindow.tr("المدينة", "City")
                            font.pixelSize: 12
                            color: rootWindow.textSecondary
                        }
                        Controls.TextField {
                            id: cityInput
                            Layout.fillWidth: true
                            text: welcomeBackend.prayerCity
                            placeholderText: rootWindow.tr("القاهرة", "Cairo")
                            onEditingFinished: welcomeBackend.setPrayerCityCountry(text, countryInput.text)
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 4
                        Controls.Label {
                            text: rootWindow.tr("الدولة", "Country")
                            font.pixelSize: 12
                            color: rootWindow.textSecondary
                        }
                        Controls.TextField {
                            id: countryInput
                            Layout.fillWidth: true
                            text: welcomeBackend.prayerCountry
                            placeholderText: rootWindow.tr("مصر", "Egypt")
                            onEditingFinished: welcomeBackend.setPrayerCityCountry(cityInput.text, text)
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 4
                        Controls.Label {
                            text: rootWindow.tr("خط العرض (Lat)", "Latitude")
                            font.pixelSize: 12
                            color: rootWindow.textSecondary
                        }
                        Controls.TextField {
                            id: latInput
                            Layout.fillWidth: true
                            text: welcomeBackend.prayerLatitude
                            font.family: "JetBrainsMono Nerd Font"
                            validator: DoubleValidator { bottom: -90.0; top: 90.0; decimals: 6 }
                            onTextEdited: welcomeBackend.setPrayerCoordinates(text, lonInput.text)
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 4
                        Controls.Label {
                            text: rootWindow.tr("خط الطول (Lon)", "Longitude")
                            font.pixelSize: 12
                            color: rootWindow.textSecondary
                        }
                        Controls.TextField {
                            id: lonInput
                            Layout.fillWidth: true
                            text: welcomeBackend.prayerLongitude
                            font.family: "JetBrainsMono Nerd Font"
                            validator: DoubleValidator { bottom: -180.0; top: 180.0; decimals: 6 }
                            onTextEdited: welcomeBackend.setPrayerCoordinates(latInput.text, text)
                        }
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10

                    Controls.Label {
                        text: rootWindow.tr("مذهب صلاة العصر:", "Asr School:")
                        font.pixelSize: 13
                        color: rootWindow.textSecondary
                    }

                    Controls.ComboBox {
                        Layout.fillWidth: true
                        model: welcomeBackend.asrSchools
                        textRole: rootWindow.isArabic ? "ar" : "en"
                        currentIndex: welcomeBackend.prayerSchool
                        onActivated: index => welcomeBackend.setPrayerSchool(index)
                    }

                    Controls.CheckBox {
                        checked: welcomeBackend.prayerUseCoordinates
                        text: rootWindow.tr("حساب بالإحداثيات الدقيقة", "Use exact coordinates")
                        onToggled: welcomeBackend.setPrayerUseCoordinates(checked)
                    }
                }

                // Live Calculated Prayer Preview Strip
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: previewGrid.implicitHeight + 20
                    radius: 10
                    color: rootWindow.cardAltBg
                    border.width: 1
                    border.color: rootWindow.cardBorder

                    ColumnLayout {
                        id: previewGrid
                        anchors {
                            left: parent.left
                            right: parent.right
                            verticalCenter: parent.verticalCenter
                            margins: 10
                        }
                        spacing: 6

                        Controls.Label {
                            Layout.fillWidth: true
                            text: rootWindow.tr(
                                "معاينة أوقات اليوم المحسوبة محلياً (" + (welcomeBackend.prayerCity || "الموقع المحدد") + ")",
                                "Live Offline Prayer Times Preview (" + (welcomeBackend.prayerCity || "Selected Location") + ")"
                            )
                            font.pixelSize: 12
                            font.bold: true
                            color: rootWindow.amber
                            horizontalAlignment: rootWindow.isArabic ? Text.AlignRight : Text.AlignLeft
                        }

                        GridLayout {
                            Layout.fillWidth: true
                            columns: 6
                            columnSpacing: 8
                            rowSpacing: 4

                            Repeater {
                                model: [
                                    { ar: "الفجر", en: "Fajr", key: "fajr" },
                                    { ar: "الشروق", en: "Sunrise", key: "sunrise" },
                                    { ar: "الظهر", en: "Dhuhr", key: "dhuhr" },
                                    { ar: "العصر", en: "Asr", key: "asr" },
                                    { ar: "المغرب", en: "Maghrib", key: "maghrib" },
                                    { ar: "العشاء", en: "Isha", key: "isha" }
                                ]

                                delegate: ColumnLayout {
                                    required property var modelData
                                    Layout.fillWidth: true
                                    spacing: 2

                                    Controls.Label {
                                        Layout.fillWidth: true
                                        horizontalAlignment: Text.AlignHCenter
                                        text: rootWindow.isArabic ? modelData.ar : modelData.en
                                        font.pixelSize: 12
                                        color: rootWindow.textSecondary
                                    }

                                    Controls.Label {
                                        Layout.fillWidth: true
                                        horizontalAlignment: Text.AlignHCenter
                                        text: welcomeBackend.prayerPreviewTimes[modelData.key] || "--:--"
                                        font.pixelSize: 14
                                        font.bold: true
                                        font.family: "JetBrainsMono Nerd Font"
                                        color: rootWindow.textPrimary
                                    }
                                }
                            }
                        }
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10

                    Controls.CheckBox {
                        Layout.fillWidth: true
                        checked: welcomeBackend.prayerAddToPanel
                        onToggled: welcomeBackend.setPrayerAddToPanel(checked)
                        text: welcomeBackend.prayerWidgetPresent
                            ? rootWindow.tr("تحديث ويدجت «ساعة الصلاة» في الشريط مباشرة", "Update existing Prayer Times widget directly")
                            : rootWindow.tr("إضافة ويدجت «ساعة الصلاة» إلى الشريط تلقائياً عند الحفظ", "Add Prayer Times widget to panel automatically on save")
                    }

                    Controls.Button {
                        highlighted: true
                        icon.name: "dialog-ok-apply"
                        text: rootWindow.tr("حفظ في ويدجت الصلاة", "Save to Prayer Widget")
                        onClicked: {
                            welcomeBackend.setPrayerCityCountry(cityInput.text, countryInput.text)
                            welcomeBackend.setPrayerCoordinates(latInput.text, lonInput.text)
                            welcomeBackend.applyPrayerSettings()
                        }
                    }
                }
            }
        }

        Item { Layout.preferredHeight: 12 }
    }
}
