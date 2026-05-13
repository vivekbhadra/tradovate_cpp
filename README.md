# tradovate_cpp

C++ REST client for the Tradovate API. Covers authentication, all 8 order types,
cancel, and modify. Converted from the official Tradovate JavaScript documentation.

---

## Project Structure

```
tradovate_cpp/
├── CMakeLists.txt
├── include/
│   ├── AuthManager.h       # Token login + auto-renewal (90 min)
│   └── OrderClient.h       # OrderParams struct + all order types
├── src/
│   ├── main.cpp            # Usage examples for all order types
│   ├── AuthManager.cpp
│   └── OrderClient.cpp
└── README.md
```

---

## Order Types Supported

| orderType          | price     | stopPrice | pegDifference |
|--------------------|-----------|-----------|---------------|
| Market             | —         | —         | —             |
| Limit              | required  | —         | —             |
| Stop               | —         | required  | —             |
| StopLimit          | required  | required  | —             |
| MIT                | required  | —         | —             |
| QTS                | —         | —         | —             |
| TrailingStop       | —         | —         | required      |
| TrailingStopLimit  | required  | —         | required      |

---

## Dependencies

| Library         | Purpose                        | JS equivalent        |
|-----------------|--------------------------------|----------------------|
| cpr             | HTTP client (wraps libcurl)    | fetch()              |
| nlohmann/json   | JSON build and parse           | JSON.stringify / .json() |

---

## Build Instructions

### Ubuntu / macOS

**Step 1 — Install vcpkg (one time)**
```bash
git clone https://github.com/microsoft/vcpkg ~/vcpkg
~/vcpkg/bootstrap-vcpkg.sh
~/vcpkg/vcpkg install cpr nlohmann-json
```

**Step 2 — Configure**
```bash
cd tradovate_cpp
cmake -B build -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE=~/vcpkg/scripts/buildsystems/vcpkg.cmake
```

**Step 3 — Build and run**
```bash
cmake --build build --config Release
./build/tradovate_cpp
```

---

### Windows (Command Prompt)

**Step 1 — Install vcpkg (one time)**
```bat
git clone https://github.com/microsoft/vcpkg C:\vcpkg
C:\vcpkg\bootstrap-vcpkg.bat
C:\vcpkg\vcpkg install cpr nlohmann-json
```

**Step 2 — Configure**
```bat
cd tradovate_cpp
cmake -B build -DCMAKE_BUILD_TYPE=Release ^
  -DCMAKE_TOOLCHAIN_FILE=C:\vcpkg\scripts\buildsystems\vcpkg.cmake
```

**Step 3 — Build and run**
```bat
cmake --build build --config Release
build\Release\tradovate_cpp.exe
```

---

### VS Code (Ubuntu + Windows — identical steps)

1. Install extensions:
   - C/C++ Extension Pack (`ms-vscode.cpptools-extension-pack`)
   - CMake Tools (`ms-vscode.cmake-tools`)

2. Set environment variable `VCPKG_ROOT`:
   - Ubuntu: add `export VCPKG_ROOT=~/vcpkg` to `~/.bashrc`
   - Windows: add `VCPKG_ROOT=C:\vcpkg` in System Environment Variables

3. Open the `tradovate_cpp` folder in VS Code

4. `Ctrl+Shift+P` → **CMake: Configure** → **CMake: Build**

5. Binary output:
   - Ubuntu: `build/tradovate_cpp`
   - Windows: `build\Release\tradovate_cpp.exe`

---

## Configuration

Edit the top of `src/main.cpp`:

```cpp
static const std::string BASE_URL     = "https://demo.tradovateapi.com/v1";
static const std::string USERNAME     = "yourUserName";
static const std::string PASSWORD     = "yourPassword";
static const std::string APP_ID       = "SampleApp";
static const std::string APP_VERSION  = "1.0";
static const std::string CID          = "yourCid";
static const std::string SEC          = "yourApiSecret";
static const std::string ACCOUNT_SPEC = "yourUserName";
static const int         ACCOUNT_ID   = 0;
```

Switch to live trading:
```cpp
static const std::string BASE_URL = "https://live.tradovateapi.com/v1";
```

---

## Usage Examples

```cpp
OrderClient orders(BASE_URL, auth);

// Market Buy
orders.placeMarketOrder(ACCOUNT_SPEC, ACCOUNT_ID, "Buy", "MYMM1", 1);

// Sell Limit (from Tradovate JS docs)
orders.placeLimitOrder(ACCOUNT_SPEC, ACCOUNT_ID, "Sell", "MYMM1", 1, 35000.0);

// Stop
orders.placeStopOrder(ACCOUNT_SPEC, ACCOUNT_ID, "Sell", "MYMM1", 1, 34500.0);

// StopLimit
orders.placeStopLimitOrder(ACCOUNT_SPEC, ACCOUNT_ID, "Sell", "MYMM1", 1,
                            34500.0, 34400.0);

// TrailingStop
orders.placeTrailingStopOrder(ACCOUNT_SPEC, ACCOUNT_ID, "Buy", "MYMM1", 1, 50.0);

// GTC Limit via OrderParams (full control over all fields)
OrderParams p;
p.accountSpec = ACCOUNT_SPEC;
p.accountId   = ACCOUNT_ID;
p.action      = "Buy";
p.symbol      = "MYMM1";
p.orderQty    = 1;
p.orderType   = "Limit";
p.price       = 34800.0;
p.timeInForce = "GTC";
orders.placeOrder(p);
```

---

## Notes

- Token expires after 90 minutes — `AuthManager` auto-renews at 75 min
- `isAutomated: true` is required for all algorithmic orders per Tradovate spec
- Max 2 concurrent sessions — do not call `accesstokenrequest` repeatedly
- Demo server: `demo.tradovateapi.com/v1`
- Live server:  `live.tradovateapi.com/v1`
