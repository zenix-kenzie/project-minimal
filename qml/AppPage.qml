import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Page {
    id: root

    property string heading: ""
    property string description: ""
    default property alias pageContent: contentHost.data

    background: Rectangle {
        color: "#101010"
    }

    function goBack() {
        var stack = StackView.view

        if (stack && stack.depth > 1) {
            stack.pop()
        }
    }

    header: ToolBar {
        background: Rectangle {
            color: "#101010"
        }

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 20
            anchors.rightMargin: 20

            ToolButton {
                text: "←"
                font.pixelSize: 26

                onClicked: root.goBack()
            }

            Text {
                text: root.heading
                color: "white"
                font.pixelSize: 19
                font.weight: Font.Light
                Layout.fillWidth: true
            }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 30
        spacing: 15

        Text {
            text: root.heading
            color: "white"
            font.pixelSize: 36
            font.weight: Font.Light
        }

        Text {
            text: root.description
            color: "#888888"
            font.pixelSize: 15
            wrapMode: Text.WordWrap
        }

        Item {
            id: contentHost
            Layout.fillWidth: true
            Layout.fillHeight: true
        }
    }
}
