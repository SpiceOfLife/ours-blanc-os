#include "UI.h"
#include "InlineDialog.h"

namespace obs
{
juce::Font ui::font (float size, bool bold)
{
    return juce::Font (juce::FontOptions ("Inter", size, bold ? juce::Font::bold : juce::Font::plain));
}

// ================================================================================================ look and feel
LookAndFeel::LookAndFeel()
{
    using namespace ui;
    setColour (juce::ResizableWindow::backgroundColourId, bg);
    setColour (juce::TextButton::buttonColourId, bg3);
    setColour (juce::TextButton::buttonOnColourId, accent);
    setColour (juce::TextButton::textColourOffId, label);
    setColour (juce::TextButton::textColourOnId, label);
    setColour (juce::Label::textColourId, label);
    setColour (juce::Slider::thumbColourId, label);
    setColour (juce::Slider::trackColourId, accent);
    setColour (juce::Slider::rotarySliderFillColourId, accent);
    setColour (juce::Slider::rotarySliderOutlineColourId, bg4);
    setColour (juce::Slider::textBoxTextColourId, label2);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::PopupMenu::backgroundColourId, bg2);
    setColour (juce::PopupMenu::textColourId, label);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, accent);
    setColour (juce::ComboBox::backgroundColourId, bg3);
    setColour (juce::ComboBox::outlineColourId, juce::Colours::transparentBlack);
    setColour (juce::ListBox::backgroundColourId, bg2);
    setColour (juce::ScrollBar::thumbColourId, bg4);
    setColour (juce::AlertWindow::backgroundColourId, bg2);
    setColour (juce::AlertWindow::textColourId, label);
    setColour (juce::TextEditor::backgroundColourId, bg3);
    setColour (juce::TextEditor::textColourId, label);
    setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
    setColour (juce::MidiKeyboardComponent::whiteNoteColourId, juce::Colour (0xffe5e5ea));
    setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, accent);
    setDefaultSansSerifTypefaceName ("Inter");
}

void LookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (2);
    auto c = b.getToggleState() ? b.findColour (juce::TextButton::buttonOnColourId) : b.findColour (juce::TextButton::buttonColourId);
    if (down) c = c.brighter (0.25f); else if (over) c = c.brighter (0.08f);
    g.setColour (c);
    g.fillRoundedRectangle (r, juce::jmin (10.0f, r.getHeight() / 2));
}

juce::Font LookAndFeel::getTextButtonFont (juce::TextButton&, int h) { return ui::font (juce::jmin (17.0f, h * 0.45f), true); }

void LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    auto r = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4);
    const float rad = juce::jmin (r.getWidth(), r.getHeight()) / 2 - 2;
    const auto c = r.getCentre();
    juce::Path bgArc, fg;
    bgArc.addCentredArc (c.x, c.y, rad, rad, 0, a0, a1, true);
    g.setColour (ui::bg4); g.strokePath (bgArc, juce::PathStrokeType (5, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    const float ang = a0 + pos * (a1 - a0);
    fg.addCentredArc (c.x, c.y, rad, rad, 0, a0, ang, true);
    g.setColour (s.findColour (juce::Slider::rotarySliderFillColourId));
    g.strokePath (fg, juce::PathStrokeType (5, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (ui::label);
    g.fillEllipse (juce::Rectangle<float> (7, 7).withCentre (c.getPointOnCircumference (rad - 9, ang)));
}

void LookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle st, juce::Slider& s)
{
    if (st != juce::Slider::LinearVertical) { LookAndFeel_V4::drawLinearSlider (g, x, y, w, h, pos, 0, 0, st, s); return; }
    const float cx = x + w * 0.5f;
    g.setColour (ui::bg4);
    g.fillRoundedRectangle (cx - 3, (float) y, 6, (float) h, 3);
    g.setColour (ui::accent);
    g.fillRoundedRectangle (cx - 3, pos, 6, (float) (y + h) - pos, 3);
    g.setColour (ui::label);
    g.fillRoundedRectangle (cx - 18, pos - 9, 36, 18, 6);
}

// ================================================================================================ sheet
Sheet::Sheet (const juce::String& t, std::unique_ptr<juce::Component> c, std::function<void()> close)
    : title (t), content (std::move (c)), onClose (std::move (close))
{
    addAndMakeVisible (done);
    addAndMakeVisible (*content);
    done.setColour (juce::TextButton::buttonColourId, ui::accent);
    done.onClick = [this] { if (auto* m = findParentComponentOfClass<MainComponent>()) m->closeSheet(); };
}

Sheet::~Sheet() { if (onClose) onClose(); }

void Sheet::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black.withAlpha (0.55f));
    auto r = getLocalBounds().reduced (24).toFloat();
    g.setColour (ui::bg2);
    g.fillRoundedRectangle (r, 14);
    g.setColour (ui::label);
    g.setFont (ui::font (19, true));
    g.drawText (title, r.removeFromTop (56).reduced (20, 0), juce::Justification::centred);
}

void Sheet::resized()
{
    auto r = getLocalBounds().reduced (24);
    auto top = r.removeFromTop (56);
    done.setBounds (top.removeFromRight (110).reduced (12, 10));
    auto area = r.reduced (16, 8);
    const int w = juce::jmin (area.getWidth(), juce::jmax (content->getWidth(), 1));
    const int h = juce::jmin (area.getHeight(), juce::jmax (content->getHeight(), 1));
    const bool stretch = content->getWidth() <= 1 || dynamic_cast<ParamPanel*> (content.get()) != nullptr
                         || dynamic_cast<juce::AudioDeviceSelectorComponent*> (content.get()) != nullptr;
    content->setBounds (stretch ? area : area.withSizeKeepingCentre (w, h));
}

// ================================================================================================ parameter knobs
ParamPanel::ParamPanel (juce::AudioProcessor& p)
{
    for (auto* prm : p.getParameters())
    {
        auto* r = dynamic_cast<juce::RangedAudioParameter*> (prm);
        if (r == nullptr) continue;
        Item it;
        it.s = std::make_unique<juce::Slider> (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow);
        it.s->setTextBoxStyle (juce::Slider::TextBoxBelow, true, 90, 20);
        it.l = std::make_unique<juce::Label> (juce::String(), r->getName (24));
        it.l->setJustificationType (juce::Justification::centred);
        it.l->setFont (ui::font (14, true));
        it.l->setColour (juce::Label::textColourId, ui::label2);
        it.a = std::make_unique<juce::SliderParameterAttachment> (*r, *it.s);
        addAndMakeVisible (*it.s);
        addAndMakeVisible (*it.l);
        items.push_back (std::move (it));
        if (items.size() >= 64) break;
    }
}

void ParamPanel::paint (juce::Graphics& g)
{
    if (items.empty())
    {
        g.setColour (ui::label2); g.setFont (ui::font (17));
        g.drawText ("No adjustable parameters", getLocalBounds(), juce::Justification::centred);
    }
}

void ParamPanel::resized()
{
    const int cw = 118, ch = 132;
    const int cols = juce::jmax (1, getWidth() / cw);
    for (size_t i = 0; i < items.size(); ++i)
    {
        const int cx = (int) (i % (size_t) cols), cy = (int) (i / (size_t) cols);
        juce::Rectangle<int> cell (cx * cw, cy * ch, cw, ch);
        items[i].l->setBounds (cell.removeFromTop (22));
        items[i].s->setBounds (cell.reduced (8, 2));
    }
}

