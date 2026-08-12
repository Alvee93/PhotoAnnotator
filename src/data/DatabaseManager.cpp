#include "data/DatabaseManager.h"

#include <QSqlError>
#include <QSqlRecord>
#include <QDebug>

namespace pa::data {

DatabaseManager::DatabaseManager(const QString &path)
{
    m_db = QSqlDatabase::addDatabase("QSQLITE");
    m_db.setDatabaseName(path);

    if (!m_db.open()) {
        qDebug() << "Error: connection with database failed";
    } else {
        qDebug() << "Database: connection ok";
    }
}

DatabaseManager::~DatabaseManager()
{
    if (m_db.isOpen()) {
        m_db.close();
    }
}

bool DatabaseManager::isOpen() const
{
    return m_db.isOpen();
}

bool DatabaseManager::ensureSchema()
{
    // Issue #20: use IF NOT EXISTS and report a meaningful result, instead of
    // relying on a CREATE that fails (and is merely logged) when the table
    // already exists.
    QSqlQuery query;
    const bool ok = query.exec(
        "CREATE TABLE IF NOT EXISTS images("
        "id INTEGER PRIMARY KEY, path TEXT, make TEXT, model TEXT, software TEXT, "
        "bps INTEGER, width INTEGER, height INTEGER, description TEXT, orientation INTEGER, "
        "copyright TEXT, datetime TEXT, o_datetime TEXT, d_datetime TEXT, subsecond TEXT, "
        "exposure INTEGER, f_stop REAL, iso INTEGER, s_distance REAL, e_bias REAL, flash INTEGER, "
        "metering_mode INTEGER, focal_length REAL, focal_length_35mm REAL, latitude REAL, "
        "longitude REAL, altitude REAL, min_focal_length REAL, max_focal_length REAL, "
        "min_f_stop REAL, max_f_stop REAL, lens_make TEXT, lens_model TEXT, "
        "daylight_status TEXT, weather_status TEXT, location TEXT, person_tags TEXT, event TEXT);");

    if (!ok) {
        qDebug() << "Couldn't ensure the 'images' table:" << query.lastError();
    }
    return ok;
}

bool DatabaseManager::addImg(const domain::ImageRecord &r)
{
    if (r.path.isEmpty()) {
        qDebug() << "Add image failed: path cannot be empty";
        return false;
    }
    if (imgExists(r.path)) {
        qDebug() << "Add image failed: image already exists";
        return false;
    }

    QSqlQuery query;
    query.prepare(
        "INSERT INTO images (path, make, model, software, bps, width, height, description, "
        "orientation, copyright, datetime, o_datetime, d_datetime, subsecond, exposure, f_stop, "
        "iso, s_distance, e_bias, flash, metering_mode, focal_length, focal_length_35mm, latitude, "
        "longitude, altitude, min_focal_length, max_focal_length, min_f_stop, max_f_stop, lens_make, "
        "lens_model, daylight_status, weather_status, location, person_tags, event) "
        "VALUES (:path, :make, :model, :software, :bps, :width, :height, :description, :orientation, "
        ":copyright, :datetime, :o_datetime, :d_datetime, :subsecond, :exposure, :f_stop, :iso, "
        ":s_distance, :e_bias, :flash, :metering_mode, :focal_length, :focal_length_35mm, :latitude, "
        ":longitude, :altitude, :min_focal_length, :max_focal_length, :min_f_stop, :max_f_stop, "
        ":lens_make, :lens_model, :daylight_status, :weather_status, :location, :person_tags, :event)");

    query.bindValue(":path", r.path);
    query.bindValue(":make", r.make);
    query.bindValue(":model", r.model);
    query.bindValue(":software", r.software);
    query.bindValue(":bps", r.bitsPerSample);
    query.bindValue(":width", r.width);
    query.bindValue(":height", r.height);
    query.bindValue(":description", r.description);
    query.bindValue(":orientation", r.orientation);
    query.bindValue(":copyright", r.copyright);
    query.bindValue(":datetime", r.dateTime);
    query.bindValue(":o_datetime", r.dateTimeOriginal);
    query.bindValue(":d_datetime", r.dateTimeDigitized);
    query.bindValue(":subsecond", r.subSecond);
    query.bindValue(":exposure", r.exposure);
    query.bindValue(":f_stop", r.fStop);
    query.bindValue(":iso", r.iso);
    query.bindValue(":s_distance", r.subjectDistance);
    query.bindValue(":e_bias", r.exposureBias);
    query.bindValue(":flash", r.flash);
    query.bindValue(":metering_mode", r.meteringMode);
    query.bindValue(":focal_length", r.focalLength);
    query.bindValue(":focal_length_35mm", r.focalLength35mm);
    query.bindValue(":latitude", r.latitude);
    query.bindValue(":longitude", r.longitude);
    query.bindValue(":altitude", r.altitude);
    query.bindValue(":min_focal_length", r.minFocalLength);
    query.bindValue(":max_focal_length", r.maxFocalLength);
    query.bindValue(":min_f_stop", r.minFStop);
    query.bindValue(":max_f_stop", r.maxFStop);
    query.bindValue(":lens_make", r.lensMake);
    query.bindValue(":lens_model", r.lensModel);
    query.bindValue(":daylight_status", r.daylightStatus);
    query.bindValue(":weather_status", r.weatherStatus);
    query.bindValue(":location", r.location);
    query.bindValue(":person_tags", r.personTags);
    query.bindValue(":event", r.event);

    if (!query.exec()) {
        qDebug() << "Add image failed:" << query.lastError();
        return false;
    }
    return true;
}

bool DatabaseManager::imgExists(const QString &imagePath) const
{
    QSqlQuery query;
    query.prepare("SELECT path FROM images WHERE path = (:path)");
    query.bindValue(":path", imagePath);

    if (!query.exec()) {
        qDebug() << "Image-exists query failed:" << query.lastError();
        return false;
    }
    return query.next();
}

bool DatabaseManager::removeImg(const QString &imagePath)
{
    if (!imgExists(imagePath)) {
        qDebug() << "Remove image failed: image doesn't exist";
        return false;
    }

    QSqlQuery query;
    query.prepare("DELETE FROM images WHERE path = (:path)");
    query.bindValue(":path", imagePath);

    const bool ok = query.exec();
    if (!ok) {
        qDebug() << "Remove image failed:" << query.lastError();
    }
    return ok;
}

bool DatabaseManager::removeAllImages()
{
    QSqlQuery query;
    const bool ok = query.exec("DELETE FROM images");
    if (!ok) {
        qDebug() << "Remove all images failed:" << query.lastError();
    }
    return ok;
}

void DatabaseManager::printAllImages() const
{
    qDebug() << "Images in db:";
    QSqlQuery query("SELECT * FROM images");
    const int pathColumn = query.record().indexOf("path");
    while (query.next()) {
        qDebug() << "===" << query.value(pathColumn).toString();
    }
}

QSqlQuery DatabaseManager::allData(const QString &imagePath)
{
    QSqlQuery query;
    query.prepare(
        "SELECT make, model, software, bps, width, height, description, orientation, copyright, "
        "datetime, o_datetime, d_datetime, subsecond, exposure, f_stop, iso, s_distance, e_bias, "
        "flash, metering_mode, focal_length, focal_length_35mm, latitude, longitude, altitude, "
        "min_focal_length, max_focal_length, min_f_stop, max_f_stop, lens_make, lens_model, "
        "daylight_status, weather_status, location, person_tags, event "
        "FROM images WHERE path = (:path)");
    query.bindValue(":path", imagePath);

    if (!query.exec()) { // Issue #15: executed once here; the UI binds it directly.
        qDebug() << "Fetching metadata failed:" << query.lastError();
    }
    return query;
}

QSqlQuery DatabaseManager::orientation(const QString &imagePath)
{
    QSqlQuery query;
    query.prepare("SELECT orientation FROM images WHERE path = (:path)");
    query.bindValue(":path", imagePath);

    if (!query.exec()) {
        qDebug() << "Fetching orientation failed:" << query.lastError();
    }
    return query;
}

CaptureInfo DatabaseManager::captureInfo(const QString &imagePath)
{
    CaptureInfo info;

    QSqlQuery query;
    query.prepare("SELECT o_datetime, latitude, longitude FROM images WHERE path = (:path)");
    query.bindValue(":path", imagePath);

    if (!query.exec()) {
        qDebug() << "Fetching capture info failed:" << query.lastError();
        return info;
    }
    if (query.first()) {
        info.dateTimeOriginal = query.value(0).toString();
        info.latitude         = query.value(1).toDouble();
        info.longitude        = query.value(2).toDouble();
    } else {
        qDebug() << "Fetching capture info failed: no row";
    }
    return info;
}

QString DatabaseManager::daylightOf(const QString &imagePath)   { return scalarText("daylight_status", imagePath); }
QString DatabaseManager::weatherOf(const QString &imagePath)    { return scalarText("weather_status", imagePath); }
QString DatabaseManager::locationOf(const QString &imagePath)   { return scalarText("location", imagePath); }
QString DatabaseManager::personTagsOf(const QString &imagePath) { return scalarText("person_tags", imagePath); }
QString DatabaseManager::eventOf(const QString &imagePath)      { return scalarText("event", imagePath); }

bool DatabaseManager::setDaylight(const QString &v, const QString &p)   { return updateColumn("daylight_status", v, p); }
bool DatabaseManager::setWeather(const QString &v, const QString &p)    { return updateColumn("weather_status", v, p); }
bool DatabaseManager::setLocation(const QString &v, const QString &p)   { return updateColumn("location", v, p); }
bool DatabaseManager::setPersonTags(const QString &v, const QString &p) { return updateColumn("person_tags", v, p); }
bool DatabaseManager::setEvent(const QString &v, const QString &p)      { return updateColumn("event", v, p); }

QSqlQuery DatabaseManager::allMakes()      { return distinctValues("make"); }
QSqlQuery DatabaseManager::allDaylights()  { return distinctValues("daylight_status"); }
QSqlQuery DatabaseManager::allWeathers()   { return distinctValues("weather_status"); }
QSqlQuery DatabaseManager::allLocations()  { return distinctValues("location"); }
QSqlQuery DatabaseManager::allPersons()    { return distinctValues("person_tags"); }
QSqlQuery DatabaseManager::allEvents()     { return distinctValues("event"); }

QSqlQuery DatabaseManager::pathsForAttributes(const QString &make, const QString &daylight,
                                              const QString &weather, const QString &location,
                                              const QString &person, const QString &event)
{
    // "WHERE 1 = 1" lets each optional filter be appended uniformly as " AND ..."
    // without special-casing the first clause.
    QString sql = "SELECT path FROM images WHERE 1 = 1";
    if (!make.isEmpty())     sql += " AND make = (:make)";
    if (!daylight.isEmpty()) sql += " AND daylight_status = (:daylight_status)";
    if (!weather.isEmpty())  sql += " AND weather_status = (:weather_status)";
    if (!location.isEmpty()) sql += " AND location = (:location)";
    if (!person.isEmpty())   sql += " AND person_tags = (:person_tags)";
    if (!event.isEmpty())    sql += " AND event = (:event)";

    QSqlQuery query;
    query.prepare(sql);
    if (!make.isEmpty())     query.bindValue(":make", make);
    if (!daylight.isEmpty()) query.bindValue(":daylight_status", daylight);
    if (!weather.isEmpty())  query.bindValue(":weather_status", weather);
    if (!location.isEmpty()) query.bindValue(":location", location);
    if (!person.isEmpty())   query.bindValue(":person_tags", person);
    if (!event.isEmpty())    query.bindValue(":event", event);

    if (!query.exec()) {
        qDebug() << "Fetching attribute matches failed:" << query.lastError();
    }
    return query;
}

// --- private helpers -------------------------------------------------------

QSqlQuery DatabaseManager::distinctValues(const QString &column)
{
    // `column` is always a compile-time-constant column name supplied by this
    // class (never user input), so interpolating it is safe.
    QSqlQuery query;
    if (!query.exec("SELECT DISTINCT " + column + " FROM images")) {
        qDebug() << "Fetching distinct" << column << "failed:" << query.lastError();
    }
    return query;
}

QString DatabaseManager::scalarText(const QString &column, const QString &imagePath)
{
    QSqlQuery query;
    query.prepare("SELECT " + column + " FROM images WHERE path = (:path)");
    query.bindValue(":path", imagePath);

    if (!query.exec()) {
        qDebug() << "Fetching" << column << "failed:" << query.lastError();
        return QStringLiteral("N/A");
    }
    if (query.next()) {
        return query.value(0).toString();
    }
    return QStringLiteral("N/A");
}

bool DatabaseManager::updateColumn(const QString &column, const QString &value,
                                   const QString &imagePath)
{
    QSqlQuery query;
    query.prepare("UPDATE images SET " + column + " = (:value) WHERE path = (:path)");
    query.bindValue(":value", value);
    query.bindValue(":path", imagePath);

    if (!query.exec()) {
        qDebug() << "Update" << column << "failed:" << query.lastError();
        return false;
    }
    return true;
}

} // namespace pa::data
