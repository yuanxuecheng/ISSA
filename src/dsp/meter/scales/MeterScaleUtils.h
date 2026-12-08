#pragma once

#include <algorithm>
#include <vector>
#include <cmath>

namespace ssa {

/**
 * Simple circular buffer used by RMS/LUFS/VU-style meters.
 */
class CircularBuffer {
public:
    void resize(size_t size) {
        buffer_.assign(size, 0.0f);
        write_ = 0;
        filled_ = false;
    }

    void push(float value) {
        if (buffer_.empty()) return;
        buffer_[write_] = value;
        write_ = (write_ + 1) % buffer_.size();
        if (write_ == 0) filled_ = true;
    }

    size_t size() const { return buffer_.size(); }
    bool isFilled() const { return filled_ || buffer_.empty(); }

    float sum() const {
        float s = 0.0f;
        for (auto v : buffer_) s += v;
        return s;
    }

    void reset() {
        std::fill(buffer_.begin(), buffer_.end(), 0.0f);
        write_ = 0;
        filled_ = false;
    }

private:
    std::vector<float> buffer_;
    size_t write_ = 0;
    bool filled_ = false;
};

/**
 * Convert a circular buffer of squared samples to a dBFS/RMS value.
 */
inline float rmsDbFromBuffer(const CircularBuffer& buf) {
    if (buf.size() == 0) return -144.0f;
    float meanSquare = buf.sum() / static_cast<float>(buf.size());
    if (meanSquare <= 0.0f) return -144.0f;
    return 10.0f * std::log10(meanSquare);
}

} // namespace ssa
