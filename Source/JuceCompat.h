#pragma once

#include <juce_core/juce_core.h>

//==============================================================================
// Small compatibility helpers so the plugin sources build against both the
// desktop JUCE 8 SDK and the JUCE 5.4.7 Emscripten fork used for the web demo.
namespace juce_compat
{
    inline juce::Font font (float height)
    {
       #if JUCE_MAJOR_VERSION < 8
        return juce::Font (height);
       #else
        return juce::Font (juce::FontOptions (height));
       #endif
    }

   #if JUCE_MAJOR_VERSION < 6
    inline juce::String parameterID (const juce::String& id) { return id; }
   #else
    inline juce::ParameterID parameterID (const juce::String& id) { return { id, 1 }; }
   #endif
}
