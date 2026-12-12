cmake_minimum_required (VERSION 3.22)
project (NEOREDLINE VERSION 1.1.0)

set (CMAKE_CXX_STANDARD 17)
set (CMAKE_CXX_STANDARD_REQUIRED ON)
if (APPLE)
    set (CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")
    set (CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
endif()

# JUCE: use a local copy if present, otherwise download it.
if (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
    add_subdirectory (JUCE)
else()
    include (FetchContent)
    FetchContent_Declare (juce GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable (juce)
endif()

# Let the AU report Logic's recording state (see cmake/patch_juce.cmake)
if (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
    set (NEO_JUCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/JUCE")
else()
    set (NEO_JUCE_DIR "${juce_SOURCE_DIR}")
endif()
include ("${CMAKE_CURRENT_SOURCE_DIR}/cmake/patch_juce.cmake")

option (NR_COPY_AFTER_BUILD "Install the plugin into the user's plug-in folder after building" ON)
option (NR_DEV "Diagnostic build: separate 'NEO // REDLINE DEV' plugin with on-screen counters" OFF)

if (NR_DEV)
    set (NR_PRODUCT "NEO REDLINE DEV")
    set (NR_PLUGIN_NAME "NEO // REDLINE DEV")
    set (NR_CODE Nrdv)
    set (NR_BUNDLE "com.fisherdynamics.neoredline.dev")
    set (NR_COPY_AFTER_BUILD ON)
else()
    set (NR_PRODUCT "NEO REDLINE")
    set (NR_PLUGIN_NAME "NEO // REDLINE")
    set (NR_CODE Nrdl)
    set (NR_BUNDLE "com.fisherdynamics.neoredline")
endif()

if (APPLE)
    set (C8_FORMATS AU VST3)
else()
    set (C8_FORMATS VST3)
endif()

juce_add_plugin (NeoRedline
    COMPANY_NAME "Fisher Dynamics"
    BUNDLE_ID "${NR_BUNDLE}"
    PLUGIN_MANUFACTURER_CODE Fsdy
    PLUGIN_CODE ${NR_CODE}
    FORMATS ${C8_FORMATS}
    PRODUCT_NAME "${NR_PRODUCT}"
    PLUGIN_NAME "${NR_PLUGIN_NAME}"
    DESCRIPTION "MIDI chord sequencer"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    IS_MIDI_EFFECT TRUE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD ${NR_COPY_AFTER_BUILD}
    AU_MAIN_TYPE kAudioUnitType_MIDIProcessor)

target_sources (NeoRedline PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_definitions (NeoRedline PUBLIC NR_DIAG=$<BOOL:${NR_DEV}> JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries (NeoRedline PRIVATE juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

# engine unit tests (plain C++)
add_executable (NeoRedlineTests tests/engine_test.cpp)

# headless UI snapshot tool (development only)
option (C8_SNAPSHOT "Build the UI snapshot tool (needs a display / xvfb on Linux)" OFF)
if (C8_SNAPSHOT)
    juce_add_console_app (C8Snapshot PRODUCT_NAME "C8Snapshot")
    target_sources (C8Snapshot PRIVATE tools/Snapshot.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_compile_definitions (C8Snapshot PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="NEO // REDLINE"
        JucePlugin_IsSynth=0 JucePlugin_WantsMidiInput=1 JucePlugin_ProducesMidiOutput=1 JucePlugin_IsMidiEffect=1)
    target_link_libraries (C8Snapshot PRIVATE juce::juce_audio_utils juce::juce_recommended_config_flags)
endif()
