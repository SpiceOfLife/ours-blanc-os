#include "FxProcessor.h"
#include <cmath>
#include <cstring>
#include <cstdlib>
#define OBFX_NAMES
extern "C" {
#include "ob_fx_chain.h"
}

namespace obs
{
namespace
{
obfx_chain_t* C (void* p) { return static_cast<obfx_chain_t*> (p); }
}

FxProcessor::FxProcessor (Mode m)
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      mode (m)
{
    chain = std::calloc (1, sizeof (obfx_chain_t));
    obfx_chain_init (C (chain), 48000);
    auto add = [this] (int group, int index, const char* name, int def, int max)
    {
        auto id = juce::String (group) + "_" + juce::String (index);
        auto* q = new juce::AudioParameterInt ({ id, 1 }, name, 0, max, def);
        addParameter (q);
        knobs.push_back ({ group, index, q });
    };
    for (int k = 0; k < OBFX_NFX; ++k)
    {
        int def = OBFX_FX_DEF[k];
        if (m == Mode::reverbReturn) def = k == OBFX_RMIX ? 127 : (k == OBFX_DMIX || k == OBFX_CHO ? 0 : def);
        if (m == Mode::delayReturn) def = k == OBFX_DMIX ? 127 : (k == OBFX_RMIX || k == OBFX_CHO ? 0 : def);
        if (m == Mode::insert && (k == OBFX_RMIX || k == OBFX_DMIX || k == OBFX_CHO)) def = 0;   // a dry insert to start
        add (0, k, OBFX_FX_NAME[k], def, OBFX_FX_MAX[k]);
    }
    for (int k = 0; k < OBFX_NEQ; ++k) add (1, k, (juce::String ("EQ ") + OBFX_EQ_NAME[k]).toRawUTF8(), OBFX_EQ_DEF[k], 127);
    add (2, OBFX_S_AMT, "SHIMMER AMT", OBFX_SH_DEF[OBFX_S_AMT], 127);
    add (2, OBFX_S_INT, "SHIMMER INT", OBFX_SH_DEF[OBFX_S_INT], OBFX_SH_MAX[OBFX_S_INT]);
    add (3, OBFX_DL_TYPE, "DLY TYPE", OBFX_DL_DEF[OBFX_DL_TYPE], OBFX_DL_MAX[OBFX_DL_TYPE]);
    add (3, OBFX_DL_TONE, "DLY TONE", OBFX_DL_DEF[OBFX_DL_TONE], 127);
}

FxProcessor::~FxProcessor()
{
    obfx_chain_free (C (chain));
    std::free (chain);
}

void FxProcessor::prepareToPlay (double sr, int block)
{
    obfx_chain_set_rate (C (chain), (uint32_t) std::lround (sr));
    obfx_chain_reset (C (chain));
    dry.setSize (2, juce::jmax (block, 4096));
}

void FxProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    auto* c = C (chain);
    for (auto& k : knobs)
    {
        const auto v = (uint8_t) k.param->get();
        switch (k.group)
        {
            case 0: c->fx[k.index] = v; break;
            case 1: c->eq[k.index] = v; break;
            case 2: c->sh[k.index] = v; break;
            default: c->dl[k.index] = v; break;
        }
    }
    c->bpm = (uint32_t) juce::jlimit (20.0, 400.0, tempo.load());
    const int n = buffer.getNumSamples();
    if (buffer.getNumChannels() < 2 || n <= 0) return;
    const bool wetOnly = mode != Mode::insert;
    if (wetOnly)
    {
        if (dry.getNumSamples() < n) dry.setSize (2, n, false, false, true);
        dry.copyFrom (0, 0, buffer, 0, 0, n);
        dry.copyFrom (1, 0, buffer, 1, 0, n);
    }
    // the core: 1.0 = its full scale; our tracks run around 0.3 -> scale into its range and back
    obfx_chain_process (c, buffer.getWritePointer (0), buffer.getWritePointer (1), (uint32_t) n);
    if (wetOnly)
        for (int ch = 0; ch < 2; ++ch)
            buffer.addFrom (ch, 0, dry, ch, 0, n, -1.0f);   // the return carries only the room
}

void FxProcessor::getStateInformation (juce::MemoryBlock& d)
{
    juce::MemoryOutputStream s (d, false);
    for (auto& k : knobs) s.writeByte ((char) k.param->get());
}

void FxProcessor::setStateInformation (const void* data, int size)
{
    auto* b = static_cast<const uint8_t*> (data);
    for (size_t i = 0; i < knobs.size() && (int) i < size; ++i) *knobs[i].param = (int) b[i];
}
} // namespace obs
