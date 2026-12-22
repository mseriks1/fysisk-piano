#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include "Parameters.h"
#include <array>
#include <atomic>
#include <memory>

class PianoProcessor;

// Rebuilding the strings (sustain length, detune, tuning, stretch, width) takes about 0.7 s of design work,
// far too long for the audio thread. This thread builds a complete new piano with the new values and hands
// it over; the audio thread crossfades from the old one. It also frees the old piano.
class DesignWorker : public juce::Thread
{
public:
    explicit DesignWorker (PianoProcessor& p) : juce::Thread ("FysiskPiano design"), proc (p) {}
    void run() override;
private:
    PianoProcessor& proc;
};

class PianoProcessor : public juce::AudioProcessor
{
public:
    PianoProcessor();
    ~PianoProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    using juce::AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // ---- for the editor (message thread) ----
    void applyStyle (int index);
    int activeStrings() const { return activeKeys.load(); }
    bool sustainIsDown() const { return sustainNow.load(); }
    bool softIsDown() const { return softNow.load(); }
    bool isRebuilding() const { return rebuilding.load(); }
    float outputPeakDb() const { return peakDb.load(); }
    float getUiScale() const { return uiScale.load(); }
    void setUiScale (float s) { uiScale.store (s); }

    void readParams (float* engineParams) const;            // all engine values from the parameters

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState;   // the on-screen keyboard
    static constexpr int stateVersion = 1;

private:
    friend class DesignWorker;
    void designValues (std::array<float, 5>& v) const;      // the values that need a rebuild
    void handleMidi (const juce::MidiMessage& m);
    void updatePedals();
    void setParam (const char* id, float plain);

    std::unique_ptr<piano::Piano> cur;           // audio thread
    piano::Piano* fading = nullptr;              // audio thread: old piano during a crossfade
    int fadePos = 0, fadeLen = 1;
    std::atomic<piano::Piano*> ready { nullptr };   // worker -> audio thread
    std::atomic<piano::Piano*> trash { nullptr };   // audio thread -> worker (freed there)
    std::atomic<double> sampleRateHz { 0.0 };
    std::atomic<bool> rebuilding { false };
    std::array<float, 5> builtDesign {};         // worker: design values of the newest piano
    DesignWorker worker { *this };

    std::vector<std::atomic<float>*> raw;        // engineMap() order
    std::atomic<float>* sustainModeP = nullptr;
    std::atomic<float>* sustainHoldP = nullptr;
    std::atomic<float>* softHoldP = nullptr;

    // pedals (audio thread)
    int cc64 = -1, cc67 = 0;   // -1: the sustain pedal has not sent anything yet
    bool sustainSent = false, softSent = false;

    std::atomic<int> activeKeys { 0 };
    std::atomic<bool> sustainNow { false }, softNow { false };
    std::atomic<float> peakDb { -100.f };
    std::atomic<float> uiScale { 1.f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PianoProcessor)
};
