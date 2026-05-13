/**
 * @file    OrderClient.cpp
 * @brief   Implementation of OrderClient — Tradovate order placement.
 */

#include "OrderClient.h"
#include <cpr/cpr.h>
#include <nlohmann/json.hpp>
#include <iostream>

using json = nlohmann::json;

// ── Constructor ───────────────────────────────────────────────────────────────

OrderClient::OrderClient(const std::string& baseUrl, AuthManager& auth)
    : m_baseUrl(baseUrl)
    , m_auth(auth)
{
}

// ── Private helpers ───────────────────────────────────────────────────────────
// Builds the standard auth header for all requests.
// Equivalent of JS: { 'Accept': 'application/json', 'Authorization': `Bearer ${token}` }
// Note: we also include 'Content-Type' here since all our requests have JSON bodies.
cpr::Header OrderClient::BuildAuthHeader() const
{
    // Equivalent of JS headers:
    // { 'Accept': 'application/json', 'Authorization': `Bearer ${token}` }
    return cpr::Header{
        {"Accept",        "application/json"},
        {"Authorization", "Bearer " + m_auth.GetAccessToken()},
        {"Content-Type",  "application/json"}
    };
}

// ── Order placement ──────────────────────────────────────────────────────────
// PostOrder is the core function that sends the HTTP request. 
// PlaceOrder and the convenience wrappers build the JSON body and call PostOrder.
OrderResult OrderClient::PostOrder(const json& body)
{
    // Renew token if within 15 minutes of expiry
    m_auth.RenewIfNeeded();

    // Equivalent of JS: await fetch(URL + '/order/placeorder', { method:'POST', ... })
    auto response = cpr::Post(
        cpr::Url{m_baseUrl + "/order/placeorder"},
        BuildAuthHeader(),
        cpr::Body{body.dump()}  // body.dump() = JSON.stringify(body)
    );

    OrderResult result;

    if (response.status_code != 200)
    {
        result.FailureReason = "HTTP " + std::to_string(response.status_code);
        result.FailureText   = response.text;
        std::cerr << "[OrderClient] HTTP error: " << result.FailureReason
                  << " - " << result.FailureText << std::endl;
        return result;
    }

    try
    {
        // Equivalent of JS: const json = await response.json()
        json j = json::parse(response.text);

        if (j.contains("failureReason"))
        {
            result.FailureReason = j["failureReason"].get<std::string>();
            result.FailureText   = j.value("failureText", "");
            std::cerr << "[OrderClient] Order rejected: " << result.FailureReason
                      << " - " << result.FailureText << std::endl;
            return result;
        }

        result.Success = true;
        result.OrderId = j["orderId"].get<int>();
        std::cout << "[OrderClient] Order placed. OrderId=" << result.OrderId << std::endl;
    }
    catch (const std::exception& e)
    {
        result.FailureText = e.what();
        std::cerr << "[OrderClient] Parse error: " << e.what() << std::endl;
    }

    return result;
}

// ── Generic PlaceOrder ────────────────────────────────────────────────────────
// This is the main function that all order placements go through. 
// It takes a fully specified OrderParams struct, builds the JSON body 
// according to the Tradovate spec (only including fields that are set), 
// and sends the request.
OrderResult OrderClient::PlaceOrder(const OrderParams& p)
{
    // Build JSON body — only include fields that are explicitly set.
    // Mirrors the JS body object: const body = { action, symbol, orderQty, ... }
    json body = {
        {"action",      p.Action},
        {"symbol",      p.Symbol},
        {"orderQty",    p.OrderQty},
        {"orderType",   p.OrderType},
        {"isAutomated", p.IsAutomated}
    };

    // Account — optional per spec
    if (!p.AccountSpec.empty()) body["accountSpec"] = p.AccountSpec;
    if (p.AccountId > 0)        body["accountId"]   = p.AccountId;

    // Pricing — include only what the order type requires
    if (p.Price         > 0.0)  body["price"]        = p.Price;
    if (p.StopPrice     > 0.0)  body["stopPrice"]    = p.StopPrice;
    if (p.PegDifference != 0.0) body["pegDifference"]= p.PegDifference;
    if (p.MaxShow       > 0)    body["maxShow"]      = p.MaxShow;

    // Timing
    if (!p.TimeInForce.empty()) body["timeInForce"]   = p.TimeInForce;
    if (!p.ExpireTime.empty())  body["expireTime"]    = p.ExpireTime;

    // Misc
    if (!p.Text.empty())            body["text"]           = p.Text;
    if (!p.ActivationTime.empty())  body["activationTime"] = p.ActivationTime;
    if (!p.CustomTag50.empty())     body["customTag50"]    = p.CustomTag50;

    return PostOrder(body);
}

