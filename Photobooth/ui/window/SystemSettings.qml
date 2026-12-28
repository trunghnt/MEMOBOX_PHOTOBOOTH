import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

Rectangle {
    id: root
    anchors.fill: parent
    color: "#34495E"

    // Component Switch dùng chung
    component ModernSwitch : Switch {
        id: control
        indicator: Rectangle {
            implicitWidth: 44; implicitHeight: 24; x: control.leftPadding; y: parent.height / 2 - height / 2; radius: 12
            color: control.checked ? "#4CD964" : "#BDC3C7"
            Rectangle {
                x: control.checked ? parent.width - width - 2 : 2; y: 2; width: 20; height: 20; radius: 10; color: "white"
                Behavior on x { NumberAnimation { duration: 200 } }
            }
        }
    }

    // Ô nhập số nguyên: hiển thị `value`, chỉ phát committed() khi editingFinished
    // (không ghi theo từng phím gõ). Nơi dùng tự quyết định ghi xuống C++.
    component IntSettingField : TextField {
        property int value
        signal committed(real newValue)

        text: value.toString()
        Layout.preferredWidth: 69
        horizontalAlignment: Text.AlignHCenter

        onValueChanged: {
            if (text !== value.toString())
                text = value.toString()
        }

        onEditingFinished: committed(parseInt(text))
    }

    // ComboBox đồng bộ với một thuộc tính chuỗi: currentIndex = model.indexOf(value),
    // đồng bộ lại khi value đổi, phát committed() khi người dùng chọn.
    component SyncComboBox : ComboBox {
        property string value
        property bool _ready: false
        signal committed(string newValue)

        Layout.fillWidth: true

        function syncIndex() {
            currentIndex = model.indexOf(value)
        }

        Component.onCompleted: {
            syncIndex()
            _ready = true
        }

        onValueChanged: {
            if (_ready)
                syncIndex()
        }

        onActivated: committed(currentText)
    }

    // Công tắc đồng bộ với một thuộc tính bool: chỉ phát committed() khi checked khác value.
    component SettingSwitch : ModernSwitch {
        property bool value
        signal committed(bool newValue)

        checked: value

        onValueChanged: {
            if (checked !== value)
                checked = value
        }

        onCheckedChanged: {
            if (value !== checked)
                committed(checked)
        }
    }

    // Header
    Rectangle {
        id: header
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.topMargin: 20
        height: 55
        color: "transparent"

        z: 10

        // 1. NÚT BACK (Nằm bên trong Header)
        Button {
            id: backButton
            text: "◀ Back"
            anchors.left: parent.left
            anchors.leftMargin: 20
            anchors.verticalCenter: parent.verticalCenter
            implicitWidth: 90
            implicitHeight: 40

            background: Rectangle {
                color: backButton.pressed ? "#1d6fa5" : "#2c3e50"
                radius: 6
                border.color: "#3498db"
                border.width: 1
            }

            contentItem: Text {
                text: backButton.text
                color: "white"
                font.pixelSize: 13
                font.bold: true
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }

            onClicked: {
                systemSettings.restoreSavedSettings()

                if (typeof stackView !== "undefined") stackView.pop()
            }
        }

        // TIÊU ĐỀ (Vẫn nằm giữa Header)
        Text {
            text: "Cài đặt hệ thống"
            anchors.centerIn: parent
            color: "white"
            font.pixelSize: 20
            font.bold: true
        }
    }
    // Footer
    Rectangle {
        id: footer
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: 55
        color: "#263238"

        RowLayout {
            anchors.fill: parent
            anchors.margins: 6
            spacing: 8
            Text { text: "ID: PBHGM020100001"; color: "#90A4AE"; font.pixelSize: 10 }
            Item { Layout.fillWidth: true }
            Text { text: "Version: 2.0.3.4"; color: "#90A4AE"; font.pixelSize: 10 }
        }

        Button {
            id: saveButton
            anchors.centerIn: parent
            implicitWidth: 180; implicitHeight: 36
            text: saveButton.saved ? "✓ ĐÃ LƯU" : "LƯU CÀI ĐẶT"
            property bool saved: false

            background: Rectangle {
                color: saveButton.pressed
                       ? "#1a6b2a"
                       : saveButton.saved ? "#1565C0" : "#4caf50"
                radius: 4
            }
            contentItem: Text {
                text: parent.text; color: "white"
                font.pixelSize: 13; font.bold: true
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }
            // KẾT NỐI: Gọi hàm lưu của C++
            onClicked: {
                systemSettings.saveSettings()
                saveButton.saved = true
                savedTimer.restart()
            }
            Timer {
                id: savedTimer
                interval: 2000
                onTriggered: saveButton.saved = false
            }
        }
    }

    // Content area
    Rectangle {
        id: contentArea
        anchors.top: header.bottom
        anchors.topMargin: 12
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: footer.top
        color: "transparent"

        RowLayout {
            id: mainRow
            anchors.fill: parent
            anchors.margins: 20
            spacing: 20

            // Left column (50%)
            ColumnLayout {
                id: leftCol
                Layout.preferredWidth: contentArea.width * 0.5
                Layout.fillHeight: true
                spacing: 12

                /* Cài đặt mặc định */
                CustomGroupBox {
                    id: defaultSettingBox
                    title: "Cài đặt mặc định"
                    radius: 4
                    Layout.fillWidth: true
                    implicitHeight: 200

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 15
                        anchors.topMargin: 12
                        spacing: 10

                        RowLayout {
                            spacing: 8
                            Label { text: "Ngôn ngữ:"; color: "white"; Layout.preferredWidth: 160 }
                            SyncComboBox {
                                id: cbLang
                                model: ["Tiếng Việt", "English"]
                                value: systemSettings.language
                                onCommitted: newValue => systemSettings.language = newValue
                            }
                        }
                        RowLayout {
                            spacing: 8
                            Label { text: "Quốc gia:"; color: "white"; Layout.preferredWidth: 160 }
                            SyncComboBox {
                                id: cbCountry
                                model: ["Việt Nam (VNM)", "Korea"]
                                value: systemSettings.country
                                onCommitted: newValue => systemSettings.country = newValue
                            }
                        }
                        RowLayout {
                            spacing: 8
                            Label { text: "Chế độ chạy:"; color: "white"; Layout.preferredWidth: 160 }
                            SyncComboBox {
                                id: cbMode
                                model: ["Chế độ sản xuất", "Thử nghiệm"]
                                value: systemSettings.runMode
                                onCommitted: newValue => systemSettings.runMode = newValue
                            }
                        }
                        RowLayout {
                            spacing: 8
                            Label { text: "Máy chủ:"; color: "white"; Layout.preferredWidth: 160 }
                            SyncComboBox {
                                id: cbServer
                                model: ["Sản xuất", "Thử nghiệm"]
                                value: systemSettings.server
                                onCommitted: newValue => systemSettings.server = newValue
                            }
                        }
                        RowLayout {
                            spacing: 8
                            Label { text: "Địa chỉ máy chủ:"; color: "white"; Layout.preferredWidth: 160 }
                            TextField {
                                id: tfServerUrl
                                Layout.fillWidth: true

                                Component.onCompleted: {
                                    text = systemSettings.serverUrl
                                }

                                Connections {
                                    target: systemSettings

                                    function onServerUrlChanged() {
                                        if (tfServerUrl.text !== systemSettings.serverUrl)
                                            tfServerUrl.text = systemSettings.serverUrl
                                    }
                                }

                                onEditingFinished: {
                                    systemSettings.serverUrl = text
                                }
                            }
                        }
                    }
                }

                /* Cài đặt bộ hẹn giờ */
                CustomGroupBox {
                    id: timerSettingBox
                    title: "Cài đặt bộ hẹn giờ"
                    Layout.fillWidth: true
                    implicitHeight: 200

                    RowLayout {
                        anchors.fill: parent; anchors.margins: 15; anchors.topMargin: 20; spacing: 40

                        // Cột trái Timer
                        ColumnLayout {
                            Layout.fillWidth: true; Layout.alignment: Qt.AlignTop; spacing: 15
                            GridLayout {
                                columns: 3; columnSpacing: 8; rowSpacing: 8; Layout.fillWidth: true
                                Label { text: "Xem trước:"; color: "white"; Layout.preferredWidth: 120 }
                                IntSettingField {
                                    id: tfPreview
                                    value: systemSettings.previewTimer
                                    onCommitted: newValue => systemSettings.previewTimer = newValue
                                }
                                Label { text: "giây"; color: "white" }

                                Label { text: "Màn hình chọn:"; color: "white"; Layout.preferredWidth: 120 }
                                IntSettingField {
                                    id: tfSelectScreen
                                    value: systemSettings.selectScreenTimer
                                    onCommitted: newValue => systemSettings.selectScreenTimer = newValue
                                }
                                Label { text: "giây"; color: "white" }

                                Label { text: "Ảnh lựa chọn:"; color: "white"; Layout.preferredWidth: 120 }
                                IntSettingField {
                                    id: tfPhotoSelect
                                    value: systemSettings.photoSelectTimer
                                    onCommitted: newValue => systemSettings.photoSelectTimer = newValue
                                }
                                Label { text: "giây"; color: "white" }

                                Label { text: "Chờ thanh toán:"; color: "white"; Layout.preferredWidth: 120 }
                                IntSettingField {
                                    id: tfWaitPayment
                                    value: systemSettings.waitPaymentTimer
                                    onCommitted: newValue => systemSettings.waitPaymentTimer = newValue
                                }
                                Label { text: "giây"; color: "white" }

                                Label { text: "Màn hình lỗi:"; color: "white"; Layout.preferredWidth: 120 }
                                IntSettingField {
                                    id: tfErrorScreen
                                    value: systemSettings.errorScreenTimer
                                    onCommitted: newValue => systemSettings.errorScreenTimer = newValue
                                }
                                Label { text: "giây"; color: "white" }
                            }
                        }

                        // Cột phải Timer
                        ColumnLayout {
                            Layout.fillWidth: true; Layout.alignment: Qt.AlignTop; spacing: 8

                            RowLayout {
                                Layout.fillWidth: true; spacing: 8
                                Label { text: "Chọn bộ lọc:"; color: "white"; Layout.preferredWidth: 140 }
                                Item { width: 16 }
                                IntSettingField {
                                    id: tfFilter
                                    value: systemSettings.filterTimer
                                    onCommitted: newValue => systemSettings.filterTimer = newValue
                                }
                                Label { text: "giây"; color: "white" }
                            }
                            RowLayout {
                                Layout.fillWidth: true; spacing: 8
                                Label { text: "Phương thức thanh toán:"; color: "white"; Layout.preferredWidth: 140 }
                                Item { width: 16 }
                                IntSettingField {
                                    id: tfPaymentMethod
                                    value: systemSettings.paymentMethodTimer
                                    onCommitted: newValue => systemSettings.paymentMethodTimer = newValue
                                }
                                Label { text: "giây"; color: "white" }
                            }
                            RowLayout {
                                Layout.fillWidth: true; spacing: 8
                                Label { text: "Thanh toán đơn giá:"; color: "white"; Layout.preferredWidth: 140 }
                                Item { width: 16 }
                                IntSettingField {
                                    id: tfUnitPayment
                                    value: systemSettings.unitPaymentTimer
                                    onCommitted: newValue => systemSettings.unitPaymentTimer = newValue
                                }
                                Label { text: "giây"; color: "white" }
                            }
                            RowLayout {
                                Layout.fillWidth: true; spacing: 8
                                Label { text: "Chọn mã giảm giá:"; color: "white"; Layout.preferredWidth: 140 }
                                Item { width: 16 }
                                IntSettingField {
                                    id: tfDiscount
                                    value: systemSettings.discountTimer
                                    onCommitted: newValue => systemSettings.discountTimer = newValue
                                }
                                Label { text: "giây"; color: "white" }
                            }
                            RowLayout {
                                Layout.fillWidth: true; spacing: 8
                                Label { text: "Chờ in:"; color: "white"; Layout.preferredWidth: 140 }
                                Item { width: 16 }
                                IntSettingField {
                                    id: tfPrintWait
                                    value: systemSettings.printWaitTimer
                                    onCommitted: newValue => systemSettings.printWaitTimer = newValue
                                }
                                Label { text: "giây"; color: "white" }
                            }
                        }
                    }
                }

                /* Cài đặt máy ảnh */
                CustomGroupBox {
                    id: cameraSettingBox
                    title: "Cài đặt máy ảnh"
                    Layout.fillWidth: true
                    implicitHeight: 200

                    RowLayout {
                        anchors.fill: parent; anchors.margins: 12; anchors.topMargin: 20; spacing: 120
                        ColumnLayout {
                            Layout.fillWidth: true; spacing: 10
                            RowLayout {
                                Label { text: "Tổng số lượt chụp:"; color: "white"; Layout.preferredWidth: 180 }
                                IntSettingField {
                                    id: tfTotalShots
                                    value: systemSettings.totalShots
                                    onCommitted: newValue => systemSettings.totalShots = newValue
                                }
                                Item { width: 8 }
                            }
                            RowLayout {
                                Label { text: "Đếm ngược chụp tự động:"; color: "white"; Layout.preferredWidth: 180 }
                                IntSettingField {
                                    id: tfAutoCountdown
                                    value: systemSettings.autoCountdown
                                    onCommitted: newValue => systemSettings.autoCountdown = newValue
                                }
                                Item { width: 8 }
                            }
                            RowLayout {
                                Label { text: "Số ảnh chụp đối với 4 cut:"; color: "white"; Layout.preferredWidth: 180 }
                                IntSettingField {
                                    id: tfShots4Cut
                                    value: systemSettings.shots4Cut
                                    onCommitted: newValue => systemSettings.shots4Cut = newValue
                                }
                                Item { width: 8 }
                            }
                            RowLayout {
                                Label { text: "Số ảnh chụp đối với 8 cut:"; color: "white"; Layout.preferredWidth: 180 }
                                IntSettingField {
                                    id: tfShots8Cut
                                    value: systemSettings.shots8Cut
                                    onCommitted: newValue => systemSettings.shots8Cut = newValue
                                }
                                Item { width: 8 }
                            }
                        }
                        ColumnLayout {
                            Layout.preferredWidth: root.width * 0.44
                            spacing: 10

                            RowLayout {
                                Layout.alignment: Qt.AlignLeft
                                Label { text: "Số ảnh thu nhỏ tối đa:"; color: "white"; Layout.preferredWidth: 180 }
                                IntSettingField {
                                    id: tfMaxThumbs
                                    Layout.preferredWidth: 68
                                    value: systemSettings.maxThumbs
                                    onCommitted: newValue => systemSettings.maxThumbs = newValue
                                }
                                Item { width: 8 }
                            }
                            RowLayout {
                                Layout.alignment: Qt.AlignLeft
                                Label { text: "Khoảng thời gian EVF GC:"; color: "white"; Layout.preferredWidth: 180 }
                                IntSettingField {
                                    id: tfEvfGc
                                    Layout.preferredWidth: 68
                                    value: systemSettings.evfGcInterval
                                    onCommitted: newValue => systemSettings.evfGcInterval = newValue
                                }
                                Item { width: 8 }
                            }
                            RowLayout {
                                Layout.alignment: Qt.AlignLeft
                                Label { text: "Khoảng tắt EVF (ms):"; color: "white"; Layout.preferredWidth: 180 }
                                IntSettingField {
                                    id: tfEvfOff
                                    Layout.preferredWidth: 68
                                    value: systemSettings.evfOffInterval
                                    onCommitted: newValue => {
                                        if (!isNaN(newValue))
                                            systemSettings.evfOffInterval = newValue
                                    }
                                }
                                Item { width: 8 }
                            }
                        }
                    }
                }
            }

            // Right column (50%)
            ColumnLayout {
                id: rightCol
                Layout.preferredWidth: contentArea.width * 0.5; Layout.fillHeight: true; spacing: 12

                RowLayout {
                    Layout.fillWidth: true; spacing: 15

                    /* Cài đặt nâng cao */
                    CustomGroupBox {
                        id: advancedSettingBox
                        title: "Cài đặt nâng cao"
                        radius: 4
                        Layout.fillWidth: true
                        implicitHeight: 200

                        ColumnLayout {
                            anchors.fill: parent; anchors.margins: 15; anchors.topMargin: 15; spacing: 12
                            RowLayout {
                                Label { text: "Máy in thẻ:"; color: "white"; Layout.preferredWidth: 140 }
                                Item { Layout.fillWidth: true }
                                SettingSwitch {
                                    id: swCardPrinter
                                    value: systemSettings.cardPrinterEnabled
                                    onCommitted: newValue => systemSettings.cardPrinterEnabled = newValue
                                }
                            }
                            RowLayout {
                                Label { text: "Máy in ảnh:"; color: "white"; Layout.preferredWidth: 140 }
                                Item { Layout.fillWidth: true }
                                SettingSwitch {
                                    id: swPhotoPrinter
                                    value: systemSettings.photoPrinterEnabled
                                    onCommitted: newValue => systemSettings.photoPrinterEnabled = newValue
                                }
                            }
                            RowLayout {
                                Label { text: "Điều khiển nguồn:"; color: "white"; Layout.preferredWidth: 140 }
                                Item { Layout.fillWidth: true }
                                SettingSwitch {
                                    id: swPowerCtrl
                                    value: systemSettings.powerCtrlEnabled
                                    onCommitted: newValue => systemSettings.powerCtrlEnabled = newValue
                                }
                            }
                            RowLayout {
                                Label { text: "Tạm ngừng vận hành:"; color: "#FF5252"; font.bold: true; Layout.preferredWidth: 140 }
                                Item { Layout.fillWidth: true }
                                SettingSwitch {
                                    id: swPauseOp
                                    value: systemSettings.pauseOpEnabled
                                    onCommitted: newValue => systemSettings.pauseOpEnabled = newValue
                                }
                            }
                        }
                    }

                    /* Cài đặt âm thanh */
                    CustomGroupBox {
                        id: soundSettingBox
                        title: "Cài đặt âm thanh"
                        Layout.fillWidth: true
                        implicitHeight: 200

                        ColumnLayout {
                            anchors.fill: parent; anchors.margins: 12; anchors.topMargin: 15; spacing: 8
                            RowLayout {
                                Label { text: "Hướng dẫn giọng:"; color: "white"; Layout.preferredWidth: 140 }
                                Item { Layout.fillWidth: true }
                                SettingSwitch {
                                    id: swVoiceGuide
                                    value: systemSettings.voiceGuideEnabled
                                    onCommitted: newValue => systemSettings.voiceGuideEnabled = newValue
                                }
                            }
                            RowLayout {
                                Label { text: "Nhạc nền:"; color: "white"; Layout.preferredWidth: 140 }
                                Item { Layout.fillWidth: true }
                                SettingSwitch {
                                    id: swBgmOn
                                    value: systemSettings.bgmEnabled
                                    onCommitted: newValue => systemSettings.bgmEnabled = newValue
                                }
                            }
                            RowLayout {
                                Label { text: "Âm lượng:"; color: "white"; Layout.preferredWidth: 140 }
                                Slider {
                                    id: sVolume

                                    from: 0
                                    to: 1

                                    Layout.fillWidth: true

                                    value: systemSettings.volume

                                    Connections {
                                        target: systemSettings

                                        function onVolumeChanged() {
                                            if (sVolume.value !== systemSettings.volume)
                                                sVolume.value = systemSettings.volume
                                        }
                                    }

                                    onMoved: {
                                        if (systemSettings.volume !== value)
                                            systemSettings.volume = value
                                    }

                                    background: Rectangle {
                                        x: sVolume.leftPadding
                                        y: sVolume.topPadding + sVolume.availableHeight / 2 - height / 2

                                        implicitWidth: 200
                                        implicitHeight: 4

                                        width: sVolume.availableWidth
                                        height: implicitHeight

                                        radius: 2
                                        color: "#BDC3C7"

                                        Rectangle {
                                            width: sVolume.visualPosition * parent.width
                                            height: parent.height
                                            color: "#4CD964"
                                            radius: 2
                                        }
                                    }
                                }
                            }
                            RowLayout {
                                Label { text: "Nhạc nền in:"; color: "white"; Layout.preferredWidth: 140 }
                                Item { Layout.fillWidth: true }
                                SettingSwitch {
                                    id: swPrintBgmOn
                                    value: systemSettings.printBgmEnabled
                                    onCommitted: newValue => systemSettings.printBgmEnabled = newValue
                                }
                            }
                        }
                    }
                }

                // Bottom row: Auto shutdown + Maintenance
                RowLayout {
                    Layout.fillWidth: true; spacing: 12
                    Rectangle {
                        color: "white"; radius: 6; border.color: "#B0BEC5"; border.width: 1
                        Layout.fillWidth: true; implicitHeight: 140
                        ColumnLayout {
                            anchors.fill: parent; anchors.margins: 12; spacing: 8
                            Text { text: "Cài đặt tự động đóng"; color: "#37474F"; font.bold: true; font.pixelSize: 14 }
                            Text { text: "Đặt thời gian tự động tắt cho từng ngày trong tuần."; color: "#37474F"; wrapMode: Text.WordWrap }
                            Button {
                                text: "Cài đặt"; Layout.fillWidth: true
                                background: Rectangle { color: "#4CAF50"; radius: 4 }
                                contentItem: Text { text: parent.text; color: "white"; horizontalAlignment: Text.AlignHCenter }
                            }
                        }
                    }

                    Rectangle {
                        color: "white"; radius: 6; border.color: "#B0BEC5"; border.width: 1
                        Layout.fillWidth: true; implicitHeight: 140
                        ColumnLayout {
                            anchors.fill: parent; anchors.margins: 12; spacing: 8
                            Text { text: "Bảo trì hệ thống"; color: "#37474F"; font.bold: true; font.pixelSize: 14 }
                            RowLayout {
                                spacing: 8
                                Label { text: "API Queue:"; color: "#37474F" }
                                Label { text: "대기: 0 / 완료: 0 / 실패: 0"; color: "#2E7D32"; font.bold: true }
                            }
                            Button {
                                text: "Xóa hàng chờ"; Layout.fillWidth: true
                                background: Rectangle { color: "#E53935"; radius: 4 }
                                contentItem: Text { text: parent.text; color: "white"; horizontalAlignment: Text.AlignHCenter }
                                // KẾT NỐI: Gọi hàm xóa queue
                                onClicked: systemSettings.clearQueue()
                            }
                        }
                    }
                }
            }
        }
    }
}
