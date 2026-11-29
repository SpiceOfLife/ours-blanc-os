// SPDX-License-Identifier: GPL-3.0-only
// The SMK-37 over USB MIDI (firmware 1.6+): presets to and from its 16 pads, as the same .obpreset bytes.
// SysEx F0 7D 4F 42 cmd ... F7 (firmware/src/app.c preset_sysex, ob_sampler.h): 01 HELLO, 10 GET, 11 PUT.
// Every call waits for the keyboard's answer (up to 3 s): call it off the message thread.
#pragma once
#include <juce_audio_devices/juce_audio_devices.h>

class KeyboardLink : private juce::MidiInputCallback
{
public:
    KeyboardLink() = default;
    ~KeyboardLink() override { close(); }

    juce::String connect();                          // "" if found and answering (then version()), else why not
    void close();
    bool connected() const { return out != nullptr && in != nullptr; }
    juce::String version() const { return ver; }
    juce::String deviceName() const { return name; }

    bool getPreset (int slot, std::vector<uint8_t>& bytes);   // slot 0..15, 127: the sound it plays now
    bool putPreset (int slot, const uint8_t* bytes, int n);

    static void pack7 (const uint8_t* b, int n, std::vector<uint8_t>& out);
    static void unpack7 (const uint8_t* p, int n, std::vector<uint8_t>& out);

private:
    void handleIncomingMidiMessage (juce::MidiInput*, const juce::MidiMessage&) override;
    bool ask (uint8_t cmd, const std::vector<uint8_t>& body, std::vector<uint8_t>& answer, int ms = 3000);

    std::unique_ptr<juce::MidiInput> in;
    std::unique_ptr<juce::MidiOutput> out;
    juce::String name, ver;
    juce::CriticalSection lock;
    juce::WaitableEvent got;
    int want = -1;
    std::vector<uint8_t> reply;
};
