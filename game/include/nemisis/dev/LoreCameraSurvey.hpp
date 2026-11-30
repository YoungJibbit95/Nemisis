#pragma once

#include "novacore/math/Types.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <optional>
#include <string_view>

namespace nemisis::dev {

struct SurveyShot {
    std::string_view name;
    novacore::math::Vec3 start, end, interest;
};

// World metres, +Z north. Each shot holds the entry view for 16 ticks,
// dollies on the ground-side of its landmark for 64 and holds the exit for 16.
// Cuts between separate sites avoid travelling through walls and tree trunks.
inline constexpr std::uint32_t kSurveyShotTicks = 96;
inline constexpr std::array<SurveyShot, 5> kNysaSurvey{{
    {"lab_gate", {0,1.68F,-18}, {0,1.68F,-12.1F}, {0,2.1F,-8.65F}},
    {"field_leaves", {-40.6F,2.35F,-8.3F}, {-42.3F,2.1F,-6.8F}, {-45,2.45F,-4}},
    {"field_roots", {-41.9F,1.05F,-5.9F}, {-42.7F,.76F,-5.1F}, {-44.5F,.5F,-4.2F}},
    {"salvage", {-16.8F,1.72F,.1F}, {-17.3F,1.58F,2.1F}, {-20,1.13F,5}},
    {"field_lod", {-19.2F,1.68F,-5}, {-29.2F,1.68F,-5}, {-45,1.9F,-4}},
}};
inline constexpr std::array<SurveyShot, 5> kHelionSurvey{{
    {"customs_lane", {-14,1.68F,-15.8F}, {-14,1.68F,-10.6F}, {-14,1.65F,-3.7F}},
    {"wreck_tear", {-7.5F,1.8F,-16.3F}, {-8.85F,1.5F,-17.6F}, {-11.4F,1.55F,-18.45F}},
    {"cargo_crane", {2,2.35F,19.5F}, {4,2.15F,24}, {10,7.7F,32.5F}},
    {"customs_door_light", {-13.1F,1.68F,-14.4F}, {-13.8F,1.6F,-11.9F}, {-14,2.63F,-9.3F}},
    {"wreck_lod", {13.5F,1.68F,-18.75F}, {4,1.68F,-18.75F}, {-12,1.25F,-19}},
}};
// Additional art-review views for the expanded colony. These deliberately keep
// the original survey and performance routes unchanged.
inline constexpr std::array<SurveyShot, 13> kNysaColonySurvey{{
    {"colony_sky", {-8,3.2F,28}, {-5,3.2F,30}, {30,37,70}},
    {"main_lab_stairs", {-26,1.68F,20}, {-22,1.68F,17}, {-10,4.3F,9}},
    {"sample_lab_interior", {-44,1.68F,47.0F}, {-44.7F,1.68F,46.6F}, {-51.35F,1.30F,46.06F}},
    {"basalt_ridge", {-28,7.65F,-42}, {-26.5F,7.65F,-42}, {0,4,0}},
    {"eastern_wreck", {35,1.68F,21}, {38,1.68F,24}, {43,1.5F,29}},
    {"upper_lab_workbench", {-4,7.03F,4.6F}, {-4.6F,7.03F,4.2F}, {-7.35F,6.65F,2.98F}},
    {"utility_workbench", {46,1.68F,-44.9F}, {46.3F,1.68F,-44.8F}, {52.6F,1.3F,-44.1F}},
    {"wetland_drainage", {6,1.25F,29}, {4.5F,1.4F,27.8F}, {0,2,9}},
    {"sample_storage", {-40.0F,1.65F,42.9F}, {-38.15F,1.65F,43.75F}, {-37.1F,1.32F,46.65F}},
    {"sample_storage_lod", {-44.0F,1.65F,42.75F}, {-39.6F,1.65F,45.2F}, {-37.1F,1.30F,46.8F}},
    {"sample_lab_south_entry", {-45.3F,1.68F,25.3F}, {-44.5F,1.68F,30.3F}, {-44,2.0F,35}},
    {"sample_lab_north_entry", {-42.5F,1.68F,57.2F}, {-43.4F,1.68F,53.5F}, {-44,2.0F,49}},
    {"sample_optical_bench", {-48.8F,1.68F,46.2F}, {-49.65F,1.65F,45.38F}, {-51.95F,1.42F,43.54F}},
}};
inline constexpr std::uint32_t kSurveyFrames = kSurveyShotTicks * static_cast<std::uint32_t>(kNysaSurvey.size());
inline constexpr std::uint32_t kColonySurveyFrames =
    kSurveyShotTicks * static_cast<std::uint32_t>(kNysaColonySurvey.size());
static_assert(kNysaSurvey.size() == kHelionSurvey.size());

struct SurveyCamera {
    std::string_view station;
    novacore::math::Vec3 eye;
    float yawDegrees, pitchDegrees;
};

inline SurveyCamera surveyLookAt(std::string_view name, novacore::math::Vec3 eye, novacore::math::Vec3 interest) {
    const auto direction = interest - eye;
    constexpr float degrees = 57.2957795F;
    return {name, eye, std::atan2(direction.x, direction.z) * degrees,
            std::atan2(direction.y, std::hypot(direction.x, direction.z)) * degrees};
}

// Production Dev Range placements, seen at standing and inspection distance.
inline SurveyCamera a1ShowcaseCamera(std::uint64_t tick) {
    struct Station { std::string_view name; novacore::math::Vec3 eye, interest; };
    constexpr std::array<Station, 4> stations{{
        {"a1_operator_front", {-6.5F,1.57F,6.6F}, {-8,1.05F,9.5F}},
        {"a1_operator_three_quarter", {-6.4F,1.64F,8.7F}, {-8,1.24F,9.5F}},
        {"a1_equipment_side", {9.0F,1.14F,9.78F}, {8,.88F,9.5F}},
        {"a1_equipment_reverse", {7.22F,1.13F,9.0F}, {8,.88F,9.5F}},
    }};
    const auto& shot = stations[std::min<std::size_t>(tick / 32, stations.size() - 1)];
    return surveyLookAt(shot.name, shot.eye, shot.interest);
}

[[nodiscard]] inline std::optional<SurveyCamera> loreSurveyCamera(std::string_view slug, std::uint64_t tick,
                                                                  bool colony = false) {
    const auto frameCount = colony ? kColonySurveyFrames : kSurveyFrames;
    if (tick >= frameCount || (slug != "nysa" && slug != "helion")) return std::nullopt;
    if (colony && slug != "nysa") return std::nullopt;
    const auto* route = colony ? kNysaColonySurvey.data() :
        slug == "nysa" ? kNysaSurvey.data() : kHelionSurvey.data();
    const auto& shot = route[tick / kSurveyShotTicks];
    const float t = std::clamp((static_cast<float>(tick % kSurveyShotTicks) - 15.F) / 64.F, 0.F, 1.F);
    const auto eye = shot.start + (shot.end - shot.start) * (t * t * (3.F - 2.F * t));
    return surveyLookAt(shot.name, eye, shot.interest);
}
} // namespace nemisis::dev
