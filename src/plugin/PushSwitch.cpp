#include "PushSwitch.h"

namespace ssa {
namespace {

const juce::Colour kFaceTopIdle(0xFFE9E5D9);
const juce::Colour kFaceBotIdle(0xFFC6C1AF);
const juce::Colour kFaceTopOn(0xFFF7F3E6);
const juce::Colour kFaceBotOn(0xFFDBD5C2);
const juce::Colour kBezel(0xFF0C0D11);
const juce::Colour kInk(0xFF1A1A18);
const juce::Colour kInkDim(0xFF47463F);
const juce::Colour kCaption(0xFF7D8797);
const juce::Colour kLedOn(0xFFFF4433);
const juce::Colour kLedOff(0xFF3A1714);

constexpr float kPad = 3.0f;
constexpr float kGap = 5.0f;

// Type is deliberately large: this panel is meant to read like silkscreen on a
// piece of hardware, not like a dialog.
constexpr float kCaptionFont = 13.0f;
constexpr float kLabelFont = 15.0f;

constexpr float kCaptionH = 22.0f;
constexpr float kCaptionTop = 2.0f;
constexpr float kLedTop = kCaptionTop + kCaptionH + 2.0f;
constexpr float kLedH = 13.0f;
constexpr float kButtonTop = kLedTop + kLedH + 4.0f;

// Panel glyphs: the shape of the space, or the way the edge is deformed.
void paintGlyph(juce::Graphics& g, PushSwitch::Glyph glyph, juce::Rectangle<float> area, juce::Colour ink)
{
    if (glyph == PushSwitch::Glyph::Text) return;

    g.setColour(ink);
    const auto c = area.getCentre();
    const float s = juce::jmin(area.getWidth(), area.getHeight());
    const float stroke = 1.8f;

    if (glyph == PushSwitch::Glyph::Table) {
        // A miniature of the correlation head: axis, three ticks, one bar.
        const float half = s * 0.46f;
        g.drawLine(c.x - half, c.y, c.x + half, c.y, 1.4f);
        g.drawLine(c.x, c.y - 4.0f, c.x, c.y + 4.0f, 1.6f);
        g.drawLine(c.x - half, c.y - 3.0f, c.x - half, c.y + 3.0f, 1.4f);
        g.drawLine(c.x + half, c.y - 3.0f, c.x + half, c.y + 3.0f, 1.4f);
        g.drawLine(c.x, c.y, c.x + half * 0.72f, c.y, 3.4f);
        return;
    }

    if (glyph == PushSwitch::Glyph::Curve || glyph == PushSwitch::Glyph::Kink) {
        // Trapezoid standing on its wide edge, with the top edge deformed the
        // same way the room outline is in that correlation mode.
        const float halfBottom = s * 0.48f;
        const float halfTop = s * 0.26f;
        const float top = c.y - s * 0.34f;
        const float bottom = c.y + s * 0.34f;

        juce::Path p;
        p.startNewSubPath(c.x - halfBottom, bottom);
        p.lineTo(c.x + halfBottom, bottom);
        p.lineTo(c.x + halfTop, top);
        if (glyph == PushSwitch::Glyph::Kink) {
            p.lineTo(c.x, top - 4.0f);      // sharp fold at the midpoint
        } else {
            p.quadraticTo(c.x, top - 7.5f, c.x - halfTop, top);  // smooth bow
        }
        p.closeSubPath();
        g.strokePath(p, juce::PathStrokeType(stroke, juce::PathStrokeType::mitered,
                                             juce::PathStrokeType::butt));
        return;
    }

    if (glyph == PushSwitch::Glyph::Circle) {
        const float r = s * 0.44f;
        g.drawEllipse(c.x - r, c.y - r, r * 2.0f, r * 2.0f, stroke);
        return;
    }

    if (glyph == PushSwitch::Glyph::Hexagon) {
        const float r = s * 0.48f;
        juce::Path p;
        for (int i = 0; i < 6; ++i) {
            const float a = -juce::MathConstants<float>::halfPi + static_cast<float>(i) * juce::MathConstants<float>::pi / 3.0f;
            const juce::Point<float> pt(c.x + std::cos(a) * r, c.y + std::sin(a) * r);
            if (i == 0) p.startNewSubPath(pt);
            else p.lineTo(pt);
        }
        p.closeSubPath();
        g.strokePath(p, juce::PathStrokeType(stroke, juce::PathStrokeType::mitered,
                                             juce::PathStrokeType::butt));
        return;
    }

    // Square, the default square-room mark.
    const float half = s * 0.42f;
    g.drawRect(juce::Rectangle<float>(c.x - half, c.y - half, half * 2.0f, half * 2.0f), stroke);
}

} // namespace

void PushSwitch::configure(juce::String caption, juce::StringArray labels, int initialIndex)
{
    m_caption = std::move(caption);
    m_labels = std::move(labels);
    m_index = juce::jlimit(0, juce::jmax(0, m_labels.size() - 1), initialIndex);
    setMouseCursor(juce::MouseCursor::PointingHandCursor);
    repaint();
}

void PushSwitch::setGlyphs(std::vector<Glyph> glyphs)
{
    m_glyphs = std::move(glyphs);
    repaint();
}

void PushSwitch::setIndex(int newIndex, bool sendNotification)
{
    const int clamped = juce::jlimit(0, juce::jmax(0, m_labels.size() - 1), newIndex);
    if (clamped == m_index) return;

    m_index = clamped;
    repaint();
    if (sendNotification && m_onChange)
        m_onChange(m_index);
}

juce::Rectangle<float> PushSwitch::captionArea() const
{
    // TextLayout clips glyphs to the rectangle it is given, so this has to be
    // taller than the cap height or the top of the CJK glyphs gets shaved off.
    auto r = getLocalBounds().toFloat();
    r.removeFromTop(kCaptionTop);
    return r.removeFromTop(kCaptionH);
}

juce::Rectangle<float> PushSwitch::ledStripArea() const
{
    auto r = getLocalBounds().toFloat();
    r.removeFromTop(kLedTop);
    return r.removeFromTop(kLedH).reduced(kPad, 0.0f);
}

juce::Rectangle<float> PushSwitch::buttonArea(int index) const
{
    const int n = juce::jmax(1, m_labels.size());
    auto r = getLocalBounds().toFloat();
    r.removeFromTop(kButtonTop);   // caption + LED strip
    r = r.reduced(kPad, 0.0f);
    r.removeFromBottom(4.0f);

    const float w = (r.getWidth() - kGap * static_cast<float>(n - 1)) / static_cast<float>(n);
    return juce::Rectangle<float>(r.getX() + static_cast<float>(index) * (w + kGap), r.getY(), w, r.getHeight());
}

void PushSwitch::paint(juce::Graphics& g)
{
    const int n = juce::jmax(1, m_labels.size());

    // Engraved group caption.
    auto cap = captionArea();
    g.setColour(kCaption);
    g.setFont(juce::FontOptions(kCaptionFont, juce::Font::bold));
    g.drawText(m_caption, cap, juce::Justification::centredLeft, false);

    // Recessed LED strip.
    const auto strip = ledStripArea();
    g.setColour(kBezel);
    g.fillRoundedRectangle(strip, 2.0f);
    g.setColour(juce::Colours::black.withAlpha(0.9f));
    g.drawRoundedRectangle(strip, 2.0f, 1.0f);
    g.setColour(juce::Colours::white.withAlpha(0.04f));
    g.drawLine(strip.getX() + 2.0f, strip.getY() + 0.8f, strip.getRight() - 2.0f, strip.getY() + 0.8f, 0.8f);

    for (int i = 0; i < n; ++i) {
        const auto b = buttonArea(i);
        const auto c = juce::Point<float>(b.getCentreX(), strip.getCentreY());
        const bool on = (i == m_index);
        if (on) {
            // Glow halo, then the hot core.
            g.setColour(kLedOn.withAlpha(0.22f));
            g.fillEllipse(c.x - 7.0f, c.y - 7.0f, 14.0f, 14.0f);
            g.setColour(kLedOn);
            g.fillEllipse(c.x - 3.4f, c.y - 3.4f, 6.8f, 6.8f);
            g.setColour(juce::Colours::white.withAlpha(0.85f));
            g.fillEllipse(c.x - 1.4f, c.y - 2.2f, 2.2f, 2.2f);
        } else {
            g.setColour(kLedOff);
            g.fillEllipse(c.x - 3.2f, c.y - 3.2f, 6.4f, 6.4f);
            g.setColour(juce::Colours::black.withAlpha(0.5f));
            g.drawEllipse(c.x - 3.2f, c.y - 3.2f, 6.4f, 6.4f, 0.6f);
        }
    }

    // Button caps.
    for (int i = 0; i < n; ++i) {
        auto b = buttonArea(i);
        const bool on = (i == m_index);
        const bool down = (i == m_pressed);
        const bool hover = (i == m_hover);

        if (down) b = b.translated(0.0f, 1.0f);

        juce::ColourGradient face(on ? kFaceTopOn : kFaceTopIdle, b.getCentreX(), b.getY(),
                                  on ? kFaceBotOn : kFaceBotIdle, b.getCentreX(), b.getBottom(), false);
        g.setGradientFill(face);
        g.fillRoundedRectangle(b, 3.0f);

        // Bezel shadow, then the lit top lip of a domed cap.
        g.setColour(juce::Colours::black.withAlpha(down ? 0.75f : 0.55f));
        g.drawRoundedRectangle(b.expanded(0.6f), 3.4f, 1.6f);
        if (!down) {
            g.setColour(juce::Colours::white.withAlpha(hover ? 0.75f : 0.55f));
            g.drawLine(b.getX() + 2.5f, b.getY() + 1.2f, b.getRight() - 2.5f, b.getY() + 1.2f, 1.0f);
            g.setColour(juce::Colours::black.withAlpha(0.16f));
            g.drawLine(b.getX() + 2.5f, b.getBottom() - 1.4f, b.getRight() - 2.5f, b.getBottom() - 1.4f, 1.0f);
        } else {
            g.setColour(juce::Colours::black.withAlpha(0.22f));
            g.fillRoundedRectangle(b.reduced(1.0f).removeFromTop(5.0f), 2.0f);
        }

        // Printed label.
        // Printed label, or its engraved glyph.
        const bool hasGlyph = i < static_cast<int>(m_glyphs.size()) && m_glyphs[static_cast<size_t>(i)] != Glyph::Text;
        if (hasGlyph) {
            auto iconArea = b.reduced(6.0f, 4.0f);
            const float side = juce::jmin(iconArea.getWidth(), iconArea.getHeight());
            iconArea = iconArea.withSizeKeepingCentre(side, side);
            paintGlyph(g, m_glyphs[static_cast<size_t>(i)], iconArea, on ? kInk : kInkDim);
        } else {
            g.setColour(on ? kInk : kInkDim);
            g.setFont(juce::FontOptions(kLabelFont, juce::Font::bold));
            g.drawText(m_labels[i], b.reduced(2.0f, 0.0f), juce::Justification::centred, false);
        }
    }
}

int PushSwitch::hitTest(float x, float y) const
{
    for (int i = 0; i < juce::jmax(1, m_labels.size()); ++i)
        if (buttonArea(i).expanded(0.0f, 2.0f).contains(x, y))
            return i;
    return -1;
}

void PushSwitch::mouseDown(const juce::MouseEvent& e)
{
    m_pressed = hitTest(e.position.x, e.position.y);
    repaint();
}

void PushSwitch::mouseDrag(const juce::MouseEvent& e)
{
    const int h = hitTest(e.position.x, e.position.y);
    if (h != m_hover) {
        m_hover = h;
        repaint();
    }
}

void PushSwitch::mouseUp(const juce::MouseEvent& e)
{
    const int i = hitTest(e.position.x, e.position.y);
    const bool wasPressedHere = (i >= 0 && i == m_pressed);
    m_pressed = -1;
    repaint();
    if (wasPressedHere)
        setIndex(i, true);
}

void PushSwitch::mouseExit(const juce::MouseEvent&)
{
    m_hover = -1;
    m_pressed = -1;
    repaint();
}

} // namespace ssa
