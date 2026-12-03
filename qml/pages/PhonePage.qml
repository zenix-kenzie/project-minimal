import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Page {
    id: root
    title: "Call History"
    background: Rectangle { color: "#101010" }

    function refreshHistory() {
        historyModel.clear()
        const entries = databaseManager.callHistory()
        for (let i = 0; i < entries.length; ++i)
            historyModel.append(entries[i])
    }

    Component.onCompleted: refreshHistory()

    Connections {
        target: databaseManager
        function onCallHistoryChanged() { root.refreshHistory() }
    }

    header: ToolBar {
        background: Rectangle { color: "#171717" }
        RowLayout {
            anchors.fill: parent
            ToolButton {
                text: "‹"
                font.pixelSize: 28
                onClicked: root.StackView.view.pop()
            }
            Label {
                text: "Call History"
                color: "white"
                font.pixelSize: 20
                font.weight: Font.Medium
                Layout.fillWidth: true
            }
        }
    }

    ListModel { id: historyModel }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 20
        spacing: 12

        Label {
            text: "Local test log. Adding an entry does not place a real call."
            color: "#aaaaaa"
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }

        TextField {
            id: callerName
            placeholderText: "Name (required)"
            color: "white"
            Layout.fillWidth: true
        }

        TextField {
            id: callerNumber
            placeholderText: "Phone number (optional)"
            color: "white"
            inputMethodHints: Qt.ImhDialableCharactersOnly
            Layout.fillWidth: true
        }

        ComboBox {
            id: callType
            model: ["Incoming", "Outgoing", "Missed"]
            Layout.fillWidth: true
        }

        Button {
            text: "Add test record"
            enabled: callerName.text.trim().length > 0
            Layout.fillWidth: true
            onClicked: {
                if (databaseManager.addCallHistoryEntry(callerName.text, callerNumber.text, callType.currentIndex)) {
                    callerName.clear()
                    callerNumber.clear()
                    callType.currentIndex = 1
                }
            }
        }

        Label {
            text: historyModel.count === 0 ? "No call records yet." : "Recent test records"
            color: "#aaaaaa"
            font.pixelSize: 14
            Layout.fillWidth: true
        }

        ListView {
            id: historyList
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 8
            model: historyModel
            delegate: Rectangle {
                required property int id
                required property string displayName
                required property string phoneNumber
                required property int callType
                required property string createdAt
                width: historyList.width
                height: 78
                radius: 8
                color: "#1b1b1b"
                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 12
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 4
                        Label { text: displayName; color: "white"; font.pixelSize: 16 }
                        Label {
                            text: ["Incoming", "Outgoing", "Missed"][callType] + (phoneNumber.length ? " · " + phoneNumber : "")
                            color: "#aaaaaa"
                            font.pixelSize: 12
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }
                        Label { text: createdAt; color: "#777777"; font.pixelSize: 10 }
                    }
                    ToolButton {
                        text: "×"
                        Accessible.name: "Delete test call record"
                        onClicked: databaseManager.deleteCallHistoryEntry(id)
                    }
                }
            }
        }
    }
}
