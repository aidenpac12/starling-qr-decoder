cmake_minimum_required(VERSION 3.16)
project(starling-qr-decoder LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

set(GODOTCPP_API_VERSION "4.3" CACHE STRING "Target Godot API version")
set(GODOTCPP_BUILD_PROFILE "${CMAKE_CURRENT_SOURCE_DIR}/build_profile.json" CACHE FILEPATH "")
add_subdirectory(godot-cpp)

set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(ZXING_EXAMPLES OFF CACHE BOOL "" FORCE)
set(ZXING_BLACKBOX_TESTS OFF CACHE BOOL "" FORCE)
set(ZXING_UNIT_TESTS OFF CACHE BOOL "" FORCE)
set(ZXING_WRITERS OFF CACHE BOOL "" FORCE)
set(ZXING_READERS ON CACHE BOOL "" FORCE)
add_subdirectory(zxing-cpp)

file(GLOB_RECURSE SOURCES "src/*.cpp" "src/*.h")
add_library(${PROJECT_NAME} SHARED ${SOURCES})

target_include_directories(${PROJECT_NAME} PRIVATE
    src
    zxing-cpp/core/src
)

target_link_libraries(${PROJECT_NAME} PRIVATE
    godot::cpp
    ZXing::ZXing
)

if(MINGW)
    target_link_options(${PROJECT_NAME} PRIVATE -static-libgcc -static-libstdc++)
endif()

string(TOLOWER "${CMAKE_BUILD_TYPE}" BUILD_TYPE_LOWER)
if(NOT BUILD_TYPE_LOWER)
    set(BUILD_TYPE_LOWER "release")
endif()

if(EMSCRIPTEN)
    set(PLATFORM_TAG "web")
    set(ARCH_TAG ".wasm32")
elseif(ANDROID)
    set(PLATFORM_TAG "android")
    if(ANDROID_ABI STREQUAL "arm64-v8a")
        set(ARCH_TAG ".arm64")
    elseif(ANDROID_ABI STREQUAL "armeabi-v7a")
        set(ARCH_TAG ".arm32")
    else()
        set(ARCH_TAG ".${ANDROID_ABI}")
    endif()
elseif(IOS)
    set(PLATFORM_TAG "ios")
    set(ARCH_TAG ".arm64")
elseif(APPLE)
    set(PLATFORM_TAG "macos")
    set(ARCH_TAG "")
elseif(WIN32)
    set(PLATFORM_TAG "windows")
    string(TOLOWER "${CMAKE_SYSTEM_PROCESSOR};${CMAKE_GENERATOR_PLATFORM}" _win_arch)
    if(_win_arch MATCHES "arm64|aarch64")
        set(ARCH_TAG ".arm64")
    else()
        set(ARCH_TAG ".x86_64")
    endif()
elseif(UNIX)
    set(PLATFORM_TAG "linux")
    string(TOLOWER "${CMAKE_SYSTEM_PROCESSOR}" _linux_arch)
    if(_linux_arch MATCHES "arm64|aarch64")
        set(ARCH_TAG ".arm64")
    else()
        set(ARCH_TAG ".x86_64")
    endif()
endif()

set(BIN_DIR "${CMAKE_SOURCE_DIR}/demo/addons/starling-qr-decoder/bin")

set_target_properties(${PROJECT_NAME} PROPERTIES
    PREFIX "lib"
    OUTPUT_NAME "${PROJECT_NAME}.${PLATFORM_TAG}.$<LOWER_CASE:$<CONFIG>>${ARCH_TAG}"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/demo/addons/starling-qr-decoder/bin"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/demo/addons/starling-qr-decoder/bin"
    LIBRARY_OUTPUT_DIRECTORY_DEBUG "${CMAKE_SOURCE_DIR}/demo/addons/starling-qr-decoder/bin"
    RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_SOURCE_DIR}/demo/addons/starling-qr-decoder/bin"
    LIBRARY_OUTPUT_DIRECTORY_RELEASE "${CMAKE_SOURCE_DIR}/demo/addons/starling-qr-decoder/bin"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_SOURCE_DIR}/demo/addons/starling-qr-decoder/bin"
)