// ================================================================================================ arrangement
class ArrangeView : public juce::Component
{
public:
    explicit ArrangeView (MainComponent& m) : main (m), e (m.engine)
    {
        addAndMakeVisible (hScroll);
        hScroll.setRangeLimits (0, 512);
        hScroll.setCurrentRange (0, 64);
        hScroll.setAutoHide (false);
        hScroll.addListener (&scrollListener);
        scrollListener.view = this;
        for (auto* b : { &zoomIn, &zoomOut }) { addAndMakeVisible (*b); b->setColour (juce::TextButton::buttonColourId, ui::bg3); }
        zoomIn.onClick = [this] { ppb = juce::jmin (160.0, ppb * 1.4); updateScroll(); };
        zoomOut.onClick = [this] { ppb = juce::jmax (6.0, ppb / 1.4); updateScroll(); };
    }

    static constexpr int headerW = 230, rulerH = 30, trackH = 92;
    double ppb = 26;            // pixels per beat
    double viewStart = 0;       // beats at the left edge
    std::shared_ptr<Clip> selectedClip;

    double xToBeat (float x) const { return viewStart + (x - headerW) / ppb; }
    float beatToX (double b) const { return (float) (headerW + (b - viewStart) * ppb); }
    int trackAt (int y) const { return (y - rulerH) / trackH; }
    juce::Rectangle<int> laneArea() const { return getLocalBounds().withTrimmedLeft (headerW).withTrimmedTop (rulerH).withTrimmedBottom (14); }

    void updateScroll()
    {
        const double visible = (getWidth() - headerW) / ppb;
        hScroll.setRangeLimits (0, juce::jmax (512.0, viewStart + visible * 2));
        hScroll.setCurrentRange (viewStart, visible, juce::dontSendNotification);
        repaint();
    }

    void resized() override
    {
        auto r = getLocalBounds();
        auto bottom = r.removeFromBottom (14);
        hScroll.setBounds (bottom.withTrimmedLeft (headerW));
        zoomOut.setBounds (2, 0, 40, rulerH);
        zoomIn.setBounds (44, 0, 40, rulerH);
        updateScroll();
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (ui::bg);
        const juce::ScopedLock sl (e.lock);
        auto& tracks = e.tracks;
        const auto lanes = laneArea();
        // grid
        g.saveState();
        g.reduceClipRegion (lanes.withTop (0));
        const double b0 = std::floor (viewStart), b1 = xToBeat ((float) getWidth());
        for (double b = b0; b <= b1; b += 1)
        {
            const float x = beatToX (b);
            const bool bar = std::fmod (b, 4.0) == 0;
            if (! bar && ppb < 10) continue;
            g.setColour (bar ? ui::sep : ui::bg3.withAlpha (0.6f));
            g.drawVerticalLine ((int) x, (float) rulerH, (float) lanes.getBottom());
            if (bar)
            {
                g.setColour (ui::label2); g.setFont (ui::font (13, true));
                g.drawText (juce::String ((int) (b / 4) + 1), (int) x + 4, 0, 40, rulerH, juce::Justification::centredLeft);
            }
        }
        if (e.loop.load())
        {
            const float lx = beatToX (e.loopStart.load()), rx = beatToX (e.loopEnd.load());
            g.setColour (ui::orange.withAlpha (0.25f));
            g.fillRect (juce::Rectangle<float> (lx, 0, rx - lx, (float) rulerH));
            g.setColour (ui::orange);
            g.fillRect (juce::Rectangle<float> (lx, rulerH - 4.0f, rx - lx, 4.0f));
        }
        // clips
        for (size_t i = 0; i < tracks.size(); ++i)
        {
            auto& t = *tracks[i];
            const int y = rulerH + (int) i * trackH;
            g.setColour ((int) i == e.selectedTrack.load() ? ui::bg2.brighter (0.05f) : ui::bg);
            g.fillRect (lanes.getX(), y, lanes.getWidth(), trackH);
            g.setColour (ui::sep);
            g.drawHorizontalLine (y + trackH - 1, (float) headerW, (float) getWidth());
            for (auto& c : t.clips)
            {
                auto r = juce::Rectangle<float> (beatToX (c->start), (float) y + 6, (float) (c->length * ppb), (float) trackH - 12);
                if (r.getRight() < headerW || r.getX() > getWidth()) continue;
                const bool sel = c == selectedClip;
                g.setColour (t.colour.withAlpha (sel ? 0.55f : 0.32f));
                g.fillRoundedRectangle (r, 7);
                g.setColour (sel ? ui::label : t.colour);
                g.drawRoundedRectangle (r, 7, sel ? 2.0f : 1.0f);
                g.setColour (ui::label); g.setFont (ui::font (13, true));
                g.drawText (c->name, r.reduced (8, 2).removeFromTop (18), juce::Justification::centredLeft);
                auto body = r.reduced (6, 22);
                if (c->isAudio())
                {
                    const auto& a = *c->audio;
                    const double spp = e.sampleRate() * 60.0 / e.bpm.load() / ppb;
                    g.setColour (ui::label.withAlpha (0.8f));
                    for (int px = 0; px < (int) body.getWidth(); px += 2)
                    {
                        const int s0 = (int) (px * spp), s1 = juce::jmin (a.getNumSamples(), (int) ((px + 2) * spp));
                        if (s0 >= a.getNumSamples()) break;
                        const float m = a.getMagnitude (0, s0, juce::jmax (1, s1 - s0));
                        const float hh = juce::jmin (1.0f, m * 1.4f) * body.getHeight() * 0.5f;
                        g.drawVerticalLine ((int) body.getX() + px, body.getCentreY() - hh, body.getCentreY() + hh);
                    }
                }
                else if (! c->notes.empty())
                {
                    int lo = 127, hi = 0;
                    for (auto& n : c->notes) { lo = juce::jmin (lo, n.pitch); hi = juce::jmax (hi, n.pitch); }
                    const float span = (float) juce::jmax (12, hi - lo + 1);
                    g.setColour (ui::label.withAlpha (0.85f));
                    for (auto& n : c->notes)
                    {
                        const float nx = body.getX() + (float) (n.beat * ppb), nw = juce::jmax (2.0f, (float) (n.length * ppb));
                        const float ny = body.getBottom() - (n.pitch - lo + 1) / span * body.getHeight();
                        if (nx > body.getRight()) continue;
                        g.fillRect (nx, ny, juce::jmin (nw, body.getRight() - nx), 3.0f);
                    }
                }
            }
        }
        // playhead
        const float px = beatToX (e.position());
        g.setColour (ui::label);
        g.drawVerticalLine ((int) px, 0.0f, (float) lanes.getBottom());
        g.restoreState();

        // headers
        for (size_t i = 0; i < tracks.size(); ++i)
        {
            auto& t = *tracks[i];
            auto r = juce::Rectangle<int> (0, rulerH + (int) i * trackH, headerW, trackH);
            g.setColour ((int) i == e.selectedTrack.load() ? ui::bg3 : ui::bg2);
            g.fillRect (r);
            g.setColour (t.colour); g.fillRect (r.removeFromLeft (6));
            g.setColour (ui::sep); g.drawHorizontalLine (r.getBottom() - 1, 0, (float) headerW);
            auto text = r.reduced (12, 8);
            g.setColour (ui::label); g.setFont (ui::font (16, true));
            g.drawText (t.name, text.removeFromTop (22), juce::Justification::centredLeft);
            g.setColour (ui::label2); g.setFont (ui::font (13));
            g.drawText (t.type == TrackType::audio ? juce::String::fromUTF8 ("Audio · In ") + juce::String (t.inputPair * 2 + 1) + "/" + juce::String (t.inputPair * 2 + 2)
                                                     : Engine::instrumentName (t.instrumentId) + (t.insertOn.load() ? juce::String::fromUTF8 (" · FX") : ""),
                        text.removeFromTop (18), juce::Justification::centredLeft);
            auto buttons = text.removeFromBottom (30);
            drawPill (g, buttons.removeFromLeft (40), "M", t.mute.load(), ui::yellow);
            buttons.removeFromLeft (6);
            drawPill (g, buttons.removeFromLeft (40), "S", t.solo.load(), ui::accent);
            buttons.removeFromLeft (6);
            drawPill (g, buttons.removeFromLeft (40), juce::String::fromUTF8 ("●"), t.armed.load(), ui::red);
            buttons.removeFromLeft (6);
            drawPill (g, buttons.removeFromLeft (52), "Edit", false, ui::accent);
            // meter
            const float lv = juce::jmin (1.0f, juce::jmax (t.peakL.load(), t.peakR.load()));
            g.setColour (ui::bg4); g.fillRect (headerW - 8, (int) (rulerH + i * trackH + 8), 4, trackH - 16);
            g.setColour (lv > 0.95f ? ui::red : ui::green);
            const int mh = (int) ((trackH - 16) * lv);
            g.fillRect (headerW - 8, (int) (rulerH + i * trackH + trackH - 8 - mh), 4, mh);
        }
        g.setColour (ui::bg2); g.fillRect (0, 0, headerW, rulerH);
        if (tracks.empty())
        {
            g.setColour (ui::label2); g.setFont (ui::font (18));
            g.drawText (juce::String::fromUTF8 ("Tap “+ Track” to add an instrument or an audio track"), lanes, juce::Justification::centred);
        }
        else
        {
            g.setColour (ui::label3); g.setFont (ui::font (13));
            g.drawText (juce::String::fromUTF8 ("Double-tap a lane: new clip · drag: move · drag the end: length"), lanes.withTop (lanes.getBottom() - 22).withTrimmedLeft (10),
                        juce::Justification::centredLeft);
        }
    }

