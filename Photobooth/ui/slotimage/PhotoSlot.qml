import QtQuick
import QtQuick.Controls
import QtMultimedia
import ImageFilter 1.0

Item {
    id: root

    property string imageSource
    property bool photoVisible
    property int slotIndex
    property bool isClickable: true
    property bool playVideo: false
    signal removeClicked(int index)

    // Tự động map tên ảnh và tên video
    function getVideoUrl(imgUrl) {
        if (!imgUrl) return "";
        return imgUrl.replace(/\.(jpg|jpeg|png)$/i, "_video.mp4");
    }

    ImageFilter {
        id: slotFilter
        originalPath: photoVisible ? root.imageSource: ""
    }

    Rectangle {
        anchors.fill: parent
        color: photoVisible
               ? "transparent"
               : "#33FFFFFF"
    }

    Image {
        id: staticImage
        anchors.fill: parent

        source: (slotFilter.processedImageUrl !== "") ? slotFilter.processedImageUrl : ("image://thumbnail/" + root.imageSource)
        visible: photoVisible && !root.playVideo
        fillMode: Image.PreserveAspectCrop
        clip: true
        asynchronous: true
        sourceSize: Qt.size(width, height)
    }

    MediaPlayer {
        id: btsPlayer
        source: (root.playVideo && root.photoVisible) ? getVideoUrl(root.imageSource) : ""
        videoOutput: videoOut
        loops: MediaPlayer.Infinite

        onSourceChanged: {
            if (source !== "") {
                play();
            } else {
                stop();
            }
        }
    }

    VideoOutput {
        id: videoOut
        anchors.fill: parent
        visible: btsPlayer.source !== ""
        fillMode: VideoOutput.PreserveAspectCrop
        z: 2
    }

    MouseArea {
        anchors.fill: parent
        enabled: isClickable
        onClicked: {
            removeClicked(slotIndex)
        }
    }

    function clearLayers() { slotFilter.clearLayers() }
    function addLayer(hex, opac, mode) { slotFilter.addLayer(hex, opac, mode) }
    function applyFilter() { slotFilter.applyFilter() }
    function resetToOriginal() { slotFilter.resetToOriginal() }
}
