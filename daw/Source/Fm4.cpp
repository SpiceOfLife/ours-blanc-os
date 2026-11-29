#include "Fm4.h"

namespace obs
{
namespace
{
std::array<float, Fm4Kernel::parameterCount> patch (int alg, float fbk, float vol, float vel, const float ops[4][7])
{
    std::array<float, Fm4Kernel::parameterCount> v {};
    v[Fm4Kernel::algorithm] = (float) alg; v[Fm4Kernel::feedback] = fbk; v[Fm4Kernel::volume] = vol; v[Fm4Kernel::velocitySense] = vel;
    for (int op = 0; op < 4; ++op)
        for (int k = 0; k < Fm4Kernel::opParamCount; ++k) v[(size_t) Fm4Kernel::address (op, k)] = ops[op][k];
    return v;
}
const float ePiano[4][7] { { 1, 0, 1.0f, 0.002f, 2.0f, 0.0f, 0.5f },
                           { 14, 3, 0.22f, 0.001f, 0.4f, 0.0f, 0.2f },
                           { 1, -3, 1.0f, 0.002f, 2.4f, 0.0f, 0.5f },
                           { 1, 0, 0.4f, 0.001f, 1.2f, 0.1f, 0.4f } };
// bit k of modMask[alg][target] set = operator k modulates target; carrierMask bit k = operator k is heard
const uint8_t modMask[8][4] { { 0b0010, 0b0100, 0b1000, 0 }, { 0b0110, 0, 0b1000, 0 }, { 0b0010, 0b1100, 0, 0 },
                              { 0b0010, 0, 0b1000, 0 }, { 0b1000, 0b1000, 0b1000, 0 }, { 0, 0, 0b1000, 0 },
                              { 0b1110, 0, 0, 0 }, { 0, 0, 0, 0 } };
const uint8_t carrierMask[8] { 0b0001, 0b0001, 0b0001, 0b0101, 0b0111, 0b0111, 0b0001, 0b1111 };
const char* const opNames[7] { "Ratio", "Detune", "Level", "Attack", "Decay", "Sustain", "Release" };

inline void step (double& e, uint8_t& s, const double a, const double d, const double sus, const double r)
{
    switch (s)
    {
        case 1: e += a; if (e >= 1) { e = 1; s = 2; } break;
        case 2: e += (sus - e) * d; break;
        case 3: e -= e * r; if (e < 1e-5) { e = 0; s = 0; } break;
        default: break;
    }
}
} // namespace

const std::array<float, Fm4Kernel::parameterCount> Fm4Kernel::defaults = patch (3, 0.1f, 0.8f, 0.6f, ePiano);
const char* const Fm4Kernel::algorithmNames[algorithmCount] {
    "4>3>2>1", "(4>3)+2 > 1", "(4+3)>2>1", "4>3, 2>1", "4>(1,2,3)", "4>3 + 2 + 1", "(2+3+4)>1", "1+2+3+4" };

juce::Range<float> Fm4Kernel::range (int a)
{
    static const juce::Range<float> g[] { { 0, 7 }, { 0, 1 }, { 0, 1 }, { 0, 1 } };
    static const juce::Range<float> o[] { { 0.5f, 16 }, { -50, 50 }, { 0, 1 }, { 0.001f, 3 }, { 0.01f, 8 }, { 0, 1 }, { 0.01f, 8 } };
    return a < globalCount ? g[a] : o[(a - globalCount) % opParamCount];
}

Fm4Kernel::Fm4Kernel()
{
    for (int i = 0; i < parameterCount; ++i) params[(size_t) i].store (defaults[(size_t) i]);
    for (auto& n : note) n = -1;
}

float Fm4Kernel::value (int a) const
{
    const float v = params[(size_t) a].load();
    return std::isfinite (v) ? range (a).clipValue (v) : defaults[(size_t) a];
}

void Fm4Kernel::kill (int v)
{
    note[v] = -1; held[v] = false; fb[v * 2] = fb[v * 2 + 1] = 0;
    for (int k = 0; k < 4; ++k) { phase[v * 4 + k] = 0; env[v * 4 + k] = 0; stage[v * 4 + k] = 0; }
}

void Fm4Kernel::reset()
{
    for (int v = 0; v < voiceCount; ++v) kill (v);
    pedal = false; std::fill (std::begin (sustained), std::end (sustained), false);
    bend = bendTarget = 0; volS = value (volume);
}

void Fm4Kernel::handleMidi (uint8_t status, uint8_t d1, uint8_t d2)
{
    switch (status & 0xF0)
    {
        case 0x90: if (d2 > 0) noteOn (d1 & 0x7F, (d2 & 0x7F) / 127.0); else noteOff (d1 & 0x7F); break;
        case 0x80: noteOff (d1 & 0x7F); break;
        case 0xE0: bendTarget = (double) (((d2 & 0x7F) << 7 | (d1 & 0x7F)) - 8192) / 8192.0 * 2.0; break;
        case 0xB0: if (d1 == 64) setPedal (d2 >= 64); if (d1 == 120 || d1 == 123) allNotesOff(); break;
        default: break;
    }
}

void Fm4Kernel::noteOn (int n, double vel)
{
    if (n < 0 || n > 127) return;
    sustained[n] = false;
    int idx = -1;
    for (int v = 0; v < voiceCount && idx < 0; ++v) if (note[v] == n) idx = v;
    for (int v = 0; v < voiceCount && idx < 0; ++v) if (note[v] < 0) idx = v;
    if (idx < 0)
    {   // steal: prefer released voices, then the oldest
        uint64_t best = UINT64_MAX;
        for (int v = 0; v < voiceCount; ++v) if (! held[v] && age[v] < best) { best = age[v]; idx = v; }
        if (idx < 0) for (int v = 0; v < voiceCount; ++v) if (age[v] < best) { best = age[v]; idx = v; }
    }
    if (note[idx] != n) kill (idx);
    note[idx] = n; held[idx] = true; velocity[idx] = juce::jlimit (0.0, 1.0, vel); age[idx] = ++ageCounter;
    for (int k = 0; k < 4; ++k) stage[idx * 4 + k] = 1;
}

void Fm4Kernel::noteOff (int n)
{
    if (n < 0 || n > 127) return;
    if (pedal) { sustained[n] = true; return; }
    releaseNote (n);
}

void Fm4Kernel::releaseNote (int n)
{
    for (int v = 0; v < voiceCount; ++v)
        if (note[v] == n && held[v])
        {
            held[v] = false;
            for (int k = 0; k < 4; ++k) if (stage[v * 4 + k] != 0) stage[v * 4 + k] = 3;
        }
}

void Fm4Kernel::setPedal (bool down)
{
    pedal = down;
    if (down) return;
    for (int n = 0; n < 128; ++n) if (sustained[n]) { sustained[n] = false; releaseNote (n); }
}

void Fm4Kernel::allNotesOff()
{
    pedal = false; std::fill (std::begin (sustained), std::end (sustained), false);
    for (int v = 0; v < voiceCount; ++v)
        if (note[v] >= 0) { held[v] = false; for (int k = 0; k < 4; ++k) if (stage[v * 4 + k] != 0) stage[v * 4 + k] = 3; }
}

Fm4Kernel::Coef Fm4Kernel::coef (int op) const
{
    const double sr = sampleRate;
    Coef c;
    c.ratio = value (address (op, ratio)) * std::exp2 (value (address (op, detune)) / 1200.0);
    c.level = value (address (op, level));
    c.attack = 1.0 / juce::jmax (1.0, value (address (op, attack)) * sr);
    c.decay = 1.0 - std::exp (-1.0 / (value (address (op, decay)) / 4.0 * sr));
    c.sustain = value (address (op, sustain));
    c.release = 1.0 - std::exp (-1.0 / (value (address (op, release)) / 4.0 * sr));
    return c;
}

void Fm4Kernel::render (float* outL, float* outR, int n)
{
    if (n <= 0) return;
    const double sr = sampleRate;
    const int alg = juce::jlimit (0, algorithmCount - 1, juce::roundToInt (value (algorithm)));
    const uint8_t m0 = modMask[alg][0], m1 = modMask[alg][1], m2 = modMask[alg][2], cm = carrierMask[alg];
    int carriers = 0; for (int k = 0; k < 4; ++k) carriers += (cm >> k) & 1;
    const double fbAmount = value (feedback) * juce::MathConstants<double>::pi;
    const double volTarget = value (volume), velSense = value (velocitySense);
    const double carrierNorm = 0.35 / std::sqrt ((double) carriers);
    const double smooth = 1 - std::exp (-1 / (0.005 * sr)), bendCoef = 1 - std::exp (-1 / (0.008 * sr));
    const double modIndex = 4 * juce::MathConstants<double>::pi, twoPi = juce::MathConstants<double>::twoPi;
    const Coef c[4] { coef (0), coef (1), coef (2), coef (3) };

    std::fill (outL, outL + n, 0.0f);
    double bendEnd = bend;
    for (int i = 0; i < n; ++i) bendEnd += (bendTarget - bendEnd) * bendCoef;

    for (int v = 0; v < voiceCount; ++v)
    {
        if (note[v] < 0) continue;
        const int base = v * 4;
        const double velGain = 1 - velSense + velSense * velocity[v];
        const double mod = modIndex * velGain;
        const double baseHz = 440.0 * std::exp2 ((note[v] - 69) / 12.0);
        double b = bend;
        double p0 = phase[base], p1 = phase[base + 1], p2 = phase[base + 2], p3 = phase[base + 3];
        double e0 = env[base], e1 = env[base + 1], e2 = env[base + 2], e3 = env[base + 3];
        uint8_t s0 = stage[base], s1 = stage[base + 1], s2 = stage[base + 2], s3 = stage[base + 3];
        double f1 = fb[v * 2], f2 = fb[v * 2 + 1];
        for (int i = 0; i < n; ++i)
        {
            b += (bendTarget - b) * bendCoef;
            const double f = baseHz * std::exp2 (b / 12.0) / sr;
            step (e0, s0, c[0].attack, c[0].decay, c[0].sustain, c[0].release);
            step (e1, s1, c[1].attack, c[1].decay, c[1].sustain, c[1].release);
            step (e2, s2, c[2].attack, c[2].decay, c[2].sustain, c[2].release);
            step (e3, s3, c[3].attack, c[3].decay, c[3].sustain, c[3].release);
            const double o3 = std::sin (twoPi * p3 + fbAmount * (f1 + f2) * 0.5) * e3 * c[3].level;
            f2 = f1; f1 = o3;
            double m = (m2 & 0b1000) ? o3 : 0.0;
            const double o2 = std::sin (twoPi * p2 + m * mod) * e2 * c[2].level;
            m = ((m1 & 0b1000) ? o3 : 0.0) + ((m1 & 0b0100) ? o2 : 0.0);
            const double o1 = std::sin (twoPi * p1 + m * mod) * e1 * c[1].level;
            m = ((m0 & 0b1000) ? o3 : 0.0) + ((m0 & 0b0100) ? o2 : 0.0) + ((m0 & 0b0010) ? o1 : 0.0);
            const double o0 = std::sin (twoPi * p0 + m * mod) * e0 * c[0].level;
            double y = 0;
            if (cm & 0b0001) y += o0;
            if (cm & 0b0010) y += o1;
            if (cm & 0b0100) y += o2;
            if (cm & 0b1000) y += o3;
            outL[i] += (float) (y * carrierNorm * velGain);
            p0 += f * c[0].ratio; p0 -= std::floor (p0);
            p1 += f * c[1].ratio; p1 -= std::floor (p1);
            p2 += f * c[2].ratio; p2 -= std::floor (p2);
            p3 += f * c[3].ratio; p3 -= std::floor (p3);
        }
        phase[base] = p0; phase[base + 1] = p1; phase[base + 2] = p2; phase[base + 3] = p3;
        env[base] = e0; env[base + 1] = e1; env[base + 2] = e2; env[base + 3] = e3;
        stage[base] = s0; stage[base + 1] = s1; stage[base + 2] = s2; stage[base + 3] = s3;
        fb[v * 2] = f1; fb[v * 2 + 1] = f2;
        // the voice ends when every carrier envelope has finished
        const bool sounding = ((cm & 1) && s0) || ((cm & 2) && s1) || ((cm & 4) && s2) || ((cm & 8) && s3);
        if (! sounding) kill (v);
    }
    bend = bendEnd;

    double vol = volS;
    for (int i = 0; i < n; ++i)
    {
        vol += (volTarget - vol) * smooth;
        double y = outL[i] * vol;
        const double a = std::abs (y);
        if (a > 0.7) y = (y < 0 ? -1 : 1) * (0.7 + 0.3 * std::tanh ((a - 0.7) / 0.3));
        outL[i] = (float) y;
        if (outR != nullptr) outR[i] = (float) y;
    }
    volS = vol;
}

// ------------------------------------------------------------------------------------------------ processor
Fm4Processor::Fm4Processor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    using K = Fm4Kernel;
    const auto pct = juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + "%"; });
    const auto sec = juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return v < 1 ? juce::String (juce::roundToInt (v * 1000)) + " ms" : juce::String (v, 2) + " s"; });
    juce::StringArray algs; for (auto* a : K::algorithmNames) algs.add (a);
    p[K::algorithm] = new juce::AudioParameterChoice ({ "algorithm", 1 }, "Algorithm", algs, (int) K::defaults[K::algorithm]);
    p[K::feedback] = new juce::AudioParameterFloat ({ "feedback", 1 }, "Feedback", { 0, 1 }, K::defaults[K::feedback], pct);
    p[K::volume] = new juce::AudioParameterFloat ({ "volume", 1 }, "Volume", { 0, 1 }, K::defaults[K::volume], pct);
    p[K::velocitySense] = new juce::AudioParameterFloat ({ "velsense", 1 }, "Velocity", { 0, 1 }, K::defaults[K::velocitySense], pct);
    for (int op = 0; op < 4; ++op)
        for (int k = 0; k < K::opParamCount; ++k)
        {
            const int a = K::address (op, k);
            const auto r = K::range (a);
            const juce::String id = "op" + juce::String (op + 1) + juce::String (opNames[k]).toLowerCase();
            const juce::String name = "Op" + juce::String (op + 1) + " " + opNames[k];
            juce::NormalisableRange<float> nr (r.getStart(), r.getEnd());
            if (k == K::ratio) { nr.interval = 0.5f; nr.setSkewForCentre (4.0f); }
            if (k == K::attack || k == K::decay || k == K::release) nr.setSkewForCentre (r.getEnd() * 0.1f);
            auto attrs = k == K::level || k == K::sustain ? pct
                       : k == K::attack || k == K::decay || k == K::release ? sec
                       : k == K::detune ? juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v)) + " ct"; })
                       : juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (v, 1); });
            p[(size_t) a] = new juce::AudioParameterFloat ({ id, 1 }, name, nr, K::defaults[(size_t) a], attrs);
        }
    for (auto* q : p) addParameter (q);
}

