import QtQuick
import Countdown 1.0
import FrameSyncManager 1.0
import Photobooth

Rectangle {
    required property var app
    signal navigate(string target)

    anchors.fill: parent

    property var availableFrames: []
    property var dynamicFrameSources: []
    property var dynamicFrameNames: []

    Component.onCompleted: {
        var allFramesData = FrameSyncManager.getAvailableFrames(app.framecut);
        var filteredFrames = [];
        var tempSources = [];
        var tempNames = [];

        for (var i = 0; i < allFramesData.length; i++) {
            if (allFramesData[i].topicId === app.selectedTopicId) {
                filteredFrames.push(allFramesData[i]);
                tempSources.push(allFramesData[i].subject);
                tempNames.push(allFramesData[i].frame);
            }
        }
        availableFrames = filteredFrames;
        dynamicFrameSources = tempSources;
        dynamicFrameNames = tempNames;
    }

    Background { bsource: "../../assets/images/normal_background.png" }

    z: 0

    ScreenHeader {
        id: frameHeader
        title: "Select your favorite frame"
        backObjectName: "frameBackBtn"
        onBackClicked: navigate("subject")
        onFinishcount: navigate("start")
        z: 1
    }

    SubjectFrame {
        id: frameContains
        objectName: "frameListContainer"
        framevisible: app.framecut
        heightContainer: parent.height * 0.65
        anchors.fill: parent
        bordercolor: "transparent"
        modelnumber: parent.availableFrames.length
        sourceSubject: parent.dynamicFrameSources
        textbelowSubject: parent.dynamicFrameNames
        onClicked: function(index) {
            app.selectedFrameData = parent.availableFrames[index];
            navigate("payment");
            Countdown.startcount(app.paymentWaitSeconds);
        }
    }

    Text {
        text: "STRESS_FRAME_1"
        color: "transparent"
        // Điều chỉnh tọa độ x, y này sao cho nằm đúng giữa Frame đầu tiên
        x: parent.width * 0.21
        y: parent.height * 0.50
        z: 99
    }
}
