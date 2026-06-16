#ifndef GCALENDAR_H
#define GCALENDAR_H

// Qt includes
#include <QDebug>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QEventLoop>
//includes for json parsing
#include <QFile>
#include <QByteArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QJsonArray>

#include <QLoggingCategory> // this is for disabling the ssl certificate warnings
#include <QObject>
#include <QUrl>
#include <QNetworkAccessManager>
#include <QString>
#include <iostream>

/**
 * @brief Reads the user's Google Calendar to label a photo with the day's event.
 *
 * Implements the OAuth 2.0 "device" flow, intended to be driven in order:
 *   1. gLogin()         - request a device/user code pair; show the user code.
 *   2. (user authorises the app at google.com/device)
 *   3. getAccessToken() - exchange the device code for an access token.
 *   4. getEvent(date)   - query the calendar with that token.
 *
 * The device code, user code and access token are held in file-scope globals in
 * gcalendar.cpp and shared across these calls.
 */
class GCalendar
{
public:
    GCalendar();

    /// Step 1: start device authorisation. @return the user code to type at
    /// google.com/device (empty on failure).
    QString gLogin();

    /// Step 3: poll the token endpoint and cache the access token. Must run
    /// after the user has authorised the device code from gLogin().
    void getAccessToken();

    /// Step 4: return the summary of the first calendar event on @p date
    /// ("YYYY-MM-DD"), or "N/A" if none/empty/invalid. Blocks on the HTTP call.
    QString getEvent(QString date);
};

#endif // GCALENDAR_H
