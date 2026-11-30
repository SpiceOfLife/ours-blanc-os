// SPDX-License-Identifier: GPL-3.0-only
#include "Editor.h"
#include "PresetLibrary.h"
#if JUCE_LINUX
 #include "InlineDialog.h"   // ours-blanc Studio
#endif

// ours-blanc Studio (kiosk): dialogs go inside the app's window, never into windows of their own.
static juce::Component* obDialogHost (juce::Component* c)
{
   #if JUCE_LINUX
    if (c == nullptr) return nullptr;
    auto* top = c->getTopLevelComponent();
    if (auto* rw = dynamic_cast<juce::ResizableWindow*> (top))
        if (auto* content = rw->getContentComponent()) return content;
    return top;
   #else
    (void) c; return nullptr;
   #endif
}
static bool obNativeChooser()
{
   #if JUCE_LINUX
    return false;   // JUCE's own chooser, inside the window
   #else
    return true;
   #endif
}

namespace
{
const juce::Colour kBg (0xff15141b), kPanel (0xff1e1d26), kLine (0xff34323f), kInk (0xffe6e2ec), kDim (0xff8a8698),
    kAcc (0xffe0702a), kRec (0xffff5a50), kLed (0xffc4a0ff);
constexpr int W = 1180, H = 500;                 // the panel, drawn at this size and scaled to the window (the keys slide over it)
constexpr int KH = 196;                          // the keys' drawer

juce::Font mono (float h, bool bold = false)
{
    return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), h, bold ? juce::Font::bold : juce::Font::plain));
}

// ---------------------------------------------------------------------------------------------------- the display
struct Screen : juce::Component
{
    juce::Image img { juce::Image::ARGB, 240, 240, true };
    uint32_t gen = 0;
    std::vector<uint32_t> px = std::vector<uint32_t> (240 * 240);
    void update()
    {
        const uint32_t g = obe_screen (px.data());
        if (g == gen) return;
        gen = g;
        juce::Image::BitmapData bd (img, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < 240; ++y)
            for (int x = 0; x < 240; ++x)
                bd.setPixelColour (x, y, juce::Colour (px[(size_t) (y * 240 + x)]));
        repaint();
    }
    void paint (juce::Graphics& g) override
    {
        g.setColour (juce::Colours::black);
        g.fillRoundedRectangle (getLocalBounds().toFloat(), 8.0f);
        g.setImageResamplingQuality (juce::Graphics::lowResamplingQuality);
        g.drawImage (img, getLocalBounds().reduced (8).toFloat(), juce::RectanglePlacement::centred);
    }
    // 1.7: a touch on the screen reaches a sequencer's field (drop water, place food, move the sun, the predator...)
    juce::uint32 tDrag = 0;
    void touch (juce::Point<float> p)
    {
        auto r = getLocalBounds().reduced (8).toFloat();
        const int x = juce::roundToInt ((p.x - r.getX()) * 240.0f / r.getWidth()), y = juce::roundToInt ((p.y - r.getY()) * 240.0f / r.getHeight());
        obe_touch (juce::jlimit (0, 239, x), juce::jlimit (0, 239, y));
    }
    void mouseDown (const juce::MouseEvent& e) override { tDrag = juce::Time::getMillisecondCounter(); touch (e.position); }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        const auto now = juce::Time::getMillisecondCounter();
        if (now - tDrag > 120) { tDrag = now; touch (e.position); }   // (a drag: a few touches, not a flood)
    }
};

// 1.7: the GLOBE screen's list (the metronome, the ten sequencers), as a menu: the SEQ button, the Mac's menu bar
static juce::PopupMenu globeMenu()
{
    juce::PopupMenu m;
    const int cur = obe_gapp();
    for (int a = 0; a <= 10; ++a)
    {
        static const char* const NAMES[11] = { "Metronome", "Slime Mold", "Pendulum", "L-System", "Ripple Tank", "Boids", "Marble",
                                               "Breath & Heart", "Sand", "Planetarium", "Life" };
        juce::PopupMenu::Item it (a == 0 ? juce::String (NAMES[0]) : juce::String (a) + "  " + NAMES[a]);
        it.setID (100 + a).setTicked (a == cur);
#if JUCE_MAC
        it.shortcutKeyDescription = a == 0 ? juce::String (juce::CharPointer_UTF8 ("\xe2\x87\xa7\xe2\x8c\x98M")) : juce::String (juce::CharPointer_UTF8 ("\xe2\x8c\x98")) + juce::String (a % 10);
#endif
        m.addItem (it);
        if (a == 0) m.addSeparator();
    }
    m.addSeparator();
    m.addItem (juce::PopupMenu::Item (obe_gapp_running() ? "Stop" : "Play").setID (90));
    m.addItem (juce::PopupMenu::Item (obe_globe_shown() ? "Show the synth" : "Show the GLOBE screen").setID (91));
    m.addSeparator();                            // 1.8: the drone (apart from all of the above)
    {
        juce::PopupMenu::Item d ("Drone");
        d.setID (92).setTicked (obe_drone_on() != 0);
        juce::PopupMenu::Item p ("Drone Page");
        p.setID (93).setTicked (obe_drone_shown() != 0);
#if JUCE_MAC
        d.shortcutKeyDescription = juce::String (juce::CharPointer_UTF8 ("\xe2\x8c\x98""D"));
        p.shortcutKeyDescription = juce::String (juce::CharPointer_UTF8 ("\xe2\x87\xa7\xe2\x8c\x98""D"));
#endif
        m.addItem (d);
        m.addItem (p);
    }
    return m;
}
static void globeMenuPicked (int id)
{
    if (id >= 100 && id <= 110) obe_set_gapp (id - 100);
    else if (id == 90) obe_gapp_play (! obe_gapp_running());
    else if (id == 91) { obe_show_drone (0); obe_show_globe (! obe_globe_shown()); }
    else if (id == 92) obe_drone_set (! obe_drone_on());
    else if (id == 93) obe_show_drone (! obe_drone_shown());
}

// ---------------------------------------------------------------------------------------------------- K1..K8
struct Knob : juce::Component
{
    int index = 0;
    juce::String name, value;
    int v = 0, max = 127;
    float acc = 0.0f;
    juce::Point<float> last;
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        auto dial = r.removeFromTop (r.getWidth()).reduced (10.0f);
        g.setColour (kPanel.brighter (0.15f));
        g.fillEllipse (dial);
        g.setColour (kLine);
        g.drawEllipse (dial, 1.5f);
        const float a0 = juce::MathConstants<float>::pi * 1.25f, span = juce::MathConstants<float>::pi * 1.5f;
        const float t = max > 0 ? juce::jlimit (0.0f, 1.0f, (float) v / (float) max) : 0.0f;
        juce::Path arc;
        arc.addCentredArc (dial.getCentreX(), dial.getCentreY(), dial.getWidth() * 0.5f + 5.0f, dial.getWidth() * 0.5f + 5.0f,
                           0.0f, -a0 + juce::MathConstants<float>::twoPi, -a0 + juce::MathConstants<float>::twoPi + span * t, true);
        g.setColour (kAcc);
        g.strokePath (arc, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        const float ang = -a0 + span * t + juce::MathConstants<float>::twoPi;
        auto c = dial.getCentre();
        g.setColour (kInk);
        g.drawLine (c.x, c.y, c.x + std::sin (ang) * dial.getWidth() * 0.42f, c.y - std::cos (ang) * dial.getWidth() * 0.42f, 3.0f);
        g.setColour (kDim);
        g.setFont (mono (11.0f));
        g.drawText ("K" + juce::String (index + 1), r.removeFromTop (14.0f), juce::Justification::centred);
        g.setColour (kInk);
        g.setFont (mono (12.0f, true));
        g.drawFittedText (name, r.removeFromTop (16.0f).toNearestInt(), juce::Justification::centred, 1, 0.7f);
        g.setColour (kAcc);
        g.drawFittedText (value, r.removeFromTop (16.0f).toNearestInt(), juce::Justification::centred, 1, 0.7f);
    }
    void mouseDown (const juce::MouseEvent& e) override { last = e.position; acc = 0.0f; }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        acc += (last.y - e.position.y) + (e.position.x - last.x) * 0.5f;
        last = e.position;
        const float step = e.mods.isShiftDown() ? 18.0f : 7.0f;   // (a detent per few points: as turning the encoder)
        const int d = (int) (acc / step);
        if (d != 0) { obe_turn (index, d); acc -= (float) d * step; }
    }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override
    {
        acc += w.deltaY * 40.0f;
        const int d = (int) acc;
        if (d != 0) { obe_turn (index, d); acc -= (float) d; }
    }
};

// ---------------------------------------------------------------------------------------------------- F1..F4
struct Fader : juce::Component
{
    int index = 0;
    juce::String name;
    int v = 0;
    bool dragging = false;
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        auto label = r.removeFromBottom (34.0f);
        auto track = r.withSizeKeepingCentre (8.0f, r.getHeight() - 16.0f);
        g.setColour (kLine);
        g.fillRoundedRectangle (track, 4.0f);
        const float y = track.getBottom() - track.getHeight() * (float) v / 127.0f;
        g.setColour (kAcc.withAlpha (0.55f));
        g.fillRoundedRectangle (track.withTop (y), 4.0f);
        g.setColour (kInk);
        g.fillRoundedRectangle (juce::Rectangle<float> (r.getCentreX() - 16.0f, y - 7.0f, 32.0f, 14.0f), 3.0f);
        g.setColour (kDim);
        g.setFont (mono (11.0f));
        g.drawText ("F" + juce::String (index + 1), label.removeFromTop (14.0f), juce::Justification::centred);
        g.setColour (kInk);
        g.setFont (mono (11.0f, true));
        g.drawFittedText (name, label.toNearestInt(), juce::Justification::centred, 1, 0.6f);
    }
    void set (const juce::MouseEvent& e)
    {
        auto r = getLocalBounds().toFloat();
        r.removeFromBottom (34.0f);
        auto track = r.withSizeKeepingCentre (8.0f, r.getHeight() - 16.0f);
        v = juce::jlimit (0, 127, (int) std::round ((track.getBottom() - e.position.y) / track.getHeight() * 127.0f));
        obe_fader (index, v);
        repaint();
    }
    void mouseDown (const juce::MouseEvent& e) override { dragging = true; set (e); }
    void mouseDrag (const juce::MouseEvent& e) override { set (e); }
    void mouseUp (const juce::MouseEvent&) override { dragging = false; }
};

// ---------------------------------------------------------------------------------------------------- the pads
struct Pad : juce::Component
{
    int index = 0;                               // P1..P16 = 0..15
    juce::Colour led { 0xff000000 };
    bool down = false;
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (3.0f);
        auto c = juce::Colour::fromRGB ((uint8_t) juce::jmin (255, led.getRed() * 3 / 2 + 22), (uint8_t) juce::jmin (255, led.getGreen() * 3 / 2 + 22),
                                        (uint8_t) juce::jmin (255, led.getBlue() * 3 / 2 + 26));
        g.setColour (down ? c.brighter (0.4f) : c);
        g.fillRoundedRectangle (r, 6.0f);
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.setFont (mono (11.0f, true));
        if (const char* lb = obe_pad_label (index))   // 2.1: VOICE: the consonant / the vowel
        {
            g.setFont (mono (20.0f, true));
            g.drawText (juce::String (juce::CharPointer_UTF8 (lb)), r.toNearestInt(), juce::Justification::centred);
        }
        else
            g.drawText ("P" + juce::String (index + 1), r.reduced (6.0f, 4.0f).toNearestInt(), juce::Justification::topLeft);
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        const int vel = juce::jlimit (30, 127, (int) (40.0f + 87.0f * (1.0f - e.position.y / (float) getHeight())));
        obe_pad (index, vel);
        down = true; repaint();
    }
    void mouseUp (const juce::MouseEvent&) override { obe_pad (index, 0); down = false; repaint(); }
};

