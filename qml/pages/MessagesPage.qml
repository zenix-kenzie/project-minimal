import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import ".."

AppPage {
    id: root
    heading: "Messages"
    description: "Local demo only. No SMS is sent or received."

    property var messageRows: databaseManager.messages()
    property string formError: ""

    function refreshMessages() {
        messageRows = databaseManager.messages()
    }

    Connections {
        target: databaseManager
        function onMessagesChanged() { root.refreshMessages() }
    }

    ColumnLayout {
        anchors.left: parent.left
        anchors.top: parent.top
        width: Math.min(root.width - 40, 320)
        height: parent.height - 40
        anchors.margins: 20
        spacing: 12

        TextField {
            id: nameField
            Layout.fillWidth: true
            placeholderText: "Contact name (required)"
            color: "white"
            selectByMouse: true
        }
        TextField {
            id: phoneField
            Layout.fillWidth: true
            placeholderText: "Phone number (optional)"
            color: "white"
            selectByMouse: true
            inputMethodHints: Qt.ImhDialableCharactersOnly
        }
        ComboBox {
            id: directionBox
            Layout.fillWidth: true
            model: ["Received demo", "Sent demo"]
        }
        TextArea {
            id: bodyField
            Layout.fillWidth: true
            Layout.preferredHeight: 82
            placeholderText: "Message text (required)"
            color: "white"
            wrapMode: TextEdit.Wrap
            selectByMouse: true
            background: Rectangle { color: "#1b1b1b"; radius: 8; border.color: "#3a3a3a" }
        }
        Button {
            Layout.fillWidth: true
            text: "Save demo message"
            onClicked: {
                if (!databaseManager.addMessage(nameField.text, phoneField.text,
                                                bodyField.text, directionBox.currentIndex)) {
                    root.formError = "Enter a contact name and message text."
                    return
                }
                root.formError = ""
                bodyField.clear()
            }
        }
        Label {
            Layout.fillWidth: true
            visible: root.formError.length > 0
            text: root.formError
            color: "#ff7777"
            wrapMode: Text.WordWrap
        }
        Label {
            Layout.fillWidth: true
            text: root.messageRows.length === 0 ? "No demo messages yet." : "Saved demo messages"
            color: "#aaaaaa"
            font.pixelSize: 14
        }
        ScrollView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            Column {
                width: parent.width
                spacing: 8
                Repeater {
                    model: root.messageRows
                    delegate: Rectangle {
                        required property var modelData
                        width: parent.width
                        implicitHeight: messageContent.implicitHeight + 20
                        color: "#181818"
                        radius: 8
                        ColumnLayout {
                            id: messageContent
        anchors.left: parent.left
        anchors.top: parent.top
        width: Math.min(root.width - 40, 320)
        height: parent.height - 40
                            anchors.margins: 10
                            spacing: 5
                            RowLayout {
                                Layout.fillWidth: true
                                Label {
                                    Layout.fillWidth: true
                                    text: (modelData.direction === 0 ? "From " : "To ")
                                          + modelData.displayName
                                          + (modelData.phoneNumber.length > 0 ? " · " + modelData.phoneNumber : "")
                                    color: "white"
                                    elide: Text.ElideRight
                                }
                                                                Button {
                                    text: "Delete"
                                    Layout.preferredWidth: 64
                                    Layout.preferredHeight: 30
                                    Accessible.name: "Delete demo message"
                                    contentItem: Text {
                                        text: "Delete"
                                        color: "white"
                                        font.pixelSize: 11
                                        horizontalAlignment: Text.AlignHCenter
                                        verticalAlignment: Text.AlignVCenter
                                    }
                                    background: Rectangle { color: "#333333"; radius: 6 }
                                    onClicked: databaseManager.deleteMessage(modelData.id)
                                }
                            }
                            Label {
                                Layout.fillWidth: true
                                text: modelData.body
                                color: "#dddddd"
                                wrapMode: Text.WordWrap
                            }
                            Label {
                                Layout.fillWidth: true
                                text: modelData.createdAt
                                color: "#777777"
                                font.pixelSize: 10
                            }
                        }
                    }
                }
            }
        }
    }
}
