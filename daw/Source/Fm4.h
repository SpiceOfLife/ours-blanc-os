// FM-4: 4-operator, 8-voice FM synthesizer (DX-style phase modulation), ported from ours-blanc Studio's FMKernel.swift.
// Operators 1..4 (index 0..3); modulation flows from a higher index to a lower one; operator 4 has self-feedback.
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

namespace obs
{
class Fm4Kernel
{
public:
    enum Global { algorithm, feedback, volume, velocitySense, globalCount };
    enum OpParam { ratio, detune, level, attack, decay, sustain, release, opParamCount };
    static constexpr int parameterCount = globalCount + 4 * opParamCount;
    static constexpr int voiceCount = 8, algorithmCount = 8;
    static int address (int op, int p) { return globalCount + op * opParamCount + p; }
    static juce::Range<float> range (int address);
    static const std::array<float, parameterCount> defaults;
    static const char* const algorithmNames[algorithmCount];

    std::array<std::atomic<float>, parameterCount> params;

    Fm4Kernel();
    void prepare (double sr) { sampleRate = sr > 0 ? sr : 48000; reset(); }
    void reset();
    void handleMidi (uint8_t status, uint8_t d1, uint8_t d2);
    void render (float* outL, float* outR, int n);

private:
    struct Coef { double ratio = 1, level = 0, attack = 0, decay = 0, sustain = 0, release = 0; };
    float value (int a) const;
    Coef coef (int op) const;
    void noteOn (int n, double vel);
    void noteOff (int n);
    void releaseNote (int n);
    void setPedal (bool down);
    void allNotesOff();
    void kill (int v);

    double sampleRate = 48000;
    int note[voiceCount]; bool held[voiceCount] {}; double velocity[voiceCount] {}; uint64_t age[voiceCount] {};
    double fb[voiceCount * 2] {}, phase[voiceCount * 4] {}, env[voiceCount * 4] {};
    uint8_t stage[voiceCount * 4] {};
    uint64_t ageCounter = 0;
    double bend = 0, bendTarget = 0, volS = 0.8;
    bool pedal = false, sustained[128] {};
};

class Fm4Processor : public juce::AudioProcessor
{
public:
    Fm4Processor();
    void prepareToPlay (double sr, int) override { kernel.prepare (sr); }
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;
    juce::AudioProcessorEditor* createEditor() override { return nullptr; }
    bool hasEditor() const override { return false; }
    const juce::String getName() const override { return "FM-4"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "E.Piano"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

private:
    Fm4Kernel kernel;
    std::array<juce::RangedAudioParameter*, Fm4Kernel::parameterCount> p {};
};
} // namespace obs
