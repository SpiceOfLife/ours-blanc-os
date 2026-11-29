// SPDX-License-Identifier: GPL-3.0-only
// OURS-BLANC 37 as an AudioProcessor: the engine (apple/engine/ob_engine.h) at 44.1 kHz, resampled to the host's rate.
// One engine per process (the firmware keeps its state in globals): a second instance stays silent and says so.
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "ob_engine.h"

class OBProcessor : public juce::AudioProcessor
{
public:
    OBProcessor();
    ~OBProcessor() override;

    void prepareToPlay (double sampleRate, int blockSize) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "OURS-BLANC 37"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }
    int getNumPrograms() override { return 16; }
    int getCurrentProgram() override { return juce::jmax (0, obe_preset_current()); }
    void setCurrentProgram (int i) override { if (isOwner()) obe_preset_recall (i); }
    const juce::String getProgramName (int i) override { return "P" + juce::String (i + 1) + " " + obe_preset_name (i); }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    bool isOwner() const { return owner; }          // this instance has the engine
    static juce::File dataFolder();                 // the engine's own files (settings, the sampler's bank)

    // the panel's keyboard and the MIDI the engine sends (its notes, SysEx answers), for the editor
    juce::MidiKeyboardState keyboardState;

    // the stand-alone app's microphone, into the sampler (SAMPLES > Record): mono, at the host's rate
    bool canRecord() const { return getTotalNumInputChannels() > 0; }
    void startRecording (double maxSeconds);
    std::vector<float> stopRecording();          // what was recorded (empty: nothing)
    bool recording() const { return recOn.load(); }
    double recordedSeconds() const { return (double) recN.load() / hostRate; }
    float inputLevel() const { return level.load(); }   // the peak of the last block, 0..1
    double rate() const { return hostRate; }

private:
    static BusesProperties buses();
    static void midiOut (const uint8_t* m, int n, void* ctx);
    bool owner = false;
    double hostRate = 44100.0;
    juce::LagrangeInterpolator rs[2];
    juce::AudioBuffer<float> eng;                   // engine-rate frames not yet used
    int engN = 0;
    std::vector<float> recBuf;
    std::atomic<bool> recOn { false };
    std::atomic<int> recN { 0 };
    std::atomic<float> level { 0.0f };
    juce::SpinLock outLock;                         // MIDI from the engine (its notes) to the host
    std::vector<juce::MidiMessage> outQueue;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OBProcessor)
};
