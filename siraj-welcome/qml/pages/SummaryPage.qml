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
        spacing: 18

        Item { Layout.preferredHeight: 6 }

        RowLayout {
            Layout.fillWidth: true
            spacing: 14

            Image {
                Layout.preferredWidth: 56
                Layout.preferredHeight: 56
                source: "qrc:/org/sirajos/welcome/assets/siraj-badge-blue.svg"
                sourceSize: Qt.size(72, 72)
                smooth: true
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 4

                Controls.Label {
                    Layout.fillWidth: true
                    text: rootWindow.tr("جهازك جاهز للاستخدام", "Your Siraj Desktop is Ready")
                    font.pixelSize: 23
                    font.bold: true
                    color: rootWindow.textPrimary
                    horizontalAlignment: rootWindow.isArabic ? Text.AlignRight : Text.AlignLeft
                }

                Controls.Label {
                    Layout.fillWidth: true
                    text: rootWindow.tr(
                        "هذا ملخص الإعدادات الحالية على جهازك. يمكنك تعديل أي خيار الآن أو لاحقاً من إعدادات النظام.",
                        "Here is a summary of your current configuration. You can reopen this Welcome Center anytime from the application menu."
                    )
                    font.pixelSize: 13
                    color: rootWindow.textSecondary
                    wrapMode: Text.WordWrap
                    horizontalAlignment: rootWindow.isArabic ? Text.AlignRight : Text.AlignLeft
                }
            }
        }

        // Configuration Summary Table
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: summaryCol.implicitHeight + 24
            radius: 12
            color: rootWindow.cardBg
            border.width: 1
            border.color: rootWindow.cardBorder

            ColumnLayout {
                id: summaryCol
                anchors {
                    left: parent.left
                    right: parent.right
                    verticalCenter: parent.verticalCenter
                    margins: 14
                }
                spacing: 10

                Repeater {
                    model: welcomeBackend.summaryItems

                    delegate: ColumnLayout {
                        required property var modelData
                        required property int index
                        Layout.fillWidth: true
                        spacing: 10

                        Rectangle {
                            visible: index > 0
                            Layout.fillWidth: true
                            Layout.preferredHeight: 1
                            color: rootWindow.cardBorder
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 12

                            Kirigami.Icon {
                                Layout.preferredWidth: 20
                                Layout.preferredHeight: 20
                                source: modelData.icon
                                isMask: modelData.icon.indexOf("mosque.svg") !== -1
                                color: modelData.applied ? rootWindow.emerald : rootWindow.skyBlue
                            }

                            Controls.Label {
                                Layout.preferredWidth: 140
                                text: rootWindow.isArabic ? modelData.labelAr : modelData.labelEn
                                font.pixelSize: 13
                                font.bold: true
                                color: rootWindow.textPrimary
                                horizontalAlignment: rootWindow.isArabic ? Text.AlignRight : Text.AlignLeft
                            }

                            Controls.Label {
                                Layout.fillWidth: true
                                text: modelData.value
                                font.pixelSize: 13
                                color: rootWindow.textSecondary
                                elide: Text.ElideRight
                                horizontalAlignment: rootWindow.isArabic ? Text.AlignRight : Text.AlignLeft
                            }

                            Rectangle {
                                radius: 6
                                Layout.preferredHeight: 22
                                Layout.preferredWidth: stateLbl.implicitWidth + 14
                                color: modelData.applied
                                    ? Qt.rgba(rootWindow.emerald.r, rootWindow.emerald.g, rootWindow.emerald.b, 0.16)
                                    : rootWindow.cardAltBg

                                Controls.Label {
                                    id: stateLbl
                                    anchors.centerIn: parent
                                    text: modelData.applied
                                        ? rootWindow.tr("مُطبَّق", "Applied")
                                        : rootWindow.tr("افتراضي", "Default")
                                    font.pixelSize: 11
                                    font.bold: modelData.applied
                                    color: modelData.applied ? rootWindow.emerald : rootWindow.textSecondary
                                }
                            }
                        }
                    }
                }
            }
        }

        // Startup Preference Card
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: startupRow.implicitHeight + 22
            radius: 12
            color: rootWindow.cardBg
            border.width: 1
            border.color: rootWindow.cardBorder

            RowLayout {
                id: startupRow
                anchors {
                    left: parent.left
                    right: parent.right
                    verticalCenter: parent.verticalCenter
                    margins: 14
                }
                spacing: 12

                Controls.CheckBox {
                    Layout.fillWidth: true
                    checked: !welcomeBackend.showOnStartup
                    onToggled: welcomeBackend.setShowOnStartup(!checked)
                    text: rootWindow.tr(
                        "عدم إظهار مركز الترحيب تلقائياً عند تسجيل الدخول القادم",
                        "Do not show Welcome Center automatically at next login"
                    )
                }
            }
        }

        // Next Action Shortcuts
        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Controls.Button {
                Layout.fillWidth: true
                icon.name: "preferences-system"
                text: rootWindow.tr("إعدادات النظام", "System Settings")
                onClicked: welcomeBackend.launchSystemSettings()
            }

            Controls.Button {
                Layout.fillWidth: true
                icon.name: "plasmadiscover"
                text: rootWindow.tr("متجر البرامج Discover", "KDE Discover")
                onClicked: welcomeBackend.launchDiscover()
            }

            Controls.Button {
                visible: welcomeBackend.isLiveSession
                Layout.fillWidth: true
                highlighted: true
                icon.name: "system-software-install"
                text: rootWindow.tr("تثبيت سراج الآن", "Install Siraj OS")
                onClicked: welcomeBackend.launchCalamares()
            }
        }

        Item { Layout.preferredHeight: 14 }
    }
}
