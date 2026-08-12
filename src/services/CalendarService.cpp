#include "services/CalendarService.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QUrl>
#include <QDebug>

#include "app/AppConfig.h"
#include "net/HttpClient.h"

namespace pa::services {

namespace {
// OAuth device grant type, unchanged from the original.
const QString kGrantType = QStringLiteral("http://oauth.net/grant_type/device/1.0");
const QString kCalendarScope = QStringLiteral("https://www.googleapis.com/auth/calendar.readonly");
} // namespace

QString CalendarService::requestDeviceCode()
{
    const QString content = QStringLiteral("client_id=%1&scope=%2")
                                .arg(app::AppConfig::googleClientId())
                                .arg(kCalendarScope);

    const net::HttpResponse response = net::HttpClient::postForm(
        QUrl(QStringLiteral("https://accounts.google.com/o/oauth2/device/code")),
        content.toUtf8());

    if (response.ok) {
        const QJsonObject root = QJsonDocument::fromJson(response.body).object();
        m_deviceCode = root.value("device_code").toString();
        m_userCode   = root.value("user_code").toString();
    } else {
        qWarning() << "Device-code request failure:" << response.errorString;
    }
    return m_userCode;
}

void CalendarService::fetchAccessToken()
{
    const QString content = QStringLiteral("client_id=%1&client_secret=%2&code=%3&grant_type=%4")
                                .arg(app::AppConfig::googleClientId())
                                .arg(app::AppConfig::googleClientSecret())
                                .arg(m_deviceCode)
                                .arg(kGrantType);

    const net::HttpResponse response = net::HttpClient::postForm(
        QUrl(QStringLiteral("https://www.googleapis.com/oauth2/v4/token")),
        content.toUtf8());

    if (response.ok) {
        const QJsonObject root = QJsonDocument::fromJson(response.body).object();
        m_accessToken = root.value("access_token").toString();
    } else {
        qWarning() << "Access-token request failure:" << response.errorString;
    }
}

QString CalendarService::eventOn(const QString &date)
{
    if (date == QLatin1String("N/A") || date.isEmpty()) {
        return QStringLiteral("N/A");
    }

    // Query the primary calendar for events spanning the whole given day. The
    // percent-encoded bounds are 00:00:00 and 23:59:59 at the fixed +06:00
    // offset assumed throughout the app; fields=items/summary trims the
    // response to just the event titles.
    const QUrl url(QStringLiteral(
        "https://www.googleapis.com/calendar/v3/calendars/primary/events?"
        "timeMax=%1T23%3A59%3A59%2B06%3A00&timeMin=%1T00%3A00%3A00%2B06%3A00&fields=items%2Fsummary")
                       .arg(date));

    const net::RawHeaders headers{
        { QByteArrayLiteral("Authorization"), ("Bearer " + m_accessToken).toUtf8() }
    };

    const net::HttpResponse response = net::HttpClient::get(url, headers);
    if (!response.ok) {
        qWarning() << "eventOn failure =" << response.errorString;
        return QStringLiteral("N/A");
    }

    const QJsonObject root  = QJsonDocument::fromJson(response.body).object();
    const QJsonArray  items = root.value("items").toArray();
    if (!items.isEmpty()) {
        return items.at(0).toObject().value("summary").toString();
    }
    return QStringLiteral("N/A");
}

} // namespace pa::services
