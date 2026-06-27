#include "daylightclass.h"
#include <iostream>
#include <stdio.h>
#include <QEventLoop>
using namespace std;
/** @brief Construct the DayLightClass object with the given parent. */
DayLightClass::DayLightClass(QObject *parent) : QObject(parent)
{

}

/**
 * @brief Classify the daylight phase at a location and time.
 * @param map_lat  Latitude in decimal degrees.
 * @param map_long Longitude in decimal degrees.
 * @param p_date   Capture timestamp in EXIF form "YYYY:MM:DD HH:MM:SS".
 * @return One of Sunrise/Morning/Noon/Afternoon/Sunset/Dusk/Night, or
 *         "N/A" if the HTTP request fails. Blocks until the HTTP call returns.
 */
QString DayLightClass::getDayLight(double map_lat, double map_long, string p_date)
{
    // Mandatory validation.
    // A valid EXIF timestamp is "YYYY:MM:DD HH:MM:SS" 19 characters and the
    // map_lat/map_long is not zero. Return "N/A" for those cases.
    if (map_lat == 0 || map_long == 0 || p_date.length() < 19) {
        return "N/A";
    }


    // Normalise the EXIF timestamp, then split out the date (for the API query)
    // and the capture hour (bucketed into a phase once the sun times are known).
    string convDate = convertDate(p_date);
    string p_date_only = convDate.substr(0, 10);
    string current_time_hour = convDate.substr(11, 2);

    QLoggingCategory::setFilterRules("qt.network.ssl.w arning=false");  // just to ignore the logged ssl warnings

    // Create custom temporary event loop on stack
    QEventLoop eventLoop;

    // "quit()" the event-loop, when the network request "finished()"
    QNetworkAccessManager mgr;
    QObject::connect(&mgr, SIGNAL(finished(QNetworkReply*)), &eventLoop, SLOT(quit()));

    // The HTTP request
    QNetworkRequest req( QUrl( QString("https://api.sunrise-sunset.org/json?lat="
                                       + QString::number(map_lat) + "&lng=" + QString::number(map_long)
                                       +"&date=" + QString::fromUtf8(p_date_only.c_str()) + "&formatted=0")));

    QNetworkReply *addr_reply = mgr.get(req);
    eventLoop.exec(); // blocks stack until "finished()" has been called

    QString Current_Status;

    if (addr_reply->error() == QNetworkReply::NoError) {

        //success
        QByteArray jsonData = addr_reply->readAll();
        QJsonDocument document = QJsonDocument::fromJson(jsonData);
        QJsonObject object = document.object();

        // The API reports event times in UTC (formatted=0). We take just the
        // hour field and add 6 to shift it into local time: the app assumes a
        // fixed UTC+06:00 timezone, so results are only correct for that region.
        QJsonObject object2 = object.value("results").toObject(); //day_length
        int DLSunrise = stoi(object2.value("sunrise").toString().toStdString().substr(11, 2)) - (12+6);
        int DLSunset = stoi(object2.value("sunset").toString().toStdString().substr(11, 2)) + (0+6);
        int DLNoon = stoi(object2.value("solar_noon").toString().toStdString().substr(11, 2)) + (0+6);

        // Bucket the (local) capture hour relative to the sun-event boundaries.
        int Current_Time = stoi(current_time_hour);

        if (Current_Time == DLSunrise){
            Current_Status = "Sunrise";
        }

        else if (Current_Time > DLSunrise && Current_Time < DLNoon){
            Current_Status = "Morning";
        }

        else if (Current_Time >= DLNoon && Current_Time < (DLSunset-3)){
            Current_Status = "Noon";
        }

        else if (Current_Time >= (DLSunset-3) && Current_Time < DLSunset){
            Current_Status = "Afternoon";
        }

        else if (Current_Time == DLSunset){
            Current_Status = "Sunset";
        }

        else if (Current_Time > DLSunset && Current_Time < DLSunset+2){
            Current_Status = "Dusk";
        }

        else {
            Current_Status = "Night";
        }
    }

    else {
        //failure
        qDebug() << "daylight_status fetch failure = " <<addr_reply->errorString();
        Current_Status = "N/A";
    }
    delete addr_reply;
    return Current_Status;

}

/**
 * @brief Reformat an EXIF "YYYY:MM:DD HH:MM:SS" string to "YYYY-MM-DD:HH".
 * @param org_date Original EXIF date/time string.
 * @return Reformatted string used as the date parameter for the sunrise-sunset API.
 */
string DayLightClass::convertDate(string org_date)
{
    // EXIF dates use ':' separators ("YYYY:MM:DD HH:MM:SS"); slice out the
    // fields by fixed offset and re-emit as "YYYY-MM-DD:HH".
    string token_year, token_month, token_day, token_hour;

    token_year = org_date.substr(0, 4);
    token_month = org_date.substr(5, 2);
    token_day = org_date.substr(8, 2);
    token_hour = org_date.substr(11, 2);

    string mod_date_start = token_year + "-" + token_month + "-" + token_day + ":" + token_hour;

    return mod_date_start;
}