    static void drawPill (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& s, bool on, juce::Colour c)
    {
        g.setColour (on ? c : ui::bg4);
        g.fillRoundedRectangle (r.toFloat(), 8);
        g.setColour (on && c == ui::yellow ? juce::Colours::black : ui::label);
        g.setFont (ui::font (14, true));
        g.drawText (s, r, juce::Justification::centred);
    }

    void mouseDown (const juce::MouseEvent& ev) override
    {
        drag = {};
        const auto p = ev.getPosition();
        if (p.y < rulerH)
        {
            if (p.x < headerW) return;
            drag.kind = Drag::ruler; drag.startBeat = snap (xToBeat ((float) p.x), 1);
            return;
        }
        const int ti = trackAt (p.y);
        const juce::ScopedLock sl (e.lock);
        if (ti < 0 || ti >= (int) e.tracks.size()) return;
        auto& t = *e.tracks[(size_t) ti];
        if (p.x < headerW)
        {
            e.selectedTrack = ti;
            auto r = juce::Rectangle<int> (0, rulerH + ti * trackH, headerW, trackH).withTrimmedLeft (6).reduced (12, 8);
            auto b = r.removeFromBottom (30);
            if (b.removeFromLeft (46).contains (p)) t.mute = ! t.mute.load();
            else if (b.removeFromLeft (46).contains (p)) t.solo = ! t.solo.load();
            else if (b.removeFromLeft (46).contains (p)) t.armed = ! t.armed.load();
            else if (b.removeFromLeft (52).contains (p)) juce::MessageManager::callAsync ([m = &main, ti] { m->trackMenu (ti); });
            main.refresh();
            return;
        }
        e.selectedTrack = ti;
        const double beat = xToBeat ((float) p.x);
        for (auto& c : t.clips)
        {
            const float x0 = beatToX (c->start), x1 = beatToX (c->start + c->length);
            if (p.x >= x0 && p.x <= x1)
            {
                selectedClip = c;
                drag.clip = c; drag.track = ti;
                drag.kind = (x1 - p.x < 18) ? Drag::resize : Drag::move;
                drag.grab = beat - c->start;
                drag.origStart = c->start; drag.origLength = c->length;
                if (! c->isAudio()) juce::MessageManager::callAsync ([m = &main, ti, c] { m->openClip (ti, c); });
                repaint();
                return;
            }
        }
        selectedClip = nullptr;
        main.closeClip();
        if (ev.getNumberOfClicks() >= 2 && t.type == TrackType::instrument)
        {
            auto c = std::make_shared<Clip>();
            c->start = std::floor (beat / 4) * 4; c->length = 16; c->name = "Clip";
            t.clips.push_back (c);
            selectedClip = c;
            juce::MessageManager::callAsync ([m = &main, ti, c] { m->openClip (ti, c); });
        }
        else if (! e.isPlaying()) e.setPosition (snap (beat, 1));
        main.refresh();
    }

    void mouseDrag (const juce::MouseEvent& ev) override
    {
        const double beat = xToBeat ((float) ev.position.x);
        if (drag.kind == Drag::ruler)
        {
            const double b = snap (beat, 1);
            if (std::abs (ev.getDistanceFromDragStartX()) > 12 && b != drag.startBeat)
            {
                e.loopStart = juce::jmax (0.0, juce::jmin (b, drag.startBeat));
                e.loopEnd = juce::jmax (b, drag.startBeat);
                e.loop = true;
                main.refresh();
            }
            return;
        }
        if (drag.clip == nullptr) return;
        const juce::ScopedLock sl (e.lock);
        if (drag.kind == Drag::move)
            drag.clip->start = juce::jmax (0.0, snap (beat - drag.grab, 1));
        else if (drag.kind == Drag::resize)
            drag.clip->length = juce::jmax (1.0, snap (beat - drag.clip->start, 1));
        repaint();
    }

    void mouseUp (const juce::MouseEvent& ev) override
    {
        if (drag.kind == Drag::ruler && std::abs (ev.getDistanceFromDragStartX()) <= 12)
            e.setPosition (snap (xToBeat ((float) ev.position.x), 1));
        drag = {};
        main.refresh();
    }

    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override
    {
        viewStart = juce::jmax (0.0, viewStart - (w.deltaX != 0 ? w.deltaX : w.deltaY) * 40 / ppb * 4);
        updateScroll();
    }

    void scrollTo (double b) { viewStart = juce::jmax (0.0, b); updateScroll(); }

private:
    static double snap (double b, double grid) { return std::round (b / grid) * grid; }
    struct Drag { enum Kind { none, move, resize, ruler } kind = none; std::shared_ptr<Clip> clip; int track = -1; double grab = 0, origStart = 0, origLength = 0, startBeat = 0; } drag;
    struct ScrollL : juce::ScrollBar::Listener
    {
        ArrangeView* view = nullptr;
        void scrollBarMoved (juce::ScrollBar*, double s) override { view->viewStart = s; view->repaint(); }
    } scrollListener;
    MainComponent& main;
    Engine& e;
    juce::ScrollBar hScroll { false };
    juce::TextButton zoomIn { "+" }, zoomOut { "-" };
};

