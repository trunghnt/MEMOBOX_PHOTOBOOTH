import QtQuick
import Countdown 1.0
import FrameSyncManager 1.0
import Photobooth

Rectangle {
    required property var app
    signal navigate(string target)

    anchors.fill: parent
    property var availableFrames: []
    property var dynamicSubjectSources: []
    property var dynamicSubjectNames: []

    Component.onCompleted: {
        var framesData = FrameSyncManager.getAvailableFrames(app.framecut);
        var tempSources = [];
        var tempNames = [];
        var uniqueTopics = [];
        var seenTopicIds = {};

        for (var i = 0; i < framesData.length; i++) {
            var tid = framesData[i].topicId;
            if (!seenTopicIds[tid]) {
                seenTopicIds[tid] = true;

                tempSources.push(framesData[i].avatar);
                tempNames.push(framesData[i].topic);
                uniqueTopics.push(framesData[i]);
            }
        }
        availableFrames = uniqueTopics;
        dynamicSubjectSources = tempSources;
        dynamicSubjectNames = tempNames;
    }
    Background { bsource: "../../assets/images/normal_background.png" }

    z: 0

    ScreenHeader {
        id: subjectHeader
        title: "Select topic"
        backObjectName: "subjectBackBtn"
        onBackClicked: navigate("layout")
        onFinishcount: navigate("start")
        z: 1
    }

    SubjectFrame {
        id: subjectContains
        objectName: "topicListContainer"
        framevisible: app.framecut
        heightContainer: parent.height * 0.65
        anchors.fill: parent
        bordercolor: "white"
        //Để test
        modelnumber: parent.availableFrames.length
        sourceSubject: parent.dynamicSubjectSources
        textbelowSubject: parent.dynamicSubjectNames
        onClicked: function(index) {
            app.selectedTopicId = parent.availableFrames[index].topicId;
            navigate("frame");
            Countdown.startcount(app.selectScreenSeconds);
        }
    }

    Text {
        text: "STRESS_TOPIC_1"
        color: "transparent"
        x: parent.width * 0.21
        y: parent.height * 0.50
        z: 99
    }
}
