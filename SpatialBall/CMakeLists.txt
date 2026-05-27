cmake_minimum_required(VERSION 3.15)
project(SpatialBall VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ==============================================================================
# JUCE doit être cloné dans le dossier ./JUCE
# git clone https://github.com/juce-framework/JUCE.git
# ==============================================================================
add_subdirectory(JUCE)

juce_add_plugin(SpatialBall
    COMPANY_NAME                "Lir-6"
    COMPANY_WEBSITE             "https://example.com"
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     TRUE
    PLUGIN_MANUFACTURER_CODE    Lr6P
    PLUGIN_CODE                 Bwls
    FORMATS                     VST3 AU Standalone
    PRODUCT_NAME                "Bowls"
    BUNDLE_ID                   "com.lir6.bowls"
    VST3_CATEGORIES             "Spatial"
)

juce_generate_juce_header(SpatialBall)

target_sources(SpatialBall
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
)

target_compile_definitions(SpatialBall
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
)

target_link_libraries(SpatialBall
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
