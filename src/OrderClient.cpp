#include "OrderClient.h"
#include <cpr/cpr.h>
#include <nlohmann/json.hpp>
#include <iostream>

using json = nlohmann::json;

OrderClient::OrderClient(const std::string& baseUrl, AuthManager& auth)
    : m_baseUrl(baseUrl), m_auth(auth) {}

cpr::Header OrderClient::authHeader() const {
    return cpr::Header{
        {"Accept",        "application/json"},
        {"Authorization", "Bearer " + m_auth.getAccessToken()},
        {"Content-Type",  "application/json"}
    };
}

// ── Core HTTP POST — all placeOrder calls go through here ────────────────────
OrderResult OrderClient::postOrder(const json& body) {
    m_auth.renewIfNeeded();

    auto response = cpr::Post(
        cpr::Url{m_baseUrl + "/order/placeorder"},
        authHeader(),
        cpr::Body{body.dump()}
    );

    OrderResult result;

    if (response.status_code != 200) {
        result.failureReason = "HTTP " + std::to_string(response.status_code);
        result.failureText   = response.text;
        std::cerr << "[OrderClient] HTTP error: " << result.failureReason
                  << " - " << result.failureText << std::endl;
        return result;
    }

    try {
        json j = json::parse(response.text);
        if (j.contains("failureReason")) {
            result.failureReason = j["failureReason"].get<std::string>();
            result.failureText   = j.value("failureText", "");
            std::cerr << "[OrderClient] Order rejected: " << result.failureReason
                      << " - " << result.failureText << std::endl;
            return result;
        }
        result.success = true;
        result.orderId = j["orderId"].get<int>();
        std::cout << "[OrderClient] Order placed. orderId=" << result.orderId << std::endl;
    } catch (const std::exception& e) {
        result.failureText = e.what();
        std::cerr << "[OrderClient] Parse error: " << e.what() << std::endl;
    }

    return result;
}

// ── Generic placeOrder using OrderParams ─────────────────────────────────────
OrderResult OrderClient::placeOrder(const OrderParams& p) {
    json body = {
        {"action",      p.action},
        {"symbol",      p.symbol},
        {"orderQty",    p.orderQty},
        {"orderType",   p.orderType},
        {"isAutomated", p.isAutomated}
    };

    // Account
    if (!p.accountSpec.empty()) body["accountSpec"] = p.accountSpec;
    if (p.accountId > 0)        body["accountId"]   = p.accountId;

    // Pricing — only include fields that are set
    if (p.price         > 0.0)  body["price"]         = p.price;
    if (p.stopPrice     > 0.0)  body["stopPrice"]      = p.stopPrice;
    if (p.pegDifference != 0.0) body["pegDifference"]  = p.pegDifference;
    if (p.maxShow       > 0)    body["maxShow"]        = p.maxShow;

    // Timing
    if (!p.timeInForce.empty()) body["timeInForce"]    = p.timeInForce;
    if (!p.expireTime.empty())  body["expireTime"]     = p.expireTime;

    // Misc
    if (!p.text.empty())            body["text"]           = p.text;
    if (!p.activationTime.empty())  body["activationTime"] = p.activationTime;
    if (!p.customTag50.empty())     body["customTag50"]    = p.customTag50;

    return postOrder(body);
}

// ── Convenience wrappers ──────────────────────────────────────────────────────

// Market order — JS: action:"Buy"/"Sell", orderType:"Market"
OrderResult OrderClient::placeMarketOrder(const std::string& accountSpec,
                                           int                accountId,
                                           const std::string& action,
                                           const std::string& symbol,
                                           int                qty)
{
    OrderParams p;
    p.accountSpec = accountSpec;
    p.accountId   = accountId;
    p.action      = action;
    p.symbol      = symbol;
    p.orderQty    = qty;
    p.orderType   = "Market";
    return placeOrder(p);
}

