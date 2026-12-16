#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "router/MultichannelRouter.h"
#include "view/RoomLayout.h"

extern int g_testsPassed;
extern int g_testsFailed;

#define CHECK(cond) do { \
    if (!(cond)) { \
        printf("    ASSERTION FAILED: %s at %s:%d\n", #cond, __FILE__, __LINE__); \
        ++g_testsFailed; \
    } else { \
        ++g_testsPassed; \
    } \
} while(0)

#define CHECK_NEAR(val, expected, tolerance) do { \
    float _v = (val); \
    float _e = (expected); \
    float _t = (tolerance); \
    if (std::abs(_v - _e) > _t) { \
        printf("    ASSERTION FAILED: |%f - %f| > %f at %s:%d\n", _v, _e, _t, __FILE__, __LINE__); \
        ++g_testsFailed; \
    } else { \
        ++g_testsPassed; \
    } \
} while(0)

namespace {

constexpr float kPi = 3.14159265358979323846f;

float magnitudeOf(const ssa::Vec2& v) {
    return std::sqrt(v.x * v.x + v.y * v.y);
}

// In the square room the level contours are squares, so the distance that
// matters is the Chebyshev one: 1.0 means "on the 0 dBFS square".
float chebyshevOf(const ssa::Vec2& v) {
    return std::max(std::fabs(v.x), std::fabs(v.y));
}

// Angle in degrees clockwise from front, derived back from the vector.
float angleOf(const ssa::Vec2& v) {
    float deg = std::atan2(v.x, v.y) * 180.0f / kPi;
    if (deg < 0.0f) deg += 360.0f;
    return deg;
}

// Build spatial data where every channel has the same level.
ssa::SpatialData2D uniformData(size_t count, float level) {
    ssa::SpatialData2D data;
    data.channelVectors.resize(count);
    for (auto& v : data.channelVectors) {
        v.radius = level;
        v.spl = -60.0f + 60.0f * level;
    }
    return data;
}

const ssa::PlacedChannel* findChannel(const ssa::LayerPlacement& p, const std::string& id) {
    for (const auto& c : p.perimeter)
        if (c.id == id) return &c;
    for (const auto& c : p.extras)
        if (c.id == id) return &c;
    return nullptr;
}

} // namespace

void test_polygon_slot_angles() {
    printf("  [RUN] test_polygon_slot_angles\n");

    auto square = ssa::polygonSlotAngles(4);
    CHECK(square.size() == 4);
    CHECK_NEAR(square[0], 45.0f, 0.001f);
    CHECK_NEAR(square[1], 135.0f, 0.001f);
    CHECK_NEAR(square[2], 225.0f, 0.001f);
    CHECK_NEAR(square[3], 315.0f, 0.001f);

    auto hex = ssa::polygonSlotAngles(6);
    CHECK(hex.size() == 6);
    CHECK_NEAR(hex[0], 30.0f, 0.001f);
    CHECK_NEAR(hex[5], 330.0f, 0.001f);
}

void test_square_room_514() {
    printf("  [RUN] test_square_room_514\n");

    auto cfg = ssa::MultichannelRouter::buildDefaultConfig514();
    const auto& middle = cfg.layers.at("middle");
    auto data = uniformData(middle.channels.size(), 1.0f);

    auto placement = ssa::placeLayer(ssa::SpaceMode::SquareRoom, middle, data);

    // 4 corners + centre apex, LFE kept out of the outline.
    CHECK(placement.perimeter.size() == 5);
    CHECK(placement.extras.size() == 1);
    CHECK(placement.nominal.size() == placement.perimeter.size());

    CHECK(placement.perimeter.front().id == "C");
    CHECK_NEAR(angleOf(placement.perimeter.front().pos), 0.0f, 0.5f);

    // Full scale means "on the 0 dBFS square" for every channel, so the apex
    // and the corners all sit on the same level contour even though the corner
    // channels are 1.414 times further from the centre.
    for (const auto& ch : placement.perimeter)
        CHECK_NEAR(chebyshevOf(ch.pos), 1.0f, 0.001f);

    auto* l = findChannel(placement, "L");
    auto* r = findChannel(placement, "R");
    auto* ls = findChannel(placement, "Ls");
    auto* rs = findChannel(placement, "Rs");
    CHECK(l && r && ls && rs);
    if (l && r && ls && rs) {
        CHECK_NEAR(angleOf(r->pos), 45.0f, 0.5f);
        CHECK_NEAR(angleOf(rs->pos), 135.0f, 0.5f);
        CHECK_NEAR(angleOf(ls->pos), 225.0f, 0.5f);
        CHECK_NEAR(angleOf(l->pos), 315.0f, 0.5f);
        CHECK(r->pos.x > 0.0f && r->pos.y > 0.0f);   // front right
        CHECK(ls->pos.x < 0.0f && ls->pos.y < 0.0f); // rear left
    }
}

