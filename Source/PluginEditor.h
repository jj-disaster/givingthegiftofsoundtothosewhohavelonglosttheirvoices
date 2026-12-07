#pragma once

#include "PluginProcessor.h"
#include "WaveformDisplay.h"
#include "VoiceBoxOverlay.h"

//==============================================================================
class GranTestsAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit GranTestsAudioProcessorEditor (GranTestsAudioProcessor&);
    ~GranTestsAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    GranTestsAudioProcessor& audioProcessor;

    WaveformDisplay waveformDisplay;
    VoiceBoxOverlay voiceBoxOverlay;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GranTestsAudioProcessorEditor)
};
