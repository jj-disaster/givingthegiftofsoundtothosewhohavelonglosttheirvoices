#ifndef ICCC_STK_MYGRANULARSYNTH_H
#define ICCC_STK_MYGRANULARSYNTH_H

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <BinaryData.h>
#include <juce_dsp/juce_dsp.h>

#include <algorithm>
#include <cmath>
#include <vector>

using namespace juce;


struct MyGranularParameters {
    std::atomic<float> rate_  = 30.f;
    std::atomic<float> on_ = 0;
    std::atomic<float> pos_ = 0.0f;
    std::atomic<float> size_ = 0.0f;
    std::atomic<float> durationLo_ = 20.0f;
    std::atomic<float> durationHi_ = 200.0f;
    std::atomic<float> panLo_ = -1.0f;
    std::atomic<float> panHi_ = 1.0f;
    // Selection band (normalised 0..1), derived from the top and bottom edges
    // of the voice box. A grain only plays if BOTH the instantaneous peak of
    // its start sample and the RMS of the section around it fall inside this band.
    std::atomic<float> selLo_ = 0.0f;
    std::atomic<float> selHi_ = 1.0f;
};

struct GrainSample {
    //store sample
    juce::AudioBuffer<float> grainBuffer;
    //hanning window
    juce::AudioBuffer<float> grainEnvelope;
    //for analysis
    juce::AudioBuffer<float> rmsBuffer;

    float rmsMax = 0.0f;
    double sampleRate = 44100.0;
};

//another idea instead of the rms buffer could be to grab a random sample start point
//if its above a certain threshold, start from there, could grab closest 0 crossing point
//or just let the hanning window handle it probably
//more sample accurate/visually honest translation of interaction
//might be able to do some smart computer science stuff to preprocess the whole window to efficiently search
//for the ones that are inside the threshold
//i guess just sorting them and then grab between the bottom and top of the selection area

inline void computeRmsBuffer (GrainSample& sample, double windowMs = 20.0)
{
    const int numSamples = sample.grainBuffer.getNumSamples();
    sample.rmsBuffer.setSize (1, numSamples);
    sample.rmsMax = 0.0f;

    if (numSamples <= 0)
        return;

    const int windowSamples = juce::jlimit (1, numSamples,
                                            juce::roundToInt (windowMs * 0.001 * sample.sampleRate));
    const float* data = sample.grainBuffer.getReadPointer (0);
    float* rms = sample.rmsBuffer.getWritePointer (0);


    std::vector<double> prefixSquares ((size_t) numSamples + 1, 0.0);
    for (int i = 0; i < numSamples; ++i)
    {
        const double s = data[i];
        prefixSquares[(size_t) i + 1] = prefixSquares[(size_t) i] + s * s;
    }

    const int halfWindow = windowSamples / 2;
    double maxRms = 0.0;

    for (int i = 0; i < numSamples; ++i)
    {
        int start = juce::jmax (0, i - halfWindow);
        int end   = juce::jmin (numSamples, start + windowSamples);
        start     = juce::jmax (0, end - windowSamples);

        const double sum = prefixSquares[(size_t) end] - prefixSquares[(size_t) start];
        const double value = std::sqrt (sum / (double) juce::jmax (1, end - start));
        rms[i] = (float) value;
        maxRms = juce::jmax (maxRms, value);
    }

    sample.rmsMax = (float) maxRms;
}

class MyGrainSound : public SynthesiserSound
{
public:
    MyGrainSound(std::shared_ptr<const GrainSample> s, int note)
        : sample_(std::move(s)), note_(note) {}

    bool appliesToNote(int n) override { return n == note_; }
    bool appliesToChannel(int) override { return true; }
    const GrainSample& getSample() const noexcept { return *sample_; }

private:
    std::shared_ptr<const GrainSample> sample_;
    int note_ = -1;
};

