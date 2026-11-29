// SPDX-License-Identifier: GPL-3.0-only
// The SMK-37 Pro's panel on a screen: its display, K1..K8, F1..F4, the 16 pads, the buttons, the wheels, the 37 keys;
// and the presets (.obpreset files in iCloud Drive, the keyboard's pads over USB) and the sampler's sounds.
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Processor.h"
#include "KeyboardLink.h"

class OBPanel;
class PresetPanel;
class SamplePanel;

#if JUCE_MAC
struct GlobeMenuBar : juce::MenuBarModel       // 1.7: "Sequencer" in the Mac's menu bar (the stand-alone app)
{
    juce::StringArray getMenuBarNames() override;
    juce::PopupMenu getMenuForIndex (int, const juce::String&) override;
    void menuItemSelected (int, int) override;
};
#endif

class OBEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit OBEditor (OBProcessor&);
    ~OBEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

    OBProcessor& proc;
    void showPresets (bool);
    void showSamples (bool);
    bool keyPressed (const juce::KeyPress&) override;

private:
    void timerCallback() override;
    std::unique_ptr<OBPanel> panel;
    std::unique_ptr<PresetPanel> presets;
    std::unique_ptr<SamplePanel> samples;
#if JUCE_MAC
    std::unique_ptr<GlobeMenuBar> menu;
#endif
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OBEditor)
};
