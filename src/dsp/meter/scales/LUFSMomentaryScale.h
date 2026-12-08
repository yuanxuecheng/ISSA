#pragma once

#include "meter/IMeterScale.h"
#include "meter/scales/MeterScaleUtils.h"

namespace ssa {

class LUFSMomentaryScale : public IMeterScale {
public:
    explicit LUFSMomentaryScale(const MeterConfig& config);

    void prepare(double sampleRate, int blockSize) override;
    void process(const float* data, int numSamples) override;
    MeterReading getReading() const override;
    void reset() override;
    MeterConfig getConfig() const override;

private:
    MeterConfig config_;
    double sampleRate_ = 48000.0;
    CircularBuffer window_;
};

} // namespace ssa
