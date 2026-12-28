import QtQuick
import QtQuick.Layouts
import PhotoSlotModel 1.0
import Countdown 1.0
import ImageProcessor 1.0
import Photobooth

Rectangle {
    id: finalRect
    required property var app
    required property FrameRenderer previewFrame
    signal navigate(string target)
    anchors.fill: parent
    property bool hasPreviewHost: true
    Component.onCompleted: {
        previewFrame.parent = finalPreviewContainer
        updatePreviewFooter()
    }
    // The preview frame is shared between screens: hide the footer again when leaving.
    Component.onDestruction: {
        previewFrame.showQr = false
        previewFrame.showDate = false
    }

    Background { bsource: "../../assets/images/normal_background.png" }

    property bool printDateChecked: false
    property bool saveQRChecked: true
    property bool isProcessing: false

    property string pendingPrintPath: ""
    property bool printStarted: false
    property bool printProgressFinished: false

    // CONFIRM pressed while the QR was still being fetched: render as soon as it is ready
    property bool renderPending: false

    function bgPath() { return app.selectedFrameData ? app.selectedFrameData.background : "" }
    function overlayPath() { return app.selectedFrameData ? app.selectedFrameData.overlay : "" }

    // Shows the QR / date in the left preview exactly where they will be printed.
    function updatePreviewFooter() {
        previewFrame.footer = ImageProcessor.footerLayout(PhotoSlotModel, bgPath())
        previewFrame.qrSource = postHandler.qrReady ? postHandler.qrImagePath : ""
        previewFrame.showQr = saveQRChecked && postHandler.qrReady
        previewFrame.showDate = printDateChecked
    }
    onSaveQRCheckedChanged: updatePreviewFooter()
    onPrintDateCheckedChanged: updatePreviewFooter()

    function startRender() {
        renderPending = false
        qrWaitTimer.stop()
        ImageProcessor.processAndUpload(PhotoSlotModel, app.framecut, bgPath(), overlayPath(),
                                        printDateChecked,
                                        (saveQRChecked && postHandler.qrReady) ? postHandler.qrImagePath : "")
    }

    // Safety net: print without the QR if the server does not answer in time
    Timer {
        id: qrWaitTimer
        interval: 20000
        onTriggered: if (finalRect.renderPending) finalRect.startRender()
    }

    // The session is uploaded when CONFIRM is pressed on filterUI; the QR code returned by the
    // server (postHandler.qrImagePath) is shown here as soon as it is ready.

    component CheckRow: RowLayout {
        id: checkRow
        property string label: ""
        property bool checked: false
        signal toggled()
        spacing: UiScaler.dp(15)

        Rectangle {
            width: UiScaler.dp(30)
            height: UiScaler.dp(30)
            border.color: "black"
            border.width: 2
            radius: UiScaler.dp(5)
            color: checkRow.checked ? "#D53F8C" : "transparent"

            Text {
                anchors.centerIn: parent
                text: "✓"
                color: "white"
                visible: checkRow.checked
                font.bold: true
            }

            MouseArea {
                anchors.fill: parent
                onClicked: checkRow.toggled()
            }
        }

        Text {
            text: checkRow.label
            font.pixelSize: UiScaler.sp(22)
            font.family: FontConfig.robotoBold.name
            color: "black"
        }
    }

    function tryStartPrint() {
        if (pendingPrintPath !== "" && !printStarted) {
            printStarted = true;
            printer.testPrint(pendingPrintPath);
        }

        if (!printStarted || !printProgressFinished)
            return;

        // Printing is done: go back to startUI. A running upload keeps going in the background.
        leaveFinal()
    }

    function leaveFinal() {
        postHandler.clearQr();
        app.resetVoucher();
        ImageProcessor.resetData();
        app.imagenumber = 0;
        app.basePrice = 0;
        app.quantity = 0;
        app.sessionVideos = [];
        isProcessing = false;
        PhotoSlotModel.clearAll();
        navigate("start");
    }

    ScreenHeader {
        id: finalHeader
        title: "Print your photos"
        // The session has already been uploaded from filterUI: going back would upload it twice.
        showBack: false
        onFinishcount: {
            if (!isProcessing)
                navigate("start");
        }
        z: 4
    }

    RowLayout {
        anchors {
            horizontalCenter: parent.horizontalCenter
            left: parent.left
            leftMargin: UiScaler.dp(192)
            right: parent.right
            rightMargin: UiScaler.dp(192)
            top: finalHeader.bottom
            topMargin: UiScaler.dp(20)
            bottom: parent.bottom
            bottomMargin: UiScaler.dp(20)
        }
        spacing: UiScaler.dp(50)

        Rectangle {
            id: finalPreviewContainer
            Layout.alignment: Qt.AlignHCenter | Qt.AlignVCenter
            Layout.fillHeight: true
            Layout.preferredWidth: height * 2/3
            color: "transparent"
        }

        ColumnLayout {
            Layout.fillHeight: true
            Layout.preferredWidth: UiScaler.dp(500)
            spacing: UiScaler.dp(20)

            Rectangle {
                id: qrBox
                Layout.fillWidth: true
                Layout.preferredHeight: UiScaler.dp(320)
                color: "#66FFFFFF"
                radius: UiScaler.dp(40)

                ColumnLayout {
                    anchors.centerIn: parent
                    spacing: UiScaler.dp(10)

                    Text {
                        text: "Scan QR to download your images"
                        font.family: FontConfig.robotoBold.name
                        font.pixelSize: UiScaler.sp(28)
                        font.bold: true
                        color: "black"
                        Layout.alignment: Qt.AlignHCenter
                    }

                    Item {
                        Layout.preferredWidth: UiScaler.dp(200)
                        Layout.preferredHeight: UiScaler.dp(200)
                        Layout.alignment: Qt.AlignHCenter

                        // QR code returned by POST /api/Session/files (saved to a file by PostResultHandler)
                        Image {
                            anchors.fill: parent
                            visible: saveQRChecked && postHandler.qrReady
                            source: visible ? postHandler.qrImagePath : ""
                            fillMode: Image.PreserveAspectFit
                            cache: false
                        }

                        Text {
                            anchors.fill: parent
                            visible: !(saveQRChecked && postHandler.qrReady)
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            wrapMode: Text.WordWrap
                            font.family: FontConfig.robotoBold.name
                            font.pixelSize: UiScaler.sp(20)
                            color: "black"
                            text: !saveQRChecked ? ""
                                  : (postHandler.uploading ? "Preparing your QR code..."
                                                           : "QR code is unavailable")
                        }
                    }
                }
            }

            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true

                Rectangle {
                    id: optionsBox
                    anchors.fill: parent
                    color: "#66FFFFFF"
                    radius: UiScaler.dp(40)
                    visible: !isProcessing

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: UiScaler.dp(30)
                        spacing: UiScaler.dp(15)

                        Text {
                            text: "Print Options"
                            font.pixelSize: UiScaler.sp(28)
                            font.bold: true
                            font.family: FontConfig.robotoBold.name
                            color: "black"
                            Layout.alignment: Qt.AlignHCenter
                        }

                        Item { height: UiScaler.dp(10) }

                        CheckRow {
                            label: "Save Photos (QR)"
                            checked: saveQRChecked
                            onToggled: saveQRChecked = !saveQRChecked
                        }

                        CheckRow {
                            label: "Print with Date"
                            checked: printDateChecked
                            onToggled: printDateChecked = !printDateChecked
                        }

                        AppButton {
                            objectName: "finalConfirmButton"
                            Layout.alignment: Qt.AlignHCenter
                            Layout.preferredWidth: UiScaler.dp(350)
                            Layout.preferredHeight: UiScaler.dp(60)
                            text: "CONFIRM"
                            textsize: UiScaler.sp(20)
                            basecolor: "transparent"
                            basecontains: "transparent"
                            bordercolor: "transparent"
                            shadow: "transparent"
                            sourceImage: "../../assets/images/shutterBtn.png"
                            imageHeight: height
                            imageWidth: width

                            onClicked: {
                                pendingPrintPath = "";
                                printStarted = false;
                                printProgressFinished = false;
                                isProcessing = true;
                                if (saveQRChecked && postHandler.uploading) {
                                    renderPending = true;
                                    qrWaitTimer.restart();
                                } else {
                                    startRender();
                                }
                                printUIComponent.startProcessing();
                            }

                            Text {
                                text: "STRESS_CONFIRM_FINAL"
                                color: "transparent"
                                anchors.centerIn: parent
                            }
                        }
                    }
                }

                PrintingProcessing {
                    id: printUIComponent
                    anchors.fill: parent
                    visible: isProcessing
                    processingDurationMs: 10000
                    photos: app.quantity
                    printerImageSource: "../../assets/images/printer.png"

                    onProcessingFinished: {
                        finalRect.printProgressFinished = true;
                        finalRect.tryStartPrint();
                    }
                }
            }
        }
    }

    Connections {
        target: ImageProcessor

        function onPrintProcessCompleted(finalSavedPath) {
            finalRect.pendingPrintPath = finalSavedPath;
            finalRect.tryStartPrint();
        }
    }

    Connections {
        target: postHandler

        function onUploadStateChanged() {
            finalRect.updatePreviewFooter();
            if (finalRect.renderPending && !postHandler.uploading)
                finalRect.startRender();
        }
    }
}
