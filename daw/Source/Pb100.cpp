#include "Pb100.h"
#include <cmath>

namespace obs
{
const std::array<float, BassKernel::numParams> BassKernel::defaults { 1, 1, 0.4f, 0.04f, 700, 0.25f, 0.45f, 0.004f, 0.35f, 0.55f, 0.08f, 0.25f, 0.75f, 0, 1 };
const std::array<float, BassKernel::numParams> BassKernel::lo { 0, 0, 0, 0, 40, 0, 0, 0.002f, 0.02f, 0, 0.01f, 0, 0, 0, 0 };
const std::array<float, BassKernel::numParams> BassKernel::hi { 4, 2, 1, 0.6f, 12000, 1, 1, 1.5f, 3, 1, 2.5f, 1, 1, 1, 1 };
const char* const BassKernel::names[numParams] { "Wave", "Octave", "Sub", "Glide", "Cutoff", "Resonance", "Env Amount",
    "Attack", "Decay", "Sustain", "Release", "Drive", "Volume", "Bright", "Legato" };

namespace
{
inline double polyBlep (double t, double dt)
{
    if (t < dt) { const double x = t / dt; return x + x - x * x - 1; }
    if (t > 1 - dt) { const double x = (t - 1) / dt; return x * x + x + x + 1; }
    return 0;
}
inline double saw (double t, double dt) { return 2 * t - 1 - polyBlep (t, dt); }
inline double pulse (double t, double dt, double duty)
{
    double y = t < duty ? 1 : -1;
    y += polyBlep (t, dt);
    double t2 = t + 1 - duty; if (t2 >= 1) t2 -= 1;
    return y - polyBlep (t2, dt);
}
inline double svf (double x, double g, double k, double& ic1, double& ic2)
{
    const double a1 = 1 / (1 + g * (g + k)), a2 = g * a1, a3 = g * a2;
    const double v3 = x - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3;
    ic1 = 2 * v1 - ic1; ic2 = 2 * v2 - ic2;
    return v2;
}
inline double softClip (double x)
{
    const double a = std::abs (x);
    if (a <= 0.7) return x;
    const double y = 0.7 + 0.3 * std::tanh ((a - 0.7) / 0.3);
    return x < 0 ? -y : y;
}
}

void BassKernel::Biquad::setHighShelf (double f, double gainDB, double sr)
{
    const double A = std::pow (10.0, gainDB / 40), w0 = 2 * juce::MathConstants<double>::pi * std::min (f, 0.45 * sr) / sr;
    const double cw = std::cos (w0), alpha = std::sin (w0) / 2 * std::sqrt (2.0), sq = 2 * std::sqrt (A) * alpha;
    const double a0 = (A + 1) - (A - 1) * cw + sq;
    b0 = A * ((A + 1) + (A - 1) * cw + sq) / a0;
    b1 = -2 * A * ((A - 1) + (A + 1) * cw) / a0;
    b2 = A * ((A + 1) + (A - 1) * cw - sq) / a0;
    a1 = 2 * ((A - 1) - (A + 1) * cw) / a0;
    a2 = ((A + 1) - (A - 1) * cw - sq) / a0;
}

double BassKernel::Biquad::process (double x)
{
    const double y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2;
    x2 = x1; x1 = x; y2 = y1; y1 = std::abs (y) < 1e-20 ? 0 : y;
    return y;
}

BassKernel::BassKernel()
{
    for (int i = 0; i < numParams; ++i) params[(size_t) i].store (defaults[(size_t) i]);
}

float BassKernel::value (Param p) const
{
    const float v = params[(size_t) p].load();
    return std::isfinite (v) ? juce::jlimit (lo[(size_t) p], hi[(size_t) p], v) : defaults[(size_t) p];
}

void BassKernel::prepare (double sr) { sampleRate = sr > 0 ? sr : 48000; reset(); }

void BassKernel::reset()
{
    heldCount = 0; pedalDown = false;
    std::fill (std::begin (sustained), std::end (sustained), false);
    gate = false; note = -1; gliding = false; bend = bendTarget = 0;
    phase1 = 0; phase2 = 0.37; phaseSub = 0; lfoPhase = 0;
    ampStage = filtStage = Stage::idle; amp = filt = 0;
    cutoffS = value (cutoff);
    volS = value (volume) * 0.9 * outputTrim;
    subS = value (sub) * 0.55;
    ic1a = ic2a = ic1b = ic2b = 0;
    shelf.reset(); lastBright = -1; dcX = dcY = 0;
}

void BassKernel::handleMidi (uint8_t status, uint8_t d1, uint8_t d2)
{
    switch (status & 0xF0)
    {
        case 0x90: if (d2 > 0) noteOn (d1, d2 / 127.0); else noteOff (d1); break;
        case 0x80: noteOff (d1); break;
        case 0xE0: bendTarget = (double) (((d2 & 0x7F) << 7 | (d1 & 0x7F)) - 8192) / 8192 * 2; break;
        case 0xB0:
            if (d1 == 64) setSustainPedal (d2 >= 64);
            else if (d1 == 120 || d1 == 123) allNotesOff();
            break;
        default: break;
    }
}

void BassKernel::noteOn (int n, double velocity)
{
    if (n < 0 || n > 127) return;
    const bool wasHeld = heldCount > 0;
    removeHeld (n);
    sustained[n] = false;
    if (heldCount < 128) held[heldCount++] = n;
    gateOn (n, juce::jlimit (0.0, 1.0, velocity), wasHeld);
}

void BassKernel::noteOff (int n)
{
    if (n < 0 || n > 127 || ! isHeld (n)) return;
    if (pedalDown) { sustained[n] = true; return; }
    releaseNote (n);
}

void BassKernel::setSustainPedal (bool down)
{
    pedalDown = down;
    if (down) return;
    for (int n = 0; n < 128; ++n)
        if (sustained[n]) { sustained[n] = false; releaseNote (n); }
}

void BassKernel::allNotesOff()
{
    heldCount = 0; pedalDown = false;
    std::fill (std::begin (sustained), std::end (sustained), false);
    if (gate) gateOff();
}

bool BassKernel::isHeld (int n) const
{
    for (int i = 0; i < heldCount; ++i) if (held[i] == n) return true;
    return false;
}

void BassKernel::removeHeld (int n)
{
    int w = 0;
    for (int r = 0; r < heldCount; ++r) if (held[r] != n) held[w++] = held[r];
    heldCount = w;
}

void BassKernel::releaseNote (int n)
{
    removeHeld (n);
    if (heldCount > 0) { const int top = held[heldCount - 1]; if (top != note) gateOn (top, 0.8, true); }
    else gateOff();
}

void BassKernel::gateOn (int n, double velocity, bool legatoNote)
{
    const double g = value (glide);
    targetPitch = n;
    if ((legatoNote || gate) && g > 0) gliding = true;
    else { pitch = targetPitch; gliding = false; }
    note = n;
    if (legatoNote && gate && value (legato) > 0.5f) return;
    gate = true;
    ampPeak = 0.45 + 0.55 * velocity; ampStage = Stage::attack;
    filtPeak = 0.55 + 0.45 * velocity; filtStage = Stage::attack;
}

void BassKernel::gateOff()
{
    gate = false;
    if (ampStage != Stage::idle) ampStage = Stage::release;
    if (filtStage != Stage::idle) filtStage = Stage::release;
}

void BassKernel::render (float* outL, float* outR, int frames)
{
    if (frames <= 0) return;
    const double sr = sampleRate;
    const int w = (int) std::lround (value (wave));
    const int oct = (int) std::lround (value (octave));
    const double octShift = oct == 0 ? -12 : (oct == 2 ? 12 : 0);
    const double subTarget = value (sub) * 0.55, g = value (glide), cutoffV = value (cutoff), resoV = value (reso);
    const double envAmt = value (envAmount) * 6, att = value (attack), dec = value (decay), sus = value (sustain), rel = value (release);
    const double drv = value (drive), volTarget = value (volume) * 0.9 * outputTrim;
    const float br = value (bright) > 0.5f ? 1.0f : 0.0f;
    if (br != lastBright) { lastBright = br; shelfOn = br > 0.5f; shelf.setHighShelf (2500, 7, sr); }

    const double oscGain = w == 2 ? 0.7 : (w == 4 ? 0.42 : 0.5);
    const double k1 = 1 / 0.54, k2 = 1 / (0.707 + resoV * resoV * 11);
    const double dk = 1 + drv * 14, dNorm = 1 / std::tanh (dk), pre = 0.8 + drv * 1.6, makeup = 1 / (1 + drv * 1.1);
    const double ampAttackStep = 1 / std::max (1.0, att * sr), filtAttackStep = 1 / std::max (1.0, std::max (att, 0.003) * sr);
    const double decayCoef = 1 - std::exp (-1 / (std::max (dec, 0.001) / 4 * sr));
    const double releaseCoef = 1 - std::exp (-1 / (std::max (rel, 0.001) / 4 * sr));
    const double glideCoef = g > 0 ? 1 - std::exp (-1 / (g / 3 * sr)) : 1;
    const double bendCoef = 1 - std::exp (-1 / (0.008 * sr)), smooth = 1 - std::exp (-1 / (0.005 * sr));
    const double lfoInc = 0.35 / sr, maxCut = 0.45 * sr, dcR = 1 - (2 * juce::MathConstants<double>::pi * 10 / sr);
    const double twoPi = 2 * juce::MathConstants<double>::pi;

    double lastMidi = -1e9, dt1 = 0;
    for (int i = 0; i < frames; ++i)
    {
        if (gliding)
        {
            pitch += (targetPitch - pitch) * glideCoef;
            if (std::abs (targetPitch - pitch) < 1e-4) { pitch = targetPitch; gliding = false; }
        }
        bend += (bendTarget - bend) * bendCoef;
        const double midi = pitch + octShift + bend;
        if (midi != lastMidi) { lastMidi = midi; dt1 = std::min (0.45, 440 * std::exp2 ((midi - 69) / 12) / sr); }

        switch (ampStage)
        {
            case Stage::attack: amp += ampPeak * ampAttackStep; if (amp >= ampPeak) { amp = ampPeak; ampStage = Stage::decay; } break;
            case Stage::decay: amp += (ampPeak * sus - amp) * decayCoef; break;
            case Stage::release: amp -= amp * releaseCoef; if (amp < 1e-6) { amp = 0; ampStage = Stage::idle; } break;
            case Stage::idle: break;
        }
        switch (filtStage)
        {
            case Stage::attack: filt += filtPeak * filtAttackStep; if (filt >= filtPeak) { filt = filtPeak; filtStage = Stage::decay; } break;
            case Stage::decay: filt += (sus - filt) * decayCoef; break;
            case Stage::release: filt -= filt * releaseCoef; if (filt < 1e-6) { filt = 0; filtStage = Stage::idle; } break;
            case Stage::idle: break;
        }

        double x;
        switch (w)
        {
            case 0: x = saw (phase1, dt1); break;
            case 2: x = 1 - 4 * std::abs (phase1 - 0.5); break;
            case 3: x = pulse (phase1, dt1, 0.25) + 0.5; break;
            case 4:
            {
                const double cents = 13 + 7 * std::sin (twoPi * lfoPhase);
                const double dt2 = std::min (0.45, dt1 * std::exp2 (cents / 1200));
                x = saw (phase1, dt1) + saw (phase2, dt2);
                phase2 += dt2; if (phase2 >= 1) phase2 -= 1;
                break;
            }
            default: x = pulse (phase1, dt1, 0.5); break;
        }
        const double dtS = dt1 * 0.5, xs = pulse (phaseSub, dtS, 0.5);
        subS += (subTarget - subS) * smooth;
        const double mix = x * oscGain + xs * subS;
        phase1 += dt1; if (phase1 >= 1) phase1 -= 1;
        phaseSub += dtS; if (phaseSub >= 1) phaseSub -= 1;
        lfoPhase += lfoInc; if (lfoPhase >= 1) lfoPhase -= 1;

        const double d = std::tanh (dk * mix * pre) * dNorm * makeup;
        cutoffS += (cutoffV - cutoffS) * smooth;
        const double fc = std::min (std::max (cutoffS * std::exp2 (envAmt * filt), 20.0), maxCut);
        const double gg = std::tan (juce::MathConstants<double>::pi * fc / sr);
        const double s2 = svf (svf (d, gg, k1, ic1a, ic2a), gg, k2, ic1b, ic2b);

        double y = s2 * amp;
        if (shelfOn) y = shelf.process (y);
        const double hp = y - dcX + dcR * dcY;
        dcX = y; dcY = hp;
        volS += (volTarget - volS) * smooth;
        const float out = (float) softClip (hp * volS);
        outL[i] = out;
        if (outR != nullptr) outR[i] = out;
    }
    for (double* v : { &ic1a, &ic2a, &ic1b, &ic2b, &dcY }) if (std::abs (*v) < 1e-20) *v = 0;
}

// ------------------------------------------------------------------------------------------------ processor
Pb100Processor::Pb100Processor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    using K = BassKernel;
    for (int i = 0; i < K::numParams; ++i)
    {
        const auto id = juce::String (K::names[i]).removeCharacters (" ").toLowerCase();
        juce::RangedAudioParameter* q = nullptr;
        if (i == K::wave)
            q = new juce::AudioParameterChoice ({ id, 1 }, K::names[i], { "Saw", "Square", "Triangle", "Pulse 25%", "Phaser" }, 1);
        else if (i == K::octave)
            q = new juce::AudioParameterChoice ({ id, 1 }, K::names[i], { "16'", "8'", "4'" }, 1);
        else if (i == K::bright || i == K::legato)
            q = new juce::AudioParameterBool ({ id, 1 }, K::names[i], K::defaults[(size_t) i] > 0.5f);
        else
        {
            juce::NormalisableRange<float> r (K::lo[(size_t) i], K::hi[(size_t) i]);
            if (i == K::cutoff) r.setSkewForCentre (800.0f);
            if (i == K::attack || i == K::decay || i == K::release || i == K::glide) r.setSkewForCentre (K::hi[(size_t) i] * 0.15f);
            const bool isTime = i == K::attack || i == K::decay || i == K::release || i == K::glide;
            const bool isHz = i == K::cutoff;
            auto attrs = juce::AudioParameterFloatAttributes().withStringFromValueFunction ([isTime, isHz] (float v, int)
            {
                if (isHz) return juce::String (juce::roundToInt (v)) + " Hz";
                if (isTime) return v < 1.0f ? juce::String (juce::roundToInt (v * 1000.0f)) + " ms" : juce::String (v, 2) + " s";
                return juce::String (juce::roundToInt (v * 100.0f)) + "%";
            });
            q = new juce::AudioParameterFloat ({ id, 1 }, K::names[i], r, K::defaults[(size_t) i], attrs);
        }
        addParameter (q);
        p[(size_t) i] = q;
    }
}

void Pb100Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    for (int i = 0; i < BassKernel::numParams; ++i)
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

void Pb100Processor::getStateInformation (juce::MemoryBlock& d)
{
    juce::DynamicObject::Ptr o = new juce::DynamicObject();
    for (auto* q : p) o->setProperty (q->getParameterID(), q->getValue());
    juce::MemoryOutputStream s (d, false);
    s << juce::JSON::toString (juce::var (o.get()), true);
}

void Pb100Processor::setStateInformation (const void* data, int size)
{
    const auto v = juce::JSON::parse (juce::String::fromUTF8 (static_cast<const char*> (data), size));
    for (auto* q : p)
        if (v.hasProperty (q->getParameterID())) q->setValueNotifyingHost ((float) v[q->getParameterID().toRawUTF8()]);
}
} // namespace obs