// ---------------------------------------------------------------------------------------------------- the buttons
struct PanelButton : juce::Component, juce::SettableTooltipClient
{
    int id = 0;
    juce::String label;
    bool lit = false, held = false;
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (2.0f);
        g.setColour (held ? kLine.brighter (0.3f) : kPanel.brighter (0.08f));
        g.fillRoundedRectangle (r, 5.0f);
        g.setColour (kLine);
        g.drawRoundedRectangle (r, 5.0f, 1.0f);
        auto ledr = r.removeFromTop (8.0f).withSizeKeepingCentre (18.0f, 3.0f).translated (0.0f, 3.0f);
        g.setColour (lit ? (id == OBE_REC ? kRec : kLed) : kLine);
        g.fillRoundedRectangle (ledr, 1.5f);
        g.setColour (kInk);
        g.setFont (mono (11.0f, true));
        g.drawFittedText (label, r.toNearestInt(), juce::Justification::centred, 2, 0.6f);
    }
    bool latched = false;                        // 1.9: FX right-clicked (or Ctrl-clicked): held until clicked again
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (id == OBE_FX && (e.mods.isPopupMenu() || latched))
        {   // (the faders are the EQ while FX is held: one hand on a Mac)
            latched = ! latched; held = latched; obe_button (id, latched ? 1 : 0); repaint();
            ignoreUp = true;
            return;
        }
        held = true; obe_button (id, 1); repaint();
    }
    void mouseUp (const juce::MouseEvent&) override
    {
        if (ignoreUp) { ignoreUp = false; return; }
        held = false; obe_button (id, 0); repaint();
    }
    bool ignoreUp = false;
};

// ---------------------------------------------------------------------------------------------------- the wheels
struct Wheel : juce::Component
{
    int which = 0;                               // 0 pitch (springs back), 1 modulation
    float v = 0.0f;
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (4.0f);
        g.setColour (kPanel.brighter (0.1f));
        g.fillRoundedRectangle (r, 8.0f);
        g.setColour (kLine);
        g.drawRoundedRectangle (r, 8.0f, 1.0f);
        const float t = which == 0 ? (v + 1.0f) * 0.5f : v;
        const float y = r.getBottom() - 10.0f - (r.getHeight() - 20.0f) * t;
        g.setColour (kInk);
        g.fillRoundedRectangle (juce::Rectangle<float> (r.getX() + 4.0f, y - 5.0f, r.getWidth() - 8.0f, 10.0f), 3.0f);
        g.setColour (kDim);
        g.setFont (mono (10.0f));
        g.drawText (which == 0 ? "PITCH" : "MOD", getLocalBounds().removeFromTop (16), juce::Justification::centred);
    }
    void set (const juce::MouseEvent& e)
    {
        auto r = getLocalBounds().toFloat().reduced (14.0f);
        float t = juce::jlimit (0.0f, 1.0f, (r.getBottom() - e.position.y) / r.getHeight());
        v = which == 0 ? t * 2.0f - 1.0f : t;
        obe_wheel (which, v);
        repaint();
    }
    void mouseDown (const juce::MouseEvent& e) override { set (e); }
    void mouseDrag (const juce::MouseEvent& e) override { set (e); }
    void mouseUp (const juce::MouseEvent&) override
    {
        if (which == 0) { v = 0.0f; obe_wheel (0, 0.0f); repaint(); }
    }
};

struct TopButton : juce::TextButton
{
    explicit TopButton (const juce::String& t) : juce::TextButton (t)
    {
        setColour (juce::TextButton::buttonColourId, kPanel.brighter (0.1f));
        setColour (juce::TextButton::textColourOffId, kInk);
    }
};

// ==================================================================================================== the modeling screen
// (1.6) ENGINE = MODEL, BANK A / B: the knobs and faders' place shows the model as ours-blanc Modeler does: the
// instrument by its family, a card for what excites it, one for the object that rings, one for its body and output,
// one for its envelope, and a pad to play it on (x: where it is played, y: how hard). Paper, card and ink as in
// Modeler; coral the struck and plucked, teal the blown and bowed.
namespace mdl
{
const juce::Colour paper (0xfff4f1ea), card (0xfffdfcf9), ink (0xff1e1e1c), coral (0xffe0603a), teal (0xff2e7d8c);
inline juce::Colour inkSoft() { return ink.withAlpha (0.55f); }
inline juce::Colour hair() { return ink.withAlpha (0.12f); }
inline juce::Font rfont (float h, bool bold = false)
{
#if JUCE_MAC || JUCE_IOS
    return juce::Font (juce::FontOptions ("SF Pro Rounded", h, bold ? juce::Font::bold : juce::Font::plain));
#else
    return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain));
#endif
}
inline void caps (juce::Graphics& g, const juce::String& s, juce::Rectangle<float> r, juce::Colour c, juce::Justification j = juce::Justification::centredLeft)
{   // Modeler's titles: upper case, 9.5 pt, spaced out
    g.setColour (c);
    g.setFont (rfont (9.5f, true).withExtraKerningFactor (0.12f));
    g.drawText (s.toUpperCase(), r, j, true);
}
enum { MP_INSTR, MP_TONE, MP_DECAY, MP_POS, MP_EXC, MP_BODY, MP_NOISE, MP_DET, MP_INH, MP_VRATE, MP_VDEP, MP_TREM, MP_VSENS, MP_LEVEL };
enum { T_PLUCK, T_PIANO, T_EP, T_MODAL, T_CLAR, T_FLUTE, T_BRASS, T_BOW, T_REED, T_VOX };
inline bool driven (int type) { return type >= T_CLAR; }                 // blown and bowed: it sounds while it is held
inline juce::Colour accent (int type) { return driven (type) ? teal : coral; }
struct Family { const char* name; int n; int ins[4]; };   // (1.7: the accordion, the 16th, among the winds)
constexpr int NFAM = 6;                          // (2.1: the voice, the 17th)
const Family FAM[NFAM] = { { "Strings", 4, { 0, 1, 2, 3 } }, { "Keys", 2, { 4, 5 } }, { "Percussion", 4, { 6, 7, 8, 9 } },
                           { "Wind", 4, { 10, 11, 12, 15 } }, { "Bowed", 2, { 13, 14 } }, { "Voice", 1, { 16 } } };
inline int familyOf (int instr)
{
    for (int f = 0; f < NFAM; ++f)
        for (int i = 0; i < FAM[f].n; ++i) if (FAM[f].ins[i] == instr) return f;
    return 0;
}

struct Knob : juce::Component                     // a model value 0..127, set straight (not as detents)
{
    int mp = 0, v = 0;
    juce::String name, value;
    juce::Colour acc = coral;
    float start = 0.0f; int v0 = 0;
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        const float d = juce::jmin (r.getWidth() - 12.0f, r.getHeight() - 30.0f, 46.0f);
        auto dial = juce::Rectangle<float> (r.getCentreX() - d * 0.5f, r.getY() + 6.0f, d, d);
        r.removeFromTop (d + 10.0f);
        const float a0 = juce::MathConstants<float>::pi * 1.25f, span = juce::MathConstants<float>::pi * 1.5f, t = (float) v / 127.0f;
        const float rad = dial.getWidth() * 0.5f;
        auto c = dial.getCentre();
        juce::Path track, arc;
        track.addCentredArc (c.x, c.y, rad, rad, 0.0f, -a0 + juce::MathConstants<float>::twoPi, -a0 + juce::MathConstants<float>::twoPi + span, true);
        arc.addCentredArc (c.x, c.y, rad, rad, 0.0f, -a0 + juce::MathConstants<float>::twoPi, -a0 + juce::MathConstants<float>::twoPi + span * t, true);
        g.setColour (hair());
        g.strokePath (track, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (acc);
        g.strokePath (arc, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (card);
        g.fillEllipse (dial.reduced (6.0f));
        g.setColour (hair());
        g.drawEllipse (dial.reduced (6.0f), 1.0f);
        const float ang = -a0 + span * t + juce::MathConstants<float>::twoPi;
        g.setColour (ink);
        g.drawLine (c.x + std::sin (ang) * rad * 0.48f, c.y - std::cos (ang) * rad * 0.48f, c.x + std::sin (ang) * rad * 0.74f, c.y - std::cos (ang) * rad * 0.74f, 2.0f);
        g.setColour (ink);
        g.setFont (rfont (11.0f, true));
        g.drawText (value, dial.withSizeKeepingCentre (dial.getWidth(), 14.0f), juce::Justification::centred);
        g.setColour (inkSoft());
        g.setFont (rfont (9.5f, true).withExtraKerningFactor (0.06f));
        g.drawFittedText (name.toUpperCase(), r.toNearestInt(), juce::Justification::centredTop, 2, 0.75f);
    }
    void mouseDown (const juce::MouseEvent& e) override { start = e.position.y - e.position.x * 0.5f; v0 = v; }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        const float d = start - (e.position.y - e.position.x * 0.5f);
        const int nv = juce::jlimit (0, 127, v0 + (int) std::round (d * (e.mods.isShiftDown() ? 0.25f : 0.9f)));
        if (nv != v) { v = nv; obe_model_set (mp, v); repaint(); }
    }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override
    {
        const int nv = juce::jlimit (0, 127, v + (w.deltaY > 0 ? 1 : -1) * juce::jmax (1, (int) std::abs (w.deltaY * 30.0f)));
        if (nv != v) { v = nv; obe_model_set (mp, v); repaint(); }
    }
};

struct Env : juce::Component                      // F1..F4: the envelope (on the wind and bowed: the breath, the bow)
{
    int index = 0, v = 0;
    juce::String name;
    juce::Colour acc = coral;
    bool dragging = false;
    juce::Rectangle<float> track() const { auto r = getLocalBounds().toFloat(); r.removeFromBottom (26.0f); return r.withSizeKeepingCentre (6.0f, r.getHeight() - 10.0f); }
    void paint (juce::Graphics& g) override
    {
        auto t = track();
        g.setColour (hair());
        g.fillRoundedRectangle (t, 3.0f);
        const float y = t.getBottom() - t.getHeight() * (float) v / 127.0f;
        g.setColour (acc);
        g.fillRoundedRectangle (t.withTop (y), 3.0f);
        g.setColour (card);
        g.fillEllipse (t.getCentreX() - 7.0f, y - 7.0f, 14.0f, 14.0f);
        g.setColour (ink);
        g.drawEllipse (t.getCentreX() - 7.0f, y - 7.0f, 14.0f, 14.0f, 1.5f);
        g.setColour (inkSoft());
        g.setFont (rfont (9.0f, true));
        g.drawFittedText (name.substring (0, 1), getLocalBounds().removeFromBottom (24), juce::Justification::centred, 1, 1.0f);
    }
    void set (const juce::MouseEvent& e)
    {
        auto t = track();
        v = juce::jlimit (0, 127, (int) std::round ((t.getBottom() - e.position.y) / t.getHeight() * 127.0f));
        obe_fader (index, v);
        repaint();
    }
    void mouseDown (const juce::MouseEvent& e) override { dragging = true; set (e); }
    void mouseDrag (const juce::MouseEvent& e) override { set (e); }
    void mouseUp (const juce::MouseEvent&) override { dragging = false; }
};

