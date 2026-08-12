#pragma once

#include <QString>
#include <string>

namespace pa::services {

/**
 * @brief Looks up the historical weather at the place and time a photo was taken.
 *
 * Calls the Weatherbit hourly-history API for a one-hour window around the
 * capture time and returns the textual weather description. (Was WeatherClass;
 * the unused QObject base has been dropped.)
 */
class WeatherService {
public:
    /**
     * @brief Fetch the weather description for a location and time.
     * @param latitude  Decimal degrees.
     * @param longitude Decimal degrees.
     * @param exifDateTime Capture timestamp in EXIF form "YYYY:MM:DD HH:MM:SS".
     * @return The weather description, "N/A" on request failure, or a notice
     *         when the date predates the free API's data. Blocks on the HTTP
     *         call.
     */
    QString describe(double latitude, double longitude, const QString &exifDateTime) const;

private:
    /// Build the API's start+end hour window from an EXIF timestamp: two
    /// concatenated "YYYY-MM-DD:HH" strings one hour apart.
    ///
    /// Issue #19: the end hour is produced with std::to_string(hour + 1), so it
    /// is not zero-padded ("9" not "09") and can roll past 23 into an invalid
    /// hour. Preserved here unchanged; this is tracked as a behavioural fix.
    static std::string convertDate(const std::string &exifDateTime);
};

} // namespace pa::services
