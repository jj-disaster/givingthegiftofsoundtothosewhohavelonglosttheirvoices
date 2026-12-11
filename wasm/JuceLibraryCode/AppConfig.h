#pragma once

//==============================================================================
// JUCE module configuration for the Emscripten / WebAssembly build.
//
// This file is force-included into every translation unit by the Makefile so
// that the JUCE modules pick up the same settings as the desktop build.
//==============================================================================

#define JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED 1

#define JUCE_MODULE_AVAILABLE_juce_core                 1
#define JUCE_MODULE_AVAILABLE_juce_cryptography         0
#define JUCE_MODULE_AVAILABLE_juce_data_structures      1
#define JUCE_MODULE_AVAILABLE_juce_events               1
#define JUCE_MODULE_AVAILABLE_juce_graphics             1
#define JUCE_MODULE_AVAILABLE_juce_gui_basics           1
#define JUCE_MODULE_AVAILABLE_juce_gui_extra            1
#define JUCE_MODULE_AVAILABLE_juce_audio_basics         1
#define JUCE_MODULE_AVAILABLE_juce_audio_devices        1
#define JUCE_MODULE_AVAILABLE_juce_audio_formats        1
#define JUCE_MODULE_AVAILABLE_juce_audio_processors     1
#define JUCE_MODULE_AVAILABLE_juce_audio_utils          1
#define JUCE_MODULE_AVAILABLE_juce_dsp                  1

// Standalone (not a plugin bundle) and no desktop-only integrations.
#define JUCE_STANDALONE_APPLICATION 1

// Normally injected by the plugin's generated JucePluginDefines.h. The web demo
// hosts the processor directly, so provide the one symbol the sources use.
#define JucePlugin_Name "GivingTheGift"
#define JUCE_USE_CURL               0
#define JUCE_WEB_BROWSER            0
#define JUCE_USE_FREETYPE           1

// Don't show JUCE's splash screen or try to report usage from the browser.
#define JUCE_DISPLAY_SPLASH_SCREEN  0
#define JUCE_REPORT_APP_USAGE       0

// The web build does not host plugins; disable all plugin format scanners.
#define JUCE_PLUGINHOST_VST         0
#define JUCE_PLUGINHOST_VST3        0
#define JUCE_PLUGINHOST_AU          0
#define JUCE_PLUGINHOST_LADSPA      0