void Fm4Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    for (int i = 0; i < Fm4Kernel::parameterCount; ++i)
        kernel.params[(size_t) i].store (p[(size_t) i]->convertFrom0to1 (p[(size_t) i]->getValue()));
    const int n = buffer.getNumSamples();
    auto* L = buffer.getWritePointer (0);
    auto* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
    int pos = 0;
    for (const auto m : midi)
    {
        const int at = juce::jlimit (0, n, m.samplePosition);
        if (at > pos) { kernel.render (L + pos, R ? R + pos : nullptr, at - pos); pos = at; }
        if (m.numBytes >= 2) kernel.handleMidi (m.data[0], m.data[1], m.numBytes > 2 ? m.data[2] : 0);
    }
    if (pos < n) kernel.render (L + pos, R ? R + pos : nullptr, n - pos);
    for (int c = 2; c < buffer.getNumChannels(); ++c) buffer.clear (c, 0, n);
}

void Fm4Processor::getStateInformation (juce::MemoryBlock& d)
{
    juce::DynamicObject::Ptr o = new juce::DynamicObject();
    for (auto* q : p) o->setProperty (q->getParameterID(), q->getValue());
    juce::MemoryOutputStream s (d, false);
    s << juce::JSON::toString (juce::var (o.get()), true);
}

void Fm4Processor::setStateInformation (const void* data, int size)
{
    const auto v = juce::JSON::parse (juce::String::fromUTF8 (static_cast<const char*> (data), size));
    for (auto* q : p)
        if (v.hasProperty (q->getParameterID())) q->setValueNotifyingHost ((float) v[q->getParameterID().toRawUTF8()]);
}
} // namespace obs