struct Stage : juce::Component                    // the instrument as a drawing; press to play it where it is touched
{
    int type = 0, instr = 0, pos = 64, exc = 64;
    juce::String posName, excName;
    bool held = false;
    juce::Point<float> hit;
    float ring = 0.0f;                            // (the touch's ripple, 1 -> 0)
    juce::Rectangle<float> field() const { return getLocalBounds().toFloat().reduced (10.0f).withTrimmedTop (30.0f).withTrimmedBottom (30.0f); }
    void paint (juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        const auto acc = accent (type);
        g.setColour (card);
        g.fillRoundedRectangle (b.reduced (0.5f), 14.0f);
        g.setColour (hair());
        g.drawRoundedRectangle (b.reduced (0.5f), 14.0f, 1.0f);
        auto head = b.reduced (12.0f, 8.0f);
        caps (g, obe_model_instrument (instr), head.removeFromTop (13.0f), ink);
        g.setColour (inkSoft());
        g.setFont (rfont (10.0f));
        g.drawText (driven (type) ? "hold to play it" : "tap to play it", head.removeFromTop (14.0f), juce::Justification::centredLeft);
        auto f = field();
        // the wire frame
        g.setColour (ink.withAlpha (0.7f));
        const float cy = f.getCentreY(), x0 = f.getX() + 6.0f, x1 = f.getRight() - 6.0f;
        juce::PathStrokeType thin (1.2f);
        switch (type)
        {
            case T_PLUCK: case T_PIANO: case T_BOW:
            {
                const int n = type == T_PIANO ? 3 : instr == 3 ? 4 : 6;     // (BASS: 4 strings)
                for (int i = 0; i < n; ++i)
                {
                    const float y = cy - 18.0f + 36.0f * (float) i / (float) (n - 1);
                    g.drawLine (x0, y, x1, y, i == n / 2 ? 1.6f : 0.8f);
                }
                g.fillRect (x0 - 2.0f, cy - 24.0f, 3.0f, 48.0f);            // the nut, the bridge
                g.fillRect (x1 - 1.0f, cy - 24.0f, 3.0f, 48.0f);
                break;
            }
            case T_EP:
                for (int i = 0; i < 5; ++i)
                {
                    const float y = cy - 20.0f + 10.0f * (float) i, len = (x1 - x0) * (0.85f - 0.09f * (float) i);
                    g.drawLine (x0, y, x0 + len, y, i == 2 ? 2.0f : 1.0f);
                }
                g.drawRoundedRectangle (juce::Rectangle<float> (x1 - 22.0f, cy - 26.0f, 16.0f, 52.0f), 3.0f, 1.0f);   // the pickup
                break;
            case T_MODAL:
            {
                auto bar = juce::Rectangle<float> (x0, cy - 13.0f, x1 - x0, 26.0f);
                g.drawRoundedRectangle (bar, 4.0f, 1.4f);
                for (float k : { 0.224f, 0.776f })                         // the nodes, where a bar rests
                    g.drawLine (bar.getX() + bar.getWidth() * k, bar.getY() - 4.0f, bar.getX() + bar.getWidth() * k, bar.getBottom() + 4.0f, 0.8f);
                for (int i = 0; i < 3; ++i)                                  // its resonator below
                    g.drawLine (bar.getCentreX() - 10.0f + 10.0f * (float) i, bar.getBottom() + 8.0f, bar.getCentreX() - 10.0f + 10.0f * (float) i, f.getBottom(), 0.6f);
                break;
            }
            case T_VOX:                                                       // 2.1: a head in profile, its open mouth
            {
                const auto hd = juce::Rectangle<float> (0, 0, 70.0f, 86.0f).withCentre ({ (x0 + x1) * 0.5f, cy });
                g.drawEllipse (hd, 1.2f);
                g.drawEllipse (juce::Rectangle<float> (26.0f, 12.0f).withCentre ({ hd.getCentreX(), hd.getY() + 64.0f }), 1.2f);
                g.drawEllipse (juce::Rectangle<float> (6.0f, 6.0f).withCentre ({ hd.getCentreX() - 14.0f, hd.getY() + 34.0f }), 1.0f);
                g.drawEllipse (juce::Rectangle<float> (6.0f, 6.0f).withCentre ({ hd.getCentreX() + 14.0f, hd.getY() + 34.0f }), 1.0f);
                g.drawLine (hd.getCentreX(), hd.getBottom(), hd.getCentreX(), hd.getBottom() + 10.0f, 1.0f);
                break;
            }
            case T_REED:                                                      // 1.7: the treble keys, the bellows' folds, the bass buttons
            {
                const float xa = x0 + 36.0f, xb = x1 - 34.0f;
                g.drawRoundedRectangle (juce::Rectangle<float> (x0, cy - 34.0f, 30.0f, 68.0f), 3.0f, 1.2f);
                for (int i = 0; i < 8; ++i) g.drawLine (x0 + 4.0f, cy - 28.0f + 8.0f * (float) i, x0 + 22.0f, cy - 28.0f + 8.0f * (float) i, 0.8f);
                for (int i = 0; i < 8; ++i)
                {
                    const float u = xa + (xb - xa) * (float) i / 8.0f, v = xa + (xb - xa) * (float) (i + 1) / 8.0f;
                    const float ya = (i & 1) ? 24.0f : 30.0f, yb = (i & 1) ? 30.0f : 24.0f;
                    g.drawLine (u, cy - ya, v, cy - yb, 1.0f); g.drawLine (u, cy + ya, v, cy + yb, 1.0f);
                    g.drawLine (u, cy - ya, u, cy + ya, (i & 1) ? 0.5f : 0.9f);
                }
                g.drawRoundedRectangle (juce::Rectangle<float> (xb + 4.0f, cy - 30.0f, 28.0f, 60.0f), 3.0f, 1.2f);
                for (int i = 0; i < 9; ++i) g.drawEllipse (xb + 9.0f + (float) (i % 3) * 8.0f - 2.0f, cy - 20.0f + (float) (i / 3) * 14.0f - 2.0f, 4.0f, 4.0f, 0.8f);
                break;
            }
            default:                                                          // a bore: the mouthpiece left, the holes, a bell for BRASS
            {
                juce::Path p;
                const float r0 = 9.0f, rb = type == T_BRASS ? 26.0f : 9.0f;
                p.startNewSubPath (x0 + 14.0f, cy - r0); p.lineTo (x1 - 34.0f, cy - r0); p.quadraticTo (x1 - 8.0f, cy - r0, x1, cy - rb);
                p.startNewSubPath (x0 + 14.0f, cy + r0); p.lineTo (x1 - 34.0f, cy + r0); p.quadraticTo (x1 - 8.0f, cy + r0, x1, cy + rb);
                g.strokePath (p, thin);
                g.drawRoundedRectangle (juce::Rectangle<float> (x0, cy - 6.0f, 14.0f, 12.0f), 3.0f, 1.2f);
                if (type != T_BRASS)
                    for (int i = 0; i < 6; ++i)
                        g.drawEllipse (x0 + 40.0f + (x1 - x0 - 90.0f) * (float) i / 5.0f - 3.0f, cy - 3.0f, 6.0f, 6.0f, 0.9f);
            }
        }
        // where it is played (x), how hard (y)
        const float px = f.getX() + f.getWidth() * (float) pos / 127.0f, py = f.getBottom() - f.getHeight() * (float) exc / 127.0f;
        g.setColour (acc.withAlpha (0.5f));
        const float dash[] = { 3.0f, 3.0f };
        g.drawDashedLine ({ px, f.getY(), px, f.getBottom() }, dash, 2, 1.0f);
        g.drawDashedLine ({ f.getX(), py, f.getRight(), py }, dash, 2, 1.0f);
        g.setColour (acc);
        g.fillEllipse (px - 6.0f, py - 6.0f, 12.0f, 12.0f);
        if (ring > 0.0f)
        {
            const float rr = 8.0f + (1.0f - ring) * 26.0f;
            g.setColour (acc.withAlpha (ring * 0.8f));
            g.drawEllipse (hit.x - rr, hit.y - rr, rr * 2.0f, rr * 2.0f, 1.5f);
        }
        auto foot = b.reduced (12.0f, 8.0f).removeFromBottom (24.0f);
        g.setColour (inkSoft());
        g.setFont (rfont (9.5f, true));
        g.drawText ("X   " + posName.toUpperCase(), foot.removeFromTop (12.0f), juce::Justification::centredLeft);
        g.drawText ("Y   " + excName.toUpperCase(), foot, juce::Justification::centredLeft);
    }
    void touch (juce::Point<float> p)
    {
        auto f = field();
        pos = juce::jlimit (0, 127, (int) std::round ((p.x - f.getX()) / f.getWidth() * 127.0f));
        exc = juce::jlimit (0, 127, (int) std::round ((f.getBottom() - p.y) / f.getHeight() * 127.0f));
        obe_model_set (MP_POS, pos);
        obe_model_set (MP_EXC, exc);
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        touch (e.position);
        hit = e.position; ring = 1.0f;
        held = true;
        obe_key (12, juce::jlimit (20, 127, 30 + exc * 97 / 127));   // (C4 at OCT 0: OCT - / + move it)
        repaint();
    }
    void mouseDrag (const juce::MouseEvent& e) override { if (driven (type)) { touch (e.position); repaint(); } }
    void mouseUp (const juce::MouseEvent&) override { if (held) obe_key (12, 0); held = false; }
};
} // namespace mdl

} // namespace

