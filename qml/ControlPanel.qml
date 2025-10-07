import QtQuick
import QtQuick.Controls

Rectangle {
    id: controlPanel
    color: "#222"
    radius: 8

    Row {
        anchors.centerIn: parent
        spacing: 20

        // Camera toggle
        Button {
            id: cameraToggle
            text: backend.cameraActive ? "Stop Detection" : "Start Detection"
            checkable: true
            checked: backend.cameraActive
            onClicked: {
                backend.cameraActive = !backend.cameraActive
            }
        }

        // Model selector
        ComboBox {
            id: modelSelector
            model: ["YOLOv8", "YOLOv5", "YOLOv4"]
            currentIndex: 0
            onCurrentIndexChanged: {
                backend.selectedModel = currentText
                console.log("Selected model:", currentText)
            }
        }

        // Confidence slider
        Column {
            spacing: 4
            Text {
                text: "Confidence: " + confidenceSlider.value.toFixed(2)
                color: "white"
            }
            Slider {
                id: confidenceSlider
                from: 0.1
                to: 1.0
                value: backend.confidenceThreshold
                stepSize: 0.05
                width: 150
                onValueChanged: {
                    backend.confidenceThreshold = value
                }
            }
        }

        // NMS threshold slider
        Column {
            spacing: 4
            Text {
                text: "NMS: " + nmsSlider.value.toFixed(2)
                color: "white"
            }
            Slider {
                id: nmsSlider
                from: 0.1
                to: 1.0
                value: backend.nmsThreshold
                stepSize: 0.05
                width: 150
                onValueChanged: {
                    backend.nmsThreshold = value
                }
            }
        }
    }
}
