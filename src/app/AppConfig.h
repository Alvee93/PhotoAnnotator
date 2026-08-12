#pragma once

#include <QString>
#include <QStringList>

namespace pa::app {

/**
 * @brief Single source of truth for the application's configuration constants.
 *
 * Historically these values were scattered as magic literals across the code
 * base: the SQLite filename and the "C:/" browse root lived in mainwindow.cpp,
 * the image filters in the MainWindow constructor, the machine-specific
 * Haar-cascade path inside FaceRec, and the API-key placeholders inside each
 * service. Gathering them here keeps the runtime behaviour identical while
 * giving every hard-coded value a single, obvious place to live -- and a single
 * place to make configurable later.
 *
 * The accessors are static and return by value so this struct never needs to be
 * instantiated; it behaves as a namespace of named constants.
 */
struct AppConfig {
    // -- Persistence --------------------------------------------------------

    /// SQLite database file, opened once in the process working directory.
    static QString databasePath() { return QStringLiteral("m_managerV04.sqlite"); }

    // -- File browser -------------------------------------------------------
    // Issue #22: the browse root and platform assumptions were hard-coded in
    // the MainWindow constructor. Centralised here with the original default so
    // behaviour is unchanged; a future change can make this per-platform.

    /// Root path the directory tree / file list views are anchored to.
    static QString browseRootPath() { return QStringLiteral("C:/"); }

    /// Name filters restricting the file list to image files.
    static QStringList imageNameFilters() {
        return { QStringLiteral("*.JPG"), QStringLiteral("*.PNG"),
                 QStringLiteral("*.ico"), QStringLiteral("*.JPEG") };
    }

    // -- Face recognition ---------------------------------------------------
    // Issue #16: the Haar cascade path is still a hard-coded, machine-specific
    // absolute location (the original pointed at the installed directory: D:\ OpenCV).
    // It now points at this machine's OpenCV install so detection can
    // actually load the cascade; making it relative/configurable remains the
    // future fix tracked by Issue #16.

    /// Absolute path to the Haar cascade used for face detection.
    static QString faceCascadePath() {
        return QStringLiteral(
            "C:\\opencv\\sources\\data\\haarcascades\\haarcascade_frontalface_alt.xml");
    }

    /// Trained LBPH recognizer model, looked up in the working directory.
    static QString faceModelPath() { return QStringLiteral("faces.yml"); }

    // -- External API credentials -------------------------------------------
    // Placeholder values, matching the originals. Replace with real credentials
    // for the network-backed features (weather, geocoding, calendar) to work.

    static QString weatherApiKey()      { return QStringLiteral("_weather_api_key_"); }
    static QString geocodingApiKey()    { return QStringLiteral("_gmap_api_key_"); }
    static QString googleClientId()     { return QStringLiteral("_client_id_"); }
    static QString googleClientSecret() { return QStringLiteral("_client_secret_"); }

    // -- Time-zone assumption -----------------------------------------------

    /// The daylight bucketing and calendar queries assume a fixed UTC+06:00
    /// offset; results are only correct for that region. Centralised so the
    /// assumption is documented in one place.
    static int utcOffsetHours() { return 6; }
};

} // namespace pa::app