class ModelPanel : public juce::Component
{
public:
    ModelPanel()
    {
        addAndMakeVisible (stage);
        static const int A[6] = { mdl::MP_EXC, mdl::MP_POS, mdl::MP_NOISE, mdl::MP_VSENS, mdl::MP_VRATE, mdl::MP_VDEP };
        static const int B[4] = { mdl::MP_DECAY, mdl::MP_TONE, mdl::MP_INH, mdl::MP_DET };
        static const int C[3] = { mdl::MP_BODY, mdl::MP_TREM, mdl::MP_LEVEL };
        int k = 0;
        for (int i : A) knobs[k++].mp = i;
        for (int i : B) knobs[k++].mp = i;
        for (int i : C) knobs[k++].mp = i;
        for (auto& kn : knobs) addAndMakeVisible (kn);
        for (int i = 0; i < 4; ++i) { env[i].index = i; addAndMakeVisible (env[i]); }
    }
    void paint (juce::Graphics& g) override
    {
        using namespace mdl;
        g.setColour (paper);
        g.fillRoundedRectangle (getLocalBounds().toFloat(), 14.0f);
        // the families, then the family's instruments
        for (int f = 0; f < NFAM; ++f)
        {
            auto r = famRect (f);
            const bool on = f == familyOf (instr);
            const auto c = f >= 3 ? teal : coral;
            g.setColour (on ? c : card);
            g.fillRoundedRectangle (r, 8.0f);
            g.setColour (on ? c : hair());
            g.drawRoundedRectangle (r.reduced (0.5f), 8.0f, 1.0f);
            caps (g, FAM[f].name, r, on ? card : ink, juce::Justification::centred);
        }
        g.setColour (hair());
        g.drawLine (famRect (2).getRight() + 6.0f, 12.0f, famRect (2).getRight() + 6.0f, 32.0f, 1.0f);   // PLUCKED & STRUCK | BLOWN & BOWED
        const auto& fam = FAM[familyOf (instr)];
        for (int i = 0; i < fam.n; ++i)
        {
            auto r = instRect (i, fam.n);
            const bool on = fam.ins[i] == instr;
            g.setColour (on ? ink : juce::Colours::transparentBlack);
            g.fillRoundedRectangle (r, 8.0f);
            g.setColour (on ? ink : hair());
            g.drawRoundedRectangle (r.reduced (0.5f), 8.0f, 1.0f);
            g.setColour (on ? card : ink);
            g.setFont (rfont (11.0f, true));
            g.drawFittedText (obe_model_instrument (fam.ins[i]), r.toNearestInt(), juce::Justification::centred, 1, 0.7f);
        }
        // the cards
        static const char* const EX[10][2] = {
            { "Pluck", "what sets the string going" }, { "Hammer", "what strikes the strings" }, { "Hammer", "what strikes the tine" },
            { "Strike", "what hits the object" }, { "Breath", "what blows the reed" }, { "Breath", "what blows across the jet" },
            { "Breath", "the lips in the mouthpiece" }, { "Bow", "what drives the string" }, { "Bellows", "what presses the air" },
            { "Singer", "the voice: the pads pick the syllable" } };
        static const char* const RS[10][2] = {
            { "String", "the string itself" }, { "Strings", "the strings themselves" }, { "Tine", "the tine and its pickup" },
            { "Resonator", "the object itself" }, { "Bore", "the tube and its reed" }, { "Bore", "the tube and its jet" },
            { "Bore", "the tube and its bell" }, { "String", "the string itself" }, { "Reeds", "the free reeds and their chamber" },
            { "Mouth", "the vowels' shape, the consonants" } };
        const int t = juce::jlimit (0, 9, type);
        cardAt (g, cards[0], EX[t][0], EX[t][1]);
        cardAt (g, cards[1], RS[t][0], RS[t][1]);
        cardAt (g, cards[2], "Body & Output", "what you hear of it");
        cardAt (g, cards[3], "Envelope", driven (type) ? "the breath, the bow" : "over time");
    }
    void resized() override
    {
        const int top = 44, h = getHeight() - top - 8;
        stage.setBounds (8, top, 160, h);
        const int cw = 58;
        int x = 176;
        const int widths[4] = { 3 * cw + 12, 2 * cw + 12, 2 * cw + 12, 0 };
        for (int c = 0; c < 4; ++c)
        {
            const int w = c < 3 ? widths[c] : getWidth() - 8 - x;
            cards[c] = { (float) x, (float) top, (float) w, (float) h };
            x += w + 8;
        }
        auto place = [&] (int card, int first, int n, int cols)
        {
            const auto r = cards[card].toNearestInt().reduced (6, 0).withTrimmedTop (36).withTrimmedBottom (4);
            const int rows = (n + cols - 1) / cols, rh = r.getHeight() / rows;
            for (int i = 0; i < n; ++i)
                knobs[first + i].setBounds (r.getX() + (i % cols) * cw, r.getY() + (i / cols) * rh, cw, rh);
        };
        place (0, 0, 6, 3);
        place (1, 6, 4, 2);
        place (2, 10, 3, 2);
        const auto er = cards[3].toNearestInt().reduced (6, 0).withTrimmedTop (36).withTrimmedBottom (4);
        for (int i = 0; i < 4; ++i) env[i].setBounds (er.getX() + i * er.getWidth() / 4, er.getY(), er.getWidth() / 4, er.getHeight());
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        for (int f = 0; f < mdl::NFAM; ++f)
            if (famRect (f).contains (e.position))
            {
                if (f != mdl::familyOf (instr)) obe_model_set (mdl::MP_INSTR, mdl::FAM[f].ins[0]);
                refresh (true);
                return;
            }
        const auto& fam = mdl::FAM[mdl::familyOf (instr)];
        for (int i = 0; i < fam.n; ++i)
            if (instRect (i, fam.n).contains (e.position)) { obe_model_set (mdl::MP_INSTR, fam.ins[i]); refresh (true); return; }
    }
    void refresh (bool force = false)
    {
        const int in = obe_model_get (mdl::MP_INSTR), ty = obe_model_type();
        const bool changed = force || in != instr || ty != type;
        instr = in; type = ty;
        const auto acc = mdl::accent (type);
        for (auto& k : knobs)
        {
            char n[16], v[16];
            obe_model_label (k.mp, n, v);
            const int val = obe_model_get (k.mp);
            if (changed || k.v != val || k.name != n)
            {
                k.v = val; k.name = n; k.value = v; k.acc = acc;
                k.repaint();
            }
        }
        for (int i = 0; i < 4; ++i)
        {
            char n[16], v[16];
            int val, mx;
            obe_knob (8 + i, n, v, &val, &mx);
            if (changed || (! env[i].dragging && (env[i].v != val || env[i].name != n))) { env[i].v = val; env[i].name = n; env[i].acc = acc; env[i].repaint(); }
        }
        char pn[16], pv[16], en[16], ev[16];
        obe_model_label (mdl::MP_POS, pn, pv);
        obe_model_label (mdl::MP_EXC, en, ev);
        const int p = obe_model_get (mdl::MP_POS), x = obe_model_get (mdl::MP_EXC);
        if (stage.ring > 0.0f) { stage.ring = juce::jmax (0.0f, stage.ring - 0.06f); stage.repaint(); }
        if (changed || p != stage.pos || x != stage.exc || stage.posName != pn)
        {
            stage.type = type; stage.instr = instr; stage.pos = p; stage.exc = x; stage.posName = pn; stage.excName = en;
            stage.repaint();
        }
        if (changed) repaint();
    }

private:
    mdl::Stage stage;
    mdl::Knob knobs[13];
    mdl::Env env[4];
    juce::Rectangle<float> cards[4];
    int instr = -1, type = -1;
    juce::Rectangle<float> famRect (int f) const
    {
        static const int w[mdl::NFAM] = { 76, 60, 98, 60, 70, 62 };
        float x = 8.0f;
        for (int i = 0; i < f; ++i) x += (float) w[i] + 6.0f + (i == 2 ? 12.0f : 0.0f);
        return { x, 8.0f, (float) w[f], 28.0f };
    }
    juce::Rectangle<float> instRect (int i, int n) const
    {
        const float x0 = famRect (mdl::NFAM - 1).getRight() + 22.0f, w = ((float) getWidth() - 8.0f - x0 - 6.0f * 3.0f) / 4.0f;
        (void) n;
        return { x0 + (float) i * (w + 6.0f), 8.0f, w, 28.0f };
    }
    static void cardAt (juce::Graphics& g, juce::Rectangle<float> r, const char* title, const char* what)
    {
        using namespace mdl;
        g.setColour (card);
        g.fillRoundedRectangle (r, 14.0f);
        g.setColour (hair());
        g.drawRoundedRectangle (r.reduced (0.5f), 14.0f, 1.0f);
        auto t = r.reduced (12.0f, 8.0f);
        caps (g, title, t.removeFromTop (13.0f), ink);
        g.setColour (inkSoft());
        g.setFont (rfont (10.0f));
        g.drawFittedText (what, t.removeFromTop (14.0f).toNearestInt(), juce::Justification::centredLeft, 1, 0.8f);
    }
};

// ==================================================================================================== the panel

// 1.7: the GLOBE screen's sheet (iPhone / iPad: a sheet over the panel, in its own coordinates; the PopupMenu, a
// window of its own on iOS, could leave the touches stuck after the first pick)
struct GlobeSheet : juce::Component
{
    std::function<void()> onClose;
    juce::Rectangle<int> box;
    static constexpr int NT = 11;
    juce::Rectangle<int> tile (int i) const
    {
        const int cols = 4, tw = (box.getWidth() - 40 - (cols - 1) * 12) / cols, th = 78;
        return { box.getX() + 20 + (i % cols) * (tw + 12), box.getY() + 64 + (i / cols) * (th + 12), tw, th };
    }
    juce::Rectangle<int> playBtn() const { return { box.getX() + 20, box.getBottom() - 64, 220, 46 }; }
    juce::Rectangle<int> screenBtn() const { return { box.getX() + 252, box.getBottom() - 64, 260, 46 }; }
    juce::Rectangle<int> closeBtn() const { return { box.getRight() - 140, box.getBottom() - 64, 120, 46 }; }
    void paint (juce::Graphics& g) override
    {
        static const char* const NAMES[NT] = { "Metronome", "Slime Mold", "Pendulum", "L-System", "Ripple Tank", "Boids", "Marble",
                                               "Breath & Heart", "Sand", "Planetarium", "Life" };
        static const char* const WHAT[NT] = { "polygons, tuplets", "food, tubes, pulses", "chaos, a cradle", "a plant, the sun",
                                              "drops, walls, buoys", "a flock, chord tones", "hills, contours", "your breath, a heart",
                                              "grains, avalanches", "orbits, aspects", "cells, inherited pitch" };
        static const juce::uint32 COL[NT] = { 0xffb48cff, 0xfff0c83c, 0xff78c8ff, 0xff6ed26e, 0xff50aaff, 0xfff0965a,
                                              0xffc8a0ff, 0xfffa6e8c, 0xffe6be78, 0xffffdc78, 0xff78f0c8 };
        g.fillAll (juce::Colours::black.withAlpha (0.55f));
        g.setColour (kPanel);
        g.fillRoundedRectangle (box.toFloat(), 16.0f);
        g.setColour (kLine);
        g.drawRoundedRectangle (box.toFloat().reduced (0.5f), 16.0f, 1.0f);
        g.setColour (kInk);
        g.setFont (mono (18.0f, true));
        g.drawText ("GLOBE SCREEN", box.getX() + 20, box.getY() + 16, 400, 30, juce::Justification::centredLeft);
        g.setColour (kDim);
        g.setFont (mono (12.0f));
        g.drawText ("the metronome or a sequencer (on the keyboard: GLOBE held + K1)", box.getX() + 220, box.getY() + 16,
                    box.getWidth() - 240, 30, juce::Justification::centredRight);
        const int cur = obe_gapp(), run = obe_gapp_running();
        for (int i = 0; i < NT; ++i)
        {
            auto r = tile (i).toFloat();
            const auto c = juce::Colour (COL[i]);
            g.setColour (i == cur ? c.withAlpha (0.28f) : kBg);
            g.fillRoundedRectangle (r, 12.0f);
            g.setColour (i == cur ? c : kLine);
            g.drawRoundedRectangle (r.reduced (0.5f), 12.0f, i == cur ? 2.0f : 1.0f);
            g.setColour (c);
            g.setFont (mono (12.0f, true));
            g.drawText (i == 0 ? juce::String ("METRO") : "SEQ " + juce::String (i), r.reduced (14, 10).removeFromTop (16), juce::Justification::centredLeft);
            g.setColour (kInk);
            g.setFont (mono (17.0f, true));
            g.drawFittedText (NAMES[i], r.reduced (14, 0).withTrimmedTop (28).withHeight (24).toNearestInt(), juce::Justification::centredLeft, 1, 0.7f);
            g.setColour (kDim);
            g.setFont (mono (11.0f));
            g.drawFittedText (WHAT[i], r.reduced (14, 0).withTrimmedTop (52).withHeight (18).toNearestInt(), juce::Justification::centredLeft, 1, 0.7f);
        }
        auto button = [&] (juce::Rectangle<int> r, const juce::String& t, bool on)
        {
            g.setColour (on ? kAcc : kPanel.brighter (0.12f));
            g.fillRoundedRectangle (r.toFloat(), 10.0f);
            g.setColour (kInk);
            g.setFont (mono (15.0f, true));
            g.drawText (t, r, juce::Justification::centred);
        };
        button (playBtn(), run ? "STOP" : "PLAY", run != 0);
        button (screenBtn(), obe_globe_shown() ? "SHOW THE SYNTH" : "SHOW THE GLOBE SCREEN", false);
        button (closeBtn(), "CLOSE", false);
    }
    void mouseUp (const juce::MouseEvent& e) override
    {
        const auto p = e.getPosition();
        if (! box.contains (p) || closeBtn().contains (p)) { if (onClose) onClose(); return; }
        for (int i = 0; i < NT; ++i)
            if (tile (i).contains (p)) { obe_set_gapp (i); if (onClose) onClose(); return; }
        if (playBtn().contains (p)) { obe_gapp_play (! obe_gapp_running()); repaint(); }
        else if (screenBtn().contains (p)) { obe_show_globe (! obe_globe_shown()); repaint(); }
    }
};