// ================================================================================================ piano roll
class PianoRoll : public juce::Component
{
public:
    PianoRoll (MainComponent& m, int track, std::shared_ptr<Clip> c) : main (m), e (m.engine), trackIndex (track), clip (std::move (c))
    {
        for (auto* b : { &close, &del, &dup, &lenDown, &lenUp, &gridB, &upB, &downB })
        {
            addAndMakeVisible (*b);
            b->setColour (juce::TextButton::buttonColourId, ui::bg3);
        }
        del.setColour (juce::TextButton::textColourOffId, ui::red);
        close.onClick = [this] { main.closeClip(); };
        del.onClick = [this]
        {
            {
                const juce::ScopedLock sl (e.lock);
                if (trackIndex < (int) e.tracks.size())
                {
                    auto& cs = e.tracks[(size_t) trackIndex]->clips;
                    cs.erase (std::remove (cs.begin(), cs.end(), clip), cs.end());
                }
            }
            main.closeClip();
        };
        dup.onClick = [this]
        {
            const juce::ScopedLock sl (e.lock);
            if (trackIndex >= (int) e.tracks.size()) return;
            auto c = std::make_shared<Clip> (*clip);
            c->start = clip->start + clip->length;
            e.tracks[(size_t) trackIndex]->clips.push_back (c);
            main.refresh();
        };
        lenDown.onClick = [this] { const juce::ScopedLock sl (e.lock); clip->length = juce::jmax (4.0, clip->length - 4); main.refresh(); };
        lenUp.onClick = [this] { const juce::ScopedLock sl (e.lock); clip->length += 4; main.refresh(); };
        gridB.onClick = [this] { grid = grid == 0.25 ? 0.5 : (grid == 0.5 ? 1.0 : (grid == 1.0 ? 0.125 : 0.25)); updateLabels(); repaint(); };
        upB.onClick = [this] { lowest = juce::jmin (96, lowest + 12); repaint(); };
        downB.onClick = [this] { lowest = juce::jmax (12, lowest - 12); repaint(); };
        int lo = 127;
        for (auto& n : clip->notes) lo = juce::jmin (lo, n.pitch);
        lowest = clip->notes.empty() ? 48 : juce::jlimit (12, 96, (lo / 12) * 12);
        updateLabels();
    }

    void updateLabels() { gridB.setButtonText ("Grid 1/" + juce::String ((int) std::round (4 / grid))); }

    static constexpr int barH = 48, keyW = 56;
    int rows() const { return 30; }

    void resized() override
    {
        auto r = getLocalBounds().removeFromTop (barH).reduced (8, 6);
        close.setBounds (r.removeFromRight (90));
        r.removeFromRight (8);
        del.setBounds (r.removeFromRight (90)); r.removeFromRight (8);
        dup.setBounds (r.removeFromRight (110)); r.removeFromRight (8);
        lenUp.setBounds (r.removeFromRight (50)); lenDown.setBounds (r.removeFromRight (50)); r.removeFromRight (8);
        gridB.setBounds (r.removeFromRight (110)); r.removeFromRight (8);
        upB.setBounds (r.removeFromRight (60)); downB.setBounds (r.removeFromRight (60));
    }

    juce::Rectangle<int> gridArea() const { return getLocalBounds().withTrimmedTop (barH).withTrimmedLeft (keyW); }
    double ppb() const { return gridArea().getWidth() / juce::jmax (4.0, clip->length); }
    float rowH() const { return (float) gridArea().getHeight() / rows(); }
    int pitchAt (float y) const { return lowest + rows() - 1 - (int) ((y - gridArea().getY()) / rowH()); }
    float pitchY (int p) const { return gridArea().getY() + (lowest + rows() - 1 - p) * rowH(); }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (ui::bg2);
        g.setColour (ui::label); g.setFont (ui::font (16, true));
        g.drawText (clip->name + juce::String::fromUTF8 ("  ·  ") + juce::String (clip->length / 4, 0) + " bars", 14, 0, 300, barH, juce::Justification::centredLeft);
        const auto ga = gridArea();
        for (int i = 0; i < rows(); ++i)
        {
            const int p = lowest + rows() - 1 - i;
            const bool black = juce::MidiMessage::isMidiNoteBlack (p);
            const float y = pitchY (p);
            g.setColour (black ? ui::bg : ui::bg2.brighter (0.03f));
            g.fillRect ((float) ga.getX(), y, (float) ga.getWidth(), rowH());
            g.setColour (black ? juce::Colour (0xff1c1c1e) : juce::Colour (0xffe5e5ea));
            g.fillRect (0.0f, y, (float) keyW - 2, rowH() - 1);
            if (p % 12 == 0)
            {
                g.setColour (juce::Colours::black); g.setFont (ui::font (11, true));
                g.drawText ("C" + juce::String (p / 12 - 1), 2, (int) y, keyW - 6, (int) rowH(), juce::Justification::centredRight);
            }
        }
        for (double b = 0; b <= clip->length; b += grid)
        {
            const float x = ga.getX() + (float) (b * ppb());
            g.setColour (std::fmod (b, 4.0) == 0 ? ui::label3 : (std::fmod (b, 1.0) == 0 ? ui::sep : ui::bg3));
            g.drawVerticalLine ((int) x, (float) ga.getY(), (float) ga.getBottom());
        }
        auto col = juce::Colours::white;
        {
            const juce::ScopedLock sl (e.lock);
            if (trackIndex < (int) e.tracks.size()) col = e.tracks[(size_t) trackIndex]->colour;
            for (auto& n : clip->notes)
            {
                if (n.pitch < lowest || n.pitch >= lowest + rows()) continue;
                auto r = juce::Rectangle<float> (ga.getX() + (float) (n.beat * ppb()), pitchY (n.pitch) + 1, (float) (n.length * ppb()), rowH() - 2);
                g.setColour (col.withMultipliedBrightness (0.6f + 0.4f * n.velocity));
                g.fillRoundedRectangle (r, 4);
                g.setColour (ui::label.withAlpha (0.8f));
                g.drawRoundedRectangle (r, 4, 1);
            }
        }
        const double pos = e.position() - clip->start;
        if (pos >= 0 && pos <= clip->length)
        {
            g.setColour (ui::label);
            g.drawVerticalLine (ga.getX() + (int) (pos * ppb()), (float) ga.getY(), (float) ga.getBottom());
        }
    }

    void mouseDown (const juce::MouseEvent& ev) override
    {
        const auto ga = gridArea();
        if (! ga.contains (ev.getPosition())) { if (ev.x < keyW && ev.y > barH) preview (pitchAt ((float) ev.y)); return; }
        const double beat = (ev.x - ga.getX()) / ppb();
        const int pitch = pitchAt ((float) ev.y);
        const juce::ScopedLock sl (e.lock);
        for (size_t i = 0; i < clip->notes.size(); ++i)
        {
            auto& n = clip->notes[i];
            if (n.pitch == pitch && beat >= n.beat && beat <= n.beat + n.length)
            {
                const float endX = ga.getX() + (float) ((n.beat + n.length) * ppb());
                dragIndex = (int) i; resizing = endX - ev.x < 16; grabOffset = beat - n.beat; moved = false;
                return;
            }
        }
        Note n; n.beat = std::floor (beat / grid) * grid; n.length = grid; n.pitch = pitch; n.velocity = 0.8f;
        if (n.beat < clip->length) { clip->notes.push_back (n); dragIndex = (int) clip->notes.size() - 1; resizing = true; moved = true; grabOffset = 0; }
        preview (pitch);
        repaint();
        main.refresh();
    }

    void mouseDrag (const juce::MouseEvent& ev) override
    {
        if (dragIndex < 0) return;
        const auto ga = gridArea();
        const double beat = (ev.x - ga.getX()) / ppb();
        const juce::ScopedLock sl (e.lock);
        if (dragIndex >= (int) clip->notes.size()) return;
        auto& n = clip->notes[(size_t) dragIndex];
        if (resizing) n.length = juce::jmax (grid, std::round ((beat - n.beat) / grid) * grid);
        else
        {
            n.beat = juce::jlimit (0.0, clip->length - grid, std::round ((beat - grabOffset) / grid) * grid);
            const int p = juce::jlimit (0, 127, pitchAt ((float) ev.y));
            if (p != n.pitch) { n.pitch = p; preview (p); }
        }
        if (ev.getDistanceFromDragStart() > 6) moved = true;
        repaint();
    }

    void mouseUp (const juce::MouseEvent&) override
    {
        if (dragIndex >= 0 && ! moved)
        {   // a tap on a note: remove it
            const juce::ScopedLock sl (e.lock);
            if (dragIndex < (int) clip->notes.size()) clip->notes.erase (clip->notes.begin() + dragIndex);
        }
        dragIndex = -1;
        repaint();
        main.refresh();
    }

    void preview (int pitch)
    {
        e.selectedTrack = trackIndex;
        const auto now = juce::Time::getMillisecondCounterHiRes() * 0.001;
        e.handleIncomingMidiMessage (nullptr, juce::MidiMessage::noteOn (1, pitch, 0.8f).withTimeStamp (now));
        juce::Component::SafePointer<PianoRoll> self (this);
        juce::Timer::callAfterDelay (220, [self, pitch]
        {
            if (self != nullptr)
                self->e.handleIncomingMidiMessage (nullptr, juce::MidiMessage::noteOff (1, pitch).withTimeStamp (juce::Time::getMillisecondCounterHiRes() * 0.001));
        });
    }

    std::shared_ptr<Clip> getClip() const { return clip; }

