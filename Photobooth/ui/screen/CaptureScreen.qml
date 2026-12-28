import QtQuick
import Countdown 1.0
import Photobooth

Rectangle {
    required property var app
    signal navigate(string target)

    anchors.fill: parent
    Rectangle {
        id: captureUI_background
        anchors.fill: parent
        color: "black"
        z: 0
    }

    Rectangle {
        id: processingOverlay
        anchors.fill: capturePreview
        color: "#B3000000"
        visible: camLocal.isProcessing
        z: 99

        property int dotCount: 1

        Timer {
            id: dotTimer
            interval: 500
            running: processingOverlay.visible
            repeat: true
            onTriggered: {
                processingOverlay.dotCount = (processingOverlay.dotCount % 3) + 1;
            }
        }

        Text {
            anchors.centerIn: parent
            color: "white"
            font.pixelSize: UiScaler.sp(36)
            font.family: FontConfig.robotoBold.name
            font.bold: true
            text: "Preparing for next shot" + (processingOverlay.dotCount === 1 ? "." : (processingOverlay.dotCount === 2 ? ".." : "..."))
        }
    }

    ListModel { id: leftPhotosModel }
    ListModel { id: rightPhotosModel }

    Component {
        id: thumbnailDelegate
        Item {
            // Kích thước lấy theo ThumbnailConfig (đã tính theo tỉ lệ của frame)
            width: ThumbnailConfig.baseW
            height: ThumbnailConfig.baseH

            // Wrapper chứa cả Image và Video để áp dụng chung Animation pop-up
            Item {
                id: contentWrapper
                anchors.fill: parent
                scale: 0.1
                opacity: 0.0

                Component.onCompleted: bubbleAnim.start()

                ParallelAnimation {
                    id: bubbleAnim
                    NumberAnimation {
                        target: contentWrapper
                        property: "scale"
                        from: 0.1; to: 1.0; duration: 500
                        easing.type: Easing.OutBack
                        easing.overshoot: 2.0
                    }
                    NumberAnimation {
                        target: contentWrapper
                        property: "opacity"
                        from: 0.0; to: 1.0; duration: 300
                    }
                }

                // Lớp 1: Ảnh tĩnh hiển thị ngay lập tức (Fallback)
                Image {
                    id: thumbImg
                    anchors.fill: parent
                    source: model.photoUrl ? "image://thumbnail/" + model.photoUrl : ""
                    fillMode: Image.PreserveAspectCrop
                    clip: true
                    sourceSize: Qt.size(width, height)
                    asynchronous: true
                    cache: false
                    visible: true
                }
            }
        }
    }

    Component.onCompleted: {
        leftPhotosModel.clear()
        rightPhotosModel.clear()
        app.imagenumber = 0
        videoProcessor.startRecording(camLocal)
        // Chiều cao thumbnail giữ nguyên dp(101), chiều rộng tính theo tỉ lệ của frame
        ThumbnailConfig.calculateThumbnailConfig(app.requiredShots,
                                                 UiScaler.dp(101) * app.photoRatio,
                                                 UiScaler.dp(101),
                                                 app.height - UiScaler.dp(179)
                                                 )
        Countdown.startcount(app.autoCaptureCountdown)
    }

    Connections {
        target: camLocal

        function onReadyForNextShot() {
            if (app.imagenumber < app.requiredShots) {
                videoProcessor.startRecording(camLocal)
                Countdown.startcount(app.autoCaptureCountdown)
            } else {
                navigate("pickImage")
                Countdown.startcount(app.selectScreenSeconds)
            }
        }

        function onLastPhotoPathChanged() {
            var newPhotoUrl = camLocal.lastPhotoPath;
            if (newPhotoUrl !== "") {
                let temp = app.sessionPhotos.slice()
                temp.push(newPhotoUrl)

                if (leftPhotosModel.count < (app.requiredShots / 2)) {
                    leftPhotosModel.append({ "photoUrl": newPhotoUrl, "videoUrl": "" })
                } else {
                    rightPhotosModel.append({ "photoUrl": newPhotoUrl, "videoUrl": "" })
                }

                // Kết thúc luồng quay video ngắn với từng ảnh vừa chụp
                videoProcessor.stopRecording(newPhotoUrl)

                app.sessionPhotos = temp
            }
        }
    }

    Connections {
        target: videoProcessor
        function onVideoSaved(videoPath) {
            var formattedUrl = videoPath;
            if (formattedUrl && !formattedUrl.startsWith("file://")) {
                formattedUrl = "file:///" + formattedUrl.replace(/\\/g, "/");
            }

            let tempV = app.sessionVideos.slice()
            tempV.push(formattedUrl)
            app.sessionVideos = tempV

            let totalSaved = tempV.length
            let half = app.requiredShots / 2

            if (totalSaved <= half) {
                let targetIdx = totalSaved - 1;
                if (targetIdx >= 0 && targetIdx < leftPhotosModel.count) {
                    leftPhotosModel.setProperty(targetIdx, "videoUrl", formattedUrl)
                }
            } else {
                let targetIdx = totalSaved - half - 1;
                if (targetIdx >= 0 && targetIdx < rightPhotosModel.count) {
                    rightPhotosModel.setProperty(targetIdx, "videoUrl", formattedUrl)
                }
            }
        }
    }

    Image {
        id: capturePreview
        // Chiều cao giữ nguyên như cũ, chiều rộng theo tỉ lệ hole của từng loại frame
        height: app.captureHeight
        width: height * app.photoRatio
        anchors.centerIn: parent
        anchors.verticalCenterOffset: -UiScaler.dp(20)
        // Khi dùng camLocal thì link là image://liveLocal/view?
        // Khi cùng camLocal (Canon) thì link là image://live/view?
        source: "image://liveLocal/view?" + camLocal.liveViewImage
        fillMode: Image.PreserveAspectCrop
        sourceSize: Qt.size(width, height)
        cache: false
        visible: true
        clip: true

        Rectangle {
            id: shutterFlash
            anchors.fill: parent
            color: "#FFFFFF"
            opacity: 0.0
            z: 97


            Behavior on opacity {
                NumberAnimation {
                    duration: 250
                    easing.type: Easing.OutCubic
                }
            }
        }
        Timer {
            id: flashTimer
            interval: 50
            repeat: false
            onTriggered: shutterFlash.opacity = 0.0
        }
    }

    Text {
        id: countImageText
        anchors {
            top: capturePreview.top
            left: parent.left
            leftMargin: UiScaler.dp(60)
        }
        font {
            pixelSize: UiScaler.sp(16)
            family: FontConfig.robotoBold.name
            bold: false
        }
        text: "Shutter count:"
        color: "white"
    }

    Text {
        id: countImage
        anchors {
            left: countImageText.left
            top: countImageText.bottom
            bottomMargin: UiScaler.dp(15)
        }
        font {
            pixelSize: UiScaler.dp(56)
            family: FontConfig.robotoBold.name
            bold: true
        }
        text: app.imagenumber
        color: "#FFFFFF"
        style: Text.Outline
        styleColor: "#7E57C2"
    }

    Text {
        id: baseCountImage
        anchors {
            left: countImage.right
            bottom: countImage.bottom
        }
        font {
            pixelSize: UiScaler.sp(25)
            family: FontConfig.robotoBold.name
            bold: false
        }
        text: " / " + app.requiredShots
        color: "#FFFFFF"
        style: Text.Outline
        styleColor: "#7E57C2"
    }

    Column {
        id: leftThumbnails
        width: ThumbnailConfig.baseW
        spacing: UiScaler.dp(5)
        anchors {
            left: parent.left
            leftMargin: UiScaler.dp(60)
            top: countImage.bottom
            topMargin: UiScaler.dp(10)
        }
        Repeater {
            model: leftPhotosModel
            delegate: thumbnailDelegate // Dùng chung Delegate
        }
    }


    Column {
        id: rightThumbnails
        width: ThumbnailConfig.baseW
        spacing: UiScaler.dp(5)
        anchors {
            right: parent.right
            rightMargin: UiScaler.dp(60)
            top: countImageText.top
        }
        Repeater {
            model: rightPhotosModel
            delegate: thumbnailDelegate
        }
    }

    ScreenHeader {
        id: captureHeader
        showBack: false
        showTitle: false
        clockEnabled: app.stackView.currentItem === parent
        z: 1
    }

    Connections {
        target: Countdown
        function onCountdown_finished() {
            shutterFlash.opacity = 1.0
            flashTimer.start()

            if(app.imagenumber < app.requiredShots) {
                app.imagenumber++
                camLocal.takePhoto()
            }
        }
    }

    Connections {
        target: app
        function onSessionPhotosChanged() {
            if (app.sessionPhotos.length >= app.requiredShots) {
                navigate("pickImage")
                Countdown.startcount(app.selectPhotoSeconds)
            }
        }
    }
}