class OBPanel : public juce::Component, private juce::MidiKeyboardState::Listener
{
public:
    explicit OBPanel (OBEditor& ed) : editor (ed), keys (ed.proc.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
    {
        addAndMakeVisible (screen);
        for (int i = 0; i < 8; ++i) { knobs[i].index = i; addAndMakeVisible (knobs[i]); }
        for (int i = 0; i < 4; ++i) { faders[i].index = i; addAndMakeVisible (faders[i]); }
        for (int i = 0; i < 16; ++i) { pads[i].index = i; addAndMakeVisible (pads[i]); }
        static const std::pair<int, const char*> B[] = {
            { OBE_OCT_DOWN, "OCT -" }, { OBE_OCT_UP, "OCT +" }, { OBE_KNOB_BANK, "KNOB\nBANK" }, { OBE_LEFT, "<" }, { OBE_RIGHT, ">" },
            { OBE_FADER_BANK, "FADER\nBANK" }, { OBE_GLOBE, "GLOBE" }, { OBE_PATCH, "PATCH" }, { OBE_FX, "FX" }, { OBE_SAVE, "BT\nSAVE" },
            { OBE_SEQ, "SEQ" }, { OBE_PLAY, "PLAY" }, { OBE_REC, "SEQ\nREC" } };
        for (auto& b : B)
        {
            auto* p = buttons.add (new PanelButton());
            p->id = b.first; p->label = b.second;
            if (b.first == OBE_FX)
                p->setTooltip ("FX: the sound's effects on / off. Held, the faders are its EQ (LOW MID HIGH MID FREQ); "
                               "right-click to hold it");
            addAndMakeVisible (p);
        }
        wheels[0].which = 0; wheels[1].which = 1;
        drawer.addAndMakeVisible (wheels[0]); drawer.addAndMakeVisible (wheels[1]);
        keys.setAvailableRange (48, 84);         // the 37 keys: C3..C6 (OCT - / + move them, as on the keyboard)
        keys.setOctaveForMiddleC (4);
        keys.setScrollButtonsVisible (false);
        keys.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, kAcc.withAlpha (0.7f));
        keys.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, kAcc.withAlpha (0.15f));
        keys.setVelocity (0.8f, true);
        drawer.addAndMakeVisible (keys);
        addChildComponent (drawer);              // (hidden at first: KEYS slides it in)
        ed.proc.keyboardState.addListener (this);
        addAndMakeVisible (bPresets); addAndMakeVisible (bSamples); addAndMakeVisible (bKeys); addAndMakeVisible (bSeq);
        // 1.7.1: SOUND | SEQ, two tabs always in reach (the synth's screen or the GLOBE screen, one tap); beside them
        // which sequencer (a tap: the list) and its play / stop
        for (auto* t : { &tSound, &tSeq, &tDrone })
        {
            addAndMakeVisible (*t);
            t->setColour (juce::TextButton::buttonOnColourId, kAcc);
            t->setColour (juce::TextButton::textColourOnId, kBg);
        }
        tSound.setConnectedEdges (juce::Button::ConnectedOnRight);
        tSeq.setConnectedEdges (juce::Button::ConnectedOnLeft | juce::Button::ConnectedOnRight);
        tDrone.setConnectedEdges (juce::Button::ConnectedOnLeft);
        tDrone.setTooltip ("The drone: a held sound of its own, apart from the keys, the loop and the sequencers; its knobs, its effects' sends (Mac: Cmd+D on / off, Shift+Cmd+D this page)");
        tDrone.onClick = [this] { obe_show_drone (1); refresh(); };
        tSound.setTooltip ("The synth: its sound, its knobs (Mac: Tab or Cmd+G)");
        tSeq.setTooltip ("The GLOBE screen: the metronome or a sequencer (again: the list)");
        tSound.onClick = [this] { obe_show_drone (0); obe_show_globe (0); refresh(); };
        tSeq.onClick = [this] { if (obe_globe_shown() && ! obe_drone_shown()) chooseSeq(); else { obe_show_drone (0); obe_show_globe (1); } refresh(); };
        bSeq.setTooltip ("Which: the metronome or one of the ten sequencers (on the keyboard: GLOBE held + K1)");
        bSeq.onClick = [this] { chooseSeq(); };
        addAndMakeVisible (bPlay);
        bPlay.setColour (juce::TextButton::buttonOnColourId, kAcc);
        bPlay.setColour (juce::TextButton::textColourOnId, kBg);
        bPlay.setTooltip ("Play / stop it, on either screen (Space)");
        bPlay.onClick = [this]
        {
            if (obe_drone_shown()) obe_drone_set (! obe_drone_on());   // (on the DRONE tab: the drone)
            else obe_gapp_play (! obe_gapp_running());
            refresh();
        };
        addChildComponent (sheet);
        sheet.onClose = [this] { juce::MessageManager::callAsync ([sp = juce::Component::SafePointer<OBPanel> (this)] { if (sp != nullptr) sp->showSheet (false); }); };
        bKeys.setClickingTogglesState (true);
        bKeys.setColour (juce::TextButton::buttonOnColourId, kAcc);
        bKeys.onClick = [this] { showKeys (bKeys.getToggleState()); };
        bPresets.onClick = [this] { editor.showPresets (true); };
        bSamples.onClick = [this] { editor.showSamples (true); };
        addChildComponent (model);
        addAndMakeVisible (bModel);
        bModel.setClickingTogglesState (true);
        bModel.setToggleState (true, juce::dontSendNotification);
        bModel.setColour (juce::TextButton::buttonOnColourId, mdl::teal);
        bModel.setTooltip ("ENGINE = MODEL: the model's own screen, or the K1..K8 and faders as on the keyboard");
        bModel.onClick = [this] { refresh(); };
        addAndMakeVisible (title);
        title.setFont (mono (18.0f, true));
        title.setColour (juce::Label::textColourId, kInk);
        title.setText ("OURS-BLANC 37", juce::dontSendNotification);
        addAndMakeVisible (status);
        status.setFont (mono (13.0f));
        status.setColour (juce::Label::textColourId, kDim);
        status.setJustificationType (juce::Justification::centredRight);
    }
    ~OBPanel() override { editor.proc.keyboardState.removeListener (this); }
    void chooseSeq()
    {
#if JUCE_IOS || OB_SHEET_TEST
        showSheet (true);                        // (iOS: a sheet in the panel, not a menu window)
#else
        globeMenu().showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&bSeq), [] (int id) { globeMenuPicked (id); });
