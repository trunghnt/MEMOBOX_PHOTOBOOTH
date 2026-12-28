import QtQuick

// Shared screen header: round back button (top-left), centered title with
// underline, and the countdown clock (top-right).
// The item spans the full width of its parent and is as tall as the title
// underline's bottom edge, so `header.bottom` can be used where screens used
// to anchor to the underline image.
Item {
    id: root

    property string title: ""
    property bool showBack: true
    property bool showTitle: true
    property bool showClock: true

    property bool backEnabled: true
    property bool backVisible: true
    property bool clockEnabled: true

    property string backObjectName: ""
    property string clockObjectName: ""
    property string titleObjectName: ""

    signal backClicked()
    signal finishcount()

    anchors {
        top: parent.top
        left: parent.left
        right: parent.right
    }
    height: underline.y + underline.height

    AppButton {
        objectName: root.backObjectName
        visible: root.showBack && root.backVisible
        enabled: root.backEnabled
        textsize: UiScaler.sp(18)
        width: UiScaler.dp(80)
        height: UiScaler.dp(80)
        baseradius: width/2
        sourceImage: "../../assets/images/backicon.png"
        basecolor: "#66FFFFFF"
        bordercolor: "white"
        baseborderwidth: 1.5
        shadow: "transparent"
        anchors { left: parent.left; top: parent.top; leftMargin: UiScaler.dp(40); topMargin: UiScaler.dp(40) }
        onClicked: root.backClicked()
        z: 1
    }

    Clockcountdown {
        objectName: root.clockObjectName
        visible: root.showClock
        enabled: root.clockEnabled
        width: UiScaler.dp(80)
        height: UiScaler.dp(80)
        anchors {
            right: parent.right
            top: parent.top
            rightMargin: UiScaler.dp(40)
            topMargin: UiScaler.dp(40)
        }
        onFinishcount: root.finishcount()
    }

    Text {
        id: titleText
        objectName: root.titleObjectName
        visible: root.showTitle
        Accessible.role: Accessible.StaticText
        Accessible.name: text
        anchors {
            top: parent.top
            horizontalCenter: parent.horizontalCenter
            topMargin: UiScaler.dp(40)
        }
        font.family: FontConfig.robotoBold.name
        font.pixelSize: UiScaler.sp(36)
        text: root.title
        color: "#293A9D"
        font.bold: true
        z: 1
    }

    Image {
        id: underline
        visible: root.showTitle
        width: titleText.width + UiScaler.dp(30)
        height: UiScaler.dp(13)
        opacity: 0.7
        anchors {
            top: titleText.bottom
            topMargin: UiScaler.dp(5)
            horizontalCenter: titleText.horizontalCenter
        }
        source: "../../assets/images/underline.png"
        z: 1
    }
}
