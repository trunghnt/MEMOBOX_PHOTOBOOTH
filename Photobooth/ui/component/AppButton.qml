import QtQuick
import QtMultimedia

Item {
    id: root
    objectName: "appButtonRoot"
    property alias textsize: buttonText.font.pixelSize
    property alias text: buttonText.text
    property alias text2: buttonText_2.text
    property alias textbelow: belowText.text
    property alias textbelowsize: belowText.font.pixelSize
    property color basecolor: "#CC8E7F91"
    property alias sourceImage: buttonImage.source
    signal clicked()
    property int baseradius: 15
    property double baseborderwidth: 1
    property color basecontains: "#FFACC7"
    property color shadow: "#406E5A7E"
    property color bordercolor: "#B197FC"
    property alias imagewidth: buttonImage.width
    property alias imageheight: buttonImage.height
    property color basetextcolor: "#F8FAFF"
    property double imageWidth: buttonImage.width
    property double imageHeight: root.height * 2/3
    property int btnText_verticalCenterOffset

    property bool enableClickAnimation: true


    Accessible.role: Accessible.Button
    Accessible.name: {
        if (text !== "") return text;
        if (objectName !== "") return objectName;
        return "AppButton";
    }
    Accessible.description: text2 !== "" ? text2 : ""
    Accessible.onPressAction: {
        root.clicked()
    }

    MouseArea {
        id: commonbuttonMousearea
        objectName: "appButtonMouseArea"
        Accessible.ignored: true
        anchors.fill: parent
        hoverEnabled: true
        z: 10
        onClicked: root.clicked()
    }
    Item {
        id: visualContainer
        anchors.fill: parent
        scale: (root.enableClickAnimation && commonbuttonMousearea.pressed) ? 0.92 : 1.0

        Behavior on scale {
            NumberAnimation {
                duration: 100
                easing.type: Easing.OutQuad
            }
        }
        Rectangle {
            id: commonbutton

            anchors.fill: parent
            border.color: bordercolor
            radius: baseradius
            border.width: baseborderwidth
            z: 1

            color: if(commonbuttonMousearea.containsPress) {
                       return Qt.darker(basecontains)
                   } else if(commonbuttonMousearea.containsMouse) {
                       return basecontains
                   } else {
                       return basecolor
                   }

            Image {
                id: buttonImage
                anchors.centerIn: parent
                height: imageHeight
                width: height * (implicitWidth / implicitHeight)
                sourceSize: Qt.size(width, height)
                asynchronous: true
                z: 0
            }

            Text {
                id: buttonText
                objectName: "appButtonMainText"
                anchors.centerIn: parent
                anchors.verticalCenterOffset: btnText_verticalCenterOffset
                font.family: FontConfig.robotoBold.name
                font.bold: true
                color: basetextcolor
                wrapMode: Text.WordWrap
            }

            Text {
                id: buttonText_2
                objectName: "appButtonSubText"
                anchors {
                    top: buttonText.bottom
                    topMargin: UiScaler.dp(2)
                    horizontalCenter: buttonText.horizontalCenter
                }
                font.family: FontConfig.robotoBold.name
                font.bold: false
                color: basetextcolor
                wrapMode: Text.WordWrap
                font.pixelSize: buttonText.font.pixelSize - UiScaler.dp(2)
            }

            Text {
                id: belowText
                objectName: "appButtonBelowText"
                anchors {
                    top: parent.bottom
                    topMargin: UiScaler.sp(10)
                    horizontalCenter: parent.horizontalCenter
                }
                font.family: FontConfig.robotoBold.name
                font.bold: true
                color: "#5D5C61"
                visible: true
            }

        }

        Rectangle {
            id: commonbutton_shadow1
            width: commonbutton.width
            height: commonbutton.height
            radius: commonbutton.radius
            color: Qt.lighter(shadow)
            x: 2
            y: 3
            z: 0
        }

        Rectangle {
            id: commonbutton_shadow2
            width: commonbutton.width
            height: commonbutton.height
            radius: commonbutton.radius
            color: shadow
            x: 3.5
            y: 5
            z: -1
        }

        Rectangle{
            id: commonbutton_shadow3
            visible: if(commonbuttonMousearea.containsMouse) {
                         return true
                     } else {
                         return false
                     }

            width: commonbutton.width
            height: commonbutton.height
            radius: commonbutton.radius
            color: Qt.darker(shadow)
            x: 5
            y: 7
            z: -1
        }
    }


}
