import QtQuick
import FrameSyncManager 1.0
import GetSettingManager 1.0
import Photobooth

Rectangle {
    required property var app
    signal navigate(string target)

    anchors.fill: parent
    color: "transparent"

    Rectangle {
        id: waitingBackground
        color: "#2E3348"
        anchors.fill: parent
        z:0
    }

    Component.onCompleted: {
        camLocal.startCamera()
        GetSettingManager.fetchSettings();
        FrameSyncManager.syncAllFrames();
        Network.checkInternetStatus();
        listStatus.setProperty(0, "status", Network.status)
        if (printer.isConnected) {
            listStatus.setProperty(3, "status", 1)
        } else {
            listStatus.setProperty(3, "status", 2)
        }
        listStatus.setProperty(2, "status", GetSettingManager.settingApiStatus)
    }

    ListModel {
        id: listStatus
        ListElement {title: "Connecting Network"; status: 0}
        ListElement {title: "Connecting Camera"; status: 0}
        ListElement {title: "Connecting API"; status: 0}
        ListElement {title: "Connecting Printer"; status: 0}
    }

    WaitingConnect {
        id: waitingconnectlist

        anchors.centerIn: parent
        width: UiScaler.dp(parent.width * 0.6)
        height: UiScaler.dp(parent.height * 0.5)

        model: listStatus

        Connections {
            target: waitingconnectlist

            function onAllConnected() {
                navigate("start")
            }
        }
    }

    Connections {
        target: camLocal
        function onConnectionStatusChanged() {
            listStatus.setProperty(1, "status", camLocal.connectionStatus)
        }
    }

    Connections {
        target: Network
        function onStatusChanged() {
            listStatus.setProperty(0, "status", Network.status)
        }
    }

    Connections {
        target: printer
        function onPrinterStatusChanged() {
            if (printer.isConnected) {
                listStatus.setProperty(3, "status", 1)
            } else {
                listStatus.setProperty(3, "status", 2)
            }
        }
    }

    Connections {
        target: GetSettingManager
        function onSettingApiStatusChanged() {
            listStatus.setProperty(2, "status", GetSettingManager.settingApiStatus)
        }
    }


    AppButton {
        id: waitingUI_nextBtn
        objectName: "waitingNextBtn"
        basecolor: "transparent"
        baseborderwidth: 0
        basecontains: "transparent"
        shadow: "transparent"
        anchors.fill: parent
        onClicked: {
            navigate("start")
        }
        z: 1
    }
}
