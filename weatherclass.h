#ifndef WEATHERCLASS_H
#define WEATHERCLASS_H

#include <QObject>

//includes for http request
#include <QDebug>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QUrl>
#include <QUrlQuery>
#include <QLoggingCategory> // this is for disabling the ssl certificate warnings

//includes for json parsing
#include <QFile>
#include <QByteArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QString>

#include <QWebEngineView>

#include <iostream>     // for date type conversion

using namespace std;

/**
 * @brief Looks up the historical weather at the place and time a photo was taken.
 *
 * Calls the Weatherbit hourly-history API for a one-hour window around the
 * capture time and returns the textual weather description.
 */
class WeatherClass : public QObject
{
    Q_OBJECT
public:
    explicit WeatherClass(QObject *parent = 0);

    /**
     * @brief Fetch the weather description for a location and time.
     * @param map_lat  Latitude in decimal degrees.
     * @param map_long Longitude in decimal degrees.
     * @param p_date   Capture timestamp in EXIF form "YYYY:MM:DD HH:MM:SS".
     * @return The weather description, "N/A" on request failure, or a notice
     *         when the date predates the data the free API exposes. Blocks
     *         until the HTTP call returns.
     */
    QString getWeather(double map_lat, double map_long, string p_date);

    /// Build the API's "start"+"end" hour window from an EXIF timestamp; the
    /// result is two concatenated "YYYY-MM-DD:HH" strings one hour apart.
    string convertDate(string org_date);

signals:

public slots:
};

#endif // WEATHERCLASS_H
