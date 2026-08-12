#include "net/HttpClient.h"

#include <QEventLoop>
#include <QLoggingCategory>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>

namespace pa::net {

namespace {

/**
 * @brief Run @p request to completion synchronously and return the response.
 *
 * Reproduces the original idiom used by every service: a stack-local
 * QNetworkAccessManager whose finished() signal quits a stack-local QEventLoop,
 * so the call blocks until the reply arrives. @p performRequest issues the
 * actual GET/POST on the manager. The SSL-warning filter rule is set with the
 * same (historically misspelled) category string the originals used, so logging
 * behaviour is byte-for-byte unchanged.
 */
template <typename PerformRequest>
HttpResponse runBlocking(PerformRequest performRequest)
{
    // Preserved verbatim from the originals (note the legacy typo in the
    // category name): suppresses logged SSL warnings.
    QLoggingCategory::setFilterRules("qt.network.ssl.w arning=false");

    QEventLoop eventLoop;
    QNetworkAccessManager manager;
    QObject::connect(&manager, &QNetworkAccessManager::finished,
                     &eventLoop, &QEventLoop::quit);

    QNetworkReply *reply = performRequest(manager);
    eventLoop.exec(); // blocks until finished() fires

    HttpResponse response;
    if (reply->error() == QNetworkReply::NoError) {
        response.ok   = true;
        response.body = reply->readAll();
    } else {
        response.errorString = reply->errorString();
    }
    reply->deleteLater();
    return response;
}

} // namespace

HttpResponse HttpClient::get(const QUrl &url, const RawHeaders &headers)
{
    return runBlocking([&](QNetworkAccessManager &manager) {
        QNetworkRequest request(url);
        for (const RawHeader &header : headers) {
            request.setRawHeader(header.first, header.second);
        }
        return manager.get(request);
    });
}

HttpResponse HttpClient::postForm(const QUrl &url, const QByteArray &body)
{
    return runBlocking([&](QNetworkAccessManager &manager) {
        QNetworkRequest request(url);
        request.setHeader(QNetworkRequest::ContentTypeHeader,
                          "application/x-www-form-urlencoded");
        return manager.post(request, body);
    });
}

} // namespace pa::net
