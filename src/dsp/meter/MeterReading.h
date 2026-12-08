#pragma once

#include <vector>

namespace ssa {

/**
 * Per-channel and aggregate meter reading produced by a metering scale.
 *
 * All level values are in decibels. A channel whose level is below the
 * display range should report a value <= minDisplayDb (typically -144.0f
 * or the configured floor). The aggregated maxLevelDb is the maximum across
 * all channels for the current block.
 */
struct MeterReading {
    /** Per-channel level in dB, one entry per processed channel. */
    std::vector<float> perChannel;

    /** Maximum per-channel level across all channels in this reading. */
    float maxLevelDb = -144.0f;

    /** Held peak value in dB, driven by the HoldConfig. */
    float peakHoldDb = -144.0f;

    /** True when any channel exceeds its clip threshold. */
    bool clip = false;

    /** True when the reading has stabilised (e.g. integration window filled). */
    bool settled = false;
};

} // namespace ssa
