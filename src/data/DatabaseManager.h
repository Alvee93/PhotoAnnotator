#pragma once

#include <QSqlDatabase>
#include <QSqlQuery>
#include <QString>

#include "domain/ImageRecord.h"

namespace pa::data {

/**
 * @brief Capture time and GPS coordinates of one image.
 *
 * Replaces the original getDatetimeLatLongData(), which returned a
 * comma-terminated "datetime,lat,long," string that the UI then re-parsed by
 * hand. Returning a typed struct removes that stringly-typed round-trip.
 */
struct CaptureInfo {
    QString dateTimeOriginal;
    double  latitude  = 0.0;
    double  longitude = 0.0;
};

/**
 * @brief Thin repository over the application's SQLite database.
 *
 * Owns a single SQLite connection and exposes the CRUD operations used by the
 * UI. All data lives in one `images` table keyed by the image's file path; each
 * row holds the EXIF metadata plus the derived annotations.
 *
 * Read methods return an **already-executed** QSqlQuery. The original DbManager
 * executed each query inside the getter *and* the UI re-executed it before
 * binding it to a model (Issue #15: every read ran twice). Here the query is
 * executed exactly once, in the data layer, and callers bind the result
 * directly.
 */
class DatabaseManager {
public:
    /// Open (creating if necessary) the SQLite file at @p path.
    explicit DatabaseManager(const QString &path);
    ~DatabaseManager();

    DatabaseManager(const DatabaseManager &) = delete;
    DatabaseManager &operator=(const DatabaseManager &) = delete;

    /// @return true while the underlying connection is open.
    bool isOpen() const;

    /**
     * @brief Create the `images` table if it does not already exist.
     *
     * Issue #20: the original createTable() always returned false and relied on
     * the CREATE failing when the table existed, so the return value told the
     * caller nothing. This uses `CREATE TABLE IF NOT EXISTS` and returns true
     * when the schema is present after the call -- an honest success contract.
     */
    bool ensureSchema();

    /// Insert @p record. No-op (returns false) if the path is empty or already
    /// present, making re-adds idempotent. @return true only on a fresh insert.
    bool addImg(const domain::ImageRecord &record);

    bool imgExists(const QString &imagePath) const;
    bool removeImg(const QString &imagePath);
    bool removeAllImages();
    void printAllImages() const;

    // -- Single-image reads -------------------------------------------------

    /// All metadata columns for one image (executed query, one row).
    QSqlQuery allData(const QString &imagePath);

    /// EXIF orientation column for one image (executed query).
    QSqlQuery orientation(const QString &imagePath);

    /// Capture time + coordinates for one image.
    CaptureInfo captureInfo(const QString &imagePath);

    QString daylightOf(const QString &imagePath);
    QString weatherOf(const QString &imagePath);
    QString locationOf(const QString &imagePath);
    QString personTagsOf(const QString &imagePath);
    QString eventOf(const QString &imagePath);

    // -- Single-image updates ----------------------------------------------

    bool setDaylight(const QString &value, const QString &imagePath);
    bool setWeather(const QString &value, const QString &imagePath);
    bool setLocation(const QString &value, const QString &imagePath);
    bool setPersonTags(const QString &value, const QString &imagePath);
    bool setEvent(const QString &value, const QString &imagePath);

    // -- Library-wide reads (drive the filter combo boxes) ------------------

    QSqlQuery allMakes();
    QSqlQuery allDaylights();
    QSqlQuery allWeathers();
    QSqlQuery allLocations();
    QSqlQuery allPersons();
    QSqlQuery allEvents();

    /**
     * @brief Image paths matching a combination of attribute filters.
     *
     * Each non-empty argument contributes an equality clause; empty arguments
     * are ignored, so an all-empty call returns every image.
     */
    QSqlQuery pathsForAttributes(const QString &make, const QString &daylight,
                                 const QString &weather, const QString &location,
                                 const QString &person, const QString &event);

private:
    /// Run `SELECT DISTINCT <column> FROM images` for a whitelisted column.
    QSqlQuery distinctValues(const QString &column);
    /// Fetch a single text column for one image, or "N/A" if absent.
    QString scalarText(const QString &column, const QString &imagePath);
    /// Run `UPDATE images SET <column> = value WHERE path = imagePath`.
    bool updateColumn(const QString &column, const QString &value,
                      const QString &imagePath);

    QSqlDatabase m_db;
};

} // namespace pa::data
