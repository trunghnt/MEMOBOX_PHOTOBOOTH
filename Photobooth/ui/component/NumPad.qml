import QtQuick
import QtQuick.Layouts

Item {
    id: root
    objectName: "numPadRoot"
    width: UiScaler.dp(672)
    height: UiScaler.dp(720)

    Rectangle {
        id: frame
        anchors.fill: parent
        color: "#66FFFFFF"
        radius: UiScaler.dp(32)
        border.color: "white"
        border.width: UiScaler.dp(1.5)

        Column {
            anchors.horizontalCenter: frame.horizontalCenter
            anchors.top: frame.top
            anchors.topMargin: UiScaler.dp(48)
            spacing: UiScaler.dp(32)
            Rectangle {
                id: inputField
                anchors.horizontalCenter: parent.horizontalCenter
                width: UiScaler.dp(624)
                height: UiScaler.dp(96)
                border.color: "purple"
                border.width: UiScaler.dp(3)
                radius: UiScaler.dp(16)
                clip: true

                RowLayout {
                    anchors.centerIn: parent
                    spacing: UiScaler.dp(8)

                    Repeater {
                        model: 10
                        delegate: Text {
                            objectName: "digitText_" + index
                            text: {
                                let str = KeyPadController.inputString || "";
                                return index < str.length ? str.charAt(index) : "—";
                            }
                            font.pixelSize: UiScaler.sp(38)
                            color: {
                                let str = KeyPadController.inputString || "";
                                return index < str.length ? "black" : "#d3c5e3";
                            }
                        }
                    }

                }
            }

            GridLayout {
                anchors.horizontalCenter: parent.horizontalCenter
                columns: 3
                columnSpacing: UiScaler.dp(24)
                rowSpacing: UiScaler.dp(24)

                // Thứ tự phím giữ nguyên: 1..9, Clear, 0, Delete
                Repeater {
                    model: ["1", "2", "3", "4", "5", "6", "7", "8", "9", "Clear", "0", "Delete"]
                    delegate: AppButton {
                        id: keyBtn
                        required property string modelData
                        readonly property bool isDigit: modelData !== "Clear" && modelData !== "Delete"

                        objectName: "numBtn_" + modelData
                        width: UiScaler.dp(176)
                        height: UiScaler.dp(112)
                        text: modelData
                        basetextcolor: isDigit ? "#9240C5" : "white"
                        sourceImage: isDigit ? "../../assets/images/norBtn.png"
                                             : "../../assets/images/extraBtn.png"
                        basecontains: "transparent"
                        shadow: "transparent"
                        basecolor: "transparent"
                        imageHeight: height
                        imageWidth: width
                        baseradius: UiScaler.dp(24)
                        textsize: UiScaler.sp(28)
                        bordercolor: "transparent"
                        onClicked: {
                            if (modelData === "Clear")
                                KeyPadController.clearAll()
                            else if (modelData === "Delete")
                                KeyPadController.removeLastDigit()
                            else
                                KeyPadController.appendDigit(modelData)
                        }
                    }
                }
            }
        }
    }

    Connections {
        target: KeyPadController
        function onMaxDigitsReached() {
            voucherManage.fetchVouchers(KeyPadController.inputString)
        }
    }
}
