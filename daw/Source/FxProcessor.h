// ours-blanc FX: the effects of OURS-BLANC 37 (ours-blanc fx core) as one stereo insert, and as the send returns.
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

namespace obs
{
class FxProcessor : public juce::AudioProcessor
{
public:
    enum class Mode { insert, reverbReturn, delayReturn };
    explicit FxProcessor (Mode m = Mode::insert);
    ~FxProcessor() override;

    void prepareToPlay (double sr, int) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;
    juce::AudioProcessorEditor* createEditor() override { return nullptr; }
    bool hasEditor() const override { return false; }
    const juce::String getName() const override { return "ours-blanc FX"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    void setTempo (double bpm) { tempo.store (bpm); }

private:
    struct Knob { int group, index; juce::AudioParameterInt* param; };
    Mode mode;
    void* chain = nullptr;   // obfx_chain_t (C, ~270 KB)
    std::vector<Knob> knobs;
    std::atomic<double> tempo { 120.0 };
    juce::AudioBuffer<float> dry;
};
} // namespace obs
