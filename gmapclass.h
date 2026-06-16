#ifndef GMAPCLASS_H
#define GMAPCLASS_H
#include <QApplication>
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

#include <iostream>
#include <string>
#include <sstream>
#include <iomanip>


/**
 * @brief Reverse-geocodes GPS coordinates into a human-readable place name.
 *
 * Wraps the Google Geocoding API, requesting the administrative_area_level_2
 * result type (roughly district/county granularity).
 */
class GmapClass : public QObject
{
    Q_OBJECT
public:
    explicit GmapClass(QObject *parent = 0);

    /**
     * @brief Resolve coordinates to a formatted address.
     * @param map_lat  Latitude in decimal degrees.
     * @param map_long Longitude in decimal degrees.
     * @return The formatted_address of the first result, or "N/A" on failure.
     *         Blocks until the HTTP call returns.
     */
    QString getAddress(double map_lat, double map_long);
    //void showMap(double map_lat, double map_long);

signals:

public slots:
};

#endif // GMAPCLASS_H
