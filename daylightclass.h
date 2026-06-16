#ifndef DAYLIGHTCLASS_H
#define DAYLIGHTCLASS_H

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

#include <iostream>     // for date type conversion
using namespace std;

/**
 * @brief Derives a coarse daylight phase for a photo from its location and time.
 *
 * Queries the public sunrise-sunset.org API for the sun event times at the
 * photo's coordinates and classifies the capture hour into a phase such as
 * "Morning", "Noon", "Sunset" or "Night".
 */
class DayLightClass : public QObject
{
    Q_OBJECT
public:
    explicit DayLightClass(QObject *parent = 0);

    /**
     * @brief Classify the daylight phase at a location and time.
     * @param map_lat  Latitude in decimal degrees.
     * @param map_long Longitude in decimal degrees.
     * @param p_date   Capture timestamp in EXIF form "YYYY:MM:DD HH:MM:SS".
     * @return One of Sunrise/Morning/Noon/Afternoon/Sunset/Dusk/Night, or
     *         "N/A" if the request fails. Blocks until the HTTP call returns.
     */
    QString getDayLight(double map_lat, double map_long, string p_date);

    /// Reformat an EXIF "YYYY:MM:DD HH:MM:SS" string to "YYYY-MM-DD:HH".
    string convertDate(string org_date);

signals:

public slots:
};

#endif // DAYLIGHTCLASS_H
