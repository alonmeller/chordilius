#include <juce_audio_utils/juce_audio_utils.h>
#include <cmath>

class SmokeProcessor final : public juce::AudioProcessor
{
public:
    SmokeProcessor() : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)) {}
    void prepareToPlay (double sr, int) override { sampleRate = sr; }
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    void processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& m) override
    {
        b.clear();
        for (const auto meta : m)
        {
            const auto msg = meta.getMessage();
            if (msg.isNoteOn())  { freq = juce::MidiMessage::getMidiNoteInHertz (msg.getNoteNumber()); gain = 0.2f; }
            if (msg.isNoteOff()) gain = 0.0f;
        }
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const float s = gain * (float) std::sin (phase);
            phase += 2.0 * juce::MathConstants<double>::pi * freq / sampleRate;
            for (int c = 0; c < b.getNumChannels(); ++c) b.setSample (c, i, s);
        }
        m.clear();
    }
    juce::AudioProcessorEditor* createEditor() override { return new juce::GenericAudioProcessorEditor (*this); }
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Chordilius"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override {}
    void setStateInformation (const void*, int) override {}
private:
    double sampleRate = 44100.0, phase = 0.0, freq = 440.0; float gain = 0.0f;
};

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SmokeProcessor(); }
