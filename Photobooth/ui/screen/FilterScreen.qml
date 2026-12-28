import QtQuick
import QtQuick.Layouts
import Countdown 1.0
import ImageProcessor 1.0
import PhotoSlotModel 1.0
import Photobooth

Rectangle {
    id: filterRect
    required property var app
    required property FrameRenderer previewFrame
    signal navigate(string target)

    property bool hasPreviewHost: true
    Component.onCompleted: previewFrame.parent = finalPreviewContainer

    // CONFIRM starts the upload of the whole session; it must happen only once.
    property bool submitted: false

    // Sends the session to the server: invoice, shots, final image and video.
    // The QR code that comes back is shown on finalUI (postHandler.qrImagePath).
    function submitSession() {
        // The session must be queued first: the results below are matched to it.
        postHandler.startSession(app.sessionPhotos);

        // Gửi tổng tiền TRƯỚC giảm: server tự áp voucher theo voucherCode.
        var totalPrice = app.basePrice * app.quantity;
        invoiceClient.submitInvoice(totalPrice, app.appliedVoucherCode,
                                    app.paymentQuickPayment, app.quantity);

        var finalVideoPath = backendFolderPath + "/session_video_" + new Date().getTime() + ".mp4";
        videoProcessor.mergeVideos(app.sessionVideos, finalVideoPath);

        ImageProcessor.renderForUpload(PhotoSlotModel,
                                       app.selectedFrameData ? app.selectedFrameData.background : "",
                                       app.selectedFrameData ? app.selectedFrameData.overlay : "");
    }

    Background { bsource: "../../assets/images/normal_background.png" }

    QtObject {
        id: filterProxy
        function clearLayers() {
            previewFrame.clearFilterLayers();
            ImageProcessor.clearLayers();
        }
        function addLayer(hex, opac, mode) {
            previewFrame.addFilterLayer(hex, opac, mode);
            ImageProcessor.addLayer(hex, opac, mode);
        }
        function applyFilter() {
            previewFrame.applyFilters();
        }
        function resetToOriginal() {
            previewFrame.resetFilters();
            ImageProcessor.clearLayers();
        }
    }

    ScreenHeader {
        id: filterHeader
        title: "Select your filter"
        backObjectName: "filterBackButton"
        onBackClicked: {
            navigate("pickImage")
            Countdown.startcount(app.selectPhotoSeconds)
        }
        onFinishcount: navigate("start")
        z: 4
    }

    RowLayout {
        anchors {
            horizontalCenter: parent.horizontalCenter
            top: filterHeader.bottom
            topMargin: UiScaler.dp(30)
            bottom: parent.bottom
            bottomMargin: UiScaler.dp(30)
        }
        spacing: UiScaler.dp(150)

        // Khu vực Filter
        FilterGrid {
            id: filterGrid
            Layout.alignment: Qt.AlignTop
            Layout.fillHeight: true
            Layout.preferredWidth: UiScaler.dp(585)
            backendFilterObj: filterProxy // Trỏ vào proxy để truyền lệnh xuống
            Component.onCompleted: selectedIndex = app.selectedFilterIndex
            onSelectedIndexChanged: app.selectedFilterIndex = selectedIndex
        }

        // Màn hình Preview
        Rectangle {
            Layout.alignment: Qt.AlignTop
            Layout.fillHeight: true
            Layout.preferredWidth: UiScaler.dp(585)
            color: "#66FFFFFF"
            border.color: "white"
            border.width: UiScaler.dp(2)
            radius: UiScaler.dp(25)

            ColumnLayout {
                anchors.fill: parent
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: UiScaler.dp(10)
                anchors.verticalCenter: parent.verticalCenter
                anchors.margins: UiScaler.dp(20)

                Rectangle {
                    id: finalPreviewContainer
                    Layout.alignment: Qt.AlignHCenter | Qt.AlignVCenter
                    Layout.preferredWidth: UiScaler.dp(480)
                    Layout.preferredHeight: UiScaler.dp(720)
                    color: "transparent"

                    // Fake preview frame

                }

                AppButton {
                    id: confirm_filterImage
                    objectName: "confirmFilterButton"
                    Layout.alignment: Qt.AlignHCenter
                    textsize: UiScaler.sp(28)
                    Layout.preferredWidth: finalPreviewContainer.width
                    Layout.preferredHeight: Layout.preferredWidth * 57 / 300
                    text: "CONFIRM"
                    visible: true
                    basecolor: "transparent"
                    basecontains: "transparent"
                    bordercolor: "transparent"
                    shadow: "transparent"
                    sourceImage: "../../assets/images/shutterBtn.png"
                    imageHeight: height
                    imageWidth: width
                    onClicked: {
                        if (filterRect.submitted)
                            return;
                        filterRect.submitted = true;
                        filterRect.submitSession();
                        navigate("final");
                        Countdown.startcount(app.previewSeconds);
                    }

                    Text {
                        text: "STRESS_CONFIRM_FILTER"
                        color: "transparent"
                        anchors.centerIn: parent
                    }
                }
            }

        }
    }

}
