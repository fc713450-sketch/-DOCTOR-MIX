cmake_minimum_required(VERSION 3.22)

project(DOCTOR_MIX VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ------------------------------------------------------------------------------
# JUCE 8 Configuration
# Version pinned for reproducible builds: 8.0.18-security
# Users may pass -DJUCE_DIR=/path/to/JUCE to use a local checkout.
# ------------------------------------------------------------------------------
set(DOCTOR_MIX_JUCE_TAG "8.0.18-security" CACHE STRING "JUCE git tag to fetch if JUCE_DIR is not provided")
set(JUCE_DIR "" CACHE PATH "Optional path to a local JUCE source directory")

if(JUCE_DIR AND EXISTS "${JUCE_DIR}/CMakeLists.txt")
    message(STATUS "Using local JUCE from: ${JUCE_DIR}")
    add_subdirectory("${JUCE_DIR}" "${CMAKE_BINARY_DIR}/JUCE" EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    message(STATUS "Fetching JUCE ${DOCTOR_MIX_JUCE_TAG}...")
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        ${DOCTOR_MIX_JUCE_TAG}
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(JUCE)
endif()

# ------------------------------------------------------------------------------
# Plugin Target Definition
# ------------------------------------------------------------------------------
juce_add_plugin(DOCTOR_MIX
    COMPANY_NAME                "JL PRODUCIENDO"
    COMPANY_WEBSITE             "https://github.com/jlproduciendo/DOCTOR-MIX"
    COMPANY_EMAIL               "soporte@jlproduciendo.com"
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    PLUGIN_MANUFACTURER_CODE    JLpr
    PLUGIN_CODE                 DMix
    FORMATS                     VST3 Standalone
    PRODUCT_NAME                "DOCTOR MIX"
    BUNDLE_ID                   "com.jlproduciendo.doctormix"
    VST3_CATEGORIES             "Fx" "Analyzer"
    DESCRIPTION                 "Analizador de mezcla inteligente - JL PRODUCIENDO"
)

# Source files
set(DOCTOR_MIX_SOURCES
    Source/PluginProcessor.h
    Source/PluginProcessor.cpp
    Source/PluginEditor.h
    Source/PluginEditor.cpp

    Source/Utilities/Constants.h
    Source/Utilities/ColorPalette.h

    Source/DSP/FFTAnalyzer.h
    Source/DSP/FFTAnalyzer.cpp
    Source/DSP/LevelAnalyzer.h
    Source/DSP/LevelAnalyzer.cpp
    Source/DSP/StereoAnalyzer.h
    Source/DSP/StereoAnalyzer.cpp
    Source/DSP/DynamicAnalyzer.h
    Source/DSP/DynamicAnalyzer.cpp
    Source/DSP/AudioAnalyzer.h
    Source/DSP/AudioAnalyzer.cpp

    Source/Analysis/FrequencyAnalysis.h
    Source/Analysis/FrequencyAnalysis.cpp
    Source/Analysis/VocalAnalysis.h
    Source/Analysis/VocalAnalysis.cpp
    Source/Analysis/MixDiagnostics.h
    Source/Analysis/MixDiagnostics.cpp
    Source/Analysis/RecommendationEngine.h
    Source/Analysis/RecommendationEngine.cpp

    Source/Reports/ReportGenerator.h
    Source/Reports/ReportGenerator.cpp

    Source/GUI/CustomLookAndFeel.h
    Source/GUI/CustomLookAndFeel.cpp
    Source/GUI/HeaderComponent.h
    Source/GUI/HeaderComponent.cpp
    Source/GUI/NavigationTabs.h
    Source/GUI/NavigationTabs.cpp
    Source/GUI/SpectrumComponent.h
    Source/GUI/SpectrumComponent.cpp
    Source/GUI/MeterComponent.h
    Source/GUI/MeterComponent.cpp
    Source/GUI/AnalysisCards.h
    Source/GUI/AnalysisCards.cpp
    Source/GUI/DetailViews.h
    Source/GUI/DetailViews.cpp
    Source/GUI/MainInterface.h
    Source/GUI/MainInterface.cpp
)

target_sources(DOCTOR_MIX PRIVATE ${DOCTOR_MIX_SOURCES})

target_include_directories(DOCTOR_MIX PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
)

target_compile_definitions(DOCTOR_MIX PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_STRICT_REFCOUNTEDPOINTER=1
    JUCE_MODAL_LOOPS_PERMITTED=0
    DOCTOR_MIX_VERSION_STRING="${PROJECT_VERSION}"
)

if(MSVC)
    target_compile_options(DOCTOR_MIX PRIVATE /utf-8 /W3 /permissive- /bigobj)
    target_compile_definitions(DOCTOR_MIX PRIVATE NOMINMAX _CRT_SECURE_NO_WARNINGS)
else()
    target_compile_options(DOCTOR_MIX PRIVATE -Wall -Wextra -Wno-unused-parameter)
endif()

target_link_libraries(DOCTOR_MIX
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

# ------------------------------------------------------------------------------
# Optional DSP/Analysis Unit Test Executable (enabled with -DDOCTOR_MIX_BUILD_TESTS=ON)
# ------------------------------------------------------------------------------
option(DOCTOR_MIX_BUILD_TESTS "Build standalone C++ verification tests for DSP and diagnostics" OFF)
if(DOCTOR_MIX_BUILD_TESTS)
    enable_testing()
    add_executable(doctor_mix_tests
        Tests/DSPVerificationTests.cpp
        Source/DSP/FFTAnalyzer.cpp
        Source/DSP/LevelAnalyzer.cpp
        Source/DSP/StereoAnalyzer.cpp
        Source/DSP/DynamicAnalyzer.cpp
        Source/DSP/AudioAnalyzer.cpp
        Source/Analysis/FrequencyAnalysis.cpp
        Source/Analysis/VocalAnalysis.cpp
        Source/Analysis/MixDiagnostics.cpp
        Source/Analysis/RecommendationEngine.cpp
        Source/Reports/ReportGenerator.cpp
    )
    target_include_directories(doctor_mix_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source")
    target_compile_definitions(doctor_mix_tests PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_STRICT_REFCOUNTEDPOINTER=1
    )
    target_link_libraries(doctor_mix_tests PRIVATE juce::juce_core juce::juce_audio_basics juce::juce_dsp)
    if(MSVC)
        target_compile_options(doctor_mix_tests PRIVATE /utf-8 /W3)
    endif()
    add_test(NAME doctor_mix_tests COMMAND doctor_mix_tests)
endif()
