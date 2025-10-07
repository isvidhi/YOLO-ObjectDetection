#include "OnnxDetector.h"
#include <QDebug>
#include <QFileInfo>
#include <qimage.h>

OnnxDetector::OnnxDetector(QObject* parent)
    : QObject(parent),
    m_env(ORT_LOGGING_LEVEL_WARNING, "OnnxDetector"),
    m_session(nullptr),
    m_numClasses(80)  // Initialize for COCO
{
}

bool OnnxDetector::loadModel(const QString& modelPath)
{
    try {
        qDebug() << "Attempting to load model from:" << modelPath;

        // Check if file exists
        QFileInfo fileInfo(modelPath);
        if (!fileInfo.exists()) {
            qWarning() << "Model file does not exist:" << modelPath;
            qWarning() << "Absolute path would be:" << fileInfo.absoluteFilePath();
            return false;
        }

        if (!fileInfo.isReadable()) {
            qWarning() << "Model file is not readable:" << modelPath;
            return false;
        }

        qDebug() << "File exists and is readable. Size:" << fileInfo.size() << "bytes";

        m_sessionOptions.SetGraphOptimizationLevel(ORT_ENABLE_ALL);
        std::wstring wpath = modelPath.toStdWString();
        m_session = new Ort::Session(m_env, wpath.c_str(), m_sessionOptions);

        // Get input info
        Ort::AllocatorWithDefaultOptions allocator;
        Ort::AllocatedStringPtr inputNamePtr = m_session->GetInputNameAllocated(0, allocator);
        m_inputName = QString::fromUtf8(inputNamePtr.get());

        auto inputShape = m_session->GetInputTypeInfo(0).GetTensorTypeAndShapeInfo().GetShape();
        m_inputHeight = inputShape[2];
        m_inputWidth  = inputShape[3];

        // Get output info
        Ort::AllocatedStringPtr outputNamePtr = m_session->GetOutputNameAllocated(0, allocator);
        m_outputName = QString::fromUtf8(outputNamePtr.get());

        // Check output shape to determine format
        auto outputShape = m_session->GetOutputTypeInfo(0).GetTensorTypeAndShapeInfo().GetShape();

        qDebug() << "✓ Model loaded successfully!";
        qDebug() << "  Input:" << m_inputName;
        qDebug() << "  Output:" << m_outputName;
        qDebug() << "  Input Size:" << m_inputWidth << "x" << m_inputHeight;
        qDebug() << "  Output Shape: [" << outputShape[0] << "," << outputShape[1] << "," << outputShape[2] << "]";

        return true;
    } catch (const Ort::Exception& e) {
        qWarning() << "✗ ONNX Runtime error:" << e.what();
        return false;
    } catch (const std::exception& e) {
        qWarning() << "✗ Standard exception:" << e.what();
        return false;
    }
}

void OnnxDetector::loadClassNames(const QString& filePath)
{
    m_postprocessor.loadClassNames(filePath);
}

std::vector<float> OnnxDetector::preprocess(const cv::Mat& image)
{
    cv::Mat resized;
    cv::resize(image, resized, cv::Size(m_inputWidth, m_inputHeight));

    // Convert BGR to RGB
    cv::cvtColor(resized, resized, cv::COLOR_BGR2RGB);

    // Convert to float32 and normalize to 0-1
    resized.convertTo(resized, CV_32F, 1.0 / 255.0);

    // [H, W, C] → [C, H, W]
    std::vector<float> inputTensor(m_inputWidth * m_inputHeight * 3);
    int idx = 0;
    for (int c = 0; c < 3; c++) {
        for (int y = 0; y < m_inputHeight; y++) {
            for (int x = 0; x < m_inputWidth; x++) {
                inputTensor[idx++] = resized.at<cv::Vec3f>(y, x)[c];
            }
        }
    }
    return inputTensor;
}

