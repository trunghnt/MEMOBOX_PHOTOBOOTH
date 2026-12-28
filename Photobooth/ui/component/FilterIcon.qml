import QtQuick
import QtQuick.Effects

Item {
    id: root
    objectName: "filterIconRoot"
    width: UiScaler.dp(180)
    height: UiScaler.dp(250)

    // Các properties nhận từ bên ngoài
    property string iconSource: ""
    property string filterName: "Filter"
    property bool isSelected: false

    signal clicked()

    // Khối chứa Icon tròn
    Rectangle {
        id: iconContainer
        width: UiScaler.dp(168)
        height: UiScaler.dp(225)
        anchors.top: parent.top
        anchors.topMargin: UiScaler.dp(5)
        anchors.horizontalCenter: parent.horizontalCenter
        radius: UiScaler.dp(20)
        color: "white"

        // Hình ảnh icon
        Image {
            id: img
            width: parent.width * 0.95
            height: 10/9 * width
            source: root.iconSource
            anchors {
                horizontalCenter: parent.horizontalCenter
                top: parent.top
                topMargin: UiScaler.dp(12)
            }
            horizontalAlignment: Image.AlignHCenter
            verticalAlignment: Image.AlignVCenter
            fillMode: Image.PreserveAspectCrop
        }

        // MultiEffect giúp cắt tròn ảnh một cách tối ưu trên Qt6
        /*MultiEffect {
            source: img
            anchors.fill: parent
            maskEnabled: true
            maskThresholdMin: 0.5
            maskSpreadAtMin: 0.5
            maskSource: ShaderEffectSource {
                sourceItem: Rectangle {
                    width: iconContainer.width
                    height: iconContainer.height
                    radius: width / 2
                }
            }
        }*/

        // Hiệu ứng viền Highlight khi được chọn
        Rectangle {
            anchors.fill: parent
            radius: iconContainer.radius
            color: "transparent"
            border.color: root.isSelected ? "#9154FF" : "transparent"
            border.width: UiScaler.dp(2.5)

            // Animation mượt mà khi đổi trạng thái viền
            Behavior on border.color { ColorAnimation { duration: 200 } }
        }

        // Dấu tick xanh xuất hiện ở giữa khi được chọn
        Rectangle {
            id: tickMark
            width: UiScaler.dp(30)
            height: UiScaler.dp(30)
            radius: UiScaler.dp(5)
            color: "#9154FF"
            anchors {
                top: parent.top
                right: parent.right
                topMargin: UiScaler.dp(10)
                rightMargin: UiScaler.dp(10)
            }

            opacity: root.isSelected ? 1.0 : 0.0

            // Hiệu ứng scale và fade in/out
            Behavior on opacity { NumberAnimation { duration: 200 } }
            Behavior on scale { NumberAnimation { duration: 200; easing.type: Easing.OutBack } }

            Text {
                text: "✓"
                color: "white"
                font.family: FontConfig.robotoBold.name
                font.bold: true
                font.pixelSize: UiScaler.dp(24)
                anchors.centerIn: parent
            }
        }

        // Tên bộ lọc ở phía dưới
        Text {
            objectName: "filterIconNameText"
            text: root.filterName
            color: "#8F919F"
            font.pixelSize: UiScaler.dp(18)
            font.family: FontConfig.robotoBold.name
            font.bold: false
            anchors.top: img.bottom
            anchors.topMargin: 5
            anchors.horizontalCenter: parent.horizontalCenter
        }

        MouseArea {
            objectName: "filterIconMouseArea"
            anchors.fill: parent
            onClicked: root.clicked()
            cursorShape: Qt.PointingHandCursor
        }
    }
}
