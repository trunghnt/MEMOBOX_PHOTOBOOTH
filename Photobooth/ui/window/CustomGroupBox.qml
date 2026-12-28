import QtQuick
import QtQuick.Controls

// Group box with its title sitting on top of the border.
// titleBackground must match the colour of the surface behind the box so the
// border looks interrupted behind the title.
Rectangle {
    id: root
    property string title: ""
    property var stackView
    property color titleBackground: "#34495E"
    property color borderColor: "white"
    property real contentMargins: 0

    radius: 6
    color: "transparent"
    border.color: root.borderColor
    border.width: 1

    default property alias content: container.data

    Rectangle {
        anchors.left: parent.left
        anchors.leftMargin: 10
        anchors.verticalCenter: parent.top
        width: titleText.width + 10
        height: titleText.height
        color: root.titleBackground

        Text {
            id: titleText
            anchors.centerIn: parent
            text: root.title
            color: "white"
            font.bold: true
            font.pixelSize: 14
        }
    }

    Item {
        id: container
        anchors.fill: parent
        anchors.margins: root.contentMargins
    }
}
