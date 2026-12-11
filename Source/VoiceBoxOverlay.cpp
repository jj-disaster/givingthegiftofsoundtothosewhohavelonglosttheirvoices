#include "VoiceBoxOverlay.h"
#include "JuceCompat.h"

//==============================================================================
namespace
{
    constexpr int minPixels = 8;

    float value (juce::RangedAudioParameter* p)
    {
        return p != nullptr ? p->convertFrom0to1 (p->getValue()) : 0.0f;
    }

    void setValue (juce::RangedAudioParameter* p, float v)
    {
        if (p != nullptr)
            p->setValueNotifyingHost (p->convertTo0to1 (v));
    }
}

//render
void VoiceBox::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();

    g.setColour (colour.withAlpha (0.18f));
    g.fillRect (bounds);
    g.setColour (colour);
    g.drawRect (bounds, 2.0f);

    if (getWidth() > 16 && getHeight() > 18)
    {
        g.setFont (juce_compat::font (11.0f));
        g.drawText (juce::String (voiceIndex), getLocalBounds().reduced (3),
                    juce::Justification::topLeft, false);
    }
}

//mouse in box
juce::ResizableBorderComponent::Zone VoiceBox::zoneAt (juce::Point<int> p) const
{
    return juce::ResizableBorderComponent::Zone::fromPositionOnBorder (
        getLocalBounds(), juce::BorderSize<int> (handleSize), p);
}

//change cursor icon
void VoiceBox::updateCursor (juce::Point<int> p)
{
    const auto zone = zoneAt (p);

    setMouseCursor (zone.isDraggingWholeObject() ? juce::MouseCursor::DraggingHandCursor
                                                 : zone.getMouseCursor());
}

//update cursor when moving
void VoiceBox::mouseMove (const juce::MouseEvent& e)
{
    if (! dragging)
        updateCursor (e.getPosition());
}


void VoiceBox::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isShiftDown())
    {
        owner.removeBox (voiceIndex);
        return;
    }

    dragging = true;
    dragZone = zoneAt (e.getPosition());
    dragStartBounds = getBounds();
    dragStartMouse = e.getScreenPosition();
    toFront (false);
    updateCursor (e.getPosition());
}

void VoiceBox::mouseDrag (const juce::MouseEvent& e)
{
    if (! dragging)
        return;

    const auto delta = e.getScreenPosition() - dragStartMouse;
    const auto parent = getParentComponent()->getLocalBounds();
    auto bounds = dragZone.resizeRectangleBy (dragStartBounds, delta);
    //move object
    if (dragZone.isDraggingWholeObject())
    {
        bounds = bounds.constrainedWithin (parent);
    }
    //resize object
    else
    {
        bounds.setLeft   (juce::jlimit (parent.getX(), bounds.getRight() - minPixels, bounds.getX()));
        bounds.setRight  (juce::jlimit (bounds.getX() + minPixels, parent.getRight(), bounds.getRight()));
        bounds.setTop    (juce::jlimit (parent.getY(), bounds.getBottom() - minPixels, bounds.getY()));
        bounds.setBottom (juce::jlimit (bounds.getY() + minPixels, parent.getBottom(), bounds.getBottom()));
    }

    setBounds (bounds);
    owner.boxMoved (voiceIndex, bounds);
}
//finish dragging
void VoiceBox::mouseUp (const juce::MouseEvent& e)
{
    dragging = false;
    updateCursor (e.getPosition());
}

//==============================================================================
VoiceBoxOverlay::VoiceBoxOverlay()
{
    setInterceptsMouseClicks (true, true);
    startTimerHz (30);
}

VoiceBoxOverlay::~VoiceBoxOverlay() = default;

