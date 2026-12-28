import QtQuick
import Countdown 1.0
import Photobooth

Rectangle {
    required property var app
    signal navigate(string target)

    anchors.fill: parent
    Background {
        bsource: "../../assets/videos/background.mp4"
        z: 0
    }

    Image {
        id: logoImage
        source: "../../assets/images/logoBeautyWorld.png"
        z: 2
        width: UiScaler.dp(600)
        height: UiScaler.dp(200)
        anchors {
            horizontalCenter: parent.horizontalCenter
            verticalCenterOffset: UiScaler.dp(300)
        }
    }

    AppButton {
        id: settingwindowHide
        objectName: "hiddenSettingBtn"
        width: 100
        height: 50
        text: "V1.0"
        basetextcolor: "transparent"
        basecolor: "transparent"
        basecontains: "transparent"
        bordercolor: "transparent"
        shadow: "transparent"
        textsize: UiScaler.sp(64)
        anchors {
            right: parent.right
            top: parent.top
            topMargin: UiScaler.dp(20)
            rightMargin: UiScaler.dp(40)
        }

        onClicked: {
            navigate("setting")
        }
        z: 4
        visible: true
    }

    AppButton {
        id: startUI_startBtn
        objectName: "startMainBtn"
        textsize: 86
        anchors.fill: parent
        basecolor: "transparent"
        basecontains: "transparent"
        shadow: "transparent"
        baseborderwidth: 0
        baseradius: 0
        onClicked: {
            navigate("layout")
            Countdown.startcount(app.selectScreenSeconds)
        }
        z: 2
    }

    Rectangle {
        id: highlightText
        width: parent.width
        height: UiScaler.sp(85)
        anchors {
            top: logoImage.bottom
            topMargin: -UiScaler.dp(33)
        }
        color: "transparent"
        Text {
            id: firstLineText
            anchors {
                top: parent.top
                horizontalCenter: parent.horizontalCenter
            }
            font.family: FontConfig.robotoBold.name
            font.pixelSize: UiScaler.sp(36)
            text: "Keep today's memories"
            font.bold: true
            color: "#D83B91"
        }
        Text {
            id: secondLineText
            anchors {
                top: parent.top
                horizontalCenter: parent.horizontalCenter
                topMargin: UiScaler.dp(60)
            }
            font.family: FontConfig.robotoBold.name
            font.pixelSize: UiScaler.sp(28)
            text: "Create your own sticker photos with multiple frames"
            font.bold: true
            color: "#293A9D"
        }
    }

    Rectangle {
        id: startGuideLine
        color: "transparent"
        anchors {
            bottom: parent.bottom
            bottomMargin: UiScaler.dp(80)
            horizontalCenter: parent.horizontalCenter
        }

        Text {
            id: startGuideLineText
            anchors.centerIn: parent
            font.family: FontConfig.robotoBold.name
            font.pixelSize: UiScaler.sp(24)
            text: "Touch the screen to start"
            font.bold: true
            color: "white"
        }
        Image {
            anchors {
                left: startGuideLineText.right
                leftMargin: 10
                verticalCenter: startGuideLineText.verticalCenter
            }
            source: "../../assets/images/touchicon.png"
            width: UiScaler.dp(24)
            height: UiScaler.dp(26)
        }

        border.width: 1.5
        border.color: "white"
        width: UiScaler.dp(440)
        height: UiScaler.dp(46)
        radius: UiScaler.dp(220)
        z: 2
    }
}