#endif
    }
    void showSheet (bool on)
    {
        sheet.setBounds (getLocalBounds());
        sheet.box = getLocalBounds().reduced (60, 40);
        sheet.setVisible (on);
        if (on) sheet.toFront (false);
        sheet.repaint();
    }

    void handleNoteOn (juce::MidiKeyboardState*, int, int note, float vel) override { obe_key (note - 48, juce::jlimit (1, 127, (int) (vel * 127.0f))); }
    void handleNoteOff (juce::MidiKeyboardState*, int, int note, float) override { obe_key (note - 48, 0); }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (kBg);
        g.setColour (kPanel);
        g.fillRoundedRectangle (juce::Rectangle<float> (8, 44, W - 16, H - 52), 12.0f);
    }
    void resized() override
    {
        title.setBounds (18, 6, 156, 32);
        tSound.setBounds (176, 6, 78, 34);
        tSeq.setBounds (254, 6, 66, 34);
        tDrone.setBounds (320, 6, 78, 34);
        bSeq.setBounds (406, 8, 124, 30);
        bPlay.setBounds (534, 8, 40, 30);
        bSamples.setBounds (W - 112, 8, 100, 30);
        bPresets.setBounds (W - 216, 8, 100, 30);
        bKeys.setBounds (W - 320, 8, 100, 30);
        bModel.setBounds (W - 424, 8, 100, 30);
        status.setBounds (578, 8, W - 424 - 578 - 6, 30);
        model.setBounds (408, 50, W - 16 - 408 - 6, 282);
        screen.setBounds (24, 58, 372, 372);
        for (int i = 0; i < 8; ++i)
            knobs[i].setBounds (416 + (i % 4) * 104, 56 + (i / 4) * 138, 100, 136);
        for (int i = 0; i < 4; ++i)
            faders[i].setBounds (842 + i * 80, 56, 76, 276);
        for (int i = 0; i < 16; ++i)             // bottom row P1..P8, top row P9..P16 (as on the keyboard)
            pads[i].setBounds (416 + (i % 8) * 72, i < 8 ? 404 : 336, 70, 66);
        for (int i = 0; i < buttons.size(); ++i)
        {
            if (i < 7)                           // under the display: OCT - + / KNOB BANK < > / FADER BANK / GLOBE
                buttons[i]->setBounds (24 + i * 53, 436, 50, 46);
            else                                 // beside the pads: PATCH FX BT / SEQ PLAY REC
                buttons[i]->setBounds (1000 + ((i - 7) % 3) * 54, 336 + ((i - 7) / 3) * 68, 52, 66);
        }
        drawer.setBounds (drawerArea (drawer.isVisible()));
        wheels[0].setBounds (12, 12, 48, KH - 24);
        wheels[1].setBounds (64, 12, 48, KH - 24);
        keys.setBounds (120, 12, W - 16 - 132, KH - 24);
        keys.setKeyWidth ((float) (W - 16 - 132) / 22.0f);   // 22 white keys
    }
    juce::Rectangle<int> drawerArea (bool shown) const { return { 8, shown ? H - 8 - KH : H, W - 16, KH }; }
    void showKeys (bool on)
    {   // the 37 keys and the wheels slide up over the pads, and back down
        auto& anim = juce::Desktop::getInstance().getAnimator();
        if (on)
        {
            drawer.setBounds (drawerArea (false));
            drawer.setVisible (true);
            drawer.toFront (false);
            anim.animateComponent (&drawer, drawerArea (true), 1.0f, 180, false, 1.0, 0.0);
        }
        else
        {
            anim.animateComponent (&drawer, drawerArea (false), 1.0f, 160, false, 1.0, 0.0);
            juce::Timer::callAfterDelay (200, [sp = juce::Component::SafePointer<juce::Component> (&drawer), this]
            {
                if (sp != nullptr && ! bKeys.getToggleState()) sp->setVisible (false);
            });
        }
        if (bKeys.getToggleState() != on) bKeys.setToggleState (on, juce::dontSendNotification);
    }

    void refresh()
    {
        screen.update();
        {                                        // 1.7: the SEQ button: what the GLOBE screen holds, lit while it plays
            const int a = obe_gapp();
            const juce::String t = juce::String (juce::CharPointer_UTF8 ("\xe2\x96\xbe ")) + (a == 0 ? juce::String ("METRO") : juce::String (obe_gapp_name (a)));
            if (bSeq.getButtonText() != t) bSeq.setButtonText (t);
            const bool dsh = obe_drone_shown() != 0, don = obe_drone_on() != 0;
            const bool run = dsh ? don : obe_gapp_running() != 0, g = obe_globe_shown() != 0 && ! dsh;
            const juce::String pt = run ? juce::String (juce::CharPointer_UTF8 ("\xe2\x96\xa0")) : juce::String (juce::CharPointer_UTF8 ("\xe2\x96\xb6"));
            if (bPlay.getButtonText() != pt) bPlay.setButtonText (pt);
            bPlay.setToggleState (run, juce::dontSendNotification);
            tSound.setToggleState (! g && ! dsh, juce::dontSendNotification);
            tSeq.setToggleState (g, juce::dontSendNotification);
            tDrone.setToggleState (dsh, juce::dontSendNotification);
            tDrone.setColour (juce::TextButton::textColourOffId, don ? juce::Colour (0xff78c8be) : kInk);   // (on, elsewhere: teal)
            const juce::String dt = don ? juce::String (juce::CharPointer_UTF8 ("DRONE \xe2\x97\x8f")) : juce::String ("DRONE");
            if (tDrone.getButtonText() != dt) tDrone.setButtonText (dt);
            bSeq.setVisible (! dsh);
            bPlay.setBounds (dsh ? 406 : 534, 8, 40, 30);   // (on the DRONE tab: where the list was)
            // BREATH & HEART: the microphone is the breath (the stand-alone apps)
            if (a == 7 && obe_gapp_running() && editor.proc.canRecord())
                obe_breath (juce::jlimit (0, 127, juce::roundToInt (std::sqrt (editor.proc.inputLevel()) * 300.0f)));
        }
        const bool mv = obe_model_view() != 0 && ! obe_drone_shown();
        bModel.setVisible (obe_engine() == 1 && ! obe_globe_shown() && ! obe_drone_shown());
        const bool showModel = mv && bModel.getToggleState();
        if (showModel != model.isVisible())
        {
            model.setVisible (showModel);
            for (auto& k : knobs) k.setVisible (! showModel);
            for (auto& f : faders) f.setVisible (! showModel);
            if (showModel) model.refresh (true);
        }
        if (showModel) model.refresh();
        uint32_t leds = 0, rgb[16];
        obe_lights (&leds, rgb);
        for (int i = 0; i < 16; ++i)
        {
            auto c = juce::Colour ((juce::uint32) (0xff000000u | rgb[i]));
            if (c != pads[i].led) { pads[i].led = c; pads[i].repaint(); }
        }
        for (auto* b : buttons)
        {
            const bool l = (leds >> b->id) & 1u;
            if (l != b->lit) { b->lit = l; b->repaint(); }
        }
        for (int i = 0; i < 8; ++i)
        {
            char n[16], v[16];
            int val, mx;
            obe_knob (i, n, v, &val, &mx);
            if (knobs[i].name != n || knobs[i].value != v || knobs[i].v != val)
            {
                knobs[i].name = n; knobs[i].value = v; knobs[i].v = val; knobs[i].max = mx;
                knobs[i].repaint();
            }
        }
        for (int i = 0; i < 4; ++i)
        {
            char n[16], v[16];
            int val, mx;
            obe_knob (8 + i, n, v, &val, &mx);
            if (! faders[i].dragging && (faders[i].v != val || faders[i].name != n))
            {
                faders[i].v = val; faders[i].name = n;
                faders[i].repaint();
            }
        }
        const int cur = obe_preset_current();
        juce::String s = juce::String (obe_page());
        s << "   " << (cur >= 0 ? "P" + juce::String (cur + 1) + " " + obe_preset_name (cur) : juce::String ("EDITED"))
          << "   OCT " << (obe_octave() > 0 ? "+" : "") << obe_octave();
        if (! editor.proc.isOwner()) s = "Another OURS-BLANC 37 is open: one at a time";
        status.setText (s, juce::dontSendNotification);
    }

private:
    OBEditor& editor;
    Screen screen;
    Knob knobs[8];
    Fader faders[4];
    Pad pads[16];
    juce::OwnedArray<PanelButton> buttons;
    struct Drawer : juce::Component
    {
        void paint (juce::Graphics& g) override
        {
            auto r = getLocalBounds().toFloat();
            g.setColour (juce::Colours::black.withAlpha (0.45f));
            g.fillRoundedRectangle (r.translated (0.0f, -4.0f), 12.0f);
            g.setColour (kPanel.brighter (0.06f));
            g.fillRoundedRectangle (r, 12.0f);
            g.setColour (kLine);
            g.drawRoundedRectangle (r.reduced (0.5f), 12.0f, 1.0f);
        }
    } drawer;
    Wheel wheels[2];
    juce::MidiKeyboardComponent keys;
    TopButton bPresets { "PRESETS" }, bSamples { "SAMPLES" }, bKeys { "KEYS" }, bModel { "MODEL VIEW" }, bSeq { "METRO" }, bPlay { "" },
              tSound { "SOUND" }, tSeq { "SEQ" }, tDrone { "DRONE" };
    ModelPanel model;
    GlobeSheet sheet;
    juce::Label title, status;
};

// ==================================================================================================== presets
class PresetPanel : public juce::Component, private juce::ListBoxModel, private juce::Timer
{
public:
    explicit PresetPanel (OBEditor& ed) : editor (ed)
    {
        addAndMakeVisible (list);
        list.setModel (this);
        list.setColour (juce::ListBox::backgroundColourId, kBg);
        list.setRowHeight (34);
        for (auto* b : { &bSave, &bLoad, &bToPad, &bDelete, &bImport, &bExport, &bFolder, &bClose, &bConnect, &bGet, &bGetAll, &bSend, &bSendAll })
            addAndMakeVisible (*b);
        addAndMakeVisible (where); addAndMakeVisible (link); addAndMakeVisible (slot);
        for (auto* l : { &where, &link }) { l->setColour (juce::Label::textColourId, kDim); l->setFont (mono (13.0f)); }
        slot.addItem ("The sound playing", 128);
        for (int i = 0; i < 16; ++i) slot.addItem ("Pad P" + juce::String (i + 1), i + 1);
        slot.setSelectedId (128, juce::dontSendNotification);
#if ! JUCE_MAC
        bFolder.setVisible (false);
#endif
        bClose.onClick = [this] { editor.showPresets (false); };
        bSave.onClick = [this] { saveCurrent(); };
        bLoad.onClick = [this] { if (auto f = selected(); f.existsAsFile()) loadInto (f, -1); };
        bToPad.onClick = [this] { if (auto f = selected(); f.existsAsFile()) pickPad ("Load into which pad?", [this, f] (int p) { loadInto (f, p); }); };
        bDelete.onClick = [this] { deleteSelected(); };
        bImport.onClick = [this] { importFiles(); };
        bExport.onClick = [this] { exportSelected(); };
        bFolder.onClick = [this] { chooseFolder(); };
        bConnect.onClick = [this] { connect(); };
        bGet.onClick = [this] { getFromKeyboard (false); };
        bGetAll.onClick = [this] { getFromKeyboard (true); };
        bSend.onClick = [this] { sendToKeyboard(); };
        bSendAll.onClick = [this] { sendAll(); };
        refreshList();
        startTimer (3000);                       // (iCloud: files from the other devices)
        setLinkText ("SMK-37: not connected");
    }
    ~PresetPanel() override { stopTimer(); job.reset(); }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (kBg);
        g.setColour (kInk);
        g.setFont (mono (18.0f, true));
        g.drawText ("PRESETS", 20, 12, 300, 30, juce::Justification::centredLeft);
        g.setColour (kLine);
        g.drawLine (20.0f, (float) H - 128.0f, (float) W - 20.0f, (float) H - 128.0f);
        g.setColour (kInk);
        g.setFont (mono (14.0f, true));
        g.drawText ("SMK-37 (USB)", 20, H - 120, 200, 24, juce::Justification::centredLeft);
    }
    void resized() override
    {
        bClose.setBounds (W - 120, 12, 100, 30);
        where.setBounds (200, 12, W - 560, 30);
        bFolder.setBounds (W - 336, 12, 100, 30);
        list.setBounds (20, 52, W - 300, H - 192);
        int y = 52;
        for (auto* b : { &bSave, &bLoad, &bToPad, &bExport, &bImport, &bDelete })
        {
            b->setBounds (W - 264, y, 244, 36);
            y += 44;
        }
        link.setBounds (220, H - 120, W - 240, 24);
        bConnect.setBounds (20, H - 88, 120, 36);
        slot.setBounds (150, H - 88, 190, 36);
        bGet.setBounds (350, H - 88, 230, 36);
        bSend.setBounds (590, H - 88, 230, 36);
        bGetAll.setBounds (830, H - 88, 160, 36);
        bSendAll.setBounds (1000, H - 88, 160, 36);
    }

