import QtQuick
import PhotoSlotModel 1.0

Item {
    id: root
    property var slotModel
    property string overlaySource
    property string framecutStyle
    property string backgroundSource
    property int rowperColumn
    property bool slotsClickable: true
    property bool playVideos: false

    // Hệ số quy đổi từ tọa độ ảnh frame (1200 x 1800) sang kích thước đang hiển thị
    property real scaleFactor: height / PhotoSlotModel.frameHeight

    // Optional print footer (QR left, date right) - layout comes from ImageProcessor.footerLayout().
    property var footer: ({ valid: false })
    property bool showQr: false
    property bool showDate: false
    property url qrSource

    Image {
        id: frameBackground
        anchors.fill: parent
        source: backgroundSource
        z: 0
    }

    Image {
        id: frameOverlay
        anchors.fill: parent
        source: overlaySource
        z: 2
    }

    Image {
        id: footerQr
        visible: root.showQr && root.footer.valid === true && root.qrSource.toString() !== ""
        source: root.qrSource
        cache: false
        smooth: true
        x: (root.footer.qrX || 0) * root.scaleFactor
        y: (root.footer.qrY || 0) * root.scaleFactor
        width: (root.footer.qrSize || 0) * root.scaleFactor
        height: width
        z: 3
    }

    Text {
        id: footerDate
        visible: root.showDate && root.footer.valid === true
        text: root.footer.dateText || ""
        color: root.footer.color || "black"
        font.family: root.footer.fontFamily || "Roboto"
        font.bold: true
        font.pixelSize: Math.max(1, (root.footer.fontPx || 60) * root.scaleFactor)
        font.letterSpacing: (root.footer.letterSpacing || 0) * root.scaleFactor
        horizontalAlignment: Text.AlignRight
        verticalAlignment: Text.AlignVCenter
        x: (root.footer.dateRight || 0) * root.scaleFactor - width
        y: (root.footer.dateCenterY || 0) * root.scaleFactor - height / 2
        z: 3
    }

    Repeater {
        id: slotRepeater
        model: slotModel

        delegate: PhotoSlot {
            // slotX, slotY, slotWidth, slotHeight là các role của photoslotmodel
            x: slotX * root.scaleFactor
            y: slotY * root.scaleFactor
            width: slotWidth * root.scaleFactor
            height: slotHeight * root.scaleFactor
            imageSource: imagePath
            photoVisible: visibleRole
            slotIndex: index
            isClickable: root.slotsClickable
            playVideo: root.playVideos
            z: 1

            onRemoveClicked: {
                PhotoSlotModel.removePhoto(index)
            }
        }
    }

    function clearFilterLayers() {
        for (let i = 0; i < slotRepeater.count; i++) {
            let item = slotRepeater.itemAt(i)
            if(item) item.clearLayers()
        }
    }
    function addFilterLayer(hex, opac, mode) {
        for (let i = 0; i < slotRepeater.count; i++) {
            let item = slotRepeater.itemAt(i)
            if(item) item.addLayer(hex, opac, mode)
        }
    }
    function applyFilters() {
        for (let i = 0; i < slotRepeater.count; i++) {
            let item = slotRepeater.itemAt(i)
            if(item) item.applyFilter()
        }
    }
    function resetFilters() {
        for (let i = 0; i < slotRepeater.count; i++) {
            let item = slotRepeater.itemAt(i)
            if(item) item.resetToOriginal()
        }
    }
}
