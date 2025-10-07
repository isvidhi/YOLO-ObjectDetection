#ifndef BACKENDCONTROLLER_H
#define BACKENDCONTROLLER_H

#include <QObject>
#include <QQmlEngine>
#include <QString>
#include <QVector>
#include "VideoCaptureManager.h"
#include "OnnxDetector.h"
#include "DetectionPostprocessor.h"

class BackendController : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    // Properties exposed to QML
    Q_PROPERTY(bool cameraActive READ cameraActive WRITE setCameraActive NOTIFY cameraActiveChanged)
    Q_PROPERTY(QString selectedModel READ selectedModel WRITE setSelectedModel NOTIFY selectedModelChanged)
    Q_PROPERTY(float confidenceThreshold READ confidenceThreshold WRITE setConfidenceThreshold NOTIFY confidenceThresholdChanged)
    Q_PROPERTY(float nmsThreshold READ nmsThreshold WRITE setNmsThreshold NOTIFY nmsThresholdChanged)
    Q_PROPERTY(bool modelLoaded READ modelLoaded NOTIFY modelLoadedChanged)
    Q_PROPERTY(VideoCaptureManager* videoCaptureManager READ videoCaptureManager CONSTANT)

public:
    explicit BackendController(QObject *parent = nullptr);
    ~BackendController();

    // Property getters
    bool cameraActive() const;
    QString selectedModel() const;
    float confidenceThreshold() const;
    float nmsThreshold() const;
    bool modelLoaded() const;
    VideoCaptureManager* videoCaptureManager() const;

    // Property setters
    void setCameraActive(bool active);
    void setSelectedModel(const QString& model);
    void setConfidenceThreshold(float threshold);
    void setNmsThreshold(float threshold);

    // Load model and class names
    Q_INVOKABLE bool loadModel(const QString& modelPath);
    Q_INVOKABLE void loadClassNames(const QString& classNamesPath);

signals:
    // Property change signals
    void cameraActiveChanged();
    void selectedModelChanged();
    void confidenceThresholdChanged();
    void nmsThresholdChanged();
    void modelLoadedChanged();

    // Detection results signal - sends to QML
    void detectionsReady(const QVariantList& detections, int imageWidth, int imageHeight);

private slots:
    // Called when new frame arrives from camera
    void onFrameReady(const QImage& image);

private:
    // Core components
    VideoCaptureManager* m_videoCaptureManager;
    OnnxDetector* m_onnxDetector;

    // Settings
    bool m_cameraActive;
    QString m_selectedModel;
    float m_confidenceThreshold;
    float m_nmsThreshold;
    bool m_modelLoaded;

    // Helper: Convert Detection vector to QVariantList for QML
    QVariantList detectionsToVariantList(const QVector<Detection>& detections,  int imageWidth, int imageHeight);
};

#endif // BACKENDCONTROLLER_H
