#ifndef FACEREC_H
#define FACEREC_H

#include <iostream>
#include <string>
#include <vector>
#include <opencv2/core/core.hpp>
#include <opencv2/highgui/highgui.hpp>
#include <opencv2/contrib/contrib.hpp>
#include <opencv2/objdetect/objdetect.hpp>
#include <opencv2/imgproc/imgproc.hpp>
#include <QImage>
#include <QString>
#include <QFile>

using namespace std;
using namespace cv;

/**
 * @brief Detects and identifies known people in a photo using OpenCV.
 *
 * Uses a Haar cascade to locate faces and a pre-trained LBPH recognizer
 * (faces.yml) to map each face to a known label/name. The recognizer model and
 * the annotated output image are kept as shared state in facerec.cpp.
 */
class FaceRec
{
public:
    FaceRec();

    /**
     * @brief Detect faces in @p pic and return the recognised names.
     *
     * Also annotates an internal copy of the image (boxes + names), retrievable
     * via predictedImage().
     * @param pic Image to analyse (BGR Mat).
     * @return One name per detected face; empty if no faces are found.
     */
    vector <QString> predictFaces (Mat pic);

    /// @return The image annotated by the most recent predictFaces() call.
    Mat predictedImage ();
};

#endif // FACEREC_H
