#ifndef ONNXDETECTOR_H
#define ONNXDETECTOR_H

#include <QObject>
#include <QString>
#include <QVector>
#include <opencv2/opencv.hpp>
#include <onnxruntime_cxx_api.h>
#include "DetectionPostprocessor.h"

class OnnxDetector : public QObject
{
    Q_OBJECT
public:
    explicit OnnxDetector(QObject* parent = nullptr);
    ~OnnxDetector() { delete m_session; }

    bool loadModel(const QString& modelPath);
    void loadClassNames(const QString& filePath);

    QVector<Detection> detect(
        const cv::Mat& image,
        float confidenceThreshold,
        float nmsThreshold);

    cv::Mat qImageToCvMat(const QImage& image);

private:
    Ort::Env m_env;
    Ort::SessionOptions m_sessionOptions;
    Ort::Session* m_session;

    QString m_inputName;
    QString m_outputName;
    int64_t m_inputWidth = 640;
    int64_t m_inputHeight = 640;
    int m_numClasses = 80;  // YOLOv8 COCO has 80 classes

    DetectionPostprocessor m_postprocessor;

    std::vector<float> preprocess(const cv::Mat& image);
    std::vector<float> runInference(const std::vector<float>& inputTensor);
};

#endif // ONNXDETECTOR_H
