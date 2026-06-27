#include "gcalendar.h"

using namespace std;

// OAuth credentials and per-session flow state, shared across the GCalendar
// methods. The "_client_id_"/"_client_secret_" placeholders must be replaced
// with real OAuth client credentials for the calendar integration to work.
QString client_id="_client_id_";
QString client_secret="_client_secret_";
QString device_code;        // device code from gLogin(), redeemed by getAccessToken()
QString user_code;          // code the user enters at google.com/device
QString grant_type = "http://oauth.net/grant_type/device/1.0";   // OAuth device grant
QString access_token;       // bearer token cached by getAccessToken()

/** @brief Construct the GCalendar object. */
GCalendar::GCalendar()
{

}

/**
 * @brief Start OAuth 2.0 device authorisation — Step 1.
 *
 * Posts to Google's device-code endpoint and caches the returned device_code
 * and user_code in file-scope globals for use by getAccessToken().
 * @return The user_code to display to the user (entered at google.com/device),
 *         or an empty string on failure.
 */
QString GCalendar::gLogin()
{
    // Just to ignore the logged ssl warnings
    QLoggingCategory::setFilterRules("qt.network.ssl.w arning=false");

    // Create custom temporary event loop on stack
    QEventLoop eventLoop;

    // "quit()" the event-loop, when the network request "finished()"
    QNetworkAccessManager mgr;
    QObject::connect(&mgr, SIGNAL(finished(QNetworkReply*)), &eventLoop, SLOT(quit()));

    // The HTTP request
    QUrl device_url = QString("https://accounts.google.com/o/oauth2/device/code");
    //QUrl device_url = QUrl::fromPercentEncoding(":set -u https://accounts.google.com/o/oauth2/device/code content.headers.user_agent 'Mozilla/5.0 (X11; Linux x86_64; rv:57.0) Gecko/20100101 Firefox/57.0'");
    QNetworkRequest networkRequest(device_url);
    networkRequest.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");

    QString scope_url =  "https://www.googleapis.com/auth/calendar.readonly";
    QString content = QString("client_id=%1&scope=%2")
            .arg(client_id)
            .arg(scope_url);

    QNetworkReply *addr_reply = mgr.post(networkRequest, content.toUtf8());
    eventLoop.exec(); // blocks stack until "finished()" has been called

    if (addr_reply->error() == QNetworkReply::NoError) {

        QByteArray jsonData = addr_reply->readAll();

        QJsonDocument document = QJsonDocument::fromJson(jsonData);

        device_code = document.object().value("device_code").toString();
        user_code = document.object().value("user_code").toString();
    }
    else {
        //failure
        qDebug() << "Failure: " <<addr_reply->errorString();

        QByteArray jsonData = addr_reply->readAll();

        QJsonDocument document = QJsonDocument::fromJson(jsonData);
        qDebug() << "document: " << document;
    }
    eventLoop.quit();
    return user_code;
}

/**
 * @brief Exchange the cached device code for an OAuth access token — Step 3.
 *
 * Polls Google's token endpoint with the device_code obtained from gLogin()
 * and stores the resulting bearer token in the access_token global.
 * Must be called after the user has completed device authorisation.
 */
void GCalendar::getAccessToken()
{
    // Just to ignore the logged ssl warnings
    QLoggingCategory::setFilterRules("qt.network.ssl.w arning=false");

    // Create custom temporary event loop on stack
    QEventLoop eventLoop;

    // "quit()" the event-loop, when the network request "finished()"
    QNetworkAccessManager mgr;
    QObject::connect(&mgr, SIGNAL(finished(QNetworkReply*)), &eventLoop, SLOT(quit()));

    // The HTTP request
    QUrl token_url = QString("https://www.googleapis.com/oauth2/v4/token");
    QNetworkRequest networkRequest(token_url);
    networkRequest.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");

    QString content = QString("client_id=%1&client_secret=%2&code=%3&grant_type=%4")
            .arg(client_id)
            .arg(client_secret)
            .arg(device_code)
            .arg(grant_type);

    QNetworkReply *addr_reply = mgr.post(networkRequest, content.toUtf8());
    // Blocks stack until "finished()" has been called
    eventLoop.exec();

    if (addr_reply->error() == QNetworkReply::NoError) {

        QByteArray jsonData = addr_reply->readAll();

        QJsonDocument document = QJsonDocument::fromJson(jsonData);

        access_token = document.object().value("access_token").toString();
    }
    else {
        //failure
        qDebug() << "Failure" <<addr_reply->errorString();
    }
    eventLoop.quit();
}

/**
 * @brief Return the first calendar event summary for the given date — Step 4.
 * @param date Date in "YYYY-MM-DD" format.
 * @return Summary of the first event on that day, or "N/A" if there are no
 *         events, the date is invalid/empty, or the request fails. Blocks
 *         until the HTTP call returns.
 */
QString GCalendar::getEvent(QString date)
{
    // Validate if date is present.
    if(date == "N/A" || date.isEmpty())
    {
        return "N/A";
    }

    QString event_name;
    // Just to ignore the logged ssl warnings
    QLoggingCategory::setFilterRules("qt.network.ssl.w arning=false");

    // Create custom temporary event loop on stack
    QEventLoop eventLoop;

    // "quit()" the event-loop, when the network request "finished()"
    QNetworkAccessManager mgr;
    QObject::connect(&mgr, SIGNAL(finished(QNetworkReply*)), &eventLoop, SLOT(quit()));

    // Query the primary calendar for events spanning the whole given day.
    // The percent-encoded bounds are 00:00:00 and 23:59:59 at a fixed +06:00
    // offset (UTC+06:00 is hard-coded here, matching the rest of the app), and
    // fields=items/summary trims the response to just the event titles.
    QUrl api_endpoint = QString("https://www.googleapis.com/calendar/v3/calendars/primary/events?"
                                    "timeMax=" + date + "T23%3A59%3A59%2B06%3A00&timeMin=" + date + "T00%3A00%3A00%2B06%3A00&fields=items%2Fsummary");
    QNetworkRequest networkRequest(api_endpoint);

    QString prepared_access_token = "Bearer " + access_token;
    networkRequest.setRawHeader("Authorization", prepared_access_token.toUtf8());

    QNetworkReply *addr_reply = mgr.get(networkRequest);
    eventLoop.exec(); // blocks stack until "finished()" has been called

    if (addr_reply->error() == QNetworkReply::NoError) {
        QByteArray jsonData = addr_reply->readAll();

        QJsonDocument document = QJsonDocument::fromJson(jsonData);
        QJsonObject items_object = document.object();
        QJsonValue items_value = items_object.value("items");
        QJsonArray items_array = items_value.toArray();

        if(!items_array.isEmpty()){
            event_name = items_array[0].toObject().value("summary").toString();
        }
        else {
            event_name = "N/A";
        }
    }
    else {
        //failure
        qDebug() << "getEvent Failure = " <<addr_reply->errorString();

        event_name = "N/A";
    }
    eventLoop.quit();
    return event_name;
}
