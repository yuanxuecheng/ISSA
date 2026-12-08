#pragma once

#include "meter/MeterConfig.h"
#include "meter/MeterReading.h"

namespace ssa {

/**
 * Strategy interface for a single-channel meter scale.
 *
 * Implementations encapsulate the measurement logic for a specific
 * metering standard (VU, RMS, True Peak, etc.). A scale operates on one
 * channel at a time; multi-channel metering is handled by MeterEngine,
 * which creates one scale instance per channel.
 */
class IMeterScale {
public:
    virtual ~IMeterScale() = default;

    /** Prepare the scale for a new sample rate and maximum block size. */
    virtual void prepare(double sampleRate, int blockSize) = 0;

    /**
     * Process one contiguous block of samples for this channel.
     *
     * @param data       Interleaved or contiguous channel buffer. For a single
     *                   channel this is a pointer to `numSamples` contiguous
     *                   float values.
     * @param numSamples Number of samples in the buffer.
     */
    virtual void process(const float* data, int numSamples) = 0;

    /** Return the current reading for this channel. */
    virtual MeterReading getReading() const = 0;

    /** Reset all internal state (filters, hold, peak, etc.). */
    virtual void reset() = 0;

    /** Return the configuration currently driving this scale. */
    virtual MeterConfig getConfig() const = 0;
};

} // namespace ssa
