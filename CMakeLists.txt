cmake_minimum_required(VERSION 3.22)

# Keystone mastering suite by Humble Bexar Audio
# Universal (Apple Silicon + Intel) on macOS. 10.13 High Sierra is the oldest macOS that current Xcode can build for,
# so the plug-in runs on 2017-era Macs and everything newer.
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Oldest macOS version to run on")
if(CMAKE_SYSTEM_NAME STREQUAL "iOS")
    set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "" FORCE)
    set(CMAKE_OSX_ARCHITECTURES "arm64" CACHE STRING "" FORCE)
else()
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
endif()

project(Keystone VERSION 1.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(KEYSTONE_TESTS_ONLY "Build only the DSP tests (no JUCE needed)" OFF)
option(KEYSTONE_SNAPSHOT "Also build the faceplate screenshot tool (used to make docs/images)" OFF)
option(KEYSTONE_MINIMAL_X11 "Linux only: build without the optional X11 extensions and ALSA" OFF)

# ---------------------------------------------------------------- tests
add_executable(keystone_tests tests/core_test.cpp)
target_include_directories(keystone_tests PRIVATE Source)
if(KEYSTONE_TESTS_ONLY)
    return()
endif()
set_target_properties(keystone_tests PROPERTIES EXCLUDE_FROM_ALL TRUE)

# ---------------------------------------------------------------- JUCE
# Downloaded on the first build. To use a local copy: -DFETCHCONTENT_SOURCE_DIR_JUCE=/path/to/JUCE
include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
    GIT_SHALLOW    TRUE)
FetchContent_MakeAvailable(JUCE)

if(CMAKE_SYSTEM_NAME STREQUAL "iOS")
    set(KEYSTONE_DEFAULT_FORMATS AUv3 Standalone)
elseif(APPLE)
    set(KEYSTONE_DEFAULT_FORMATS AU VST3 Standalone)
elseif(WIN32)
    set(KEYSTONE_DEFAULT_FORMATS VST3 Standalone)
else()
    set(KEYSTONE_DEFAULT_FORMATS VST3)
endif()
set(KEYSTONE_FORMATS "${KEYSTONE_DEFAULT_FORMATS}" CACHE STRING "Plug-in formats to build")

set(BUNDLE_ID "com.humblebexaraudio.keystone")

juce_add_plugin(Keystone
    COMPANY_NAME                "Humble Bexar Audio"
    COMPANY_WEBSITE             "https://humblebexaraudio.com"
    BUNDLE_ID                   ${BUNDLE_ID}
    PLUGIN_MANUFACTURER_CODE    Hmbx
    PLUGIN_CODE                 Kyst
    FORMATS                     ${KEYSTONE_FORMATS}
    PRODUCT_NAME                "Keystone"
    DESCRIPTION                 "Mastering suite: Era, Genre and Style profiles, 7-band EQ, stereo spread and loudness"
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     TRUE
    VST3_CATEGORIES             Fx Mastering
    AU_MAIN_TYPE                kAudioUnitType_Effect
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT  "Keystone's standalone app uses audio input to master what you play into it."
    REQUIRES_FULL_SCREEN        FALSE
    IPHONE_SCREEN_ORIENTATIONS  UIInterfaceOrientationLandscapeLeft UIInterfaceOrientationLandscapeRight
    IPAD_SCREEN_ORIENTATIONS    UIInterfaceOrientationLandscapeLeft UIInterfaceOrientationLandscapeRight)

target_sources(Keystone PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_include_directories(Keystone PRIVATE Source)

target_compile_definitions(Keystone PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

if(KEYSTONE_MINIMAL_X11)
    target_compile_definitions(Keystone PUBLIC
        JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0 JUCE_USE_XRENDER=0 JUCE_ALSA=0)
endif()

# Humble Bexar bear head logo for the faceplate label (Source/BexarLogo.h)
juce_add_binary_data(KeystoneBexarLogoData HEADER_NAME BexarLogoData.h NAMESPACE BexarLogoData SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/Resources/logo/humble-bexar-bear-head.png
    ${CMAKE_CURRENT_SOURCE_DIR}/Resources/logo/humble-bexar-bear-head-cream.png)
set_target_properties(KeystoneBexarLogoData PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_link_libraries(Keystone PRIVATE KeystoneBexarLogoData)

target_link_libraries(Keystone
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------- screenshot tool
if(KEYSTONE_SNAPSHOT)
    add_executable(keystone_snapshot tools/snapshot.cpp)
    target_link_libraries(keystone_snapshot PRIVATE Keystone)
    target_include_directories(keystone_snapshot PRIVATE Source $<TARGET_PROPERTY:Keystone,INCLUDE_DIRECTORIES>)
    target_compile_definitions(keystone_snapshot PRIVATE $<TARGET_PROPERTY:Keystone,COMPILE_DEFINITIONS>)
endif()
