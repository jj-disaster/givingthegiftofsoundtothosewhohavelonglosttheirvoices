#include "WaveformDisplay.h"

#if JUCE_DEBUG
#include <vector>
#endif

//==============================================================================
#if JUCE_DEBUG
namespace
{
    // Debug overlay: draws the RMS buffer as a symmetric envelope, reflected
    // across the horizontal centre line (the "x axis") like the waveform.
    void drawRmsBuffer (juce::Graphics& g,
                        juce::Rectangle<float> area,
                        const GrainSample& grainSample)
    {
        const auto& rmsBuffer = grainSample.rmsBuffer;
        const int numSamples = rmsBuffer.getNumSamples();

        if (numSamples <= 0 || grainSample.rmsMax <= 0.0f || area.isEmpty())
            return;

        const int numColumns = juce::jmax (1, juce::roundToInt (area.getWidth()));
        const float centreY = area.getCentreY();
        const float halfHeight = area.getHeight() * 0.5f;
        const float* rms = rmsBuffer.getReadPointer (0);

        // One value per pixel column (max RMS in that column) so long buffers
        // stay cheap to draw.
        std::vector<float> columnMax (static_cast<size_t> (numColumns), 0.0f);

        for (int col = 0; col < numColumns; ++col)
        {
            const auto start = static_cast<int> (static_cast<juce::int64> (col) * numSamples / numColumns);
            const auto end   = juce::jmax (start + 1,
                                           static_cast<int> (static_cast<juce::int64> (col + 1) * numSamples / numColumns));

            float value = 0.0f;

            for (int i = start; i < juce::jmin (end, numSamples); ++i)
                value = juce::jmax (value, rms[i]);

            columnMax[static_cast<size_t> (col)] = juce::jlimit (0.0f, 1.0f, value / grainSample.rmsMax);
        }

        juce::Path envelope;
        const auto xAt = [&] (int col) { return area.getX() + static_cast<float> (col); };

        for (int col = 0; col < numColumns; ++col)
        {
            const auto x = xAt (col);
            const auto y = centreY - columnMax[static_cast<size_t> (col)] * halfHeight;

            if (col == 0)
                envelope.startNewSubPath (x, y);
            else
                envelope.lineTo (x, y);
        }

        for (int col = numColumns - 1; col >= 0; --col)
            envelope.lineTo (xAt (col), centreY + columnMax[static_cast<size_t> (col)] * halfHeight);

        envelope.closeSubPath();

        g.setColour (juce::Colours::orange.withAlpha (0.20f));
        g.fillPath (envelope);
        g.setColour (juce::Colours::orange.withAlpha (0.85f));
        g.strokePath (envelope, juce::PathStrokeType (1.0f));
    }
}
#endif

//==============================================================================
WaveformDisplay::WaveformDisplay()
{
    waveform.addChangeListener (this);
}

WaveformDisplay::~WaveformDisplay()
{
    waveform.removeChangeListener (this);
    waveform.clear();
}

void WaveformDisplay::setSample (std::shared_ptr<const GrainSample> newSample)
{
    if (newSample != nullptr)
        waveform.setSource (&newSample->grainBuffer,newSample->sampleRate, reinterpret_cast<juce::pointer_sized_int> (newSample.get()));
    else
        waveform.clear();
    sample = std::move (newSample);
    repaint();
}

void WaveformDisplay::changeListenerCallback (juce::ChangeBroadcaster*)
{
    repaint();
}

void WaveformDisplay::paint (juce::Graphics& g)
{

    const auto bounds = getLocalBounds().toFloat();
    const auto area = getLocalBounds();

    g.setColour (juce::Colours::black);
    g.fillRoundedRectangle (bounds, 0.0f);

    // center line
    // g.setColour (juce::Colour (0x22ffffff));
    // g.drawHorizontalLine (area.getCentreY(), (float) area.getX(), (float) area.getRight());

    if (waveform.getTotalLength() > 0.0)
    {
        g.setColour (juce::Colours::white);
        waveform.drawChannels (g, area,0.0, waveform.getTotalLength(),1.0f);
    }
    else
    {
        g.setColour (juce::Colours::white);
        g.setFont (juce::FontOptions (14.0f));
        g.drawText ("No sample loaded", getLocalBounds(), juce::Justification::centred);
    }

    if (sample != nullptr)
    {
#if JUCE_DEBUG
        drawRmsBuffer (g, bounds, *sample);
#endif
    }

    // g.setColour (juce::Colour (0xff3a3a44));
    // g.drawRoundedRectangle (bounds.reduced (0.5f), 4.0f, 1.0f);
}
