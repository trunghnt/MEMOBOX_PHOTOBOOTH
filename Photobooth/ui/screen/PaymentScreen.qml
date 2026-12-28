import QtQuick
import QtQuick.Layouts
import Countdown 1.0
import Photobooth

Rectangle {
    id: paymentRect
    required property var app
    signal navigate(string target)
    anchors.fill: parent
    property bool voucherStartPending: false
    property int voucherStartDelay: 4

    Background { bsource: "../../assets/images/normal_background.png" }

    z: 0

    ScreenHeader {
        id: paymentHeader
        title: "Order Confirmation and Payment"
        showClock: false
        backObjectName: "paymentBackBtn"
        backEnabled: !paymentRect.voucherStartPending
        onBackClicked: {
            app.resetVoucher()
            navigate("frame")
        }
        z: 1
    }

    ScreenHeader {
        id: paymentClock
        showBack: false
        showTitle: false
        onFinishcount: {
            if (paymentRect.voucherStartPending) {
                paymentRect.voucherStartPending = false
                shutterStartOverlay.visible = true
            } else {
                navigate("start")
            }
        }
        z: 4
    }

    // Preview Frame
    Rectangle {
        id: previewscreen
        width: app.width * 0.3
        height: app.height * 0.65
        radius: UiScaler.dp(25)
        color: "#66FFFFFF"
        border.color: "white"
        border.width: UiScaler.dp(1)
        anchors { verticalCenter: parent.verticalCenter; left: parent.left; leftMargin: UiScaler.dp(100) }
        z: 2

        Image {
            anchors.centerIn: parent
            height: 0.8 * parent.height
            width: height * (implicitWidth / implicitHeight)
            fillMode: Image.PreserveAspectFit
            source: app.selectedFrameData ? app.selectedFrameData.subject : ""
        }
    }

    // Information Box
    Rectangle {
        id: inforpayment
        anchors { left: previewscreen.right; top: previewscreen.top; leftMargin: UiScaler.dp(80) }
        width: app.width - previewscreen.width - UiScaler.dp(260)
        height: previewscreen.height * 0.6
        border.color: "white"; border.width: UiScaler.dp(1); radius: UiScaler.dp(25); color: "#66FFFFFF"
        z: 2

        Column {
            anchors.fill: parent
            anchors.margins: UiScaler.dp(30)
            spacing: UiScaler.dp(10)

            // Invoice Data
            Column {
                width: parent.width; spacing: UiScaler.dp(15)

                RowLayout {
                    width: parent.width
                    height: UiScaler.dp(46)
                    spacing: UiScaler.dp(20)

                    Text {
                        text: "Base Price:"
                        font.family: FontConfig.robotoBold.name
                        font.bold: true
                        font.pixelSize: UiScaler.sp(24)
                        color: "#293A9D"
                    }

                    Text {
                        id: basePriceText
                        text: paymentRect.formatPrice(app.basePrice) + " đ"
                        font.family: FontConfig.robotoBold.name
                        font.bold: true
                        font.pixelSize: UiScaler.sp(30)
                        color: "black"
                        anchors.right: parent.right
                    }
                }

                RowLayout {
                    width: parent.width
                    height: UiScaler.dp(46)
                    spacing: UiScaler.dp(20)

                    Text {
                        text: "Discount:"; font.family: FontConfig.robotoBold.name; font.bold: true; font.pixelSize: UiScaler.sp(24); color: "#293A9D"
                    }

                    Text {
                        id: discountValueText
                        text: paymentRect.formatPrice(app.discountValue) + " đ"
                        font.family: FontConfig.robotoBold.name
                        font.bold: true
                        font.pixelSize: UiScaler.sp(30)
                        color: "black"
                        anchors.right: parent.right
                    }
                }
            }

            Rectangle { width: parent.width; height: UiScaler.dp(1); color: "gray" }

            // Quantity Control
            RowLayout {
                width: parent.width; height: UiScaler.dp(60)

                Text { text: "Select Quantity:"; font.family: FontConfig.robotoBold.name; font.bold: true; font.pixelSize: 24; color: "#293A9D"
                    Layout.alignment: Qt.AlignVCenter
                }

                Item {
                    Layout.fillWidth: true
                }

                Row {
                    Layout.alignment: Qt.AlignVCenter
                    spacing: UiScaler.dp(2)
                    anchors.right: inforpayment.right

                    AppButton {
                        id: decBtn
                        objectName: "qtyDecreaseBtn"
                        width: UiScaler.dp(80)
                        height: UiScaler.dp(80)
                        baseradius: UiScaler.dp(40)
                        anchors.verticalCenter: parent.verticalCenter
                        basecontains: "transparent"
                        text: "-"; basetextcolor: "white"; shadow: "transparent"; textsize: 24; basecolor: "transparent"
                        sourceImage: "../../assets/images/littleBtn.png"
                        bordercolor: "transparent"
                        onClicked: {
                            if((app.quantity > 2) && (app.framecut == 4)) {
                                app.quantity = app.quantity - 2;
                                app.updateDiscount();
                            }

                            if((app.quantity > 1) && (app.framecut != 4)) { app.quantity--; app.updateDiscount(); }
                        }
                    }

                    Rectangle {
                        height: UiScaler.dp(50)
                        width: UiScaler.dp(120)
                        radius: UiScaler.dp(10)
                        color: "white"
                        anchors.verticalCenter: parent.verticalCenter

                        Text {
                            anchors.centerIn: parent
                            text: app.quantity
                            font {
                                family: FontConfig.robotoBold.name
                                bold: true
                                pixelSize: UiScaler.sp(24)
                            }
                            color: "black"
                        }
                    }

                    AppButton {
                        id: incBtn
                        objectName: "qtyIncreaseBtn"
                        width: UiScaler.dp(80)
                        height: UiScaler.dp(80)
                        baseradius: UiScaler.dp(40)
                        basecontains: "transparent"
                        anchors.verticalCenter: parent.verticalCenter
                        text: "+"; basetextcolor: "white"; shadow: "transparent"; textsize: 24; basecolor: "transparent"
                        sourceImage: "../../assets/images/littleBtn.png"
                        bordercolor: "transparent"
                        onClicked: {
                            if(app.framecut == 4) {
                                app.quantity = app.quantity + 2
                                app.updateDiscount();
                            }

                            if(app.framecut != 4) {
                                app.quantity++; app.updateDiscount();
                            }
                        }
                    }

                }
            }

            Rectangle { width: parent.width; height: UiScaler.dp(1); color: "gray" }

            RowLayout {
                width: parent.width
                height: UiScaler.dp(46)
                spacing: UiScaler.dp(20)

                Text {
                    text: "Total:"; font.family: FontConfig.robotoBold.name; font.bold: true; font.pixelSize: UiScaler.sp(34); color: "#293A9D"
                }

                Text {
                    id: totalPriceText
                    text: paymentRect.formatPrice(Math.max(0, (app.basePrice * app.quantity) - app.discountValue)) + " đ"
                    font.family: FontConfig.robotoBold.name
                    font.bold: true; font.pixelSize: UiScaler.sp(40)
                    color: "#D83B91"
                    anchors.right: parent.right
                }
            }
        }
    }

    Row {
        id: paymentOptionsBtn
        height: UiScaler.dp(180)
        spacing: UiScaler.dp(20)

        anchors {
            top: inforpayment.bottom
            topMargin: UiScaler.dp(20)
            horizontalCenter: inforpayment.horizontalCenter
        }

        AppButton {
            id: quickPaymentBtn
            objectName: "quickPayBtn"
            width: UiScaler.dp(168)
            height: UiScaler.dp(180)
            imageHeight: height
            imageWidth: width
            enabled: !paymentRect.voucherStartPending
            text: "Quick Payment"; textsize: UiScaler.sp(16)
            text2: "Many ways to pay"
            basetextcolor: "#293A9D"
            sourceImage: "../../assets/images/paymentBtnicon.png"
            btnText_verticalCenterOffset: UiScaler.dp(25)
            basecolor: "transparent"
            basecontains: "transparent"
            bordercolor: "transparent"
            shadow: "transparent"
            onClicked: { shutterStartOverlay.visible = true }
        }

        AppButton {
            objectName: "voucherBtn"
            width: UiScaler.dp(168)
            height: UiScaler.dp(180)
            imageHeight: height
            imageWidth: width
            enabled: !paymentRect.voucherStartPending
            text: "Voucher"; textsize: UiScaler.sp(16)
            text2: "Import your voucher"
            basetextcolor: "#293A9D"
            sourceImage: "../../assets/images/voucherBtnicon.png"
            btnText_verticalCenterOffset: UiScaler.dp(25)
            basecolor: "transparent"
            basecontains: "transparent"
            bordercolor: "transparent"
            shadow: "transparent"
            onClicked: {
                voucherOverlay.visible = true
            }
        }
    }

    Text {
        text: "STRESS_QUICK_PAY"
        color: "transparent"
        anchors.centerIn: quickPaymentBtn
        z: 99
    }

    // Voucher Overlay
    Rectangle {
        id: voucherOverlay
        objectName: "voucherOverlayScreen"
        anchors.fill: parent
        z: 3
        Image {
            source: "../../assets/images/normal_background.png"
        }

        visible: false

        onVisibleChanged: {
            KeyPadController.clearAll()
            invalidVoucherPopUp.visible = false
        }

        function showInvalidPopup(msg) {
            app.resetVoucher()
            invalidVoucherPopUp.message = msg
            invalidVoucherPopUp.visible = true
            KeyPadController.clearAll()
        }

        ScreenHeader {
            id: voucherHeader
            title: "Import your voucher"
            showClock: false
            backObjectName: "voucherBackBtn"
            onBackClicked: voucherOverlay.visible = false
            z: 4
        }

        NumPad {
            anchors.horizontalCenter: voucherOverlay.horizontalCenter
            anchors.top: voucherHeader.bottom
            anchors.topMargin: UiScaler.dp(70)
        }

        Rectangle {
            id: invalidVoucherPopUp
            anchors.centerIn: parent
            width: UiScaler.dp(450)
            height: UiScaler.dp(200)
            color: "#f8f6f0"
            opacity: 0.8
            radius: UiScaler.dp(20)
            border.color: "purple"
            border.width: UiScaler.dp(2.5)
            z: 5
            visible: false
            property string message: "Your voucher code is wrong!"
            Text {
                id: firstVoucherInvalidText
                text: invalidVoucherPopUp.message
                font.pixelSize: UiScaler.sp(20)
                font.family: FontConfig.robotoBold.name
                font.bold: true
                color: "#D83B91"
                anchors.centerIn: parent
                anchors.verticalCenterOffset: -UiScaler.dp(12)
            }

            Text {
                text: "Click anywhere to continue"
                font.pixelSize: UiScaler.sp(18)
                font.family: FontConfig.robotoBold.name
                font.bold: true
                color: "#293A9D"
                anchors.horizontalCenter: invalidVoucherPopUp.horizontalCenter
                anchors.top: firstVoucherInvalidText.bottom
                anchors.topMargin: UiScaler.dp(15)
            }

            AppButton {
                objectName: "invalidVoucherButton"
                anchors.centerIn: parent
                width: app.width
                height: app.height
                basecolor: "transparent"
                basecontains: "transparent"
                shadow: "transparent"
                baseborderwidth: 0
                baseradius: 0
                onClicked: {
                    invalidVoucherPopUp.visible = false
                }
            }
        }

        Connections {
            target: voucherManage
            function onVouchersChanged() {
                if (voucherManage.vouchers.length > 0) {
                    var voucherInfo = voucherManage.vouchers[0]
                    // Backend UsedStatus: 0 = UpComing, 1 = Active, 2 = Expired (hết hạn hoặc hết lượt)
                    if (voucherInfo.beUsed === 1) {
                        app.currentVoucherInfo = voucherInfo
                        app.updateDiscount()
                        app.appliedVoucherCode = voucherManage.lastCode
                        voucherOverlay.visible = false
                        paymentRect.voucherStartPending = true
                        Countdown.startcount(paymentRect.voucherStartDelay)
                    } else {
                        voucherOverlay.showInvalidPopup("Your voucher code is wrong!")
                    }
                }
            }
            function onVoucherNotFound() {
                voucherOverlay.showInvalidPopup("Your voucher code is wrong!")
            }
            function onErrorOccurred(errorMsg) {
                voucherOverlay.showInvalidPopup("Cannot connect to server!")
            }
        }
    }

    Rectangle {
        id: shutterStartOverlay
        objectName: "shutterStartOverlay"
        anchors.fill: parent
        z: 3
        visible: false
        color: "black"

        Text {
            id: shutterStartText1
            text: "Ready to shoot"
            font {
                family: FontConfig.robotoBold.name
                bold: true
                pixelSize: UiScaler.sp(100)
            }
            anchors {
                centerIn: parent
                verticalCenterOffset: -UiScaler.dp(100)
            }
            color: "white"
        }

        Text {
            id: shutterStartText2
            text: "Click the Start button to start shooting"
            font {
                family: FontConfig.robotoBold.name
                bold: false
                pixelSize: UiScaler.sp(35)
            }
            anchors {
                horizontalCenter: shutterStartText1.horizontalCenter
                top: shutterStartText1.bottom
                topMargin: UiScaler.dp(15)
            }
            color: "white"
        }

        AppButton {
            id: startShutterBtn
            objectName: "startShutterButton"
            width: UiScaler.dp(760)
            height: UiScaler.dp(144)
            baseradius: UiScaler.dp(72)
            anchors {
                horizontalCenter: shutterStartText1.horizontalCenter
                top: shutterStartText2.bottom
                topMargin: UiScaler.dp(30)
            }
            imageHeight: height
            imageWidth: width
            sourceImage: "../../assets/images/shutterBtn.png"
            text: "📷 Start"
            textsize: UiScaler.sp(48)
            basecolor: "transparent"
            basecontains: "transparent"
            bordercolor: "transparent"
            shadow: "transparent"
            onClicked: {
                navigate("capture")
            }
        }

        Text {
            text: "STRESS_START_CAPTURE"
            color: "transparent"
            anchors.centerIn: startShutterBtn // Neo tọa độ vào nút Start
            z: 99
        }
    }

    function formatPrice(value) {
        var parts = Number(value).toString().split(".");
        parts[0] = parts[0].replace(/\B(?=(\d{3})+(?!\d))/g, ",");
        return parts.join(".");
    }
}
