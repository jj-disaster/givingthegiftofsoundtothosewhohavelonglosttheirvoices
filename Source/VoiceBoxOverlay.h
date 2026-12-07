#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <memory>
#include <vector>

class VoiceBoxOverlay;

//==============================================================================
/**the interactable objects and renderers that function as the regions
*/
class VoiceBox final : public juce::Component
{
public:
    VoiceBox (VoiceBoxOverlay& ownerToUse, int index, juce::Colour boxColour)
        : owner (ownerToUse), voiceIndex (index), colour (boxColour)
    {
    }

    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

    bool isDragging() const noexcept { return dragging; }

private:
    juce::ResizableBorderComponent::Zone zoneAt (juce::Point<int>) const;
    void updateCursor (juce::Point<int>);

    VoiceBoxOverlay& owner;
    const int voiceIndex;
    const juce::Colour colour;

    bool dragging = false;
    juce::ResizableBorderComponent::Zone dragZone;
    juce::Rectangle<int> dragStartBounds;
    juce::Point<int> dragStartMouse;

    static constexpr int handleSize = 8;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VoiceBox)
};

//==============================================================================
/** background listener that handles the creation of VoiceBoxes
 */
class VoiceBoxOverlay final : public juce::Component,
                              private juce::Timer
{
public:
    VoiceBoxOverlay();
    ~VoiceBoxOverlay() override;

    void setParameters (juce::AudioProcessorValueTreeState& state, int numVoices);

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    friend class VoiceBox;

    struct Voice
    {
        juce::RangedAudioParameter* x  = nullptr;
        juce::RangedAudioParameter* y  = nullptr;
        juce::RangedAudioParameter* sx = nullptr;
        juce::RangedAudioParameter* sy = nullptr;
        juce::RangedAudioParameter* on = nullptr;

        juce::Colour colour;
    };

    void timerCallback() override;
    void updateBoxes();
    juce::Rectangle<int> boxBounds (int index) const;
    void boxMoved (int index, juce::Rectangle<int> bounds);
    void removeBox (int index);
    void createBox (juce::Rectangle<int> bounds);

    std::vector<Voice> voices;
    std::vector<std::unique_ptr<VoiceBox>> boxes;

    bool selecting = false;
    juce::Point<int> selectionStart, selectionEnd;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VoiceBoxOverlay)
};