class MyGrainVoice : public juce::SynthesiserVoice
{
public:
    explicit MyGrainVoice(MyGranularParameters* params)
    : parameters_(params) {}

    bool canPlaySound(juce::SynthesiserSound* sound) override
    {
        return dynamic_cast<MyGrainSound*> (sound) != nullptr;
    }

    void startNote(int midiNoteNumber, float, juce::SynthesiserSound* sound, int ) override
    {
        if (auto* grainSound = dynamic_cast<MyGrainSound*> (sound))
        {
            DBG("note");
            currentSound_ = grainSound;


            const auto& grainSample = grainSound->getSample();
            const int bufferLength  = grainSample.grainBuffer.getNumSamples();


            const auto pos = parameters_->pos_.load();
            const auto size = parameters_->size_.load();
            const auto durLo = parameters_->durationLo_.load();
            const auto durHi = parameters_->durationHi_.load();
            const auto panLo = parameters_->panLo_.load();
            const auto panHi = parameters_->panHi_.load();

            ageInSamples_ = 0;


            const auto selLo = juce::jlimit (0.0f, 1.0f, parameters_->selLo_.load());
            const auto selHi = juce::jlimit (0.0f, 1.0f, parameters_->selHi_.load());
            const bool useSelection = (selLo > 0.0f || selHi < 1.0f)
                                   && grainSample.rmsMax > 0.0f
                                   && grainSample.rmsBuffer.getNumSamples() > 0;

            static constexpr int maxPositionChecks = 7;

            auto& rng = juce::Random::getSystemRandom();
            bool positionFound = false;

            for (int check = 0; check < maxPositionChecks; ++check)
            {
                const double posNorm = pos + size * rng.nextDouble();
                position_ = posNorm * bufferLength;

                // Reject out-of-range positions before reading the peak/RMS at
                // the candidate spot so we never read outside the audio buffer.
                if (position_ < 0.0 || position_ >= (double) (bufferLength - 1))
                    continue;

                if (! useSelection)
                {
                    positionFound = true;
                    break;
                }

                const int rmsIndex = juce::jlimit (0, grainSample.rmsBuffer.getNumSamples() - 1,
                                                   (int) position_);
                const float normalisedRms = grainSample.rmsBuffer.getSample (0, rmsIndex)
                                          / grainSample.rmsMax;

                // Also require the sample at the start position to sit inside
                // the box, so a quiet zero crossing can't be picked from an
                // otherwise loud section. The source is peak-normalised to 1.0,
                // so the instantaneous peak is already in the same 0..1 domain
                // as the normalised RMS.
                const float normalisedPeak = std::abs (readLinearInterpolated (grainSample.grainBuffer, 0,
                                                                              position_));

                if (normalisedRms >= selLo && normalisedRms <= selHi
                    && normalisedPeak >= selLo && normalisedPeak <= selHi)
                {
                    positionFound = true;
                    break;
                }
            }

            if (! positionFound)
            {
                // No suitable spot found within the check budget: drop the grain.
                currentSound_ = nullptr;
                clearCurrentNote();
                return;
            }

            duration_ = toSamples(durLo + (durHi - durLo) * rng.nextDouble());

            auto pan = panLo + (panHi - panLo) * rng.nextFloat();
            pan = (pan + 1.0f) / 2.0f;
            panL_ = sqrt(1-pan);
            panR_ = sqrt(pan);
        }
    }

    void stopNote(float /*velocity*/, bool allowTailOff) override {
        if (!allowTailOff) {
            currentSound_ = nullptr;
            clearCurrentNote();
        }
    }

