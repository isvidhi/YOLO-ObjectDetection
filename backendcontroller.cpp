#include "BackendController.h"
#include <QDebug>

BackendController::BackendController(QObject *parent)
    : QObject{parent},
    m_cameraActive(false),
    m_selectedModel("YOLOv8"),
    m_confidenceThreshold(0.5f),
    m_nmsThreshold(0.4f),
    m_modelLoaded(false)
{
    // Create video capture manager
    m_videoCaptureManager = new VideoCaptureManager(this);

    // Create ONNX detector
    m_onnxDetector = new OnnxDetector(this);

    // Connect video frames to detection
    connect(m_videoCaptureManager, &VideoCaptureManager::frameReady,
            this, &BackendController::onFrameReady);

    qDebug() << "BackendController initialized";
}

BackendController::~BackendController()
{
    // Qt will auto-delete child objects
}

// Property getters
bool BackendController::cameraActive() const
{
    return m_cameraActive;
}

QString BackendController::selectedModel() const
{
    return m_selectedModel;
}

float BackendController::confidenceThreshold() const
{
    return m_confidenceThreshold;
}

float BackendController::nmsThreshold() const
{
    return m_nmsThreshold;
}

bool BackendController::modelLoaded() const
{
    return m_modelLoaded;
}

VideoCaptureManager* BackendController::videoCaptureManager() const
{
    return m_videoCaptureManager;
}

// Property setters
void BackendController::setCameraActive(bool active)
{
    if (m_cameraActive == active)
        return;

    m_cameraActive = active;
    emit cameraActiveChanged();

    qDebug() << "Camera active:" << m_cameraActive;
}

void BackendController::setSelectedModel(const QString& model)
{
    if (m_selectedModel == model)
        return;

    m_selectedModel = model;
    emit selectedModelChanged();

    qDebug() << "Selected model:" << m_selectedModel;
}

void BackendController::setConfidenceThreshold(float threshold)
{
    if (qFuzzyCompare(m_confidenceThreshold, threshold))
        return;

    m_confidenceThreshold = threshold;
    emit confidenceThresholdChanged();

    qDebug() << "Confidence threshold:" << m_confidenceThreshold;
}

void BackendController::setNmsThreshold(float threshold)
{
    if (qFuzzyCompare(m_nmsThreshold, threshold))
        return;

    m_nmsThreshold = threshold;
    emit nmsThresholdChanged();

    qDebug() << "NMS threshold:" << m_nmsThreshold;
}

bool BackendController::loadModel(const QString& modelPath)
{
    qDebug() << "Loading model from:" << modelPath;

    bool success = m_onnxDetector->loadModel(modelPath);

    if (success) {
        m_modelLoaded = true;
        emit modelLoadedChanged();
        qDebug() << "Model loaded successfully!";
    } else {
        m_modelLoaded = false;
        emit modelLoadedChanged();
        qWarning() << "Failed to load model!";
    }

    return success;
}

void BackendController::loadClassNames(const QString& classNamesPath)
{
    qDebug() << "Loading class names from:" << classNamesPath;
    m_onnxDetector->loadClassNames(classNamesPath);
}

void BackendController::onFrameReady(const QImage& image)
{
    // Only run detection if camera is active and model is loaded
    if (!m_cameraActive || !m_modelLoaded) {
        return;
    }

    // Convert QImage to cv::Mat
    cv::Mat frame = m_onnxDetector->qImageToCvMat(image);

    // Run detection
    QVector<Detection> detections = m_onnxDetector->detect(
        frame,
        m_confidenceThreshold,
        m_nmsThreshold
        );

    // Convert to QVariantList for QML and pass the image size for scaling
    QVariantList detectionsList = detectionsToVariantList(detections, image.width(), image.height());

    // Send to QML
    emit detectionsReady(detectionsList, image.width(), image.height());
}

QVariantList BackendController::detectionsToVariantList(const QVector<Detection>& detections, int imageWidth, int imageHeight)
{
    QVariantList list;

    for (const Detection& det : detections) {
        QVariantMap detectionMap;
        detectionMap["x"] = det.box.x();
        detectionMap["y"] = det.box.y();
        detectionMap["width"] = det.box.width();
        detectionMap["height"] = det.box.height();
        detectionMap["label"] = det.label;
        detectionMap["confidence"] = det.confidence;
        detectionMap["classId"] = det.classId;
        detectionMap["imageWidth"] = imageWidth;
        detectionMap["imageHeight"] = imageHeight;

        list.append(detectionMap);
    }

    return list;
}
