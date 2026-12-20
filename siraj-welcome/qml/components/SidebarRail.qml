import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

Rectangle {
    id: rail
    required property var rootWindow
    color: rootWindow.railBg

    readonly property var stepsModel: [
        {
            titleAr: "البداية واللغة",
            titleEn: "Welcome & Language",
            subAr: "التعرف على سراج",
            subEn: "Intro to Siraj",
            icon: "start-here-kde"
        },
        {
            titleAr: "الجهاز والصلاة",
            titleEn: "Device & Prayer",
            subAr: "التوقيت والموقع",
            subEn: "Region & times",
            icon: "preferences-system-time"
        },
        {
            titleAr: "المظهر والخط",
            titleEn: "Appearance",
            subAr: "الثيم والخلفية",
            subEn: "Theme & wallpaper",
            icon: "preferences-desktop-theme-global"
        },
        {
            titleAr: "تطبيقات سراج",
            titleEn: "Siraj Apps",
            subAr: "المثبتة والاختيارية",
            subEn: "Included & optional",
            icon: "applications-all"
        },
        {
            titleAr: "ملخص الجاهزية",
            titleEn: "Ready Summary",
            subAr: "مراجعة وإنهاء",
            subEn: "Review & finish",
            icon: "dialog-ok-apply"
        }
    ]

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 14

        // Official Siraj Lockup
        Item {
            Layout.fillWidth: true
            Layout.preferredHeight: 56

            Image {
                anchors.fill: parent
                fillMode: Image.PreserveAspectFit
                horizontalAlignment: rootWindow.isArabic ? Image.AlignRight : Image.AlignLeft
                source: rootWindow.darkBg
                    ? "qrc:/org/sirajos/welcome/assets/siraj-lockup-bilingual-darkbg.svg"
                    : "qrc:/org/sirajos/welcome/assets/siraj-lockup-bilingual-color.svg"
                sourceSize: Qt.size(210, 56)
                smooth: true
            }
        }

        Controls.Label {
            Layout.fillWidth: true
            text: rootWindow.tr("الإصدار الأول 1.0 • نور", "Release 1.0 • Noor")
            color: rootWindow.railMuted
            font.pixelSize: 12
            horizontalAlignment: rootWindow.isArabic ? Text.AlignRight : Text.AlignLeft
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 1
            color: rootWindow.railBorder
        }

        // Wizard Step List
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 6

            Repeater {
                model: rail.stepsModel

                delegate: Rectangle {
                    id: stepItem
                    required property var modelData
                    required property int index

                    readonly property bool isActive: welcomeBackend.currentStep === index
                    readonly property bool isPassed: index < welcomeBackend.currentStep

                    Layout.fillWidth: true
                    Layout.preferredHeight: 50
                    radius: 10
                    color: isActive
                        ? Qt.rgba(rootWindow.emerald.r, rootWindow.emerald.g, rootWindow.emerald.b, rootWindow.darkBg ? 0.14 : 0.16)
                        : (stepHover.hovered ? Qt.rgba(1, 1, 1, rootWindow.darkBg ? 0.05 : 0.45) : "transparent")
                    border.width: 1
                    border.color: isActive
                        ? Qt.rgba(rootWindow.emerald.r, rootWindow.emerald.g, rootWindow.emerald.b, 0.45)
                        : "transparent"

                    HoverHandler { id: stepHover }

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: welcomeBackend.setCurrentStep(stepItem.index)
                    }

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 10
                        anchors.rightMargin: 10
                        spacing: 10

                        Rectangle {
                            width: 26
                            height: 26
                            radius: 13
                            color: stepItem.isActive
                                ? rootWindow.emeraldFill
                                : (stepItem.isPassed ? Qt.rgba(rootWindow.emerald.r, rootWindow.emerald.g, rootWindow.emerald.b, 0.22) : "transparent")
                            border.width: 1.5
                            border.color: stepItem.isActive || stepItem.isPassed ? rootWindow.emerald : rootWindow.railBorder

                            Kirigami.Icon {
                                anchors.centerIn: parent
                                visible: stepItem.isPassed
                                width: 14
                                height: 14
                                source: "checkmark"
                                isMask: true
                                color: rootWindow.emerald
                            }

                            Controls.Label {
                                anchors.centerIn: parent
                                visible: !stepItem.isPassed
                                text: String(stepItem.index + 1)
                                font.pixelSize: 12
                                font.bold: true
                                color: stepItem.isActive ? "#FFFFFF" : rootWindow.railMuted
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 1

                            Controls.Label {
                                Layout.fillWidth: true
                                text: rootWindow.isArabic ? stepItem.modelData.titleAr : stepItem.modelData.titleEn
                                color: stepItem.isActive ? rootWindow.railText : rootWindow.railMuted
                                font.pixelSize: 13
                                font.bold: stepItem.isActive
                                elide: Text.ElideRight
                                horizontalAlignment: rootWindow.isArabic ? Text.AlignRight : Text.AlignLeft
                            }

                            Controls.Label {
                                Layout.fillWidth: true
                                text: rootWindow.isArabic ? stepItem.modelData.subAr : stepItem.modelData.subEn
                                color: rootWindow.railMuted
                                opacity: 0.78
                                font.pixelSize: 11
                                elide: Text.ElideRight
                                horizontalAlignment: rootWindow.isArabic ? Text.AlignRight : Text.AlignLeft
                            }
                        }
                    }
                }
            }
        }

        Item {
            Layout.fillHeight: true
        }

        // Live ISO Installer Shortcut
        Rectangle {
            visible: welcomeBackend.isLiveSession
            Layout.fillWidth: true
            Layout.preferredHeight: liveBoxCol.implicitHeight + 20
            radius: 10
            color: Qt.rgba(rootWindow.skyBlue.r, rootWindow.skyBlue.g, rootWindow.skyBlue.b, 0.12)
            border.width: 1
            border.color: Qt.rgba(rootWindow.skyBlue.r, rootWindow.skyBlue.g, rootWindow.skyBlue.b, 0.35)

            ColumnLayout {
                id: liveBoxCol
                anchors {
                    left: parent.left
                    right: parent.right
                    verticalCenter: parent.verticalCenter
                    margins: 10
                }
                spacing: 8

                Controls.Label {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: rootWindow.tr("جلسة Live ISO نشطة", "Live ISO Session")
                    font.pixelSize: 12
                    font.bold: true
                    color: rootWindow.skyBlue
                    horizontalAlignment: rootWindow.isArabic ? Text.AlignRight : Text.AlignLeft
                }

                Controls.Button {
                    Layout.fillWidth: true
                    text: rootWindow.tr("تثبيت سراج الآن", "Install Siraj OS")
                    icon.name: "system-software-install"
                    onClicked: welcomeBackend.launchCalamares()
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 1
            color: rootWindow.railBorder
        }

        Controls.CheckBox {
            Layout.fillWidth: true
            checked: welcomeBackend.showOnStartup
            onToggled: welcomeBackend.setShowOnStartup(checked)
            text: rootWindow.tr("إظهار عند تسجيل الدخول", "Show on startup")
        }
    }
}