    void renderNextBlock(juce::AudioBuffer<float> &outputBuffer, int startSample, int numSamples) override {
        if (currentSound_ == nullptr) return;

        const auto& sample = currentSound_->getSample();
        const auto& grainBuffer = sample.grainBuffer;
        const auto& grainEnvelope = sample.grainEnvelope;

        for (int samp = 0; samp < numSamples; samp++)
        {
            if (ageInSamples_ >= duration_ || position_ >= grainBuffer.getNumSamples() - 1 || position_ < 0)
            {
                currentSound_ = nullptr;
                clearCurrentNote();
                break;
            }

            const float sampleL = readLinearInterpolated(grainBuffer, 0, position_);
            const float sampleR = sampleL;

            const auto envPhase = ageInSamples_ / (double) duration_;
            const auto envValue = grainEnvelope.getSample(0, envPhase * grainEnvelope.getNumSamples());
            const int numChan =outputBuffer.getNumChannels();
            if (numChan > 0)
                outputBuffer.addSample(0, startSample + samp, sampleL * envValue * panL_ * 1/16);
            if (numChan > 1)
                outputBuffer.addSample(1, startSample + samp, sampleR * envValue * panR_ * 1/16);

            position_ += static_cast<double>(sample.sampleRate) / getSampleRate();
            ageInSamples_++;
        }
    }

    void pitchWheelMoved(int) override {}
    void controllerMoved(int, int) override {}

private:
    MyGrainSound* currentSound_ = nullptr;

    MyGranularParameters* parameters_ = nullptr;

    float panL_ = 0.0f;
    float panR_ = 0.0f;
    double duration_ = 0.0;

    double position_ = 0.0;
    int ageInSamples_ = 0;

    inline float readLinearInterpolated(const juce::AudioBuffer<float>& buffer, int channel, double pos) const noexcept
    {
        const int index0 = static_cast<int>(pos);
        const float frac = static_cast<float>(pos - index0);
        const float* data = buffer.getReadPointer(channel);
        return data[index0] + frac * (data[index0 + 1] - data[index0]);
    }

    inline double toSamples(double ms) {
        return static_cast<double>(ms * 0.001 * getSampleRate());
    }
};

class MyGranularSynth {
    public:
        MyGranularSynth(int midiNote,std::shared_ptr<const GrainSample> sample)
            : note_(midiNote)
        {
            static constexpr int maxGrains = 100;
            for ( int i = 0; i < maxGrains; ++i ) {
                synth_.addVoice(new MyGrainVoice(&params_));
            }
            synth_.addSound(new MyGrainSound(std::move(sample),note_));
        }
        juce::MidiBuffer noteBuffer_;
        double triggerPhaseSamples_ = 0.0f;
        void prepare(double sampleRate) {
            synth_.setCurrentPlaybackSampleRate(sampleRate);
            noteBuffer_.ensureSize(512);
            triggerPhaseSamples_ = 0;
        }
        void render(juce::AudioBuffer<float>& out, const juce::MidiBuffer& midi, int startSample, int numSamples) {
            noteBuffer_.clear();
            // DBG("onoff" + juce::String(int(params_.on_.load())));
            if (params_.on_.load()>= 0.5) {
                // DBG("render");
                const double sr = synth_.getSampleRate();
                const double hz = juce::jlimit (0.01, sr * 0.5, (double) params_.rate_.load());

                const double period = sr/hz;
                double next = period - triggerPhaseSamples_;

                while (next < numSamples) {
                    noteBuffer_.addEvent (
                        juce::MidiMessage::noteOn(
                            1 , note_, static_cast<uint8> (127)  ),startSample + (int) std::floor(next));
                    next += period;
                }

                triggerPhaseSamples_ += numSamples;

                while (triggerPhaseSamples_ >= period)
                    triggerPhaseSamples_ -= period;

            }
            synth_.renderNextBlock(out, noteBuffer_, startSample, numSamples);
        }
        MyGranularParameters& parameters() noexcept { return params_; }
        int getNote() noexcept { return note_; }
    private:
        int note_ = -1;
        MyGranularParameters params_;
        juce::Synthesiser synth_;
        JUCE_DECLARE_NON_COPYABLE(MyGranularSynth)
};
#endif //ICCC_STK_MYGRANULARSYNTH_H
