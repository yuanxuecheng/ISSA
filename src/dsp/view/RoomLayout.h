#pragma once

#include "common/ChannelConfig.h"
#include "common/SpatialData2D.h"

#include <string>
#include <vector>

namespace ssa {

// Three presentation spaces for the plan-view (2D) SSA display.
enum class SpaceMode {
    SquareRoom = 0,  // RTW 5.1.4 style: rectangular room, corner speakers, house outline
    PolarRings = 1,  // circular polar space with faint reference rings
    PolygonRoom = 2  // regular polygon room that follows the channel count
};

// Normalised plan-view vector: +x = right, +y = front.
struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;
};

struct PlacedChannel {
    std::string id;
    Vec2 pos;              // |pos| == 1.0 means full scale (0 dBFS)
    float level = 0.0f;    // 0..1, 0 dBFS == 1
    float spl = -144.0f;   // dB
};

struct LayerPlacement {
    // Polygon vertices in drawing order, clockwise starting from the front.
    // The centre channel (when present) is the first vertex and forms the roof apex.
    std::vector<PlacedChannel> perimeter;
    // Non-directional markers (LFE), drawn but excluded from the outline.
    std::vector<PlacedChannel> extras;
    // Full-scale outline (level == 1) in the same order as `perimeter`.
    std::vector<Vec2> nominal;
    // Phase correlation of the edge from perimeter[i] to perimeter[i+1], in
    // [-1, 1]. +1 means the two channels are fully correlated (edge bows
    // outward), -1 means anti-phase (edge bows inward), 0 draws it straight.
    std::vector<float> edgeCorrelation;
};

// Number of directional perimeter channels of a layer (LFE and centre excluded).
int perimeterChannelCount(const LayerConfig& layer);

// Slot angles (degrees clockwise from front) for a regular `sides`-gon whose
// front edge is flat: 4 -> 45/135/225/315, 6 -> 30/90/150/210/270/330.
std::vector<float> polygonSlotAngles(int sides);

// Map one layer's channels into a presentation space.
// `inset` shrinks the whole layer, used to nest the top layer inside the room.
LayerPlacement placeLayer(SpaceMode mode, const LayerConfig& layer,
                          const SpatialData2D& data, float inset = 1.0f);

} // namespace ssa
