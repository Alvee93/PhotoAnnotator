#include "vision/FaceRecognizer.h"

#include <opencv2/imgproc/imgproc.hpp>     // cvtColor, resize, rectangle, putText
#include <opencv2/objdetect/objdetect.hpp> // CascadeClassifier

#include <QFile>
#include <QDebug>

#include "app/AppConfig.h"

namespace pa::vision {

namespace {
// Size each detected face is scaled to before recognition. Must match the
// dimensions used to train faces.yml.
const int kFaceWidth  = 200;
const int kFaceHeight = 200;
} // namespace

FaceRecognizer::FaceRecognizer()
    : m_model(cv::createLBPHFaceRecognizer())
{
}

std::map<int, std::string> FaceRecognizer::labelNames() const
{
    // Issue #17 / future enrollment seam: these are hard-coded today. The future
    // feature replaces this body with names the user enters and that are
    // persisted alongside the trained model.
    return {
        { 1, "Alvee" },
        { 2, "Nishita" },
        { 3, "C. Tatum" },
        { 4, "J. Alba" },
    };
}

std::vector<QString> FaceRecognizer::predictFaces(const cv::Mat &image)
{
    std::vector<QString> persons;

    const std::string cascadePath = app::AppConfig::faceCascadePath().toStdString();
    cv::CascadeClassifier faceCascade;
    if (!faceCascade.load(cascadePath)) {
        qWarning() << "Error loading Haar cascade:" << QString::fromStdString(cascadePath);
    }

    cv::Mat annotated = image;
    cv::Mat grayFrame;

    // Detection runs on a grayscale copy. detectMultiScale params: scale step
    // 1.1, 3 min-neighbours, and a 90x90 px minimum face size to drop noise.
    cv::cvtColor(annotated, grayFrame, CV_BGR2GRAY);
    std::vector<cv::Rect> faces;
    faceCascade.detectMultiScale(grayFrame, faces, 1.1, 3, 0, cv::Size(90, 90));

    const QString modelPath = app::AppConfig::faceModelPath();
    if (!QFile::exists(modelPath)) {
        return {}; // no trained model available
    }

    // Load the trained model, then (re)attach the label->name mapping and write
    // it back (Issue #17: the names are persisted into faces.yml on every call).
    m_model->load(modelPath.toStdString());
    m_model->setLabelsInfo(labelNames());
    m_model->save(modelPath.toStdString());

    if (faces.empty()) {
        qDebug() << "No faces found";
        return persons;
    }

    for (const cv::Rect &faceRect : faces) {
        // LBPH compares images of equal size, so each detected face must be
        // scaled to the same dimensions used for the training samples.
        cv::Mat faceResized;
        cv::resize(grayFrame(faceRect), faceResized,
                   cv::Size(kFaceWidth, kFaceHeight), 1.0, 1.0, cv::INTER_CUBIC);

        int    label      = -1;
        double confidence = 0.0; // distance; lower is better
        m_model->predict(faceResized, label, confidence);

        cv::rectangle(annotated, faceRect, CV_RGB(0, 255, 0), 3);

        const std::string name = m_model->getLabelInfo(label);
        persons.push_back(QString::fromStdString(name));

        const int posX = std::max(faceRect.tl().x - 10, 0);
        const int posY = std::max(faceRect.tl().y - 10, 0);
        cv::putText(annotated, name, cv::Point(posX, posY), cv::FONT_HERSHEY_DUPLEX,
                    3.0, CV_RGB(0, 255, 0), 4.0, 8, false);
    }

    m_annotated = annotated;
    return persons;
}

cv::Mat FaceRecognizer::predictedImage() const
{
    return m_annotated;
}

} // namespace pa::vision