private:
    MainComponent& main;
    Engine& e;
    int trackIndex;
    std::shared_ptr<Clip> clip;
    double grid = 0.25;
    int lowest = 48;
    int dragIndex = -1; bool resizing = false, moved = false; double grabOffset = 0;
    juce::TextButton close { "Close" }, del { "Delete" }, dup { "Duplicate" }, lenDown { "-" }, lenUp { "+" }, gridB, upB { "Oct +" }, downB { "Oct -" };
};

// ================================================================================================ mixer
class MixerView : public juce::Component
{
public:
    explicit MixerView (MainComponent& m) : main (m), e (m.engine) { rebuild(); }

    struct Strip : juce::Component
    {
        Strip (MainComponent& mc, Engine& en, int i) : main (mc), e (en), index (i)
        {
            fader.setSliderStyle (juce::Slider::LinearVertical);
            fader.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
            fader.setRange (0.0, 1.25);
            for (auto* k : { &pan, &rev, &dly })
            {
                k->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
                k->setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
                addAndMakeVisible (*k);
            }
            pan.setRange (-1.0, 1.0); rev.setRange (0.0, 1.0); dly.setRange (0.0, 1.0);
            pan.setDoubleClickReturnValue (true, 0.0);
            for (auto* b : { &mute, &solo, &fx }) { addAndMakeVisible (*b); b->setClickingTogglesState (false); }
            mute.setColour (juce::TextButton::buttonOnColourId, ui::yellow);
            mute.setColour (juce::TextButton::textColourOnId, juce::Colours::black);
            addAndMakeVisible (fader);
            if (index >= 0)
            {
                auto* t = track();
                fader.setValue (t->volume.load(), juce::dontSendNotification);
                pan.setValue (t->pan.load(), juce::dontSendNotification);
                rev.setValue (t->sendReverb.load(), juce::dontSendNotification);
                dly.setValue (t->sendDelay.load(), juce::dontSendNotification);
                fader.onValueChange = [this] { if (auto* t = track()) t->volume = (float) fader.getValue(); };
                pan.onValueChange = [this] { if (auto* t = track()) t->pan = (float) pan.getValue(); };
                rev.onValueChange = [this] { if (auto* t = track()) t->sendReverb = (float) rev.getValue(); };
                dly.onValueChange = [this] { if (auto* t = track()) t->sendDelay = (float) dly.getValue(); };
                mute.onClick = [this] { if (auto* t = track()) t->mute = ! t->mute.load(); sync(); };
                solo.onClick = [this] { if (auto* t = track()) t->solo = ! t->solo.load(); sync(); };
                fx.onClick = [this] { main.openInsert (index); };
                sync();
            }
            else
            {
                fader.setValue (e.masterVolume.load(), juce::dontSendNotification);
                fader.onValueChange = [this] { e.masterVolume = (float) fader.getValue(); };
                mute.setButtonText ("Reverb"); solo.setButtonText ("Delay");
                mute.onClick = [this] { main.showSheet ("Reverb return", std::make_unique<ParamPanel> (e.reverbReturn)); };
                solo.onClick = [this] { main.showSheet ("Delay return", std::make_unique<ParamPanel> (e.delayReturn)); };
                pan.setVisible (false); rev.setVisible (false); dly.setVisible (false); fx.setVisible (false);
            }
        }
        Track* track() const { return index >= 0 && index < (int) e.tracks.size() ? e.tracks[(size_t) index].get() : nullptr; }
        void sync()
        {
            if (auto* t = track())
            {
                mute.setToggleState (t->mute.load(), juce::dontSendNotification);
                solo.setToggleState (t->solo.load(), juce::dontSendNotification);
                fx.setToggleState (t->insertOn.load(), juce::dontSendNotification);
            }
        }
        void resized() override
        {
            auto r = getLocalBounds().reduced (6);
            r.removeFromTop (40);
            if (index >= 0)
            {
                fx.setBounds (r.removeFromTop (34).reduced (2));
                auto knobs = r.removeFromTop (70);
                rev.setBounds (knobs.removeFromLeft (knobs.getWidth() / 2));
                dly.setBounds (knobs);
                r.removeFromTop (14);
                pan.setBounds (r.removeFromTop (54).withSizeKeepingCentre (54, 54));
                r.removeFromTop (14);
            }
            auto row = r.removeFromBottom (36);
            mute.setBounds (row.removeFromLeft (row.getWidth() / 2).reduced (2));
            solo.setBounds (row.reduced (2));
            fader.setBounds (r.reduced (0, 10).withTrimmedRight (18));
        }
        void paint (juce::Graphics& g) override
        {
            g.setColour (ui::bg2); g.fillRoundedRectangle (getLocalBounds().reduced (3).toFloat(), 10);
            auto* t = track();
            g.setColour (t ? t->colour : ui::label); g.fillRoundedRectangle (getLocalBounds().reduced (3).removeFromTop (6).toFloat(), 3);
            g.setColour (ui::label); g.setFont (ui::font (15, true));
            g.drawText (t ? t->name : juce::String ("Master"), getLocalBounds().reduced (8, 10).removeFromTop (26), juce::Justification::centred);
            if (index >= 0)
            {
                g.setColour (ui::label2); g.setFont (ui::font (11, true));
                auto kr = rev.getBounds(); g.drawText ("REVERB", kr.getX(), kr.getBottom() - 4, kr.getWidth(), 14, juce::Justification::centred);
                auto dr = dly.getBounds(); g.drawText ("DELAY", dr.getX(), dr.getBottom() - 4, dr.getWidth(), 14, juce::Justification::centred);
                auto pr = pan.getBounds(); g.drawText ("PAN", pr.getX() - 20, pr.getBottom(), pr.getWidth() + 40, 14, juce::Justification::centred);
            }
            const float lv = t ? juce::jmax (t->peakL.load(), t->peakR.load()) : juce::jmax (e.masterPeakL.load(), e.masterPeakR.load());
            auto m = fader.getBounds().withX (fader.getRight() + 4).withWidth (8);
            g.setColour (ui::bg4); g.fillRoundedRectangle (m.toFloat(), 3);
            const int h = (int) (m.getHeight() * juce::jmin (1.0f, lv));
            g.setColour (lv > 0.95f ? ui::red : ui::green);
            g.fillRoundedRectangle (m.withTop (m.getBottom() - h).toFloat(), 3);
        }
        MainComponent& main; Engine& e; int index;
        juce::Slider fader, pan, rev, dly;
        juce::TextButton mute { "M" }, solo { "S" }, fx { "FX insert" };
    };

