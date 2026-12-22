cmake_minimum_required (VERSION 3.22)
project (NEOREDLINE VERSION 1.2.0)

set (CMAKE_CXX_STANDARD 17)
set (CMAKE_CXX_STANDARD_REQUIRED ON)
if (IOS)
    # iPad: only REDLINE SYNTH is built (an AUv3 instrument, see below)
    set (CMAKE_OSX_DEPLOYMENT_TARGET "16.0" CACHE STRING "")
elseif (APPLE)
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

# LAME, the MP3 encoder behind REDLINE SYNTH's EXPORT .MP3 (bundled, LGPL)
add_subdirectory (third_party/lame)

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

if (NOT IOS)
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
    VST3_CATEGORIES Instrument
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD ${NR_COPY_AFTER_BUILD}
    AU_MAIN_TYPE kAudioUnitType_MIDIProcessor)

target_sources (NeoRedline PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_definitions (NeoRedline PUBLIC NR_DIAG=$<BOOL:${NR_DEV}> JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries (NeoRedline PRIVATE juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
endif()

# REDLINE SYNTH: the same sequencer with a built-in synthesizer, as an instrument (Audio Unit "aumu", VST3, and on
# macOS a standalone app). It is a second plugin because a plugin build has exactly one Audio Unit type:
# "aumi" (MIDI effect) for NEO // REDLINE, "aumu" (instrument) for this one.
if (IOS)
    set (RS_FORMATS AUv3 Standalone)   # on iOS the Standalone app is the container that carries the AUv3 extension
elseif (APPLE)
    set (RS_FORMATS AU VST3 Standalone)
else()
    set (RS_FORMATS VST3)
endif()
# The bundle ID is registered to Fisher Dynamics' Apple developer team. Anyone building the iPad version with their own
# team must use their own, e.g. -DNR_SYNTH_BUNDLE_ID=com.yourname.redlinesynth (the iPad build script is kept on the local branch ipad-archive).
set (NR_SYNTH_BUNDLE_ID "com.fisherdynamics.redlinesynth" CACHE STRING "Bundle ID of REDLINE SYNTH")
if (IOS)
    set (RS_ICON "${CMAKE_CURRENT_SOURCE_DIR}/assets/AppIcon-ios-1024.png")   # full-bleed and opaque: iOS draws the rounded corners itself
else()
    set (RS_ICON "${CMAKE_CURRENT_SOURCE_DIR}/assets/AppIcon-1024.png")
endif()
juce_add_plugin (RedlineSynth
    COMPANY_NAME "Fisher Dynamics"
    BUNDLE_ID "${NR_SYNTH_BUNDLE_ID}"
    PLUGIN_MANUFACTURER_CODE Fsdy
    PLUGIN_CODE Nrsy
    FORMATS ${RS_FORMATS}
    PRODUCT_NAME "REDLINE SYNTH"
    PLUGIN_NAME "REDLINE SYNTH"
    DESCRIPTION "Chord sequencer with a built-in synthesizer"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD ${NR_COPY_AFTER_BUILD}
    ICON_BIG "${RS_ICON}"   # the standalone app's icon (source: assets/AppIcon.svg)
    TARGETED_DEVICE_FAMILY "2"   # iPad only (Logic Pro for iPad); ignored elsewhere
    IPAD_SCREEN_ORIENTATIONS UIInterfaceOrientationLandscapeLeft UIInterfaceOrientationLandscapeRight
    AU_MAIN_TYPE kAudioUnitType_MusicDevice)
target_sources (RedlineSynth PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/SynthPanel.cpp)
target_compile_definitions (RedlineSynth PUBLIC NR_SYNTH=1 NR_DIAG=0 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries (RedlineSynth PRIVATE juce::juce_audio_utils mp3lame PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

# engine unit tests (plain C++)
if (NOT IOS)
add_executable (NeoRedlineTests tests/engine_test.cpp)
target_link_libraries (NeoRedlineTests PRIVATE mp3lame)
if (MSVC)
    # the test program keeps many sequences on its stack (a Pattern is about 6 kB, a LayeredEngine 20 kB); Windows' default is 1 MB
    target_link_options (NeoRedlineTests PRIVATE /STACK:33554432)
endif()

# offline renderer for the synth's factory sounds: WAV previews and measurements (plain C++)
add_executable (RedlineSynthRender tools/RenderPresets.cpp)
endif()

# headless UI snapshot tool (development only)
option (C8_SNAPSHOT "Build the UI snapshot tool (needs a display / xvfb on Linux)" OFF)
if (C8_SNAPSHOT AND NOT IOS)
    juce_add_console_app (C8Snapshot PRODUCT_NAME "C8Snapshot")
    target_sources (C8Snapshot PRIVATE tools/Snapshot.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_compile_definitions (C8Snapshot PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="NEO // REDLINE"
        JucePlugin_IsSynth=0 JucePlugin_WantsMidiInput=1 JucePlugin_ProducesMidiOutput=1 JucePlugin_IsMidiEffect=1)
    target_link_libraries (C8Snapshot PRIVATE juce::juce_audio_utils juce::juce_recommended_config_flags)

    # the same renderer, built as REDLINE SYNTH: checks the synthesizer path and draws the SYNTH page
    juce_add_console_app (C8SnapshotSynth PRODUCT_NAME "C8SnapshotSynth")
    target_sources (C8SnapshotSynth PRIVATE tools/Snapshot.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/SynthPanel.cpp)
    target_compile_definitions (C8SnapshotSynth PRIVATE NR_SYNTH=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="REDLINE SYNTH"
        JucePlugin_IsSynth=1 JucePlugin_WantsMidiInput=1 JucePlugin_ProducesMidiOutput=0 JucePlugin_IsMidiEffect=0)
    target_link_libraries (C8SnapshotSynth PRIVATE juce::juce_audio_utils mp3lame juce::juce_recommended_config_flags)
endif()
