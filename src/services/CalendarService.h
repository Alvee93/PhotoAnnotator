#pragma once

#include <QString>

namespace pa::services {

/**
 * @brief Reads the user's Google Calendar to label a photo with the day's event.
 *
 * Implements the OAuth 2.0 "device" flow, driven in order:
 *   1. requestDeviceCode()  - request a device/user code pair; show the user code.
 *   2. (user authorises the app at google.com/device)
 *   3. fetchAccessToken()   - exchange the device code for an access token.
 *   4. eventOn(date)        - query the calendar with that token.
 *
 * The device code, user code and access token were previously file-scope
 * globals in gcalendar.cpp; they are now private members of this object, which
 * is the natural owner of the per-session flow state.
 */
class CalendarService {
public:
    CalendarService() = default;

    /// Step 1: start device authorisation. @return the user code to type at
    /// google.com/device (empty on failure).
    QString requestDeviceCode();

    /// Step 3: exchange the device code for an access token and cache it.
    ///
    /// Issue #18 (preserved): this performs a single token request and does not
    /// poll while the user completes authorisation, so it only succeeds if the
    /// user has already approved by the time it runs.
    void fetchAccessToken();

    /// Step 4: summary of the first calendar event on @p date ("YYYY-MM-DD"),
    /// or "N/A" if none / empty / invalid. Blocks on the HTTP call.
    QString eventOn(const QString &date);

private:
    QString m_deviceCode;  ///< from requestDeviceCode(), redeemed by fetchAccessToken()
    QString m_userCode;    ///< code the user enters at google.com/device
    QString m_accessToken; ///< bearer token cached by fetchAccessToken()
};

} // namespace pa::services