std::vector<float> OnnxDetector::runInference(const std::vector<float>& inputTensor)
{
    std::array<int64_t, 4> inputShape = {1, 3, (int64_t)m_inputHeight, (int64_t)m_inputWidth};

    Ort::MemoryInfo memoryInfo = Ort::MemoryInfo::CreateCpu(
        OrtArenaAllocator, OrtMemTypeDefault);

    Ort::Value inputTensorOnnx = Ort::Value::CreateTensor<float>(
        memoryInfo, const_cast<float*>(inputTensor.data()),
        inputTensor.size(), inputShape.data(), inputShape.size());

    // Store strings properly to avoid dangling pointers
    std::string inputNameStr = m_inputName.toStdString();
    std::string outputNameStr = m_outputName.toStdString();
    const char* inputNames[] = {inputNameStr.c_str()};
    const char* outputNames[] = {outputNameStr.c_str()};

    auto outputTensors = m_session->Run(
        Ort::RunOptions{nullptr},
        inputNames, &inputTensorOnnx, 1,
        outputNames, 1);

    float* outputData = outputTensors.front().GetTensorMutableData<float>();
    auto outShape = outputTensors.front().GetTensorTypeAndShapeInfo().GetShape();

    size_t outSize = 1;
    for (auto dim : outShape) outSize *= dim;

    qDebug() << "Inference output size:" << outSize;

    return std::vector<float>(outputData, outputData + outSize);
}

QVector<Detection> OnnxDetector::detect(
    const cv::Mat& image,
    float confidenceThreshold,
    float nmsThreshold)
{
    if (!m_session) {
        qWarning() << "Model not loaded!";
        return {};
    }

    if (image.empty()) {
        qWarning() << "Empty image!";
        return {};
    }

    try {
        auto inputTensor = preprocess(image);
        auto output = runInference(inputTensor);

        // YOLOv8 typically outputs [1, 84, 8400] which needs to be transposed
        // Assuming output is already flat, calculate dimensions
        // int numDetections = 8400;  // Common for YOLOv8 640x640
        // int numElements = 84;       // 4 (bbox) + 80 (classes)

        int numClasses = 80;
        int numDetections = 8400;

        // If your model has different output, adjust here
        if (output.size() == 1 * 84 * 8400) {
            qDebug() << "Output format: [1, 84, 8400] - transposing...";

            // Transpose from [84, 8400] to [8400, 84]
            std::vector<float> transposed(output.size());
            for (int i = 0; i < 8400; i++) {
                for (int j = 0; j < 84; j++) {
                    transposed[i * 84 + j] = output[j * 8400 + i];
                }
            }
            output = transposed;
        }

        qDebug() << "Processing detections with confidence:" << confidenceThreshold;

        auto detections = m_postprocessor.processDetection(
            output.data(),
            numDetections,
            m_numClasses,
            confidenceThreshold,
            nmsThreshold,
            image.cols,
            image.rows);

        qDebug() << "Found" << detections.size() << "detections after NMS";
        return detections;

    } catch (const std::exception& e) {
        qWarning() << "Detection failed:" << e.what();
        return {};
    }
}

cv::Mat OnnxDetector::qImageToCvMat(const QImage& image)
{
    if (image.isNull()) {
        qWarning() << "Null QImage!";
        return cv::Mat();
    }

    // Convert QImage to RGB888 format if needed
    QImage rgbImage = image.convertToFormat(QImage::Format_RGB888);

    // Create cv::Mat from QImage data
    cv::Mat mat(rgbImage.height(),
                rgbImage.width(),
                CV_8UC3,
                const_cast<uchar*>(rgbImage.bits()),
                rgbImage.bytesPerLine());

    // Clone to avoid data getting deleted when QImage goes out of scope
    cv::Mat result = mat.clone();

    // Convert RGB to BGR (OpenCV uses BGR)
    cv::cvtColor(result, result, cv::COLOR_RGB2BGR);

    return result;
}
