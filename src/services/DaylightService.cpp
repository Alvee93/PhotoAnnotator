#include "services/DaylightService.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QUrl>

#include "app/AppConfig.h"
#include "net/HttpClient.h"

namespace pa::services {

QString DaylightService::classify(double latitude, double longitude,
                                  const QString &exifDateTime) const
{
    // A valid EXIF timestamp is "YYYY:MM:DD HH:MM:SS" (19 chars) and the
    // coordinates must be non-zero. Otherwise there is nothing to classify.
    const std::string p_date = exifDateTime.toStdString();
    if (latitude == 0 || longitude == 0 || p_date.length() < 19) {
        return QStringLiteral("N/A");
    }

    // Normalise the timestamp, then split out the date (for the API query) and
    // the capture hour (bucketed into a phase once the sun times are known).
    const std::string convDate = convertDate(p_date);
    const std::string dateOnly = convDate.substr(0, 10);
    const std::string hourText = convDate.substr(11, 2);

    const QUrl url(QStringLiteral("https://api.sunrise-sunset.org/json?lat=%1&lng=%2&date=%3&formatted=0")
                       .arg(QString::number(latitude))
                       .arg(QString::number(longitude))
                       .arg(QString::fromStdString(dateOnly)));

    const net::HttpResponse response = net::HttpClient::get(url);
    if (!response.ok) {
        qWarning() << "daylight_status fetch failure =" << response.errorString;
        return QStringLiteral("N/A");
    }

    const QJsonObject root    = QJsonDocument::fromJson(response.body).object();
    const QJsonObject results = root.value("results").toObject();

    // The API reports event times in UTC (formatted=0). We take just the hour
    // field and shift it into local time by the fixed UTC offset assumed
    // throughout the app; results are only correct for that region.
    const int offset = app::AppConfig::utcOffsetHours();
    const int sunriseHour = std::stoi(results.value("sunrise").toString().toStdString().substr(11, 2)) - (12 + offset);
    const int sunsetHour  = std::stoi(results.value("sunset").toString().toStdString().substr(11, 2)) + (0 + offset);
    const int noonHour    = std::stoi(results.value("solar_noon").toString().toStdString().substr(11, 2)) + (0 + offset);

    const int captureHour = std::stoi(hourText);

    if (captureHour == sunriseHour)                                      return QStringLiteral("Sunrise");
    if (captureHour > sunriseHour && captureHour < noonHour)             return QStringLiteral("Morning");
    if (captureHour >= noonHour && captureHour < (sunsetHour - 3))       return QStringLiteral("Noon");
    if (captureHour >= (sunsetHour - 3) && captureHour < sunsetHour)     return QStringLiteral("Afternoon");
    if (captureHour == sunsetHour)                                       return QStringLiteral("Sunset");
    if (captureHour > sunsetHour && captureHour < sunsetHour + 2)        return QStringLiteral("Dusk");
    return QStringLiteral("Night");
}

std::string DaylightService::convertDate(const std::string &exifDateTime)
{
    // EXIF dates use ':' separators ("YYYY:MM:DD HH:MM:SS"); slice the fields by
    // fixed offset and re-emit as "YYYY-MM-DD:HH".
    const std::string year  = exifDateTime.substr(0, 4);
    const std::string month = exifDateTime.substr(5, 2);
    const std::string day   = exifDateTime.substr(8, 2);
    const std::string hour  = exifDateTime.substr(11, 2);
    return year + "-" + month + "-" + day + ":" + hour;
}

} // namespace pa::services
