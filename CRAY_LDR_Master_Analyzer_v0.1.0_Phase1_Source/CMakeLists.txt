cmake_minimum_required(VERSION 3.22)

project(CrayLdrMasterAnalyzer VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4 /MP /permissive- /Zc:__cplusplus /utf-8)
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS NOMINMAX WIN32_LEAN_AND_MEAN)
endif()

option(CRAY_BUILD_STANDALONE "Build Standalone application alongside VST3" ON)

# JUCE 8.0.6 resolution: use local JUCE_DIR if supplied, otherwise FetchContent
set(JUCE_DIR "" CACHE PATH "Optional path to local JUCE 8.0.6 checkout")
if(JUCE_DIR AND EXISTS "${JUCE_DIR}/CMakeLists.txt")
    message(STATUS "Using local JUCE from: ${JUCE_DIR}")
    add_subdirectory("${JUCE_DIR}" "${CMAKE_BINARY_DIR}/juce_build")
else()
    include(FetchContent)
    message(STATUS "Fetching JUCE 8.0.6 via FetchContent...")
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.6
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(JUCE)
endif()

set(CRAY_PLUGIN_FORMATS VST3)
if(CRAY_BUILD_STANDALONE)
    list(APPEND CRAY_PLUGIN_FORMATS Standalone)
endif()

juce_add_plugin(CrayLdrMasterAnalyzer
    COMPANY_NAME "CRAY LDR"
    COMPANY_WEBSITE "https://crayldr.audio"
    COMPANY_EMAIL "support@crayldr.audio"
    BUNDLE_ID "com.crayldr.masteranalyzer"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE CrLd
    PLUGIN_CODE CrMa
    FORMATS ${CRAY_PLUGIN_FORMATS}
    PRODUCT_NAME "CRAY LDR - MASTER ANALYZER"
    VST3_CATEGORIES "Analyzer|Tools"
)

juce_generate_juce_header(CrayLdrMasterAnalyzer)

set(CRAY_SOURCES
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
    Source/Core/AnalysisData.h
    Source/Core/Presets.cpp
    Source/Core/Presets.h
    Source/Core/SessionState.cpp
    Source/Core/SessionState.h
    Source/Core/DemoDataGenerator.cpp
    Source/Core/DemoDataGenerator.h
    Source/Core/RealtimeMeterEngine.cpp
    Source/Core/RealtimeMeterEngine.h
    Source/Core/LoudnessMeter.cpp
    Source/Core/LoudnessMeter.h
    Source/UI/Theme/CrayTheme.cpp
    Source/UI/Theme/CrayTheme.h
    Source/UI/Components/HeaderBar.cpp
    Source/UI/Components/HeaderBar.h
    Source/UI/Components/LoudnessPanel.cpp
    Source/UI/Components/LoudnessPanel.h
    Source/UI/Components/PeaksPanel.cpp
    Source/UI/Components/PeaksPanel.h
    Source/UI/Components/StereoPanel.cpp
    Source/UI/Components/StereoPanel.h
    Source/UI/Components/TonalBalancePanel.cpp
    Source/UI/Components/TonalBalancePanel.h
    Source/UI/Components/SpectrumPanel.cpp
    Source/UI/Components/SpectrumPanel.h
    Source/UI/Components/AlertsHistoryBar.cpp
    Source/UI/Components/AlertsHistoryBar.h
    Source/UI/Components/SettingsOverlay.cpp
    Source/UI/Components/SettingsOverlay.h
)

target_sources(CrayLdrMasterAnalyzer PRIVATE ${CRAY_SOURCES})

target_include_directories(CrayLdrMasterAnalyzer PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/Source
)

target_compile_definitions(CrayLdrMasterAnalyzer PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_STRICT_REFCOUNTEDPOINTER=1
    CRAY_PHASE_1_DEMO_DATA=1
)

target_link_libraries(CrayLdrMasterAnalyzer
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)


# Deterministic DSP smoke tests. Built and executed by the Windows CI workflow.
juce_add_console_app(CrayLdrMeterCoreTests
    PRODUCT_NAME "CRAY LDR Meter Core Tests"
)
juce_generate_juce_header(CrayLdrMeterCoreTests)
target_sources(CrayLdrMeterCoreTests PRIVATE
    Tests/MeterCoreTests.cpp
    Source/Core/RealtimeMeterEngine.cpp
    Source/Core/RealtimeMeterEngine.h
    Source/Core/LoudnessMeter.cpp
    Source/Core/LoudnessMeter.h
)
target_include_directories(CrayLdrMeterCoreTests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/Source
)
target_compile_definitions(CrayLdrMeterCoreTests PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_UNIT_TESTS=0
)
target_link_libraries(CrayLdrMeterCoreTests PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags
)
