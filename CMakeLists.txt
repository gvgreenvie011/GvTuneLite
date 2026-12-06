cmake_minimum_required(VERSION 3.22)
project(GvTuneLite VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# JUCE: usa uma pasta local se JUCE_DIR for informado; senão baixa automaticamente.
set(JUCE_DIR "" CACHE PATH "Pasta local do JUCE (opcional)")
if(JUCE_DIR)
    add_subdirectory(${JUCE_DIR} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW ON)
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(GvTuneLite
    PRODUCT_NAME "Gv Tune Lite"
    COMPANY_NAME "Green View Records"
    BUNDLE_ID "com.greenviewrecords.gvtunelite"
    PLUGIN_MANUFACTURER_CODE GvRc
    PLUGIN_CODE GvTl
    FORMATS VST3 AU Standalone
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES Fx Pitch Shift
    AU_MAIN_TYPE kAudioUnitType_Effect
    COPY_PLUGIN_AFTER_BUILD FALSE)

juce_add_binary_data(GvTuneLiteData SOURCES
    Resources/gv_logo.png
    Resources/Michroma-Regular.ttf)

target_sources(GvTuneLite PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/PitchEngine.cpp)

target_compile_definitions(GvTuneLite PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(GvTuneLite
    PRIVATE
        GvTuneLiteData
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
