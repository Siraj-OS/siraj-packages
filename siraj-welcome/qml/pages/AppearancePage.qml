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

    readonly property var selectedSchemeObj: {
        const list = welcomeBackend.colorSchemes
        for (let i = 0; i < list.length; ++i) {
            if (list[i].id === welcomeBackend.selectedColorScheme) {
                return list[i]
            }
        }
        return {
            id: "SirajZumurrud",
            backgroundHex: "#18222F",
            surfaceHex: "#243242",
            accentHex: "#59CD90",
            textHex: "#EFF0F1",
            isDark: true
        }
    }

    ColumnLayout {
        width: Math.min(page.availableWidth - 48, 700)
        anchors.horizontalCenter: parent.horizontalCenter
        spacing: 14

        Item { Layout.preferredHeight: 4 }

        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 4

                Controls.Label {
                    Layout.fillWidth: true
                    text: rootWindow.tr("تخصيص مظهر سطح المكتب", "Desktop Personalization")
                    font.pixelSize: 22
                    font.bold: true
                    color: rootWindow.textPrimary
                    horizontalAlignment: rootWindow.isArabic ? Text.AlignRight : Text.AlignLeft
                }

                Controls.Label {
                    Layout.fillWidth: true
                    text: rootWindow.tr(
                        "اختر نمط سطح المكتب (زمرد سراج أو Breeze NG) ونظام الألوان والخلفية وحجم النص ثم اضغط «تطبيق المظهر».",
                        "Choose a desktop style (Siraj Zumurrud or Breeze NG), color scheme, wallpaper, and text scale before clicking Apply."
                    )
                    font.pixelSize: 13
                    color: rootWindow.textSecondary
                    wrapMode: Text.WordWrap
                    horizontalAlignment: rootWindow.isArabic ? Text.AlignRight : Text.AlignLeft
                }
            }

            Controls.Button {
                highlighted: true
                icon.name: "dialog-ok-apply"
                text: rootWindow.tr("تطبيق المظهر", "Apply Appearance")
                onClicked: welcomeBackend.applyAppearanceSettings()
            }
        }

        // Live Miniature Desktop Preview
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 168
            radius: 14
            clip: true
            border.width: 1
            border.color: rootWindow.cardBorder
            color: "#0F1722"

            Image {
                anchors.fill: parent
                visible: welcomeBackend.selectedWallpaper.length > 0
                source: welcomeBackend.selectedWallpaper.length > 0 ? ("file://" + welcomeBackend.selectedWallpaper) : ""
                fillMode: Image.PreserveAspectCrop
                asynchronous: true
            }

            // Fallback calm architectural horizon if no wallpaper file exists in dev environment
            Rectangle {
                anchors.fill: parent
                visible: welcomeBackend.selectedWallpaper.length === 0
                gradient: Gradient {
                    GradientStop { position: 0.0; color: "#0F1722" }
                    GradientStop { position: 0.65; color: "#1B3B4B" }
                    GradientStop { position: 1.0; color: "#1D6FA5" }
                }
            }

            // Simulated Darkly Application Window inside desktop preview
            Rectangle {
                width: Math.min(parent.width * 0.56, 360)
                height: 118
                anchors.centerIn: parent
                anchors.verticalCenterOffset: -10
                radius: 12
                color: page.selectedSchemeObj.backgroundHex
                border.width: 1
                border.color: Qt.rgba(1, 1, 1, page.selectedSchemeObj.isDark ? 0.16 : 0.18)

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 8

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 6

                        Rectangle { width: 9; height: 9; radius: 4.5; color: "#EE6352" }
                        Rectangle { width: 9; height: 9; radius: 4.5; color: "#FAC05E" }
                        Rectangle { width: 9; height: 9; radius: 4.5; color: "#59CD90" }

                        Item { Layout.fillWidth: true }

                        Controls.Label {
                            text: rootWindow.tr("معاينة نافذة النظام", "Window Preview")
                            font.pixelSize: Math.max(9, welcomeBackend.selectedFontSize + 1)
                            font.bold: true
                            color: page.selectedSchemeObj.textHex
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        radius: 8
                        color: page.selectedSchemeObj.surfaceHex

                        RowLayout {
                            anchors.fill: parent
                            anchors.margins: 10
                            spacing: 10

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 4

                                Controls.Label {
                                    Layout.fillWidth: true
                                    text: rootWindow.tr("بسم الله — خط IBM Plex المريح", "Sample interface text at " + welcomeBackend.selectedFontSize + " pt")
                                    font.pixelSize: welcomeBackend.selectedFontSize + 2
                                    font.bold: true
                                    color: page.selectedSchemeObj.textHex
                                    elide: Text.ElideRight
                                    horizontalAlignment: rootWindow.isArabic ? Text.AlignRight : Text.AlignLeft
                                }

                                Controls.Label {
                                    Layout.fillWidth: true
                                    text: rootWindow.tr("حجم النص الحالي: " + welcomeBackend.selectedFontSize + " نقطة", "Readable contrast & typography")
                                    font.pixelSize: welcomeBackend.selectedFontSize
                                    color: page.selectedSchemeObj.textHex
                                    opacity: 0.78
                                    elide: Text.ElideRight
                                    horizontalAlignment: rootWindow.isArabic ? Text.AlignRight : Text.AlignLeft
                                }
                            }

                            Rectangle {
                                Layout.preferredWidth: 74
                                Layout.preferredHeight: 28
                                radius: 7
                                color: page.selectedSchemeObj.accentHex

                                Controls.Label {
                                    anchors.centerIn: parent
                                    text: rootWindow.tr("تفعيل", "Active")
                                    font.pixelSize: 11
                                    font.bold: true
                                    color: "#0F1722"
                                }
                            }
                        }
                    }
                }
            }

            // Simulated Zumurrud Floating Bottom Dock
            Rectangle {
                height: 26
                width: Math.min(parent.width * 0.74, 460)
                radius: 10
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.bottom: parent.bottom
                anchors.bottomMargin: 8
                color: Qt.rgba(
                    Qt.color(page.selectedSchemeObj.backgroundHex).r,
                    Qt.color(page.selectedSchemeObj.backgroundHex).g,
                    Qt.color(page.selectedSchemeObj.backgroundHex).b,
                    0.90
                )
                border.width: 1
                border.color: Qt.rgba(1, 1, 1, 0.16)

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 10
                    anchors.rightMargin: 10
                    spacing: 8

                    Image {
                        Layout.preferredWidth: 16
                        Layout.preferredHeight: 16
                        source: "qrc:/org/sirajos/welcome/assets/siraj-badge-blue.svg"
                        sourceSize: Qt.size(20, 20)
                    }

                    Rectangle { width: 14; height: 14; radius: 4; color: rootWindow.skyBlue }
                    Rectangle { width: 14; height: 14; radius: 4; color: page.selectedSchemeObj.accentHex }
                    Rectangle { width: 14; height: 14; radius: 4; color: rootWindow.amber }

                    Item { Layout.fillWidth: true }

                    Controls.Label {
                        text: "19:45"
                        font.pixelSize: 11
                        font.family: "JetBrainsMono Nerd Font"
                        color: page.selectedSchemeObj.textHex
                    }
                }
            }
        }

        // Global Desktop Style (Zumurrud / Breeze NG)
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 8
            visible: welcomeBackend.lookAndFeels.length > 0

            Controls.Label {
                Layout.fillWidth: true
                text: rootWindow.tr("نمط سطح المكتب (Global Theme)", "Desktop Style (Global Theme)")
                font.pixelSize: 15
                font.bold: true
                color: rootWindow.textPrimary
                horizontalAlignment: rootWindow.isArabic ? Text.AlignRight : Text.AlignLeft
            }

            GridLayout {
                Layout.fillWidth: true
                columns: width > 560 ? 3 : 2
                columnSpacing: 10
                rowSpacing: 10

                Repeater {
                    model: welcomeBackend.lookAndFeels

                    delegate: Rectangle {
                        id: lafCard
                        required property var modelData
                        readonly property bool selected: welcomeBackend.selectedLookAndFeel === modelData.id

                        Layout.fillWidth: true
                        Layout.preferredHeight: Math.max(72, lafColInner.implicitHeight + 20)
                        radius: 10
                        color: selected
                            ? Qt.rgba(rootWindow.emerald.r, rootWindow.emerald.g, rootWindow.emerald.b, 0.14)
                            : (lafHover.hovered ? rootWindow.cardAltBg : rootWindow.cardBg)
                        border.width: selected ? 1.5 : 1
                        border.color: selected ? rootWindow.emerald : rootWindow.cardBorder

                        HoverHandler { id: lafHover }
                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: welcomeBackend.selectLookAndFeel(lafCard.modelData.id)
                        }

                        ColumnLayout {
                            id: lafColInner
                            anchors {
                                left: parent.left
                                right: parent.right
                                verticalCenter: parent.verticalCenter
                                margins: 10
                            }
                            spacing: 4

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 6

                                Rectangle {
                                    Layout.preferredWidth: 12
                                    Layout.preferredHeight: 12
                                    radius: 6
                                    color: lafCard.modelData.isDark ? "#1E293B" : "#E2E8F0"
                                    border.width: 1
                                    border.color: lafCard.modelData.id.indexOf("breezeng") !== -1 ? rootWindow.skyBlue : rootWindow.emerald
                                }

                                Controls.Label {
                                    Layout.fillWidth: true
                                    text: rootWindow.isArabic ? lafCard.modelData.nameAr : lafCard.modelData.nameEn
                                    font.pixelSize: 13
                                    font.bold: lafCard.selected
                                    color: rootWindow.textPrimary
                                    elide: Text.ElideRight
                                    horizontalAlignment: rootWindow.isArabic ? Text.AlignRight : Text.AlignLeft
                                }

                                Kirigami.Icon {
                                    visible: lafCard.selected
                                    Layout.preferredWidth: 16
                                    Layout.preferredHeight: 16
                                    source: "checkmark"
                                    isMask: true
                                    color: rootWindow.emerald
                                }
                            }

                            Controls.Label {
                                Layout.fillWidth: true
                                text: rootWindow.isArabic ? lafCard.modelData.descAr : lafCard.modelData.descEn
                                font.pixelSize: 11
                                color: rootWindow.textSecondary
                                elide: Text.ElideRight
                                horizontalAlignment: rootWindow.isArabic ? Text.AlignRight : Text.AlignLeft
                            }
                        }
                    }
                }
            }
        }

        // Color Scheme Cards
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 8

            Controls.Label {
                Layout.fillWidth: true
                text: rootWindow.tr("نظام الألوان (Theme)", "Color Scheme")
                font.pixelSize: 15
                font.bold: true
                color: rootWindow.textPrimary
                horizontalAlignment: rootWindow.isArabic ? Text.AlignRight : Text.AlignLeft
            }

            GridLayout {
                Layout.fillWidth: true
                columns: width > 560 ? 3 : 2
                columnSpacing: 10
                rowSpacing: 10

                Repeater {
                    model: welcomeBackend.colorSchemes

                    delegate: Rectangle {
                        id: schemeCard
                        required property var modelData
                        readonly property bool selected: welcomeBackend.selectedColorScheme === modelData.id

                        Layout.fillWidth: true
                        Layout.preferredHeight: Math.max(70, schemeColInner.implicitHeight + 20)
                        radius: 10
                        color: selected
                            ? Qt.rgba(rootWindow.emerald.r, rootWindow.emerald.g, rootWindow.emerald.b, 0.14)
                            : (schemeHover.hovered ? rootWindow.cardAltBg : rootWindow.cardBg)
                        border.width: selected ? 1.5 : 1
                        border.color: selected ? rootWindow.emerald : rootWindow.cardBorder

                        HoverHandler { id: schemeHover }
                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: welcomeBackend.selectColorScheme(schemeCard.modelData.id)
                        }

                        ColumnLayout {
                            id: schemeColInner
                            anchors {
                                left: parent.left
                                right: parent.right
                                verticalCenter: parent.verticalCenter
                                margins: 10
                            }
                            spacing: 6

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 6

                                Rectangle { width: 16; height: 16; radius: 4; color: schemeCard.modelData.backgroundHex; border.width: 1; border.color: rootWindow.cardBorder }
                                Rectangle { width: 16; height: 16; radius: 4; color: schemeCard.modelData.surfaceHex; border.width: 1; border.color: rootWindow.cardBorder }
                                Rectangle { width: 16; height: 16; radius: 4; color: schemeCard.modelData.accentHex }

                                Item { Layout.fillWidth: true }

                                Kirigami.Icon {
                                    visible: schemeCard.selected
                                    Layout.preferredWidth: 16
                                    Layout.preferredHeight: 16
                                    source: "checkmark"
                                    isMask: true
                                    color: rootWindow.emerald
                                }
                            }

                            Controls.Label {
                                Layout.fillWidth: true
                                text: rootWindow.isArabic ? schemeCard.modelData.nameAr : schemeCard.modelData.nameEn
                                font.pixelSize: 13
                                font.bold: schemeCard.selected
                                color: rootWindow.textPrimary
                                elide: Text.ElideRight
                                horizontalAlignment: rootWindow.isArabic ? Text.AlignRight : Text.AlignLeft
                            }
                        }
                    }
                }
            }
        }

        // Official Wallpapers
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 8
            visible: welcomeBackend.wallpapers.length > 0

            Controls.Label {
                Layout.fillWidth: true
                text: rootWindow.tr("خلفيات سراج الرسمية", "Official Siraj Wallpapers")
                font.pixelSize: 15
                font.bold: true
                color: rootWindow.textPrimary
                horizontalAlignment: rootWindow.isArabic ? Text.AlignRight : Text.AlignLeft
            }

            GridLayout {
                Layout.fillWidth: true
                columns: 3
                columnSpacing: 10
                rowSpacing: 10

                Repeater {
                    model: welcomeBackend.wallpapers

                    delegate: Rectangle {
                        id: wallCard
                        required property var modelData
                        readonly property bool selected: welcomeBackend.selectedWallpaper === modelData.path

                        Layout.fillWidth: true
                        Layout.preferredHeight: 88
                        radius: 10
                        clip: true
                        color: rootWindow.cardBg
                        border.width: selected ? 2 : 1
                        border.color: selected ? rootWindow.emerald : rootWindow.cardBorder

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: welcomeBackend.selectWallpaper(wallCard.modelData.path)
                        }

                        ColumnLayout {
                            anchors.fill: parent
                            spacing: 0

                            Image {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                source: wallCard.modelData.url
                                fillMode: Image.PreserveAspectCrop
                                asynchronous: true
                            }

                            Rectangle {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 28
                                color: wallCard.selected ? rootWindow.emeraldFill : rootWindow.cardBg

                                Controls.Label {
                                    anchors.centerIn: parent
                                    text: rootWindow.isArabic ? wallCard.modelData.nameAr : wallCard.modelData.nameEn
                                    font.pixelSize: 12
                                    font.bold: wallCard.selected
                                    color: wallCard.selected ? "#FFFFFF" : rootWindow.textPrimary
                                }
                            }
                        }
                    }
                }
            }
        }

        // Font Scale Controls
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: fontRow.implicitHeight + 24
            radius: 10
            color: rootWindow.cardBg
            border.width: 1
            border.color: rootWindow.cardBorder

            RowLayout {
                id: fontRow
                anchors {
                    left: parent.left
                    right: parent.right
                    verticalCenter: parent.verticalCenter
                    margins: 12
                }
                spacing: 12

                Kirigami.Icon {
                    Layout.preferredWidth: 20
                    Layout.preferredHeight: 20
                    source: "preferences-desktop-font"
                    color: rootWindow.skyBlue
                }

                Controls.Label {
                    Layout.fillWidth: true
                    text: rootWindow.tr("حجم نص الواجهة", "Interface Text Size")
                    font.pixelSize: 14
                    font.bold: true
                    color: rootWindow.textPrimary
                    horizontalAlignment: rootWindow.isArabic ? Text.AlignRight : Text.AlignLeft
                }

                Repeater {
                    model: [
                        { pt: 9, ar: "مدمج (9)", en: "Compact (9pt)" },
                        { pt: 10, ar: "قياسي (10)", en: "Default (10pt)" },
                        { pt: 11, ar: "مريح (11)", en: "Comfort (11pt)" },
                        { pt: 12, ar: "كبير (12)", en: "Large (12pt)" }
                    ]

                    delegate: Controls.Button {
                        required property var modelData
                        checkable: true
                        checked: welcomeBackend.selectedFontSize === modelData.pt
                        text: rootWindow.isArabic ? modelData.ar : modelData.en
                        onClicked: welcomeBackend.selectFontSize(modelData.pt)
                    }
                }
            }
        }

        Item { Layout.preferredHeight: 10 }
    }
}
