// Custom standalone application: opens every MIDI input automatically (and keeps
// watching for newly connected ones) so a controller works the moment it is plugged in.
// Also hosts two developer switches: --selftest and --snapshot <png> [--scenario <name>].
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_audio_plugin_client/Standalone/juce_StandaloneFilterWindow.h>
#include <iostream>

#include "PluginEditor.h"

#if JUCE_MAC
 #include <CoreFoundation/CoreFoundation.h>
#endif

namespace
{
class ChordiliusStandaloneApp final : public juce::JUCEApplication,
                                      private juce::Timer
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

    static void pump (juce::AudioProcessor& p, juce::MidiBuffer& midi, int blocks, float* peakOut = nullptr, int* midiOutCount = nullptr)
    {
        juce::AudioBuffer<float> buffer (2, 256);
        float peak = 0.0f;
        for (int i = 0; i < blocks; ++i)
        {
            buffer.clear();
            p.processBlock (buffer, midi);
            peak = juce::jmax (peak, buffer.getMagnitude (0, 256));
            if (midiOutCount != nullptr) *midiOutCount += midi.getNumEvents();      // what is left in the buffer is our MIDI output
            midi.clear();
        }
        if (peakOut != nullptr) *peakOut = peak;
    }

    int runSelfTest()
    {
        std::unique_ptr<juce::AudioProcessor> p (juce::createPluginFilterOfType (juce::AudioProcessor::wrapperType_Standalone));
        p->setPlayConfigDetails (0, 2, 48000.0, 256);
        p->prepareToPlay (48000.0, 256);
        juce::MidiBuffer midi;
        float silent = 0.0f, peak = 0.0f;
        pump (*p, midi, 20, &silent);
        int midiOut = 0;
        midi.addEvent (juce::MidiMessage::noteOn (10, 42, 0.9f), 0);     // Maj pad in the SMK-25 profile
        midi.addEvent (juce::MidiMessage::noteOn (1, 48, 0.8f), 8);      // C in the chord zone
        pump (*p, midi, 300, &peak, &midiOut);
        midi.addEvent (juce::MidiMessage::noteOff (1, 48), 0);
        midi.addEvent (juce::MidiMessage::noteOff (10, 42), 0);
        pump (*p, midi, 40);

        juce::MemoryBlock state;
        p->getStateInformation (state);
        p->setStateInformation (state.getData(), (int) state.getSize());
        pump (*p, midi, 10);

        // the feedback guard: a flood of notes must pause the MIDI output
        auto* proc = dynamic_cast<ChordiliusProcessor*> (p.get());
        const bool pausedBefore = proc != nullptr && proc->midiOutPaused();
        for (int i = 0; i < 400; ++i) midi.addEvent (juce::MidiMessage::noteOn (1, 60 + (i % 12), 0.5f), i % 256);
        pump (*p, midi, 2);
        int afterFlood = 0;
        midi.addEvent (juce::MidiMessage::noteOn (1, 72, 0.8f), 0);
        pump (*p, midi, 4, nullptr, &afterFlood);
        const bool guard = proc != nullptr && ! pausedBefore && proc->midiOutPaused() && afterFlood == 0;

       #if JUCE_MAC
        {   // how the app's own MIDI port looks from the input side (it must never be opened as an input)
            auto out = juce::MidiOutput::createNewDevice ("Chordilius");
            CFRunLoopRunInMode (kCFRunLoopDefaultMode, 0.8, false);      // let CoreMIDI tell this process about the new port
            juce::String seen;
            for (const auto& d : juce::MidiInput::getAvailableDevices()) seen << "[" << d.name << "] ";
            std::cout << "selftest midi port " << (out != nullptr ? "created" : "NOT created") << "; inputs seen: " << seen << std::endl;
        }
       #endif

        const bool ok = silent < 1.0e-4f && peak > 0.01f && peak <= 1.0f && state.getSize() > 100 && midiOut >= 4 && guard;
        std::cout << "selftest silent=" << silent << " peak=" << peak << " state=" << state.getSize()
                  << " midiOut=" << midiOut << " guard=" << (guard ? 1 : 0) << (ok ? " OK" : " FAIL") << std::endl;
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
                                                                      false /* MIDI inputs are opened by timerCallback() below */);
        mainWindow.reset (new juce::StandaloneFilterWindow (getApplicationName(),
                                                            juce::Colour (0xff10221e),
                                                            std::move (holder)));
        mainWindow->setVisible (true);

        timerCallback();
        startTimer (500);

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

    //==========================================================================
    /** A MIDI input that would only bring our own MIDI output back in (an endless loop of notes). */
    bool wouldLoopBack (const juce::MidiDeviceInfo& input) const
    {
        if (input.name.trim().equalsIgnoreCase ("Chordilius")) return true;          // the app's own output port

        // a software loop-back port (IAC, loopMIDI...) that is also chosen as the MIDI output
        auto& dm = mainWindow->pluginHolder->deviceManager;
        const auto outId = dm.getDefaultMidiOutputIdentifier();
        if (outId.isEmpty()) return false;
        for (const auto& out : juce::MidiOutput::getAvailableDevices())
            if (out.identifier == outId && out.name == input.name)
            {
                const auto lower = input.name.toLowerCase();
                return lower.contains ("iac") || lower.contains ("loopmidi") || lower.contains ("loopbe")
                    || lower.contains ("virtual") || lower.contains ("through") || lower.contains ("thru");
            }
        return false;
    }

    /** Opens every MIDI input as it appears (cable or Bluetooth), except the ones that would loop back. */
    void timerCallback() override
    {
        if (mainWindow == nullptr) return;
        auto& dm = mainWindow->pluginHolder->deviceManager;
        const auto now = juce::MidiInput::getAvailableDevices();

        if (now != lastMidiDevices)
        {
            for (const auto& old : lastMidiDevices)
                if (! now.contains (old))
                    dm.setMidiInputDeviceEnabled (old.identifier, false);

            for (const auto& d : now)
                if (! lastMidiDevices.contains (d) && ! wouldLoopBack (d))
                    dm.setMidiInputDeviceEnabled (d.identifier, true);

            lastMidiDevices = now;
        }

        for (const auto& d : now)
        {
            const bool blocked = wouldLoopBack (d);
            if (blocked && dm.isMidiInputDeviceEnabled (d.identifier))
            {
                dm.setMidiInputDeviceEnabled (d.identifier, false);
                heldBack.addIfNotAlreadyThere (d.identifier);
            }
            else if (! blocked && heldBack.contains (d.identifier))
            {
                heldBack.removeString (d.identifier);
                dm.setMidiInputDeviceEnabled (d.identifier, true);
            }
        }
    }

    void shutdown() override
    {
        stopTimer();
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
    juce::Array<juce::MidiDeviceInfo> lastMidiDevices;
    juce::StringArray heldBack;          // inputs switched off because they would loop back
};
}

juce::JUCEApplicationBase* juce_CreateApplication() { return new ChordiliusStandaloneApp(); }
