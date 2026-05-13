#include "AuthManager.h"
#include "OrderClient.h"
#include <iostream>
#include <string>

// ── Configuration ─────────────────────────────────────────────────────────────
// Switch to "https://live.tradovateapi.com/v1" for production
static const std::string BASE_URL     = "https://demo.tradovateapi.com/v1";

static const std::string USERNAME     = "yourUserName";
static const std::string PASSWORD     = "yourPassword";
static const std::string APP_ID       = "SampleApp";
static const std::string APP_VERSION  = "1.0";
static const std::string CID          = "yourCid";
static const std::string SEC          = "yourApiSecret";

static const std::string ACCOUNT_SPEC = "yourUserName";
static const int         ACCOUNT_ID   = 0;   // replace with real accountId
// ──────────────────────────────────────────────────────────────────────────────

int main() {

    // ── Step 1: Authenticate ─────────────────────────────────────────────────
    AuthManager auth(BASE_URL);
    if (!auth.login(USERNAME, PASSWORD, APP_ID, APP_VERSION, CID, SEC)) {
        std::cerr << "Authentication failed. Check your credentials." << std::endl;
        return 1;
    }

    OrderClient orders(BASE_URL, auth);

    // ── Market Buy (from Tradovate JS docs) ──────────────────────────────────
    std::cout << "\n--- Market Buy ---" << std::endl;
    auto result = orders.placeMarketOrder(ACCOUNT_SPEC, ACCOUNT_ID, "Buy", "MYMM1", 1);
    if (result.success)
        std::cout << "Market buy placed. orderId=" << result.orderId << std::endl;

    // ── Sell Limit (from Tradovate JS docs) ──────────────────────────────────
    std::cout << "\n--- Sell Limit ---" << std::endl;
    result = orders.placeLimitOrder(ACCOUNT_SPEC, ACCOUNT_ID, "Sell", "MYMM1", 1, 35000.0);
    if (result.success) {
        std::cout << "Sell limit placed. orderId=" << result.orderId << std::endl;
        orders.cancelOrder(result.orderId);
    }

    // ── Stop Order ───────────────────────────────────────────────────────────
    std::cout << "\n--- Sell Stop ---" << std::endl;
    result = orders.placeStopOrder(ACCOUNT_SPEC, ACCOUNT_ID, "Sell", "MYMM1", 1, 34500.0);
    if (result.success)
        std::cout << "Stop order placed. orderId=" << result.orderId << std::endl;

    // ── Stop Limit Order ─────────────────────────────────────────────────────
    std::cout << "\n--- Sell StopLimit ---" << std::endl;
    result = orders.placeStopLimitOrder(ACCOUNT_SPEC, ACCOUNT_ID,
                                         "Sell", "MYMM1", 1,
                                         34500.0,   // limit price
                                         34400.0);  // stop trigger price
    if (result.success)
        std::cout << "StopLimit placed. orderId=" << result.orderId << std::endl;

    // ── Trailing Stop ────────────────────────────────────────────────────────
    std::cout << "\n--- Buy TrailingStop ---" << std::endl;
    result = orders.placeTrailingStopOrder(ACCOUNT_SPEC, ACCOUNT_ID,
                                            "Buy", "MYMM1", 1, 50.0);
    if (result.success)
        std::cout << "TrailingStop placed. orderId=" << result.orderId << std::endl;

    // ── Generic OrderParams — GTC Limit ──────────────────────────────────────
    std::cout << "\n--- GTC Limit Buy (via OrderParams) ---" << std::endl;
    OrderParams gtc;
    gtc.accountSpec  = ACCOUNT_SPEC;
    gtc.accountId    = ACCOUNT_ID;
    gtc.action       = "Buy";
    gtc.symbol       = "MYMM1";
    gtc.orderQty     = 1;
    gtc.orderType    = "Limit";
    gtc.price        = 34800.0;
    gtc.timeInForce  = "GTC";
    result = orders.placeOrder(gtc);
    if (result.success)
        std::cout << "GTC limit placed. orderId=" << result.orderId << std::endl;

    return 0;
}
