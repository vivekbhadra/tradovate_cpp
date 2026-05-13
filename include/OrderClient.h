#pragma once
/**
 * @file    OrderClient.h
 * @brief   Tradovate order placement client covering all 8 order types.
 *
 * @details Provides a C++ equivalent of the Tradovate JavaScript order examples:
 *
 *          Market order (JS):
 *          @code{.js}
 *          const body = {
 *              action: "Buy", symbol: "MYMM1", orderQty: 1,
 *              orderType: "Market", isAutomated: true
 *          }
 *          await fetch(URL + '/order/placeorder', { method: 'POST', ... })
 *          @endcode
 *
 *          Sell Limit order (JS):
 *          @code{.js}
 *          const body = {
 *              action: "Sell", symbol: "MYMM1", orderQty: 1,
 *              orderType: "Limit", price: 35000, isAutomated: true
 *          }
 *          await fetch(URL + '/order/placeorder', { method: 'POST', ... })
 *          @endcode
 *
 * @author  Tradovate C++ Client
 * @version 2.0
 */

#include "AuthManager.h"
#include <cpr/cpr.h>
#include <nlohmann/json.hpp>
#include <string>

/**
 * @struct  OrderResult
 * @brief   Result returned by every order placement call.
 *
 * @details C++ equivalent of the JS response:
 *          @code{.js}
 *          const json = await response.json() // { orderId: 0000000 }
 *          @endcode
 */
struct OrderResult
{
    bool        Success       = false; ///< true if the order was accepted
    int         OrderId       = 0;     ///< Tradovate order ID on success
    std::string FailureReason;         ///< e.g. "AccountClosed" on rejection
    std::string FailureText;           ///< Human-readable failure description
};

/**
 * @struct  OrderParams
 * @brief   Full parameter set for POST /order/placeorder.
 *
 * @details Maps directly to the Tradovate OpenAPI request schema.
 *          Only populate fields relevant to your order type:
 *
 *          | orderType          | price    | stopPrice | pegDifference |
 *          |--------------------|----------|-----------|---------------|
 *          | Market             | —        | —         | —             |
 *          | Limit              | required | —         | —             |
 *          | Stop               | —        | required  | —             |
 *          | StopLimit          | required | required  | —             |
 *          | MIT                | required | —         | —             |
 *          | QTS                | —        | —         | —             |
 *          | TrailingStop       | —        | —         | required      |
 *          | TrailingStopLimit  | required | —         | required      |
 */
struct OrderParams
{
    // ── Required ─────────────────────────────────────────────────────────────

    std::string Action;      ///< "Buy" or "Sell"
    std::string Symbol;      ///< Contract symbol, e.g. "MYMM1"
    int         OrderQty  = 0;
    std::string OrderType;   ///< "Market","Limit","Stop","StopLimit","MIT",
                             ///< "QTS","TrailingStop","TrailingStopLimit"

    // ── Account ──────────────────────────────────────────────────────────────

    std::string AccountSpec; ///< Username — inferred from token if omitted
    int         AccountId = 0;

    // ── Pricing ──────────────────────────────────────────────────────────────

    double      Price         = 0.0; ///< Limit price (Limit, StopLimit, MIT, TrailingStopLimit)
    double      StopPrice     = 0.0; ///< Stop trigger price (Stop, StopLimit)
    double      PegDifference = 0.0; ///< Trailing offset (TrailingStop, TrailingStopLimit)
    int         MaxShow       = 0;   ///< Iceberg visible quantity

    // ── Timing ───────────────────────────────────────────────────────────────

    std::string TimeInForce;         ///< "Day", "GTC", "GTD", "FOK", "IOC"
    std::string ExpireTime;          ///< ISO 8601 datetime — required with GTD

    // ── Misc ─────────────────────────────────────────────────────────────────

    std::string Text;                ///< Free-text note, max 64 characters
    std::string ActivationTime;      ///< ISO 8601 — schedule order activation
    std::string CustomTag50;         ///< Custom tag, max 64 characters
    bool        IsAutomated = true;  ///< Must be true for algorithmic orders
};

/**
 * @class   OrderClient
 * @brief   Places, modifies, and cancels orders via the Tradovate REST API.
 *
 * @details All HTTP calls use cpr (C++ Requests) as a drop-in replacement for
 *          JavaScript's fetch(). JSON serialisation uses nlohmann/json as a
 *          drop-in replacement for JSON.stringify() / response.json().
 *
 * @example
 * @code
 *          OrderClient orders("https://demo.tradovateapi.com/v1", auth);
 *
 *          // Market Buy
 *          orders.PlaceMarketOrder("user", 12345, "Buy", "MYMM1", 1);
 *
 *          // Sell Limit
 *          orders.PlaceLimitOrder("user", 12345, "Sell", "MYMM1", 1, 35000.0);
 *
 *          // Full control via OrderParams
 *          OrderParams p;
 *          p.Action      = "Buy";
 *          p.Symbol      = "MYMM1";
 *          p.OrderQty    = 1;
 *          p.OrderType   = "Limit";
 *          p.Price       = 34800.0;
 *          p.TimeInForce = "GTC";
 *          orders.PlaceOrder(p);
 * @endcode
 */
class OrderClient
{
public:
    /**
     * @brief   Constructs an OrderClient.
     * @param   baseUrl  Full API base URL, e.g. "https://demo.tradovateapi.com/v1"
     * @param   auth     Reference to an authenticated AuthManager instance.
     */
    explicit OrderClient(const std::string& baseUrl, AuthManager& auth);