void test_polygon_room_714() {
    printf("  [RUN] test_polygon_room_714\n");

    auto cfg = ssa::MultichannelRouter::buildDefaultConfig714();
    const auto& middle = cfg.layers.at("middle");
    CHECK(ssa::perimeterChannelCount(middle) == 6);

    auto data = uniformData(middle.channels.size(), 1.0f);
    auto placement = ssa::placeLayer(ssa::SpaceMode::PolygonRoom, middle, data);

    CHECK(placement.perimeter.size() == 7); // hexagon + roof apex
    CHECK(placement.perimeter.front().id == "C");

    const char* expectedOrder[] = {"C", "R", "Rss", "Rsr", "Lsr", "Lss", "L"};
    for (int i = 0; i < 7; ++i)
        CHECK(placement.perimeter[i].id == expectedOrder[i]);

    for (const auto& ch : placement.perimeter)
        CHECK_NEAR(magnitudeOf(ch.pos), 1.0f, 0.001f);
}

void test_polar_uses_true_azimuth() {
    printf("  [RUN] test_polar_uses_true_azimuth\n");

    auto cfg = ssa::MultichannelRouter::buildDefaultConfig514();
    const auto& middle = cfg.layers.at("middle");
    auto data = uniformData(middle.channels.size(), 1.0f);

    auto placement = ssa::placeLayer(ssa::SpaceMode::PolarRings, middle, data);
    CHECK(placement.perimeter.size() == 5);

    auto* ls = findChannel(placement, "Ls");
    CHECK(ls != nullptr);
    if (ls != nullptr) {
        // ITU azimuth -110 deg -> 250 deg clockwise from front, rear left.
        CHECK_NEAR(angleOf(ls->pos), 250.0f, 0.5f);
        CHECK(ls->pos.x < 0.0f);
        CHECK(ls->pos.y < 0.0f);
    }

    // Polar mode keeps the real L/R azimuth instead of the 45 deg square slot.
    auto* r = findChannel(placement, "R");
    CHECK(r != nullptr);
    if (r != nullptr)
        CHECK_NEAR(angleOf(r->pos), 30.0f, 0.5f);
}

void test_level_and_inset_scaling() {
    printf("  [RUN] test_level_and_inset_scaling\n");

    auto cfg = ssa::MultichannelRouter::buildDefaultConfig514();
    const auto& middle = cfg.layers.at("middle");
    const auto& top = cfg.layers.at("top");

    auto half = uniformData(middle.channels.size(), 0.5f);
    auto p = ssa::placeLayer(ssa::SpaceMode::SquareRoom, middle, half);
    for (const auto& ch : p.perimeter)
        CHECK_NEAR(chebyshevOf(ch.pos), 0.5f, 0.001f);

    // The top layer is nested inside the room at 58 % of full scale.
    auto full = uniformData(top.channels.size(), 1.0f);
    auto pt = ssa::placeLayer(ssa::SpaceMode::SquareRoom, top, full, 0.58f);
    CHECK(pt.perimeter.size() == 4);
    for (const auto& ch : pt.perimeter)
        CHECK_NEAR(chebyshevOf(ch.pos), 0.58f, 0.001f);
    for (const auto& n : pt.nominal)
        CHECK_NEAR(chebyshevOf(n), 0.58f, 0.001f);
}

void test_51_has_no_top_layer() {
    printf("  [RUN] test_51_has_no_top_layer\n");

    auto cfg = ssa::MultichannelRouter::buildDefaultConfig51();
    CHECK(cfg.layers.find("top") == cfg.layers.end());

    ssa::LayerConfig emptyTop;
    auto data = uniformData(0, 0.0f);
    auto placement = ssa::placeLayer(ssa::SpaceMode::PolygonRoom, emptyTop, data);
    CHECK(placement.perimeter.empty());
    CHECK(placement.extras.empty());

    const auto& middle = cfg.layers.at("middle");
    auto midData = uniformData(middle.channels.size(), 1.0f);
    auto midPlacement = ssa::placeLayer(ssa::SpaceMode::PolygonRoom, middle, midData);
    CHECK(midPlacement.perimeter.size() == 5); // square + apex

    // LFE is a marker only and never joins the outline.
    CHECK(midPlacement.extras.size() == 1);
    CHECK(midPlacement.extras.front().id == "LFE");
}

void test_silence_collapses_outline() {
    printf("  [RUN] test_silence_collapses_outline\n");

    auto cfg = ssa::MultichannelRouter::buildDefaultConfig714();
    const auto& middle = cfg.layers.at("middle");
    auto data = uniformData(middle.channels.size(), 0.0f);

    auto placement = ssa::placeLayer(ssa::SpaceMode::PolygonRoom, middle, data);
    for (const auto& ch : placement.perimeter)
        CHECK_NEAR(magnitudeOf(ch.pos), 0.0f, 0.0001f);
}

