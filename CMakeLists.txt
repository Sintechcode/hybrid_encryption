cmake_minimum_required(VERSION 3.24)
project(HybridEncryption LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

# include nlohmann json (reading/writing to json)
FetchContent_Declare(
    json
    URL https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz
)
FetchContent_MakeAvailable(json)

# include boost multiprecition (large int type, primality test)
FetchContent_Declare(
    boost_headers # actualy works, but is much bigger than the standalone multiprecition header
    URL https://github.com/boostorg/boost/releases/download/boost-1.84.0/boost-1.84.0.tar.xz
    SOURCE_SUBDIR cmake-not-used
    )
FetchContent_MakeAvailable(boost_headers)

# include libsodium (random byte generation)
set(SODIUM_DISABLE_TESTS ON)
FetchContent_Declare(
    Sodium
    GIT_REPOSITORY https://github.com/robinlinden/libsodium-cmake.git
    GIT_TAG cfebfd3da486d5a86c644c8b47067e5411c7599c
)
FetchContent_MakeAvailable(Sodium)

add_library(CryptographyHelpers 
    src/aes.cpp 
    src/rsa.cpp
    src/formating.cpp
)

target_include_directories(CryptographyHelpers SYSTEM PRIVATE
    "${boost_headers_SOURCE_DIR}"
)

target_link_libraries(CryptographyHelpers PRIVATE
    nlohmann_json::nlohmann_json
    sodium
)

add_executable(HybridEncryption
    src/main.cpp
)
target_link_libraries(HybridEncryption PRIVATE CryptographyHelpers)