    void rebuild()
    {
        strips.clear();
        const juce::ScopedLock sl (e.lock);
        for (int i = 0; i < (int) e.tracks.size(); ++i) strips.push_back (std::make_unique<Strip> (main, e, i));
        strips.push_back (std::make_unique<Strip> (main, e, -1));
        for (auto& s : strips) addAndMakeVisible (*s);
        resized();
    }
    void syncButtons() { for (auto& s : strips) s->sync(); }
    void resized() override
    {
        auto r = getLocalBounds().reduced (8);
        const int w = juce::jmin (150, juce::jmax (110, r.getWidth() / juce::jmax (1, (int) strips.size())));
        for (size_t i = 0; i < strips.size(); ++i)
            strips[i]->setBounds (i + 1 == strips.size() ? r.removeFromRight (w) : r.removeFromLeft (w));
    }
    void paint (juce::Graphics& g) override { g.fillAll (ui::bg); }
    void repaintMeters() { for (auto& s : strips) s->repaint(); }
    size_t count() const { return strips.size(); }

private:
    MainComponent& main;
    Engine& e;
    std::vector<std::unique_ptr<Strip>> strips;
};

// ================================================================================================ main
MainComponent::MainComponent (Engine& en) : engine (en)
{
    setLookAndFeel (&lnf);
    juce::LookAndFeel::setDefaultLookAndFeel (&lnf);
    lnf.menuHost = this;
    arrange = std::make_unique<ArrangeView> (*this);
    mixer = std::make_unique<MixerView> (*this);
    addAndMakeVisible (*arrange);
    addChildComponent (*mixer);
    addChildComponent (keys);
    keys.setKeyWidth (44);
    keys.setAvailableRange (36, 96);
    keys.setLowestVisibleKey (48);
    keyState.addListener (this);

    for (auto* b : { &home, &project, &rewind, &playB, &recB, &bpmDown, &bpmUp, &metro, &loopB, &arrangeB, &mixerB, &addTrack, &keysB })
        addAndMakeVisible (*b);
    recB.setColour (juce::TextButton::buttonOnColourId, ui::red);
    metro.setClickingTogglesState (false); loopB.setClickingTogglesState (false);
    home.onClick = [] { juce::JUCEApplicationBase::quit(); };
    project.onClick = [this] { projectMenu(); };
    rewind.onClick = [this] { engine.setPosition (0); arrange->scrollTo (0); };
    playB.onClick = [this] { engine.togglePlay(); };
    recB.onClick = [this] { engine.record (! engine.isRecording()); };
    bpmDown.onClick = [this] { engine.bpm = juce::jmax (30.0, std::round (engine.bpm.load()) - 1); updateTransport(); };
    bpmUp.onClick = [this] { engine.bpm = juce::jmin (300.0, std::round (engine.bpm.load()) + 1); updateTransport(); };
    metro.onClick = [this] { engine.metronome = ! engine.metronome.load(); updateTransport(); };
    loopB.onClick = [this] { engine.loop = ! engine.loop.load(); updateTransport(); arrange->repaint(); };
    arrangeB.onClick = [this] { showMixer = false; resized(); updateTransport(); };
    mixerB.onClick = [this] { showMixer = true; mixer->rebuild(); resized(); updateTransport(); };
    addTrack.onClick = [this] { addTrackMenu(); };
    keysB.onClick = [this] { showKeys = ! showKeys; keys.setVisible (showKeys); resized(); updateTransport(); };

    for (auto* l : { &positionL, &bpmL, &deviceL })
    {
        addAndMakeVisible (*l);
        l->setJustificationType (juce::Justification::centred);
    }
    positionL.setFont (ui::font (22, true));
    bpmL.setFont (ui::font (17, true));
    deviceL.setFont (ui::font (12));
    deviceL.setColour (juce::Label::textColourId, ui::label3);
    deviceL.setJustificationType (juce::Justification::centredRight);

    engine.addChangeListener (this);
    setWantsKeyboardFocus (true);
    updateTransport();
    startTimerHz (30);
}

