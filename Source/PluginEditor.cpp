#include "PluginEditor.h"

//==============================================================================
GivingTheGiftAudioProcessorEditor::GivingTheGiftAudioProcessorEditor (GivingTheGiftAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    waveformDisplay.setSample (audioProcessor.getGrainSample());
    addAndMakeVisible (waveformDisplay);
    voiceBoxOverlay.setParameters (audioProcessor.apvts, GivingTheGiftAudioProcessor::getNumVoices());
    addAndMakeVisible (voiceBoxOverlay);
    setResizable (true, true);
    setResizeLimits (300, 200, 1600, 1000);
    setSize (600, 400);
}

GivingTheGiftAudioProcessorEditor::~GivingTheGiftAudioProcessorEditor()
{
}

//==============================================================================
void GivingTheGiftAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));
}

void GivingTheGiftAudioProcessorEditor::resized()
{
    const auto waveformBounds = getLocalBounds();
    
    waveformDisplay.setBounds (waveformBounds);
    voiceBoxOverlay.setBounds (waveformBounds);
}
