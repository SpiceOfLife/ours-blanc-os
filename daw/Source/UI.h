// ours-blanc Studio's screens: transport bar, arrangement, piano roll, mixer, instrument / effect panels.
// Touch first (Surface Pro 3 at 1440 x 960 points), Apple HIG dark colours.
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"

namespace obs
{
namespace ui
{
const juce::Colour bg { 0xff000000 }, bg2 { 0xff1c1c1e }, bg3 { 0xff2c2c2e }, bg4 { 0xff3a3a3c }, sep { 0xff38383a },
                   label { 0xffffffff }, label2 { 0x99ebebf5 }, label3 { 0x4cebebf5 }, accent { 0xff0a84ff },
                   red { 0xffff453a }, green { 0xff30d158 }, orange { 0xffff9f0a }, yellow { 0xffffd60a };
juce::Font font (float size, bool bold = false);
}

class LookAndFeel : public juce::LookAndFeel_V4
{
public:
    LookAndFeel();
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    juce::Font getTextButtonFont (juce::TextButton&, int) override;
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider::SliderStyle, juce::Slider&) override;
    juce::Font getPopupMenuFont() override { return ui::font (17); }
    juce::Font getLabelFont (juce::Label&) override { return ui::font (15); }
    // Pop-up menus (also combo boxes and OURS-BLANC 37's menus) are drawn inside the main component, not as windows.
    juce::Component* getParentComponentForMenuOptions (const juce::PopupMenu::Options& o) override
    {
        if (auto* p = o.getParentComponent()) return p;
        return menuHost.getComponent();
    }
    juce::Component::SafePointer<juce::Component> menuHost;
};

class PianoRoll;
class ArrangeView;
class MixerView;

// A sheet over the screen (instrument editor, effect knobs, settings)
class Sheet : public juce::Component
{
public:
    Sheet (const juce::String& title, std::unique_ptr<juce::Component> content, std::function<void()> onClose = {});
    ~Sheet() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override {}
private:
    juce::String title;
    juce::TextButton done { "Done" };
    std::unique_ptr<juce::Component> content;
    std::function<void()> onClose;
};

// Knobs for every parameter of a processor without its own editor (PB-100, ours-blanc FX, plug-ins)
class ParamPanel : public juce::Component
{
public:
    explicit ParamPanel (juce::AudioProcessor&);
    void resized() override;
    void paint (juce::Graphics&) override;
private:
    struct Item { std::unique_ptr<juce::Slider> s; std::unique_ptr<juce::Label> l; std::unique_ptr<juce::SliderParameterAttachment> a; };
    std::vector<Item> items;
};

class MainComponent : public juce::Component, private juce::ChangeListener, private juce::Timer, private juce::MidiKeyboardState::Listener
{
public:
    explicit MainComponent (Engine&);
    ~MainComponent() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;
    void showView (const juce::String& v);   // tracks | mixer | roll | ob37 | pb100 (for snapshots / tests)

    Engine& engine;
    void openClip (int track, std::shared_ptr<Clip> clip);
    void closeClip();
    void showSheet (const juce::String& title, std::unique_ptr<juce::Component> c, std::function<void()> onClose = {});
    void closeSheet();
    void openInstrument (int track);
    void openInsert (int track);
    void trackMenu (int track);
    void addTrackMenu();
    void refresh();

private:
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void timerCallback() override;
    void handleNoteOn (juce::MidiKeyboardState*, int ch, int note, float v) override;
    void handleNoteOff (juce::MidiKeyboardState*, int ch, int note, float v) override;
    void projectMenu();
    void layoutTop (juce::Rectangle<int>);
    void updateTransport();

    LookAndFeel lnf;
    juce::TextButton home { "Home" }, project { "Project" }, rewind { "|<" }, playB { "Play" }, recB { "Rec" },
                     bpmDown { "-" }, bpmUp { "+" }, metro { "Click" }, loopB { "Loop" }, arrangeB { "Tracks" }, mixerB { "Mixer" },
                     addTrack { "+ Track" }, keysB { "Keys" };
    juce::Label positionL, bpmL, deviceL;
    std::unique_ptr<ArrangeView> arrange;
    std::unique_ptr<MixerView> mixer;
    std::unique_ptr<PianoRoll> roll;
    juce::MidiKeyboardState keyState;
    juce::MidiKeyboardComponent keys { keyState, juce::MidiKeyboardComponent::horizontalKeyboard };
    std::unique_ptr<Sheet> sheet;
    std::unique_ptr<juce::FileChooser> chooser;
    // Dialogs live inside this full-screen component, never in windows of their own: in the kiosk compositor a
    // separate window ends up stretched or behind the main one while, being modal, it blocks every tap.
public:
    void alert (const juce::String& title, const juce::String& message);
private:
    void importAudioSheet (int trackIndex);
    bool showMixer = false, showKeys = false;
    juce::String lastSummary;
};
} // namespace obs
