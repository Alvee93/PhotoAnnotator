#include "gmapclass.h"

using namespace std;

// Google API key. The "_api_key_" placeholder must be replaced with a real
// key.
QString gmap_api_key = "_gmap_api_key_";

/** @brief Construct the GmapClass object with the given parent. */
GmapClass::GmapClass(QObject *parent) : QObject(parent)
{

}

/**
 * @brief Reverse-geocode GPS coordinates into a formatted address.
 * @param map_lat  Latitude in decimal degrees.
 * @param map_long Longitude in decimal degrees.
 * @return The formatted_address of the first API result, or "N/A" on failure.
 *         Blocks until the HTTP call returns.
 */
QString GmapClass::getAddress(double map_lat, double map_long)
{
    // Mandatory validation.
    // A valid map_lat/map_long is not zero. Return "N/A" for those cases.
    if (map_lat == 0 || map_long == 0) {
        return "N/A";
    }

    // Format the coordinates with 15 fixed decimals so no precision is lost in
    // the URL (QString::number / default stream formatting would round them).
    ostringstream streamObj1;
    streamObj1 << fixed;
    streamObj1 << setprecision(15);
    streamObj1 << map_lat;
    string m_lat = streamObj1.str();

    ostringstream streamObj2;
    streamObj2 << fixed;
    streamObj2 << setprecision(15);
    streamObj2 << map_long;
    string m_long = streamObj2.str();

    // This string will hold the address or blank string
    QString addr_qStr;

    // Just to ignore the logged ssl warnings
    QLoggingCategory::setFilterRules("qt.network.ssl.w arning=false");

    // Create custom temporary event loop on stack
    QEventLoop eventLoop;

    // "quit()" the event-loop, when the network request "finished()"
    QNetworkAccessManager mgr;
    QObject::connect(&mgr, SIGNAL(finished(QNetworkReply*)), &eventLoop, SLOT(quit()));

    // The HTTP request. Note: the Google API key should be supplied via external configuration.
    QNetworkRequest req( QUrl( QString("https://maps.googleapis.com/maps/api/geocode/json?latlng="
                                       + QString::fromStdString(m_lat) + "," + QString::fromStdString(m_long)
                                       +"&result_type=administrative_area_level_2"
                                        "&key=" + gmap_api_key)));
    QNetworkReply *addr_reply = mgr.get(req);
    eventLoop.exec(); // blocks stack until "finished()" has been called

    if (addr_reply->error() == QNetworkReply::NoError) {

        QByteArray jsonData = addr_reply->readAll();

        QJsonDocument document = QJsonDocument::fromJson(jsonData);
        QJsonObject object = document.object();

        QJsonValue value = object.value("results");
        QJsonArray array = value.toArray();

        addr_qStr = array[0].toObject().value("formatted_address").toString();
    }
    else {
        //failure
        qDebug() << "Address fetch failure = " <<addr_reply->errorString();
        addr_qStr = "N/A";
    }
    delete addr_reply;
    return addr_qStr;
}
