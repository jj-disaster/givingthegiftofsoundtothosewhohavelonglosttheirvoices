#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "MyGranularSynth.h"

#include <memory>

//==============================================================================

class WaveformDisplay final : public juce::Component,
                              private juce::ChangeListener
{
public:
    WaveformDisplay();
    ~WaveformDisplay() override;
    void setSample (std::shared_ptr<const GrainSample> newSample);
    void paint (juce::Graphics&) override;
private:
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    juce::AudioFormatManager formatManager;
    juce::AudioThumbnailCache thumbnailCache { 5 };
    juce::AudioThumbnail waveform { 512, formatManager, thumbnailCache };
    std::shared_ptr<const GrainSample> sample;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WaveformDisplay)
};
