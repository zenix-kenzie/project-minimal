import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Page {
    id: root
    title: "Contacts"
    property var contactList: []

    function refreshContacts() {
        contactList = databaseManager.contacts()
    }

    background: Rectangle { color: "#101010" }

    header: ToolBar {
        background: Rectangle { color: "#181818" }
        RowLayout {
            anchors.fill: parent
            ToolButton {
                text: "‹"
                font.pixelSize: 30
                onClicked: {
                    const stack = StackView.view
                    if (stack && stack.depth > 1) stack.pop()
                }
            }
            Label {
                text: "Contacts"
                color: "white"
                font.pixelSize: 20
                font.weight: Font.DemiBold
                Layout.fillWidth: true
            }
            Label {
                text: root.contactList.length.toString()
                color: "#aaaaaa"
                rightPadding: 16
            }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 20
        spacing: 14

        Label {
            text: "Your people, in one place."
            color: "#aaaaaa"
            font.pixelSize: 14
        }

        TextField {
            id: nameField
            Layout.fillWidth: true
            placeholderText: "Name (required)"
            color: "white"
            selectByMouse: true
        }
        TextField {
            id: phoneField
            Layout.fillWidth: true
            placeholderText: "Phone number (optional)"
            color: "white"
            inputMethodHints: Qt.ImhDialableCharactersOnly
        }
        TextField {
            id: emailField
            Layout.fillWidth: true
            placeholderText: "Email (optional)"
            color: "white"
            inputMethodHints: Qt.ImhEmailCharactersOnly
        }
        RowLayout {
            Layout.fillWidth: true
            Label {
                id: statusLabel
                Layout.fillWidth: true
                color: "#ff8a80"
                wrapMode: Text.Wrap
                text: ""
            }
            Button {
                text: "Add contact"
                enabled: nameField.text.trim().length > 0
                onClicked: {
                    if (databaseManager.addContact(nameField.text, phoneField.text, emailField.text)) {
                        nameField.clear()
                        phoneField.clear()
                        emailField.clear()
                        statusLabel.text = ""
                        root.refreshContacts()
                    } else {
                        statusLabel.text = databaseManager.lastError()
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: 12
            color: "#181818"
            border.color: "#292929"

            ScrollView {
                anchors.fill: parent
                clip: true
                Column {
                    width: parent.width
                    Repeater {
                        model: root.contactList
                        delegate: Rectangle {
                            required property var modelData
                            width: parent.width
                            height: 76
                            color: "transparent"
                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 16
                                anchors.rightMargin: 10
                                spacing: 12
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 3
                                    Label {
                                        text: modelData.displayName
                                        color: "white"
                                        font.pixelSize: 16
                                        elide: Text.ElideRight
                                        Layout.fillWidth: true
                                    }
                                    Label {
                                        text: [modelData.phoneNumber, modelData.email].filter(function(value) { return value.length > 0 }).join(" · ")
                                        color: "#aaaaaa"
                                        font.pixelSize: 13
                                        elide: Text.ElideRight
                                        Layout.fillWidth: true
                                    }
                                }
                                ToolButton {
                                    text: "Delete"
                                    onClicked: {
                                        if (databaseManager.deleteContact(modelData.id)) root.refreshContacts()
                                        else statusLabel.text = databaseManager.lastError()
                                    }
                                }
                            }
                            Rectangle {
                                anchors.left: parent.left
                                anchors.right: parent.right
                                anchors.bottom: parent.bottom
                                anchors.leftMargin: 16
                                height: 1
                                color: "#292929"
                            }
                        }
                    }
                    Label {
                        visible: root.contactList.length === 0
                        width: parent.width
                        padding: 24
                        text: "No contacts yet. Add one above to get started."
                        color: "#888888"
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.Wrap
                    }
                }
            }
        }
    }

    Connections {
        target: databaseManager
        function onContactsChanged() { root.refreshContacts() }
    }

    Component.onCompleted: refreshContacts()
}
