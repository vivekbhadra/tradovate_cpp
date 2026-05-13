cmake_minimum_required(VERSION 3.15)
project(tradovate_cpp VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ── Dependencies ───────────────────────────────────────────────────────────────
find_package(cpr REQUIRED)
find_package(nlohmann_json REQUIRED)

# ── Sources ────────────────────────────────────────────────────────────────────
set(SOURCES
    src/main.cpp
    src/AuthManager.cpp
    src/OrderClient.cpp
)

add_executable(tradovate_cpp ${SOURCES})

target_include_directories(tradovate_cpp PRIVATE include)

target_link_libraries(tradovate_cpp
    PRIVATE
        cpr::cpr
        nlohmann_json::nlohmann_json
)
