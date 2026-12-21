// Custom standalone application: opens every MIDI input automatically (and keeps
// watching for newly connected ones) so a controller works the moment it is plugged in.
// Also hosts two developer switches: --selftest and --snapshot <png> [--scenario <name>].
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_audio_plugin_client/Standalone/juce_StandaloneFilterWindow.h>
#include <iostream>

#include "PluginEditor.h"

namespace
{
class ChordiliusStandaloneApp final : public juce::JUCEApplication
{
public:
    ChordiliusStandaloneApp()
    {
        juce::PropertiesFile::Options options;
        options.applicationName     = "Chordilius";
        options.filenameSuffix      = ".settings";
        options.osxLibrarySubFolder = "Application Support";
       #if JUCE_LINUX || JUCE_BSD
        options.folderName          = "~/.config";
       #else
        options.folderName          = "";
       #endif
        appProperties.setStorageParameters (options);
    }

    const juce::String getApplicationName() override       { return "Chordilius"; }
    const juce::String getApplicationVersion() override    { return JucePlugin_VersionString; }
    bool moreThanOneInstanceAllowed() override             { return true; }
    void anotherInstanceStarted (const juce::String&) override {}

    static void pump (juce::AudioProcessor& p, juce::MidiBuffer& midi, int blocks, float* peakOut = nullptr)
    {
        juce::AudioBuffer<float> buffer (2, 256);
        float peak = 0.0f;
        for (int i = 0; i < blocks; ++i)
        {
            buffer.clear();
            p.processBlock (buffer, midi);
            peak = juce::jmax (peak, buffer.getMagnitude (0, 256));
            midi.clear();
        }
        if (peakOut != nullptr) *peakOut = peak;
    }

    int runSelfTest()
    {
        std::unique_ptr<juce::AudioProcessor> p (createPluginFilter());
        p->setPlayConfigDetails (0, 2, 48000.0, 256);
        p->prepareToPlay (48000.0, 256);
        juce::MidiBuffer midi;
        float silent = 0.0f, peak = 0.0f;
        pump (*p, midi, 20, &silent);
        midi.addEvent (juce::MidiMessage::noteOn (10, 42, 0.9f), 0);     // Maj pad in the SMK-25 profile
        midi.addEvent (juce::MidiMessage::noteOn (1, 48, 0.8f), 8);      // C in the chord zone
        pump (*p, midi, 300, &peak);
        midi.addEvent (juce::MidiMessage::noteOff (1, 48), 0);
        midi.addEvent (juce::MidiMessage::noteOff (10, 42), 0);
        pump (*p, midi, 40);

        juce::MemoryBlock state;
        p->getStateInformation (state);
        p->setStateInformation (state.getData(), (int) state.getSize());
        pump (*p, midi, 10);

        const bool ok = silent < 1.0e-4f && peak > 0.01f && peak <= 1.0f && state.getSize() > 100;
        std::cout << "selftest silent=" << silent << " peak=" << peak << " state=" << state.getSize() << (ok ? " OK" : " FAIL") << std::endl;
        return ok ? 0 : 1;
    }

    void initialise (const juce::String& commandLine) override
    {
        if (commandLine.contains ("--selftest"))
        {
            setApplicationReturnValue (runSelfTest());
            quit();
            return;
        }

        auto holder = std::make_unique<juce::StandalonePluginHolder> (appProperties.getUserSettings(),
                                                                      false, juce::String{}, nullptr,
                                                                      juce::Array<juce::StandalonePluginHolder::PluginInOuts>{},
                                                                      true /* auto-open MIDI devices */);
        mainWindow.reset (new juce::StandaloneFilterWindow (getApplicationName(),
                                                            juce::Colour (0xff10221e),
                                                            std::move (holder)));
        mainWindow->setVisible (true);

        if (commandLine.contains ("--snapshot"))
        {
            const auto args = juce::StringArray::fromTokens (commandLine, true);
            const auto file = args[args.indexOf ("--snapshot") + 1].unquoted();
            const auto scenario = args.contains ("--scenario") ? args[args.indexOf ("--scenario") + 1].unquoted() : juce::String();

            juce::Timer::callAfterDelay (500, [this, scenario]
            {
                if (mainWindow == nullptr) return;
                auto* proc = mainWindow->getAudioProcessor();
                if (auto* ed = dynamic_cast<ChordiliusEditor*> (proc->getActiveEditor()))
                    ed->applyScenario (scenario);
                if (mainWindow->pluginHolder->deviceManager.getCurrentAudioDevice() == nullptr)
                {
                    juce::MidiBuffer midi;
                    proc->setPlayConfigDetails (0, 2, 48000.0, 256);
                    proc->prepareToPlay (48000.0, 256);
                    pump (*proc, midi, 60);
                }
            });
            juce::Timer::callAfterDelay (1400, [this, file]
            {
                if (mainWindow == nullptr) return;
                if (auto* ed = mainWindow->getAudioProcessor()->getActiveEditor())
                {
                    const auto image = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
                    juce::File out (juce::File::getCurrentWorkingDirectory().getChildFile (file));
                    out.deleteFile();
                    juce::FileOutputStream stream (out);
                    juce::PNGImageFormat png;
                    if (stream.openedOk()) png.writeImageToStream (image, stream);
                    std::cout << "snapshot " << out.getFullPathName() << " " << image.getWidth() << "x" << image.getHeight() << std::endl;
                }
                quit();
            });
        }
    }

    void shutdown() override
    {
        mainWindow = nullptr;
        appProperties.saveIfNeeded();
    }

    void systemRequestedQuit() override
    {
        if (mainWindow != nullptr)
            mainWindow->pluginHolder->savePluginState();

        if (juce::ModalComponentManager::getInstance()->cancelAllModalComponents())
        {
            juce::Timer::callAfterDelay (100, []
            {
                if (auto* app = juce::JUCEApplicationBase::getInstance())
                    app->systemRequestedQuit();
            });
        }
        else
        {
            quit();
        }
    }

private:
    juce::ApplicationProperties appProperties;
    std::unique_ptr<juce::StandaloneFilterWindow> mainWindow;
};
}

juce::JUCEApplicationBase* juce_CreateApplication() { return new ChordiliusStandaloneApp(); }