MainComponent::~MainComponent()
{
    engine.removeChangeListener (this);
    keyState.removeListener (this);
    sheet.reset();
    roll.reset();
    juce::LookAndFeel::setDefaultLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

void MainComponent::paint (juce::Graphics& g)
{
    g.fillAll (ui::bg);
    g.setColour (ui::bg2);
    g.fillRect (getLocalBounds().removeFromTop (64));
    g.setColour (ui::sep);
    g.drawHorizontalLine (64, 0, (float) getWidth());
}

void MainComponent::layoutTop (juce::Rectangle<int> r)
{
    r = r.reduced (10, 10);
    home.setBounds (r.removeFromLeft (80)); r.removeFromLeft (6);
    project.setBounds (r.removeFromLeft (100)); r.removeFromLeft (16);
    rewind.setBounds (r.removeFromLeft (52)); r.removeFromLeft (4);
    playB.setBounds (r.removeFromLeft (84)); r.removeFromLeft (4);
    recB.setBounds (r.removeFromLeft (70)); r.removeFromLeft (10);
    positionL.setBounds (r.removeFromLeft (120)); r.removeFromLeft (6);
    bpmDown.setBounds (r.removeFromLeft (40));
    bpmL.setBounds (r.removeFromLeft (92));
    bpmUp.setBounds (r.removeFromLeft (40)); r.removeFromLeft (10);
    metro.setBounds (r.removeFromLeft (70)); r.removeFromLeft (4);
    loopB.setBounds (r.removeFromLeft (70)); r.removeFromLeft (16);
    arrangeB.setBounds (r.removeFromLeft (84));
    mixerB.setBounds (r.removeFromLeft (84)); r.removeFromLeft (10);
    keysB.setBounds (r.removeFromLeft (70)); r.removeFromLeft (6);
    addTrack.setBounds (r.removeFromLeft (100)); r.removeFromLeft (10);
    deviceL.setBounds (r);
}

void MainComponent::resized()
{
    auto r = getLocalBounds();
    layoutTop (r.removeFromTop (64));
    if (showKeys) keys.setBounds (r.removeFromBottom (120));
    if (roll != nullptr && ! showMixer) roll->setBounds (r.removeFromBottom (juce::jmin (380, r.getHeight() / 2)));
    arrange->setVisible (! showMixer);
    mixer->setVisible (showMixer);
    if (roll) roll->setVisible (! showMixer);
    arrange->setBounds (r);
    mixer->setBounds (r);
    if (sheet) sheet->setBounds (getLocalBounds());
}

void MainComponent::updateTransport()
{
    playB.setButtonText (engine.isPlaying() ? "Stop" : "Play");
    playB.setToggleState (engine.isPlaying(), juce::dontSendNotification);
    recB.setToggleState (engine.isRecording(), juce::dontSendNotification);
    metro.setToggleState (engine.metronome.load(), juce::dontSendNotification);
    loopB.setToggleState (engine.loop.load(), juce::dontSendNotification);
    arrangeB.setToggleState (! showMixer, juce::dontSendNotification);
    mixerB.setToggleState (showMixer, juce::dontSendNotification);
    keysB.setToggleState (showKeys, juce::dontSendNotification);
    bpmL.setText (juce::String (engine.bpm.load(), 0) + " BPM", juce::dontSendNotification);
    deviceL.setText (engine.projectName + "\n" + engine.deviceSummary() + juce::String::fromUTF8 (" · MIDI in: ") + juce::String (engine.midiInputsOpen()),
                     juce::dontSendNotification);
}

void MainComponent::timerCallback()
{
    const double p = engine.position();
    const int bar = (int) std::floor (p / 4) + 1, beat = (int) std::floor (std::fmod (p, 4.0)) + 1;
    positionL.setText (juce::String (bar) + "." + juce::String (beat), juce::dontSendNotification);
    if (showMixer) mixer->repaintMeters();
    else
    {
        arrange->repaint();
        if (roll && engine.isPlaying()) roll->repaint();
        if (engine.isPlaying())
        {   // follow the playhead
            const double vis = (arrange->getWidth() - ArrangeView::headerW) / arrange->ppb;
            if (p > arrange->viewStart + vis * 0.9 || p < arrange->viewStart) arrange->scrollTo (std::floor (p / 4) * 4);
        }
    }
    if (engine.isPlaying() != playB.getToggleState() || engine.isRecording() != recB.getToggleState()) updateTransport();
}

void MainComponent::changeListenerCallback (juce::ChangeBroadcaster*) { refresh(); }

void MainComponent::refresh()
{
    updateTransport();
    arrange->repaint();
    if (showMixer && mixer->count() != engine.tracks.size() + 1) mixer->rebuild();
    else mixer->syncButtons();
    if (roll) roll->repaint();
}

bool MainComponent::keyPressed (const juce::KeyPress& k)
{
    if (k == juce::KeyPress::spaceKey) { engine.togglePlay(); return true; }
    if (k.getTextCharacter() == 'r') { engine.record (! engine.isRecording()); return true; }
    if (k == juce::KeyPress::homeKey) { engine.setPosition (0); return true; }
    return false;
}

void MainComponent::handleNoteOn (juce::MidiKeyboardState*, int ch, int note, float v)
{
    engine.handleIncomingMidiMessage (nullptr, juce::MidiMessage::noteOn (ch, note, v).withTimeStamp (juce::Time::getMillisecondCounterHiRes() * 0.001));
}

void MainComponent::handleNoteOff (juce::MidiKeyboardState*, int ch, int note, float v)
{
    engine.handleIncomingMidiMessage (nullptr, juce::MidiMessage::noteOff (ch, note, v).withTimeStamp (juce::Time::getMillisecondCounterHiRes() * 0.001));
}

void MainComponent::openClip (int track, std::shared_ptr<Clip> clip)
{
    if (roll && roll->getClip() == clip) return;
    roll = std::make_unique<PianoRoll> (*this, track, clip);
    addAndMakeVisible (*roll);
    resized();
}

void MainComponent::closeClip()
{
    if (roll == nullptr) return;
    juce::MessageManager::callAsync ([this] { roll.reset(); resized(); });
}

void MainComponent::showSheet (const juce::String& title, std::unique_ptr<juce::Component> c, std::function<void()> onClose)
{
    sheet.reset();
    sheet = std::make_unique<Sheet> (title, std::move (c), std::move (onClose));
    addAndMakeVisible (*sheet);
    sheet->setBounds (getLocalBounds());
}

void MainComponent::closeSheet()
{
    juce::MessageManager::callAsync ([this] { sheet.reset(); refresh(); });
}

void MainComponent::openInstrument (int index)
{
    juce::AudioProcessor* p = nullptr;
    juce::String name;
    {
        const juce::ScopedLock sl (engine.lock);
        if (index < 0 || index >= (int) engine.tracks.size()) return;
        p = engine.tracks[(size_t) index]->instrument.get();
        name = engine.tracks[(size_t) index]->name;
    }
    if (p == nullptr) return;
    std::unique_ptr<juce::Component> c;
    if (p->hasEditor())
        if (auto* ed = p->createEditorIfNeeded()) c.reset (ed);
    if (c == nullptr) c = std::make_unique<ParamPanel> (*p);
    auto* raw = dynamic_cast<juce::AudioProcessorEditor*> (c.get());
    showSheet (name, std::move (c), [p, raw] { if (raw != nullptr) p->editorBeingDeleted (raw); });
}

void MainComponent::openInsert (int index)
{
    FxProcessor* fx = nullptr;
    Track* t = nullptr;
    {
        const juce::ScopedLock sl (engine.lock);
        if (index < 0 || index >= (int) engine.tracks.size()) return;
        t = engine.tracks[(size_t) index].get();
        fx = t->insert.get();
    }
    juce::PopupMenu m;
    m.addItem (1, t->insertOn.load() ? "Turn FX insert off" : "Turn FX insert on");
    m.addItem (2, "Edit FX (drive, wah, phaser, EQ, chorus, delay, reverb)");
    m.showMenuAsync (juce::PopupMenu::Options(), [this, t, fx, index] (int r)
    {
        if (r == 1) { t->insertOn = ! t->insertOn.load(); refresh(); }
        if (r == 2) { t->insertOn = true; showSheet (juce::String::fromUTF8 ("FX insert · ") + t->name, std::make_unique<ParamPanel> (*fx)); }
        juce::ignoreUnused (index);
    });
}

void MainComponent::trackMenu (int index)
{
    Track* t = nullptr;
    {
        const juce::ScopedLock sl (engine.lock);
        if (index < 0 || index >= (int) engine.tracks.size()) return;
        t = engine.tracks[(size_t) index].get();
    }
    juce::PopupMenu m;
    if (t->type == TrackType::instrument) m.addItem (1, "Open " + Engine::instrumentName (t->instrumentId));
    m.addItem (2, juce::String::fromUTF8 ("FX insert…"));
    if (t->type == TrackType::audio)
    {
        juce::PopupMenu in;
        for (int pair = 0; pair < 8; ++pair) in.addItem (100 + pair, "Inputs " + juce::String (pair * 2 + 1) + "/" + juce::String (pair * 2 + 2), true, t->inputPair == pair);
        m.addSubMenu ("Record from", in);
        m.addItem (3, juce::String::fromUTF8 ("Import audio file…"));
    }
    m.addItem (4, juce::String::fromUTF8 ("Rename…"));
    m.addSeparator();
    m.addItem (9, "Delete track");
    m.showMenuAsync (juce::PopupMenu::Options(), [this, t, index] (int r)
    {
        if (r == 1) openInstrument (index);
        else if (r == 2) openInsert (index);
        else if (r >= 100) { t->inputPair = r - 100; refresh(); }
        else if (r == 3) importAudioSheet (index);
        else if (r == 4)
        {
            obui::InlineDialog::show (this, "Rename track", {}, { "Cancel", "OK" }, [this, t] (int b, const juce::String& text)
            {
                if (b == 1 && text.trim().isNotEmpty()) { t->name = text.trim(); refresh(); }
            }, true, t->name);
        }
        else if (r == 9)
        {
            closeClip();
            engine.removeTrack (index);
            mixer->rebuild();
        }
    });
}

void MainComponent::addTrackMenu()
{
    juce::PopupMenu m;
    m.addSectionHeader ("Instruments");
    auto ids = engine.instrumentChoices();
    bool haveOb37 = false;
    {
        const juce::ScopedLock sl (engine.lock);
        for (auto& t : engine.tracks) haveOb37 |= t->instrumentId == "ob37";
    }
    for (int i = 0; i < ids.size(); ++i)
        m.addItem (10 + i, Engine::instrumentName (ids[i]) + (ids[i] == "ob37" && haveOb37 ? " (already on a track)" : ""),
                   ! (ids[i] == "ob37" && haveOb37));
    m.addSeparator();
    m.addItem (1, "Audio track (record from the interface)");
    m.showMenuAsync (juce::PopupMenu::Options(), [this, ids] (int r)
    {
        if (r == 1) engine.addTrack (TrackType::audio, {});
        else if (r >= 10)
        {
            juce::String err;
            if (engine.addTrack (TrackType::instrument, ids[r - 10]) == nullptr)
                alert ("Can't add the instrument",
                                                        ids[r - 10] == "ob37" ? "OURS-BLANC 37 is already on a track: Studio runs one OURS-BLANC 37 engine." : "The plug-in could not be loaded.");
        }
        mixer->rebuild();
        refresh();
    });
}

static juce::String driveLabel (const juce::File& mount)
{   // the drive's label from udev (/dev/disk/by-label links), else "USB drive"
    juce::ChildProcess p;
    if (p.start (juce::StringArray { "findmnt", "-no", "LABEL", mount.getFullPathName() }))
    {
        auto l = p.readAllProcessOutput().trim();
        if (l.isNotEmpty()) return l;
    }
    return mount.getFileName().startsWith ("usb-mmc") ? "SD card" : "USB drive";
}

void MainComponent::projectMenu()
{
    juce::PopupMenu m;
    m.addItem (1, "New song");
    juce::PopupMenu open;
    auto dirs = Engine::projectsRoot().findChildFiles (juce::File::findDirectories, false);
    std::sort (dirs.begin(), dirs.end(), [] (const juce::File& a, const juce::File& b) { return a.getLastModificationTime() > b.getLastModificationTime(); });
    for (int i = 0; i < dirs.size() && i < 40; ++i)
        if (dirs[i].getChildFile ("project.json").existsAsFile()) open.addItem (100 + i, dirs[i].getFileName());
    m.addSubMenu ("Open", open, open.getNumItems() > 0);
    m.addItem (2, "Save");
    m.addItem (3, juce::String::fromUTF8 ("Save as…"));
    // USB sticks / SD cards (mounted at /media/usb-*): a copy of the song, and songs to bring in
    juce::Array<juce::File> drives, onDrive;
    for (auto& d : juce::File ("/media").findChildFiles (juce::File::findDirectories, false, "usb-*"))
        if (d.getNumberOfChildFiles (juce::File::findFilesAndDirectories) > 0) drives.add (d);
    juce::PopupMenu saveTo, openFrom;
    for (int i = 0; i < drives.size(); ++i)
    {
        saveTo.addItem (200 + i, driveLabel (drives[i]));
        juce::Array<juce::File> roots { drives[i].getChildFile ("ours-blanc").getChildFile ("Projects") };
        auto backups = drives[i].getChildFile ("ours-blanc").findChildFiles (juce::File::findDirectories, false, "backup-*");
        backups.sort();
        if (! backups.isEmpty()) roots.add (backups.getLast().getChildFile ("Projects"));
        for (auto& root : roots)
            for (auto& p : root.findChildFiles (juce::File::findDirectories, false))
                if (p.getChildFile ("project.json").existsAsFile() && onDrive.size() < 60)
                {
                    openFrom.addItem (300 + onDrive.size(), p.getFileName() + "  (" + driveLabel (drives[i]) + ")");
                    onDrive.add (p);
                }
    }
    m.addSubMenu ("Save a copy to USB / SD", saveTo, ! drives.isEmpty());
    m.addSubMenu ("Open from USB / SD", openFrom, ! onDrive.isEmpty());
    m.addSeparator();
    m.addItem (4, juce::String::fromUTF8 ("Audio & MIDI settings…"));
    m.showMenuAsync (juce::PopupMenu::Options(), [this, dirs, drives, onDrive] (int r)
    {
        juce::String err;
        if (r >= 200 && r < 200 + drives.size())
        {
            if (! engine.save (err)) { alert ("Not saved", err); return; }
            auto dest = drives[r - 200].getChildFile ("ours-blanc").getChildFile ("Projects").getChildFile (engine.projectFolder.getFileName());
            dest.deleteRecursively();
            const bool ok = dest.getParentDirectory().createDirectory() && engine.projectFolder.copyDirectoryTo (dest);
            alert (ok ? "Copied" : "Not copied",
                   ok ? "\"" + engine.projectName + "\" is on " + driveLabel (drives[r - 200]) + " in ours-blanc/Projects."
                      : "The drive may be full or read-only.");
            return;
        }
        if (r >= 300 && r < 300 + onDrive.size())
        {
            const auto src = onDrive[r - 300];
            auto dest = Engine::projectsRoot().getChildFile (src.getFileName());
            for (int i = 2; dest.exists(); ++i) dest = Engine::projectsRoot().getChildFile (src.getFileName() + " (" + juce::String (i) + ")");
            if (! src.copyDirectoryTo (dest)) { alert ("Not opened", "Could not read the song from the drive."); return; }
            closeClip();
            if (! engine.load (dest, err)) alert ("Not opened", err);
            mixer->rebuild(); refresh();
            return;
        }
        if (r == 1) { closeClip(); engine.newProject(); mixer->rebuild(); }
        else if (r == 2) { if (! engine.save (err)) alert ("Not saved", err); }
        else if (r == 3)
        {
            obui::InlineDialog::show (this, "Save as", "Song name", { "Cancel", "Save" }, [this] (int b, const juce::String& text)
            {
                if (b != 1) return;
                const auto name = juce::File::createLegalFileName (text.trim());
                if (name.isEmpty()) return;
                auto old = engine.projectFolder;
                engine.projectName = name;
                engine.projectFolder = Engine::projectsRoot().getChildFile (name);
                if (old.getChildFile ("audio").isDirectory()) old.getChildFile ("audio").copyDirectoryTo (engine.projectFolder.getChildFile ("audio"));
                juce::String e2;
                if (! engine.save (e2)) alert ("Not saved", e2);
                refresh();
            }, true, engine.projectName);
        }
        else if (r == 4)
        {
            auto sel = std::make_unique<juce::AudioDeviceSelectorComponent> (engine.deviceManager, 0, 16, 2, 2, true, false, true, false);
            showSheet ("Audio & MIDI", std::move (sel));
        }
        else if (r >= 100)
        {
            closeClip();
            if (! engine.load (dirs[r - 100], err) || err.isNotEmpty())
                alert ("Opened with problems", err);
            mixer->rebuild();
        }
        refresh();
    });
}
} // namespace obs

