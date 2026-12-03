import QtQuick
import QtQuick.Controls

ApplicationWindow {
    id: window

    visible: true
    width: 400
    height: 800
    title: "Project Minimal"
    color: "#101010"

    StackView {
        id: navigationStack

        anchors.fill: parent

        initialItem: HomePage {
            onNavigate: function(pageUrl) {
                navigationStack.push(
                    Qt.resolvedUrl(pageUrl)
                )
            }
        }
    }
}