private:
    OBEditor& editor;
    juce::ListBox list;
    juce::Array<juce::File> files;
    TopButton bSave { "Save the sound as..." }, bLoad { "Play it (the sound)" }, bToPad { "Put it on a pad..." },
        bDelete { "Delete" }, bImport { "Import files..." }, bExport { "Share / export..." }, bFolder { "Folder..." },
        bClose { "CLOSE" }, bConnect { "Connect" }, bGet { "Keyboard -> file" }, bGetAll { "All 16 -> files" },
        bSend { "File -> keyboard" }, bSendAll { "All 16 -> keyboard" };
    juce::Label where, link;
    juce::ComboBox slot;
    KeyboardLink kb;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::ScopedMessageBox share;
    std::unique_ptr<std::thread> job;
    std::atomic<bool> busy { false };

    void timerCallback() override { if (isShowing()) refreshList(); }
    void refreshList()
    {
        auto& lib = PresetLibrary::get();
        auto now = lib.list();
        where.setText ("Folder: " + lib.whereText() + (lib.synced() ? "  (iCloud: on your iPhone, iPad and Mac)" : "  (this device)"),
                       juce::dontSendNotification);
        if (now != files) { files = now; list.updateContent(); list.repaint(); }
    }
    int getNumRows() override { return files.size(); }
    void paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool sel) override
    {
        if (sel) g.fillAll (kAcc.withAlpha (0.35f));
        g.setColour (kInk);
        g.setFont (mono (15.0f));
        if (row < files.size()) g.drawText (files[row].getFileNameWithoutExtension(), 12, 0, w - 24, h, juce::Justification::centredLeft);
    }
    void listBoxItemDoubleClicked (int row, const juce::MouseEvent&) override { if (row < files.size()) loadInto (files[row], -1); }
    juce::File selected() const { const int r = list.getSelectedRow(); return r >= 0 && r < files.size() ? files[r] : juce::File(); }

    void say (const juce::String& s)
    {
       #if JUCE_LINUX
        obui::InlineDialog::show (obDialogHost (this), "OURS-BLANC 37", s, { "OK" });
       #else
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon, "OURS-BLANC 37", s);
       #endif
    }
    void setLinkText (const juce::String& s) { link.setText (s, juce::dontSendNotification); }

    void saveCurrent()
    {
        const int cur = obe_preset_current();
        const juce::String initial = cur >= 0 ? juce::String ("P") + juce::String (cur + 1) + " " + obe_preset_name (cur) : juce::String (obe_preset_name (-1));
        juce::Component::SafePointer<PresetPanel> me (this);
        auto store = [me] (const juce::String& text)
        {
            auto name = PresetLibrary::safeName (text);
            uint8_t b[OBE_PRESET_MAX];
            const int n = obe_preset_get (-1, name.toRawUTF8(), b, sizeof b);
            if (n > 0) { PresetLibrary::get().save (name, b, (size_t) n); if (me != nullptr) me->refreshList(); }
        };
       #if JUCE_LINUX
        obui::InlineDialog::show (obDialogHost (this), "Save the sound", "A name for the preset file:", { "Cancel", "Save" },
                                  [store] (int b, const juce::String& text) { if (b == 1) store (text); }, true, initial);
       #else
        auto* w = new juce::AlertWindow ("Save the sound", "A name for the preset file:", juce::MessageBoxIconType::NoIcon);
        w->addTextEditor ("name", initial);
        w->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
        w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
        w->enterModalState (true, juce::ModalCallbackFunction::create ([store, w] (int r) { if (r == 1) store (w->getTextEditorContents ("name")); }), true);
       #endif
    }
    bool readPreset (const juce::File& f, juce::MemoryBlock& mb)
    {
        return f.loadFileAsData (mb) && mb.getSize() > 5 && mb.getSize() <= OBE_PRESET_MAX && std::memcmp (mb.getData(), "OBP1", 4) == 0;
    }
    void loadInto (const juce::File& f, int pad)
    {
        juce::MemoryBlock mb;
        char name[25];
        if (! readPreset (f, mb) || obe_preset_put (pad, (const uint8_t*) mb.getData(), (int) mb.getSize(), name) != 0)
            say (f.getFileName() + " is not an OURS-BLANC 37 preset");
        else if (pad >= 0)
            say ("Pad P" + juce::String (pad + 1) + " has " + f.getFileNameWithoutExtension());
    }
    void pickPad (const juce::String& q, std::function<void (int)> then)
    {
        juce::PopupMenu m;
        for (int i = 0; i < 16; ++i) m.addItem (i + 1, "P" + juce::String (i + 1) + "  " + obe_preset_name (i));
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&bToPad).withMinimumWidth (220),
                         [then] (int r) { if (r > 0) then (r - 1); });
        (void) q;
    }
    void deleteSelected()
    {
        auto f = selected();
        if (! f.existsAsFile()) return;
        juce::Component::SafePointer<PresetPanel> me (this);
       #if JUCE_LINUX
        obui::InlineDialog::show (obDialogHost (this), "Delete", "Delete " + f.getFileNameWithoutExtension() + "?", { "Cancel", "Delete" },
                                  [me, f] (int b, const juce::String&) { if (b == 1) { f.deleteFile(); if (me != nullptr) me->refreshList(); } });
       #else
        juce::AlertWindow::showOkCancelBox (juce::MessageBoxIconType::QuestionIcon, "Delete", "Delete " + f.getFileNameWithoutExtension() + "?",
                                            "Delete", "Cancel", this, juce::ModalCallbackFunction::create ([me, f] (int r)
        { if (r == 1) { f.deleteFile(); if (me != nullptr) me->refreshList(); } }));
       #endif
    }
    void importFiles()
    {
        chooser = std::make_unique<juce::FileChooser> ("Import presets", juce::File(), "*.obpreset", obNativeChooser(), false, obDialogHost (this));
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::canSelectMultipleItems,
                              [this] (const juce::FileChooser& fc)
        {
            int n = 0;
            for (auto& u : fc.getURLResults())
            {
                std::unique_ptr<juce::InputStream> in (u.createInputStream (juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inAddress)));
                juce::MemoryBlock mb;
                if (in != nullptr) in->readIntoMemoryBlock (mb);
                if (mb.getSize() > 5 && mb.getSize() <= OBE_PRESET_MAX && std::memcmp (mb.getData(), "OBP1", 4) == 0)
                {
                    auto name = u.getFileName().upToLastOccurrenceOf (".", false, false);
                    PresetLibrary::get().save (juce::URL::removeEscapeChars (name), mb.getData(), mb.getSize());
                    ++n;
                }
            }
            refreshList();
            if (n == 0 && ! fc.getURLResults().isEmpty()) say ("No OURS-BLANC 37 presets among them");
        });
    }
    void exportSelected()
    {
        auto f = selected();
        if (! f.existsAsFile()) { say ("Choose a preset in the list first"); return; }
#if JUCE_IOS
        share = juce::ContentSharer::shareFilesScoped ({ juce::URL (f) }, [] (bool, const juce::String&) {}, this);
#else
        chooser = std::make_unique<juce::FileChooser> ("Export", juce::File::getSpecialLocation (juce::File::userDesktopDirectory).getChildFile (f.getFileName()), "*.obpreset", obNativeChooser(), false, obDialogHost (this));
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting, [f] (const juce::FileChooser& fc)
        {
            auto r = fc.getResult();
            if (r != juce::File()) f.copyFileTo (r.withFileExtension ("obpreset"));
        });
#endif
    }
    void chooseFolder()
    {
        chooser = std::make_unique<juce::FileChooser> ("The presets' folder", PresetLibrary::get().folder(), juce::String(), obNativeChooser(), false, obDialogHost (this));
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [this] (const juce::FileChooser& fc)
        {
            auto r = fc.getResult();
            if (r.isDirectory()) { PresetLibrary::get().chooseFolder (r); refreshList(); }
        });
    }

    // ---- the keyboard, off the message thread
    void run (std::function<juce::String()> work)
    {
        if (busy.exchange (true)) return;
        if (job != nullptr && job->joinable()) job->join();
        setLinkText ("SMK-37: working...");
        juce::Component::SafePointer<PresetPanel> me (this);
        job = std::make_unique<std::thread> ([me, work]
        {
            auto r = work();
            juce::MessageManager::callAsync ([me, r]
            {
                if (me == nullptr) return;
                me->busy = false;
                me->setLinkText (r);
                me->refreshList();
            });
        });
    }
    void connect()
    {
        run ([this]
        {
            auto e = kb.connect();
            return e.isEmpty() ? "SMK-37: connected (" + kb.deviceName() + ", OURS-BLANC " + kb.version() + ")" : "SMK-37: " + e;
        });
    }
    juce::String ensure()
    {
        if (kb.connected()) return {};
        return kb.connect();
    }
    void getFromKeyboard (bool all)
    {
        const int s = slot.getSelectedId() == 128 ? 127 : slot.getSelectedId() - 1;
        run ([this, all, s]() -> juce::String
        {
            if (auto e = ensure(); e.isNotEmpty()) return "SMK-37: " + e;
            int got = 0;
            for (int i = all ? 0 : s; all ? i < 16 : i == s; ++i)
            {
                std::vector<uint8_t> b;
                if (! kb.getPreset (i, b)) return "SMK-37: no answer for " + (i == 127 ? juce::String ("the sound playing") : "P" + juce::String (i + 1));
                auto name = i == 127 ? juce::String ("SMK-37 sound") : "SMK-37 P" + juce::String (i + 1);
                PresetLibrary::get().save (name, b.data(), b.size());
                ++got;
                if (! all) break;
            }
            return "SMK-37: " + juce::String (got) + (got == 1 ? " preset" : " presets") + " saved to the folder";
        });
    }
    void sendToKeyboard()
    {
        auto f = selected();
        if (! f.existsAsFile()) { say ("Choose a preset in the list first"); return; }
        juce::MemoryBlock mb;
        if (! readPreset (f, mb)) { say (f.getFileName() + " is not an OURS-BLANC 37 preset"); return; }
        const int s = slot.getSelectedId() == 128 ? 127 : slot.getSelectedId() - 1;
        run ([this, mb, s, f]() -> juce::String
        {
            if (auto e = ensure(); e.isNotEmpty()) return "SMK-37: " + e;
            if (! kb.putPreset (s, (const uint8_t*) mb.getData(), (int) mb.getSize())) return "SMK-37: it did not take the preset";
            return "SMK-37: " + f.getFileNameWithoutExtension() + " -> " + (s == 127 ? juce::String ("the sound playing") : "P" + juce::String (s + 1) + " (saved there)");
        });
    }
    void sendAll()
    {   // this app's 16 pads -> the keyboard's 16 pads
        std::vector<std::vector<uint8_t>> all (16);
        for (int i = 0; i < 16; ++i)
        {
            all[(size_t) i].resize (OBE_PRESET_MAX);
            all[(size_t) i].resize ((size_t) juce::jmax (0, obe_preset_get (i, nullptr, all[(size_t) i].data(), OBE_PRESET_MAX)));
        }
        run ([this, all]() -> juce::String
        {
            if (auto e = ensure(); e.isNotEmpty()) return "SMK-37: " + e;
            for (int i = 0; i < 16; ++i)
                if (! kb.putPreset (i, all[(size_t) i].data(), (int) all[(size_t) i].size())) return "SMK-37: stopped at P" + juce::String (i + 1);
            return "SMK-37: this app's 16 pads are on the keyboard now";
        });
    }
};

// ==================================================================================================== samples
namespace ob { bool standaloneInputOn(); }   // StandaloneHook.cpp

