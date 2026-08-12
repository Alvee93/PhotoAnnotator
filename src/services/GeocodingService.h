#pragma once

#include <QString>

namespace pa::services {

/**
 * @brief Reverse-geocodes GPS coordinates into a human-readable place name.
 *
 * Wraps the Google Geocoding API, requesting the administrative_area_level_2
 * result type (roughly district/county granularity). (Was GmapClass; the unused
 * QObject base has been dropped.)
 */
class GeocodingService {
public:
    /**
     * @brief Resolve coordinates to a formatted address.
     * @param latitude  Decimal degrees.
     * @param longitude Decimal degrees.
     * @return The formatted_address of the first result, or "N/A" on failure.
     *         Blocks on the HTTP call.
     */
    QString reverseGeocode(double latitude, double longitude) const;
};

} // namespace pa::services
