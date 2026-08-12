#include "services/WeatherService.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QUrl>

#include "app/AppConfig.h"
#include "net/HttpClient.h"

namespace pa::services {

QString WeatherService::describe(double latitude, double longitude,
                                 const QString &exifDateTime) const
{
    const std::string p_date = exifDateTime.toStdString();
    if (latitude == 0 || longitude == 0 || p_date.length() < 19) {
        return QStringLiteral("N/A");
    }

    // convertDate() returns the start and end timestamps concatenated, the
    // start always a fixed-width 13-char "YYYY-MM-DD:HH"; split them by offset.
    const std::string convDate = convertDate(p_date);
    const std::string startDate = convDate.substr(0, 13);
    const std::string endDate   = convDate.substr(13, 13);

    const QUrl url(QStringLiteral("https://api.weatherbit.io/v1.0/history/hourly?"
                                  "lat=%1&lon=%2&start_date=%3&end_date=%4&key=%5")
                       .arg(QString::number(latitude))
                       .arg(QString::number(longitude))
                       .arg(QString::fromStdString(startDate))
                       .arg(QString::fromStdString(endDate))
                       .arg(app::AppConfig::weatherApiKey()));

    const net::HttpResponse response = net::HttpClient::get(url);
    if (!response.ok) {
        qWarning() << "weather data fetch failure =" << response.errorString;
        return QStringLiteral("N/A");
    }

    const QJsonObject root  = QJsonDocument::fromJson(response.body).object();
    const QJsonValue  data  = root.value("data");
    if ((!data.isNull() || data != "") && !data.toArray().isEmpty()) {
        const QJsonObject first   = data.toArray().at(0).toObject();
        const QJsonObject weather = first.value("weather").toObject();
        return weather.value("description").toString();
    }
    return QStringLiteral("Sorry, too early date found on image for forecasting.");
}

std::string WeatherService::convertDate(const std::string &exifDateTime)
{
    const std::string year  = exifDateTime.substr(0, 4);
    const std::string month = exifDateTime.substr(5, 2);
    const std::string day   = exifDateTime.substr(8, 2);
    const std::string hour  = exifDateTime.substr(11, 2);

    const std::string start = year + "-" + month + "-" + day + ":" + hour;

    // Issue #19 (preserved): not zero-padded, and may exceed hour 23.
    int hourInt = std::stoi(hour);
    ++hourInt;
    const std::string end = year + "-" + month + "-" + day + ":" + std::to_string(hourInt);

    return start + end;
}

} // namespace pa::services
