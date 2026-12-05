cmake_minimum_required(VERSION 3.21)

project(RealTimeCameras
    VERSION 2.0.0
    DESCRIPTION "Source accompaniment to 'Real-Time Cameras' by Mark Haigh-Hutchinson, modernised for OGRE 14"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

option(RTC_BUILD_DEMOS "Build the OGRE adapter (src/ogre) and the demo applications; needs an OGRE 14 SDK" ON)
option(RTC_BUILD_TESTS "Build the camera library unit tests" ON)

if(MSVC)
    # The release CRT in every configuration: required by the prebuilt OGRE SDK (see below).
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreadedDLL")
    add_compile_options(/W4 /permissive- /utf-8 /Zc:__cplusplus /MP)
    add_compile_definitions(NOMINMAX WIN32_LEAN_AND_MEAN _CRT_SECURE_NO_WARNINGS)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Everything runnable lands in one folder next to the OGRE runtime it needs.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

# The camera library itself (src/, minus src/ogre) has no dependencies. OGRE is only needed
# for the OGRE adapter in src/ogre and the demos built on it.
if(RTC_BUILD_DEMOS)
    # -----------------------------------------------------------------------------
    # OGRE
    #
    # Point RTC_OGRE_SDK (or the OGRE_SDK environment variable) at an unpacked OGRE 14
    # SDK, e.g. ogre-sdk-v14.2.6-msvc142-x64 from https://github.com/OGRECave/ogre/releases
    # -----------------------------------------------------------------------------
    set(rtc_ogre_sdk_doc "Root folder of an OGRE 14 SDK (contains CMake/OGREConfig.cmake)")
    set(RTC_OGRE_SDK "$ENV{OGRE_SDK}" CACHE PATH "${rtc_ogre_sdk_doc}")
    file(TO_CMAKE_PATH "$ENV{OGRE_SDK}" rtc_env_ogre_sdk)

    # RTC_OGRE_SDK is seeded from OGRE_SDK on the first configure only. If that path was wrong
    # and OGRE_SDK has been fixed since, follow it instead of failing on the cached value.
    if(NOT EXISTS "${RTC_OGRE_SDK}/CMake/OGREConfig.cmake" AND NOT "${rtc_env_ogre_sdk}" STREQUAL ""
       AND EXISTS "${rtc_env_ogre_sdk}/CMake/OGREConfig.cmake")
        set(RTC_OGRE_SDK "${rtc_env_ogre_sdk}" CACHE PATH "${rtc_ogre_sdk_doc}" FORCE)
    endif()

    # When the SDK path changes, search again rather than reuse the OGRE found last time.
    if(NOT "${RTC_OGRE_SDK}" STREQUAL "${RTC_OGRE_SDK_SEARCHED}")
        unset(OGRE_DIR CACHE)
        set(RTC_OGRE_SDK_SEARCHED "${RTC_OGRE_SDK}" CACHE INTERNAL "")
    endif()
    if(RTC_OGRE_SDK)
        list(PREPEND CMAKE_PREFIX_PATH "${RTC_OGRE_SDK}")
    endif()

    find_package(OGRE 14 CONFIG COMPONENTS Bites Overlay RTShaderSystem)
    if(NOT OGRE_FOUND)
        function(rtc_describe_sdk_path path out)
            if("${path}" STREQUAL "")
                set(${out} "(not set)" PARENT_SCOPE)
            elseif(NOT EXISTS "${path}")
                set(${out} "${path}  <- this folder does not exist" PARENT_SCOPE)
            elseif(NOT EXISTS "${path}/CMake/OGREConfig.cmake")
                set(${out} "${path}  <- has no CMake/OGREConfig.cmake" PARENT_SCOPE)
            else()
                set(${out} "${path}" PARENT_SCOPE)
            endif()
        endfunction()
        rtc_describe_sdk_path("${RTC_OGRE_SDK}" rtc_cache_desc)
        rtc_describe_sdk_path("${rtc_env_ogre_sdk}" rtc_env_desc)
        message(FATAL_ERROR
            "OGRE 14 was not found.\n"
            "  RTC_OGRE_SDK:                     ${rtc_cache_desc}\n"
            "  OGRE_SDK (environment variable):  ${rtc_env_desc}\n"
            "Point either one at an unpacked OGRE 14 SDK, the folder containing CMake/OGREConfig.cmake: "
            "configure with -DRTC_OGRE_SDK=<path>, or fix OGRE_SDK and configure again from a newly "
            "opened terminal (open ones keep the old value).\n"
            "For Windows, download ogre-sdk-v14.x-msvc142-x64.zip from "
            "https://github.com/OGRECave/ogre/releases")
    endif()

    # The prebuilt OGRE SDKs ship release binaries only. Any configuration may use them as
    # long as it links the release CRT, because OGRE passes STL types across the DLL boundary.
    set(CMAKE_MAP_IMPORTED_CONFIG_DEBUG "Debug;RelWithDebInfo;Release")
    set(CMAKE_MAP_IMPORTED_CONFIG_RELEASE "Release;RelWithDebInfo")
    set(CMAKE_MAP_IMPORTED_CONFIG_MINSIZEREL "MinSizeRel;Release;RelWithDebInfo")

    include(RtcOgreRuntime)
endif()

add_subdirectory(src)

if(RTC_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

if(RTC_BUILD_DEMOS)
    add_subdirectory(demo)
endif()
