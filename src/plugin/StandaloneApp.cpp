// Custom standalone application: opens every MIDI input automatically (and keeps
// watching for newly connected ones) so a controller works the moment it is plugged in.
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_audio_plugin_client/Standalone/juce_StandaloneFilterWindow.h>
#include <iostream>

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

    void initialise (const juce::String& commandLine) override
    {
        if (commandLine.contains ("--selftest"))
        {
            std::unique_ptr<juce::AudioProcessor> p (createPluginFilter());
            p->setPlayConfigDetails (0, 2, 48000.0, 256);
            p->prepareToPlay (48000.0, 256);
            juce::AudioBuffer<float> buffer (2, 256);
            juce::MidiBuffer midi;
            midi.addEvent (juce::MidiMessage::noteOn (1, 60, 0.8f), 0);
            float peak = 0.0f;
            for (int i = 0; i < 400; ++i)
            {
                p->processBlock (buffer, midi);
                peak = juce::jmax (peak, buffer.getMagnitude (0, 256));
                midi.clear();
            }
            std::cout << "selftest peak=" << peak << (peak > 0.001f && peak < 4.0f ? " OK" : " FAIL") << std::endl;
            setApplicationReturnValue (peak > 0.001f && peak < 4.0f ? 0 : 1);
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