void test_edge_correlation_mapping() {
    printf("  [RUN] test_edge_correlation_mapping\n");

    auto cfg = ssa::MultichannelRouter::buildDefaultConfig714();
    const auto& middle = cfg.layers.at("middle");

    auto data = uniformData(middle.channels.size(), 1.0f);
    // Correlation is stored keyed by pair id; the layout must pick it up in
    // either order and expose it per ring edge.
    data.phaseCorrelations["L-R"] = 0.75f;
    data.phaseCorrelations["Lss-L"] = -0.5f;   // reverse order on purpose

    auto placement = ssa::placeLayer(ssa::SpaceMode::SquareRoom, middle, data);
    CHECK(placement.edgeCorrelation.size() == placement.perimeter.size());

    int idxL = -1;
    int idxLss = -1;
    for (size_t i = 0; i < placement.perimeter.size(); ++i) {
        if (placement.perimeter[i].id == "L") idxL = static_cast<int>(i);
        if (placement.perimeter[i].id == "Lss") idxLss = static_cast<int>(i);
    }
    CHECK(idxL >= 0);
    CHECK(idxLss >= 0);

    // Edge starting at L runs to R (the next channel clockwise).
    if (idxL >= 0)
        CHECK_NEAR(placement.edgeCorrelation[static_cast<size_t>(idxL)], 0.75f, 0.0001f);
    if (idxLss >= 0)
        CHECK_NEAR(placement.edgeCorrelation[static_cast<size_t>(idxLss)], -0.5f, 0.0001f);

    // Channels with no correlation data stay straight.
    for (size_t i = 0; i < placement.perimeter.size(); ++i) {
        const std::string& id = placement.perimeter[i].id;
        if (id == "L" || id == "Lss") continue;
        CHECK_NEAR(placement.edgeCorrelation[i], 0.0f, 0.0001f);
    }
}

void test_square_room_714_is_shortened_sides() {
    printf("  [RUN] test_square_room_714_is_shortened_sides\n");

    auto cfg = ssa::MultichannelRouter::buildDefaultConfig714();
    const auto& middle = cfg.layers.at("middle");
    auto data = uniformData(middle.channels.size(), 1.0f);

    auto placement = ssa::placeLayer(ssa::SpaceMode::SquareRoom, middle, data);

    // All channels on the 0 dBFS square: the corners reach 1.414, the 90 degree
    // side channels only 1.0, which is exactly the 1/sqrt(2) shortening that
    // makes an all-equal bed render as a perfect square.
    for (const auto& ch : placement.perimeter)
        CHECK_NEAR(chebyshevOf(ch.pos), 1.0f, 0.001f);

    auto* r = findChannel(placement, "R");
    auto* rss = findChannel(placement, "Rss");
    CHECK(r && rss);
    if (r && rss) {
        CHECK_NEAR(magnitudeOf(r->pos), 1.414214f, 0.002f);
        CHECK_NEAR(magnitudeOf(rss->pos), 1.0f, 0.002f);
        CHECK_NEAR(angleOf(rss->pos), 90.0f, 0.5f);
    }
}

void test_square_room_712_top_pair() {
    printf("  [RUN] test_square_room_712_top_pair\n");

    auto cfg = ssa::MultichannelRouter::buildDefaultConfig712();
    CHECK(cfg.layers.count("middle") == 1);
    CHECK(cfg.layers.count("top") == 1);

    const auto& top = cfg.layers.at("top");
    auto data = uniformData(top.channels.size(), 1.0f);
    // Two overhead channels: they sit on the left/right axis of the square at
    // full scale, like the side surrounds of the bed.
    auto placement = ssa::placeLayer(ssa::SpaceMode::SquareRoom, top, data);
    CHECK(placement.perimeter.size() == 2);
    auto* tsl = findChannel(placement, "Tsl");
    auto* tsr = findChannel(placement, "Tsr");
    CHECK(tsl != nullptr);
    CHECK(tsr != nullptr);
    if (tsl != nullptr && tsr != nullptr) {
        CHECK_NEAR(chebyshevOf(tsl->pos), 1.0f, 0.001f);
        CHECK_NEAR(chebyshevOf(tsr->pos), 1.0f, 0.001f);
        CHECK_NEAR(angleOf(tsl->pos), 270.0f, 0.5f);
        CHECK_NEAR(angleOf(tsr->pos), 90.0f, 0.5f);
    }

    // The polygon view has no polygon for two points; azimuths stay as configured.
    auto poly = ssa::placeLayer(ssa::SpaceMode::PolygonRoom, top, data);
    auto* psl = findChannel(poly, "Tsl");
    auto* psr = findChannel(poly, "Tsr");
    CHECK(psl != nullptr);
    CHECK(psr != nullptr);
    if (psl != nullptr && psr != nullptr) {
        CHECK_NEAR(angleOf(psl->pos), 270.0f, 0.5f);
        CHECK_NEAR(angleOf(psr->pos), 90.0f, 0.5f);
    }
}

void run_layout_tests() {
    printf("\n[Room Layout Tests]\n");
    test_polygon_slot_angles();
    test_square_room_514();
    test_square_room_714_is_shortened_sides();
    test_polygon_room_714();
    test_polar_uses_true_azimuth();
    test_level_and_inset_scaling();
    test_51_has_no_top_layer();
    test_silence_collapses_outline();
    test_edge_correlation_mapping();
    test_square_room_712_top_pair();
}
