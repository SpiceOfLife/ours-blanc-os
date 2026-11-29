// SPDX-License-Identifier: GPL-3.0-only
#include "Processor.h"
#include "Editor.h"
#include "PresetLibrary.h"

static std::atomic<OBProcessor*> gOwner { nullptr };

juce::File OBProcessor::dataFolder()
{
    auto d = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
#if JUCE_MAC
    d = d.getChildFile ("Application Support");
#endif
    return d.getChildFile ("OURS-BLANC 37");
}

juce::AudioProcessor::BusesProperties OBProcessor::buses()
{   // the stand-alone app has an input (the microphone, for the sampler); the plug-ins are instruments without one
    auto b = BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true);
    if (juce::PluginHostType::getPluginLoadedAs() == juce::AudioProcessor::wrapperType_Standalone)
        b = b.withInput ("Input", juce::AudioChannelSet::stereo(), true);
    return b;
}

OBProcessor::OBProcessor()
    : AudioProcessor (buses())
{
    OBProcessor* none = nullptr;
    owner = gOwner.compare_exchange_strong (none, this);
    if (owner)
    {
        auto d = dataFolder();
        d.createDirectory();
        obe_start (d.getFullPathName().toRawUTF8(), juce::JUCEApplicationBase::isStandaloneApp() ? 1 : 0);
        obe_set_midi_out (&OBProcessor::midiOut, this);
    }
}

OBProcessor::~OBProcessor()
{
    if (owner)
    {
        obe_set_midi_out (nullptr, nullptr);
        obe_save();
        gOwner.store (nullptr);   // (the engine keeps running: the next instance takes it as it is)
    }
}

bool OBProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet();
    return (l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
            || l.getMainOutputChannelSet() == juce::AudioChannelSet::mono())
        && (in.isDisabled() || in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo());
}

void OBProcessor::prepareToPlay (double sampleRate, int blockSize)
{
    hostRate = sampleRate > 0 ? sampleRate : 44100.0;
    rs[0].reset(); rs[1].reset();
    eng.setSize (2, (int) std::ceil (blockSize * OBE_RATE / hostRate) + 64 + 4096);
    eng.clear();
    engN = 0;
}

void OBProcessor::midiOut (const uint8_t* m, int n, void* ctx)
{
    auto* self = static_cast<OBProcessor*> (ctx);
    if (self == nullptr || n <= 0) return;
    const juce::SpinLock::ScopedLockType sl (self->outLock);
    if (self->outQueue.size() < 512)
        self->outQueue.emplace_back (m, n);
}

void OBProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples();
    if (! owner)
    {
        buffer.clear();
        midi.clear();
        return;
    }
    {   // the microphone (before the output overwrites the buffer): its level, and into the recording
        const int ins = juce::jmin (getTotalNumInputChannels(), buffer.getNumChannels());
        float pk = 0.0f;
        const bool rec = recOn.load();
        int at = recN.load();
        const int cap = (int) recBuf.size();
        for (int i = 0; i < n && ins > 0; ++i)
        {
            float v = 0.0f;
            for (int c = 0; c < ins; ++c) v += buffer.getReadPointer (c)[i];
            v /= (float) ins;
            pk = juce::jmax (pk, std::abs (v));
            if (rec && at < cap) recBuf[(size_t) at++] = v;
        }
        if (rec) recN.store (at);
        level.store (pk);
    }
    // the host's MIDI (the on-screen keys go straight to obe_key: the editor)
    for (const auto meta : midi)
    {
        const auto* d = meta.data;
        obe_midi (d, meta.numBytes);
    }
    midi.clear();
    {
        const juce::SpinLock::ScopedTryLockType sl (outLock);
        if (sl.isLocked())
        {
            for (auto& m : outQueue) midi.addEvent (m, 0);
            outQueue.clear();
        }
    }

    auto* L = buffer.getWritePointer (0);
    auto* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
    if (std::abs (hostRate - OBE_RATE) < 0.5)
    {
        std::vector<float> tmp;
        if (R == nullptr) { tmp.resize ((size_t) n); R = tmp.data(); obe_render (L, R, n); for (int i = 0; i < n; ++i) L[i] = 0.5f * (L[i] + R[i]); }
        else obe_render (L, R, n);
        return;
    }
    // resampled: the engine's frames into eng, then to the host's rate
    const double ratio = OBE_RATE / hostRate;
    const int need = (int) std::ceil (n * ratio) + 8;
    if (eng.getNumSamples() < need + 16) { eng.setSize (2, need + 4096, true, true); }
    if (engN < need)
    {
        obe_render (eng.getWritePointer (0, engN), eng.getWritePointer (1, engN), need - engN);
        engN = need;
    }
    const int used = rs[0].process (ratio, eng.getReadPointer (0), L, n);
    if (R != nullptr) rs[1].process (ratio, eng.getReadPointer (1), R, n);
    const int left = juce::jmax (0, engN - used);
    for (int c = 0; c < 2; ++c)
        std::memmove (eng.getWritePointer (c), eng.getReadPointer (c, used), sizeof (float) * (size_t) left);
    engN = left;
}

void OBProcessor::startRecording (double maxSeconds)
{
    recOn.store (false);
    recBuf.assign ((size_t) (juce::jmax (1.0, maxSeconds) * hostRate), 0.0f);   // (here, not in the audio thread)
    recN.store (0);
    recOn.store (true);
}

std::vector<float> OBProcessor::stopRecording()
{
    recOn.store (false);
    juce::Thread::sleep (30);                       // (the audio thread's last block)
    std::vector<float> r (recBuf.begin(), recBuf.begin() + juce::jlimit (0, (int) recBuf.size(), recN.load()));
    recN.store (0);
    return r;
}

void OBProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (! owner) return;
    std::vector<uint8_t> b (20000);
    const int n = obe_state_get (b.data(), (int) b.size());
    if (n > 0) dest.append (b.data(), (size_t) n);
}

void OBProcessor::setStateInformation (const void* data, int size)
{
    if (owner && size > 4) obe_state_put (static_cast<const uint8_t*> (data), size);
}

juce::AudioProcessorEditor* OBProcessor::createEditor() { return new OBEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new OBProcessor(); }
