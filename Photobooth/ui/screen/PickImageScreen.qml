import QtQuick
import Countdown 1.0
import PhotoSlotModel 1.0
import ImageProcessor 1.0
import Photobooth

Rectangle {
    id: pickImageRect
    required property var app
    required property FrameRenderer previewFrame
    signal navigate(string target)
    anchors.fill: parent
    Background { bsource: "../../assets/images/normal_background.png" }
    Component.onCompleted: PhotoSlotModel.setupSlots(app.framecut)

    ScreenHeader {
        id: pickImageHeader
        title: "Select your images"
        titleObjectName: "pickImageHeader"
        showBack: false
        showClock: false
        z: 1
    }

    ScreenHeader {
        id: pickImageClock
        showBack: false
        showTitle: false
        onFinishcount: navigate("start")
        z: 4
    }

    AppButton {
        id: confirm_pickImage
        objectName: "confirmPickImageButton"
        textsize: UiScaler.sp(18); width: frameContainer.width; height: width * 57/300; text: "CONFIRM"
        visible: PhotoSlotModel.isFull
        basecolor: "transparent"
        basecontains: "transparent"
        bordercolor: "transparent"
        shadow: "transparent"
        sourceImage: "../../assets/images/shutterBtn.png"
        imageHeight: height
        imageWidth: width
        anchors { horizontalCenter: frameContainer.horizontalCenter; top: frameContainer.bottom; topMargin: UiScaler.dp(10) }
        onClicked: {
            previewFrame.clearFilterLayers();
            previewFrame.resetFilters();
            ImageProcessor.clearLayers();
            app.selectedFilterIndex = -1;
            navigate("filter");
            Countdown.startcount(app.selectFilterSeconds);
        }
        z: 1

        Text {
            text: "STRESS_CONFIRM_PICK"
            color: "transparent"
            anchors.centerIn: parent
        }
    }

    // Giao diện Nằm ngang: Frame bên Phải, Chọn ảnh bên Trái
    Rectangle {
        id: frameContainer
        width: UiScaler.dp(520); height: UiScaler.dp(780); color: "transparent"
        anchors { verticalCenter: parent.verticalCenter; verticalCenterOffset: UiScaler.dp(10); right: parent.right; rightMargin: UiScaler.dp(32) }
        FrameRenderer {
            id: frameRenderer
            anchors.fill: parent; slotModel: PhotoSlotModel
            backgroundSource: app.selectedFrameData ? app.selectedFrameData.background : ""
            overlaySource: app.selectedFrameData ? app.selectedFrameData.overlay : ""
        }
    }

    // Box chọn ảnh (Nằm ngang)
    Rectangle {
        id: imageSelectorBox
        anchors {
            right: frameContainer.left
            top: frameContainer.top
            rightMargin: UiScaler.dp(24)
            left: parent.left
            leftMargin: UiScaler.dp(32)
        }
        height: UiScaler.dp(490)
        color: "transparent"

        // ImageDisplay vuốt ngang
        Rectangle {
            id: imageSelectFrame
            anchors { top: parent.top; left: parent.left; right: parent.right }
            height: UiScaler.dp(470)
            color: "#66FFFFFF"; radius: UiScaler.dp(15); border.color: "white"; border.width: UiScaler.dp(2.5)

            Flickable {
                id: hFlick
                objectName: "hFlick"
                Accessible.role: Accessible.Group
                Accessible.name: "hFlick"
                anchors.fill: parent; anchors.margins: UiScaler.dp(20)
                contentWidth: hGrid.width; contentHeight: height
                flickableDirection: Flickable.HorizontalFlick
                clip: true

                Grid {
                    id: hGrid
                    // Multicut (framecut 9): 1 hàng, cuộn ngang. 4cut và 8cut: 2 hàng
                    rows: app.framecut === 9 ? 1 : 2
                    spacing: UiScaler.dp(20)
                    anchors.verticalCenter: parent.verticalCenter
                    Repeater {
                        model: app.sessionPhotos
                        delegate: Item {
                            objectName: "delegateToPick"
                            // Chiều cao cố định, chiều rộng theo tỉ lệ của từng loại frame
                            height: app.framecut === 9 ? (hFlick.height - UiScaler.dp(20)) : app.pickCellHeight
                            width: height * app.photoRatio
                            property string currentPath: modelData
                            property bool isSel: PhotoSlotModel.isSelected(currentPath)

                            Connections { target: PhotoSlotModel; function onSelectionChanged() { isSel = PhotoSlotModel.isSelected(currentPath); } }

                            // Ảnh được crop để vừa khung theo đúng tỉ lệ hole
                            Image {
                                anchors.fill: parent
                                source: "image://thumbnail/" + currentPath
                                fillMode: Image.PreserveAspectCrop
                                clip: true
                                asynchronous: true
                                sourceSize: Qt.size(width, height)
                            }

                            AppButton {
                                objectName: "imageDelegate"
                                anchors.fill: parent
                                basecolor: "transparent"
                                basecontains: "transparent"
                                bordercolor: "transparent"
                                shadow: "transparent"
                                onClicked: { if(!isSel) PhotoSlotModel.addPhoto(currentPath); }
                            }

                            // Màng đen mờ và dấu tick khi đã chọn
                            Rectangle {
                                anchors.fill: parent
                                color: "#88000000"; visible: isSel; border.color: "#B197FC"; border.width: UiScaler.dp(4)
                                Text { anchors.centerIn: parent; text: "✓"; color: "#B197FC"; font.pixelSize: UiScaler.sp(60); font.bold: true }
                            }

                            Text {
                                text: "STRESS_IMG_" + index
                                color: "transparent"
                                anchors.centerIn: parent
                                z: 99
                                Accessible.role: Accessible.StaticText
                                Accessible.name: "STRESS_IMG_" + index
                            }
                        }
                    }
                }
            }
        }
    }

    Text {
        id: selectText1
        anchors {
            top: imageSelectorBox.bottom
            right: imageSelectorBox.right
            rightMargin: UiScaler.dp(50)
            topMargin: UiScaler.dp(30)
        }
        font.family: FontConfig.robotoBold.name
        font.pixelSize: UiScaler.sp(32)
        text: "SELECTED"
        color: "purple"
        font.bold: true
        z: 1
    }

    Text {
        id: selectText2
        anchors {
            top: selectText1.bottom
            left: selectText1.left
            topMargin: UiScaler.dp(5)
        }
        font.family: FontConfig.robotoBold.name
        font.pixelSize: UiScaler.sp(60)
        // 4cut: đếm theo cặp (0/4 ... 4/4), 8cut: 0/8 ... 8/8, multicut: 0/4 ... 4/4
        text: PhotoSlotModel.selectedCount + " / " + PhotoSlotModel.pickCount
        color: "black"
        font.bold: true
        z: 1
    }

}
