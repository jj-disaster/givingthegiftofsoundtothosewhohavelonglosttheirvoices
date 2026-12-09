cmake_minimum_required(VERSION 3.24)

project(GranTests VERSION 0.0.1)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_XCODE_GENERATE_SCHEME OFF)
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

# Bring in JUCE from the local checkout
add_subdirectory($ENV{HOME}/JUCE juce)
set(STK_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/stk/include")
set(STK_SRC_DIR "${CMAKE_CURRENT_SOURCE_DIR}/stk/src")

# 2) Collect / glob together all stk source files but exclude stuff related
#    to drivers and usb devices and file loading that will be handled by JUCE
#    in our use case.
file(GLOB STK_SOURCES "${STK_SRC_DIR}/*.cpp")
list(FILTER STK_SOURCES EXCLUDE REGEX "Rt(Audio|Midi|WvIn|WvOut|Tcp|Udp).*")
list(FILTER STK_SOURCES EXCLUDE REGEX "(Thread|Mutex|Socket|Tcp).*")

# 3) Add STK as a library and call it "stk_core"
add_library(stk_core OBJECT ${STK_SOURCES})

# 4) Specify include directory, i.e. the location of STK header files
target_include_directories(stk_core PUBLIC ${STK_INCLUDE_DIR})

# 5) Specify compiler flags depending on OS
if(WIN32)
    target_compile_definitions(stk_core PRIVATE __WINDOWS_MM__)
elseif(APPLE)
    target_compile_definitions(stk_core PRIVATE __MACOSX_CORE__)
else()
    target_compile_definitions(stk_core PRIVATE __LINUX_ALSA__)
endif()

# 6) CRITICAL FOR JUCE: Force STK to use 32-bit floats natively inside StkFrames
#    to avoid constantly converting float* to double* back and forth.
target_compile_definitions(stk_core PUBLIC __FITSTK_FLOAT__)

# Make sure you include any new source files here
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

juce_add_binary_data(AudioFileBinaryData
        SOURCES
        "Audio/guitar.wav"
        "Audio/sax.wav"
        "Audio/horns.wav")

# Change these to your own preferences
juce_add_plugin(${PROJECT_NAME}
        COMPANY_NAME calarts_iccc
        IS_SYNTH FALSE
        NEEDS_MIDI_INPUT TRUE
        NEEDS_MIDI_OUTPUT FALSE
        IS_MIDI_EFFECT FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS FALSE
        JUCE_VST3_CAN_REPLACE_VST2 FALSE
        COPY_PLUGIN_AFTER_BUILD TRUE
        VST3_COPY_DIR "/Library/Audio/Plug-Ins/VST3"
        PLUGIN_MANUFACTURER_CODE Iccc
        PLUGIN_CODE Sint
        FORMATS VST3 AU Standalone
        PRODUCT_NAME "GranTests"
)

# How we want our SourceFiles to appear in our IDE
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
        stk_core
        juce::juce_analytics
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
