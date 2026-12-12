#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <memory>

namespace ssa {

// Small engraved "?" badge that opens the built-in manual. Sits under the ISA
// lockup, inside the plate's logo column, so it never competes with the eight
// selector caps for width.
class HelpGlyphButton : public juce::Button
{
public:
    HelpGlyphButton();
    void paintButton(juce::Graphics&, bool shouldDrawButtonAsHighlighted,
                     bool shouldDrawButtonAsDown) override;
};

// Full-editor overlay holding the manual. Scrolls, closes on Esc, the x badge or
// a click on the scrim outside the card.
class HelpPanel : public juce::Component
{
public:
    HelpPanel();

    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent&) override;
    bool keyPressed(const juce::KeyPress&) override;
    void visibilityChanged() override;

    void grabFocus();

    std::function<void()> onClose;

private:
    juce::TextEditor m_body;
    std::unique_ptr<juce::Button> m_close;
    juce::Rectangle<int> m_card;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HelpPanel)
};

} // namespace ssa
