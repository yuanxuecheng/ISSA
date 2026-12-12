#include "PluginEditor.h"

#include <algorithm>
#include <cmath>

namespace ssa {
namespace {

const juce::Colour kBackground(0xFF090A10);
const juce::Colour kPanel(0xFF101320);
const juce::Colour kGrid(0xFF1C2232);
const juce::Colour kText(0xFFBEC6D4);
const juce::Colour kTextDim(0xFF6B7688);
const juce::Colour kMiddle(0xFF2ED3C6);
const juce::Colour kTop(0xFFF2994A);
const juce::Colour kAccent(0xFF3A4356);
const juce::Colour kRoof(0xFFE8C24A);
const juce::Colour kPlateHi(0xFF333843);
const juce::Colour kPlateLo(0xFF1B1E26);

// Header control strip geometry, shared by resized() and drawHeader().
constexpr int kHeaderHeight = 108;
constexpr int kSwitchHeight = 80;
constexpr int kSwitchGap = 12;
constexpr int kPlateInset = 10;
constexpr int kLedHeight = 50;
// PushSwitch's own inner metrics, needed here so all eight caps come out the
// same width: 3 px side padding and 5 px between caps inside a bank.
constexpr int kCapPad = 3;
constexpr int kCapGap = 5;

// Visualisation area: everything under the header, inside the canvas card, with
// the LED readout window taken off the foot. The square room (and therefore the
// control plate) is sized from this rectangle.
juce::Rectangle<int> visAreaFor(juce::Rectangle<int> editorBounds)
{
    auto area = editorBounds.withTrimmedTop(kHeaderHeight);
    auto canvas = area.reduced(10);
    auto vis = canvas.reduced(10);
    vis.removeFromBottom(kLedHeight);
    return vis;
}

// Wall-to-wall width of the square room, so the control plate can match it.
float squareRoomSpan(juce::Rectangle<int> visBounds)
{
    auto inner = visBounds.reduced(16);
    const float scale = static_cast<float>(std::min(inner.getWidth(), inner.getHeight())) * 0.48f;
    return 2.0f * scale * 1.06f;
}

// Plate plus its three bank rectangles, all derived from the room width. The
// strip is split 35 / 35 / 30 so the two icon banks stay visually equal.
struct ControlStrip
{
    juce::Rectangle<float> plate;
    juce::Rectangle<float> logo;      // lockup in the plate's top-left corner
    juce::Rectangle<int> space, corr, cal;
};

// Width reserved inside the plate for the ISA lockup. The product name is set
// one word per line, which keeps the mark narrow and leaves the rest to the
// buttons.
constexpr int kLogoWidth = 66;

ControlStrip controlStripFor(juce::Rectangle<int> editorBounds)
{
    auto header = editorBounds.withTrimmedTop(0).withHeight(kHeaderHeight);
    const float span = squareRoomSpan(visAreaFor(editorBounds));
    // Matches the room, but stops growing once the caps would look stretched on
    // a very large window.
    const float plateW = juce::jlimit(320.0f, 560.0f, span);
    const auto plate = juce::Rectangle<float>(
        static_cast<float>(editorBounds.getCentreX()) - plateW * 0.5f,
        static_cast<float>(header.getCentreY() - kSwitchHeight / 2 - 6),
        plateW, static_cast<float>(kSwitchHeight + 12));

    auto strip = plate.reduced(static_cast<float>(kPlateInset), 6.0f).toNearestInt();

    ControlStrip s;
    s.plate = plate;
    s.logo = strip.removeFromLeft(kLogoWidth).toFloat();
    strip.removeFromLeft(kSwitchGap);

    // One cap width for all eight keys: a square cap is the height the button
    // row ends up with, so everything on the right reads as an even grid.
    const int capH = kSwitchHeight - 43 - 4;
    const int innerGaps = kCapGap * 6;          // 2 per bank
    const int pads = kCapPad * 6;               // 2 sides per bank
    int capW = (strip.getWidth() - innerGaps - pads - kSwitchGap * 2) / 8;
    capW = juce::jlimit(24, capH, capW);

    const int spaceW = 3 * capW + kCapGap * 2 + kCapPad * 2;
    const int corrW = spaceW;
    const int calW = 2 * capW + kCapGap + kCapPad * 2;

    // Whatever rounding is left over becomes extra air between the banks, so
    // the caps themselves stay identical.
    const int gapEach = (strip.getWidth() - spaceW - corrW - calW) / 2;

    s.space = strip.removeFromLeft(spaceW);
    strip.removeFromLeft(gapEach);
    s.corr = strip.removeFromLeft(corrW);
    strip.removeFromLeft(gapEach);
    s.cal = strip.removeFromLeft(juce::jmin(calW, strip.getWidth()));
    return s;
}

constexpr float kPi = 3.14159265358979323846f;

// juce::String (const char*) decodes with CharPointer_ASCII, i.e. one byte per
// character, so every non-ASCII literal has to be declared as UTF-8 explicitly
// or the Chinese labels come out as mojibake ("中层" -> "ä¸­å±").
juce::String utf8 (const char* text) { return juce::String::fromUTF8 (text); }

juce::String dbText(float db) {
    if (db <= -100.0f) return "-inf";
    return juce::String(db, 1);
}

juce::String channelLabel(const PlacedChannel& ch) {
    // Below -60 dB the number is noise-floor chatter; the channel id alone is
    // enough, and it keeps the ring from turning into a wall of text.
    if (ch.spl <= -60.0f) return juce::String(ch.id);
    return juce::String(ch.id) + "  " + dbText(ch.spl);
}

// Colour scale for an inter-channel correlation value: red on the fully
// anti-phase side, through yellow and a white zero zone, to green (and a paler
// green at the very top) on the fully in-phase side.
juce::Colour correlationColour(float c) {
    if (c >= 0.75f)  return juce::Colour(0xFF9EE8B4);   // 浅绿
    if (c >= 0.10f)  return juce::Colour(0xFF3FBF6B);   // 绿
    if (c > -0.10f)  return juce::Colour(0xFFF2F4F8);   // 白
    if (c > -0.75f)  return juce::Colour(0xFFE8C24A);   // 黄
    return juce::Colour(0xFFE06C6C);                    // 红
}

} // namespace

PluginEditor::PluginEditor(PluginProcessor& p)
    : AudioProcessorEditor(&p), m_processor(p)
{
    setSize(760, 680);
    setResizable(true, true);
    setResizeLimits(720, 600, 1920, 1200);

    const char* names[3] = { "方角房", "极坐标", "多边形" };
    juce::StringArray spaceLabels;
    for (auto* n : names) spaceLabels.add(utf8(n));
    m_spaceSwitch.configure(utf8("形状"), spaceLabels, static_cast<int>(m_spaceMode));
    m_spaceSwitch.setGlyphs({ PushSwitch::Glyph::Square, PushSwitch::Glyph::Circle,
                              PushSwitch::Glyph::Hexagon });
    m_spaceSwitch.onIndexChange([this](int i) { setSpaceMode(static_cast<SpaceMode>(i)); });
    m_spaceSwitch.setTooltip(utf8("空间形态：方角房 / 极坐标 / 多边形"));
    addAndMakeVisible(m_spaceSwitch);

    juce::StringArray corrLabels;
    corrLabels.add(utf8("曲线"));
    corrLabels.add(utf8("折线"));
    corrLabels.add(utf8("独立"));
    m_corrSwitch.configure(utf8("相关性"), corrLabels, static_cast<int>(m_corrMode));
    m_corrSwitch.setGlyphs({ PushSwitch::Glyph::Curve, PushSwitch::Glyph::Kink,
                             PushSwitch::Glyph::Table });
    m_corrSwitch.onIndexChange([this](int i) {
        m_corrMode = static_cast<CorrelationMode>(i);
        repaint();
    });
    m_corrSwitch.setTooltip(utf8("相邻声道相关性的呈现方式"));
    addAndMakeVisible(m_corrSwitch);

    juce::StringArray calLabels;
    calLabels.add("-18");
    calLabels.add("-20");
    m_calSwitch.configure(utf8("校准电平"), calLabels, m_calDb == -18 ? 0 : 1);
    m_calSwitch.onIndexChange([this](int i) {
        m_calDb = (i == 0) ? -18 : -20;
        repaint();
    });
    m_calSwitch.setTooltip(utf8("校准电平参考线：左 -18 dBFS，右 -20 dBFS"));
    addAndMakeVisible(m_calSwitch);

    // Manual: a small badge under the ISA mark opens a full-editor overlay.
    m_helpButton.onClick = [this] { showHelp(true); };
    addAndMakeVisible(m_helpButton);

    m_helpPanel.setVisible(false);
    m_helpPanel.onClose = [this] { showHelp(false); };
    addChildComponent(m_helpPanel);

    m_configSnap = m_processor.getChannelConfigCopy();
    m_processor.tryGetSnapshot(m_middleSnap, m_topSnap);

    startTimerHz(30);
}

PluginEditor::~PluginEditor() = default;

void PluginEditor::timerCallback()
{
    // Copy out of the processor under its spin lock; if the audio thread is
    // mid-publish we simply keep the previous frame and redraw that.
    if (m_processor.tryGetSnapshot(m_middleSnap, m_topSnap) == false) {
        repaint();
        return;
    }

    m_configSnap = m_processor.getChannelConfigCopy();
    updateSmoothing();
    repaint();
}

bool PluginEditor::keyPressed(const juce::KeyPress& key)
{
    const auto c = key.getTextCharacter();
    if (c >= '1' && c <= '3') {
        setSpaceMode(static_cast<SpaceMode>(c - '1'));
        return true;
    }
    return false;
}

void PluginEditor::setSpaceMode(SpaceMode mode)
{
    m_spaceMode = mode;
    syncModeButtons();
    repaint();
}

void PluginEditor::syncModeButtons()
{
    m_spaceSwitch.setIndex(static_cast<int>(m_spaceMode), false);
}

void PluginEditor::cycleCorrelationMode()
{
    m_corrMode = static_cast<CorrelationMode>((static_cast<int>(m_corrMode) + 1) % 3);
    syncCorrButton();
    repaint();
}

void PluginEditor::syncCorrButton()
{
    m_corrSwitch.setIndex(static_cast<int>(m_corrMode), false);
}

void PluginEditor::cycleCalibration()
{
    m_calDb = (m_calDb == -18) ? -20 : -18;
    syncCalButton();
    repaint();
}

void PluginEditor::syncCalButton()
{
    m_calSwitch.setIndex(m_calDb == -18 ? 0 : 1, false);
}

void PluginEditor::updateSmoothing()
{
    auto step = [](const SpatialData2D& raw, SmoothedLayer& state) {
        if (state.level.size() != raw.channelVectors.size())
            state.level.assign(raw.channelVectors.size(), 0.0f);

        for (size_t i = 0; i < state.level.size(); ++i) {
            const float target = juce::jlimit(0.0f, 1.0f, raw.channelVectors[i].radius);
            const float coeff = (target > state.level[i]) ? 0.55f : 0.10f;
            state.level[i] += (target - state.level[i]) * coeff;
        }
    };

    step(m_middleSnap, m_middleSmoothing);
    step(m_topSnap, m_topSmoothing);
}

void PluginEditor::applySmoothing(SpatialData2D& data, const SmoothedLayer& state)
{
    if (state.level.size() != data.channelVectors.size()) return;
    for (size_t i = 0; i < state.level.size(); ++i)
        data.channelVectors[i].radius = state.level[i];
}

void PluginEditor::resized()
{
    // All three control banks live on one plate sized to the room's width.
    const auto strip = controlStripFor(getLocalBounds());
    m_spaceSwitch.setBounds(strip.space);
    m_corrSwitch.setBounds(strip.corr);
    m_calSwitch.setBounds(strip.cal);

    // The badge sits in the empty right half of the product-name lines, hard
    // against the bottom of the logo column, so it adds no width and no row.
    constexpr int badge = 16;
    auto logo = strip.logo.toNearestInt();
    m_helpButton.setBounds(logo.getRight() - badge - 2,
                           logo.getBottom() - badge - 1, badge, badge);

    m_helpPanel.setBounds(getLocalBounds());
}

void PluginEditor::showHelp(bool shouldShow)
{
    m_helpPanel.setVisible(shouldShow);
    if (shouldShow)
    {
        m_helpPanel.setBounds(getLocalBounds());
        m_helpPanel.toFront(true);
        m_helpPanel.grabFocus();
    }
    else
    {
        grabKeyboardFocus();
    }
}

// ============================================================================
// Header / footer chrome
// ============================================================================
void PluginEditor::drawHeader(juce::Graphics& g, juce::Rectangle<int> bounds)
{
    // `bounds` is the whole editor; the plate is derived from the room below it.
    const auto strip = controlStripFor(bounds);
    auto plate = strip.plate;

    juce::ColourGradient metal(kPlateHi, plate.getX(), plate.getY(),
                               kPlateLo, plate.getX(), plate.getBottom(), false);
    g.setGradientFill(metal);
    g.fillRoundedRectangle(plate, 5.0f);
    g.setColour(juce::Colours::black.withAlpha(0.55f));
    g.drawRoundedRectangle(plate, 5.0f, 1.2f);
    g.setColour(juce::Colours::white.withAlpha(0.05f));
    g.drawLine(plate.getX() + 5.0f, plate.getY() + 1.0f, plate.getRight() - 5.0f, plate.getY() + 1.0f, 1.0f);

    // Four slotted screws, one per corner.
    const float screwR = 2.4f;
    const juce::Point<float> screws[4] = {
        { plate.getX() + 5.5f, plate.getY() + 5.5f },
        { plate.getRight() - 5.5f, plate.getY() + 5.5f },
        { plate.getX() + 5.5f, plate.getBottom() - 5.5f },
        { plate.getRight() - 5.5f, plate.getBottom() - 5.5f }
    };
    for (const auto& s : screws) {
        g.setColour(juce::Colour(0xFF9AA1AC));
        g.fillEllipse(s.x - screwR, s.y - screwR, screwR * 2.0f, screwR * 2.0f);
        g.setColour(juce::Colours::black.withAlpha(0.55f));
        g.drawEllipse(s.x - screwR, s.y - screwR, screwR * 2.0f, screwR * 2.0f, 0.8f);
        g.drawLine(s.x - screwR * 0.7f, s.y, s.x + screwR * 0.7f, s.y, 0.8f);
    }

    // Engraved dividers between the three banks.
    const float dividerX[2] = {
        static_cast<float>(strip.space.getRight()) + static_cast<float>(kSwitchGap) * 0.5f,
        static_cast<float>(strip.corr.getRight()) + static_cast<float>(kSwitchGap) * 0.5f
    };
    for (float x : dividerX) {
        g.setColour(juce::Colours::black.withAlpha(0.55f));
        g.drawLine(x, plate.getY() + 8.0f, x, plate.getBottom() - 8.0f, 1.0f);
        g.setColour(juce::Colours::white.withAlpha(0.05f));
        g.drawLine(x + 1.0f, plate.getY() + 8.0f, x + 1.0f, plate.getBottom() - 8.0f, 1.0f);
    }

    // ISA lockup, tucked into the plate's top-left corner: a wide-tracked mark,
    // a short accent rule, then the product name one word per line.
    {
        auto logo = strip.logo.withTrimmedTop(7.0f);
        auto markRow = logo.removeFromTop(31.0f);

        juce::Font mark(juce::FontOptions(27.0f, juce::Font::bold));
        mark.setExtraKerningFactor(0.13f);
        g.setColour(kText);
        g.setFont(mark);
        g.drawText("ISA", markRow, juce::Justification::bottomLeft, false);

        logo.removeFromTop(4.0f);
        auto rule = logo.removeFromTop(2.0f);
        rule.setWidth(juce::jmin(rule.getWidth(), 40.0f));
        g.setColour(kMiddle.withAlpha(0.9f));
        g.fillRect(rule);

        logo.removeFromTop(5.0f);
        g.setColour(kTextDim);
        g.setFont(juce::FontOptions(7.6f));
        const char* words[3] = { "Immersive", "Surround", "Analyser" };
        for (auto* w : words)
            g.drawText(w, logo.removeFromTop(10.0f), juce::Justification::topLeft, false);
    }
}

// ============================================================================
// Simulated LED readout window
// ============================================================================
void PluginEditor::drawLedDisplay(juce::Graphics& g, juce::Rectangle<int> bounds)
{
    const auto r = bounds.toFloat();

    // Recessed black window with a smoked-red tint.
    g.setColour(juce::Colour(0xFF070404));
    g.fillRoundedRectangle(r, 4.0f);
    g.setColour(juce::Colours::black.withAlpha(0.8f));
    g.drawRoundedRectangle(r, 4.0f, 1.2f);
    g.setColour(juce::Colours::white.withAlpha(0.03f));
    g.drawLine(r.getX() + 4.0f, r.getY() + 1.0f, r.getRight() - 4.0f, r.getY() + 1.0f, 1.0f);

    const juce::Colour ledBright(0xFFFF3B2C);
    const juce::Colour ledDim(0xFF7E2018);

    auto inner = bounds.reduced(14, 5);
    const int fieldW = inner.getWidth() / 4;

    auto drawField = [&](juce::Rectangle<int> field, juce::Colour legend, const juce::String& caption,
                         const juce::String& value) {
        auto capRow = field.removeFromTop(12);
        // Layer legend as a small lit LED, laid out like a front-panel indicator.
        if (!legend.isTransparent()) {
            const auto p = juce::Point<float>(static_cast<float>(capRow.getX()) + 3.0f,
                                              static_cast<float>(capRow.getCentreY()));
            g.setColour(legend.withAlpha(0.30f));
            g.fillEllipse(p.x - 4.0f, p.y - 4.0f, 8.0f, 8.0f);
            g.setColour(legend);
            g.fillEllipse(p.x - 2.0f, p.y - 2.0f, 4.0f, 4.0f);
            capRow.removeFromLeft(11);
        }

        g.setColour(ledDim);
        g.setFont(juce::FontOptions(9.0f, juce::Font::bold));
        g.drawText(caption, capRow, juce::Justification::centredLeft, false);

        g.setFont(juce::FontOptions("Consolas", 14.0f, juce::Font::bold));
        // Bloom pass, then the crisp tube core.
        g.setColour(ledBright.withAlpha(0.22f));
        g.drawText(value, field.translated(1, 0), juce::Justification::centredLeft, false);
        g.setColour(ledBright);
        g.drawText(value, field, juce::Justification::centredLeft, false);
    };

    auto f1 = inner.removeFromLeft(fieldW);
    auto f2 = inner.removeFromLeft(fieldW);
    auto f3 = inner.removeFromLeft(fieldW);
    auto f4 = inner;

    const auto& middle = m_middleSnap;
    const auto& top = m_topSnap;

    drawField(f1, kMiddle, utf8("中层 SPL"), dbText(middle.totalSPL) + " dB");
    drawField(f2, kTop, utf8("上层 SPL"), dbText(top.totalSPL) + " dB");
    drawField(f3, juce::Colours::transparentBlack, "DMI",
              juce::String(middle.dmi.x, 2) + " " + juce::String(middle.dmi.y, 2));
    drawField(f4, juce::Colours::transparentBlack, "PSI",
              juce::String(middle.psi.position, 2) + " W " + juce::String(middle.psi.width, 2));
}

// ============================================================================
// Correlation bars (third presentation of the same numbers)
// ============================================================================
// Each adjacent pair gets a two-sided bar at the midpoint of the line joining
// the two speakers, just inside the room boundary. The bar grows from zero
// towards -1 or +1 along the edge, and is coloured by the correlation band, so
// the room outline itself carries the numbers without any separate list.
void PluginEditor::drawCorrelationBar(juce::Graphics& g, juce::Point<float> anchor,
                                      juce::Point<float> along, juce::Point<float> inward,
                                      float corr, juce::Colour layerColour, float reach)
{
    // Static -1..+1 track with ticks, so the bar length is measurable.
    g.setColour(layerColour.withAlpha(0.22f));
    g.drawLine(anchor.x - along.x * reach, anchor.y - along.y * reach,
               anchor.x + along.x * reach, anchor.y + along.y * reach, 1.0f);
    for (int t = -1; t <= 1; ++t) {
        const float d = static_cast<float>(t) * reach;
        g.setColour(layerColour.withAlpha(0.35f));
        g.drawLine(anchor.x + along.x * d - inward.x * 2.5f, anchor.y + along.y * d - inward.y * 2.5f,
                   anchor.x + along.x * d + inward.x * 2.5f, anchor.y + along.y * d + inward.y * 2.5f, 1.0f);
    }

    // Zero marker.
    g.setColour(layerColour.withAlpha(0.75f));
    g.drawLine(anchor.x - inward.x * 3.5f, anchor.y - inward.y * 3.5f,
               anchor.x + inward.x * 3.5f, anchor.y + inward.y * 3.5f, 1.4f);

    const float v = juce::jlimit(-1.0f, 1.0f, corr);
    if (std::abs(v) > 0.01f) {
        g.setColour(correlationColour(v).withAlpha(0.95f));
        g.drawLine(anchor.x, anchor.y,
                   anchor.x + along.x * v * reach, anchor.y + along.y * v * reach, 3.5f);
    }
}

// "独立" mode heads: pinned to the fixed boundary of the current space, at the
// bearing of each neighbouring pair, so they never ride on the moving polygon.
// +1 always points right on horizontal walls and up on vertical ones.
void PluginEditor::drawBoundaryCorrelationBars(juce::Graphics& g, juce::Point<float> centre,
                                               float scale, const LayerPlacement& placement,
                                               juce::Colour layerColour, float inset,
                                               SpaceMode mode, float squareWallHalf, float polarRadius)
{
    const auto& pts = placement.perimeter;
    const size_t n = pts.size();
    if (n < 3) return;

    const bool haveNominal = placement.nominal.size() == n;

    // Same ring as the outline: C is the roof apex and is not part of it, so
    // L and R end up as neighbours and get a bar on the front wall too.
    std::vector<size_t> ring;
    ring.reserve(n);
    for (size_t i = 0; i < n; ++i)
        if (pts[i].id != "C") ring.push_back(i);
    if (ring.size() < 3) return;

    for (size_t k = 0; k < ring.size(); ++k) {
        const size_t i = ring[k];
        const size_t j = ring[(k + 1) % ring.size()];

        const Vec2 a = haveNominal ? placement.nominal[i] : pts[i].pos;
        const Vec2 b = haveNominal ? placement.nominal[j] : pts[j].pos;

        juce::Point<float> chordDir(b.x - a.x, b.y - a.y);
        const float chordLen = chordDir.getDistanceFromOrigin();
        if (chordLen < 1e-5f) continue;
        chordDir /= chordLen;

        const juce::Point<float> mid((a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f);
        if (mid.getDistanceFromOrigin() < 1e-4f) continue;

        // Point on the fixed boundary, in screen space.
        juce::Point<float> anchor(centre);
        juce::Point<float> inward(-1.0f, 0.0f);
        switch (mode) {
            case SpaceMode::SquareRoom: {
                const float s = juce::jmax(std::abs(mid.x), std::abs(mid.y));
                anchor = juce::Point<float>(centre.x + mid.x / s * squareWallHalf,
                                            centre.y - mid.y / s * squareWallHalf);
                const bool onHorizontalWall = std::abs(mid.x / s) < std::abs(mid.y / s);
                inward = onHorizontalWall
                             ? juce::Point<float>(0.0f, anchor.y < centre.y ? 1.0f : -1.0f)
                             : juce::Point<float>(anchor.x < centre.x ? 1.0f : -1.0f, 0.0f);
                break;
            }
            case SpaceMode::PolarRings: {
                const float r = mid.getDistanceFromOrigin();
                anchor = juce::Point<float>(centre.x + mid.x / r * polarRadius,
                                            centre.y - mid.y / r * polarRadius);
                inward = juce::Point<float>(-mid.x / r, mid.y / r);
                break;
            }
            case SpaceMode::PolygonRoom:
            default:
                anchor = juce::Point<float>(centre.x + mid.x * scale, centre.y - mid.y * scale);
                inward = juce::Point<float>(-mid.x / mid.getDistanceFromOrigin(),
                                            mid.y / mid.getDistanceFromOrigin());
                break;
        }

        anchor += inward * inset;

        // Along the boundary: horizontal-ish bars read +1 to the right,
        // vertical-ish bars read +1 upwards.
        juce::Point<float> along = chordDir;
        if (std::abs(along.x) >= std::abs(along.y))
            along = juce::Point<float>(std::abs(along.x), 0.0f);
        else
            along = juce::Point<float>(0.0f, -std::abs(along.y));

        const float corr = (i < placement.edgeCorrelation.size()) ? placement.edgeCorrelation[i] : 0.0f;
        drawCorrelationBar(g, anchor, along, inward, corr, layerColour, 32.0f);
    }
}

// ============================================================================
// Main paint
// ============================================================================
void PluginEditor::paint(juce::Graphics& g)
{
    g.fillAll(kBackground);

    auto area = getLocalBounds();
    drawHeader(g, area);

    auto canvas = area.withTrimmedTop(kHeaderHeight).reduced(10);
    g.setColour(kPanel);
    g.fillRoundedRectangle(canvas.toFloat(), 10.0f);
    g.setColour(kGrid);
    g.drawRoundedRectangle(canvas.toFloat(), 10.0f, 1.0f);

    // The LED readout window lives inside the canvas, at its foot, so the
    // visualisation gets the full height and no separate footer bar is wasted.
    auto vis = canvas.reduced(10);
    auto display = vis.removeFromBottom(kLedHeight);
    // The readout strip is only as wide as the room, so it lines up with the
    // room's walls and the plate above it.
    const int readoutW = juce::roundToInt(squareRoomSpan(vis));
    display = display.withSizeKeepingCentre(juce::jmin(display.getWidth(), readoutW), display.getHeight());

    switch (m_spaceMode) {
        case SpaceMode::SquareRoom:  drawSquareRoom(g, vis); break;
        case SpaceMode::PolarRings:  drawPolarRings(g, vis); break;
        case SpaceMode::PolygonRoom: drawPolygonRoom(g, vis); break;
    }

    drawLedDisplay(g, display);
}

// ============================================================================
// Layer drawing (both layers share one space, distinguished by colour)
// ============================================================================
void PluginEditor::drawLayer(juce::Graphics& g, juce::Point<float> centre, float scale,
                             const LayerPlacement& placement, juce::Colour colour,
                             bool showLabels, bool showRays, bool hollowMarkers)
{
    if (placement.perimeter.empty()) return;

    const auto& pts = placement.perimeter;
    const size_t n = pts.size();

    // Full-scale reference outline: shows where every channel would sit at
    // 0 dBFS, so the live outline can be read as a deviation from it.
    const float dashes[] = { 3.0f, 4.0f };
    g.setColour(colour.withAlpha(0.16f));
    for (size_t i = 0; i < n; ++i) {
        const auto a = toScreen(placement.nominal[i], centre, scale);
        const auto b = toScreen(placement.nominal[(i + 1) % n], centre, scale);
        g.drawDashedLine(juce::Line<float>(a, b), dashes, 2, 1.0f);
    }

    // Live outline. The centre channel is deliberately kept out of the closed
    // room: the L-R edge closes the top by itself, and C is drawn as a roof
    // apex sitting on it (a downward notch when it has no level).
    size_t centreIdx = n;
    for (size_t i = 0; i < n; ++i) {
        if (pts[i].id == "C") { centreIdx = i; break; }
    }

    std::vector<size_t> ring;
    ring.reserve(n);
    for (size_t i = 0; i < n; ++i)
        if (i != centreIdx) ring.push_back(i);

    // Each edge bows outwards for a positive correlation and inwards for a
    // negative one, so the warp of the outline reads as the phase relationship
    // between the two speakers that meet at that corner.
    auto bowControl = [&](size_t a, size_t b, float corr) {
        const auto pa = toScreen(pts[a].pos, centre, scale);
        const auto pb = toScreen(pts[b].pos, centre, scale);
        const juce::Point<float> mid = (pa + pb) * 0.5f;
        juce::Point<float> dir = pb - pa;
        const float len = dir.getDistanceFromOrigin();
        if (len < 1.0f || std::abs(corr) < 0.02f) return mid;

        juce::Point<float> normal(dir.y / len, -dir.x / len);
        if ((mid - centre).getDotProduct(normal) < 0.0f) normal = -normal;
        // Kink mode folds at the midpoint, and with a smaller amount so that a
        // fully in-phase ring still reads as its base shape (a really in-phase
        // square must not turn into an octagon).
        const float amount = (m_corrMode == CorrelationMode::Kink) ? 0.08f : 0.22f;
        return mid + normal * (corr * amount * len);

    };

    if (ring.size() >= 3) {
        juce::Path path;
        path.startNewSubPath(toScreen(pts[ring[0]].pos, centre, scale));
        for (size_t k = 1; k <= ring.size(); ++k) {
            const size_t a = ring[k - 1];
            const size_t b = ring[k % ring.size()];
            const float corr = (a < placement.edgeCorrelation.size())
                                   ? placement.edgeCorrelation[a]
                                   : 0.0f;
            const auto ctrl = bowControl(a, b, corr);
            const auto pb = toScreen(pts[b].pos, centre, scale);
            // Three ways to show the same number: a smooth bow, a kinked
            // polyline through the displaced midpoint, or no deformation at all
            // (the values are listed in a table instead).
            if (m_corrMode == CorrelationMode::Table) {
                path.lineTo(pb.x, pb.y);
            } else if (m_corrMode == CorrelationMode::Kink) {
                path.lineTo(ctrl.x, ctrl.y);
                path.lineTo(pb.x, pb.y);
            } else {
                path.quadraticTo(ctrl.x, ctrl.y, pb.x, pb.y);
            }
        }
        g.setColour(colour);
        g.strokePath(path, juce::PathStrokeType(hollowMarkers ? 1.4f : 2.0f,
                                               juce::PathStrokeType::mitered,
                                               juce::PathStrokeType::butt));
    }

    // Roof ridge: L-C and C-R are drawn as a yellow dashed ridge, so the roof
    // stays readable as a separate idea from the closed ring underneath it.
    if (centreIdx < n) {
        int li = -1;
        int ri = -1;
        for (size_t i = 0; i < n; ++i) {
            if (pts[i].id == "L") li = static_cast<int>(i);
            else if (pts[i].id == "R") ri = static_cast<int>(i);
        }
        if (li >= 0 && ri >= 0) {
            const auto pc = toScreen(pts[centreIdx].pos, centre, scale);
            const auto pl = toScreen(pts[static_cast<size_t>(li)].pos, centre, scale);
            const auto pr = toScreen(pts[static_cast<size_t>(ri)].pos, centre, scale);
            const float roofDashes[] = { 4.0f, 4.0f };
            g.setColour(kRoof);
            g.drawDashedLine(juce::Line<float>(pl, pc), roofDashes, 2, 1.6f);
            g.drawDashedLine(juce::Line<float>(pc, pr), roofDashes, 2, 1.6f);
        }
    }

    if (showRays) {
        // White sight line to every speaker, faintly tinted with the layer
        // colour so the two layers stay distinguishable.
        g.setColour(juce::Colours::white.interpolatedWith(colour, 0.35f).withAlpha(0.22f));
        for (size_t i = 0; i < n; ++i)
            g.drawLine(juce::Line<float>(centre, toScreen(pts[i].pos, centre, scale)), 0.8f);
    }

    // Node markers + labels.
    g.setFont(juce::FontOptions(10.5f));
    for (size_t i = 0; i < n; ++i) {
        const auto& ch = pts[i];
        const auto p = toScreen(ch.pos, centre, scale);
        const float dotSize = 4.0f + ch.level * 5.0f;

        g.setColour(colour.withAlpha(0.55f + 0.45f * ch.level));
        if (hollowMarkers)
            g.drawEllipse(p.x - dotSize * 0.5f, p.y - dotSize * 0.5f, dotSize, dotSize, 1.4f);
        else
            g.fillEllipse(p.x - dotSize * 0.5f, p.y - dotSize * 0.5f, dotSize, dotSize);

        if (!showLabels) continue;

        // Push the label outward from the centre so it never covers the outline.
        // The centre channel sits exactly on the origin, where "outward" is
        // undefined, so it gets a fixed offset above the dot instead of landing
        // on top of the DMI cross.
        juce::Point<float> dir = p - centre;
        const float len = dir.getDistanceFromOrigin();
        if (len < 2.0f)
            dir = { 0.0f, -15.0f };
        else
            dir *= (14.0f / len);

        auto labelArea = juce::Rectangle<float>(p.x + dir.x - 36.0f, p.y + dir.y - 8.0f, 72.0f, 15.0f);
        g.setColour(kText.withAlpha(0.85f));
        g.drawText(channelLabel(ch), labelArea, juce::Justification::centred, false);
    }

    // LFE is a marker only.
    for (const auto& lfe : placement.extras) {
        const auto p = toScreen(lfe.pos, centre, scale);
        g.setColour(colour.withAlpha(0.55f));
        g.drawRect(juce::Rectangle<float>(p.x - 4.0f, p.y - 4.0f, 8.0f, 8.0f), 1.2f);
        if (showLabels) {
            g.setColour(kTextDim);
            g.drawText(juce::String(lfe.id), juce::Rectangle<float>(p.x - 20.0f, p.y + 6.0f, 40.0f, 12.0f),
                       juce::Justification::centred, false);
        }
    }
}

// ============================================================================
// 1. Square room - RTW 5.1.4 style corner layout
// ============================================================================
void PluginEditor::drawSquareRoom(juce::Graphics& g, juce::Rectangle<int> bounds)
{
    auto inner = bounds.reduced(16);
    const auto centre = inner.getCentre().toFloat();
    // `half` is the half-width of the 0 dBFS contour: every channel's level
    // contour is a square, so full scale always lands on that square regardless
    // of azimuth. The walls are drawn just outside it (1.06x) so a full-scale
    // point never pokes through the room boundary.
    const float scale = static_cast<float>(std::min(inner.getWidth(), inner.getHeight())) * 0.48f;
    const float half = scale;                 // half-width of the full-scale contour
    const float wallHalf = half * 1.06f;      // walls sit just outside it

    // Room floor + walls.
    const juce::Rectangle<float> room(centre.x - wallHalf, centre.y - wallHalf, wallHalf * 2.0f, wallHalf * 2.0f);
    g.setColour(kGrid.withAlpha(0.30f));
    g.fillRect(room);
    g.setColour(kAccent);
    g.drawRect(room, 1.6f);

    // Quarter grid inside the room.
    g.setColour(kGrid.withAlpha(0.75f));
    for (int i = 1; i < 4; ++i) {
        const float t = room.getWidth() * static_cast<float>(i) / 4.0f;
        g.drawLine(room.getX() + t, room.getY(), room.getX() + t, room.getBottom(), 0.7f);
        g.drawLine(room.getX(), room.getY() + t, room.getRight(), room.getY() + t, 0.7f);
    }

    // Level watermarks: every channel's contour is a square, so these two
    // squares are the only calibration a viewer needs. The outer one is 0 dBFS
    // (the walls sit just outside it), the inner one is the user's reference
    // level (-18 or -20 dBFS).
    const auto squareAt = [&](float halfSide) {
        return juce::Rectangle<float>(centre.x - halfSide, centre.y - halfSide, halfSide * 2.0f, halfSide * 2.0f);
    };

    g.setColour(kGrid.withAlpha(0.95f));
    g.drawRect(squareAt(half), 1.0f);
    g.setColour(kTextDim.withAlpha(0.45f));
    g.setFont(juce::FontOptions(9.0f));
    g.drawText("0 dBFS", juce::Rectangle<float>(centre.x + half - 44.0f, centre.y + half + 2.0f, 44.0f, 11.0f),
               juce::Justification::centredRight, false);

    const float calNorm = juce::jlimit(0.05f, 1.0f, (60.0f + static_cast<float>(m_calDb)) / 60.0f);
    const float calHalf = half * calNorm;
    g.setColour(kGrid.withAlpha(0.75f));
    g.drawRect(squareAt(calHalf), 0.9f);
    g.setColour(kTextDim.withAlpha(0.40f));
    g.drawText(juce::String(m_calDb) + " dBFS",
               juce::Rectangle<float>(centre.x + calHalf - 44.0f, centre.y + calHalf + 2.0f, 44.0f, 11.0f),
               juce::Justification::centredRight, false);

    // Front wall marker.
    g.setColour(kMiddle.withAlpha(0.25f));
    g.drawLine(room.getX(), room.getY(), room.getRight(), room.getY(), 2.5f);
    g.setColour(kTextDim);
    g.setFont(juce::FontOptions(9.5f));
    g.drawText("FRONT", juce::Rectangle<float>(centre.x - 30.0f, room.getY() - 16.0f, 60.0f, 12.0f),
               juce::Justification::centred, false);

    const auto& cfg = m_configSnap;
    SpatialData2D middle = m_middleSnap;
    SpatialData2D top = m_topSnap;
    applySmoothing(middle, m_middleSmoothing);
    applySmoothing(top, m_topSmoothing);

    // Middle first, top second: in the square room both layers share the same
    // 45 degree diagonals, so the thinner top ring has to be drawn last or it
    // would be completely hidden under the middle one at equal levels.
    if (auto it = cfg.layers.find("middle"); it != cfg.layers.end())
        drawLayer(g, centre, scale, placeLayer(SpaceMode::SquareRoom, it->second, middle, 1.0f), kMiddle, true, true);

    if (auto it = cfg.layers.find("top"); it != cfg.layers.end())
        drawLayer(g, centre, scale, placeLayer(SpaceMode::SquareRoom, it->second, top, 1.0f), kTop, true, true, true);

    // Correlation tables: pinned to the fixed walls. The middle layer's bars sit
    // in the narrow margin between the 0 dBFS contour and the wall, the top
    // layer's a little further in, so both stay readable at equal levels.
    if (m_corrMode == CorrelationMode::Table) {
        if (auto it = cfg.layers.find("middle"); it != cfg.layers.end())
            drawBoundaryCorrelationBars(g, centre, scale,
                                        placeLayer(SpaceMode::SquareRoom, it->second, middle, 1.0f),
                                        kMiddle, 6.0f, SpaceMode::SquareRoom, wallHalf, scale);
        if (auto it = cfg.layers.find("top"); it != cfg.layers.end())
            drawBoundaryCorrelationBars(g, centre, scale,
                                        placeLayer(SpaceMode::SquareRoom, it->second, top, 1.0f),
                                        kTop, 24.0f, SpaceMode::SquareRoom, wallHalf, scale);
    }

    // DMI cross and PSI marker, in the same room coordinates.
    const auto dmiPos = juce::Point<float>(centre.x + middle.dmi.x * half, centre.y - middle.dmi.y * half);
    g.setColour(juce::Colours::white.withAlpha(0.9f));
    g.drawLine(dmiPos.x - 7.0f, dmiPos.y, dmiPos.x + 7.0f, dmiPos.y, 1.6f);
    g.drawLine(dmiPos.x, dmiPos.y - 7.0f, dmiPos.x, dmiPos.y + 7.0f, 1.6f);

    // PSI sits on the line between the front pair, mirroring where it is heard.
    const auto psiPos = juce::Point<float>(centre.x + middle.psi.position * 0.50f * half, centre.y - 0.50f * half);
    g.setColour(juce::Colour(0xFFE8D24A).withAlpha(0.9f));
    g.fillEllipse(psiPos.x - 4.0f, psiPos.y - 4.0f, 8.0f, 8.0f);
}

// ============================================================================
// 2. Polar space with reference rings
// ============================================================================
void PluginEditor::drawPolarRings(juce::Graphics& g, juce::Rectangle<int> bounds)
{
    auto inner = bounds.reduced(28);
    const auto centre = inner.getCentre().toFloat();
    const float radius = static_cast<float>(std::min(inner.getWidth(), inner.getHeight())) * 0.42f;

    // Reference rings: radius maps linearly from -60 dBFS to 0 dBFS, so each
    // ring is a constant level contour the eye can measure against.
    g.setFont(juce::FontOptions(9.5f));
    for (int i = 1; i <= 4; ++i) {
        const float t = static_cast<float>(i) / 4.0f;
        const float r = radius * t;
        g.setColour(kGrid.withAlpha(i == 4 ? 0.95f : 0.55f));
        g.drawEllipse(centre.x - r, centre.y - r, r * 2.0f, r * 2.0f, i == 4 ? 1.2f : 0.8f);

        const juce::String label = juce::String(-60 + 15 * i) + " dB";
        g.setColour(kTextDim.withAlpha(0.65f));
        g.drawText(label, juce::Rectangle<float>(centre.x + 4.0f, centre.y - r - 12.0f, 60.0f, 11.0f),
                   juce::Justification::topLeft, false);
    }

    // Spokes every 30 degrees.
    g.setColour(kGrid.withAlpha(0.45f));
    for (int deg = 0; deg < 360; deg += 30) {
        const float rad = static_cast<float>(deg) * kPi / 180.0f;
        g.drawLine(centre.x, centre.y,
                   centre.x + std::sin(rad) * radius, centre.y - std::cos(rad) * radius, 0.7f);
    }

    // Cardinal direction labels.
    g.setColour(kTextDim);
    const char* cardinals[4] = { "前 0°", "右 90°", "后 180°", "左 270°" };
    for (int i = 0; i < 4; ++i) {
        const float rad = static_cast<float>(i * 90) * kPi / 180.0f;
        const auto p = juce::Point<float>(centre.x + std::sin(rad) * (radius + 16.0f),
                                          centre.y - std::cos(rad) * (radius + 16.0f));
        g.drawText(utf8(cardinals[i]), juce::Rectangle<float>(p.x - 30.0f, p.y - 7.0f, 60.0f, 14.0f),
                   juce::Justification::centred, false);
    }

    const auto& cfg = m_configSnap;
    SpatialData2D middle = m_middleSnap;
    SpatialData2D top = m_topSnap;
    applySmoothing(middle, m_middleSmoothing);
    applySmoothing(top, m_topSmoothing);

    if (auto it = cfg.layers.find("top"); it != cfg.layers.end())
        drawLayer(g, centre, radius, placeLayer(SpaceMode::PolarRings, it->second, top, 1.0f), kTop, true, true);

    if (auto it = cfg.layers.find("middle"); it != cfg.layers.end())
        drawLayer(g, centre, radius, placeLayer(SpaceMode::PolarRings, it->second, middle, 1.0f), kMiddle, true, true);

    // "独立" heads hug the outer reference ring, clear of the speaker spokes.
    if (m_corrMode == CorrelationMode::Table) {
        if (auto it = cfg.layers.find("middle"); it != cfg.layers.end())
            drawBoundaryCorrelationBars(g, centre, radius,
                                        placeLayer(SpaceMode::PolarRings, it->second, middle, 1.0f),
                                        kMiddle, 8.0f, SpaceMode::PolarRings, radius, radius);
        if (auto it = cfg.layers.find("top"); it != cfg.layers.end())
            drawBoundaryCorrelationBars(g, centre, radius,
                                        placeLayer(SpaceMode::PolarRings, it->second, top, 1.0f),
                                        kTop, 26.0f, SpaceMode::PolarRings, radius, radius);
    }

    g.setColour(kGrid);
    g.fillEllipse(centre.x - 2.0f, centre.y - 2.0f, 4.0f, 4.0f);
}

// ============================================================================
// 3. Polygon room that follows the channel count
// ============================================================================
void PluginEditor::drawPolygonRoom(juce::Graphics& g, juce::Rectangle<int> bounds)
{
    auto inner = bounds.reduced(28);
    const auto centre = inner.getCentre().toFloat();
    const float radius = static_cast<float>(std::min(inner.getWidth(), inner.getHeight())) * 0.42f;

    const auto& cfg = m_configSnap;
    const LayerConfig* middleLayer = nullptr;
    const LayerConfig* topLayer = nullptr;
    if (auto it = cfg.layers.find("middle"); it != cfg.layers.end()) middleLayer = &it->second;
    if (auto it = cfg.layers.find("top"); it != cfg.layers.end()) topLayer = &it->second;

    // Reference room: the ideal polygon for this channel count, with the roof
    // apex on the front axis.
    if (middleLayer != nullptr) {
        const int sides = std::max(3, perimeterChannelCount(*middleLayer));
        const auto slots = polygonSlotAngles(sides);
        const float dashes[] = { 4.0f, 5.0f };

        std::vector<juce::Point<float>> ref;
        ref.reserve(slots.size() + 1);
        ref.push_back({ centre.x, centre.y - radius }); // roof apex
        for (float s : slots) {
            const float rad = s * kPi / 180.0f;
            ref.push_back({ centre.x + std::sin(rad) * radius, centre.y - std::cos(rad) * radius });
        }

        g.setColour(kGrid.withAlpha(0.85f));
        for (size_t i = 0; i < ref.size(); ++i) {
            const auto& a = ref[i];
            const auto& b = ref[(i + 1) % ref.size()];
            g.drawDashedLine(juce::Line<float>(a, b), dashes, 2, 0.8f);
        }

        // The room is closed by the L-R line, with the roof riding above it as
        // a ridge. Drawing that ceiling makes the fixed boundary complete, so
        // the front correlation head has a wall to sit against.
        const auto reference = placeLayer(SpaceMode::PolygonRoom, *middleLayer, SpatialData2D{}, 1.0f);
        juce::Point<float> pl, pr;
        bool haveL = false, haveR = false;
        const size_t rn = juce::jmin(reference.perimeter.size(), reference.nominal.size());
        for (size_t i = 0; i < rn; ++i) {
            const auto& id = reference.perimeter[i].id;
            if (id == "L") { pl = toScreen(reference.nominal[i], centre, radius); haveL = true; }
            else if (id == "R") { pr = toScreen(reference.nominal[i], centre, radius); haveR = true; }
        }
        if (haveL && haveR && pl.getDistanceFrom(pr) > 1.0f) {
            g.setColour(kGrid.withAlpha(0.85f));
            g.drawDashedLine(juce::Line<float>(pl, pr), dashes, 2, 0.8f);
        }

        g.setColour(kTextDim);
        g.setFont(juce::FontOptions(9.5f));
        const juce::String label = juce::String(sides) + utf8(" 边 + 屋顶   (") + cfg.format + ")";
        g.drawText(label, juce::Rectangle<float>(centre.x - 90.0f, centre.y + radius + 6.0f, 180.0f, 14.0f),
                   juce::Justification::centred, false);
    }

    SpatialData2D middle = m_middleSnap;
    SpatialData2D top = m_topSnap;
    applySmoothing(middle, m_middleSmoothing);
    applySmoothing(top, m_topSmoothing);

    if (topLayer != nullptr)
        drawLayer(g, centre, radius, placeLayer(SpaceMode::PolygonRoom, *topLayer, top, 1.0f), kTop, true, true);

    if (middleLayer != nullptr)
        drawLayer(g, centre, radius, placeLayer(SpaceMode::PolygonRoom, *middleLayer, middle, 1.0f), kMiddle, true, true);

    g.setColour(kGrid);
    g.fillEllipse(centre.x - 2.0f, centre.y - 2.0f, 4.0f, 4.0f);

    // "独立" heads sit on the dashed reference polygon at each pair's bearing.
    if (m_corrMode == CorrelationMode::Table) {
        if (middleLayer != nullptr)
            drawBoundaryCorrelationBars(g, centre, radius,
                                        placeLayer(SpaceMode::PolygonRoom, *middleLayer, middle, 1.0f),
                                        kMiddle, 0.0f, SpaceMode::PolygonRoom, radius, radius);
        if (topLayer != nullptr)
            drawBoundaryCorrelationBars(g, centre, radius,
                                        placeLayer(SpaceMode::PolygonRoom, *topLayer, top, 1.0f),
                                        kTop, 18.0f, SpaceMode::PolygonRoom, radius, radius);
    }
}

} // namespace ssa
