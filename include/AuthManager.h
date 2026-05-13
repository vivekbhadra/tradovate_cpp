#pragma once
/**
 * @file    AuthManager.h
 * @brief   Manages Tradovate API authentication and token lifecycle.
 *
 * @details Handles the full authentication flow against the Tradovate REST API:
 *          - Initial login via POST /auth/accesstokenrequest
 *          - Automatic token renewal via GET /auth/renewaccesstoken
 *          - Thread-safe token access via std::mutex
 *
 *          Converted from the official Tradovate JavaScript example:
 *          @code{.js}
 *          const response = await fetch(URL + '/auth/accessTokenRequest', {
 *              method: 'POST',
 *              headers: { 'Content-Type': 'application/json' },
 *              body: JSON.stringify(credentials)
 *          })
 *          const { accessToken } = await response.json()
 *          @endcode
 *
 * @author  Tradovate C++ Client
 * @version 2.0
 */

#include <chrono>
#include <mutex>
#include <string>

/**
 * @class   AuthManager
 * @brief   Handles Tradovate API login and access token management.
 *
 * @details Tokens expire after 90 minutes. This class automatically renews
 *          the token at 75 minutes to avoid expiry during active trading.
 *          Maximum 2 concurrent sessions are allowed by Tradovate — do not
 *          create multiple AuthManager instances with the same credentials.
 *
 * @example
 * @code
 *          AuthManager auth("https://demo.tradovateapi.com/v1");
 *          if (auth.Login("user", "pass", "AppId", "1.0", "cid", "sec"))
 *          {
 *              std::string token = auth.GetAccessToken();
 *          }
 * @endcode
 */
class AuthManager
{
public:
    /**
     * @brief   Constructs an AuthManager for the given API base URL.
     * @param   baseUrl  Full base URL, e.g. "https://demo.tradovateapi.com/v1"
     */
    explicit AuthManager(const std::string& baseUrl);

    /**
     * @brief   Authenticates with the Tradovate API and retrieves an access token.
     *
     * @details Calls POST /auth/accesstokenrequest with the provided credentials.
     *          On success, stores the access token internally for use by OrderClient.
     *
     * @param   username    Tradovate account username.
     * @param   password    Tradovate account password.
     * @param   appId       Application identifier registered with Tradovate.
     * @param   appVersion  Application version string, e.g. "1.0".
     * @param   cid         API client ID from the Tradovate API dashboard.
     * @param   sec         API secret from the Tradovate API dashboard.
     *
     * @return  true  if login succeeded and a token was received.
     * @return  false if authentication failed (check stderr for details).
     */
    bool Login(const std::string& username,
               const std::string& password,
               const std::string& appId,
               const std::string& appVersion,
               const std::string& cid,
               const std::string& sec);

    /**
     * @brief   Returns the current access token.
     *
     * @details Thread-safe. Returns an empty string if Login() has not been
     *          called successfully.
     *
     * @return  Bearer token string for use in Authorization headers.
     */
    std::string GetAccessToken() const;

    /**
     * @brief   Renews the access token if it is approaching expiry.
     *
     * @details Calls GET /auth/renewaccesstoken when the token is within
     *          15 minutes of its 90-minute lifetime. Should be called before
     *          every order placement — OrderClient calls this automatically.
     *
     * @return  true  if the token is valid (renewed or not yet due).
     * @return  false if renewal failed.
     */
    bool RenewIfNeeded();

    /**
     * @brief   Returns whether a valid access token is held.
     * @return  true if Login() has succeeded and the token is non-empty.
     */
    bool IsLoggedIn() const;

private:
    std::string                               m_baseUrl;      ///< API base URL
    std::string                               m_accessToken;  ///< Current bearer token
    std::chrono::steady_clock::time_point     m_tokenTime;    ///< Time token was issued
    mutable std::mutex                        m_mutex;        ///< Guards token access

    static constexpr int TokenLifetimeMinutes = 90; ///< Tradovate token lifetime
    static constexpr int RenewBeforeMinutes   = 15; ///< Renew this many minutes before expiry
};
