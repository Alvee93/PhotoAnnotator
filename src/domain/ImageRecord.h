#pragma once

#include <QString>

namespace pa::domain {

/**
 * @brief Plain data carrier for a single photo-library entry.
 *
 * Holds the EXIF metadata read from an image together with the derived
 * annotations (daylight phase, weather, location, person tags, event).
 *
 * Passing this aggregate around replaces the original 38-parameter
 * DbManager::addImg() signature: a long positional parameter list that was easy
 * to mis-order and impossible to read. Members are default-initialised so a
 * partially-populated record (e.g. EXIF only, annotations still "N/A") is always
 * in a valid state.
 */
struct ImageRecord {
    /// Absolute image path; the row's primary identifier.
    QString path;

    // -- EXIF fields --------------------------------------------------------
    QString make;
    QString model;
    QString software;
    int     bitsPerSample    = 0;
    int     width            = 0;
    int     height           = 0;
    QString description;
    int     orientation      = 0;
    QString copyright;
    QString dateTime;
    QString dateTimeOriginal;
    QString dateTimeDigitized;
    QString subSecond;
    int     exposure         = 0;   ///< shutter-speed denominator, e.g. 250 for 1/250 s
    double  fStop            = 0.0;
    int     iso              = 0;
    double  subjectDistance  = 0.0;
    double  exposureBias     = 0.0;
    int     flash            = 0;
    int     meteringMode     = 0;
    double  focalLength      = 0.0;
    double  focalLength35mm  = 0.0;
    double  latitude         = 0.0;
    double  longitude        = 0.0;
    double  altitude         = 0.0;
    double  minFocalLength   = 0.0;
    double  maxFocalLength   = 0.0;
    double  minFStop         = 0.0;
    double  maxFStop         = 0.0;
    QString lensMake;
    QString lensModel;

    // -- Derived annotations ------------------------------------------------
    QString daylightStatus = QStringLiteral("N/A");
    QString weatherStatus  = QStringLiteral("N/A");
    QString location       = QStringLiteral("N/A");
    QString personTags     = QStringLiteral("N/A");
    QString event          = QStringLiteral("N/A");
};

} // namespace pa::domain
