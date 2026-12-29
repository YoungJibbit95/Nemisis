#pragma once

#include "novacore/render/CameraProjection.hpp"
#include "novacore/world/WorldDocument.hpp"

#include <algorithm>
#include <cmath>
#include <string_view>

namespace nemisis::dev {

struct ErbaDrawDetail final {
    float heightScale = 1.0F;
    bool castsShadow = true;

    [[nodiscard]] bool visible() const { return heightScale > 0.0F; }
};

class ErbaDrawDistance final {
public:
    ErbaDrawDistance(std::string_view worldId, const novacore::render::RenderCamera3D& camera)
        : eye_(camera.position) {
        if (worldId != "aurelia-study" || !camera.enabled ||
            !std::isfinite(eye_.lengthSquared()) || !std::isfinite(camera.yawDegrees) ||
            !std::isfinite(camera.pitchDegrees) || !std::isfinite(camera.rollDegrees) ||
            !(camera.verticalFovDegrees > 1.0F && camera.verticalFovDegrees < 179.0F) ||
            !(camera.nearPlane > 0.0F && camera.farPlane > camera.nearPlane && std::isfinite(camera.farPlane))) {
            return;
        }
        constexpr float tanHalfReferenceFov = 0.70020754F; // 70 degrees.
        projectionScale_ = std::min(1.0F, novacore::render::cameraProjection(camera, 1, 1).verticalRayScale /
                                           tanHalfReferenceFov);
    }

    [[nodiscard]] ErbaDrawDetail operator()(const novacore::world::WorldObject& object,
                                            const novacore::world::WorldMeshInstance& mesh) const {
        if (projectionScale_ == 0.0F || !object.id.starts_with("aur-erba-")) return {};
        const float side = matSide(mesh.assetId);
        const auto scale = mesh.scale;
        const auto position = object.position;
        if (side == 0.0F || !std::isfinite(position.lengthSquared()) ||
            std::abs(position.y - 0.022F) > 0.002F ||
            mesh.rotationDegrees.lengthSquared() != 0.0F ||
            !(scale.x >= 0.5F && scale.x <= 2.0F && scale.z >= 0.5F && scale.z <= 2.0F &&
              scale.y >= 0.025F && scale.y <= 1.35F)) {
            return {};
        }

        // Use the nearest edge of the nominal square mat. Its actual bounds
        // are slightly smaller. Eye height gives high views more detail,
        // since shortening the blades changes their top-down footprint less.
        const auto delta = eye_ - position;
        const float x = std::max(0.0F, std::abs(delta.x) - side * 0.5F * scale.x);
        const float z = std::max(0.0F, std::abs(delta.z) - side * 0.5F * scale.z);
        const float heightAllowance = std::max(0.0F, std::abs(delta.y) - 2.0F) * 3.0F;
        // A trimmed mat keeps its footprint. Keep the shortest supported
        // viewing range even when the blades are flattened under the paving.
        const float distance = (std::sqrt(x * x + z * z) - heightAllowance) * projectionScale_ /
                               std::max(scale.y, 0.75F);

        // Erba's tallest blade spans at most 35 cm. At 1080p and a
        // 70-degree FOV that height projects to about 9 pixels at 31 m.
        constexpr float shadowDistance = 22.0F;
        constexpr float fadeStart = 31.0F;
        constexpr float fadeEnd = 55.0F;
        const bool castsShadow = distance < shadowDistance;
        if (distance <= fadeStart) return {1.0F, castsShadow};
        const float t = std::clamp((fadeEnd - distance) / (fadeEnd - fadeStart), 0.0F, 1.0F);
        const float heightScale = t * t * (3.0F - 2.0F * t);
        // Omit subpixel residuals before sending a nearly singular transform.
        const float cutoff = scale.y < 0.75F ? 0.025F / scale.y : 0.025F;
        return {heightScale >= cutoff ? heightScale : 0.0F, false};
    }

private:
    [[nodiscard]] static float matSide(std::string_view id) {
        if (id == "env_aur_erba_1m") return 1.0F;
        if (id == "env_aur_erba_2m") return 2.0F;
        if (id == "env_aur_erba_4m") return 4.0F;
        return 0.0F;
    }

    novacore::math::Vec3 eye_{};
    float projectionScale_ = 0.0F;
};

} // namespace nemisis::dev
