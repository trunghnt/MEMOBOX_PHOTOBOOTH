import QtQuick
import QtQuick.Controls

Item {
    id: root
    objectName: "subjectFrameRoot"
    property int modelnumber
    property var sourceSubject
    property var textbelowSubject
    property int framevisible
    property alias widthContainer: subjectContainer.width
    property alias heightContainer: subjectContainer.height
    signal clicked(int index)
    property string bordercolor

    Rectangle {
        id: subjectContainer
        width: parent.width * 0.8 //Để tạm, nữa sửa sau
        height: parent.height * 0.7
        border.color: "#FFFFFF"
        border.width: UiScaler.dp(2.5)
        anchors.centerIn: parent
        radius: UiScaler.dp(25)
        color: "#66FFFFFF"

        Flickable {
            id: subjectFlick
            objectName: "subjectFlickable"
            anchors.fill: parent
            anchors.margins: UiScaler.dp(20)
            contentWidth: rowContent.width + UiScaler.dp(40)
            contentHeight: height
            flickableDirection: Flickable.HorizontalFlick
            boundsBehavior: Flickable.StopAtBounds
            clip: true

            Row {
                id: rowContent
                spacing: UiScaler.dp(20)

                width: childrenRect.width

                anchors.verticalCenter: parent.verticalCenter

                leftPadding: UiScaler.dp(20)
                rightPadding: UiScaler.dp(20)

                Repeater {
                    model: modelnumber

                    delegate: AppButton {
                        id: subjectItem
                        objectName: "topicItem_" + index
                        height: subjectContainer.height * 0.8
                        width: imageWidth
                        //width: height * 0.55
                        sourceImage: sourceSubject[index]
                        basecolor: "transparent"
                        basecontains: "transparent"
                        bordercolor: bordercolor
                        baseborderwidth: UiScaler.dp(2)
                        shadow: "transparent"
                        imageHeight: height
                        baseradius: 0
                        onClicked: root.clicked(index)
                        textbelow: textbelowSubject[index]
                        textbelowsize: UiScaler.sp(18)

                        opacity: {
                            let leftEdge = subjectItem.x
                            let rightEdge = subjectItem.x + subjectItem.width

                            let viewLeft = subjectFlick.contentX
                            let viewRight = subjectFlick.contentX + subjectFlick.width

                            if(leftEdge < viewLeft || rightEdge > viewRight) {
                                return 0.3
                            } else {
                                return 1
                            }
                        }

                        Behavior on opacity {
                            NumberAnimation {
                                duration: 200
                            }
                        }
                    }
                }
            }
        }
    }
}

/*Row {
        id: subject
        anchors.centerIn: parent
        spacing: 120

        Repeater {
            model: modelnumber
            AppButton {
                id: subjectAppbutton
                width: root.width * widthrate
                height: width * (heightrate/widthrate)
                onClicked: root.clicked()
                sourceImage: sourceSubject[index]
                textbelow: textbelowSubject[index]
                textbelowsize: 18
            }
        }
    }*/
