#pragma once

#include "PluginProcessor.h"
#include "WaveformDisplay.h"
#include "VoiceBoxOverlay.h"

//==============================================================================
class GivingTheGiftAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit GivingTheGiftAudioProcessorEditor (GivingTheGiftAudioProcessor&);
    ~GivingTheGiftAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    GivingTheGiftAudioProcessor& audioProcessor;

    WaveformDisplay waveformDisplay;
    VoiceBoxOverlay voiceBoxOverlay;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GivingTheGiftAudioProcessorEditor)
};
