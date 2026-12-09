#include "PluginEditor.h"

//==============================================================================
GranTestsAudioProcessorEditor::GranTestsAudioProcessorEditor (GranTestsAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    waveformDisplay.setSample (audioProcessor.getGrainSample());
    addAndMakeVisible (waveformDisplay);
    voiceBoxOverlay.setParameters (audioProcessor.apvts, GranTestsAudioProcessor::getNumVoices());
    addAndMakeVisible (voiceBoxOverlay);
    setResizable (true, true);
    setResizeLimits (300, 200, 1600, 1000);
    setSize (600, 400);
}

GranTestsAudioProcessorEditor::~GranTestsAudioProcessorEditor()
{
}

//==============================================================================
void GranTestsAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));
}

void GranTestsAudioProcessorEditor::resized()
{
    const auto waveformBounds = getLocalBounds();
    
    waveformDisplay.setBounds (waveformBounds);
    voiceBoxOverlay.setBounds (waveformBounds);
}
