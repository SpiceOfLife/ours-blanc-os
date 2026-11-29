// PB-100: the monophonic bass synth of ours-blanc Studio (iOS: Packages/BassDSP/BassKernel.swift), ported to C++.
//   osc (saw / square / triangle / 25 % pulse / phaser) + sub square (-1 oct) -> drive (tanh) -> 24 dB low-pass
//   (two TPT state-variable stages, the 2nd resonant) -> VCA (ADSR) -> bright shelf -> DC block -> volume -> limiter
// Last-note priority with legato and glide. Real-time safe.
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>

namespace obs
{
class BassKernel
{
public:
    enum Param { wave, octave, sub, glide, cutoff, reso, envAmount, attack, decay, sustain, release, drive, volume, bright, legato, numParams };
    static constexpr double outputTrim = 0.45;
    static const std::array<float, numParams> defaults, lo, hi;
    static const char* const names[numParams];

    std::array<std::atomic<float>, numParams> params;

    BassKernel();
    void prepare (double sampleRate);
    void reset();
    void handleMidi (uint8_t status, uint8_t d1, uint8_t d2);
    void noteOn (int n, double velocity);
    void noteOff (int n);
    void setSustainPedal (bool down);
    void allNotesOff();
    void render (float* outL, float* outR, int frames);   // overwrites

private:
    struct Biquad
    {
        double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, x1 = 0, x2 = 0, y1 = 0, y2 = 0;
        void reset() { x1 = x2 = y1 = y2 = 0; }
        void setHighShelf (double f, double gainDB, double sr);
        double process (double x);
    };
    enum class Stage { idle, attack, decay, release };
    float value (Param p) const;
    bool isHeld (int n) const;
    void removeHeld (int n);
    void releaseNote (int n);
    void gateOn (int n, double velocity, bool legatoNote);
    void gateOff();

    int held[128] {}; bool sustained[128] {};
    int heldCount = 0; bool pedalDown = false;
    double sampleRate = 48000;
    bool gate = false; int note = -1;
    double pitch = 45, targetPitch = 45; bool gliding = false;
    double bend = 0, bendTarget = 0;
    double phase1 = 0, phase2 = 0.37, phaseSub = 0, lfoPhase = 0;
    Stage ampStage = Stage::idle, filtStage = Stage::idle;
    double amp = 0, ampPeak = 1, filt = 0, filtPeak = 1;
    double cutoffS = 700, volS = 0, subS = 0;
    double ic1a = 0, ic2a = 0, ic1b = 0, ic2b = 0;
    Biquad shelf; bool shelfOn = false; float lastBright = -1;
    double dcX = 0, dcY = 0;
};

class Pb100Processor : public juce::AudioProcessor
{
public:
    Pb100Processor();
    void prepareToPlay (double sr, int) override { kernel.prepare (sr); }
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;
    juce::AudioProcessorEditor* createEditor() override { return nullptr; }
    bool hasEditor() const override { return false; }
    const juce::String getName() const override { return "PB-100"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 2.5; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

private:
    BassKernel kernel;
    std::array<juce::RangedAudioParameter*, BassKernel::numParams> p {};
};
} // namespace obs
