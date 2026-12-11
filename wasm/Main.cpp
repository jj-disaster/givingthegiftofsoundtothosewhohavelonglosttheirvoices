//==============================================================================
// Standalone web entry point for the GivingTheGift granular synth.
//
// The plugin is normally hosted inside a DAW. For the browser demo we host the
// AudioProcessor ourselves: an AudioDeviceManager drives it through an
// AudioProcessorPlayer, and a DocumentWindow displays the plugin's real editor.
//==============================================================================

#include <juce_events/juce_events.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_utils/juce_audio_utils.h>

#include "PluginProcessor.h"

class GivingTheGiftWebApp final : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override    { return "GivingTheGift"; }
    const juce::String getApplicationVersion() override { return "1.0.0"; }
    bool moreThanOneInstanceAllowed() override          { return false; }

    void initialise (const juce::String&) override
    {
        processor = std::make_unique<GivingTheGiftAudioProcessor>();
        processorPlayer.setProcessor (processor.get());

        const auto error = deviceManager.initialiseWithDefaultDevices (0, 2);

        if (error.isNotEmpty())
            DBG ("Audio device error: " << error);

        deviceManager.addAudioCallback (&processorPlayer);

        mainWindow = std::make_unique<MainWindow> (getApplicationName(), *processor);
    }

    void shutdown() override
    {
        deviceManager.removeAudioCallback (&processorPlayer);
        processorPlayer.setProcessor (nullptr);
        deviceManager.closeAudioDevice();
        mainWindow.reset();
        processor.reset();
    }

    void systemRequestedQuit() override { quit(); }

    void anotherInstanceStarted (const juce::String&) override {}

private:
    //==========================================================================
    class MainWindow final : public juce::DocumentWindow
    {
    public:
        MainWindow (const juce::String& name, GivingTheGiftAudioProcessor& processor)
            : DocumentWindow (name,
                              juce::Colours::black,
                              DocumentWindow::allButtons)
        {
            setUsingNativeTitleBar (false);
            setContentOwned (processor.createEditor(), true);
            setResizable (true, true);
            setResizeLimits (300, 200, 1600, 1000);
            centreWithSize (600, 420);
            setVisible (true);
        }

        void closeButtonPressed() override
        {
            juce::JUCEApplication::getInstance()->systemRequestedQuit();
        }

    private:
        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainWindow)
    };

    juce::AudioDeviceManager deviceManager;
    juce::AudioProcessorPlayer processorPlayer;
    std::unique_ptr<GivingTheGiftAudioProcessor> processor;
    std::unique_ptr<MainWindow> mainWindow;
};

START_JUCE_APPLICATION (GivingTheGiftWebApp)
