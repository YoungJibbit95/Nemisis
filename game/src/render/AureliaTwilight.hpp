#pragma once

#include "novacore/render/DaylightWeather.hpp"
#include "novacore/world/WorldDocument.hpp"

#if defined(NOVACORE_RENDER_HAS_DOWNLIGHTS)
#include <algorithm>
#include <array>
#include <cmath>
#include <span>

namespace nemisis::render::twilight {
using novacore::math::Vec3;
using novacore::render::RenderPointLight;

inline float ease(float t) {
    t = std::clamp(t, 0.F, 1.F);
    return t * t * (3.F - 2.F * t);
}

// One extra candidate defines the spatial fade at the capacity boundary.
// No frame history, view direction or source order is needed to choose the
// lights. A tie at the last slot fades to zero on both sides of the swap.
class NearbyLights {
    struct Entry {
        float distance2{};
        RenderPointLight light{};
    };
    static constexpr auto capacity = std::tuple_size_v<decltype(novacore::render::RenderWorldLighting::pointLights)>;
    std::array<Entry, capacity + 1> nearest_{};
    std::size_t count_{};
    Vec3 eye_;

    void offer(Vec3 p, float radius, Vec3 tint, float intensity, float shade = 0,
               [[maybe_unused]] Vec3 up = {0,1,0}) {
        const float distance2 = (p - eye_).lengthSquared();
        if (!(distance2 < 52.F * 52.F) || !(radius > 0.F)) return;
        // A visible lamp head can appear across the lake. Recessed fixtures
        // only need to compete near the surfaces they illuminate.
        const float score = distance2 * (shade > 0 ? 1.F : 2.25F);
        if (score >= 52.F * 52.F) return;
        auto at = count_;
        while (at && nearest_[at - 1].distance2 > score) {
            if (at < nearest_.size()) nearest_[at] = nearest_[at - 1];
            --at;
        }
        if (at >= nearest_.size()) return;
        nearest_[at] = {score, {p, radius, tint, intensity, true, shade}};
#if defined(NOVACORE_RENDER_HAS_DIRECTED_LANTERNS)
        nearest_[at].light.emitterUp = up;
#endif
        count_ = std::min(count_ + 1, nearest_.size());
    }

public:
    explicit NearbyLights(Vec3 eye) : eye_(eye) {}
    void consider(const novacore::world::WorldObject& object) {
        const auto* mesh = std::get_if<novacore::world::WorldMeshInstance>(&object.data);
        if (!mesh) return;
        const auto& id = mesh->assetId;
        const auto height = mesh->scale.y;
        if (!(height > 0.F) || !std::isfinite(height)) return;
        const auto p = object.position;
        if (id == "env_aur_passeggio_lampione") {
            // passeggio.py: glazing from 2.39 to 2.75 m. Transform the
            // socket by the same roll, pitch, yaw order as the instance.
            const auto a = mesh->rotationDegrees * .01745329252F;
            const auto x = -std::sin(a.z), y = std::cos(a.z);
            const Vec3 axis{x * std::cos(a.y) + y * std::sin(a.x) * std::sin(a.y),
                            y * std::cos(a.x),
                            y * std::sin(a.x) * std::cos(a.y) - x * std::sin(a.y)};
            // Scene-linear radiant intensity. About 3.2 at the base before
            // the pedestal shadow (21 / 2.57²). Scale by area so resized
            // lanterns keep that exposure. The 9 m reach is a smooth cutoff.
            offer(p + axis * (2.57F * height), 9.F * height, {1.F, .53F, .19F},
                  21.F * height * height, .18F * height, axis);
        } else if (id == "env_aur_canopy_ochre" || id == "env_aur_canopy_red" ||
                   id == "env_aur_passeggio_tenda") {
            offer(p - Vec3{0,.23F * height,0}, 6.9F, {1.F,.64F,.34F}, 8.5F);
        } else if (id == "env_aur_galleria_vault" || id == "env_aur_galleria_vault_breach") {
            offer(p - Vec3{0,.38F * height,0}, 14.F, {1.F,.72F,.49F}, 33.F);
        } else if (object.name == "Galleria arcade pier" && object.textureAssetId == "tex_acg_limestone_check_basecolor") {
            offer(p + Vec3{mesh->scale.x * .64F,height * .44F,0}, 7.7F, {1.F,.59F,.29F}, 10.F);
        }
    }

    void append(novacore::render::RenderWorldLighting& lights, float strength) const {
        if (lights.pointLightCount >= capacity) return;
        const auto room = capacity - lights.pointLightCount;
        const float edge = count_ > room ? nearest_[room].distance2 : 52.F * 52.F;
        const float width = std::max(32.F, .56F * edge);
        for (std::size_t i = 0; i < std::min(room, count_); ++i) {
            auto light = nearest_[i].light;
            light.intensity *= strength * ease((edge - nearest_[i].distance2) / width);
            if (light.intensity > 0.F) lights.pointLights[lights.pointLightCount++] = light;
        }
    }
};

inline void illuminate(novacore::render::RenderFrameInfo& frame,
                       std::span<const novacore::world::WorldObject> objects,
                       const novacore::render::DaylightSample& sample) {
    const float elevation = sample.elevationDegrees;
    if (!std::isfinite(elevation) || elevation >= 8.F) return;
    const float dusk = ease((8.F - elevation) / 12.F);
    // Keep a cooler minimum illumination under the arcades. Do not feed
    // lamp intensity into the meter or replace the solar orbit. R58 meters
    // the resulting linear scene as the light gradually changes.
    auto& l = frame.lighting;
    l.duskBlend = dusk;
    const float twilight = dusk * (.40F + .60F * ease((elevation + 16.F) / 12.F));
    const float skyLight = twilight * (1.F - .48F * sample.weather.precipitation);
    const Vec3 blue{.042F,.067F,.139F};
    const Vec3 band{.117F,.073F,.088F};
    auto add = [](auto& rgb, Vec3 c) { rgb[0] += c.x; rgb[1] += c.y; rgb[2] += c.z; };
    add(frame.sky.zenithColor, blue * skyLight);
    add(frame.sky.horizonColor, band * skyLight);
    add(frame.sky.groundColor, blue * (.16F * skyLight));
    l.ambientRadiance = l.ambientRadiance + Vec3{.095F,.13F,.21F} * skyLight;
    l.fillRadiance = l.fillRadiance + blue * skyLight;
    l.heightFog.radiance = l.heightFog.radiance * (1.F - .48F * dusk) + blue * (.57F * skyLight);
    l.heightFog.anisotropy *= 1.F - .56F * dusk;
    frame.bloomThreshold = std::lerp(frame.bloomThreshold, .68F, dusk);
    frame.bloomStrength = std::lerp(frame.bloomStrength, .19F, dusk);
    NearbyLights selection(frame.camera3D.position);
    for (const auto& object : objects) selection.consider(object);
    selection.append(l, dusk);
}
} // namespace nemisis::render::twilight
#endif
