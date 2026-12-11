cmake_minimum_required(VERSION 3.22)

set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
project(Juanigator VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.12
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

if(APPLE)
    set(JGTR_FORMATS AU VST3)
else()
    set(JGTR_FORMATS VST3)
endif()

juce_add_plugin(Juanigator
    COMPANY_NAME "Juanigator"
    BUNDLE_ID "com.juanigator.juanigator"
    PLUGIN_MANUFACTURER_CODE Jgtr
    PLUGIN_CODE Jngt
    FORMATS ${JGTR_FORMATS}
    PRODUCT_NAME "Juanigator"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    AU_MAIN_TYPE kAudioUnitType_Effect
    VST3_CATEGORIES Fx Reverb Delay)

set(JGTR_DSP_SOURCES
    Source/dsp/Convolver.cpp
    Source/dsp/IRGen.cpp
    Source/dsp/Lofi.cpp
    Source/dsp/Granular.cpp
    Source/dsp/Underwater.cpp
    Source/dsp/Engine.cpp
    Source/Printer.cpp)

target_sources(Juanigator PRIVATE
    ${JGTR_DSP_SOURCES}
    Source/Params.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/ui/Mascot.cpp
    Source/ui/PixelWorld.cpp
    Source/ui/FlipIntro.cpp
    Source/ui/Horror.cpp
    Source/ui/Water.cpp)

if(APPLE)
    enable_language(OBJCXX)
    target_sources(Juanigator PRIVATE Source/ui/WindowGhost.mm)
else()
    target_sources(Juanigator PRIVATE Source/ui/WindowGhost.cpp)
endif()

set(JGTR_DEFS
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_compile_definitions(Juanigator PUBLIC ${JGTR_DEFS})
target_link_libraries(Juanigator
    PRIVATE juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# Tests de DSP (no forman parte del plugin)
option(JGTR_BUILD_TESTS "Compilar tests de DSP" OFF)
if(JGTR_BUILD_TESTS)
    juce_add_console_app(JuanigatorTests PRODUCT_NAME "JuanigatorTests")
    target_sources(JuanigatorTests PRIVATE tests/Tests.cpp ${JGTR_DSP_SOURCES})
    target_include_directories(JuanigatorTests PRIVATE Source)
    target_compile_definitions(JuanigatorTests PRIVATE ${JGTR_DEFS})
    target_link_libraries(JuanigatorTests
        PRIVATE juce::juce_audio_formats juce::juce_dsp
        PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
endif()

# Captura de la interfaz (solo desarrollo)
option(JGTR_BUILD_SNAPSHOT "Compilar herramienta de captura de la UI" OFF)
if(JGTR_BUILD_SNAPSHOT)
    juce_add_console_app(JuanigatorSnapshot PRODUCT_NAME "JuanigatorSnapshot")
    target_sources(JuanigatorSnapshot PRIVATE tests/Snapshot.cpp)
    target_include_directories(JuanigatorSnapshot PRIVATE Source)
    target_compile_definitions(JuanigatorSnapshot PRIVATE ${JGTR_DEFS} JUCE_STANDALONE_APPLICATION=1)
    target_link_libraries(JuanigatorSnapshot PRIVATE Juanigator juce::juce_audio_utils juce::juce_dsp)
endif()
