#include "LeverSwitch.h"

#include <cmath>

namespace ssa {
namespace {

const juce::Colour kBodyTop(0xFF2B2F38);
const juce::Colour kBodyBottom(0xFF14161C);
const juce::Colour kEdge(0xFF0B0C10);
const juce::Colour kSlot(0xFF07080B);
const juce::Colour kSteel(0xFFCBD1DA);
const juce::Colour kSteelDark(0xFF5C636E);
const juce::Colour kBrass(0xFFC9A227);
const juce::Colour kBrassDark(0xFF6F5716);
const juce::Colour kEngrave(0xFF6B7688);
const juce::Colour kAmber(0xFFE8C24A);

constexpr float kPi = 3.14159265358979323846f;

} // namespace

LeverSwitch::LeverSwitch()
{
    setInterceptsMouseClicks(true, false);
    setMouseCursor(juce::MouseCursor::PointingHandCursor);
}

void LeverSwitch::configure(juce::StringArray labels, int initialIndex)
{
    m_labels = std::move(labels);
    m_index = juce::jlimit(0, juce::jmax(0, m_labels.size() - 1), initialIndex);
    m_angle = angleFor(m_index);
    m_targetAngle = m_angle;
    repaint();
}

float LeverSwitch::angleFor(int index) const
{
    const int n = juce::jmax(1, m_labels.size());
    if (n == 1) return 0.0f;

    // Two positions swing wider, like a real toggle; more positions fan out
    // into a small selector arc.
    const float spread = (n == 2) ? 0.40f : 0.46f;
    const float t = (static_cast<float>(index) / static_cast<float>(n - 1)) * 2.0f - 1.0f;
    return t * spread;
}

void LeverSwitch::setIndex(int newIndex, bool sendNotification)
{
    const int clamped = juce::jlimit(0, juce::jmax(0, m_labels.size() - 1), newIndex);
    if (clamped == m_index) {
        m_targetAngle = angleFor(clamped);
        repaint();
        return;
    }

    m_index = clamped;
    m_targetAngle = angleFor(m_index);
    startTimerHz(60);
    repaint();

    if (sendNotification && m_onChange)
        m_onChange(m_index);
}

void LeverSwitch::timerCallback()
{
    const float delta = m_targetAngle - m_angle;
    if (std::abs(delta) < 0.01f) {
        m_angle = m_targetAngle;
        stopTimer();
    } else {
        m_angle += delta * 0.35f;
    }
    repaint();
}

juce::Rectangle<float> LeverSwitch::dialArea() const
{
    auto r = getLocalBounds().toFloat().reduced(5.0f, 4.0f);
    return r.removeFromTop(r.getHeight() - 17.0f);
}

juce::Rectangle<float> LeverSwitch::labelArea() const
{
    auto r = getLocalBounds().toFloat().reduced(2.0f, 0.0f);
    return r.removeFromBottom(15.0f);
}

void LeverSwitch::paint(juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced(0.5f);

    // Bakelite body.
    juce::ColourGradient body(kBodyTop, r.getCentreX(), r.getY(),
                              kBodyBottom, r.getCentreX(), r.getBottom(), false);
    g.setGradientFill(body);
    g.fillRoundedRectangle(r, 4.5f);
    g.setColour(kEdge);
    g.drawRoundedRectangle(r, 4.5f, 1.2f);

    // Raised lip: light on top, dark underneath.
    g.setColour(juce::Colours::white.withAlpha(0.06f));
    g.drawLine(r.getX() + 5.0f, r.getY() + 1.2f, r.getRight() - 5.0f, r.getY() + 1.2f, 1.0f);
    g.setColour(juce::Colours::black.withAlpha(0.45f));
    g.drawLine(r.getX() + 5.0f, r.getBottom() - 1.2f, r.getRight() - 5.0f, r.getBottom() - 1.2f, 1.0f);

    const auto dial = dialArea();
    const auto pivot = juce::Point<float>(dial.getCentreX(), dial.getBottom() - 3.0f);
    const float length = dial.getHeight() * 0.78f;

    // Recessed socket boss at the pivot, plus a shallow well the lever sits in.
    const float bossR = 11.0f;
    g.setColour(kSlot);
    g.fillEllipse(pivot.x - bossR, pivot.y - bossR, bossR * 2.0f, bossR * 2.0f);
    g.setColour(juce::Colours::black.withAlpha(0.55f));
    g.drawEllipse(pivot.x - bossR, pivot.y - bossR, bossR * 2.0f, bossR * 2.0f, 1.0f);

    const int n = juce::jmax(1, m_labels.size());

    // Scale arc joining the positions, like the engraved scale of a real switch.
    if (n > 1) {
        juce::Path arc;
        const float start = -kPi * 0.5f + angleFor(0) - 0.12f;
        const float end = -kPi * 0.5f + angleFor(n - 1) + 0.12f;
        arc.addCentredArc(pivot.x, pivot.y, length + 3.0f, length + 3.0f, 0.0f, start, end, true);
        g.setColour(kEngrave.withAlpha(0.45f));
        g.strokePath(arc, juce::PathStrokeType(0.9f));
    }

    // Position ticks along the arc.
    for (int i = 0; i < n; ++i) {
        const float a = angleFor(i);
        const auto p = juce::Point<float>(pivot.x + std::sin(a) * (length + 3.0f),
                                          pivot.y - std::cos(a) * (length + 3.0f));
        g.setColour(i == m_index ? kAmber.withAlpha(0.85f) : kEngrave.withAlpha(0.5f));
        g.fillEllipse(p.x - 1.5f, p.y - 1.5f, 3.0f, 3.0f);
    }

    // Lever: dark shaft with a lit steel edge, then the ball handle.
    const auto tip = juce::Point<float>(pivot.x + std::sin(m_angle) * length,
                                        pivot.y - std::cos(m_angle) * length);
    g.setColour(juce::Colours::black.withAlpha(0.55f));
    g.drawLine(pivot.x + 1.0f, pivot.y + 1.0f, tip.x + 1.0f, tip.y + 1.0f, 5.5f);
    g.setColour(kSteelDark);
    g.drawLine(pivot.x, pivot.y, tip.x, tip.y, 5.0f);
    g.setColour(kSteel);
    g.drawLine(pivot.x, pivot.y, tip.x, tip.y, 2.2f);

    // Ball handle with a specular dot.
    juce::ColourGradient ball(juce::Colours::white.withAlpha(0.95f), tip.x - 2.0f, tip.y - 3.0f,
                              juce::Colour(0xFF7E858F), tip.x + 3.0f, tip.y + 4.0f, true);
    g.setGradientFill(ball);
    g.fillEllipse(tip.x - 6.0f, tip.y - 6.0f, 12.0f, 12.0f);
    g.setColour(juce::Colours::black.withAlpha(0.5f));
    g.drawEllipse(tip.x - 6.0f, tip.y - 6.0f, 12.0f, 12.0f, 1.0f);

    // Brass pivot boss.
    juce::ColourGradient boss(kBrass.brighter(0.35f), pivot.x - 2.0f, pivot.y - 3.0f,
                              kBrassDark, pivot.x + 3.0f, pivot.y + 3.0f, true);
    g.setGradientFill(boss);
    g.fillEllipse(pivot.x - 4.5f, pivot.y - 4.5f, 9.0f, 9.0f);
    g.setColour(juce::Colours::black.withAlpha(0.45f));
    g.drawEllipse(pivot.x - 4.5f, pivot.y - 4.5f, 9.0f, 9.0f, 0.8f);

    // Engraved labels: the selected one lights up warm, like a lit legend.
    const auto labels = labelArea();
    const float cell = labels.getWidth() / static_cast<float>(n);
    g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
    for (int i = 0; i < n; ++i) {
        auto cellArea = juce::Rectangle<float>(labels.getX() + cell * static_cast<float>(i),
                                               labels.getY(), cell, labels.getHeight());
        g.setColour(i == m_index ? kAmber : kEngrave);
        g.drawText(m_labels[i], cellArea, juce::Justification::centred, false);
    }

    // Warm underline under the active legend.
    const float cx = labels.getX() + cell * (static_cast<float>(m_index) + 0.5f);
    g.setColour(kAmber.withAlpha(0.75f));
    g.fillRect(cx - cell * 0.28f, labels.getY() + labels.getHeight() - 1.0f, cell * 0.56f, 1.2f);
}

void LeverSwitch::pickFromX(float x)
{
    const int n = juce::jmax(1, m_labels.size());
    const auto dial = dialArea();
    const float t = (x - dial.getX()) / juce::jmax(1.0f, dial.getWidth());
    const int idx = juce::jlimit(0, n - 1, static_cast<int>(std::floor(t * static_cast<float>(n))));
    setIndex(idx, true);
}

void LeverSwitch::mouseDown(const juce::MouseEvent& e)
{
    pickFromX(e.position.x);
}

void LeverSwitch::mouseDrag(const juce::MouseEvent& e)
{
    // Dragging across the switch drags the lever along with it.
    pickFromX(e.position.x);
}

} // namespace ssa
