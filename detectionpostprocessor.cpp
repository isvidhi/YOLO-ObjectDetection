#include "detectionpostprocessor.h"
#include <QFile>
#include <QTextStream>
#include <algorithm>
#include <qdebug.h>

DetectionPostprocessor::DetectionPostprocessor(QObject *parent)
    : QObject{parent}
{
}

QVector<Detection> DetectionPostprocessor::processDetection(
    const float* output,
    int numDetections,
    int numClasses,
    float confidenceThreshold,
    float nmsThreshold,
    int imageWidth,
    int imageHeight)
{
    QVector<Detection> detections;

    // YOLOv8 format is typically [batch, 84, 8400] transposed to [batch, 8400, 84]
    // Each detection: [x_center, y_center, width, height, class_0_score, ..., class_79_score]
    int stride = 4 + numClasses;

    qDebug() << "Processing" << numDetections << "detections with" << numClasses << "classes";

    for (int i = 0; i < numDetections; i++) {
        const float* detection = output + (i * stride);

        // Get box coordinates (already in pixel space for some models, or normalized 0-1)
        float x_center = detection[0];
        float y_center = detection[1];
        float width = detection[2];
        float height = detection[3];

        // Find best class and its confidence
        float maxConfidence = 0.0f;
        int bestClassId = -1;

        for (int c = 0; c < numClasses; c++) {
            float confidence = detection[4 + c];
            if (confidence > maxConfidence) {
                maxConfidence = confidence;
                bestClassId = c;
            }
        }

        // Skip if confidence too low
        if (maxConfidence < confidenceThreshold) {
            continue;
        }

        // Check if coordinates are normalized (0-1) or already in pixels
        bool isNormalized = (x_center <= 1.0f && y_center <= 1.0f &&
                             width <= 1.0f && height <= 1.0f);

        float x, y, w, h;

        if (isNormalized) {
            // Convert normalized coords to pixels
            x = (x_center - width / 2.0f) * imageWidth;
            y = (y_center - height / 2.0f) * imageHeight;
            w = width * imageWidth;
            h = height * imageHeight;
        } else {
            // Already in pixel space, just convert center to corner
            x = x_center - width / 2.0f;
            y = y_center - height / 2.0f;
            w = width;
            h = height;
        }

        // Clamp to image boundaries
        x = std::max(0.0f, std::min(x, (float)imageWidth));
        y = std::max(0.0f, std::min(y, (float)imageHeight));
        w = std::max(0.0f, std::min(w, (float)(imageWidth - x)));
        h = std::max(0.0f, std::min(h, (float)(imageHeight - y)));

        // Skip invalid boxes
        if (w <= 0 || h <= 0) {
            continue;
        }

        // Create detection
        Detection det;
        det.box = QRectF(x, y, w, h);
        det.confidence = maxConfidence;
        det.classId = bestClassId;

        // Get class name
        if (bestClassId >= 0 && bestClassId < m_classNames.size()) {
            det.label = m_classNames[bestClassId];
        } else {
            det.label = QString("class_%1").arg(bestClassId);
        }

        detections.append(det);
    }

    qDebug() << "Found" << detections.size() << "detections before NMS";

    // Apply Non-Maximum Suppression
    return applyNMS(detections, nmsThreshold);
}

void DetectionPostprocessor::loadClassNames(const QString& filePath)
{
    m_classNames.clear();

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "Could not open class names file:" << filePath;
        return;
    }

    QTextStream in(&file);
    while (!in.atEnd()) {
        QString line = in.readLine().trimmed();
        if (!line.isEmpty()) {
            m_classNames.append(line);
        }
    }

    file.close();
    qDebug() << "Loaded" << m_classNames.size() << "class names";
}

float DetectionPostprocessor::calculateIoU(const QRectF& box1, const QRectF& box2)
{
    // Find intersection rectangle
    QRectF intersection = box1.intersected(box2);

    if (intersection.isEmpty()) {
        return 0.0f;
    }

    float intersectionArea = intersection.width() * intersection.height();
    float box1Area = box1.width() * box1.height();
    float box2Area = box2.width() * box2.height();
    float unionArea = box1Area + box2Area - intersectionArea;

    if (unionArea <= 0.0f) {
        return 0.0f;
    }

    return intersectionArea / unionArea;
}

QVector<Detection> DetectionPostprocessor::applyNMS(QVector<Detection>& detections, float nmsThreshold)
{
    // Sort by confidence (highest first)
    std::sort(detections.begin(), detections.end(),
              [](const Detection& a, const Detection& b) {
                  return a.confidence > b.confidence;
              });

    QVector<Detection> result;
    QVector<bool> suppressed(detections.size(), false);

    for (int i = 0; i < detections.size(); i++) {
        if (suppressed[i]) {
            continue;
        }

        result.append(detections[i]);

        // Suppress overlapping boxes of same class
        for (int j = i + 1; j < detections.size(); j++) {
            if (suppressed[j]) {
                continue;
            }

            // Only compare same class
            if (detections[i].classId != detections[j].classId) {
                continue;
            }

            float iou = calculateIoU(detections[i].box, detections[j].box);
            if (iou > nmsThreshold) {
                suppressed[j] = true;
            }
        }
    }

    qDebug() << "After NMS:" << result.size() << "detections remaining";
    if (result.size() > 10) {
        result.resize(10);
    }
    return result;
}
