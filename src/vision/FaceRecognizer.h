#pragma once

#include <map>
#include <string>
#include <vector>

#include <opencv2/core/core.hpp>
#include <opencv2/contrib/contrib.hpp> // cv::FaceRecognizer, createLBPHFaceRecognizer

#include <QString>

namespace pa::vision {

/**
 * @brief Detects and identifies known people in a photo using OpenCV.
 *
 * Uses a Haar cascade to locate faces and a pre-trained LBPH recognizer
 * (faces.yml) to map each face to a known label/name. The recognizer model and
 * the most recently annotated image are held as members (they were file-scope
 * globals in facerec.cpp).
 *
 * @par Future "enrol a person by name" feature (Issue #17)
 * Today labelNames() returns a hard-coded label->name map and predictFaces()
 * rewrites it into faces.yml on every call. This class is the seam for the
 * planned feature: the user will type a name in the UI, the label->name mapping
 * will be persisted (e.g. in the database) instead of hard-coded, and the LBPH
 * model will be (re)trained / updated from enrolled samples. Only the body of
 * labelNames() and the training entry points would change; the detection and
 * prediction flow below stays the same. The current behaviour is preserved
 * verbatim so this rewrite changes structure, not results.
 */
class FaceRecognizer {
public:
    FaceRecognizer();

    /**
     * @brief Detect faces in @p image (BGR) and return the recognised names.
     *
     * Also annotates an internal copy of the image (boxes + names), retrievable
     * via predictedImage().
     * @return One name per detected face; empty if no faces are found or no
     *         trained model is present.
     */
    std::vector<QString> predictFaces(const cv::Mat &image);

    /// @return The image annotated by the most recent predictFaces() call.
    cv::Mat predictedImage() const;

private:
    /// Seam for future enrollment (Issue #17): currently a hard-coded
    /// label->name map. Will later be sourced from user-entered, persisted names.
    std::map<int, std::string> labelNames() const;

    cv::Ptr<cv::FaceRecognizer> m_model;
    cv::Mat                     m_annotated;
};

} // namespace pa::vision
