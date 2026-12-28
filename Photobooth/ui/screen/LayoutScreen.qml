import QtQuick
import Countdown 1.0
import Photobooth

Rectangle {
    required property var app
    signal navigate(string target)

    anchors.fill: parent
    Background { bsource: "../../assets/images/normal_background.png" }

    z: 0

    ScreenHeader {
        id: layoutHeader
        title: "Select frame cut"
        backObjectName: "layoutBackBtn"
        onBackClicked: navigate("start")
        onFinishcount: navigate("start")
        z: 1
    }

    Item {
        anchors.centerIn: parent
        z: 2
        AppButton {
            id: frame8cut
            objectName: "layoutBtn_8cut"
            width: UiScaler.dp(300); height: 3/2 * width; anchors.centerIn: parent;
            onClicked: {
                app.startSession(8, app.priceFor8Cut);
                navigate("subject"); Countdown.startcount(app.selectScreenSeconds);
            }
            basecolor: "transparent"
            bordercolor: "transparent"
            basecontains: "transparent"
            shadow: "transparent"
            imageheight: height
            imagewidth: width
            textbelow: "8-cut"; textbelowsize: UiScaler.sp(28); sourceImage: "../../assets/images/image_8cut.png"

            Text {
                text: "STRESS_8CUT"
                color: "transparent"
                anchors.centerIn: parent
            }
        }

        AppButton {
            id: frame4cut
            objectName: "layoutBtn_4cut"
            width: UiScaler.dp(300); height: 3/2 * width;
            anchors { top: frame8cut.top; right: frame8cut.left; rightMargin: 100 }
            basecolor: "transparent"
            bordercolor: "transparent"
            basecontains: "transparent"
            shadow: "transparent"
            onClicked: {
                app.startSession(4, app.priceFor4Cut);
                app.quantity = 2;
                navigate("subject"); Countdown.startcount(app.selectScreenSeconds);
            }
            imageheight: height
            imagewidth: width
            textbelow: "4-cut"; textbelowsize: UiScaler.sp(28); sourceImage: "../../assets/images/image_4cut.png"
        }

        AppButton {
            id: framemulticut
            objectName: "layoutBtn_multicut"
            width: UiScaler.dp(300); height: 3/2 * width;
            anchors { top: frame8cut.top; left: frame8cut.right; leftMargin: 100 }
            basecolor: "transparent"
            basecontains: "transparent"
            bordercolor: "transparent"
            shadow: "transparent"
            onClicked: {
                app.startSession(9, app.priceForMultiCut);
                navigate("subject"); Countdown.startcount(app.selectScreenSeconds);
            }
            imageheight: height
            imagewidth: width
            textbelow: "Multi-cut"; textbelowsize: UiScaler.sp(28); sourceImage: "../../assets/images/image_multicut.png"
        }
    }
}