// Limit order — JS: orderType:"Limit", price:35000
OrderResult OrderClient::placeLimitOrder(const std::string& accountSpec,
                                          int                accountId,
                                          const std::string& action,
                                          const std::string& symbol,
                                          int                qty,
                                          double             price)
{
    OrderParams p;
    p.accountSpec = accountSpec;
    p.accountId   = accountId;
    p.action      = action;
    p.symbol      = symbol;
    p.orderQty    = qty;
    p.orderType   = "Limit";
    p.price       = price;
    return placeOrder(p);
}

// Stop order — orderType:"Stop", stopPrice required
OrderResult OrderClient::placeStopOrder(const std::string& accountSpec,
                                         int                accountId,
                                         const std::string& action,
                                         const std::string& symbol,
                                         int                qty,
                                         double             stopPrice)
{
    OrderParams p;
    p.accountSpec = accountSpec;
    p.accountId   = accountId;
    p.action      = action;
    p.symbol      = symbol;
    p.orderQty    = qty;
    p.orderType   = "Stop";
    p.stopPrice   = stopPrice;
    return placeOrder(p);
}

// StopLimit order — orderType:"StopLimit", both price and stopPrice required
OrderResult OrderClient::placeStopLimitOrder(const std::string& accountSpec,
                                              int                accountId,
                                              const std::string& action,
                                              const std::string& symbol,
                                              int                qty,
                                              double             price,
                                              double             stopPrice)
{
    OrderParams p;
    p.accountSpec = accountSpec;
    p.accountId   = accountId;
    p.action      = action;
    p.symbol      = symbol;
    p.orderQty    = qty;
    p.orderType   = "StopLimit";
    p.price       = price;
    p.stopPrice   = stopPrice;
    return placeOrder(p);
}

// TrailingStop order — orderType:"TrailingStop", pegDifference required
OrderResult OrderClient::placeTrailingStopOrder(const std::string& accountSpec,
                                                 int                accountId,
                                                 const std::string& action,
                                                 const std::string& symbol,
                                                 int                qty,
                                                 double             pegDifference)
{
    OrderParams p;
    p.accountSpec    = accountSpec;
    p.accountId      = accountId;
    p.action         = action;
    p.symbol         = symbol;
    p.orderQty       = qty;
    p.orderType      = "TrailingStop";
    p.pegDifference  = pegDifference;
    return placeOrder(p);
}

// ── Cancel ────────────────────────────────────────────────────────────────────
bool OrderClient::cancelOrder(int orderId) {
    m_auth.renewIfNeeded();

    json body = {
        {"orderId",     orderId},
        {"isAutomated", true}
    };

    auto response = cpr::Post(
        cpr::Url{m_baseUrl + "/order/cancelorder"},
        authHeader(),
        cpr::Body{body.dump()}
    );

    if (response.status_code == 200) {
        std::cout << "[OrderClient] Order " << orderId << " cancelled." << std::endl;
        return true;
    }

    std::cerr << "[OrderClient] Cancel failed. HTTP " << response.status_code
              << " - " << response.text << std::endl;
    return false;
}

// ── Modify ────────────────────────────────────────────────────────────────────
bool OrderClient::modifyOrder(int                orderId,
                               int                newQty,
                               const std::string& orderType,
                               double             newPrice,
                               double             newStopPrice)
{
    m_auth.renewIfNeeded();

    json body = {
        {"orderId",     orderId},
        {"orderQty",    newQty},
        {"orderType",   orderType},
        {"isAutomated", true}
    };

    if (newPrice     > 0.0) body["price"]     = newPrice;
    if (newStopPrice > 0.0) body["stopPrice"] = newStopPrice;

    auto response = cpr::Post(
        cpr::Url{m_baseUrl + "/order/modifyorder"},
        authHeader(),
        cpr::Body{body.dump()}
    );

    if (response.status_code == 200) {
        std::cout << "[OrderClient] Order " << orderId << " modified." << std::endl;
        return true;
    }

    std::cerr << "[OrderClient] Modify failed. HTTP " << response.status_code
              << " - " << response.text << std::endl;
    return false;
}
