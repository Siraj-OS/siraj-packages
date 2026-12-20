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

    ColumnLayout {
        width: Math.min(page.availableWidth - 48, 700)
        anchors.horizontalCenter: parent.horizontalCenter
        spacing: 20

        Item { Layout.preferredHeight: 10 }

        // Hero Welcome Header
        RowLayout {
            Layout.fillWidth: true
            spacing: 18

            Image {
                Layout.preferredWidth: 72
                Layout.preferredHeight: 72
                fillMode: Image.PreserveAspectFit
                source: rootWindow.darkBg
                    ? "qrc:/org/sirajos/welcome/assets/siraj-badge-blue.svg"
                    : "qrc:/org/sirajos/welcome/assets/siraj-mark-color.svg"
                sourceSize: Qt.size(96, 96)
                smooth: true
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 6

                Controls.Label {
                    Layout.fillWidth: true
                    text: rootWindow.tr(
                        "أهلاً بك في سراج 1.0 (نور)",
                        "Welcome to Siraj OS 1.0 (Noor)"
                    )
                    font.pixelSize: 24
                    font.bold: true
                    color: rootWindow.textPrimary
                    wrapMode: Text.WordWrap
                    horizontalAlignment: rootWindow.isArabic ? Text.AlignRight : Text.AlignLeft
                }

                Controls.Label {
                    Layout.fillWidth: true
                    text: rootWindow.tr(
                        "نظام هادئ مبني على Fedora 45 وواجهة KDE Plasma، مُهيّأ بالخطوط العربية ومواقيت الصلاة، مع مساحة تختار فيها تطبيقاتك.",
                        "A calm Fedora 45 & KDE Plasma desktop with Arabic typography, offline prayer times, and room to choose the apps you need."
                    )
                    font.pixelSize: 14
                    color: rootWindow.textSecondary
                    wrapMode: Text.WordWrap
                    lineHeight: 1.35
                    horizontalAlignment: rootWindow.isArabic ? Text.AlignRight : Text.AlignLeft
                }
            }
        }

        // Conditional Live ISO Banner
        Rectangle {
            visible: welcomeBackend.isLiveSession
            Layout.fillWidth: true
            Layout.preferredHeight: liveRow.implicitHeight + 28
            radius: 12
            color: Qt.rgba(rootWindow.skyBlue.r, rootWindow.skyBlue.g, rootWindow.skyBlue.b, 0.11)
            border.width: 1
            border.color: Qt.rgba(rootWindow.skyBlue.r, rootWindow.skyBlue.g, rootWindow.skyBlue.b, 0.40)

            RowLayout {
                id: liveRow
                anchors {
                    left: parent.left
                    right: parent.right
                    verticalCenter: parent.verticalCenter
                    margins: 14
                }
                spacing: 14

                Kirigami.Icon {
                    Layout.preferredWidth: 32
                    Layout.preferredHeight: 32
                    source: "system-software-install"
                    color: rootWindow.skyBlue
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 3

                    Controls.Label {
                        Layout.fillWidth: true
                        text: rootWindow.tr(
                            "أنت تستخدم نسخة التجربة الحيّة (Live ISO)",
                            "You are running the Siraj Live ISO session"
                        )
                        font.bold: true
                        font.pixelSize: 14
                        color: rootWindow.textPrimary
                        horizontalAlignment: rootWindow.isArabic ? Text.AlignRight : Text.AlignLeft
                    }

                    Controls.Label {
                        Layout.fillWidth: true
                        text: rootWindow.tr(
                            "يمكنك استكشاف النظام بحريّة، وعندما تكون جاهزاً لتثبيت سراج على القرص افتح مثبّت Calamares مباشرة.",
                            "Feel free to explore the desktop, and launch the Calamares installer whenever you are ready to install to disk."
                        )
                        font.pixelSize: 13
                        color: rootWindow.textSecondary
                        wrapMode: Text.WordWrap
                        horizontalAlignment: rootWindow.isArabic ? Text.AlignRight : Text.AlignLeft
                    }
                }

                Controls.Button {
                    highlighted: true
                    text: rootWindow.tr("تثبيت النظام", "Install Siraj")
                    icon.name: "system-software-install"
                    onClicked: welcomeBackend.launchCalamares()
                }
            }
        }

        // Language Selection Section
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 10

            Controls.Label {
                Layout.fillWidth: true
                text: rootWindow.tr("اختر لغة الواجهة", "Choose Interface Language")
                font.pixelSize: 16
                font.bold: true
                color: rootWindow.textPrimary
                horizontalAlignment: rootWindow.isArabic ? Text.AlignRight : Text.AlignLeft
            }

            Controls.Label {
                Layout.fillWidth: true
                text: rootWindow.tr(
                    "يتحوّل اتجاه الواجهة فوراً بين اليمين لليسار والعكس، ولن تتغير لغة النظام إلا عند طلبك تطبيقها.",
                    "The welcome walkthrough mirrors immediately between RTL and LTR. System-wide locale only updates when you apply it."
                )
                font.pixelSize: 13
                color: rootWindow.textSecondary
                wrapMode: Text.WordWrap
                horizontalAlignment: rootWindow.isArabic ? Text.AlignRight : Text.AlignLeft
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                Repeater {
                    model: [
                        {
                            code: "ar",
                            title: "العربية",
                            subtitle: "واجهة عربية كاملة باتجاه يمين إلى يسار (RTL)",
                            badge: "موصى به • عربي"
                        },
                        {
                            code: "en",
                            title: "English",
                            subtitle: "Full English interface with Left-to-Right (LTR) layout",
                            badge: "English • LTR"
                        }
                    ]

                    delegate: Rectangle {
                        id: langCard
                        required property var modelData
                        readonly property bool selected: welcomeBackend.uiLanguage === modelData.code

                        Layout.fillWidth: true
                        Layout.preferredHeight: Math.max(96, langCardCol.implicitHeight + 28)
                        radius: 12
                        color: selected
                            ? Qt.rgba(rootWindow.emerald.r, rootWindow.emerald.g, rootWindow.emerald.b, 0.14)
                            : (langHover.hovered ? rootWindow.cardAltBg : rootWindow.cardBg)
                        border.width: selected ? 1.5 : 1
                        border.color: selected ? rootWindow.emerald : rootWindow.cardBorder

                        HoverHandler { id: langHover }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: welcomeBackend.setUiLanguage(langCard.modelData.code)
                        }

                        ColumnLayout {
                            id: langCardCol
                            anchors {
                                left: parent.left
                                right: parent.right
                                verticalCenter: parent.verticalCenter
                                margins: 14
                            }
                            spacing: 6

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 8

                                Controls.Label {
                                    Layout.fillWidth: true
                                    text: langCard.modelData.title
                                    font.pixelSize: 16
                                    font.bold: true
                                    color: rootWindow.textPrimary
                                    horizontalAlignment: rootWindow.isArabic ? Text.AlignRight : Text.AlignLeft
                                }

                                Rectangle {
                                    radius: 6
                                    Layout.preferredHeight: 22
                                    Layout.preferredWidth: badgeLbl.implicitWidth + 14
                                    color: langCard.selected ? rootWindow.emeraldFill : rootWindow.cardAltBg

                                    Controls.Label {
                                        id: badgeLbl
                                        anchors.centerIn: parent
                                        text: langCard.modelData.badge
                                        font.pixelSize: 11
                                        font.bold: langCard.selected
                                        color: langCard.selected ? "#FFFFFF" : rootWindow.textSecondary
                                    }
                                }
                            }

                            Controls.Label {
                                Layout.fillWidth: true
                                text: langCard.modelData.subtitle
                                font.pixelSize: 12
                                color: rootWindow.textSecondary
                                wrapMode: Text.WordWrap
                                horizontalAlignment: rootWindow.isArabic ? Text.AlignRight : Text.AlignLeft
                            }
                        }
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                Controls.Button {
                    icon.name: "preferences-desktop-locale"
                    text: rootWindow.tr(
                        "حفظ هذه اللغة كلغة النظام الافتراضية",
                        "Apply as Default System Language"
                    )
                    onClicked: welcomeBackend.applySystemLocale(welcomeBackend.uiLanguage)
                }

                Controls.Label {
                    Layout.fillWidth: true
                    text: rootWindow.tr(
                        "لغة النظام الحالية: " + welcomeBackend.currentSystemLocale,
                        "Current system locale: " + welcomeBackend.currentSystemLocale
                    )
                    font.pixelSize: 12
                    color: rootWindow.textSecondary
                    horizontalAlignment: rootWindow.isArabic ? Text.AlignRight : Text.AlignLeft
                }
            }
        }

        // Concise Onboarding Scope Summary
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: scopeCol.implicitHeight + 28
            radius: 12
            color: rootWindow.cardBg
            border.width: 1
            border.color: rootWindow.cardBorder

            ColumnLayout {
                id: scopeCol
                anchors {
                    left: parent.left
                    right: parent.right
                    verticalCenter: parent.verticalCenter
                    margins: 16
                }
                spacing: 10

                Controls.Label {
                    Layout.fillWidth: true
                    text: rootWindow.tr("ما الذي سنراجعه في دقيقتين؟", "What we will configure together")
                    font.pixelSize: 15
                    font.bold: true
                    color: rootWindow.textPrimary
                    horizontalAlignment: rootWindow.isArabic ? Text.AlignRight : Text.AlignLeft
                }

                Repeater {
                    model: [
                        {
                            icon: "preferences-system-time",
                            ar: "مراجعة المنطقة الزمنية ولوحة المفاتيح وضبط موقع مواقيت الصلاة دون إنترنت.",
                            en: "Verify timezone, keyboard switching, and set up offline Prayer Times location."
                        },
                        {
                            icon: "preferences-desktop-theme-global",
                            ar: "معاينة ثيم زمرد وخلفيات سراج الرسمية وحجم الخط المريح للعين.",
                            en: "Preview Zumurrud color scheme, official Siraj wallpapers, and text scale."
                        },
                        {
                            icon: "applications-all",
                            ar: "التعرّف على التطبيقات الأساسية واختيار تطبيقات إضافية من Discover.",
                            en: "Explore included apps and choose extra applications from Discover."
                        }
                    ]

                    delegate: RowLayout {
                        required property var modelData
                        Layout.fillWidth: true
                        spacing: 10

                        Kirigami.Icon {
                            Layout.preferredWidth: 18
                            Layout.preferredHeight: 18
                            source: modelData.icon
                            color: rootWindow.emerald
                        }

                        Controls.Label {
                            Layout.fillWidth: true
                            text: rootWindow.isArabic ? modelData.ar : modelData.en
                            font.pixelSize: 13
                            color: rootWindow.textSecondary
                            wrapMode: Text.WordWrap
                            horizontalAlignment: rootWindow.isArabic ? Text.AlignRight : Text.AlignLeft
                        }
                    }
                }
            }
        }

        Item { Layout.preferredHeight: 14 }
    }
}
