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
        spacing: 14

        Item { Layout.preferredHeight: 4 }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4

            Controls.Label {
                Layout.fillWidth: true
                text: rootWindow.tr("التعرّف إلى تطبيقات سراج", "Discover Siraj Applications")
                font.pixelSize: 22
                font.bold: true
                color: rootWindow.textPrimary
                horizontalAlignment: rootWindow.isArabic ? Text.AlignRight : Text.AlignLeft
            }

            Controls.Label {
                Layout.fillWidth: true
                text: rootWindow.tr(
                    "افتح التطبيقات المثبّتة، أو ثبّت تطبيقات الويب كتطبيقات سطح مكتب مستقلة، أو ثبّت التطبيقات الاختيارية من Discover.",
                    "Launch included apps, install web apps as standalone desktop apps, or install optional applications from Discover."
                )
                font.pixelSize: 13
                color: rootWindow.textSecondary
                wrapMode: Text.WordWrap
                horizontalAlignment: rootWindow.isArabic ? Text.AlignRight : Text.AlignLeft
            }
        }

        // Category Filter Bar
        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Repeater {
                model: [
                    { id: "all", ar: "الكل", en: "All" },
                    { id: "islamic", ar: "القرآن والعبادة", en: "Quran & Faith" },
                    { id: "productivity", ar: "الإنتاجية والنظام", en: "Productivity" },
                    { id: "compat", ar: "ويندوز وأندرويد", en: "Windows & Android" }
                ]

                delegate: Controls.Button {
                    required property var modelData
                    checkable: true
                    checked: welcomeBackend.selectedAppCategory === modelData.id
                    text: rootWindow.isArabic ? modelData.ar : modelData.en
                    onClicked: welcomeBackend.setSelectedAppCategory(modelData.id)
                }
            }

            Item { Layout.fillWidth: true }
        }

        // Apps Grid
        GridLayout {
            id: appsGrid
            Layout.fillWidth: true
            columns: width > 600 ? 2 : 1
            columnSpacing: 12
            rowSpacing: 12

            Repeater {
                model: welcomeBackend.curatedApps

                delegate: Rectangle {
                    id: appCard
                    required property var modelData
                    readonly property bool hasCommand: appCard.modelData.installCommand.length > 0
                    readonly property bool isInstalling: welcomeBackend.installingAppId === appCard.modelData.id
                    Layout.fillWidth: true
                    Layout.columnSpan: (hasCommand && !appCard.modelData.installed) ? appsGrid.columns : 1
                    Layout.preferredHeight: Math.max(114, appRowInner.implicitHeight + 24)
                    radius: 12
                    color: appHover.hovered ? rootWindow.cardAltBg : rootWindow.cardBg
                    border.width: 1
                    border.color: rootWindow.cardBorder

                    HoverHandler { id: appHover }

                    RowLayout {
                        id: appRowInner
                        anchors {
                            left: parent.left
                            right: parent.right
                            verticalCenter: parent.verticalCenter
                            margins: 14
                        }
                        spacing: 12

                        Kirigami.Icon {
                            Layout.preferredWidth: 42
                            Layout.preferredHeight: 42
                            source: appCard.modelData.iconName
                            fallback: appCard.modelData.fallbackIcon
                            isMask: appCard.modelData.iconName.indexOf("mosque.svg") !== -1
                            color: isMask ? rootWindow.amber : Kirigami.Theme.textColor
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 6

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 6

                                Controls.Label {
                                    Layout.fillWidth: true
                                    text: rootWindow.isArabic ? appCard.modelData.nameAr : appCard.modelData.nameEn
                                    font.pixelSize: 14
                                    font.bold: true
                                    color: rootWindow.textPrimary
                                    elide: Text.ElideRight
                                    horizontalAlignment: rootWindow.isArabic ? Text.AlignRight : Text.AlignLeft
                                }

                                Rectangle {
                                    radius: 5
                                    Layout.preferredHeight: 20
                                    Layout.preferredWidth: statusTag.implicitWidth + 12
                                    color: appCard.modelData.installed
                                        ? Qt.rgba(rootWindow.emerald.r, rootWindow.emerald.g, rootWindow.emerald.b, 0.16)
                                        : rootWindow.cardAltBg

                                    Controls.Label {
                                        id: statusTag
                                        anchors.centerIn: parent
                                        text: appCard.modelData.installed
                                            ? rootWindow.tr("مثبّت", "Installed")
                                            : rootWindow.tr("اختياري", "Optional")
                                        font.pixelSize: 11
                                        color: appCard.modelData.installed ? rootWindow.emerald : rootWindow.textSecondary
                                    }
                                }
                            }

                            Controls.Label {
                                Layout.fillWidth: true
                                text: rootWindow.isArabic ? appCard.modelData.descAr : appCard.modelData.descEn
                                font.pixelSize: 12
                                color: rootWindow.textSecondary
                                wrapMode: Text.WordWrap
                                maximumLineCount: appCard.hasCommand ? 3 : 2
                                elide: Text.ElideRight
                                horizontalAlignment: rootWindow.isArabic ? Text.AlignRight : Text.AlignLeft
                            }

                            Rectangle {
                                visible: appCard.hasCommand && !appCard.modelData.installed
                                Layout.fillWidth: true
                                Layout.preferredHeight: cmdText.implicitHeight + 14
                                radius: 8
                                color: rootWindow.canvasBg
                                border.width: 1
                                border.color: rootWindow.cardBorder
                                LayoutMirroring.enabled: false
                                LayoutMirroring.childrenInherit: true

                                Controls.Label {
                                    id: cmdText
                                    anchors {
                                        left: parent.left
                                        right: parent.right
                                        verticalCenter: parent.verticalCenter
                                        margins: 10
                                    }
                                    text: appCard.modelData.installCommand
                                    textFormat: Text.PlainText
                                    font.family: "JetBrainsMono Nerd Font"
                                    font.pixelSize: 11
                                    color: rootWindow.textPrimary
                                    wrapMode: Text.WrapAnywhere
                                    horizontalAlignment: Text.AlignLeft
                                }
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 8
                                Item { Layout.fillWidth: true }

                                Controls.Button {
                                    visible: appCard.hasCommand && !appCard.modelData.installed
                                    text: rootWindow.tr("نسخ الأمر", "Copy Command")
                                    icon.name: "edit-copy"
                                    onClicked: welcomeBackend.copyAppCommand(appCard.modelData.id)
                                }

                                Controls.Button {
                                    visible: appCard.modelData.isCoprSuite && appCard.modelData.installed
                                    text: rootWindow.tr("اختيار المظهر", "Choose Theme")
                                    icon.name: "preferences-desktop-theme-global"
                                    onClicked: welcomeBackend.setCurrentStep(2)
                                }

                                Controls.Button {
                                    visible: appCard.modelData.installed || appCard.modelData.canInstall
                                    enabled: !(appCard.modelData.isCoprSuite || appCard.modelData.isWebApp) || appCard.modelData.installed || !welcomeBackend.isBusy
                                    highlighted: (appCard.modelData.isCoprSuite || appCard.modelData.isWebApp) && !appCard.modelData.installed
                                    text: appCard.modelData.installed
                                        ? rootWindow.tr("فتح", "Launch")
                                        : (appCard.isInstalling
                                            ? rootWindow.tr("جارٍ التثبيت...", "Installing...")
                                            : (appCard.modelData.isWebApp
                                                ? rootWindow.tr("تثبيت كتطبيق", "Install Web App")
                                                : (appCard.modelData.isCoprSuite
                                                    ? rootWindow.tr("تثبيت الحزمة", "Install Suite")
                                                    : rootWindow.tr("تثبيت من Discover", "Install via Discover"))))
                                    icon.name: appCard.modelData.installed ? "media-playback-start" : "system-software-install"
                                    onClicked: welcomeBackend.launchApp(appCard.modelData.id)
                                }
                            }
                        }
                    }
                }
            }
        }

        // Arabic Fish & Package Manager Quick Reference
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: termStrip.implicitHeight + 24
            radius: 12
            color: rootWindow.cardBg
            border.width: 1
            border.color: rootWindow.cardBorder

            RowLayout {
                id: termStrip
                anchors {
                    left: parent.left
                    right: parent.right
                    verticalCenter: parent.verticalCenter
                    margins: 14
                }
                spacing: 12

                Kirigami.Icon {
                    Layout.preferredWidth: 28
                    Layout.preferredHeight: 28
                    source: "utilities-terminal"
                    color: rootWindow.amber
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 3

                    Controls.Label {
                        Layout.fillWidth: true
                        text: rootWindow.tr("تلميح سريع: أوامر عربية جاهزة في طرفية سراج", "Quick Tip: Built-in Arabic Commands in Siraj Terminal")
                        font.pixelSize: 14
                        font.bold: true
                        color: rootWindow.textPrimary
                        horizontalAlignment: rootWindow.isArabic ? Text.AlignRight : Text.AlignLeft
                    }

                    Controls.Label {
                        Layout.fillWidth: true
                        text: rootWindow.tr(
                            "جرّب كتابة «اوامر» لعرض الأوامر العربية أو «حزم تحديث» لتحديث النظام عبر DNF5.",
                            "Try running 'اوامر' for Arabic shell commands or 'حزم تحديث' for the Arabic DNF5 wrapper."
                        )
                        font.pixelSize: 12
                        font.family: "JetBrainsMono Nerd Font"
                        color: rootWindow.textSecondary
                        wrapMode: Text.WordWrap
                        horizontalAlignment: rootWindow.isArabic ? Text.AlignRight : Text.AlignLeft
                    }
                }

                Controls.Button {
                    text: rootWindow.tr("فتح الطرفية", "Open Terminal")
                    icon.name: "utilities-terminal"
                    onClicked: welcomeBackend.launchApp("siraj-terminal")
                }
            }
        }

        Item { Layout.preferredHeight: 12 }
    }
}
