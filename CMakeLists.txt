cmake_minimum_required(VERSION 3.22)

# JUCE 7 nutzt add_custom_command(TARGET ... DEPENDS); mit CMake 3.31+ defaultmäßig OLD
# halten, damit die JUCE-Build-Skripte ohne Developer-Warnungen konfigurieren.
if(POLICY CMP0175)
    set(CMAKE_POLICY_DEFAULT_CMP0175 OLD)
endif()

# ------------------------------------------------------------------------------
# Systemkompatibilität – MUSS vor project() gesetzt werden
# ------------------------------------------------------------------------------
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.15" CACHE STRING "Minimum macOS version" FORCE)
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Universal Binary" FORCE)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

if(APPLE)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -mmacosx-version-min=${CMAKE_OSX_DEPLOYMENT_TARGET}")
    if(DEFINED ENV{CXXFLAGS})
        set(ENV{CXXFLAGS} "$ENV{CXXFLAGS} -mmacosx-version-min=${CMAKE_OSX_DEPLOYMENT_TARGET}")
    else()
        set(ENV{CXXFLAGS} "-mmacosx-version-min=${CMAKE_OSX_DEPLOYMENT_TARGET}")
    endif()
endif()

project(DrumBox VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ------------------------------------------------------------------------------
# JUCE 7.0.12 ist unter ThirdParty/JUCE enthalten -> Offline-Build
# ------------------------------------------------------------------------------
include(FetchContent)
set(DRUMBOX_JUCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/JUCE")
if(EXISTS "${DRUMBOX_JUCE_DIR}/CMakeLists.txt")
    FetchContent_Declare(JUCE SOURCE_DIR "${DRUMBOX_JUCE_DIR}")
    message(STATUS "DrumBox: nutze mitgeliefertes JUCE unter ${DRUMBOX_JUCE_DIR}")
else()
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        7.0.12
        GIT_SHALLOW    TRUE
    )
endif()
FetchContent_MakeAvailable(JUCE)

if(APPLE)
    set(DRUMBOX_FORMATS VST3 AU Standalone)
else()
    set(DRUMBOX_FORMATS VST3 Standalone)
endif()

juce_add_plugin(DrumBox
    VERSION                     "1.0.0"
    COMPANY_NAME                "TEROTEKRA"
    COMPANY_COPYRIGHT           "Copyright 2026 TEROTEKRA"
    IS_SYNTH                    TRUE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    IS_MIC_ENABLED              FALSE
    PLUGIN_MANUFACTURER_CODE    TERO
    PLUGIN_CODE                 DrBx
    BUNDLE_ID                   "com.Terotekra.DrumBox"
    FORMATS                     ${DRUMBOX_FORMATS}
    PRODUCT_NAME                "DrumBox"
    PLUGIN_NAME                 "DrumBox"
    COPY_PLUGIN_AFTER_BUILD     FALSE
)

target_sources(DrumBox PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/DrumSynth.cpp
    Source/EffectsDSP.cpp
    Source/BusCompressor.cpp
    Source/DrumKits.cpp
    Source/DelaySync.h
    Source/BusCompressor.h
    Source/DrumKits.h
    Source/DrumBoxLookAndFeel.h
)

target_include_directories(DrumBox PRIVATE Source)

target_compile_definitions(DrumBox PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
)

# AppleClang 17 meldet eine unbenutzte Variable im mitgelieferten JUCE 7-Code;
# diese Interface-Library wird NACH juce_recommended_warning_flags gelinkt,
# damit die Unterdrückung nicht wieder von -Wall überschrieben wird.
if(APPLE)
    add_library(DrumBoxWarningSuppress INTERFACE)
    target_compile_options(DrumBoxWarningSuppress INTERFACE -Wno-unused-but-set-variable)
endif()

target_link_libraries(DrumBox PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
    $<$<PLATFORM_ID:Darwin>:DrumBoxWarningSuppress>
)

if(APPLE)
    # Menüleisten-Name der Standalone-App auf "DrumBox" setzen (vor dem Signieren)
    add_custom_command(TARGET DrumBox_Standalone POST_BUILD
        COMMAND /usr/libexec/PlistBuddy -c "Set :CFBundleName DrumBox"
                "$<TARGET_BUNDLE_CONTENT_DIR:DrumBox_Standalone>/Info.plist"
        COMMAND /usr/libexec/PlistBuddy -c "Set :CFBundleDisplayName DrumBox"
                "$<TARGET_BUNDLE_CONTENT_DIR:DrumBox_Standalone>/Info.plist"
        COMMENT "Setting standalone menu bar name to DrumBox")

    # Apple Silicon (M1–M6) lädt arm64-Binaries nur mit Signatur – JUCE signiert
    # standardmässig nur VST3, deshalb alle drei Bundles adhoc signieren.
    foreach(target DrumBox_Standalone DrumBox_VST3 DrumBox_AU)
        add_custom_command(TARGET ${target} POST_BUILD
            COMMAND codesign --force --sign - "$<TARGET_BUNDLE_DIR:${target}>"
            COMMENT "Ad-hoc signing ${target} for Apple Silicon")
    endforeach()
endif()