class SamplePanel : public juce::Component, private juce::Timer
{
public:
    explicit SamplePanel (OBEditor& ed) : editor (ed)
    {
        for (auto* b : { &bAdd, &bRec, &bDelete, &bClose }) addAndMakeVisible (*b);
        bRec.setVisible (editor.proc.canRecord());          // (the stand-alone apps: the plug-ins have no input)
        bRec.setColour (juce::TextButton::buttonOnColourId, kRec);
        addAndMakeVisible (info);
        info.setFont (mono (14.0f));
        info.setColour (juce::Label::textColourId, kInk);
        info.setJustificationType (juce::Justification::topLeft);
        bClose.onClick = [this] { if (editor.proc.recording()) editor.proc.stopRecording(); editor.showSamples (false); };
        bAdd.onClick = [this] { add(); };
        bRec.onClick = [this] { record(); };
        bDelete.onClick = [this] { obe_sample_delete_last(); last.clear(); refresh(); };
        formats.registerBasicFormats();
        if (editor.proc.canRecord()) ob::standaloneInputOn();   // (the input's level shows before a take)
        refresh();
        startTimerHz (20);
    }
    ~SamplePanel() override { stopTimer(); }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (kBg);
        g.setColour (kInk);
        g.setFont (mono (18.0f, true));
        g.drawText ("SAMPLES", 20, 12, 300, 30, juce::Justification::centredLeft);
        if (bRec.isVisible())
        {   // the microphone's level, and the take's length
            auto m = juce::Rectangle<float> (20.0f, 106.0f, 470.0f, 10.0f);
            g.setColour (kLine);
            g.fillRoundedRectangle (m, 4.0f);
            const float lv = juce::jlimit (0.0f, 1.0f, std::sqrt (shownLevel));
            g.setColour (lv > 0.95f ? kRec : kAcc);
            g.fillRoundedRectangle (m.withWidth (m.getWidth() * lv), 4.0f);
            g.setColour (kDim);
            g.setFont (mono (13.0f));
            g.drawText (editor.proc.recording() ? juce::String::formatted ("REC  %.1f s / %.0f s", editor.proc.recordedSeconds(), kMaxRec)
                                                : juce::String ("MIC"), 500, 100, 260, 22, juce::Justification::centredLeft);
        }
        g.setColour (kDim);
        g.setFont (mono (13.0f));
        g.drawMultiLineText (juce::String ("A sound file, or the microphone (Record: a take of up to ") + juce::String ((int) kMaxRec)
                             + " s), into the sampler: up to 16, about 7 s at 22 kHz in all.\n"
                               "Its pitch is found, so it plays in tune: VOICE > ENGINE: SAMPLE, then BANK A K1 picks the sample.",
                             20, H - 46, W - 40);
    }
    void resized() override
    {
        bClose.setBounds (W - 120, 12, 100, 30);
        bAdd.setBounds (20, 52, 230, 40);
        bRec.setBounds (260, 52, 230, 40);
        bDelete.setBounds (500, 52, 200, 40);
        info.setBounds (20, 130, W - 40, H - 190);
    }
    void refresh()
    {
        juce::String s = last.isNotEmpty() ? last + "\n\n" : juce::String();
        s << "In the bank: " << obe_sample_count() << " / 16\n";
        for (int i = 0; i < obe_sample_count(); ++i)
        {
            char n[12];
            obe_sample_name (i, n);
            s << "  " << (i + 1) << "  " << n << "\n";
        }
        info.setText (s, juce::dontSendNotification);
    }

private:
    static constexpr double kMaxRec = 12.0;          // (the bank holds ~7 s at 22 kHz; the silence is trimmed)
    OBEditor& editor;
    TopButton bAdd { "Add a sound file..." }, bRec { "Record (mic)" }, bDelete { "Delete the last" }, bClose { "CLOSE" };
    juce::Label info;
    juce::String last;
    float shownLevel = 0.0f;
    juce::AudioFormatManager formats;
    std::unique_ptr<juce::FileChooser> chooser;

    void timerCallback() override
    {
        if (! bRec.isVisible()) return;
        shownLevel = juce::jmax (editor.proc.inputLevel(), shownLevel * 0.8f);
        if (editor.proc.recording() && editor.proc.recordedSeconds() >= kMaxRec - 0.05) record();   // (full: stop)
        repaint (0, 96, 800, 30);
    }
    void put (const std::vector<float>& mono, double rate, const juce::String& name)
    {
        char infoText[96];
        obe_sample_add (mono.data(), (int) mono.size(), (int) std::lround (rate), name.toRawUTF8(), infoText, sizeof infoText);
        last = name + ": " + juce::String (infoText);
        refresh();
    }
    void record()
    {
        auto& p = editor.proc;
        if (! p.recording())
        {
            if (! ob::standaloneInputOn()) { last = "No microphone: choose an input in Options > Audio/MIDI Settings"; refresh(); return; }
            p.startRecording (kMaxRec);
            bRec.setButtonText ("Stop");
            bRec.setToggleState (true, juce::dontSendNotification);
            last = "Recording... (Stop: the take goes into the sampler)";
            refresh();
            return;
        }
        auto take = p.stopRecording();
        bRec.setButtonText ("Record (mic)");
        bRec.setToggleState (false, juce::dontSendNotification);
        if (take.size() < (size_t) (p.rate() * 0.05)) { last = "The take was too short"; refresh(); return; }
        put (take, p.rate(), "MIC " + juce::String (obe_sample_count() + 1).paddedLeft ('0', 2));
    }
    void add()
    {
        chooser = std::make_unique<juce::FileChooser> ("A sound", juce::File(), formats.getWildcardForAllFormats(), obNativeChooser(), false, obDialogHost (this));
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& fc)
        {
            auto u = fc.getURLResult();
            if (u.isEmpty()) return;
            std::unique_ptr<juce::InputStream> in (u.createInputStream (juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inAddress)));
            std::unique_ptr<juce::AudioFormatReader> r (in != nullptr ? formats.createReaderFor (std::move (in)) : nullptr);
            if (r == nullptr) { last = "Not a sound this app can read"; refresh(); return; }
            const int n = (int) juce::jmin<juce::int64> (r->lengthInSamples, (juce::int64) (r->sampleRate * 30.0));
            juce::AudioBuffer<float> b ((int) r->numChannels, n);
            r->read (&b, 0, n, 0, true, true);
            std::vector<float> mono ((size_t) n);
            for (int c = 0; c < b.getNumChannels(); ++c)
                for (int i = 0; i < n; ++i) mono[(size_t) i] += b.getSample (c, i) / (float) b.getNumChannels();
            put (mono, r->sampleRate, u.getFileName().upToLastOccurrenceOf (".", false, false).toUpperCase()
                                         .retainCharacters ("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -_").substring (0, 11));
        });
    }
};

// ==================================================================================================== the editor
OBEditor::OBEditor (OBProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    panel = std::make_unique<OBPanel> (*this);
    addAndMakeVisible (*panel);
    panel->setBounds (0, 0, W, H);
    setResizable (true, true);
    setResizeLimits (W / 2, H / 2, W * 2, H * 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) W / (double) H);
#if JUCE_IOS
    setSize (W, H);
#else
    setSize (W * 9 / 10, H * 9 / 10);
#endif
    startTimerHz (30);
    if (proc.canRecord()) ob::standaloneInputOn();   // (the input only ever goes into the sampler: no feedback to fear)
    setWantsKeyboardFocus (true);
#if JUCE_MAC
    if (proc.wrapperType == juce::AudioProcessor::wrapperType_Standalone)   // (a plug-in leaves the host's menu alone)
    {
        menu = std::make_unique<GlobeMenuBar>();
        juce::MenuBarModel::setMacMainMenu (menu.get());
    }
#endif
}

OBEditor::~OBEditor()
{
    stopTimer();
#if JUCE_MAC
    if (menu != nullptr) juce::MenuBarModel::setMacMainMenu (nullptr);
#endif
}

// 1.7: the Mac: the menu bar's "Sequencer"; the keys: cmd 1..9, 0 the sequencers, shift cmd M the metronome, space
// play / stop, cmd G the GLOBE screen
#if JUCE_MAC
juce::StringArray GlobeMenuBar::getMenuBarNames() { return { "Sequencer" }; }
juce::PopupMenu GlobeMenuBar::getMenuForIndex (int, const juce::String&) { return globeMenu(); }
void GlobeMenuBar::menuItemSelected (int id, int) { globeMenuPicked (id); }
#endif
bool OBEditor::keyPressed (const juce::KeyPress& k)
{
    const auto m = k.getModifiers();
    const int c = k.getKeyCode();
    if (m.isCommandDown() && ! m.isShiftDown() && c >= '0' && c <= '9') { obe_set_gapp (c == '0' ? 10 : c - '0'); return true; }
    if (m.isCommandDown() && m.isShiftDown() && (c == 'M' || c == 'm')) { obe_set_gapp (0); return true; }
    if (m.isCommandDown() && (c == 'G' || c == 'g')) { obe_show_globe (! obe_globe_shown()); return true; }
    if (c == juce::KeyPress::spaceKey && ! m.isAnyModifierKeyDown()) { obe_gapp_play (! obe_gapp_running()); return true; }
    if (c == juce::KeyPress::tabKey && ! m.isAnyModifierKeyDown()) { obe_show_drone (0); obe_show_globe (! obe_globe_shown()); return true; }   // SOUND <-> SEQ
    if (m.isCommandDown() && (c == 'D' || c == 'd')) { if (m.isShiftDown()) obe_show_drone (! obe_drone_shown()); else obe_drone_set (! obe_drone_on()); return true; }
    return false;
}

void OBEditor::paint (juce::Graphics& g) { g.fillAll (kBg); }

void OBEditor::resized()
{
    auto area = getLocalBounds().toFloat();
#if JUCE_IOS
    // the notch / Dynamic Island and the home bar: the panel inside the safe area, as large as it fits
    if (auto* d = juce::Desktop::getInstance().getDisplays().getDisplayForRect (getScreenBounds()))
        area = d->safeAreaInsets.subtractedFrom (getLocalBounds()).toFloat();
#endif
    const float s = juce::jmin (area.getWidth() / (float) W, area.getHeight() / (float) H);
    const float ox = area.getX() + (area.getWidth() - W * s) * 0.5f, oy = area.getY() + (area.getHeight() - H * s) * 0.5f;
    auto t = juce::AffineTransform::scale (s).translated (ox, oy);
    for (juce::Component* c : { (juce::Component*) panel.get(), (juce::Component*) presets.get(), (juce::Component*) samples.get() })
        if (c != nullptr) { c->setBounds (0, 0, W, H); c->setTransform (t); }
}

void OBEditor::showPresets (bool on)
{
    if (on) { presets = std::make_unique<PresetPanel> (*this); addAndMakeVisible (*presets); resized(); }
    else juce::MessageManager::callAsync ([sp = juce::Component::SafePointer<OBEditor> (this)] { if (sp != nullptr) sp->presets.reset(); });
}

void OBEditor::showSamples (bool on)
{
    if (on) { samples = std::make_unique<SamplePanel> (*this); addAndMakeVisible (*samples); resized(); }
    else juce::MessageManager::callAsync ([sp = juce::Component::SafePointer<OBEditor> (this)] { if (sp != nullptr) sp->samples.reset(); });
}

void OBEditor::timerCallback()
{
    if (panel != nullptr && presets == nullptr && samples == nullptr) panel->refresh();
}
