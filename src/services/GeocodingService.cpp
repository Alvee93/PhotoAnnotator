#include "services/GeocodingService.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QUrl>

#include <iomanip>
#include <sstream>

#include "app/AppConfig.h"
#include "net/HttpClient.h"

namespace pa::services {

namespace {
/// Format a coordinate with 15 fixed decimals so no precision is lost in the
/// URL (QString::number / default stream formatting would round it).
std::string fixedPrecision(double value)
{
    std::ostringstream stream;
    stream << std::fixed << std::setprecision(15) << value;
    return stream.str();
}
} // namespace

QString GeocodingService::reverseGeocode(double latitude, double longitude) const
{
    if (latitude == 0 || longitude == 0) {
        return QStringLiteral("N/A");
    }

    const QUrl url(QStringLiteral("https://maps.googleapis.com/maps/api/geocode/json?"
                                  "latlng=%1,%2&result_type=administrative_area_level_2&key=%3")
                       .arg(QString::fromStdString(fixedPrecision(latitude)))
                       .arg(QString::fromStdString(fixedPrecision(longitude)))
                       .arg(app::AppConfig::geocodingApiKey()));

    const net::HttpResponse response = net::HttpClient::get(url);
    if (!response.ok) {
        qWarning() << "Address fetch failure =" << response.errorString;
        return QStringLiteral("N/A");
    }

    const QJsonObject root    = QJsonDocument::fromJson(response.body).object();
    const QJsonArray  results = root.value("results").toArray();
    return results.at(0).toObject().value("formatted_address").toString();
}

} // namespace pa::services
