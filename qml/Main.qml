import QtQuick
import QtQuick.Controls

Window {
    width: 640
    height: 480
    visible: true
    title: qsTr("Real-Time Object Detection")

    Component.onCompleted: {
        console.log("Application directory:", Qt.application.arguments[0])
        console.log("Loading model...")

        // Try different possible paths
        var modelPaths = [
            "models/yolov8n.onnx",
            "./models/yolov8n.onnx",
            Qt.resolvedUrl("models/yolov8n.onnx"),
            "yolov8n.onnx"
        ]

        var modelLoaded = false
        for (var i = 0; i < modelPaths.length; i++) {
            console.log("Trying path:", modelPaths[i])
            if (backend.loadModel(modelPaths[i])) {
                console.log("✓ Model loaded successfully from:", modelPaths[i])
                modelLoaded = true
                backend.confidenceThreshold = 0.7
                break
            }
        }

        if (!modelLoaded) {
            console.error("✗ Failed to load model from any path!")
            statusText.text = "ERROR: Model file not found!"
            statusText.color = "red"
            return
        }

        backend.loadClassNames("models/coco.names")

        // Connect video sink to backend
        console.log("Connecting video sink...")
        backend.videoCaptureManager.videoSink = videoView.videoSink

        // Start detection after a short delay to ensure camera is ready
        startTimer.start()
    }

    Timer {
        id: startTimer
        interval: 500
        repeat: false
        onTriggered: {
            console.log("Starting detection...")
            backend.cameraActive = true
        }
    }

    VideoView {
        id: videoView
        anchors.fill: parent
        anchors.bottom: controlPanel.top
    }

    // Container for bounding boxes
    Item {
        id: boxContainer
        anchors.fill: videoView
        z: 10  // Ensure boxes are above video
    }

    // Control panel at bottom
    ControlPanel {
        id: controlPanel
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: 120
        z: 20  // Above everything
    }

    // Status text
    // Text {
    //     anchors.top: parent.top
    //     anchors.right: parent.right
    //     anchors.margins: 10
    //     color: "lime"
    //     font.pixelSize: 12
    //     text: "Model: " + (backend.modelLoaded ? "Loaded" : "Not Loaded") +
    //           " | Detection: " + (backend.cameraActive ? "Active" : "Inactive")
    //     z: 20
    // }

    // Handle detections from backend
    Connections {
        target: backend

        function onDetectionsReady(detections, imageWidth, imageHeight) {
                    // Clear old boxes
                    for (var i = boxContainer.children.length - 1; i >= 0; i--) {
                        boxContainer.children[i].destroy()
                    }

                    console.log("Received", detections.length, "detections")

                    // Get video display size
                    var displayWidth = videoView.width
                    var displayHeight = videoView.height

                    // Create new boxes for each detection
                    for (var j = 0; j < detections.length; j++) {
                        var det = detections[j]

                        // Scale coordinates from image size to display size
                        var scaleX = displayWidth / imageWidth
                        var scaleY = displayHeight / imageHeight

                        var component = Qt.createComponent("BoundingBox.qml")
                        if (component.status === Component.Ready) {
                            var box = component.createObject(boxContainer, {
                                x: det.x * scaleX,
                                y: det.y * scaleY,
                                width: det.width * scaleX,
                                height: det.height * scaleY,
                                label: det.label,
                                confidence: det.confidence
                            })

                            if (box === null) {
                                console.error("Failed to create bounding box")
                            }
                        } else if (component.status === Component.Error) {
                            console.error("Error loading component:", component.errorString())
                        }
                    }
                }
    }
}
