cmake_minimum_required(VERSION 3.22)
project(Jzare VERSION 3.3.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.6
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(Jzare
    COMPANY_NAME "Jzare"
    PLUGIN_MANUFACTURER_CODE Jzre
    PLUGIN_CODE Jz01
    FORMATS VST3
    PRODUCT_NAME "Jzare"
    VERSION 3.3.0
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
)

juce_generate_juce_header(Jzare)

# Integrated Jzare logo (turquoise on white), embedded in the binary so the
# plug-in never needs an external image file at load time.
juce_add_binary_data(JzareBinaryData
    HEADER_NAME JzareBinaryData.h
    NAMESPACE JzareBinaryData
    SOURCES assets/jzare-logo-turquoise.png
)

target_sources(Jzare PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/JzarePresets.h
)

target_compile_definitions(Jzare PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(Jzare PRIVATE
    JzareBinaryData
    juce::juce_audio_utils
    juce::juce_dsp
)
