#pragma once

#include "meter/IMeterScale.h"
#include "meter/MeterConfig.h"
#include "meter/MeterReading.h"

#include <memory>
#include <vector>

namespace ssa {

/**
 * Multi-channel meter engine.
 *
 * Holds one IMeterScale instance per channel and aggregates their readings
 * into a single MeterReading. The scale type is selected from the supplied
 * MeterConfig.
 */
class MeterEngine {
public:
    explicit MeterEngine(const MeterConfig& config = makePreset(MeterScale::SamplePeak));

    /** Reconfigure the engine and recreate channel scales. */
    void setConfig(const MeterConfig& config);

    /**
     * Prepare all scales for a new sample rate, maximum block size and channel
     * count.
     */
    void prepare(double sampleRate, int blockSize, int numChannels = 1);

    /**
     * Process interleaved multi-channel audio.
     *
     * @param data        Interleaved samples with layout
     *                    `frame * numChannels + channel`.
     * @param numChannels Number of channels in the buffer.
     * @param numSamples  Number of samples per channel.
     */
    void process(const float* data, int numChannels, int numSamples);

    /** Reset all scales. */
    void reset();

    /** Return the current aggregated reading across all channels. */
    MeterReading getReading() const;

    /** Return the configuration currently in use. */
    MeterConfig getConfig() const;

private:
    MeterConfig config_;
    int numChannels_ = 1;
    std::vector<std::unique_ptr<IMeterScale>> scales_;

    void rebuildScales();
};

} // namespace ssa
