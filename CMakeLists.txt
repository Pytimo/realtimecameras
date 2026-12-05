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
    set(RTC_OGRE_SDK "$ENV{OGRE_SDK}" CACHE PATH "Root folder of an OGRE 14 SDK (contains CMake/OGREConfig.cmake)")
    if(RTC_OGRE_SDK)
        list(PREPEND CMAKE_PREFIX_PATH "${RTC_OGRE_SDK}")
    endif()

    find_package(OGRE 14 CONFIG COMPONENTS Bites Overlay RTShaderSystem)
    if(NOT OGRE_FOUND)
        message(FATAL_ERROR
            "OGRE 14 was not found.\n"
            "Download an OGRE 14 SDK (for Windows: ogre-sdk-v14.x-msvc142-x64.zip from "
            "https://github.com/OGRECave/ogre/releases), unpack it, and configure with\n"
            "  -DRTC_OGRE_SDK=<path to the SDK>\n"
            "or set the OGRE_SDK environment variable.")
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
