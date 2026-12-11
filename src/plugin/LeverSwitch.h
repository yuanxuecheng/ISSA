#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

namespace ssa {

// A vintage panel lever switch.
//
// Bakelite body, engraved labels along the bottom and a brass lever that tilts
// to the selected position. It replaces flat text buttons everywhere in the UI
// so the plug-in reads like a piece of mid-century outboard gear.
class LeverSwitch : public juce::Component,
                    public juce::SettableTooltipClient,
                    private juce::Timer
{
public:
    LeverSwitch();
    ~LeverSwitch() override = default;

    // `labels` is engraved under the lever, left to right.
    void configure(juce::StringArray labels, int initialIndex = 0);

    void onIndexChange(std::function<void(int)> callback) { m_onChange = std::move(callback); }

    int getIndex() const noexcept { return m_index; }
    void setIndex(int newIndex, bool sendNotification);

    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;

private:
    void timerCallback() override;
    void pickFromX(float x);
    float angleFor(int index) const;
    juce::Rectangle<float> dialArea() const;
    juce::Rectangle<float> labelArea() const;

    juce::StringArray m_labels;
    int m_index = 0;
    float m_angle = 0.0f;        // current lever tilt, radians
    float m_targetAngle = 0.0f;
    std::function<void(int)> m_onChange;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LeverSwitch)
};

} // namespace ssa
