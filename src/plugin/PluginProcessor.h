#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "core/Engine.h"
#include "MidiMap.h"

class ChordiliusProcessor final : public juce::AudioProcessor,
                                  private juce::Timer
{
public:
    ChordiliusProcessor();
    ~ChordiliusProcessor() override;

    //==========================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override                         { return true; }
    const juce::String getName() const override             { return "Chordilius"; }
    bool acceptsMidi() const override                       { return true; }
    bool producesMidi() const override                      { return true; }
    bool isMidiEffect() const override                      { return false; }
    double getTailLengthSeconds() const override            { return 4.0; }
    int getNumPrograms() override                           { return 1; }
    int getCurrentProgram() override                        { return 0; }
    void setCurrentProgram (int) override                   {}
    const juce::String getProgramName (int) override        { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==========================================================================
    chd::Engine engine;
    MidiMap midiMap;

    /** Sends a command to the engine from the interface. */
    void post (chd::Command::Type type, int a = 0, int b = 0, float f = 0.0f);
    void setParam (int id, float value)        { post (chd::Command::SetParam, id, 0, value); }
    void setTarget (int target, float norm)    { post (chd::Command::SetTarget, target, 0, norm); }
    void nudge (int target, int steps)         { post (chd::Command::Nudge, target, steps); }
    void action (int actionId)                 { post (chd::Command::Action, actionId); }

    // ---- interface helpers
    bool isStandalone() const                  { return wrapperType == wrapperType_Standalone; }
    juce::String controllerStatus() const      { return controllerText; }
    bool controllerConnected() const           { return controllerSeen; }
    juce::String lastMidiText() const;
    int  midiActivityCounter() const           { return midiCounter.load(); }
    void saveGlobalSoon()                      { globalDirty = true; }
    juce::ValueTree& prefs()                   { return prefsTree; }

    // ---- MIDI output port of the app: other music apps see it as a MIDI input named "Chordilius"
    bool canHaveMidiPort() const;
    bool midiPortEnabled() const               { return (bool) prefsTree.getProperty ("midiPort", false); }
    void setMidiPortEnabled (bool on)          { prefsTree.setProperty ("midiPort", on, nullptr); globalDirty = true; }
    bool midiOutPaused() const                 { return feedbackTripped.load(); }
    std::function<void (const juce::String&)> onToast;

    static juce::File globalFile();

private:
    void timerCallback() override;
    void loadGlobal();
    void saveGlobal();
    void scanDevices();
    void handleMidi (const juce::MidiMessage& m, int offset);
    void addHostParam (int engineId);

    struct HostParam
    {
        juce::RangedAudioParameter* param = nullptr;
        int id = 0;
        std::atomic<float> lastSeen { -1.0f };      // normalised value last taken from the host parameter
        float lastPushed = -1.0e9f;                 // engine value last written back to the host
    };
    std::vector<std::unique_ptr<HostParam>> hostParams;

    juce::ValueTree prefsTree { "Prefs" };
    bool globalDirty = false;
    int  lastStorageVersion = 0;
    int  timerTicks = 0;
    juce::StringArray knownDevices;
    juce::String controllerText { "No controller detected" };
    bool controllerSeen = false;

    std::atomic<uint32_t> lastMidi { 0 };
    std::atomic<int> midiCounter { 0 };
    uint8_t ccLast[17][128] {};

    // external MIDI clock (standalone)
    double clockPpq = 0.0, clockBpm = 120.0, lastTickTime = -1.0, sampleCounter = 0.0, lastClockSeen = -1.0e9;
    bool   clockRunning = false, clockStarted = false;
    double currentSampleRate = 48000.0;

    // the app's own MIDI output port (created and destroyed on the message thread, used by the audio thread)
    std::unique_ptr<juce::MidiOutput> portOwner;
    std::atomic<juce::MidiOutput*> port { nullptr };
    int portCloseTicks = 0;

    // feedback guard: if our own MIDI output finds its way back in, the output is paused
    std::atomic<bool> feedbackTripped { false };
    bool   feedbackAnnounced = false;
    int    noteOnBurst = 0;
    double burstWindowStart = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChordiliusProcessor)
};
