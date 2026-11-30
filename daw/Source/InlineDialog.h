// A dialog drawn inside an existing component (HIG-style alert card over a dimmed backdrop).
// ours-blanc Studio runs full screen in a kiosk compositor, where every extra top-level window (JUCE's AlertWindow
// always makes one) can be stretched, hidden behind the main window, or even crash the compositor's X bridge.
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace obui
{
class InlineDialog : public juce::Component
{
public:
    // buttons: left to right; the last one is the default (Return). done (index of the button, text field).
    static void show (juce::Component* host, const juce::String& title, const juce::String& message,
                      const juce::StringArray& buttons, std::function<void (int, const juce::String&)> done = {},
                      bool withTextField = false, const juce::String& initialText = {})
    {
        if (host == nullptr) return;
        auto* d = new InlineDialog (title, message, buttons, std::move (done), withTextField, initialText);
        host->addAndMakeVisible (d);
        d->setBounds (host->getLocalBounds());
        d->toFront (true);
        if (d->field != nullptr) d->field->grabKeyboardFocus();
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colours::black.withAlpha (0.45f));
        const auto c = card().toFloat();
        g.setColour (juce::Colour (0xff2c2c2e));
        g.fillRoundedRectangle (c, 14.0f);
        g.setColour (juce::Colours::white);
        g.setFont (juce::FontOptions (19.0f, juce::Font::bold));
        g.drawFittedText (title, card().reduced (20).removeFromTop (28), juce::Justification::centred, 1);
        g.setColour (juce::Colour (0xffebebf5).withAlpha (0.75f));
        g.setFont (juce::FontOptions (15.0f));
        g.drawFittedText (message, card().reduced (20).withTrimmedTop (34).removeFromTop (messageHeight()), juce::Justification::centredTop, 6);
    }

    void resized() override
    {
        auto c = card().reduced (20);
        c.removeFromTop (34 + messageHeight() + 8);
        if (field != nullptr) field->setBounds (c.removeFromTop (40));
        auto row = card().reduced (20).removeFromBottom (44);
        const int w = juce::jmin (160, (row.getWidth() - 10 * (buttons.size() - 1)) / juce::jmax (1, buttons.size()));
        for (int i = buttons.size(); --i >= 0;)
        {
            buttons[i]->setBounds (row.removeFromRight (w));
            row.removeFromRight (10);
        }
    }

    void mouseDown (const juce::MouseEvent&) override {}   // (the backdrop takes the taps)

    bool keyPressed (const juce::KeyPress& k) override
    {
        if (k == juce::KeyPress::returnKey) { finish (buttons.size() - 1); return true; }
        if (k == juce::KeyPress::escapeKey && buttons.size() > 1) { finish (0); return true; }
        return true;
    }

private:
    InlineDialog (const juce::String& t, const juce::String& m, const juce::StringArray& names,
                  std::function<void (int, const juce::String&)> cb, bool withText, const juce::String& initial)
        : title (t), message (m), done (std::move (cb))
    {
        setWantsKeyboardFocus (true);
        for (int i = 0; i < names.size(); ++i)
        {
            auto* b = buttons.add (new juce::TextButton (names[i]));
            if (i == names.size() - 1) b->setColour (juce::TextButton::buttonColourId, juce::Colour (0xff0a84ff));
            b->onClick = [this, i] { finish (i); };
            addAndMakeVisible (b);
        }
        if (withText)
        {
            field = std::make_unique<juce::TextEditor>();
            field->setText (initial, false);
            field->setFont (juce::FontOptions (17.0f));
            field->setIndents (10, 10);
            field->onReturnKey = [this] { finish (buttons.size() - 1); };
            addAndMakeVisible (*field);
        }
    }

    int messageHeight() const { return message.isEmpty() ? 0 : juce::jmin (120, 22 * (1 + message.length() / 46)); }

    juce::Rectangle<int> card() const
    {
        const int h = 20 + 34 + messageHeight() + (field != nullptr ? 48 : 0) + 12 + 44 + 20;
        return getLocalBounds().withSizeKeepingCentre (juce::jmin (440, getWidth() - 40), h);
    }

    void finish (int index)
    {
        if (finished) return;
        finished = true;
        const auto text = field != nullptr ? field->getText() : juce::String();
        auto cb = std::move (done);
        setVisible (false);
        juce::Component::SafePointer<InlineDialog> self (this);
        juce::MessageManager::callAsync ([self] { delete self.getComponent(); });
        if (cb) cb (index, text);
    }

    juce::String title, message;
    std::function<void (int, const juce::String&)> done;
    juce::OwnedArray<juce::TextButton> buttons;
    std::unique_ptr<juce::TextEditor> field;
    bool finished = false;
};
} // namespace obui