namespace obs
{
void MainComponent::showView (const juce::String& v)
{
    if (v == "mixer") mixerB.triggerClick();
    else if (v == "roll" && ! engine.tracks.empty() && ! engine.tracks[0]->clips.empty()) openClip (0, engine.tracks[0]->clips[0]);
    else if (v == "ob37") openInstrument (0);
    else if (v == "pb100") openInstrument (1);
    else if (v == "fm4") { engine.addTrack (TrackType::instrument, "fm4"); refresh(); openInstrument ((int) engine.tracks.size() - 1); }
}
}

namespace obs
{
void MainComponent::alert (const juce::String& title, const juce::String& message)
{
    obui::InlineDialog::show (this, title, message, { "OK" });
}

// A file browser in a sheet (JUCE's own file chooser would open a window of its own)
void MainComponent::importAudioSheet (int index)
{
    struct Browser : public juce::Component, private juce::FileBrowserListener
    {
        Browser (std::function<void (const juce::File&)> pick)
            : filter ("*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg", "*", "Audio files"),
              browser (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                       juce::File::getSpecialLocation (juce::File::userHomeDirectory), &filter, nullptr),
              onPick (std::move (pick))
        {
            addAndMakeVisible (browser);
            addAndMakeVisible (importB);
            browser.addListener (this);
            importB.onClick = [this] { if (browser.getNumSelectedFiles() > 0) onPick (browser.getSelectedFile (0)); };
        }
        void resized() override
        {
            auto r = getLocalBounds().reduced (16);
            importB.setBounds (r.removeFromBottom (44).removeFromRight (160));
            browser.setBounds (r.withTrimmedBottom (10));
        }
        void selectionChanged() override {}
        void fileClicked (const juce::File&, const juce::MouseEvent&) override {}
        void fileDoubleClicked (const juce::File& f) override { if (f.existsAsFile()) onPick (f); }
        void browserRootChanged (const juce::File&) override {}
        juce::WildcardFileFilter filter;
        juce::FileBrowserComponent browser;
        juce::TextButton importB { "Import" };
        std::function<void (const juce::File&)> onPick;
    };
    showSheet ("Import audio", std::make_unique<Browser> ([this, index] (const juce::File& f)
    {
        if (! f.existsAsFile()) return;
        engine.importAudio (index, f, std::floor (engine.position() / 4) * 4);
        closeSheet();
    }));
}
}
