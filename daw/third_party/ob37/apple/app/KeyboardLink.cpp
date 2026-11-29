// SPDX-License-Identifier: GPL-3.0-only
#include "KeyboardLink.h"

static bool isKeyboard (const juce::String& n)
{
    return n.containsIgnoreCase ("Felucca") || n.containsIgnoreCase ("SMK") || n.containsIgnoreCase ("OURS");
}

juce::String KeyboardLink::connect()
{
    close();
    juce::MidiDeviceInfo oi, ii;
    for (auto& d : juce::MidiOutput::getAvailableDevices()) if (isKeyboard (d.name)) { oi = d; break; }
    for (auto& d : juce::MidiInput::getAvailableDevices()) if (isKeyboard (d.name)) { ii = d; break; }
    if (oi.identifier.isEmpty() || ii.identifier.isEmpty())
        return "No SMK-37 on USB (connect it, with OURS-BLANC 37 1.6 or later)";
    out = juce::MidiOutput::openDevice (oi.identifier);
    in = juce::MidiInput::openDevice (ii.identifier, this);
    if (out == nullptr || in == nullptr) { close(); return "The SMK-37 is busy (another app has it?)"; }
    in->start();
    name = oi.name;
    std::vector<uint8_t> a;
    if (! ask (0x01, {}, a, 1500) || a.size() < 4 || a[0] != 0)
    {
        close();
        return "The SMK-37 does not answer: install OURS-BLANC 37 1.6 or later on it";
    }
    ver = juce::String (a[1]) + "." + juce::String (a[2]);
    if (a[1] < 1 || (a[1] == 1 && a[2] < 6))
    {
        close();
        return "The SMK-37 runs OURS-BLANC 37 " + ver + ": presets need 1.6 or later";
    }
    return {};
}

void KeyboardLink::close()
{
    if (in != nullptr) in->stop();
    in.reset();
    out.reset();
}

void KeyboardLink::handleIncomingMidiMessage (juce::MidiInput*, const juce::MidiMessage& m)
{
    if (! m.isSysEx()) return;
    auto* d = m.getSysExData();                      // (without F0 / F7)
    const int n = m.getSysExDataSize();
    if (n < 5 || d[0] != 0x7D || d[1] != 0x4F || d[2] != 0x42) return;
    const juce::ScopedLock sl (lock);
    if (want >= 0 && (d[3] & 0x3F) == want)
    {
        reply.assign (d + 4, d + n);
        want = -1;
        got.signal();
    }
}

bool KeyboardLink::ask (uint8_t cmd, const std::vector<uint8_t>& body, std::vector<uint8_t>& answer, int ms)
{
    if (out == nullptr) return false;
    std::vector<uint8_t> f { 0x7D, 0x4F, 0x42, cmd };
    f.insert (f.end(), body.begin(), body.end());
    {
        const juce::ScopedLock sl (lock);
        want = cmd;
        reply.clear();
        got.reset();
    }
    out->sendMessageNow (juce::MidiMessage::createSysExMessage (f.data(), (int) f.size()));
    if (! got.wait (ms)) { const juce::ScopedLock sl (lock); want = -1; return false; }
    const juce::ScopedLock sl (lock);
    answer = reply;
    return true;
}

void KeyboardLink::pack7 (const uint8_t* b, int n, std::vector<uint8_t>& o)
{
    for (int i = 0; i < n; i += 7)
    {
        const int g = juce::jmin (7, n - i);
        uint8_t hi = 0;
        for (int j = 0; j < g; ++j) hi |= (uint8_t) (((b[i + j] >> 7) & 1) << j);
        o.push_back (hi);
        for (int j = 0; j < g; ++j) o.push_back (b[i + j] & 0x7F);
    }
}

void KeyboardLink::unpack7 (const uint8_t* p, int n, std::vector<uint8_t>& o)
{
    while (n > 0)
    {
        const uint8_t hi = *p++;
        --n;
        const int g = juce::jmin (7, n);
        for (int i = 0; i < g; ++i) o.push_back ((uint8_t) (p[i] | (((hi >> i) & 1) << 7)));
        p += g; n -= g;
    }
}

bool KeyboardLink::getPreset (int slot, std::vector<uint8_t>& bytes)
{
    std::vector<uint8_t> a;
    if (! ask (0x10, { (uint8_t) (slot & 0x7F) }, a) || a.size() < 3 || a[0] != 0) return false;
    bytes.clear();
    unpack7 (a.data() + 2, (int) a.size() - 2, bytes);
    return bytes.size() > 5 && std::memcmp (bytes.data(), "OBP1", 4) == 0;
}

bool KeyboardLink::putPreset (int slot, const uint8_t* bytes, int n)
{
    std::vector<uint8_t> body { (uint8_t) (slot & 0x7F) }, a;
    pack7 (bytes, n, body);
    return ask (0x11, body, a) && ! a.empty() && a[0] == 0;
}
