#ifndef DETECTIONPOSTPROCESSOR_H
#define DETECTIONPOSTPROCESSOR_H

#include <QObject>
#include <QVector>
#include <QRectF>
#include <QString>

struct Detection{
    QRectF box;
    QString label;
    float confidence;
    int classId;
};

class DetectionPostprocessor : public QObject
{
    Q_OBJECT
public:
    explicit DetectionPostprocessor(QObject *parent = nullptr);
    QVector<Detection> processDetection(
        const float* output,
        int numDetections,
        int numClasses,
        float confidenceThreshold,
        float nmsThreshold,
        int imageWidth,
        int imgHeight
        );
    void loadClassNames(const QString& filePath);

private:
    QVector<QString> m_classNames;

    float calculateIoU(const QRectF& box1, const QRectF& box2);

    QVector<Detection> applyNMS(QVector<Detection>& detections, float nmsThreshold);
};

#endif // DETECTIONPOSTPROCESSOR_H
