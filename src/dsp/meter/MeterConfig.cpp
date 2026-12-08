#include "meter/MeterConfig.h"

#include <algorithm>

namespace ssa {

namespace {

constexpr float kDisplayFloorDb = -144.0f;

ColorZone makeZone(float thresholdDb, std::uint32_t colourARGB, std::string label = {}) {
    ColorZone zone;
    zone.thresholdDb = thresholdDb;
    zone.colourARGB = colourARGB;
    zone.label = std::move(label);
    zone.blink = false;
    zone.gradient = false;
    return zone;
}

void addStandardColorZones(std::vector<ColorZone>& zones, float warningDb = -6.0f, float clipDb = 0.0f) {
    zones.push_back(makeZone(clipDb, 0xFFFF0000, "Clip"));
    zones.push_back(makeZone(warningDb, 0xFFFFFF00, "Warning"));
    zones.push_back(makeZone(kDisplayFloorDb, 0xFF00FF00, "Safe"));
    std::reverse(zones.begin(), zones.end());
}

} // namespace

MeterConfig makePreset(MeterScale scale) {
    MeterConfig config;
    config.scale.type = scale;

    // Common defaults.
    config.ballistics.releaseCurve = ReleaseCurve::Exponential;
    config.ballistics.releaseRateDbPerSec = 20.0f;
    config.hold.mode = HoldMode::Timed;
    config.hold.holdTimeMs = 2000.0f;
    config.hold.releaseRateDbPerSec = 60.0f;
    config.hold.releaseCurve = ReleaseCurve::Linear;
    config.truePeak.clip = 0.0f;
    config.truePeak.over = -1.0f;
    config.truePeak.warning = -3.0f;
    config.display.refreshRateFps = 30.0f;
    config.display.showPeakHoldLine = true;
    config.display.showTruePeakOverlay = true;
    config.display.showNumericValue = true;
    config.display.showClipIndicator = true;

    switch (scale) {
        case MeterScale::SamplePeak:
            config.presetId = "SamplePeak";
            config.scale.minDisplayDb = -60.0f;
            config.scale.maxDisplayDb = 6.0f;
            config.scale.vuReferenceDbFS = 0.0f;
            config.ballistics.attackTimeMs = 0.0f;
            config.ballistics.integrationTimeMs = 0.0f;
            config.ballistics.overshootPercent = 0.0f;
            addStandardColorZones(config.colorZones);
            break;

        case MeterScale::TruePeak:
            config.presetId = "TruePeak";
            config.scale.minDisplayDb = -60.0f;
            config.scale.maxDisplayDb = 6.0f;
            config.scale.vuReferenceDbFS = 0.0f;
            config.ballistics.attackTimeMs = 0.0f;
            config.ballistics.integrationTimeMs = 0.0f;
            config.ballistics.overshootPercent = 0.0f;
            addStandardColorZones(config.colorZones);
            break;

        case MeterScale::VU:
            config.presetId = "VU";
            config.scale.minDisplayDb = -40.0f;
            config.scale.maxDisplayDb = 6.0f;
            config.scale.vuReferenceDbFS = -18.0f;
            config.ballistics.attackTimeMs = 10.0f;
            config.ballistics.integrationTimeMs = 300.0f;
            config.ballistics.overshootPercent = 1.5f;
            config.ballistics.releaseCurve = ReleaseCurve::Exponential;
            config.ballistics.releaseRateDbPerSec = 20.0f;
            addStandardColorZones(config.colorZones);
            break;

        case MeterScale::RMS:
            config.presetId = "RMS";
            config.scale.minDisplayDb = -60.0f;
            config.scale.maxDisplayDb = 6.0f;
            config.scale.vuReferenceDbFS = 0.0f;
            config.ballistics.attackTimeMs = 10.0f;
            config.ballistics.integrationTimeMs = 300.0f;
            config.ballistics.overshootPercent = 0.0f;
            addStandardColorZones(config.colorZones);
            break;

        case MeterScale::LUFSMomentary:
            config.presetId = "LUFSMomentary";
            config.scale.minDisplayDb = -70.0f;
            config.scale.maxDisplayDb = 0.0f;
            config.scale.vuReferenceDbFS = 0.0f;
            config.ballistics.attackTimeMs = 0.0f;
            config.ballistics.integrationTimeMs = 400.0f;
            config.ballistics.overshootPercent = 0.0f;
            addStandardColorZones(config.colorZones, -10.0f, -1.0f);
            break;

        case MeterScale::DIN:
            config.presetId = "DIN";
            config.scale.minDisplayDb = -50.0f;
            config.scale.maxDisplayDb = 6.0f;
            config.scale.vuReferenceDbFS = 0.0f;
            config.ballistics.attackTimeMs = 5.0f;
            config.ballistics.integrationTimeMs = 0.0f;
            config.ballistics.overshootPercent = 0.0f;
            config.ballistics.releaseCurve = ReleaseCurve::IECReturnTime;
            config.ballistics.returnTimeDb = 20.0f;
            config.ballistics.returnTimeMs = 1500.0f;
            addStandardColorZones(config.colorZones);
            break;

        case MeterScale::BBC:
            config.presetId = "BBC";
            config.scale.minDisplayDb = -40.0f;
            config.scale.maxDisplayDb = 6.0f;
            config.scale.vuReferenceDbFS = 0.0f;
            config.ballistics.attackTimeMs = 2.0f;
            config.ballistics.integrationTimeMs = 0.0f;
            config.ballistics.overshootPercent = 0.0f;
            config.ballistics.releaseCurve = ReleaseCurve::IECReturnTime;
            config.ballistics.returnTimeDb = 24.0f;
            config.ballistics.returnTimeMs = 2400.0f;
            addStandardColorZones(config.colorZones);
            break;

        case MeterScale::DBFS10ms:
            config.presetId = "DBFS10ms";
            config.scale.minDisplayDb = -60.0f;
            config.scale.maxDisplayDb = 6.0f;
            config.scale.vuReferenceDbFS = 0.0f;
            config.ballistics.attackTimeMs = 0.0f;
            config.ballistics.integrationTimeMs = 10.0f;
            config.ballistics.overshootPercent = 0.0f;
            addStandardColorZones(config.colorZones);
            break;
    }

    return config;
}

} // namespace ssa
