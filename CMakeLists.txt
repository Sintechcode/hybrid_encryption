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

# include libsodium (random byte generation)
set(SODIUM_DISABLE_TESTS ON)
FetchContent_Declare(
    Sodium
    GIT_REPOSITORY https://github.com/robinlinden/libsodium-cmake.git
    GIT_TAG cfebfd3da486d5a86c644c8b47067e5411c7599c
)
FetchContent_MakeAvailable(Sodium)

# include boost multiprecition (large int type, primality test)
###
FetchContent_Declare(
    boost_config
    GIT_REPOSITORY https://github.com/boostorg/config.git
    GIT_TAG boost-1.84.0
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(boost_config)

FetchContent_Declare(
    multiprecision
    GIT_REPOSITORY https://github.com/boostorg/multiprecision.git
    GIT_TAG boost-1.84.0
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(multiprecision)

add_library(boost_multiprecision_standalone INTERFACE)

target_include_directories(boost_multiprecision_standalone SYSTEM INTERFACE
    "${multiprecision_SOURCE_DIR}/include"
    "${boost_config_SOURCE_DIR}/include"
)

target_compile_definitions(boost_multiprecision_standalone INTERFACE
    BOOST_MP_STANDALONE
)
###

add_library(CryptographyHelpers 
    src/aes.cpp 
    src/rsa.cpp
    src/formating.cpp
)

target_link_libraries(CryptographyHelpers
    PRIVATE
        nlohmann_json::nlohmann_json
        sodium
    PUBLIC boost_multiprecision_standalone
)

add_executable(HybridEncryption
    src/main.cpp
)
target_link_libraries(HybridEncryption PRIVATE CryptographyHelpers)