    /**
     * @brief   Places an order using the full OrderParams specification.
     *
     * @details This is the primary method. Convenience wrappers below all
     *          delegate to this function. Only fields with non-default values
     *          are serialised into the JSON body — matches the Tradovate spec
     *          which marks most fields as optional.
     *
     * @param   params  Populated OrderParams struct.
     * @return  OrderResult with Success=true and OrderId on acceptance.
     */
    OrderResult PlaceOrder(const OrderParams& params);

    /**
     * @brief   Places a Market order.
     *
     * @details C++ equivalent of the Tradovate JS market order example:
     *          @code{.js}
     *          { action:"Buy", symbol:"MYMM1", orderQty:1,
     *            orderType:"Market", isAutomated:true }
     *          @endcode
     *
     * @param   accountSpec  Tradovate username.
     * @param   accountId    Numeric account ID.
     * @param   action       "Buy" or "Sell".
     * @param   symbol       Contract symbol, e.g. "MYMM1".
     * @param   qty          Number of contracts.
     * @return  OrderResult
     */
    OrderResult PlaceMarketOrder(const std::string& accountSpec,
                                 int                accountId,
                                 const std::string& action,
                                 const std::string& symbol,
                                 int                qty);

    /**
     * @brief   Places a Limit order.
     *
     * @details C++ equivalent of the Tradovate JS sell limit example:
     *          @code{.js}
     *          { action:"Sell", symbol:"MYMM1", orderQty:1,
     *            orderType:"Limit", price:35000, isAutomated:true }
     *          @endcode
     *
     * @param   accountSpec  Tradovate username.
     * @param   accountId    Numeric account ID.
     * @param   action       "Buy" or "Sell".
     * @param   symbol       Contract symbol.
     * @param   qty          Number of contracts.
     * @param   price        Limit price.
     * @return  OrderResult
     */
    OrderResult PlaceLimitOrder(const std::string& accountSpec,
                                int                accountId,
                                const std::string& action,
                                const std::string& symbol,
                                int                qty,
                                double             price);

    /**
     * @brief   Places a Stop order.
     * @param   accountSpec  Tradovate username.
     * @param   accountId    Numeric account ID.
     * @param   action       "Buy" or "Sell".
     * @param   symbol       Contract symbol.
     * @param   qty          Number of contracts.
     * @param   stopPrice    Stop trigger price.
     * @return  OrderResult
     */
    OrderResult PlaceStopOrder(const std::string& accountSpec,
                               int                accountId,
                               const std::string& action,
                               const std::string& symbol,
                               int                qty,
                               double             stopPrice);

    /**
     * @brief   Places a StopLimit order.
     * @param   accountSpec  Tradovate username.
     * @param   accountId    Numeric account ID.
     * @param   action       "Buy" or "Sell".
     * @param   symbol       Contract symbol.
     * @param   qty          Number of contracts.
     * @param   price        Limit price — filled at this price or better.
     * @param   stopPrice    Stop trigger — order activates when price is hit.
     * @return  OrderResult
     */
    OrderResult PlaceStopLimitOrder(const std::string& accountSpec,
                                    int                accountId,
                                    const std::string& action,
                                    const std::string& symbol,
                                    int                qty,
                                    double             price,
                                    double             stopPrice);

    /**
     * @brief   Places a TrailingStop order.
     * @param   accountSpec    Tradovate username.
     * @param   accountId      Numeric account ID.
     * @param   action         "Buy" or "Sell".
     * @param   symbol         Contract symbol.
     * @param   qty            Number of contracts.
     * @param   pegDifference  Trailing offset in price units.
     * @return  OrderResult
     */
    OrderResult PlaceTrailingStopOrder(const std::string& accountSpec,
                                       int                accountId,
                                       const std::string& action,
                                       const std::string& symbol,
                                       int                qty,
                                       double             pegDifference);

    /**
     * @brief   Cancels an open order by its order ID.
     *
     * @details Calls POST /order/cancelorder.
     *
     * @param   orderId  The orderId returned by a previous PlaceOrder call.
     * @return  true  if cancellation was accepted.
     * @return  false if the request failed.
     */
    bool CancelOrder(int orderId);

    /**
     * @brief   Modifies an existing open order.
     *
     * @details Calls POST /order/modifyorder. Only price fields with
     *          non-zero values are included in the request.
     *
     * @param   orderId       ID of the order to modify.
     * @param   newQty        New quantity.
     * @param   orderType     Order type (must match original).
     * @param   newPrice      New limit price (0.0 = unchanged).
     * @param   newStopPrice  New stop price (0.0 = unchanged).
     * @return  true  if modification was accepted.
     * @return  false if the request failed.
     */
    bool ModifyOrder(int                orderId,
                     int                newQty,
                     const std::string& orderType,
                     double             newPrice     = 0.0,
                     double             newStopPrice = 0.0);

private:
    std::string  m_baseUrl; ///< API base URL
    AuthManager& m_auth;    ///< Reference to the auth manager

    /**
     * @brief   Internal method — serialises a JSON body and POSTs to /order/placeorder.
     * @param   body  nlohmann::json object ready for serialisation.
     * @return  OrderResult
     */
    OrderResult PostOrder(const nlohmann::json& body);

    /**
     * @brief   Builds the standard Authorization + Content-Type header set.
     * @return  cpr::Header map with Bearer token and content type.
     */
    cpr::Header BuildAuthHeader() const;
};