// ── Convenience wrappers ──────────────────────────────────────────────────────
// These functions provide a simpler interface for common order types, 
// so the caller doesn't have to fill in all the OrderParams fields every time.
OrderResult OrderClient::PlaceMarketOrder(const std::string& accountSpec,
                                           int                accountId,
                                           const std::string& action,
                                           const std::string& symbol,
                                           int                qty)
{
    OrderParams p;
    p.AccountSpec = accountSpec;
    p.AccountId   = accountId;
    p.Action      = action;
    p.Symbol      = symbol;
    p.OrderQty    = qty;
    p.OrderType   = "Market";
    return PlaceOrder(p);
}
// Note: the other convenience wrappers (PlaceLimitOrder, PlaceStopOrder, etc.) are similar. 
// They just set different fields in OrderParams before calling PlaceOrder.
OrderResult OrderClient::PlaceLimitOrder(const std::string& accountSpec,
                                          int                accountId,
                                          const std::string& action,
                                          const std::string& symbol,
                                          int                qty,
                                          double             price)
{
    OrderParams p;
    p.AccountSpec = accountSpec;
    p.AccountId   = accountId;
    p.Action      = action;
    p.Symbol      = symbol;
    p.OrderQty    = qty;
    p.OrderType   = "Limit";
    p.Price       = price;
    return PlaceOrder(p);
}

// The Stop, StopLimit, and TrailingStop wrappers follow the same pattern,
// setting the appropriate fields in OrderParams before calling PlaceOrder.
OrderResult OrderClient::PlaceStopOrder(const std::string& accountSpec,
                                         int                accountId,
                                         const std::string& action,
                                         const std::string& symbol,
                                         int                qty,
                                         double             stopPrice)
{
    OrderParams p;
    p.AccountSpec = accountSpec;
    p.AccountId   = accountId;
    p.Action      = action;
    p.Symbol      = symbol;
    p.OrderQty    = qty;
    p.OrderType   = "Stop";
    p.StopPrice   = stopPrice;
    return PlaceOrder(p);
}

// Note: StopLimit has both a price and a stopPrice, since it triggers 
// on the stopPrice but places a limit order at the price.
OrderResult OrderClient::PlaceStopLimitOrder(const std::string& accountSpec,
                                              int                accountId,
                                              const std::string& action,
                                              const std::string& symbol,
                                              int                qty,
                                              double             price,
                                              double             stopPrice)
{
    OrderParams p;
    p.AccountSpec = accountSpec;
    p.AccountId   = accountId;
    p.Action      = action;
    p.Symbol      = symbol;
    p.OrderQty    = qty;
    p.OrderType   = "StopLimit";
    p.Price       = price;
    p.StopPrice   = stopPrice;
    return PlaceOrder(p);
}

// TrailingStop has a pegDifference instead of a price or stopPrice, 
// since it dynamically adjusts based on market price movements.
OrderResult OrderClient::PlaceTrailingStopOrder(const std::string& accountSpec,
                                                 int                accountId,
                                                 const std::string& action,
                                                 const std::string& symbol,
                                                 int                qty,
                                                 double             pegDifference)
{
    OrderParams p;
    p.AccountSpec    = accountSpec;
    p.AccountId      = accountId;
    p.Action         = action;
    p.Symbol         = symbol;
    p.OrderQty       = qty;
    p.OrderType      = "TrailingStop";
    p.PegDifference  = pegDifference;
    return PlaceOrder(p);
}

// ── Cancel ────────────────────────────────────────────────────────────────────
// CancelOrder sends a cancellation request for the given order ID.
bool OrderClient::CancelOrder(int orderId)
{
    m_auth.RenewIfNeeded();

    json body = {
        {"orderId",     orderId},
        {"isAutomated", true}
    };

    auto response = cpr::Post(
        cpr::Url{m_baseUrl + "/order/cancelorder"},
        BuildAuthHeader(),
        cpr::Body{body.dump()}
    );

    if (response.status_code == 200)
    {
        std::cout << "[OrderClient] Order " << orderId << " cancelled." << std::endl;
        return true;
    }

    std::cerr << "[OrderClient] Cancel failed. HTTP " << response.status_code
              << " - " << response.text << std::endl;
    return false;
}

// ── Modify ────────────────────────────────────────────────────────────────────
// ModifyOrder sends a modification request for the given order ID, with new parameters.
bool OrderClient::ModifyOrder(int                orderId,
                               int                newQty,
                               const std::string& orderType,
                               double             newPrice,
                               double             newStopPrice)
{
    m_auth.RenewIfNeeded();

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
        BuildAuthHeader(),
        cpr::Body{body.dump()}
    );

    if (response.status_code == 200)
    {
        std::cout << "[OrderClient] Order " << orderId << " modified." << std::endl;
        return true;
    }

    std::cerr << "[OrderClient] Modify failed. HTTP " << response.status_code
              << " - " << response.text << std::endl;
    return false;
}
