import QtQuick
import QtQuick.Controls

Rectangle {
    id: gridRoot
    objectName: "filterGridRoot"
    width: UiScaler.dp(300)
    color: "#66FFFFFF"
    radius: UiScaler.dp(25)
    border.color: "white"; border.width: UiScaler.dp(2)

    property var backendFilterObj
    property int selectedIndex: -1

    Text {
        id: filterHeader
        objectName: "filterHeaderText"
        anchors {
            top: parent.top
            horizontalCenter: parent.horizontalCenter
            topMargin: UiScaler.dp(15)
        }
        font.family: FontConfig.robotoBold.name
        font.pixelSize: UiScaler.sp(28)
        text: "Filter Options"
        color: "#293A9D"
        font.bold: true
    }

    Text {
        id: filterText2
        anchors {
            top: filterHeader.bottom
            topMargin: UiScaler.dp(5)
            horizontalCenter: parent.horizontalCenter
        }
        font.family: FontConfig.robotoBold.name
        font.pixelSize: UiScaler.sp(16)
        text: "Create your style"
        color: "#293A9D"
        font.bold: false
    }

    ListModel {
        id: filterModel

        ListElement {
            filterName: "Original"
            filterIcon: "../../assets/filtericon/original.png"
            layers: []
        }

        ListElement {
            filterName: "Smooth"
            filterIcon: "../../assets/filtericon/smooth.png"
            layers: [
                ListElement { hex: "#FFDCD1"; opac: 0.14; mode: 21 },
                ListElement { hex: "#FFFFFF"; opac: 0.06; mode: 14 }
            ]
        }

        ListElement {
            filterName: "Fresh"
            filterIcon: "../../assets/filtericon/fresh.png"
            layers: [
                ListElement { hex: "#D4F1F4"; opac: 0.14; mode: 21 },
                ListElement { hex: "#FAFAFA"; opac: 0.05; mode: 14 }
            ]
        }

        ListElement {
            filterName: "B&W"
            filterIcon: "../../assets/filtericon/bw.png"
            layers: [
                ListElement { hex: "#808080"; opac: 1.00; mode: 26 }
            ]
        }

        ListElement {
            filterName: "Sepia"
            filterIcon: "../../assets/filtericon/sepia.png"
            layers: [
                ListElement { hex: "#6E523B"; opac: 0.70; mode: 26 },
                ListElement { hex: "#FDF5E6"; opac: 0.12; mode: 21 }
            ]
        }

        ListElement {
            filterName: "Golden"
            filterIcon: "../../assets/filtericon/golden.png"
            layers: [
                ListElement { hex: "#FFE5B4"; opac: 0.18; mode: 21 },
                ListElement { hex: "#FFB347"; opac: 0.06; mode: 15 }
            ]
        }

        ListElement {
            filterName: "Vintage"
            filterIcon: "../../assets/filtericon/vintage.png"
            layers: [
                ListElement { hex: "#6B4F4F"; opac: 0.14; mode: 21 },
                ListElement { hex: "#ECE3CE"; opac: 0.10; mode: 14 }
            ]
        }

        ListElement {
            filterName: "Warm"
            filterIcon: "../../assets/filtericon/warm.png"
            layers: [
                ListElement { hex: "#FFB3A7"; opac: 0.16; mode: 21 }
            ]
        }

        ListElement {
            filterName: "Cool"
            filterIcon: "../../assets/filtericon/cool.png"
            layers: [
                ListElement { hex: "#A0C4FF"; opac: 0.16; mode: 21 },
                ListElement { hex: "#E8DFF5"; opac: 0.06; mode: 21 }
            ]
        }
    }

    GridView {
        id: grid
        objectName: "filterGridView"
        anchors {
            left: parent.left
            right: parent.right
            bottom: parent.bottom
            top: filterText2.bottom
            topMargin: UiScaler.dp(10)
        }

        anchors.margins: UiScaler.dp(20)
        cellWidth: UiScaler.dp(180)
        cellHeight: UiScaler.dp(250)
        model: filterModel
        clip: true

        delegate: FilterIcon {
            objectName: "filterIcon_" + index
            iconSource: model.filterIcon
            filterName: model.filterName
            isSelected: gridRoot.selectedIndex === index

            onClicked: {
                if (gridRoot.selectedIndex === index) {
                    gridRoot.selectedIndex = -1
                    backendFilterObj.resetToOriginal()
                } else {
                    gridRoot.selectedIndex = index

                    backendFilterObj.clearLayers()
                    for (var i = 0; i < model.layers.count; i++) {
                        var l = model.layers.get(i)
                        backendFilterObj.addLayer(l.hex, l.opac, l.mode)
                    }

                    backendFilterObj.applyFilter()
                }
            }
        }
    }
}
