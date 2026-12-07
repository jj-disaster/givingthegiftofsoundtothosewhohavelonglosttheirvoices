#include "PluginProcessor.h"
#include "PluginEditor.h"

juce::AudioProcessorValueTreeState::ParameterLayout
//creates all the audio value tree params
GranTestsAudioProcessor::createParameterLayout() {
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { "gain", 1 },
        "master gain",
        juce::NormalisableRange<float> { 0.f, 1.0f, 0.f },
            1.0f));
    //x inputs
    for (int i = 0; i < numVoices; i++ ){
        const juce::String idx = "x" +juce::String (i);

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { idx, 1 },
            "x" + juce::String (i),
            juce::NormalisableRange<float> { 0.f, 1.0f, 0.f },
            0.0f));
    }

    //y inputs
    for (int i = 0; i < numVoices; i++ ){
        const juce::String idy = "y" +juce::String (i);
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { idy, 1 },
            "y" + juce::String (i),
            juce::NormalisableRange<float> { 0.f, 1.0f, 0.f },
            0.5f));
    }
    //sizex
    for (int i = 0; i < numVoices; i++ ){
        const juce::String idy = "sizeX" +juce::String (i);
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { idy, 1 },
            "sizeX" + juce::String (i),
            juce::NormalisableRange<float> { 0.f, 1.0f, 0.f },
            0.0f));
    }
    //sizey
    for (int i = 0; i < numVoices; i++ ){
        const juce::String idy = "sizeY" +juce::String (i);
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { idy, 1 },
            "sizeY" + juce::String (i),
            juce::NormalisableRange<float> { 0.f, 1.0f, 0.f },
            0.1f));
    }
    //onoff
    for (int i = 0; i < numVoices; i++ ){
        const juce::String idy = "on" +juce::String (i);
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { idy, 1 },
            "on" + juce::String (i),
            juce::NormalisableRange<float> { 0.f, 1.0f, 0.f },
            0.0f));
    }

    for (int i = 0; i < numVoices; i++ ){
        const juce::String idy = "rate" +juce::String (i);
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { idy, 1 },
            "rate" + juce::String (i),
            juce::NormalisableRange<float> { 0.f, 1000.0f, 0.f },
            300.0f));
    }


    return layout;
}

GranTestsAudioProcessor::GranTestsAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    //pointer to the object that has the buffer
    grainSample_ = std::make_shared<GrainSample>();
    //important for reading the binary
    formatManager.registerBasicFormats();

    //grabs binary
    auto stream = std::make_unique<juce::MemoryInputStream>(
        BinaryData::sax_wav,
        BinaryData::sax_wavSize,
        false // false = do not copy raw bytes, just read them
    );

    // createReaderFor takes ownership of 'stream' and deletes it when done, replacing it with a reader
    std::unique_ptr<juce::AudioFormatReader> reader(
        formatManager.createReaderFor(std::move(stream)));
        if (reader == nullptr) {
            jassertfalse;
            DBG("failed reading audio file");
            return;
        }

    lengthInSamples = reader->lengthInSamples;
    grainBufferLength = lengthInSamples;

    //prep the grainSample_ buffer to be filled
    grainSample_->grainBuffer.setSize (1, (int) reader->lengthInSamples);
    //write the information from the reader in to the grainSample_ object, calls from a pointer
    reader->read(
    &grainSample_->grainBuffer,
    0,
    lengthInSamples,
    0,
    true,
    false);

    //normalize peak to 1.0
    const auto peak = grainSample_->grainBuffer.getMagnitude (0, grainSample_->grainBuffer.getNumSamples());

    if (peak > 0.0f)
        grainSample_->grainBuffer.applyGain (1.0f / peak);

    //update sr
    grainSample_->sampleRate = reader->sampleRate;
    auto sourceSampleRate = reader->sampleRate;

    //hann windowing
    grainEnvelopeSizeSamples = grainEnvelopeSizeMs * sourceSampleRate / 1000;
    grainSample_->grainEnvelope.setSize(1, grainEnvelopeSizeSamples);
    const auto grainEnvStart = grainSample_->grainEnvelope.getWritePointer(0);
    std::fill (grainEnvStart, grainEnvStart + grainEnvelopeSizeSamples, 1.0f);
    const dsp::WindowingFunction<float> window (grainEnvelopeSizeSamples, dsp::WindowingFunction<float>::hann);
    window.multiplyWithWindowingTable (grainEnvStart, grainEnvelopeSizeSamples);

    // Make the rms buffer for y detection
    computeRmsBuffer (*grainSample_, 20.0);

    // DBG("length in samples: " + juce::String(lengthInSamples));


    //apvts calls
    for (size_t i = 0; i < posX.size(); ++i)
        posX[i] = apvts.getRawParameterValue ("x" + juce::String ((int) i));

    for (size_t i = 0; i < posY.size(); ++i)
        posY[i] = apvts.getRawParameterValue ("y" + juce::String ((int) i));
    for (size_t i = 0; i < sizeX.size(); ++i)
        sizeX[i]= apvts.getRawParameterValue ("sizeX" + juce::String((int) i));
    for (size_t i = 0; i < sizeY.size(); ++i)
        sizeY[i]= apvts.getRawParameterValue ("sizeY" + juce::String((int) i));
    for (size_t i = 0; i < sizeY.size(); ++i)
        rate[i]= apvts.getRawParameterValue ("rate" + juce::String((int) i));
    masterVolume = apvts.getRawParameterValue ("gain");
    for (size_t i = 0; i < numVoices; i++)
        on[i] = apvts.getRawParameterValue ("on" + juce::String (i));
    for (int i = 0; i < numVoices; i++) {
        grainSynths[i]=std::make_unique<MyGranularSynth>(60+i, grainSample_);
    }






}

