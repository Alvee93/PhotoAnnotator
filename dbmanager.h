#ifndef DBMANAGER_H
#define DBMANAGER_H

#include <QSqlDatabase>
#include <QString>
#include <string>
using namespace std;

/**
 * \class DbManager
 *
 * \brief Thin wrapper around the application's SQLite database.
 *
 * Opens (creating it if necessary) a single SQLite file and exposes the CRUD
 * operations used by the UI. All data lives in one `images` table keyed by the
 * image's file path; each row holds the EXIF metadata plus the derived
 * annotations (daylight, weather, location, person tags and event).
 *
 * The schema is created on demand by createTable(), so no pre-existing database
 * file is required.
 */
class DbManager
{
public:
    /**
     * @brief Constructor
     *
     * Constructor sets up connection with db and opens it
     * @param path - absolute path to db file
     */
    DbManager(const QString& path);

    /**
     * @brief Destructor
     *
     * Close the db connection
     */
    ~DbManager();

    bool isOpen() const;

    /**
     * @brief Creates the `images` table.
     *
     * Safe to call on every start-up: if the table already exists the CREATE
     * fails harmlessly and the error is only logged.
     * @return Always false in the current implementation; the boolean does not
     *         report success (a missing-table-created case is never signalled).
     */
    bool createTable();

    /**
     * @brief Insert a fully-populated image record.
     *
     * No-op if @p img is empty or already present (paths are treated as unique),
     * which makes re-adding the same image idempotent.
     * @param img - absolute path of the image; the row's primary identifier.
     *              The remaining parameters are the EXIF fields and derived
     *              annotations stored alongside it.
     * @return 1 on a successful insert, 0 otherwise (empty path, duplicate, or
     *         a failed query).
     */
    int addImg(const QString& img, const QString& make, const QString& model, const QString& software, const int& bps, const int& width, const int& height, const QString& description, const int& orientation, const QString& copyright, const QString& datetime, const QString& o_datetime, const QString& d_datetime, const QString& subsecond, const int& exposure, const double& f_stop, const int& iso, const double& s_distance, const double& e_bias, const int& flash, const int& metering_mode, const double& focal_length, const double& focal_length_35mm, const double& latitude, const double& longitude, const double& altitude, const double& min_focal_length, const double& max_focal_length, const double& min_f_stop, const double& max_f_stop,const QString& lens_make, const QString& lens_model, QString daylight_status, QString weather_status, QString location, QString person_tags, QString event);

    /**
     * @brief Check if image exists in db
     * @param img - image-path to check.
     * @return true - image exists, false - image does not exist
     */
    bool imgExists(const QString& img) const;

    /**
     * @brief Remove image data from db
     * @param img - path of image to remove.
     * @return true - image removed successfully, false - image not removed
     */
    bool removeImg(const QString& img);

    /**
     * @brief Print images in db
     */
    void printAllImages() const;

    /**
     * @brief Get all data for image
     * @param image_path - image path for the data.
     * @return QSqlQuery data for selected image
     */
    QSqlQuery getAllData(QString image_path);

    /**
     * @brief List the distinct camera makes present in the library.
     * @return Query yielding one column of DISTINCT make values.
     */
    QSqlQuery getAllMakes();

    /**
     * @brief List the distinct daylight phases present in the library.
     * @return Query yielding one column of DISTINCT daylight_status values.
     */
    QSqlQuery getAllDaylights();

    /**
     * @brief List the distinct weather descriptions present in the library.
     * @return Query yielding one column of DISTINCT weather_status values.
     */
    QSqlQuery getAllWeathers();

    /**
     * @brief List the distinct locations present in the library.
     * @return Query yielding one column of DISTINCT location values.
     */
    QSqlQuery getAllLocations();

    /**
     * @brief List the distinct person tags present in the library.
     * @return Query yielding one column of DISTINCT person_tags values.
     */
    QSqlQuery getAllPersons();

    /**
     * @brief List the distinct events present in the library.
     * @return Query yielding one column of DISTINCT event values.
     */
    QSqlQuery getAllEvents();


    /**
     * @brief Fetch the capture time and GPS coordinates of one image.
     * @param image_path - path identifying the image.
     * @return The string "o_datetime,latitude,longitude," (note the trailing
     *         comma after every field); parsed by
     *         MainWindow::extractDatetimeLatLongData().
     */
    string getDatetimeLatLongData(QString image_path);

    /**
     * @brief Find image paths matching a combination of attribute filters.
     *
     * Each non-empty argument adds an equality clause; empty arguments are
     * ignored, so passing all-empty returns every image.
     * @return Query yielding the `path` column for every matching image.
     */
    QSqlQuery getPathsFromAttributes(QString make, QString daylight, QString weather, QString location, QString person, QString event);

    /**
     * @brief Get the EXIF orientation of one image.
     * @param image_path - image path for the data.
     * @return Query yielding the `orientation` column for the image.
     */
    QSqlQuery getOrientationFromPath(QString image_path);

    /**
     * @brief Get the stored daylight phase of one image.
     * @param image_path - image path for the data.
     * @return daylight_status, or "N/A" if the image/value is missing.
     */
    QString getDaylightFromPath(QString image_path);

    /**
     * @brief Get the stored weather description of one image.
     * @param image_path - image path for the data.
     * @return weather_status, or "N/A" if the image/value is missing.
     */
    QString getWeatherFromPath(QString image_path);

    /**
     * @brief Get the stored location of one image.
     * @param image_path - image path for the data.
     * @return location, or "N/A" if the image/value is missing.
     */
    QString getLocationFromPath(QString image_path);

    /**
     * @brief Get the stored person tags of one image.
     * @param image_path - image path for the data.
     * @return person_tags, or "N/A" if the image/value is missing.
     */
    QString getPersonTagsFromPath(QString image_path);

    /**
     * @brief Get the stored event of one image.
     * @param image_path - image path for the data.
     * @return event, or "N/A" if the image/value is missing.
     */
    QString getEventFromPath(QString image_path);

    /**
     * @brief Update the daylight phase of one image.
     * @param daylight - new daylight_status value.
     * @param image_path - image path identifying the row.
     * @return true if the UPDATE executed successfully.
     */
    bool setDaylightFromPath(QString daylight, QString image_path) const;

    /**
     * @brief Update the weather description of one image.
     * @param weather - new weather_status value.
     * @param image_path - image path identifying the row.
     * @return true if the UPDATE executed successfully.
     */
    bool setWeatherFromPath(QString weather, QString image_path);

    /**
     * @brief Update the location of one image.
     * @param location - new location value.
     * @param image_path - image path identifying the row.
     * @return true if the UPDATE executed successfully.
     */
    bool setLocationFromPath(QString location, QString image_path);

    /**
     * @brief Update the person tags of one image.
     * @param p_tags - new person_tags value.
     * @param image_path - image path identifying the row.
     * @return true if the UPDATE executed successfully.
     */
    bool setPersonFromPath(QString p_tags, QString image_path) const;

    /**
     * @brief Update the event of one image.
     * @param event - new event value.
     * @param image_path - image path identifying the row.
     * @return true if the UPDATE executed successfully.
     */
    bool setEventFromPath(QString event, QString image_path);

    /**
     * @brief Remove all images from db
     * @return true - all images removed successfully, false - not removed
     */
    bool removeAllImages();

private:
    QSqlDatabase m_db;
};

#endif // DBMANAGER_H
