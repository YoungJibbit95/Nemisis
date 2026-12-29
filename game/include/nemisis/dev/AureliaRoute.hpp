#pragma once
#include "nemisis/dev/LoreCameraSurvey.hpp"

namespace nemisis::dev {

// Indexed by submitted frame so a slower GPU visits exactly the same poses.
// Distances use the walkable centreline including stair and bridge heights.
// Unwrapped yaw keeps turns across the south axis continuous.
struct RouteKey {
    std::uint32_t frame;
    SurveyCamera camera;
};
inline constexpr RouteKey kAureliaRoute[] = {
    {128, {"Mercato", {-20.0F, 1.66F, 11.0F}, -93.0F, -4.0F}},
    {168, {"Tessuti", {-24.0F, 1.66F, 11.0F}, -135.0F, -5.0F}},
    {222, {"Fiera", {-26.0F, 1.66F, 6.0F}, -155.0F, -9.0F}},
    {282, {"Erbe", {-26.0F, 1.66F, 0.0F}, -103.0F, 3.0F}},
    {327, {"Botteghe", {-28.0F, 1.66F, 4.0F}, -72.0F, -6.0F}},
    {369, {"Uscita", {-32.0F, 1.66F, 5.0F}, -72.0F, 1.0F}},
    {398, {"Piazza", {-34.0F, 1.66F, 7.0F}, -90.0F, 2.0F}},
    {508, {"Palazzi", {-45.0F, 1.66F, 7.0F}, -111.0F, 5.0F}},
    {635, {"Parco", {-57.65F, 1.66F, 7.0F}, -52.0F, -6.0F}},
    {685, {"Prato", {-57.65F, 1.66F, 12.0F}, -77.0F, -11.0F}},
    {779, {"Viale", {-67.0F, 1.66F, 12.0F}, -97.0F, -3.0F}},
    {859, {"Belvedere", {-75.0F, 1.66F, 12.0F}, -83.0F, 3.0F}},
    {939, {"Pergola", {-83.0F, 1.66F, 12.0F}, -101.0F, -5.0F}},
    {987, {"Tempietto", {-87.7F, 1.66F, 11.22F}, -114.0F, 2.0F}},
    {1006, {"Gradini", {-89.5F, 2.02F, 11.22F}, -121.0F, -6.0F}},
    {1054, {"Terrazza", {-94.25F, 2.02F, 11.22F}, -164.0F, -9.0F}},
    {1140, {"Giardino", {-94.25F, 2.02F, 2.65F}, -157.0F, -12.0F}},
    {1161, {"Siepe", {-94.25F, 1.66F, 0.65F}, -144.0F, -7.0F}},
    {1182, {"Incrocio", {-95.0F, 1.66F, 0.0F}, -113.0F, -4.0F}},
    {1242, {"Pineta", {-89.0F, 1.66F, 0.0F}, -147.0F, -3.0F}},
    {1352, {"Cipressi", {-89.0F, 1.66F, -11.0F}, -208.0F, -5.0F}},
    {1432, {"Vasca", {-97.0F, 1.66F, -11.0F}, -192.0F, -3.0F}},
    {1540, {"PonteSud", {-97.0F, 1.74F, -21.7F}, -180.0F, -5.0F}},
    {1552, {"ArcoSud", {-97.0F, 1.82F, -22.3F}, -177.0F, -5.0F}},
    {1620, {"Ponte", {-97.0F, 1.9F, -29.0F}, -157.0F, -9.0F}},
    {1688, {"ArcoNord", {-97.0F, 1.82F, -35.7F}, -148.0F, -6.0F}},
    {1700, {"PonteNord", {-97.0F, 1.74F, -36.3F}, -138.0F, -6.0F}},
    {1768, {"Lungolago", {-97.0F, 1.66F, -43.0F}, -107.0F, -3.0F}},
    {1781, {"Passeggio", {-97.0F, 1.66F, -43.82F}, -88.0F, -3.0F}},
    {1805, {"Vento", {-99.33F, 1.66F, -44.01F}, -95.0F, -5.0F}},
    {1834, {"Glicine", {-102.0F, 1.66F, -44.86F}, -91.0F, -4.0F}},
    {1873, {"Scorcio", {-105.8F, 1.66F, -45.65F}, -73.0F, -5.0F}},
    {1909, {"Riva", {-108.95F, 1.66F, -44.12F}, -67.0F, -9.0F}},
    {1932, {"Canneto", {-111.22F, 1.66F, -44.32F}, -75.0F, -8.0F}},
    {1960, {"Sassi", {-113.84F, 1.66F, -45.25F}, -83.0F, -7.0F}},
    {1982, {"Olivo", {-116.0F, 1.66F, -45.65F}, -91.0F, 0.0F}},
    {2032, {"Sentiero", {-121.0F, 1.66F, -45.65F}, -70.0F, -7.0F}},
    {2067, {"ApprodoEst", {-124.47F, 1.66F, -45.8F}, -44.0F, -5.0F}},
    {2079, {"Bivio", {-125.38F, 1.66F, -45.22F}, -31.0F, -7.0F}},
    {2091, {"Levante", {-125.71F, 1.66F, -44.46F}, -18.0F, -8.0F}},
    {2111, {"Roccia", {-125.74F, 1.66F, -42.56F}, -24.0F, -8.0F}},
    {2123, {"Spalla", {-126.1F, 1.66F, -41.78F}, -37.0F, -8.0F}},
    {2142, {"Canale", {-127.95F, 1.691F, -41.7F}, -15.0F, -9.0F}},
    {2154, {"Pedana", {-127.95F, 1.691F, -40.66F}, 0.0F, -8.0F}},
    {2166, {"Scala", {-127.95F, 1.846F, -39.96F}, 9.0F, -7.0F}},
    {2183, {"Rosa", {-127.95F, 2.052F, -38.37F}, 17.0F, -6.0F}},
    {2195, {"Lago", {-127.95F, 2.052F, -37.82F}, 24.0F, -5.0F}},
};
inline constexpr auto kAureliaRouteFrames = std::end(kAureliaRoute)[-1].frame + 97U;

[[nodiscard]] inline SurveyCamera aureliaCamera(std::uint64_t frame) {
    const auto* next = std::lower_bound(std::begin(kAureliaRoute), std::end(kAureliaRoute), frame,
        [](const RouteKey& key, auto index) { return key.frame < index; });
    if (next == std::end(kAureliaRoute)) return next[-1].camera;
    if (next == std::begin(kAureliaRoute) || next->frame == frame) return next->camera;
    const auto& prior = next[-1];
    const float t = float(frame - prior.frame) / float(next->frame - prior.frame);
    const auto& a = prior.camera;
    const auto& b = next->camera;
    const float turn = t * t * (3.F - 2.F * t);
    return {a.station, a.eye + (b.eye - a.eye) * t,
            std::lerp(a.yawDegrees, b.yawDegrees, turn),
            std::lerp(a.pitchDegrees, b.pitchDegrees, turn)};
}

} // namespace nemisis::dev
