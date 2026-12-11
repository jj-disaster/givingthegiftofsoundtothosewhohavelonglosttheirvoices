cmake_minimum_required(VERSION 3.24)

project(GivingTheGift VERSION 0.0.1 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_XCODE_GENERATE_SCHEME OFF)
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

# Default to a Release build for single-config generators (Ninja, Makefiles).
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
    set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS Debug Release RelWithDebInfo MinSizeRel)
endif()


# Use a local JUCE when JUCE_DIR is provided, otherwise grab JUCE  8.0.15.

set(JUCE_DIR "" CACHE PATH "Optional path to local JUCE")

if(JUCE_DIR)
    message(STATUS "Using local JUCE checkout: ${JUCE_DIR}")
    add_subdirectory("${JUCE_DIR}" juce)
else()
    include(FetchContent)

    message(STATUS "Fetching JUCE 8.0.15")
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.15
        GIT_SHALLOW    TRUE
        GIT_PROGRESS   TRUE
    )
    FetchContent_MakeAvailable(JUCE)
endif()

set(SourceFiles
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
        Source/PluginEditor.cpp
        Source/PluginEditor.h
        Source/MyGranularSynth.h
        Source/WaveformDisplay.h
        Source/WaveformDisplay.cpp
        Source/VoiceBoxOverlay.h
        Source/VoiceBoxOverlay.cpp
)

#audio written to binary
juce_add_binary_data(AudioFileBinaryData
        SOURCES
        "Audio/guitar.wav"
        "Audio/sax.wav"
        "Audio/horns.wav")

#plugin name
set(PLUGIN_DISPLAY_NAME "GivingTheGiftOfSoundToThoseWhoHaveLongLostTheirVoices" CACHE STRING "Name shown in DAWs")

#product name != display name
set(PLUGIN_PRODUCT_NAME "GivingTheGift" CACHE STRING "Bundle/product file name")
set(PLUGIN_DESCRIPTION "Giving the Gift of Sound to Those Who Have Long Lost Their Voices" CACHE STRING "Plugin description")

#au if you really want it
set(PLUGIN_FORMATS VST3 Standalone)
if(APPLE)
    list(PREPEND PLUGIN_FORMATS AU)
endif()

# Copying plugins outside the build directory is optional so the project builds
# without write access to the system plugin folders.

option(COPY_PLUGIN_AFTER_BUILD "Copy built plugins to the system plugin folder" OFF)
set(VST3_COPY_DIR "" CACHE PATH "Optional VST3 copy destination (only used when COPY_PLUGIN_AFTER_BUILD is ON)")

set(VST3_COPY_ARGS "")
if(VST3_COPY_DIR)
    set(VST3_COPY_ARGS VST3_COPY_DIR "${VST3_COPY_DIR}")
endif()

juce_add_plugin(${PROJECT_NAME}
        COMPANY_NAME calarts_iccc
        IS_SYNTH FALSE
        NEEDS_MIDI_INPUT TRUE
        NEEDS_MIDI_OUTPUT FALSE
        IS_MIDI_EFFECT FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS FALSE
        JUCE_VST3_CAN_REPLACE_VST2 FALSE
        COPY_PLUGIN_AFTER_BUILD ${COPY_PLUGIN_AFTER_BUILD}
        ${VST3_COPY_ARGS}
        PLUGIN_MANUFACTURER_CODE Iccc
        PLUGIN_CODE Sint
        FORMATS ${PLUGIN_FORMATS}
        PRODUCT_NAME "${PLUGIN_PRODUCT_NAME}"
        PLUGIN_NAME "${PLUGIN_DISPLAY_NAME}"
        DESCRIPTION "${PLUGIN_DESCRIPTION}"
)

# SourceFiles appearance in IDE
source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} FILES ${SourceFiles})

# Make the SourceFiles buildable
target_sources(${PROJECT_NAME} PRIVATE ${SourceFiles})

# These are some toggleable options from the JUCE CMake API
target_compile_definitions(${PROJECT_NAME}
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

# JUCE libraries to bring into our project
target_link_libraries(${PROJECT_NAME}
        PUBLIC
        AudioFileBinaryData
        juce::juce_audio_basics
        juce::juce_audio_formats
        juce::juce_audio_devices
        juce::juce_core
        juce::juce_data_structures
        juce::juce_graphics
        juce::juce_gui_basics
        juce::juce_gui_extra
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
