#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <vector>

namespace ssa {

// A bank of vintage panel push buttons with simulated LEDs.
//
// Ivory, slightly domed caps with engraved labels sit on a black bezel; above
// them a recessed strip carries one red LED per button, lit for the selected
// position. This mirrors the look of mid-century broadcast outboard gear and
// replaces the flat text buttons (and the earlier lever switches).
class PushSwitch : public juce::Component,
                   public juce::SettableTooltipClient
{
public:
    // Engraved glyphs, drawn on the cap instead of a word. A cap can carry
    // either text or one of these.
    enum class Glyph { Text, Square, Circle, Hexagon, Curve, Kink, Table };

    PushSwitch() = default;
    ~PushSwitch() override = default;

    // `caption` is engraved above the LED strip, `labels` are printed on the
    // button caps, left to right.
    void configure(juce::String caption, juce::StringArray labels, int initialIndex = 0);

    // One glyph per cap; Text entries fall back to the label.
    void setGlyphs(std::vector<Glyph> glyphs);

    void onIndexChange(std::function<void(int)> callback) { m_onChange = std::move(callback); }

    int getIndex() const noexcept { return m_index; }
    void setIndex(int newIndex, bool sendNotification);

    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseExit(const juce::MouseEvent&) override;

private:
    int hitTest(float x, float y) const;
    juce::Rectangle<float> buttonArea(int index) const;
    juce::Rectangle<float> ledStripArea() const;
    juce::Rectangle<float> captionArea() const;

    juce::String m_caption;
    juce::StringArray m_labels;
    std::vector<Glyph> m_glyphs;
    int m_index = 0;
    int m_pressed = -1;
    int m_hover = -1;
    std::function<void(int)> m_onChange;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PushSwitch)
};

} // namespace ssa
