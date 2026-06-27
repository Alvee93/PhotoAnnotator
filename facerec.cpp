#include "facerec.h"

// Size each detected face is scaled to before recognition.
// Must match the dimensions used to train faces.yml.
static const int img_width = 200;
static const int img_height = 200;

// Shared recognizer state. `model` is the LBPH face recognizer (loaded from
// faces.yml on each call); `pred_image` holds the most recently annotated image
// so it can be retrieved separately via predictedImage().
Ptr<FaceRecognizer> model = createLBPHFaceRecognizer();
bool model_loaded = false;
Mat pred_image;

/** @brief Construct the FaceRec object and prepare the LBPH recognizer. */
FaceRec::FaceRec()
{
}

/**
 * @brief Detect and identify faces in the given image.
 *
 * Uses a Haar cascade for face detection and the pre-trained LBPH model
 * (faces.yml) for recognition. Also annotates an internal copy of the image
 * with bounding boxes and name labels, retrievable via predictedImage().
 * @param pic Input BGR image as an OpenCV Mat.
 * @return One name per detected face; empty vector if no faces are found.
 */
vector<QString> FaceRec::predictFaces(Mat pic)
{
    vector<QString> persons;

    Mat pic_mat = pic;

    // Absolute path to the Haar cascade. This is machine-specific and must point
    // at a valid haarcascade_frontalface_alt.xml on the build/run machine.
    string classifier = "D:\\Software\\OpenCV_Installed\\opencv\\sources\\data"
                        "\\haarcascades\\haarcascade_frontalface_alt.xml";


    CascadeClassifier face_cascade;
    if (!face_cascade.load(classifier)){
            cout << " Error loading file" << endl;
    }

    Mat sample_img = pic_mat;

    Mat graySacleFrame;

    // Detection runs on a grayscale copy. detectMultiScale params: scale step
    // 1.1, 3 min-neighbours, and a 90x90 px minimum face size to drop noise.
    cvtColor(sample_img, graySacleFrame, CV_BGR2GRAY);
    vector<Rect> faces;
    string Pname = "";
    //Mat faces;
    face_cascade.detectMultiScale(graySacleFrame, faces, 1.1, 3, 0, cv::Size(90, 90));

    // Check if the trained model exists.
    QString model_filename = "faces.yml";
    if (QFile::exists(model_filename) == false) {

        // The file does not exist.
        return {};
    }

    // Load the trained model, then (re)attach the label->name mapping and write
    // it back so the names are persisted into faces.yml.
    model->load("faces.yml");
    model_loaded = true;

    map<int, string> names;
    names[1]="Alvee";
    names[2]="Nishita";
    names[3]="C. Tatum";
    names[4]="J. Alba";
    model->setLabelsInfo(names);

    model->save("faces.yml");

    if(faces.size()>=1){
        for (int i = 0; i < faces.size(); i++) {
            //Region of interest
            Rect face_i = faces[i];

            //Crop the roi from grya image
            Mat face = graySacleFrame(face_i);

            // LBPH compares images of equal size, so each detected face must be
            // scaled to the same dimensions used for the training samples.
            Mat face_resized;
            cv::resize(face, face_resized, Size(img_width, img_height), 1.0, 1.0, INTER_CUBIC);

            // Predict the label; `confidence` is the distance (lower is better).
            int pre_label = -1; double confidence = 0;
            model->predict(face_resized, pre_label, confidence);

            //Drawing green rectagle in recognize face
            rectangle(sample_img, face_i, CV_RGB(0, 255, 0), 3);

            Pname = model->getLabelInfo(pre_label);
            persons.push_back(QString::fromStdString(Pname));

            int pos_x = std::max(face_i.tl().x - 10, 0);
            int pos_y = std::max(face_i.tl().y - 10, 0);

            //Name the person who is in the image
            putText(sample_img, Pname, Point(pos_x, pos_y), FONT_HERSHEY_DUPLEX,
                    3.0, CV_RGB(0, 255, 0), 4.0, 8, false);
        }

        pred_image = sample_img;
    }
    else {
        cout << "No faces found" << endl;
    }
    return persons;
}

/**
 * @brief Return the image annotated by the most recent predictFaces() call.
 * @return Mat with bounding boxes and name labels drawn, or an empty Mat if
 *         predictFaces() has not yet been called.
 */
Mat FaceRec::predictedImage()
{
    return pred_image;
}



