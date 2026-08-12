#pragma once

#include <QByteArray>
#include <QList>
#include <QPair>
#include <QString>
#include <QUrl>

namespace pa::net {

/**
 * @brief Result of a blocking HTTP request.
 *
 * @c ok mirrors QNetworkReply::NoError; @c body is the raw response payload and
 * @c errorString carries the reply's error text when @c ok is false.
 */
struct HttpResponse {
    bool       ok = false;
    QByteArray body;
    QString    errorString;
};

/// One raw request header as a (name, value) pair.
using RawHeader  = QPair<QByteArray, QByteArray>;
using RawHeaders = QList<RawHeader>;

/**
 * @brief Minimal synchronous HTTP helper.
 *
 * Each annotation service (daylight, weather, geocoding, calendar) previously
 * hand-rolled the same idiom: spin up a QNetworkAccessManager, connect its
 * finished() signal to a local QEventLoop, fire the request and block in
 * exec() until it returned. That ~15-line block was copy-pasted five times.
 *
 * HttpClient collapses it into two calls. The blocking-on-the-GUI-thread
 * behaviour is intentionally preserved (it is what the callers expect); this is
 * a de-duplication, not a behavioural change. A future migration to async
 * requests would replace this single class rather than five call sites.
 */
class HttpClient {
public:
    /// Perform a blocking GET, optionally with extra raw request headers.
    static HttpResponse get(const QUrl &url, const RawHeaders &headers = {});

    /// Perform a blocking POST of @p body as application/x-www-form-urlencoded.
    static HttpResponse postForm(const QUrl &url, const QByteArray &body);
};

} // namespace pa::net
