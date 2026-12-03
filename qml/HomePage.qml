import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Page {
    id: root

    signal navigate(string pageUrl)

    property string clockText: ""

    function updateClock() {
        var use24Hour = databaseManager.setting("clock24", "1") === "1"
        clockText = Qt.formatTime(new Date(), use24Hour ? "HH:mm" : "h:mm AP")
    }

    Component.onCompleted: updateClock()

    Connections {
        target: databaseManager
        function onSettingChanged(key, value) {
            if (key === "clock24") root.updateClock()
        }
    }

    Timer {
        interval: 30000
        repeat: true
        running: true
        onTriggered: root.updateClock()
    }

    background: Rectangle {
        color: "#101010"
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 30
        spacing: 12

        RowLayout {
            Layout.fillWidth: true

            Text {
                text: root.clockText
                color: "#aaaaaa"
                font.pixelSize: 14
            }

            Item {
                Layout.fillWidth: true
            }

            Text {
                text: "PROJECT MINIMAL"
                color: "#888888"
                font.pixelSize: 11
            }
        }

        Item {
            Layout.preferredHeight: 70
        }

        Text {
            text: Qt.formatDate(new Date(), "dddd")
            color: "white"
            font.pixelSize: 38
            font.weight: Font.Light
        }

        Text {
            text: Qt.formatDate(new Date(), "MMMM dd")
            color: "white"
            font.pixelSize: 38
            font.weight: Font.Light
        }

        Text {
            text: "A little less, a little better."
            color: "#888888"
            font.pixelSize: 15
        }

        Item {
            Layout.preferredHeight: 35
        }

        Repeater {
            model: [
                { name: "Phone", page: "pages/PhonePage.qml" },
                { name: "Messages", page: "pages/MessagesPage.qml" },
                { name: "Contacts", page: "pages/ContactsPage.qml" },
                { name: "Maps", page: "pages/MapsPage.qml" },
                { name: "Music", page: "pages/MusicPage.qml" },
                { name: "Settings", page: "pages/SettingsPage.qml" }
            ]

            delegate: ItemDelegate {
                Layout.fillWidth: true
                Layout.preferredHeight: 65

                onClicked: {
                    root.navigate(modelData.page)
                }

                contentItem: RowLayout {
                    Text {
                        text: modelData.name
                        color: "white"
                        font.pixelSize: 23
                        font.weight: Font.Light
                    }

                    Item {
                        Layout.fillWidth: true
                    }

                    Text {
                        text: "→"
                        color: "#777777"
                        font.pixelSize: 20
                    }
                }

                background: Rectangle {
                    color: parent.hovered
                        ? "#252525"
                        : "transparent"
                }
            }
        }

        Item {
            Layout.fillHeight: true
        }

        Text {
            text: "MADE FOR MINDFUL LIVING"
            color: "#555555"
            font.pixelSize: 10
            Layout.alignment: Qt.AlignHCenter
        }
    }
}
