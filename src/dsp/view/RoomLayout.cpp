#include "view/RoomLayout.h"

#include <algorithm>
#include <cmath>

namespace ssa {
namespace {

constexpr float kPi = 3.14159265358979323846f;
constexpr float kCentreToleranceDeg = 1.0f;

float wrap360(float deg) {
    float a = std::fmod(deg, 360.0f);
    if (a < 0.0f) a += 360.0f;
    return a;
}

float wrap180(float deg) {
    return wrap360(deg + 180.0f) - 180.0f;
}

bool isCentreChannel(const ChannelInfo& ch) {
    if (ch.type == "lfe") return false;
    return std::fabs(wrap180(ch.azimuth)) <= kCentreToleranceDeg;
}

Vec2 fromPolar(float angleDeg, float magnitude) {
    const float rad = angleDeg * kPi / 180.0f;
    return { std::sin(rad) * magnitude, std::cos(rad) * magnitude };
}

float clamp01(float v) {
    if (v < 0.0f) return 0.0f;
    if (v > 1.0f) return 1.0f;
    return v;
}

struct Candidate {
    const ChannelInfo* ch = nullptr;
    float level = 0.0f;
    float spl = -144.0f;
    float angle = 0.0f; // degrees clockwise from front, [0, 360)
};

// Square-room presentation uses fixed diagonals rather than the ITU azimuths:
// every corner channel sits on a 45 degree diagonal, the side channels sit on
// the 90 degree axis. That is what makes an all-equal bed read as a square.
bool squareRoomAngle(const std::string& id, float& degrees) {
    if (id == "C")   { degrees = 0.0f;    return true; }
    if (id == "L")   { degrees = -45.0f;  return true; }
    if (id == "R")   { degrees = 45.0f;   return true; }
    if (id == "Ls")  { degrees = -135.0f; return true; }
    if (id == "Rs")  { degrees = 135.0f;  return true; }
    if (id == "Lss") { degrees = -90.0f;  return true; }
    if (id == "Rss") { degrees = 90.0f;   return true; }
    if (id == "Lsr") { degrees = -135.0f; return true; }
    if (id == "Rsr") { degrees = 135.0f;  return true; }
    if (id == "Tfl") { degrees = -45.0f;  return true; }
    if (id == "Tfr") { degrees = 45.0f;   return true; }
    if (id == "Trl") { degrees = -135.0f; return true; }
    if (id == "Trr") { degrees = 135.0f;  return true; }
    // 7.1.2 overhead pair: top-middle speakers sit on the left/right axis,
    // mirroring the side surrounds of the bed.
    if (id == "Tsl") { degrees = -90.0f;  return true; }
    if (id == "Tsr") { degrees = 90.0f;   return true; }
    return false;
}

// Project a polar point onto the square of half-width `magnitude` in the same
// direction, so a channel at any azimuth reaches the square edge at full scale
// and the side channels are shortened by 1/sqrt(2) relative to the corners.
Vec2 toSquareContour(float angleDeg, float magnitude) {
    const Vec2 dir = fromPolar(angleDeg, 1.0f);
    const float s = std::max(std::fabs(dir.x), std::fabs(dir.y));
    if (s < 1e-6f) return { 0.0f, 0.0f };
    return { dir.x * magnitude / s, dir.y * magnitude / s };
}

} // namespace

std::vector<float> polygonSlotAngles(int sides) {
    std::vector<float> angles;
    if (sides <= 0) return angles;

    if (sides < 3) {
        // Degenerate layouts: keep everything on the front/back axis.
        for (int i = 0; i < sides; ++i)
            angles.push_back(i == 0 ? 0.0f : 180.0f);
        return angles;
    }

    const float step = 360.0f / static_cast<float>(sides);
    const float halfStep = 180.0f / static_cast<float>(sides);
    for (int i = 0; i < sides; ++i)
        angles.push_back(halfStep + step * static_cast<float>(i));
    return angles;
}

int perimeterChannelCount(const LayerConfig& layer) {
    int count = 0;
    for (const auto& ch : layer.channels) {
        if (ch.type == "lfe") continue;
        if (isCentreChannel(ch)) continue;
        ++count;
    }
    return count;
}

LayerPlacement placeLayer(SpaceMode mode, const LayerConfig& layer,
                          const SpatialData2D& data, float inset) {
    LayerPlacement out;

    std::vector<Candidate> ring;
    std::vector<Candidate> centres;
    std::vector<Candidate> extras;

    for (size_t i = 0; i < layer.channels.size(); ++i) {
        const auto& ch = layer.channels[i];
        Candidate cand;
        cand.ch = &ch;
        cand.angle = wrap360(ch.azimuth);
        if (i < data.channelVectors.size()) {
            cand.level = clamp01(data.channelVectors[i].radius);
            cand.spl = data.channelVectors[i].spl;
        }

        if (ch.type == "lfe") {
            extras.push_back(cand);
        } else if (isCentreChannel(ch)) {
            centres.push_back(cand);
        } else {
            ring.push_back(cand);
        }
    }

    // Channels always enter the outline in rotational order, so the polygon
    // never self-intersects. The centre channel sits at 0 degrees, i.e. the
    // front, and therefore becomes the roof apex.
    std::sort(ring.begin(), ring.end(),
              [](const Candidate& a, const Candidate& b) { return a.angle < b.angle; });

    std::vector<Candidate> nodes = ring;

    if (mode == SpaceMode::SquareRoom) {
        // Every channel gets its presentation diagonal: corners at +-45 and
        // +-135, side channels on +-90, regardless of the configured azimuth.
        for (auto& n : nodes) {
            float a = 0.0f;
            if (squareRoomAngle(n.ch->id, a))
                n.angle = wrap360(a);
        }
        for (auto& c : centres) {
            float a = 0.0f;
            if (squareRoomAngle(c.ch->id, a))
                c.angle = wrap360(a);
        }
    } else if (mode != SpaceMode::PolarRings && ring.size() >= 3) {
        // Snap the perimeter onto a regular polygon so the room shape follows
        // the channel count (5.1 -> square, 7.1 -> hexagon) instead of the raw
        // ITU azimuths (which would give a trapezoid). Two-channel layers
        // (7.1.2 top) have no polygon to snap to, so they keep their azimuths.
        const auto slots = polygonSlotAngles(static_cast<int>(ring.size()));
        for (size_t i = 0; i < nodes.size() && i < slots.size(); ++i)
            nodes[i].angle = slots[i];
    }

    for (const auto& c : centres)
        nodes.push_back(c);

    std::sort(nodes.begin(), nodes.end(),
              [](const Candidate& a, const Candidate& b) { return a.angle < b.angle; });

    out.perimeter.reserve(nodes.size());
    out.nominal.reserve(nodes.size());
    std::vector<bool> centreFlag;
    centreFlag.reserve(nodes.size());
    for (const auto& n : nodes) {
        const float magnitude = clamp01(n.level) * inset;
        Vec2 pos;
        Vec2 nominal;
        if (mode == SpaceMode::SquareRoom) {
            // Level contours are squares at full scale, so a 0 dBFS channel
            // lands on the full-scale watermark and a calibration-level channel
            // lands on the calibration watermark, whatever its azimuth.
            pos = toSquareContour(n.angle, magnitude);
            nominal = toSquareContour(n.angle, inset);
        } else {
            pos = fromPolar(n.angle, magnitude);
            nominal = fromPolar(n.angle, inset);
        }
        out.perimeter.push_back({ n.ch->id, pos, n.level, n.spl });
        out.nominal.push_back(nominal);
        centreFlag.push_back(isCentreChannel(*n.ch));
    }

    // LFE is not part of the spatial outline: park it at the rear centre.
    for (const auto& e : extras) {
        out.extras.push_back({ e.ch->id, fromPolar(180.0f, 0.30f * inset), e.level, e.spl });
    }

    // Correlation for every ring edge, so the UI can bow each side by the phase
    // relationship of the two channels that meet there. The centre channel is
    // skipped: it is an apex marker, not a corner of the closed room, so its
    // neighbours (L and R) end up sharing one edge.
    const size_t count = out.perimeter.size();
    out.edgeCorrelation.assign(count, 0.0f);
    for (size_t i = 0; i < count; ++i) {
        size_t j = (i + 1) % count;
        size_t guard = 0;
        while (centreFlag[j] && guard++ < count)
            j = (j + 1) % count;
        if (j == i) continue;

        const std::string& a = out.perimeter[i].id;
        const std::string& b = out.perimeter[j].id;
        auto it = data.phaseCorrelations.find(a + "-" + b);
        if (it == data.phaseCorrelations.end())
            it = data.phaseCorrelations.find(b + "-" + a);
        if (it != data.phaseCorrelations.end())
            out.edgeCorrelation[i] = it->second;
    }

    return out;
}

} // namespace ssa
