cmake_minimum_required(VERSION 3.22)

# ---- platform defaults (must come before project()) -------------------------
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.15" CACHE STRING "Minimum macOS version")
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>" CACHE STRING "")
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# The automatic build passes -DCHORDILIUS_VERSION_NUMBER=1.0.<build number> so every download has its own version.
set(CHORDILIUS_VERSION_NUMBER "1.0.0" CACHE STRING "Version written into the app, the plugins and the installers")

project(Chordilius VERSION ${CHORDILIUS_VERSION_NUMBER} LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

option(CHORDILIUS_BUILD_PLUGIN "Build the plugin and standalone app (needs JUCE)" ON)
option(CHORDILIUS_BUILD_TESTS  "Build the core test and offline-render tools"     ON)
option(CHORDILIUS_LTO          "Link-time optimisation for the plugin"               ON)
set(CHORDILIUS_JUCE_DIR "" CACHE PATH "Path to a local JUCE checkout (optional)")

# ---- portable core (no JUCE) -------------------------------------------------
file(GLOB CHD_CORE_SOURCES CONFIGURE_DEPENDS
     "${CMAKE_CURRENT_SOURCE_DIR}/src/core/*.cpp"
     "${CMAKE_CURRENT_SOURCE_DIR}/src/core/*.h")

add_library(chordilius_core STATIC ${CHD_CORE_SOURCES})
target_include_directories(chordilius_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
if(MSVC)
    target_compile_options(chordilius_core PRIVATE /W3 /fp:fast /wd4244 /wd4267 /wd4305)
    target_compile_definitions(chordilius_core PUBLIC _USE_MATH_DEFINES NOMINMAX)
else()
    target_compile_options(chordilius_core PRIVATE -Wall -Wextra -Wno-unused-parameter -ffast-math)
endif()

if(CHORDILIUS_BUILD_TESTS)
    add_executable(chordilius_tests tests/core_tests.cpp)
    target_link_libraries(chordilius_tests PRIVATE chordilius_core)
    add_executable(chordilius_render tests/render.cpp)
    target_link_libraries(chordilius_render PRIVATE chordilius_core)
    enable_testing()
    add_test(NAME core COMMAND chordilius_tests)
endif()

if(NOT CHORDILIUS_BUILD_PLUGIN)
    return()
endif()

# ---- JUCE --------------------------------------------------------------------
if(CHORDILIUS_JUCE_DIR)
    add_subdirectory("${CHORDILIUS_JUCE_DIR}" juce EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.18-security
        GIT_SHALLOW    TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

if(APPLE)
    set(CHD_FORMATS AU VST3 Standalone)
else()
    set(CHD_FORMATS VST3 Standalone)
endif()

juce_add_plugin(Chordilius
    COMPANY_NAME                 "Alon Meller"
    BUNDLE_ID                    "com.alonmeller.chordilius"
    PLUGIN_MANUFACTURER_CODE     Almr
    PLUGIN_CODE                  Chdl
    FORMATS                      ${CHD_FORMATS}
    PRODUCT_NAME                 "Chordilius"
    DESCRIPTION                  "Chord performance synthesizer"
    IS_SYNTH                     TRUE
    NEEDS_MIDI_INPUT             TRUE
    NEEDS_MIDI_OUTPUT            TRUE
    IS_MIDI_EFFECT               FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS  TRUE
    COPY_PLUGIN_AFTER_BUILD      FALSE
    VST3_CATEGORIES              Instrument Synth
    AU_MAIN_TYPE                 kAudioUnitType_MusicDevice
    BLUETOOTH_PERMISSION_ENABLED TRUE
    BLUETOOTH_PERMISSION_TEXT    "Chordilius uses Bluetooth to talk to wireless MIDI keyboards."
    MICROPHONE_PERMISSION_ENABLED FALSE
    ICON_BIG                     "${CMAKE_CURRENT_SOURCE_DIR}/assets/icon.png")

file(GLOB_RECURSE CHD_PLUGIN_SOURCES CONFIGURE_DEPENDS
     "${CMAKE_CURRENT_SOURCE_DIR}/src/plugin/*.cpp"
     "${CMAKE_CURRENT_SOURCE_DIR}/src/plugin/*.h")
list(FILTER CHD_PLUGIN_SOURCES EXCLUDE REGEX "StandaloneApp\\.cpp$")
target_sources(Chordilius PRIVATE ${CHD_PLUGIN_SOURCES})

juce_add_binary_data(ChordiliusData
    HEADER_NAME "ChordiliusData.h"
    NAMESPACE   ChordiliusData
    SOURCES
        assets/fonts/Barlow-SemiBold.ttf
        assets/fonts/Barlow-Medium.ttf
        assets/fonts/BarlowSemiCondensed-Medium.ttf
        assets/fonts/BarlowSemiCondensed-SemiBold.ttf
        assets/fonts/DMSerifDisplay-Italic.ttf
        assets/fonts/ShareTechMono-Regular.ttf)

target_compile_definitions(Chordilius PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
    JUCE_USE_WINRT_MIDI=1
    JUCE_USE_CUSTOM_PLUGIN_STANDALONE_APP=1
    JUCE_ALSA=1
    JUCE_JACK=0
    CHORDILIUS_VERSION="${PROJECT_VERSION}")

target_link_libraries(Chordilius
    PRIVATE
        chordilius_core
        ChordiliusData
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags)

if(CHORDILIUS_LTO)
    target_link_libraries(Chordilius PUBLIC juce::juce_recommended_lto_flags)
endif()

# The custom standalone application object lives only in the standalone target.
if(TARGET Chordilius_Standalone)
    target_sources(Chordilius_Standalone PRIVATE src/plugin/StandaloneApp.cpp)
endif()
