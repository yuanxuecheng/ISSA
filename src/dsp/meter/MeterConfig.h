#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace ssa {

/**
 * Supported meter scales. Each scale corresponds to an international standard
 * or common metering convention. These values are also used as preset keys
 * via makePreset().
 */
enum class MeterScale {
    SamplePeak,      // dBFS sample peak
    TruePeak,        // dBTP (oversampled)
    VU,              // VU meter (IEC 60268-17)
    RMS,             // dBFS RMS
    LUFSMomentary,   // LUFS momentary (400 ms, ITU-R BS.1770-5)
    DIN,             // DIN / IEC Type I PPM
    BBC,             // BBC Type II PPM
    DBFS10ms         // 10 ms integration dBFS (program/peak meter)
};

enum class ReleaseCurve {
    Linear,          // fixed dB/s decay
    Exponential,     // exponential decay
    IECReturnTime    // IEC-specified return time over a dB range
};

enum class HoldMode {
    None,            // no peak hold
    Timed,           // hold for N ms then release
    Infinite,        // hold until reset
    AutoReset        // update on new peak, otherwise release
};

/**
 * Ballistics configuration for meter movement.
 *
 * Attack and release behaviour varies by meter standard. For sample-accurate
 * peak meters the attack is typically instantaneous (attackTimeMs = 0). For
 * VU meters the integration time defines the RMS window / meter lag.
 */
struct BallisticsConfig {
    float attackTimeMs = 10.0f;          // 0.0f = instantaneous attack
    float integrationTimeMs = 300.0f;    // RMS/VU integration window
    float overshootPercent = 1.5f;       // VU overshoot limit (IEC 60268-17)
    ReleaseCurve releaseCurve = ReleaseCurve::Exponential;
    float releaseRateDbPerSec = 20.0f;   // Linear mode
    float returnTimeDb = 20.0f;          // IEC return: dB range to fall
    float returnTimeMs = 1500.0f;        // IEC return: time to fall that range
};

/**
 * Peak hold configuration.
 *
 * The hold processor captures the maximum value and optionally releases it
 * after a timeout or until manually reset.
 */
struct HoldConfig {
    HoldMode mode = HoldMode::Timed;
    float holdTimeMs = 2000.0f;
    float releaseRateDbPerSec = 60.0f;
    ReleaseCurve releaseCurve = ReleaseCurve::Linear;
};

/**
 * A colour zone defines a level threshold and associated display colour.
 * Colours are stored as 32-bit ARGB so the DSP config stays UI-agnostic.
 */
struct ColorZone {
    float thresholdDb = -144.0f;
    std::uint32_t colourARGB = 0xFF00FF00; // 0xAARRGGBB
    std::string label;
    bool blink = false;
    bool gradient = false;
};

/**
 * True-peak warning thresholds (ITU-R BS.1770 / EBU R128).
 */
struct TruePeakThresholds {
    float clip = 0.0f;      // dBTP >= clip is a true clip
    float over = -1.0f;     // EBU R128 recommended maximum
    float warning = -3.0f;  // yellow/orange warning line
};

/**
 * Scale configuration selects the measured unit and its display range.
 */
struct ScaleConfig {
    MeterScale type = MeterScale::SamplePeak;
    float minDisplayDb = -60.0f;
    float maxDisplayDb = 6.0f;
    float vuReferenceDbFS = -18.0f; // 0 VU maps to this dBFS value
};

/**
 * Display configuration is consumed by the UI layer. It is kept in the same
 * config object so presets can recommend a refresh rate and visual options.
 */
struct DisplayConfig {
    float refreshRateFps = 30.0f; // minimum 25 fps
    bool showPeakHoldLine = true;
    bool showTruePeakOverlay = false;
    bool showNumericValue = true;
    bool showClipIndicator = true;
};

/**
 * Complete meter configuration. Each preset can supply one of these.
 */
struct MeterConfig {
    std::string presetId;
    ScaleConfig scale;
    BallisticsConfig ballistics;
    HoldConfig hold;
    TruePeakThresholds truePeak;
    std::vector<ColorZone> colorZones;
    DisplayConfig display;
};

/**
 * Factory function that returns a sensible default configuration for the
 * requested international metering standard.
 */
MeterConfig makePreset(MeterScale scale);

} // namespace ssa
