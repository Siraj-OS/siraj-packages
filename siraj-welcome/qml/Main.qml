import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import "components"
import "pages"

Kirigami.ApplicationWindow {
    id: root

    width: 1020
    height: 710
    minimumWidth: 820
    minimumHeight: 600
    title: isArabic ? "مركز ترحيب سراج — نور" : "Siraj Welcome Center — Noor"

    readonly property bool isArabic: welcomeBackend.isArabic
    readonly property bool darkBg: Kirigami.Theme.backgroundColor.hslLightness < 0.5

    readonly property color railBg: darkBg ? "#0F1722" : "#EEF2F6"
    readonly property color railText: darkBg ? "#F1F5F9" : "#18222F"
    readonly property color railMuted: darkBg ? "#94A3B8" : "#475569"
    readonly property color railBorder: darkBg ? Qt.rgba(1, 1, 1, 0.09) : Qt.rgba(0.06, 0.09, 0.13, 0.12)

    readonly property color canvasBg: darkBg ? "#131C28" : "#F8FAFC"
    readonly property color cardBg: darkBg ? "#1A2534" : "#FFFFFF"
    readonly property color cardAltBg: darkBg ? "#202E40" : "#F1F5F9"
    readonly property color cardBorder: darkBg ? Qt.rgba(1, 1, 1, 0.10) : Qt.rgba(0.09, 0.13, 0.18, 0.12)

    readonly property color textPrimary: darkBg ? "#F1F5F9" : "#18222F"
    readonly property color textSecondary: darkBg ? "#A3B3C6" : "#475569"

    readonly property color emerald: "#59CD90"
    readonly property color emeraldFill: "#2E8A5B"
    readonly property color skyBlue: "#3FA7D6"
    readonly property color amber: "#FAC05E"
    readonly property color coral: "#EE6352"

    readonly property string uiFontFamily: isArabic ? "IBM Plex Sans Arabic" : "IBM Plex Sans"

    LayoutMirroring.enabled: isArabic
    LayoutMirroring.childrenInherit: true
    font.family: uiFontFamily

    Kirigami.Theme.inherit: false
    Kirigami.Theme.highlightColor: emeraldFill
    Kirigami.Theme.highlightedTextColor: "#FFFFFF"
    palette.highlight: emeraldFill
    palette.highlightedText: "#FFFFFF"

    pageStack.globalToolBar.style: Kirigami.ApplicationHeaderStyle.None

    function tr(ar, en) {
        return isArabic ? ar : en
    }

    function grabAndSavePng(filePath) {
        shellRoot.grabToImage(function(result) {
            result.saveToFile(filePath)
        })
        return true
    }

    Item {
        id: shellRoot
        anchors.fill: parent
        LayoutMirroring.enabled: root.isArabic
        LayoutMirroring.childrenInherit: true

        Rectangle {
            anchors.fill: parent
            color: root.canvasBg
        }

        RowLayout {
            anchors.fill: parent
            spacing: 0

            SidebarRail {
                id: sidebarRail
                Layout.preferredWidth: 252
                Layout.fillHeight: true
                rootWindow: root
            }

            Rectangle {
                Layout.preferredWidth: 1
                Layout.fillHeight: true
                color: root.railBorder
            }

            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 0

                // Transient feedback banner when any action completes or reports an error
                Item {
                    Layout.fillWidth: true
                    Layout.preferredHeight: statusMsg.visible ? statusMsg.implicitHeight + 16 : 0
                    visible: statusMsg.visible
                    clip: true

                    Kirigami.InlineMessage {
                        id: statusMsg
                        anchors {
                            left: parent.left
                            right: parent.right
                            top: parent.top
                            margins: 12
                        }
                        visible: welcomeBackend.statusMessage.length > 0
                        type: welcomeBackend.statusIsError ? Kirigami.MessageType.Error : Kirigami.MessageType.Positive
                        text: welcomeBackend.statusMessage
                        showCloseButton: true
                        onVisibleChanged: {
                            if (!visible && welcomeBackend.statusMessage.length > 0) {
                                welcomeBackend.clearStatus()
                            }
                        }
                    }
                }

                StackLayout {
                    id: stepStack
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    currentIndex: welcomeBackend.currentStep

                    WelcomePage {
                        rootWindow: root
                    }
                    DevicePrayerPage {
                        rootWindow: root
                    }
                    AppearancePage {
                        rootWindow: root
                    }
                    AppsPage {
                        rootWindow: root
                    }
                    SummaryPage {
                        rootWindow: root
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 1
                    color: root.cardBorder
                }

                StepFooter {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 62
                    rootWindow: root
                }
            }
        }
    }
}
