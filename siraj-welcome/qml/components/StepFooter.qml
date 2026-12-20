import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts

Rectangle {
    id: footer
    required property var rootWindow
    color: rootWindow.cardBg

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 24
        anchors.rightMargin: 24
        spacing: 12

        Controls.Button {
            visible: welcomeBackend.currentStep > 0
            text: rootWindow.tr("السابق", "Back")
            icon.name: rootWindow.isArabic ? "go-next" : "go-previous"
            onClicked: welcomeBackend.setCurrentStep(welcomeBackend.currentStep - 1)
        }

        Controls.Button {
            visible: welcomeBackend.currentStep < 4
            flat: true
            text: rootWindow.tr("تخطي هذه الخطوة", "Skip step")
            onClicked: welcomeBackend.setCurrentStep(welcomeBackend.currentStep + 1)
        }

        Item {
            Layout.fillWidth: true
        }

        Controls.Label {
            text: rootWindow.tr(
                "الخطوة " + (welcomeBackend.currentStep + 1) + " من 5",
                "Step " + (welcomeBackend.currentStep + 1) + " of 5"
            )
            color: rootWindow.textSecondary
            font.pixelSize: 12
        }

        Controls.Button {
            highlighted: true
            visible: welcomeBackend.currentStep < 4
            text: welcomeBackend.currentStep === 0
                ? rootWindow.tr("ابدأ الإعداد", "Get Started")
                : rootWindow.tr("التالي", "Next")
            icon.name: rootWindow.isArabic ? "go-previous" : "go-next"
            onClicked: welcomeBackend.setCurrentStep(welcomeBackend.currentStep + 1)
        }

        Controls.Button {
            highlighted: true
            visible: welcomeBackend.currentStep === 4
            text: rootWindow.tr("إنهاء وإغلاق", "Finish")
            icon.name: "dialog-ok-apply"
            onClicked: welcomeBackend.finishOnboarding()
        }
    }
}
