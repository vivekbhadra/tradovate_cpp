/**
 * @file    AuthManager.cpp
 * @brief   Implementation of AuthManager — Tradovate API token management.
 */

#include "AuthManager.h"
#include <cpr/cpr.h>
#include <nlohmann/json.hpp>
#include <iostream>

using json = nlohmann::json;

// ── Constructor ───────────────────────────────────────────────────────────────

AuthManager::AuthManager(const std::string& baseUrl)
    : m_baseUrl(baseUrl)
{
}

// ── Public methods ────────────────────────────────────────────────────────────

bool AuthManager::Login(const std::string& username,
                        const std::string& password,
                        const std::string& appId,
                        const std::string& appVersion,
                        const std::string& cid,
                        const std::string& sec)
{
    // Build credentials body — mirrors the JS credentials object:
    // const credentials = { name, password, appId, appVersion, cid, sec }
    json credentials = {
        {"name",       username},
        {"password",   password},
        {"appId",      appId},
        {"appVersion", appVersion},
        {"cid",        cid},
        {"sec",        sec}
    };

    // POST /auth/accesstokenrequest — equivalent of JS fetch()
    auto response = cpr::Post(
        cpr::Url{m_baseUrl + "/auth/accesstokenrequest"},
        cpr::Header{{"Content-Type", "application/json"}},
        cpr::Body{credentials.dump()}
    );

    if (response.status_code != 200)
    {
        std::cerr << "[AuthManager] Login failed. HTTP "
                  << response.status_code << " - " << response.text << std::endl;
        return false;
    }

    try
    {
        // Equivalent of: const { accessToken } = await response.json()
        json result = json::parse(response.text);

        if (result.contains("errorText"))
        {
            std::cerr << "[AuthManager] Login error: "
                      << result["errorText"] << std::endl;
            return false;
        }

        std::lock_guard<std::mutex> lock(m_mutex);
        m_accessToken = result["accessToken"].get<std::string>();
        m_tokenTime   = std::chrono::steady_clock::now();

        std::cout << "[AuthManager] Login successful." << std::endl;
        return true;
    }
    catch (const std::exception& e)
    {
        std::cerr << "[AuthManager] Failed to parse login response: "
                  << e.what() << std::endl;
        return false;
    }
}

std::string AuthManager::GetAccessToken() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_accessToken;
}

bool AuthManager::IsLoggedIn() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return !m_accessToken.empty();
}

bool AuthManager::RenewIfNeeded()
{
    using namespace std::chrono;

    auto now     = steady_clock::now();
    auto elapsed = duration_cast<minutes>(now - m_tokenTime).count();
    int  renewAt = TokenLifetimeMinutes - RenewBeforeMinutes;

    if (elapsed < renewAt)
    {
        return true; // Token still fresh — nothing to do
    }

    std::cout << "[AuthManager] Renewing access token..." << std::endl;

    // GET /auth/renewaccesstoken — extends session without creating a new one
    auto response = cpr::Get(
        cpr::Url{m_baseUrl + "/auth/renewaccesstoken"},
        cpr::Header{{"Authorization", "Bearer " + m_accessToken}}
    );

    if (response.status_code != 200)
    {
        std::cerr << "[AuthManager] Token renewal failed. HTTP "
                  << response.status_code << std::endl;
        return false;
    }

    try
    {
        json result = json::parse(response.text);

        std::lock_guard<std::mutex> lock(m_mutex);
        m_accessToken = result["accessToken"].get<std::string>();
        m_tokenTime   = steady_clock::now();

        std::cout << "[AuthManager] Token renewed successfully." << std::endl;
        return true;
    }
    catch (const std::exception& e)
    {
        std::cerr << "[AuthManager] Failed to parse renewal response: "
                  << e.what() << std::endl;
        return false;
    }
}
