import QtQuick
import QtMultimedia

Rectangle {
    id: liveVideo

    // Expose videoSink so backend can access it
    property alias videoSink: videoOutput.videoSink

    CaptureSession {
        camera: Camera {
            id: camera
            active: true
            focusMode: Camera.FocusModeAutoNear
            customFocusPoint: Qt.point(0.2, 0.2)
        }
        videoOutput: videoOutput
    }

    VideoOutput {
        id: videoOutput
        anchors.fill: parent
        transform: Scale {
            origin.x: videoOutput.width / 2
            xScale: -1
        }
    }
}
