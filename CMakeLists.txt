cmake_minimum_required(VERSION 3.22)

project(JugueteriaSynth VERSION 0.2.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# --- JUCE (se descarga solo la primera vez) ---------------------------------
include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.8
    GIT_SHALLOW    ON)
FetchContent_MakeAvailable(JUCE)

# --- Plugin -----------------------------------------------------------------
juce_add_plugin(JugueteriaSynth
    COMPANY_NAME                "Jugueteria Audio"
    PLUGIN_MANUFACTURER_CODE    Jgte
    PLUGIN_CODE                 Jsyn
    PRODUCT_NAME                "Jugueteria Synth"
    FORMATS                     VST3 Standalone
    IS_SYNTH                    TRUE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Instrument Synth)

juce_generate_juce_header(JugueteriaSynth)

target_sources(JugueteriaSynth PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
    Source/SoundLibrary.h
    Source/ToyEngine.h
    Source/ToyLookAndFeel.h
    Source/Pages.h
    Source/DrawPage.h
    Source/Mascot.h)

target_compile_definitions(JugueteriaSynth PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

# Los textos llevan acentos y ñ: que MSVC lea el codigo fuente como UTF-8
target_compile_options(JugueteriaSynth PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/utf-8>)

target_link_libraries(JugueteriaSynth
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
