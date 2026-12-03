import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import ".."

AppPage {
    id: root
    heading: "Settings"
    description: "Preferences are saved on this device."

    property bool use24HourClock: databaseManager.setting("clock24", "1") === "1"
    property string saveStatus: ""

    Connections {
        target: databaseManager
        function onSettingChanged(key, value) {
            if (key === "clock24") root.use24HourClock = value === "1"
        }
    }

    ColumnLayout {
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.margins: 20
        width: Math.min(root.width - 40, 320)
        height: parent.height - 40
        spacing: 12

        Label {
            Layout.fillWidth: true
            text: "Clock"
            color: "white"
            font.pixelSize: 20
        }
        Switch {
            id: clockSwitch
            Layout.fillWidth: true
            text: "24-hour time on Home"
            checked: root.use24HourClock
            contentItem: Text {
                text: clockSwitch.text
                color: "white"
                font: clockSwitch.font
                leftPadding: clockSwitch.indicator.width + clockSwitch.spacing
                verticalAlignment: Text.AlignVCenter
                elide: Text.ElideRight
            }
            onToggled: {
                root.saveStatus = ""
                if (!databaseManager.setSetting("clock24", checked ? "1" : "0")) {
                    root.saveStatus = "Could not save this preference."
                    root.use24HourClock = !checked
                } else {
                    root.saveStatus = "Saved on this device."
                }
            }
        }
        Label {
            Layout.fillWidth: true
            text: "The Home screen clock updates when you change this setting."
            color: "#aaaaaa"
            wrapMode: Text.WordWrap
        }
        Label {
            Layout.fillWidth: true
            text: root.saveStatus
            color: root.saveStatus.startsWith("Could not") ? "#ff7777" : "#aaaaaa"
            wrapMode: Text.WordWrap
        }
        Item { Layout.fillHeight: true }
    }
}
