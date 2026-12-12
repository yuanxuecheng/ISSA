#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "PluginProcessor.h"
#include "PushSwitch.h"
#include "HelpPanel.h"
#include "view/RoomLayout.h"

#include <vector>

namespace ssa {

// Plan-view analyser UI.
//
// A single space is shown at a time and both speaker layers live in that same
// space, drawn in different colours: middle layer (bed) in cyan, top layer
// (height) in amber. Three presentation spaces can be switched between:
//
//   1. SquareRoom   - rectangular room, corner speakers, RTW 5.1.4 style house
//   2. PolarRings   - circular polar space with reference rings
//   3. PolygonRoom  - regular polygon room that follows the channel count
class PluginEditor : public juce::AudioProcessorEditor,
                     private juce::Timer
{
public:
    // How the phase correlation of two neighbouring speakers is presented.
    enum class CorrelationMode {
        Curve = 0,  // edge bows along a quadratic curve
        Kink,       // edge is a straight polyline through a displaced midpoint
        Table       // edges stay straight, values listed in a table
    };

    explicit PluginEditor(PluginProcessor&);
    ~PluginEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;
    bool keyPressed(const juce::KeyPress&) override;

private:
    PluginProcessor& m_processor;

    SpaceMode m_spaceMode = SpaceMode::SquareRoom;
    // Ship in the "独立" presentation: the boundary coefficient heads are the
    // least ambiguous reading and match how the panel is documented.
    CorrelationMode m_corrMode = CorrelationMode::Table;

    // All three controls are banks of vintage push buttons with LEDs, kept
    // together in one panel strip in the header.
    PushSwitch m_spaceSwitch;
    PushSwitch m_corrSwitch;
    PushSwitch m_calSwitch;

    // "?" badge under the ISA lockup plus the manual overlay it opens.
    HelpGlyphButton m_helpButton;
    HelpPanel m_helpPanel;

    // Calibration reference level for the inner watermark square.
    int m_calDb = -20;

    // Everything the paint code touches lives here, refreshed once per timer
    // tick on the message thread. paint() must never reach into the processor:
    // the audio thread owns that data and mutates it every block.
    SpatialData2D m_middleSnap;
    SpatialData2D m_topSnap;
    ChannelConfig m_configSnap;

    // Per-channel display smoothing: fast attack, slow release, so the outline
    // reads like a meter instead of a flickering oscilloscope.
    struct SmoothedLayer {
        std::vector<float> level;
    };
    SmoothedLayer m_middleSmoothing;
    SmoothedLayer m_topSmoothing;

    void updateSmoothing();
    static void applySmoothing(SpatialData2D& data, const SmoothedLayer& state);

    void setSpaceMode(SpaceMode mode);
    void syncModeButtons();

    void showHelp(bool shouldShow);

    void cycleCorrelationMode();
    void syncCorrButton();
    void cycleCalibration();
    void syncCalButton();

    void drawCorrelationBar(juce::Graphics&, juce::Point<float> anchor, juce::Point<float> along,
                            juce::Point<float> inward, float corr, juce::Colour layerColour,
                            float reach);
    // "独立" correlation heads: every space mode pins the heads to its own fixed
    // boundary (square walls, polar ring, polygon outline) instead of letting
    // them ride on the moving speaker polygon.
    void drawBoundaryCorrelationBars(juce::Graphics&, juce::Point<float> centre, float scale,
                                     const LayerPlacement&, juce::Colour layerColour, float inset,
                                     SpaceMode mode, float squareWallHalf, float polarRadius);

    void drawHeader(juce::Graphics&, juce::Rectangle<int> bounds);
    void drawReadouts(juce::Graphics&, juce::Rectangle<int> bounds);
    // Simulated red LED readout window, like the data display of old outboard.
    void drawLedDisplay(juce::Graphics&, juce::Rectangle<int> bounds);
    void drawSquareRoom(juce::Graphics&, juce::Rectangle<int> bounds);
    void drawPolarRings(juce::Graphics&, juce::Rectangle<int> bounds);
    void drawPolygonRoom(juce::Graphics&, juce::Rectangle<int> bounds);
    void drawLayer(juce::Graphics&, juce::Point<float> centre, float scale,
                   const LayerPlacement&, juce::Colour, bool showLabels,
                   bool showRays = false, bool hollowMarkers = false);

    static juce::Point<float> toScreen(Vec2 v, juce::Point<float> centre, float scale)
    {
        return { centre.x + v.x * scale, centre.y - v.y * scale };
    }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PluginEditor)
};

} // namespace ssa