void VoiceBoxOverlay::setParameters (juce::AudioProcessorValueTreeState& state, int numVoices)
{
    boxes.clear();
    voices.clear();

    for (int i = 0; i < numVoices; ++i)
    {
        const auto idx = juce::String (i);

        Voice v;
        v.x  = state.getParameter ("x"     + idx);
        v.y  = state.getParameter ("y"     + idx);
        v.sx = state.getParameter ("sizeX" + idx);
        v.sy = state.getParameter ("sizeY" + idx);
        v.on = state.getParameter ("on"    + idx);

        juce::Random rng (i * 0x9E3779B97F4A7C15LL + 0x1234);
        v.colour = juce::Colour::fromHSV (rng.nextFloat(),
                                          0.6f + 0.35f * rng.nextFloat(),
                                          0.85f + 0.15f * rng.nextFloat(),
                                          1.0f);

        voices.push_back (v);
        boxes.push_back (std::make_unique<VoiceBox> (*this, i, v.colour));
        addAndMakeVisible (*boxes.back());
        boxes.back()->setVisible (false);
    }

    updateBoxes();
}

//==============================================================================
void VoiceBoxOverlay::timerCallback() { updateBoxes(); }
void VoiceBoxOverlay::resized()       { updateBoxes(); }

void VoiceBoxOverlay::updateBoxes()
{
    for (size_t i = 0; i < boxes.size(); ++i)
    {
        const auto active = value (voices[i].on) >= 0.5f;

        if (active && ! boxes[i]->isDragging())
            boxes[i]->setBounds (boxBounds (static_cast<int> (i)));

        boxes[i]->setVisible (active);
    }
}
//does annoying math stuff for drawing boxes
juce::Rectangle<int> VoiceBoxOverlay::boxBounds (int index) const
{
    const auto area = getLocalBounds().toFloat();

    if (area.isEmpty())
        return {};

    const auto& v = voices[static_cast<size_t> (index)];
    const auto x = value (v.x), y = value (v.y), sx = value (v.sx), sy = value (v.sy);

    const juce::Rectangle<float> box (area.getX() + x * area.getWidth(),
                                      area.getY() + (1.0f - y - sy) * area.getHeight(),
                                      sx * area.getWidth(),
                                      sy * area.getHeight());

    return box.getIntersection (area).toNearestInt();
}
//writes to the apvts
void VoiceBoxOverlay::boxMoved (int index, juce::Rectangle<int> bounds)
{
    const auto area = getLocalBounds().toFloat();
    const auto r = bounds.toFloat().getIntersection (area);

    if (r.isEmpty())
        return;

    auto& v = voices[static_cast<size_t> (index)];

    setValue (v.x,  (r.getX() - area.getX()) / area.getWidth());
    setValue (v.y,  1.0f - (r.getBottom() - area.getY()) / area.getHeight());
    setValue (v.sx, r.getWidth()  / area.getWidth());
    setValue (v.sy, r.getHeight() / area.getHeight());
}

void VoiceBoxOverlay::removeBox (int index)
{
    setValue (voices[static_cast<size_t> (index)].on, 0.0f);
    updateBoxes();
}

//creates new box on mouseUp
void VoiceBoxOverlay::createBox (juce::Rectangle<int> bounds)
{
    const auto r = bounds.getIntersection (getLocalBounds());

    if (r.getWidth() < minPixels || r.getHeight() < minPixels)
        return;

    for (size_t i = 0; i < voices.size(); ++i)
    {
        if (value (voices[i].on) < 0.5f)
        {
            boxMoved (static_cast<int> (i), r);
            setValue (voices[i].on, 1.0f);
            updateBoxes();
            return;
        }
    }
}

//render
void VoiceBoxOverlay::paint (juce::Graphics& g)
{
    if (! selecting)
        return;

    const auto r = juce::Rectangle<int> (selectionStart, selectionEnd).toFloat();

    g.setColour (juce::Colours::white.withAlpha (0.08f));
    g.fillRect (r);
    g.setColour (juce::Colours::white.withAlpha (0.9f));
    g.drawRect (r, 1.5f);
}

//sets starting pos
void VoiceBoxOverlay::mouseDown (const juce::MouseEvent& e)
{
    selecting = true;
    selectionStart = selectionEnd = e.getPosition();
    repaint();
}

//sets current position when creating
void VoiceBoxOverlay::mouseDrag (const juce::MouseEvent& e)
{
    if (selecting)
    {
        selectionEnd = e.getPosition();
        repaint();
    }
}

//deselect and create a box
void VoiceBoxOverlay::mouseUp (const juce::MouseEvent&)
{
    if (! selecting)
        return;

    selecting = false;
    repaint();
    createBox (juce::Rectangle<int> (selectionStart, selectionEnd));
}
