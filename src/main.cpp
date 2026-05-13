/**
 * @file    main.cpp
 * @brief   Example usage of AuthManager and OrderClient.
 *
 * @details Demonstrates all supported order types against the Tradovate
 *          demo server. Fill in your credentials before running.
 *
 *          Build and run (Ubuntu / macOS):
 *          @code{.sh}
 *          cmake -B build -DCMAKE_BUILD_TYPE=Release \
 *            -DCMAKE_TOOLCHAIN_FILE=~/vcpkg/scripts/buildsystems/vcpkg.cmake
 *          cmake --build build --config Release
 *          ./build/tradovate_cpp
 *          @endcode
 *
 *          Build and run (Windows):
 *          @code{.bat}
 *          cmake -B build -DCMAKE_BUILD_TYPE=Release ^
 *            -DCMAKE_TOOLCHAIN_FILE=C:\vcpkg\scripts\buildsystems\vcpkg.cmake
 *          cmake --build build --config Release
 *          build\Release\tradovate_cpp.exe
 *          @endcode
 */

#include "AuthManager.h"
#include "OrderClient.h"
#include <iostream>
#include <string>

// ── Configuration ─────────────────────────────────────────────────────────────
/// @brief API base URL. Switch to live.tradovateapi.com/v1 for production.
static const std::string BaseUrl     = "https://demo.tradovateapi.com/v1";

static const std::string Username    = "yourUserName";   ///< Tradovate username
static const std::string Password    = "yourPassword";   ///< Tradovate password
static const std::string AppId       = "SampleApp";      ///< App ID from API dashboard
static const std::string AppVersion  = "1.0";            ///< App version string
static const std::string Cid         = "yourCid";        ///< Client ID from API dashboard
static const std::string Sec         = "yourApiSecret";  ///< API secret from dashboard

static const std::string AccountSpec = "yourUserName";   ///< Account username
static const int         AccountId   = 0;                ///< Replace with real account ID
// ──────────────────────────────────────────────────────────────────────────────

int main()
{
    // ── Step 1: Authenticate ─────────────────────────────────────────────────
    AuthManager auth(BaseUrl);

    if (!auth.Login(Username, Password, AppId, AppVersion, Cid, Sec))
    {
        std::cerr << "Authentication failed. Check your credentials." << std::endl;
        return 1;
    }

    OrderClient orders(BaseUrl, auth);

    // ── Market Buy ───────────────────────────────────────────────────────────
    // JS: { action:"Buy", symbol:"MYMM1", orderQty:1, orderType:"Market" }
    std::cout << "\n--- Market Buy ---" << std::endl;
    auto result = orders.PlaceMarketOrder(AccountSpec, AccountId, "Buy", "MYMM1", 1);
    if (result.Success)
        std::cout << "Market buy placed. OrderId=" << result.OrderId << std::endl;

    // ── Sell Limit ───────────────────────────────────────────────────────────
    // Limit means "execute at this price or better". 
    // For a Sell limit, the price is the minimum acceptable, 
    // so the order executes when the market price is at or 
    // above the limit price.
    // JS: { action:"Sell", symbol:"MYMM1", orderQty:1,
    //       orderType:"Limit", price:35000, isAutomated:true }
    std::cout << "\n--- Sell Limit ---" << std::endl;
    result = orders.PlaceLimitOrder(AccountSpec, AccountId, "Sell", "MYMM1", 1, 35000.0);
    if (result.Success)
    {
        std::cout << "Sell limit placed. OrderId=" << result.OrderId << std::endl;
        orders.CancelOrder(result.OrderId);
    }

    // ── Stop ─────────────────────────────────────────────────────────────────
    // Stop means "trigger when the market price hits this level, then execute as a market order".
    // For a Sell stop, the order triggers when the market price is at or below the stop price.
    std::cout << "\n--- Sell Stop ---" << std::endl;
    result = orders.PlaceStopOrder(AccountSpec, AccountId, "Sell", "MYMM1", 1, 34500.0);
    if (result.Success)
        std::cout << "Stop placed. OrderId=" << result.OrderId << std::endl;

    // ── StopLimit ────────────────────────────────────────────────────────────
    // StopLimit means "trigger when the market price hits the stop level, 
    // then place a limit order".
    // For a Sell stop limit, the stop triggers when the market price is at 
    // or below the stop price, then a limit order is placed with the specified limit price.
    std::cout << "\n--- Sell StopLimit ---" << std::endl;
    result = orders.PlaceStopLimitOrder(AccountSpec, AccountId,
                                         "Sell", "MYMM1", 1,
                                         34500.0,   // limit price
                                         34400.0);  // stop trigger
    if (result.Success)
        std::cout << "StopLimit placed. OrderId=" << result.OrderId << std::endl;

    // ── TrailingStop ─────────────────────────────────────────────────────────
    // Trailing Stop is a dynamic stop order that adjusts as the market price moves in your favor.
    // For a Buy trailing stop, the stop price trails below the market price by a specified amount (pegDifference). If the market price rises, the stop price rises with it, maintaining the same distance. If the market price falls, the stop price does not change. The order triggers if the market price falls to or below the stop price.
    std::cout << "\n--- Buy TrailingStop ---" << std::endl;
    result = orders.PlaceTrailingStopOrder(AccountSpec, AccountId,
                                            "Buy", "MYMM1", 1, 50.0);
    if (result.Success)
        std::cout << "TrailingStop placed. OrderId=" << result.OrderId << std::endl;

    // ── GTC Limit via OrderParams ─────────────────────────────────────────────
    // Use OrderParams directly for full control over all fields
    std::cout << "\n--- GTC Limit Buy (via OrderParams) ---" << std::endl;
    OrderParams gtc;
    gtc.AccountSpec  = AccountSpec;
    gtc.AccountId    = AccountId;
    gtc.Action       = "Buy";
    gtc.Symbol       = "MYMM1";
    gtc.OrderQty     = 1;
    gtc.OrderType    = "Limit";
    gtc.Price        = 34800.0;
    gtc.TimeInForce  = "GTC";
    result = orders.PlaceOrder(gtc);
    if (result.Success)
        std::cout << "GTC Limit placed. OrderId=" << result.OrderId << std::endl;

    return 0;
}
