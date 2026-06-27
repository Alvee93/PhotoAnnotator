#include "weatherclass.h"

#include <QApplication>

// Weatherbit API key. The "_api_key_" placeholder must be replaced with a real
// key for weather lookups to succeed.
QString weather_api_key = "_weather_api_key_";

/** @brief Construct the WeatherClass object with the given parent. */
WeatherClass::WeatherClass(QObject *parent) : QObject(parent)
{

}

/**
 * @brief Fetch the historical weather description for a location and time.
 * @param map_lat  Latitude in decimal degrees.
 * @param map_long Longitude in decimal degrees.
 * @param p_date   Capture timestamp in EXIF form "YYYY:MM:DD HH:MM:SS".
 * @return Weather description string, "N/A" on request failure, or a notice
 *         when the date predates data the free API exposes. Blocks until the
 *         HTTP call returns.
 */
QString WeatherClass::getWeather(double map_lat, double map_long, string p_date)
{
    // Mandatory validation.
    // A valid EXIF timestamp is "YYYY:MM:DD HH:MM:SS" 19 characters and the
    // map_lat/map_long is not zero. Return "N/A" for those cases.
    if (map_lat == 0 || map_long == 0 || p_date.length() < 19) {
        return "N/A";
    }

    // This string will contain weather info
    QString weather_qStr;

    // convertDate() returns the start and end timestamps concatenated, each a
    // fixed-width 13-char "YYYY-MM-DD:HH"; split them back apart by offset.
    string convDate = convertDate(p_date);
    string convDate_start = convDate.substr(0, 13);
    string convDate_end = convDate.substr(13, 13);

    QLoggingCategory::setFilterRules("qt.network.ssl.w arning=false");

    // Create custom temporary event loop on stack
    QEventLoop eventLoop_weather;

    // "quit()" the event-loop, when the network request "finished()"
    QNetworkAccessManager mgr_weather;
    QObject::connect(&mgr_weather, SIGNAL(finished(QNetworkReply*)), &eventLoop_weather, SLOT(quit()));

    // The HTTP request
    QNetworkRequest req( QUrl( QString("https://api.weatherbit.io/v1.0/history/hourly?"
                                       "lat=" + QString::number(map_lat) + "&lon=" + QString::number(map_long) +
                                       "&start_date=" + QString::fromStdString(convDate_start) +
                                       "&end_date=" + QString::fromStdString(convDate_end) +
                                       "&key=" + weather_api_key)));

    QNetworkReply *reply_weather = mgr_weather.get(req);

    // Blocks stack until "finished()" has been called
    eventLoop_weather.exec();

    if (reply_weather->error() == QNetworkReply::NoError) {

        QByteArray jsonData_weather = reply_weather->readAll();
        QJsonDocument document_weather = QJsonDocument::fromJson(jsonData_weather);
        QJsonObject object_weather = document_weather.object();

        QJsonValue value_weather = object_weather.value("data");
        if(!value_weather.isNull() || value_weather != ""){
            if(!value_weather.toArray().isEmpty()){
            QJsonArray array_weather = value_weather.toArray();

            QJsonObject object_weather2 = array_weather[0].toObject();
            QJsonObject object_weather3 = object_weather2.value("weather").toObject();

            weather_qStr = object_weather3.value("description").toString();
            }
            else {
                weather_qStr = "Sorry, too early date found on image for forecasting.";
            }
        }

        else {
            weather_qStr = "Sorry, too early date found on image for forecasting.";
        }
    }

    else {
        //failure
        qDebug() << "weather data fetch failure = " <<reply_weather->errorString();
        weather_qStr = "N/A";
    }

    delete reply_weather;
    return weather_qStr;
}

/**
 * @brief Build the start and end hour window for the Weatherbit hourly-history API.
 *
 * Parses the EXIF timestamp and returns the capture hour and capture+1h
 * concatenated as two "YYYY-MM-DD:HH" strings for the start_date/end_date params.
 * @param org_date EXIF timestamp in "YYYY:MM:DD HH:MM:SS" format.
 * @return Two consecutive "YYYY-MM-DD:HH" strings concatenated (start then end).
 */
string WeatherClass::convertDate(string org_date)
{
    // Parse the EXIF "YYYY:MM:DD HH:MM:SS" timestamp and return a one-hour
    // window as two concatenated "YYYY-MM-DD:HH" strings (start, then start+1h)
    // for the Weatherbit start_date/end_date parameters.
    string token_year, token_month, token_day, token_hour;

    token_year = org_date.substr(0, 4);
    token_month = org_date.substr(5, 2);
    token_day = org_date.substr(8, 2);
    token_hour = org_date.substr(11, 2);

    string mod_date_start = token_year + "-" + token_month + "-" + token_day + ":" + token_hour;

    int hour_int = stoi(token_hour);
    hour_int++;
    string mod_date_end = token_year + "-" + token_month + "-" + token_day + ":" + to_string(hour_int);

    string mod_date = mod_date_start + mod_date_end;

    return mod_date;
}
