# Source Code Breakdown

JavaScript to C++ conversion and C++ source code explanation.

---

## Part 1 - JavaScript to C++ Conversion

### Block 1 - Base URL

**JavaScript**
```js
const URL = 'demo.tradovateapi.com/v1'
```

**C++**
```cpp
static const std::string BaseUrl = "https://demo.tradovateapi.com/v1";
```

**What changed:**
- `const` in JS becomes `static const std::string` in C++
- C++ requires an explicit type (`std::string`)
- `https://` must be added explicitly in C++ - the HTTP client does not infer the protocol
- Single quotes become double quotes (C++ string literal syntax)

---

### Block 2 - JSON Body (Market Order)

**JavaScript**
```js
const body = {
    accountSpec: yourUserName,
    accountId:   yourAcctId,
    action:      "Buy",
    symbol:      "MYMM1",
    orderQty:    1,
    orderType:   "Market",
    isAutomated: true
}
```

**C++**
```cpp
#include <nlohmann/json.hpp>
using json = nlohmann::json;

json body = {
    {"accountSpec", accountSpec},
    {"accountId",   accountId},
    {"action",      "Buy"},
    {"symbol",      "MYMM1"},
    {"orderQty",    1},
    {"orderType",   "Market"},
    {"isAutomated", true}
};
```

**What changed:**
- JS objects are JSON natively - in C++ we use `nlohmann/json` (install via vcpkg)
- Each key-value pair becomes a `{"key", value}` pair
- `body.dump()` is the C++ equivalent of `JSON.stringify(body)`
- Types are preserved automatically: strings, integers, and booleans map directly

---

### Block 3 - JSON Body (Sell Limit Order)

**JavaScript**
```js
const body = {
    accountSpec: yourUserName,
    accountId:   yourAcctId,
    action:      "Sell",
    symbol:      "MYMM1",
    orderQty:    1,
    orderType:   "Limit",
    price:       35000,
    isAutomated: true
}
```

**C++**
```cpp
json body = {
    {"accountSpec", accountSpec},
    {"accountId",   accountId},
    {"action",      "Sell"},
    {"symbol",      "MYMM1"},
    {"orderQty",    1},
    {"orderType",   "Limit"},
    {"price",       35000.0},
    {"isAutomated", true}
};
```

**What changed:**
- Same structure as the Market order body
- `price: 35000` becomes `{"price", 35000.0}` - the `.0` makes it an explicit double, matching the Tradovate spec (`number <double>`)
- `price` is only included for Limit, StopLimit, MIT, and TrailingStopLimit orders

---

### Block 4 - HTTP POST Request

**JavaScript**
```js
const response = await fetch(URL + '/order/placeorder', {
    method: 'POST',
    headers: {
        'Accept':        'application/json',
        'Authorization': `Bearer ${myAccessToken}`,
    },
    body: JSON.stringify(body)
})
```

**C++**
```cpp
#include <cpr/cpr.h>

auto response = cpr::Post(
    cpr::Url{BaseUrl + "/order/placeorder"},
    cpr::Header{
        {"Accept",        "application/json"},
        {"Authorization", "Bearer " + token},
        {"Content-Type",  "application/json"}
    },
    cpr::Body{body.dump()}
);
```

**What changed:**
- `fetch()` becomes `cpr::Post()` - install `cpr` via vcpkg
- `await` is not needed - `cpr::Post()` is synchronous by default
- `JSON.stringify(body)` becomes `body.dump()`
- Template literal `` `Bearer ${token}` `` becomes `"Bearer " + token`
- `Content-Type` must be set explicitly in C++ - JS fetch() sometimes infers it

---

### Block 5 - Parse Response

**JavaScript**
```js
const json = await response.json()
// { orderId: 0000000 }

const orderId = json.orderId
```

**C++**
```cpp
if (response.status_code == 200)
{
    json result = json::parse(response.text);

    if (result.contains("failureReason"))
    {
        // Order was rejected - handle error
    }

    int orderId = result["orderId"].get<int>();
}
```

**What changed:**
- `response.json()` becomes `json::parse(response.text)`
- C++ requires an explicit HTTP status check (`response.status_code == 200`) before parsing
- `json.orderId` becomes `result["orderId"].get<int>()` - type must be explicit
- Tradovate can return a `failureReason` inside a 200 response - always check for it

---

### Block 6 - Authorization Token

**JavaScript**
```js
async function getAccessToken() {
    let response = await fetch(URL + '/auth/accessTokenRequest', {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify(credentials)
    })
    let result = await response.json()
    return result.accessToken
}
```

**C++**
```cpp
// In AuthManager.cpp
auto response = cpr::Post(
    cpr::Url{m_baseUrl + "/auth/accesstokenrequest"},
    cpr::Header{{"Content-Type", "application/json"}},
    cpr::Body{credentials.dump()}
);

json result = json::parse(response.text);
m_accessToken = result["accessToken"].get<std::string>();
```

**What changed:**
- The JS async function becomes a method on `AuthManager` class
- Token is stored as a private member variable (`m_accessToken`) rather than returned
- Token lifetime is tracked internally - `RenewIfNeeded()` is called automatically before every order
- Thread safety is handled via `std::mutex` - JS single-threaded model does not need this

---

## Part 2 - C++ Source Code Breakdown

### AuthManager.h

