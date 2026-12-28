import QtQuick
import QtQuick.Controls
import Countdown 1.0
import QtQuick.VirtualKeyboard
import QtMultimedia
import Photobooth
import PhotoSlotModel 1.0
import ImageProcessor 1.0
import QtQuick.Layouts
import FrameSyncManager 1.0
import GetSettingManager 1.0

Window {
    id: root
    visible: true
    visibility: {
        showFullScreen()
    }

    minimumHeight: 720
    minimumWidth: 960
    title: qsTr("Photobooth")

    property int imagenumber: 0
    property int framecut
    property real basePrice: 0
    property int quantity: 1
    property real discountValue: 0
    property string appliedVoucherCode: ""
    property var currentVoucherInfo: null
    property int paymentQuickPayment: 0
    readonly property real priceFor4Cut: 20000
    readonly property real priceFor8Cut: 40000
    readonly property real priceForMultiCut: 80000
    property var sessionPhotos: []
    property var sessionVideos: []
    property var selectedFrameData: null
    property int selectedTopicId: -1
    property int selectedFilterIndex: -1
    property int selectScreenSeconds: GetSettingManager.currentSetting.system.timer.selectScreenSeconds !== 0 ? GetSettingManager.currentSetting.system.timer.selectScreenSeconds : 60
    property int paymentWaitSeconds: GetSettingManager.currentSetting.system.timer.paymentWaitSeconds !== 0 ? GetSettingManager.currentSetting.system.timer.paymentWaitSeconds : 300
    property int shotsFor4Cut: GetSettingManager.currentSetting.system.capture.shotsFor4Cut !== 0 ? GetSettingManager.currentSetting.system.capture.shotsFor4Cut : 6
    property int shotsFor8Cut: GetSettingManager.currentSetting.system.capture.shotsFor8Cut !== 0 ? GetSettingManager.currentSetting.system.capture.shotsFor8Cut : 10
    property int autoCaptureCountdown: GetSettingManager.currentSetting.system.capture.autoCaptureCountdown !== 0 ? GetSettingManager.currentSetting.system.capture.autoCaptureCountdown : 3
    property int selectPhotoSeconds: GetSettingManager.currentSetting.system.timer.selectPhotoSeconds !== 0 ? GetSettingManager.currentSetting.system.timer.selectPhotoSeconds : 120
    property int selectFilterSeconds: GetSettingManager.currentSetting.system.timer.selectFilterSeconds !== 0 ? GetSettingManager.currentSetting.system.timer.selectFilterSeconds : 120
    property int previewSeconds: GetSettingManager.currentSetting.system.timer.previewSeconds !== 0 ? GetSettingManager.currentSetting.system.timer.previewSeconds : 60
    property int shotsForMultiCut: GetSettingManager.currentSetting.system.capture.shotsForMultiCut || 6
    property int requiredShots: framecut === 4 ? shotsFor4Cut : (framecut === 8 ? shotsFor8Cut : shotsForMultiCut)
    property real photoRatio: PhotoSlotModel.photoAspectRatio(framecut)
    property real captureHeight: UiScaler.dp(1080) * 354 / 530
    property real pickCellHeight: UiScaler.dp(300) * 354 / 530


    Component.onCompleted: {
        UiScaler.windowWidth = width
        UiScaler.windowHeight = height
        UiScaler.calculateRatio()
    }

    onWidthChanged: {
        UiScaler.windowWidth = width
        UiScaler.calculateRatio()
    }

    onHeightChanged: {
        UiScaler.windowHeight = height
        UiScaler.calculateRatio()
    }

    Item {
        id: previewParking
        visible: false
        width: UiScaler.dp(480); height: UiScaler.dp(720)

        FrameRenderer {
            id: finalPreviewFrame
            width: parent ? parent.width : 0
            height: parent ? parent.height : 0
            slotModel: PhotoSlotModel
            backgroundSource: root.selectedFrameData ? root.selectedFrameData.background : ""
            overlaySource: root.selectedFrameData ? root.selectedFrameData.overlay : ""
            slotsClickable: false
        }
    }
    property alias stackView: stackscreen

    function resetVoucher() {
        currentVoucherInfo = null
        discountValue = 0
        appliedVoucherCode = ""
    }

    function startSession(cut, price) {
        framecut = cut
        basePrice = price
        quantity = 1
        resetVoucher()
        sessionPhotos = []
    }

    function updateDiscount() {
        discountValue = currentVoucherInfo ? (currentVoucherInfo.infor.discountPercent * (basePrice * quantity) / 100) : 0
    }

    function navigateTo(target) {
        switch (target) {
        case "start":     stackscreen.replace(startUI); break
        case "setting":   stackscreen.replace(settingUI); break
        case "layout":    stackscreen.replace(layoutUI); break
        case "subject":   stackscreen.replace(subjectUI); break
        case "frame":     stackscreen.replace(frameUI); break
        case "payment":   stackscreen.replace(paymentUI); break
        case "capture":   stackscreen.replace(captureUI); break
        case "pickImage": stackscreen.replace(pickImageUI); break
        case "filter":    stackscreen.replace(filterUI); break
        case "final":     stackscreen.replace(finalUI); break
        default: console.warn("navigateTo: unknown target", target)
        }
    }

    StackView {
        id: stackscreen
        anchors.fill: parent
        initialItem: waitingUI

        onCurrentItemChanged: {
            if (!currentItem || !currentItem.hasPreviewHost)
                finalPreviewFrame.parent = previewParking
        }
    }

    Component {
        id: waitingUI
        WaitingScreen {
            app: root
            onNavigate: function(target) { root.navigateTo(target) }
        }
    }

    Component {
        id: startUI
        StartScreen {
            app: root
            onNavigate: function(target) { root.navigateTo(target) }
        }
    }

    Component {
        id: settingUI
        Rectangle {
            anchors.fill: parent
            AdminSetting {
                id: adminsettingWindow

                z: 2

                onClicked: {
                    stackscreen.replace(startUI)
                }
            }
        }
    }

    Component {
        id: layoutUI
        LayoutScreen {
            app: root
            onNavigate: function(target) { root.navigateTo(target) }
        }
    }

    Component {
        id: subjectUI
        SubjectScreen {
            app: root
            onNavigate: function(target) { root.navigateTo(target) }
        }
    }

    Component {
        id: frameUI
        FrameScreen {
            app: root
            onNavigate: function(target) { root.navigateTo(target) }
        }
    }

    Component {
        id: paymentUI
        PaymentScreen {
            app: root
            onNavigate: function(target) { root.navigateTo(target) }
        }
    }

    Component {
        id: captureUI
        CaptureScreen {
            app: root
            onNavigate: function(target) { root.navigateTo(target) }
        }
    }

    Component {
        id: pickImageUI
        PickImageScreen {
            app: root
            previewFrame: finalPreviewFrame
            onNavigate: function(target) { root.navigateTo(target) }
        }
    }

    Component {
        id: filterUI
        FilterScreen {
            app: root
            previewFrame: finalPreviewFrame
            onNavigate: function(target) { root.navigateTo(target) }
        }
    }

    Component {
        id: finalUI
        FinalScreen {
            app: root
            previewFrame: finalPreviewFrame
            onNavigate: function(target) { root.navigateTo(target) }
        }
    }

    InputPanel {
        id: inputPanel
        z: 99999
        y: active ? parent.height - height : parent.height

        anchors.left: parent.left
        anchors.right: parent.right

        Behavior on y {
            NumberAnimation {
                duration: 250
                easing.type: Easing.InOutQuad
            }
        }
    }

}
