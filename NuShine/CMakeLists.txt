cmake_minimum_required(VERSION 3.22)
project(NuShine VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# JUCE location (same pattern as NuDouble/NuLevel/NuReel/NuVerb): beside
# the project, else the shared dev-tree checkout. Override: -DJUCE_DIR=...
set(_NUSHINE_DEFAULT_JUCE "${CMAKE_CURRENT_SOURCE_DIR}/../JUCE")
if(NOT EXISTS "${_NUSHINE_DEFAULT_JUCE}/CMakeLists.txt")
    set(_NUSHINE_DEFAULT_JUCE "/home/hatch/workspace/pro-tools-plugin-src/JUCE")
endif()
set(JUCE_DIR "${_NUSHINE_DEFAULT_JUCE}" CACHE PATH "Path to JUCE")
add_subdirectory(${JUCE_DIR} JUCE)

set(NUSHINE_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND NUSHINE_FORMATS AU)
endif()

set(NUSHINE_VST3_MANIFEST_ARG "")
if(NOT CMAKE_HOST_SYSTEM_NAME STREQUAL CMAKE_SYSTEM_NAME)
    set(NUSHINE_VST3_MANIFEST_ARG VST3_AUTO_MANIFEST FALSE)
endif()

juce_add_plugin(NuShine
    ${NUSHINE_VST3_MANIFEST_ARG}
    VERSION 1.0.0
    COMPANY_NAME "NuWorld Inc"
    COMPANY_WEBSITE ""
    PLUGIN_MANUFACTURER_CODE NuWo
    PLUGIN_CODE NuSh
    FORMATS ${NUSHINE_FORMATS}
    PRODUCT_NAME "NuShine"
    DESCRIPTION "Vocal finisher: de-esser, air and presence polish"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES "Fx")

juce_generate_juce_header(NuShine)

# Face artwork EXTRACTED FROM THE APPROVED STILL by
# Assets/extract_assets.py (knobs, screws, face and panel textures —
# live and bypassed variants) and embedded, following the NuLevel
# approach.
juce_add_binary_data(NuShineAssets SOURCES
    Assets/face_bg.png
    Assets/face_bg_grey.png
    Assets/knob.png
    Assets/knob_grey.png
    Assets/panel_tex.png
    Assets/panel_tex_grey.png
    Assets/screw.png
    Assets/screw_grey.png)

target_sources(NuShine PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_include_directories(NuShine PRIVATE Source)

if(WIN32 AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_compile_options(NuShine PRIVATE -include cstring)
endif()

target_compile_definitions(NuShine PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(NuShine PRIVATE
    NuShineAssets
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags)

# Duke's bench harness.
juce_add_console_app(NuShineTest PRODUCT_NAME "NuShineTest")
juce_generate_juce_header(NuShineTest)
target_sources(NuShineTest PRIVATE Tests/TestMain.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_include_directories(NuShineTest PRIVATE Source)
target_compile_definitions(NuShineTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(NuShineTest PRIVATE
    NuShineAssets
    juce::juce_audio_utils
    juce::juce_audio_formats
    juce::juce_dsp
    juce::juce_recommended_config_flags)

# Editor snapshot tool for the face pass.
juce_add_console_app(NuShineShot PRODUCT_NAME "NuShineShot")
juce_generate_juce_header(NuShineShot)
target_sources(NuShineShot PRIVATE Tests/EditorShot.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_include_directories(NuShineShot PRIVATE Source)
target_compile_definitions(NuShineShot PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(NuShineShot PRIVATE
    NuShineAssets
    juce::juce_audio_utils
    juce::juce_audio_formats
    juce::juce_dsp
    juce::juce_recommended_config_flags)

# Offline WAV renderer: raw vs shined A/B (level-matched).
juce_add_console_app(NuShineRender PRODUCT_NAME "NuShineRender")
juce_generate_juce_header(NuShineRender)
target_sources(NuShineRender PRIVATE Tests/RenderMain.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_include_directories(NuShineRender PRIVATE Source)
target_compile_definitions(NuShineRender PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(NuShineRender PRIVATE
    NuShineAssets
    juce::juce_audio_utils
    juce::juce_audio_formats
    juce::juce_dsp
    juce::juce_recommended_config_flags)
