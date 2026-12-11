#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "MyGranularSynth.h"

#include <memory>

//==============================================================================

class WaveformDisplay final : public juce::Component
{
public:
    WaveformDisplay();
    ~WaveformDisplay() override;
    void setSample (std::shared_ptr<const GrainSample> newSample);
    void paint (juce::Graphics&) override;
private:
    std::shared_ptr<const GrainSample> sample;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WaveformDisplay)
};
