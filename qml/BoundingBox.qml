import QtQuick

Item {
    id: root
    property alias rect: boxRect
    property string label: ""
    property color boxColor: "lime"
    property real confidence: 1.0   // confidence score (0-1)

    // Draw rectangle
    Rectangle {
        id: boxRect
        anchors.fill: parent
        border.color: root.boxColor
        border.width: 2
        color: "transparent"
        radius: 2
    }

    // Draw label + confidence
    Text {
        id: labelText
        text: root.label !== "" ? root.label + " " + Math.round(root.confidence*100) + "%" : ""
        color: "white"
        font.pixelSize: 14
        font.bold: true
        anchors.left: parent.left
        anchors.bottom: parent.top
        anchors.margins: 2
    }
}
