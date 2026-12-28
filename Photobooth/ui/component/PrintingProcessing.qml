import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root
    objectName: "printingRoot"
    width: UiScaler.dp(500)
    height: UiScaler.dp(350)
    radius: UiScaler.dp(40)
    color: "#66FFFFFF"

    property string printerImageSource: ""
    property int processingDurationMs: 10000
    property int photos: 1
    property real progressValue: 0

    signal processingFinished()

    function startProcessing() {
        progressValue = 0
        progressAnim.start()
    }

    NumberAnimation {
        id: progressAnim
        target: root
        property: "progressValue"
        from: 0
        to: 100
        duration: root.processingDurationMs * root.photos
        easing.type: Easing.Linear // Chạy đều không gia tốc
        onFinished: {
            root.processingFinished()
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: UiScaler.dp(40)
        spacing: UiScaler.dp(8)

        Text {
            text: "Printing..."
            objectName: "printingStatusText"
            font.family: FontConfig.robotoBold.name
            font.pixelSize: UiScaler.sp(26)
            font.bold: true
            color: "black"
            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: UiScaler.dp(10)
        }

        Text {
            text: "Please waiting for few minutes..."
            font.pixelSize: UiScaler.sp(16)
            color: Qt.lighter("black")
            Layout.alignment: Qt.AlignHCenter
            Layout.bottomMargin: UiScaler.dp(15)
        }

        Image {
            source: root.printerImageSource
            Layout.alignment: Qt.AlignHCenter
            Layout.fillHeight: true
            Layout.fillWidth: true
            fillMode: Image.PreserveAspectFit

            /*Rectangle {
                anchors.centerIn: parent
                width: UiScaler.dp(120)
                height: UiScaler.dp(120)
                color: "transparent"
                border.color: "#C2BCD6"
                border.width: 2
                radius: 10
                visible: root.printerImageSource === ""

                Text {
                    anchors.centerIn: parent
                    text: "Source Image\nTrống"
                    color: "#C2BCD6"
                    horizontalAlignment: Text.AlignHCenter
                }
            }*/
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: UiScaler.dp(15)
            spacing: UiScaler.dp(20)

            Text {
                objectName: "progressPercentText"
                text: Math.round(root.progressValue) + "%"
                font.pixelSize: UiScaler.sp(32)
                font.bold: true
                color: "black"
                font.family: FontConfig.robotoBold.name
                Layout.alignment: Qt.AlignVCenter
                Layout.preferredWidth: UiScaler.dp(80)
            }

            ProgressBar {
                id: customProgressBar
                objectName: "printingProgressBar"
                value: root.progressValue / 100
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignVCenter
                height: UiScaler.dp(18)

                background: Rectangle {
                    implicitWidth: UiScaler.dp(200)
                    implicitHeight: UiScaler.dp(18)
                    color: "#FFFFFF"
                    radius: height / 2
                }

                contentItem: Item {
                    implicitWidth: UiScaler.dp(200)
                    implicitHeight: UiScaler.dp(18)

                    Rectangle {
                        width: customProgressBar.visualPosition * parent.width
                        height: parent.height
                        radius: parent.height / 2
                        color: "#6D5CE6"
                    }
                }
            }
        }
    }

    // Component.onCompleted: startProcessing()
}