GranTestsAudioProcessor::~GranTestsAudioProcessor()
{
}


//==============================================================================
void GranTestsAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    juce::ignoreUnused (sampleRate, samplesPerBlock);
    for (auto& s : grainSynths) s->prepare (sampleRate);
}

void GranTestsAudioProcessor::releaseResources()
{
}

bool GranTestsAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto output = layouts.getMainOutputChannelSet();

    if (output != juce::AudioChannelSet::mono() && output != juce::AudioChannelSet::stereo())
        return false;

    // Only run when the input layout matches the output layout.
    return layouts.getMainInputChannelSet() == output;
}

void GranTestsAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused (buffer, midiMessages);
    buffer.clear();

    //map params
    int activeVoices = 0;

    for (int i = 0; i < numVoices; ++i) {
        //load apvts to local vars
        auto x = posX[i]->load();
        auto sx = sizeX[i]->load();
        auto y = posY[i]->load();
        auto sy = sizeY[i]->load();
        const auto isOn = on[i]->load();

        if (isOn >= 0.5f)
            ++activeVoices;

        //maps the simple values from the apvts
        grainSynths[i]->parameters().on_.store(isOn);

        grainSynths[i]->parameters().rate_.store(rate[i]->load());
        grainSynths[i]->parameters().pos_.store(x);
        grainSynths[i]->parameters().size_.store(sx);

        //box vertical area selects the band of peak and RMS values that can come through for a grain
        const float boxBottom = juce::jlimit (0.0f, 1.0f, y);
        const float boxTop    = juce::jlimit (0.0f, 1.0f, y + sy);

        const float rmsAtBottom = std::abs (2.0f * boxBottom - 1.0f);
        const float rmsAtTop    = std::abs (2.0f * boxTop - 1.0f);

        // If the box spans the centre line its selection includes RMS 0.
        const bool crossesCentre = boxBottom <= 0.5f && boxTop >= 0.5f;

        grainSynths[i]->parameters().selLo_.store (crossesCentre ? 0.0f
        : juce::jmin (rmsAtBottom, rmsAtTop));
        grainSynths[i]->parameters().selHi_.store (juce::jmax (rmsAtBottom, rmsAtTop));

    }
    for (int i = 0; i < numVoices; i++) {

        grainSynths[i]->render (buffer, midiMessages, 0, buffer.getNumSamples());
    }


    const float targetScale = 1.0f / std::sqrt ((float) juce::jmax (1, activeVoices));

    const float smoothing = 1.0f - std::exp (-1.0f / (0.015f * (float) getSampleRate()));

    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    auto* const* channels = buffer.getArrayOfWritePointers();

    for (int samp = 0; samp < numSamples; ++samp)
    {
        voiceScale_ += (targetScale - voiceScale_) * smoothing;

        for (int ch = 0; ch < numChannels; ++ch)
            channels[ch][samp] *= voiceScale_;
    }



    //     auto freq = juce::jmap (y, 0.0f, 1.0f, 20.0f, 500.0f);
    //     voiceBank.setVoiceFreq(i, freq);
    //
    // }
    // for (int i = 0; i < numVoices; ++i) {
    //     voiceBank.setVoiceAmp (i, 0.1f);
    // }
    // if (buffer.getNumChannels() > 0)
    //     voiceBank.renderBlock (buffer.getArrayOfWritePointers(),
    //                                 buffer.getNumChannels(),
    //                                 buffer.getNumSamples());
}

//==============================================================================
juce::AudioProcessorEditor* GranTestsAudioProcessor::createEditor()
{
    return new GranTestsAudioProcessorEditor (*this);
}

bool GranTestsAudioProcessor::hasEditor() const
{
    return true;
}

//==============================================================================
void GranTestsAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::ignoreUnused (destData);
}

void GranTestsAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    juce::ignoreUnused (data, sizeInBytes);
}

//==============================================================================
// This creates new instances of the plugin.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new GranTestsAudioProcessor();
}
