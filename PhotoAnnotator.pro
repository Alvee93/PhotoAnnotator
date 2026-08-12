#-------------------------------------------------------------------------------
# PhotoAnnotator
#
# Issue #23: the project file and TARGET now match the product name (the
# original was MemoryManager.pro producing a "MemoryManager" binary).
#-------------------------------------------------------------------------------

QT += core gui sql webenginewidgets
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

# Modern C++ standard; the layered code uses nested namespaces (C++17).
CONFIG += c++17

# nmake's batch inference rules fail to match source directories that contain
# spaces (e.g. a project under "C:/Users/<First Last>/..."), which silently
# leaves those sources uncompiled. no_batch emits an explicit, space-safe
# compile rule per file. Harmless on other generators.
win32-msvc: CONFIG += no_batch

TARGET   = PhotoAnnotator
TEMPLATE = app

#-------------------------------------------------------------------------------
# OpenCV 2.4.13.6 configuration.
# Issue #26: OpenCV 2.4.x is end-of-life; retained here for now (an upgrade is
# tracked separately). OPENCV_DIR points at this machine's install; override it
# for other build environments.
#-------------------------------------------------------------------------------
OPENCV_DIR = D:/Software/OpenCV_Installed/opencv/build
INCLUDEPATH += $$OPENCV_DIR/include
LIBS += -L$$OPENCV_DIR/x64/vc14/lib

CONFIG(debug, debug|release) {
        LIBS += -lopencv_core2413d -lopencv_highgui2413d -lopencv_imgproc2413d \
                        -lopencv_objdetect2413d -lopencv_contrib2413d
}
else {
        LIBS += -lopencv_core2413 -lopencv_highgui2413 -lopencv_imgproc2413 \
                        -lopencv_objdetect2413 -lopencv_contrib2413
}

# Project include roots: src/ for the layered modules, third_party/ for vendored
# libraries (e.g. easyexif/exif.h).
INCLUDEPATH += $$PWD/src $$PWD/third_party

RC_ICONS = p_album.ico

SOURCES += \
    src/main.cpp \
    src/data/DatabaseManager.cpp \
    src/net/HttpClient.cpp \
    src/services/ExifReader.cpp \
    src/services/DaylightService.cpp \
    src/services/WeatherService.cpp \
    src/services/GeocodingService.cpp \
    src/services/CalendarService.cpp \
    src/vision/FaceRecognizer.cpp \
    src/ui/MainWindow.cpp \
    src/ui/LicenseDialog.cpp \
    third_party/easyexif/exif.cpp

HEADERS += \
    src/app/AppConfig.h \
    src/domain/ImageRecord.h \
    src/data/DatabaseManager.h \
    src/net/HttpClient.h \
    src/services/ExifReader.h \
    src/services/DaylightService.h \
    src/services/WeatherService.h \
    src/services/GeocodingService.h \
    src/services/CalendarService.h \
    src/vision/FaceRecognizer.h \
    src/ui/MainWindow.h \
    src/ui/LicenseDialog.h \
    third_party/easyexif/exif.h

FORMS += \
    src/ui/mainwindow.ui \
    src/ui/licensedialog.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