- Declares the `AuthManager` class responsible for all authentication logic
- `Login()` - calls `POST /auth/accesstokenrequest` with credentials
- `GetAccessToken()` - thread-safe getter for the current bearer token
- `RenewIfNeeded()` - checks elapsed time and calls `GET /auth/renewaccesstoken` if within 15 minutes of expiry
- `IsLoggedIn()` - returns true if a token is held
- `m_accessToken` - private member storing the current token string
- `m_tokenTime` - records when the token was issued using `std::chrono::steady_clock`
- `m_mutex` - `mutable std::mutex` guards all token reads and writes for thread safety
- `TokenLifetimeMinutes = 90` - Tradovate token lifetime per the API spec
- `RenewBeforeMinutes = 15` - renew at 75 minutes to avoid expiry mid-trade

---

### AuthManager.cpp

- `Login()` builds a `nlohmann::json` credentials object and posts it via `cpr::Post()`
- Response is parsed with `json::parse()` - equivalent of `response.json()` in JS
- On success, `m_accessToken` and `m_tokenTime` are updated inside a `std::lock_guard`
- `RenewIfNeeded()` uses `std::chrono::duration_cast<minutes>` to calculate elapsed time
- If elapsed time exceeds 75 minutes, a `cpr::Get()` call is made to the renewal endpoint
- Token and timestamp are updated atomically under the mutex lock on successful renewal

---

### OrderClient.h

- Declares the `OrderResult` struct - holds `Success`, `OrderId`, `FailureReason`, `FailureText`
- Declares the `OrderParams` struct - maps directly to the Tradovate `placeorder` request schema
- `OrderParams` required fields: `Action`, `Symbol`, `OrderQty`, `OrderType`
- `OrderParams` pricing fields: `Price`, `StopPrice`, `PegDifference` - set only what the order type needs
- `OrderParams` timing fields: `TimeInForce` ("Day", "GTC", "GTD", "FOK", "IOC"), `ExpireTime`
- `OrderParams` misc fields: `Text`, `ActivationTime`, `CustomTag50`, `IsAutomated`
- `PlaceOrder(OrderParams)` - primary method, all convenience wrappers delegate to this
- Convenience wrappers: `PlaceMarketOrder`, `PlaceLimitOrder`, `PlaceStopOrder`, `PlaceStopLimitOrder`, `PlaceTrailingStopOrder`
- `CancelOrder(int orderId)` - calls `POST /order/cancelorder`
- `ModifyOrder(...)` - calls `POST /order/modifyorder`, accepts optional new price and stop price
- `PostOrder(json)` - private method, all HTTP POST calls go through here
- `BuildAuthHeader()` - private method, builds the `Authorization: Bearer` + `Content-Type` header set

---

### OrderClient.cpp

- `BuildAuthHeader()` returns a `cpr::Header` map with three entries: Accept, Authorization, Content-Type
- `PostOrder()` calls `m_auth.RenewIfNeeded()` before every request to ensure the token is valid
- `PostOrder()` checks `response.status_code != 200` first, then checks for `failureReason` in the body
- `PlaceOrder(OrderParams)` builds the JSON body dynamically - only fields with non-default values are serialised
- Zero-value guard: `if (p.Price > 0.0)` prevents optional fields from being sent when not set
- Empty-string guard: `if (!p.TimeInForce.empty())` prevents optional string fields from being sent
- Each convenience wrapper (e.g. `PlaceLimitOrder`) populates an `OrderParams` and calls `PlaceOrder()`
- `CancelOrder()` builds a minimal body with `orderId` and `isAutomated: true`
- `ModifyOrder()` conditionally includes `price` and `stopPrice` only if the caller provides non-zero values

---

### main.cpp

- Declares all configuration as `static const` at file scope - username, password, base URL, account details
- Creates an `AuthManager` instance and calls `Login()` - exits with code 1 on failure
- Creates an `OrderClient` instance, passing the base URL and auth manager by reference
- Demonstrates all 5 order types using convenience wrappers
- Demonstrates a GTC Limit order using `OrderParams` directly - shows full field control
- `CancelOrder()` is called after the Sell Limit to clean up the open order on the demo account
- `BaseUrl` points to `demo.tradovateapi.com/v1` - change to `live.tradovateapi.com/v1` for production

---

## Part 3 - Dependency Summary

### nlohmann/json

- Replaces JS native object literals and `JSON.stringify()` / `response.json()`
- Install: `vcpkg install nlohmann-json`
- CMake: `find_package(nlohmann_json REQUIRED)` + `target_link_libraries(... nlohmann_json::nlohmann_json)`
- Header only: `#include <nlohmann/json.hpp>`
- `json body = { {"key", value} }` - build a JSON object
- `body.dump()` - serialise to string (= `JSON.stringify(body)`)
- `json::parse(str)` - parse a string (= `response.json()`)
- `result["key"].get<int>()` - extract a typed value

### cpr (C++ Requests)

- Replaces JS `fetch()` - wraps libcurl under the hood
- Install: `vcpkg install cpr`
- CMake: `find_package(cpr REQUIRED)` + `target_link_libraries(... cpr::cpr)`
- Header: `#include <cpr/cpr.h>`
- `cpr::Post(Url, Header, Body)` - synchronous POST (= `await fetch(..., { method: 'POST' })`)
- `cpr::Get(Url, Header)` - synchronous GET (= `await fetch(...)`)
- `response.status_code` - HTTP status (= `response.status` in JS)
- `response.text` - raw response body string (= `await response.text()` in JS)
