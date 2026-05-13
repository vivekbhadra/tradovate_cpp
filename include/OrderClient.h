#pragma once
#include "AuthManager.h"
#include <string>
#include <nlohmann/json.hpp>
#include <cpr/cpr.h>

// ── Result returned by every place-order call ─────────────────────────────────
struct OrderResult {
    bool        success       = false;
    int         orderId       = 0;
    std::string failureReason;
    std::string failureText;
};

// ── Parameters for POST /order/placeorder ────────────────────────────────────
// Required fields: action, symbol, orderQty, orderType
// Optional fields: set only what your order type needs
//
// orderType           price      stopPrice   pegDifference
// ─────────────────   ─────────  ──────────  ─────────────
// Market              —          —           —
// Limit               required   —           —
// Stop                —          required    —
// StopLimit           required   required    —
// MIT                 required   —           —
// QTS                 —          —           —
// TrailingStop        —          —           required
// TrailingStopLimit   required   —           required
//
struct OrderParams {
    // ── Required ──────────────────────────────────────────────────────────────
    std::string action;       // "Buy" or "Sell"
    std::string symbol;       // e.g. "MYMM1"
    int         orderQty  = 0;
    std::string orderType;    // see table above

    // ── Account (optional — server infers from token if omitted) ──────────────
    std::string accountSpec;
    int         accountId     = 0;

    // ── Pricing ───────────────────────────────────────────────────────────────
    double      price         = 0.0;  // Limit, StopLimit, MIT, TrailingStopLimit
    double      stopPrice     = 0.0;  // Stop, StopLimit
    double      pegDifference = 0.0;  // TrailingStop, TrailingStopLimit
    int         maxShow       = 0;    // iceberg qty

    // ── Timing ────────────────────────────────────────────────────────────────
    std::string timeInForce;          // "Day" "GTC" "GTD" "FOK" "IOC"
    std::string expireTime;           // ISO 8601 — required with GTD

    // ── Misc ──────────────────────────────────────────────────────────────────
    std::string text;
    std::string activationTime;
    std::string customTag50;
    bool        isAutomated = true;   // must be true for algo orders
};

// ── Order client ─────────────────────────────────────────────────────────────
class OrderClient {
public:
    explicit OrderClient(const std::string& baseUrl, AuthManager& auth);

    // Place any order type using OrderParams (recommended)
    OrderResult placeOrder(const OrderParams& params);

    // Convenience wrappers matching Tradovate JS documentation examples
    OrderResult placeMarketOrder(const std::string& accountSpec,
                                 int                accountId,
                                 const std::string& action,
                                 const std::string& symbol,
                                 int                qty);

    OrderResult placeLimitOrder(const std::string& accountSpec,
                                int                accountId,
                                const std::string& action,
                                const std::string& symbol,
                                int                qty,
                                double             price);

    OrderResult placeStopOrder(const std::string& accountSpec,
                               int                accountId,
                               const std::string& action,
                               const std::string& symbol,
                               int                qty,
                               double             stopPrice);

    OrderResult placeStopLimitOrder(const std::string& accountSpec,
                                    int                accountId,
                                    const std::string& action,
                                    const std::string& symbol,
                                    int                qty,
                                    double             price,
                                    double             stopPrice);

    OrderResult placeTrailingStopOrder(const std::string& accountSpec,
                                       int                accountId,
                                       const std::string& action,
                                       const std::string& symbol,
                                       int                qty,
                                       double             pegDifference);

    // Cancel an existing order
    bool cancelOrder(int orderId);

    // Modify an existing order
    bool modifyOrder(int                orderId,
                     int                newQty,
                     const std::string& orderType,
                     double             newPrice     = 0.0,
                     double             newStopPrice = 0.0);

private:
    std::string  m_baseUrl;
    AuthManager& m_auth;

    OrderResult postOrder(const nlohmann::json& body);
    cpr::Header authHeader() const;
};
