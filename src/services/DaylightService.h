#pragma once

#include <QString>
#include <string>

namespace pa::services {

/**
 * @brief Derives a coarse daylight phase for a photo from its location and time.
 *
 * Queries the public sunrise-sunset.org API for the sun-event times at the
 * photo's coordinates and classifies the capture hour into a phase such as
 * "Morning", "Noon", "Sunset" or "Night". (Was DayLightClass; the pointless
 * QObject base has been dropped -- it had no signals, slots or properties.)
 */
class DaylightService {
public:
    /**
     * @brief Classify the daylight phase at a location and time.
     * @param latitude  Decimal degrees.
     * @param longitude Decimal degrees.
     * @param exifDateTime Capture timestamp in EXIF form "YYYY:MM:DD HH:MM:SS".
     * @return One of Sunrise/Morning/Noon/Afternoon/Sunset/Dusk/Night, or "N/A"
     *         if the inputs are invalid or the request fails. Blocks on the HTTP
     *         call.
     */
    QString classify(double latitude, double longitude, const QString &exifDateTime) const;

private:
    /// Reformat an EXIF "YYYY:MM:DD HH:MM:SS" string to "YYYY-MM-DD:HH".
    static std::string convertDate(const std::string &exifDateTime);
};

} // namespace pa::services
