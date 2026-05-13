#pragma once
#include <string>
#include <chrono>
#include <mutex>

class AuthManager {
public:
    explicit AuthManager(const std::string& baseUrl);

    bool login(const std::string& username,
               const std::string& password,
               const std::string& appId,
               const std::string& appVersion,
               const std::string& cid,
               const std::string& sec);

    std::string getAccessToken();
    bool renewIfNeeded();
    bool isLoggedIn() const;

private:
    std::string m_baseUrl;
    std::string m_accessToken;
    std::chrono::steady_clock::time_point m_tokenTime;
    mutable std::mutex m_mutex;

    static constexpr int TOKEN_LIFETIME_MINUTES = 90;
    static constexpr int RENEW_BEFORE_MINUTES   = 15;
};
