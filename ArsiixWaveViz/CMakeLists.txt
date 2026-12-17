cmake_minimum_required(VERSION 3.22)
project(ArsiixWaveViz VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.6
    GIT_SHALLOW    ON)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(ArsiixWaveViz
    COMPANY_NAME            "Arsiix"
    PRODUCT_NAME            "Arsiix Wave Viz"
    PLUGIN_MANUFACTURER_CODE Arsx
    PLUGIN_CODE             Awv1
    FORMATS                 VST3 Standalone
    VST3_CATEGORIES         Fx Analyzer
    IS_SYNTH                FALSE
    NEEDS_MIDI_INPUT        FALSE
    NEEDS_MIDI_OUTPUT       FALSE
    IS_MIDI_EFFECT          FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(ArsiixWaveViz PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/Visualizer.cpp
    Source/Presets.cpp)

target_compile_definitions(ArsiixWaveViz PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0)

target_link_libraries(ArsiixWaveViz
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
