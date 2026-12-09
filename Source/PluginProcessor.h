#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <juce_audio_formats/juce_audio_formats.h>
#include "MyGranularSynth.h"
#include <BinaryData.h>
//==============================================================================
class GivingTheGiftAudioProcessor final : public juce::AudioProcessor
{
public:
    GivingTheGiftAudioProcessor();
    ~GivingTheGiftAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;

    bool hasEditor() const override;

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}


    juce::AudioProcessorValueTreeState apvts { *this, nullptr, "PARAMETERS", createParameterLayout() };

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    std::shared_ptr<const GrainSample> getGrainSample() const noexcept {return grainSample_;}

    static constexpr int getNumVoices() noexcept { return numVoices; }




private:

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();


    static constexpr int numVoices = 16;
    juce::AudioFormatManager formatManager;
    int64 lengthInSamples;
    std::shared_ptr<GrainSample> grainSample_;
    int64 grainBufferLength;

    const int grainEnvelopeSizeMs = 512;
    int grainEnvelopeSizeSamples = {};
    std::atomic<float>* masterVolume { };
    std::array<std::unique_ptr<MyGranularSynth>, numVoices> grainSynths;
    std::array<std::atomic<float>*, numVoices> posX { };
    std::array<std::atomic<float>*, numVoices> posY { };

    std::array<std::atomic<float>*, numVoices> sizeX { };
    std::array<std::atomic<float>*, numVoices> sizeY { };
    std::array<std::atomic<float>*, numVoices> rate {};

    std::array<std::atomic<float>*, numVoices> on { };

    // Smoothed 1/sqrt(active voice count) gain, where a voice is one selection box.
    float voiceScale_ = 1.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GivingTheGiftAudioProcessor)
};
