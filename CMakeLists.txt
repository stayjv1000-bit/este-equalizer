cmake_minimum_required(VERSION 3.22)

project(SimpleThreeBandEQ VERSION 1.0.0 LANGUAGES C CXX)

include(FetchContent)

# Pass -DJUCE_SOURCE_DIR=... to use an existing JUCE checkout.
if(DEFINED JUCE_SOURCE_DIR)
    add_subdirectory("${JUCE_SOURCE_DIR}" JUCE)
else()
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.17-security
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(SimpleThreeBandEQ
    COMPANY_NAME "Simple Audio"
    BUNDLE_ID "com.simpleaudio.threebandeq"
    PLUGIN_MANUFACTURER_CODE SmAu
    PLUGIN_CODE TbEQ
    FORMATS VST3
    PRODUCT_NAME "Simple Three Band EQ"
    DESCRIPTION "Three-band parametric equalizer"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Fx EQ
)

target_sources(SimpleThreeBandEQ PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
)

target_compile_features(SimpleThreeBandEQ PRIVATE cxx_std_17)

target_compile_definitions(SimpleThreeBandEQ PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(SimpleThreeBandEQ PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)
