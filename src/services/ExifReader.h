#pragma once

#include <QString>

#include "domain/ImageRecord.h"

namespace pa::services {

/**
 * @brief Reads an image file and maps its EXIF block onto an ImageRecord.
 *
 * This is the EXIF half of the old MainWindow::extract_exif(): the file is read
 * into memory and parsed with the vendored easyexif library, and the parsed
 * fields are copied into a domain::ImageRecord. The derived annotations
 * (daylight, weather, location, ...) are intentionally left at their defaults
 * here -- enriching the record is the orchestration layer's job, not the
 * reader's.
 *
 * The original used a raw C FILE* and a manually-managed heap buffer (which, on
 * a short read, deleted the buffer and then parsed from it). This reader uses
 * QFile so the bytes are owned by an RAII container; for any readable image the
 * observable result is identical.
 */
class ExifReader {
public:
    struct Result {
        bool                parsed = false; ///< true when easyexif returned PARSE_EXIF_SUCCESS
        domain::ImageRecord record;         ///< EXIF fields; annotations left as "N/A"
    };

    /// Read and parse the image at @p imagePath. Always returns a record (the
    /// path field is set); @c parsed reports whether EXIF was decoded.
    Result read(const QString &imagePath) const;
};

} // namespace pa::services
