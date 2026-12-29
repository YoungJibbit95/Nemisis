#include "nemisis/dev/DevRangeRenderScene.hpp"
#include "nemisis/dev/HoloStepPresentation.hpp"
#include "AuthoredSceneDraws.hpp"
#include "nemisis/dev/OuterFacility.hpp"
#include "nemisis/dev/PrototypeAtmosphere.hpp"

#include "nemisis/player/PlayerFirstPersonRig.hpp"
#include "nemisis/player/ProjectMagazine.hpp"
#include "nemisis/player/ProjectTrigger.hpp"
#include "nemisis/player/PlayerView.hpp"
#include "nemisis/player/VesperCellPose.hpp"
#include "novacore/animation/GripProfile.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>
#include <string>
#include <stdexcept>

namespace nemisis::dev {

namespace {

constexpr std::array<float, 4> kArenaTint{0.46F, 0.54F, 0.55F, 1.0F};
constexpr std::array<float, 4> kActiveTargetTint{0.78F, 0.26F, 0.20F, 1.0F};
constexpr std::array<float, 4> kEliminatedTargetTint{0.20F, 0.20F, 0.20F, 1.0F};
constexpr std::array<float, 4> kDummyTargetTint{0.90F, 0.42F, 0.18F, 1.0F};
constexpr std::array<float, 4> kHumanoidTint{0.28F, 0.74F, 0.90F, 1.0F};
constexpr std::array<float, 4> kFloorTint{0.32F, 0.38F, 0.40F, 1.0F};
constexpr std::array<float, 4> kWallTint{0.36F, 0.44F, 0.47F, 1.0F};
constexpr std::array<float, 4> kCoverTint{0.42F, 0.48F, 0.45F, 1.0F};
constexpr std::array<float, 4> kRampTint{0.30F, 0.47F, 0.43F, 1.0F};
constexpr std::array<float, 4> kWeaponMeshTint{0.56F, 0.58F, 0.54F, 1.0F};
constexpr std::array<float, 4> kSmgMeshTint{0.42F, 0.54F, 0.58F, 1.0F};
constexpr std::array<float, 4> kSidearmMeshTint{0.58F, 0.54F, 0.48F, 1.0F};
constexpr std::array<float, 4> kArmsTint{0.48F, 0.52F, 0.48F, 1.0F};
constexpr std::array<float, 4> kAssetStagePlinthTint{0.18F, 0.22F, 0.23F, 1.0F};

struct StaticMeshPlacement final {
    std::string_view assetId;
    novacore::math::Vec3 position;
    novacore::math::Vec3 scale;
    float yawDegrees = 0.0F;
    std::array<float, 4> color;
    float pitchDegrees = 0.0F;
    float rollDegrees = 0.0F;
    float geometryHeight = 0.0F;
};

struct WeaponPickupPlacement final {
    novacore::math::Vec3 position;
    std::array<float, 4> color;
};

struct FirstPersonWeaponMount final {
    std::string_view assetId;
    std::string_view fallbackAssetId;
    novacore::math::Vec3 hipOffset;
    novacore::math::Vec3 adsOffset;
    novacore::math::Vec3 scale;
    float recoilYawScale = 0.50F;
    float recoilPitchScale = 0.38F;
    float reloadPitchDegrees = 8.0F;
    float reloadRollDegrees = 8.0F;
    std::array<float, 4> color;
    player::FirstPersonRigSocketLayout sockets{};
};

struct FirstPersonArmMount final {
    std::string_view assetId;
    novacore::math::Vec3 hipOffset;
    novacore::math::Vec3 adsOffset;
    novacore::math::Vec3 scale;
    std::array<float, 4> color;
};

struct FirstPersonBodyMount final {
    std::string_view assetId;
    std::string_view fallbackAssetId;
    novacore::math::Vec3 hipOffset;
    novacore::math::Vec3 adsOffset;
    novacore::math::Vec3 scale;
    std::array<float, 4> color;
};

struct FirstPersonCookedSocketRig final {
    std::optional<novacore::math::Vec3> muzzle;
    std::optional<novacore::math::Vec3> ejection;
    std::optional<novacore::math::Vec3> rightGrip;
    std::optional<novacore::math::Vec3> leftGrip;
    std::size_t socketCount = 0;
};

struct FirstPersonCookedArmsRig final {
    std::optional<novacore::math::Vec3> camera;
    std::optional<novacore::math::Vec3> weaponRoot;
    std::optional<novacore::math::Vec3> rightHand;
    std::optional<novacore::math::Vec3> leftHand;
    std::size_t socketCount = 0;
};

[[nodiscard]] float clamp01(float value) {
    return std::clamp(value, 0.0F, 1.0F);
}

[[nodiscard]] float degreesToRadians(float degrees) {
    constexpr float kPi = 3.14159265358979323846F;
    return degrees * (kPi / 180.0F);
}

[[nodiscard]] novacore::math::Vec3 rotateZ(novacore::math::Vec3 value, float rollDegrees) {
    const float r = degreesToRadians(rollDegrees);
    const float s = std::sin(r);
    const float c = std::cos(r);
    return {
        (value.x * c) - (value.y * s),
        (value.x * s) + (value.y * c),
        value.z,
    };
}

[[nodiscard]] novacore::math::Vec3 rotateX(novacore::math::Vec3 value, float pitchDegrees) {
    const float p = degreesToRadians(pitchDegrees);
    const float s = std::sin(p);
    const float c = std::cos(p);
    return {
        value.x,
        (value.y * c) - (value.z * s),
        (value.y * s) + (value.z * c),
    };
}

[[nodiscard]] novacore::math::Vec3 rotateY(novacore::math::Vec3 value, float yawDegrees) {
    const float y = degreesToRadians(yawDegrees);
    const float s = std::sin(y);
    const float c = std::cos(y);
    return {
        (value.x * c) + (value.z * s),
        value.y,
        (-value.x * s) + (value.z * c),
    };
}

[[nodiscard]] novacore::math::Vec3 mulVec3(
    novacore::math::Vec3 a,
    novacore::math::Vec3 b) {
    return {a.x * b.x, a.y * b.y, a.z * b.z};
}

[[nodiscard]] novacore::math::Vec3 transformMeshLocalPoint(
    novacore::math::Vec3 local,
    novacore::math::Vec3 scale,
    float yawDegrees,
    float pitchDegrees,
    float rollDegrees) {
    return rotateY(rotateX(rotateZ(mulVec3(local, scale), rollDegrees), pitchDegrees), yawDegrees);
}

[[nodiscard]] FirstPersonCookedSocketRig cookedSocketRig(
    const DevRangeRenderSceneDesc& desc,
    std::string_view assetId) {
    FirstPersonCookedSocketRig rig{};
    if (desc.meshCatalog == nullptr) {
        return rig;
    }
    const auto* source = desc.meshCatalog->findByAssetId(assetId);
    if (source == nullptr || !source->meshData.has_value()) {
        return rig;
    }
    for (const auto& marker : source->meshData->nodeMarkers) {
        if (marker.name.size() < 7U || marker.name.compare(0U, 7U, "socket_") != 0) {
            continue;
        }
        ++rig.socketCount;
        if (marker.name == "socket_muzzle") {
            rig.muzzle = marker.worldPosition;
        } else if (marker.name == "socket_eject") {
            rig.ejection = marker.worldPosition;
        } else if (marker.name == "socket_grip_r") {
            rig.rightGrip = marker.worldPosition;
        } else if (marker.name == "socket_grip_l") {
            rig.leftGrip = marker.worldPosition;
        }
    }
    return rig;
}

[[nodiscard]] std::optional<novacore::animation::Mat4> cookedMarkerWorld(
    const DevRangeRenderSceneDesc& desc, std::string_view assetId,
    std::string_view name, const novacore::animation::Mat4& weaponWorld) {
    if (desc.meshCatalog == nullptr) {
        return std::nullopt;
    }
    const auto* source = desc.meshCatalog->findByAssetId(assetId);
    if (source == nullptr || !source->meshData) {
        return std::nullopt;
    }
    const auto marker = std::ranges::find_if(source->meshData->nodeMarkers,
        [name](const auto& value) { return value.name == name; });
    if (marker == source->meshData->nodeMarkers.end()) {
        return std::nullopt;
    }
    const auto cross = [](novacore::math::Vec3 a, novacore::math::Vec3 b) {
        return novacore::math::Vec3{a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x};
    };
    const auto forward = marker->worldForward;
    const auto right = cross(marker->worldUp, forward);
    if (!novacore::animation::isFinite(marker->worldPosition) ||
        !novacore::animation::isFinite(forward) || !novacore::animation::isFinite(right) ||
        forward.lengthSquared() < 1e-8F || right.lengthSquared() < 1e-8F) {
        return std::nullopt;
    }
    const auto z = forward * (1.0F / std::sqrt(forward.lengthSquared()));
    const auto x = right * (1.0F / std::sqrt(right.lengthSquared()));
    const auto y = cross(z, x);
    novacore::animation::Mat4 local{};
    for (std::size_t row = 0; row < 3; ++row) {
        local.at(row, 0) = std::array{x.x, x.y, x.z}[row];
        local.at(row, 1) = std::array{y.x, y.y, y.z}[row];
        local.at(row, 2) = std::array{z.x, z.y, z.z}[row];
        local.at(row, 3) = std::array{marker->worldPosition.x, marker->worldPosition.y, marker->worldPosition.z}[row];
    }
    return novacore::animation::multiply(weaponWorld, local);
}

[[nodiscard]] player::FirstPersonRigAttachment rigidChestAttachment(const novacore::animation::Mat4& frame) {
    // A weapon is rigid. Define its orientation by the sampled socket's +Z
    // forward and projected +Y up, while keeping the skeleton's full affine
    // transforms untouched for IK/skinning. Render and IK use the same result.
    const auto unit = [](novacore::math::Vec3 v) {
        const auto length = v.lengthSquared();
        if (!novacore::animation::isFinite(v) || !std::isfinite(length) || length < 1e-12F) {
            throw std::runtime_error("Degenerate sampled Project weapon frame");
        }
        return v * (1 / std::sqrt(length));
    };
    const auto cross = [](novacore::math::Vec3 a, novacore::math::Vec3 b) {
        return novacore::math::Vec3{a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
    };
    const auto z = unit(novacore::animation::transformDirection(frame, {0, 0, 1}));
    const auto x = unit(cross(novacore::animation::transformDirection(frame, {0, 1, 0}), z));
    const auto y = cross(z, x);
    constexpr float toDegrees = 180 / 3.14159265358979323846F;
    player::FirstPersonRigAttachment result;
    result.position = novacore::animation::matrixTranslation(frame);
    if (!novacore::animation::isFinite(result.position)) {
        throw std::runtime_error("Nonfinite sampled Project weapon position");
    }
    result.scale = {1, 1, 1};
    result.pitchDegrees = std::asin(std::clamp(-z.y, -1.F, 1.F)) * toDegrees;
    if (std::abs(z.y) < .999999F) {
        result.yawDegrees = std::atan2(z.x, z.z) * toDegrees;
        result.rollDegrees = std::atan2(x.y, y.y) * toDegrees;
    } else {
        result.yawDegrees = std::atan2(-x.z, x.x) * toDegrees;
        result.rollDegrees = 0;
    }
    result.alpha = 1;
    result.visible = true;
    return result;
}

// Only the local viewmodel owns the mesh lookup. Lobby and remote poses share
// this evaluator but supply a marker catalog alone and keep the authored pose.
[[nodiscard]] player::FirstPersonRigAttachment studioReadyCarry(
    const DevRangeRenderSceneDesc& desc, const novacore::animation::Mat4& authoredMount) {
    const auto hip = rigidChestAttachment(authoredMount);
    if (!desc.projectFPSPreview || !desc.meshResources) {
        return hip;
    }

    // Snapshot once at first use, including a missing or invalid file. Studio
    // addresses the source M4, not the cooked ready-preview mesh alias.
    static const auto correction = []() -> std::optional<novacore::animation::Mat4> {
        novacore::animation::GripProfile profile;
        if (novacore::animation::loadGripProfile("configs/characters/studio_fps_m4.grip.json", profile) ||
            profile.characterAsset != "chr_project_male1" || profile.weaponAsset != "wpn_project_rifle_m4a1" ||
            profile.handJoint != "socket_rifle_ready" || profile.weaponSocket != "socket_grip_r" ||
            !profile.clip.empty()) {
            return std::nullopt;
        }
        const auto within = [](novacore::math::Vec3 v, float limit) {
            return std::abs(v.x) <= limit && std::abs(v.y) <= limit && std::abs(v.z) <= limit;
        };
        const auto t = profile.translation;
        const auto r = profile.rotationDegrees;
        if (!within(t, 0.06F) || !within(r, 12.0F) || (within(t, 0.F) && within(r, 0.F))) {
            return std::nullopt;
        }
        return novacore::animation::gripCorrection(profile);
    }();
    if (!correction) {
        return hip;
    }

    // Apply local metres after removing animated scale. The carry is already
    // mounted, so do not invert the grip socket a second time.
    return rigidChestAttachment(novacore::animation::multiply(
        player::firstPersonAttachmentMatrix(hip), *correction));
}

[[nodiscard]] float firstPersonShotAmount(const DevRangePlayerRenderState& player, float duration) {
    const auto& weapon = player.weapon;
    const auto& shot = player.shotFeedback;
    return !shot || shot->weaponId != weapon.weaponId || shot->shotIndex != weapon.shotIndex
        ? 0.0F : std::clamp(1.0F - (weapon.timeSinceLastShotSeconds / duration), 0.0F, 1.0F);
}

[[nodiscard]] player::FirstPersonRigAttachment blendWeaponMount(
    const player::FirstPersonRigAttachment& source, const novacore::animation::Mat4& target, float weight) {
    auto blended = player::firstPersonAttachmentMatrix(source);
    for (std::size_t row = 0; row < 3; ++row) {
        for (std::size_t column = 0; column < 4; ++column) {
            blended.at(row, column) = std::lerp(blended.at(row, column), target.at(row, column), weight);
        }
    }
    return rigidChestAttachment(blended);
}

// Accelerate and brake over the outer fifths, with uniform travel in
// between. A full sprint-to-sight turn can cover 60 degrees in eight ticks.
[[nodiscard]] float rifleTravel(float progress) {
    constexpr float ramp = .2F;
    const float t = clamp01(progress);
    const float end = std::min(t, 1.F - t);
    const float travel = (end < ramp ? end * end / (2.F * ramp) : end - .5F * ramp) / (1.F - ramp);
    return t < .5F ? travel : 1.F - travel;
}

[[nodiscard]] player::FirstPersonRigAttachment projectWeaponAimMount(
    const player::FirstPersonRigAttachment& hip,
    const novacore::animation::Mat4& sightLocal,
    const DevRangePlayerRenderState& state,
    novacore::math::Vec3 eye,
    player::PlayerViewComponent view,
    float adsAlpha,
    float eyeReliefMeters = 0.14F) {
    const float ads = player::projectRifleAimWeight(adsAlpha);
    if (ads == 0.0F) {
        return hip;
    }

    // Map the rifle's physical sight frame onto the displayed camera ray.
    // The authored sight is rigid, so its inverse rotation is its transpose.
    using namespace novacore::animation;
    Mat4 weaponFromSight{};
    for (std::size_t row = 0; row < 3; ++row) {
        for (std::size_t column = 0; column < 3; ++column) {
            weaponFromSight.at(row, column) = sightLocal.at(column, row);
        }
    }
    const auto offset = transformDirection(weaponFromSight, matrixTranslation(sightLocal) * -1.0F);
    weaponFromSight.at(0, 3) = offset.x;
    weaponFromSight.at(1, 3) = offset.y;
    weaponFromSight.at(2, 3) = offset.z;
    const player::FirstPersonRigAttachment sightWorld{
        .position = eye + player::viewVectors(view).forward * eyeReliefMeters,
        .yawDegrees = view.yawDegrees,
        .pitchDegrees = -view.pitchDegrees,
        .rollDegrees = -state.cameraRollDegrees,
    };
    const auto target = multiply(player::firstPersonAttachmentMatrix(sightWorld), weaponFromSight);
    return blendWeaponMount(hip, target, ads);
}

[[nodiscard]] player::FirstPersonRigAttachment projectWeaponActionAttachment(
    const player::FirstPersonRigAttachment& base,
    const player::ProjectWeaponMotion& motion) {
    if (motion.position.lengthSquared() == 0.0F && motion.yawDegrees == 0.0F &&
        motion.pitchDegrees == 0.0F && motion.rollDegrees == 0.0F) {
        return base;
    }

    const player::FirstPersonRigAttachment action{
        .position = motion.position,
        .yawDegrees = motion.yawDegrees,
        .pitchDegrees = motion.pitchDegrees,
        .rollDegrees = motion.rollDegrees,
    };
    return rigidChestAttachment(novacore::animation::multiply(
        player::firstPersonAttachmentMatrix(base), player::firstPersonAttachmentMatrix(action)));
}

void applyProjectSupportTravel(const DevRangeRenderSceneDesc& desc, const player::ProjectWeaponMotion& motion,
                               FirstPersonPresentation& presentation) {
    if (presentation.weaponAssetId == kProjectReadyWeaponAssetId)
        presentation.projectSupportRelease = motion.supportReloadAlpha;
    if (presentation.weaponAssetId==kVesperAssetId && desc.meshCatalog) {
        const auto* resource=desc.meshCatalog->findByAssetId(kVesperAssetId);
        const auto& weapon=desc.player.weapon;
        const float time=weapon.reloading ? weapon.reloadProgress : desc.player.animation.reloadActionTime;
        const float weight=weapon.reloading ? 1.F : desc.player.animation.reloadAlpha;
        if (resource && resource->meshData) {
            const auto cell=player::sampleVesperCellPose(*resource->meshData,time,weight);
            if (cell) {
                presentation.fieldCellWorld=novacore::animation::multiply(presentation.weaponWorld,*cell);
                const auto reach=cookedMarkerWorld(desc,kVesperAssetId,"socket_reload_l",*presentation.fieldCellWorld);
                if (!reach || !presentation.leftGripWorld) throw std::runtime_error("Vesper cell contact missing");
                const float contact=player::vesperCellContactWeight(time,weight);
                auto& palm=*presentation.leftGripWorld;
                palm=player::firstPersonAttachmentMatrix(blendWeaponMount(rigidChestAttachment(palm),*reach,contact));
                // Pass the open hand around the exterior as it changes contact.
                const auto clear=novacore::animation::transformDirection(presentation.weaponWorld,
                    {.092F*4.F*contact*(1.F-contact),0,0});
                palm.at(0,3)+=clear.x; palm.at(1,3)+=clear.y; palm.at(2,3)+=clear.z;
                return;
            }
        }
    }
    if (!presentation.leftGripWorld || motion.supportReloadAlpha <= 0.0F) {
        return;
    }
    auto& contact = *presentation.leftGripWorld;
    const auto rest = novacore::animation::matrixTranslation(contact);
    const auto reloadMount = presentation.rig.magazine
        ? player::firstPersonAttachmentMatrix(*presentation.rig.magazine) : presentation.weaponWorld;
    auto reach = cookedMarkerWorld(desc, presentation.weaponAssetId, "socket_reload_l", reloadMount);
    if (reach && (presentation.weaponAssetId == kVesperAssetId || presentation.weaponAssetId == kProjectReadyWeaponAssetId)) {
        contact = player::firstPersonAttachmentMatrix(blendWeaponMount(rigidChestAttachment(contact),*reach,motion.supportReloadAlpha));
        return;
    }
    const auto offset = reach ? (novacore::animation::matrixTranslation(*reach) - rest) * motion.supportReloadAlpha
                             : novacore::animation::transformDirection(presentation.weaponWorld, motion.supportTravel);
    contact.at(0, 3) += offset.x;
    contact.at(1, 3) += offset.y;
    contact.at(2, 3) += offset.z;
}

[[nodiscard]] FirstPersonPresentation projectSocketMountedWeapon(
    const DevRangeRenderSceneDesc& desc, player::FirstPersonRigFrame rig,
    std::string_view assetId, novacore::math::Vec3 eye, player::PlayerViewComponent view,
    const player::ProjectWeaponMotion& motion) {
    using namespace novacore::animation;
    const auto& state = desc.player;
    const bool pistol = state.activeWeaponClass == weapons::WeaponClass::Sidearm;
    const bool breach = state.activeWeaponClass == weapons::WeaponClass::Shotgun;
    const auto camera = player::firstPersonAttachmentMatrix({
        .position = eye, .yawDegrees = view.yawDegrees, .pitchDegrees = -view.pitchDegrees,
        .rollDegrees = -state.cameraRollDegrees});
    const player::FirstPersonRigAttachment mount{
        .position = {pistol ? -0.105F : -0.16F, pistol ? -0.24F : -0.22F,
                     breach ? 0.15F : pistol ? 0.34F : 0.24F},
        .pitchDegrees = 3.0F,
        .rollDegrees = -3.0F,
    };
    rig.arms = projectFPSPlayerAttachment(state);
    const auto base = rigidChestAttachment(multiply(camera, player::firstPersonAttachmentMatrix(mount)));
    const auto sight = cookedMarkerWorld(desc, assetId, "socket_ads_sight", {});
    if (!sight) throw std::runtime_error("Missing Project sight marker: " + std::string(assetId));
    const float eyeReliefMeters = breach ? 0.32F : pistol ? 0.3291F : 0.394F;
    const auto aimed = projectWeaponAimMount(base, *sight, state, eye, view, state.adsAlpha, eyeReliefMeters);
    rig.weapon = projectWeaponActionAttachment(aimed, motion);
    FirstPersonPresentation result{};
    result.rig = rig;
    result.weaponAssetId = assetId;
    result.armsAssetId = kProjectFPSArmsAssetId;
    result.weaponColor = {0.97F, 0.98F, 1.0F, 1.0F};
    result.armsColor = {1.0F, 1.0F, 1.0F, 1.0F};
    result.weaponWorld = player::firstPersonAttachmentMatrix(rig.weapon);
    result.rightGripWorld = cookedMarkerWorld(desc, assetId, "socket_palm_contact_r", result.weaponWorld);
    result.leftGripWorld = cookedMarkerWorld(desc, assetId, "socket_palm_contact_l", result.weaponWorld);
    if (!result.rightGripWorld || !result.leftGripWorld) {
        const auto rightGrip = cookedMarkerWorld(desc, assetId, "socket_grip_r", result.weaponWorld);
        const auto leftGrip = cookedMarkerWorld(desc, assetId, "socket_grip_l", result.weaponWorld);
        // Legacy FR-17 marker frames still use the neutral grip basis.
        if (rightGrip && leftGrip) {
            const player::FirstPersonRigAttachment firingPalm{
                .position = {-0.008F, -0.012F, -0.014F}, .rollDegrees = 90.0F};
            const player::FirstPersonRigAttachment supportPalm{
                .position = pistol ? novacore::math::Vec3{0.013F, -0.017F, -0.016F}
                                   : novacore::math::Vec3{-0.004F, 0.003F, 0.0F},
                .yawDegrees = pistol ? 0.0F : -90.0F,
                .rollDegrees = pistol ? -85.0F : 0.0F,
            };
            result.rightGripWorld = multiply(*rightGrip, player::firstPersonAttachmentMatrix(firingPalm));
            result.leftGripWorld = multiply(*leftGrip, player::firstPersonAttachmentMatrix(supportPalm));
        }
    }
    result.muzzleWorld = cookedMarkerWorld(desc, assetId, "socket_muzzle", result.weaponWorld);
    result.ejectionWorld = cookedMarkerWorld(desc, assetId, "socket_eject", result.weaponWorld);
    applyProjectSupportTravel(desc, motion, result);
    return result;
}

[[nodiscard]] FirstPersonCookedArmsRig cookedArmsSocketRig(const DevRangeRenderSceneDesc& desc,
                                                           std::string_view assetId) {
    FirstPersonCookedArmsRig rig{};
    if (desc.meshCatalog == nullptr) {
        return rig;
    }
    const auto* source = desc.meshCatalog->findByAssetId(assetId);
    if (source == nullptr || !source->meshData.has_value()) {
        return rig;
    }
    for (const auto& marker : source->meshData->nodeMarkers) {
        if (marker.name.size() < 7U || marker.name.compare(0U, 7U, "socket_") != 0) {
            continue;
        }
        ++rig.socketCount;
        if (marker.name == "socket_camera") {
            rig.camera = marker.worldPosition;
        } else if (marker.name == "socket_weapon_root") {
            rig.weaponRoot = marker.worldPosition;
        } else if (marker.name == "socket_hand_r") {
            rig.rightHand = marker.worldPosition;
        } else if (marker.name == "socket_hand_l") {
            rig.leftHand = marker.worldPosition;
        }
    }
    return rig;
}

[[nodiscard]] novacore::math::Vec3 alignMeshPositionToSocket(
    novacore::math::Vec3 targetSocketPosition,
    novacore::math::Vec3 localSocketPosition,
    novacore::math::Vec3 scale,
    float yawDegrees,
    float pitchDegrees,
    float rollDegrees) {
    return targetSocketPosition - transformMeshLocalPoint(
        localSocketPosition,
        scale,
        yawDegrees,
        pitchDegrees,
        rollDegrees);
}

[[nodiscard]] novacore::math::Vec3 cookedSocketWorldPosition(
    novacore::math::Vec3 meshPosition,
    novacore::math::Vec3 localSocketPosition,
    novacore::math::Vec3 scale,
    float yawDegrees,
    float pitchDegrees,
    float rollDegrees) {
    return meshPosition + transformMeshLocalPoint(
        localSocketPosition,
        scale,
        yawDegrees,
        pitchDegrees,
        rollDegrees);
}

void bindRigJointToCookedSocket(
    player::FirstPersonRigFrame& rig,
    player::FirstPersonRigJoint joint,
    novacore::math::Vec3 worldPosition,
    float yawDegrees,
    float pitchDegrees,
    float rollDegrees) {
    auto& pose = rig.joints[static_cast<std::size_t>(joint)];
    pose.worldPosition = worldPosition;
    pose.yawDegrees = yawDegrees;
    pose.pitchDegrees = pitchDegrees;
    pose.rollDegrees = rollDegrees;
}

void bindRigSocketToCookedSocket(
    player::FirstPersonRigFrame& rig,
    player::FirstPersonRigSocket socket,
    player::FirstPersonRigJoint joint,
    novacore::math::Vec3 worldPosition,
    float yawDegrees,
    float pitchDegrees,
    float rollDegrees) {
    auto& pose = rig.sockets[static_cast<std::size_t>(socket)];
    pose.joint = joint;
    pose.worldPosition = worldPosition;
    pose.yawDegrees = yawDegrees;
    pose.pitchDegrees = pitchDegrees;
    pose.rollDegrees = rollDegrees;
    pose.valid = true;
}

std::size_t bindFirstPersonRigToCookedWeaponSockets(
    player::FirstPersonRigFrame& rig,
    const FirstPersonCookedSocketRig& cooked,
    novacore::math::Vec3 weaponPosition,
    novacore::math::Vec3 weaponScale,
    float weaponYaw,
    float weaponPitch,
    float weaponRoll) {
    std::size_t boundGrips = 0U;
    rig.weapon.position = weaponPosition;
    rig.weapon.scale = weaponScale;
    rig.weapon.yawDegrees = weaponYaw;
    rig.weapon.pitchDegrees = weaponPitch;
    rig.weapon.rollDegrees = weaponRoll;
    bindRigJointToCookedSocket(
        rig,
        player::FirstPersonRigJoint::WeaponRoot,
        weaponPosition,
        weaponYaw,
        weaponPitch,
        weaponRoll);
    bindRigSocketToCookedSocket(
        rig,
        player::FirstPersonRigSocket::WeaponRoot,
        player::FirstPersonRigJoint::WeaponRoot,
        weaponPosition,
        weaponYaw,
        weaponPitch,
        weaponRoll);
    rig.sockets[static_cast<std::size_t>(player::FirstPersonRigSocket::WeaponRoot)].localPosition = {};

    const auto toWorld = [&](novacore::math::Vec3 local) {
        return cookedSocketWorldPosition(weaponPosition, local, weaponScale, weaponYaw, weaponPitch, weaponRoll);
    };

    if (cooked.muzzle.has_value()) {
        const auto world = toWorld(*cooked.muzzle);
        rig.muzzle.position = world;
        bindRigJointToCookedSocket(rig, player::FirstPersonRigJoint::Muzzle, world, weaponYaw, weaponPitch, weaponRoll);
        bindRigSocketToCookedSocket(rig, player::FirstPersonRigSocket::Muzzle, player::FirstPersonRigJoint::Muzzle, world, weaponYaw, weaponPitch, weaponRoll);
        rig.sockets[static_cast<std::size_t>(player::FirstPersonRigSocket::Muzzle)].localPosition = *cooked.muzzle;
    }
    if (cooked.ejection.has_value()) {
        bindRigSocketToCookedSocket(
            rig,
            player::FirstPersonRigSocket::EjectionPort,
            player::FirstPersonRigJoint::WeaponRoot,
            toWorld(*cooked.ejection),
            weaponYaw,
            weaponPitch,
            weaponRoll);
        rig.sockets[static_cast<std::size_t>(player::FirstPersonRigSocket::EjectionPort)].localPosition = *cooked.ejection;
    }
    if (cooked.rightGrip.has_value()) {
        const auto world = toWorld(*cooked.rightGrip);
        rig.rightHand.position = world;
        bindRigJointToCookedSocket(rig, player::FirstPersonRigJoint::RightHand, world, weaponYaw, weaponPitch, weaponRoll);
        bindRigSocketToCookedSocket(rig, player::FirstPersonRigSocket::RightGrip, player::FirstPersonRigJoint::RightHand, world, weaponYaw, weaponPitch, weaponRoll);
        bindRigSocketToCookedSocket(rig, player::FirstPersonRigSocket::RightHand, player::FirstPersonRigJoint::RightHand, world, weaponYaw, weaponPitch, weaponRoll);
        rig.sockets[static_cast<std::size_t>(player::FirstPersonRigSocket::RightGrip)].localPosition = *cooked.rightGrip;
        ++boundGrips;
    }
    if (cooked.leftGrip.has_value()) {
        const auto world = toWorld(*cooked.leftGrip);
        rig.leftHand.position = world;
        const auto leftForearm = player::firstPersonRigJoint(rig, player::FirstPersonRigJoint::LeftForearm).worldPosition;
        rig.supportElbow.position = (leftForearm + world) * 0.5F;
        bindRigJointToCookedSocket(rig, player::FirstPersonRigJoint::LeftHand, world, weaponYaw, weaponPitch, weaponRoll);
        bindRigSocketToCookedSocket(rig, player::FirstPersonRigSocket::LeftGrip, player::FirstPersonRigJoint::LeftHand, world, weaponYaw, weaponPitch, weaponRoll);
        bindRigSocketToCookedSocket(rig, player::FirstPersonRigSocket::LeftHand, player::FirstPersonRigJoint::LeftHand, world, weaponYaw, weaponPitch, weaponRoll);
        bindRigSocketToCookedSocket(rig, player::FirstPersonRigSocket::SupportElbow, player::FirstPersonRigJoint::LeftForearm, rig.supportElbow.position, weaponYaw, weaponPitch, weaponRoll);
        rig.sockets[static_cast<std::size_t>(player::FirstPersonRigSocket::LeftGrip)].localPosition = *cooked.leftGrip;
        ++boundGrips;
    }
    return boundGrips;
}

std::size_t bindFirstPersonArmsMeshToRigSockets(
    player::FirstPersonRigFrame& rig,
    const FirstPersonCookedArmsRig& cooked) {
    std::size_t boundSockets = 0U;
    novacore::math::Vec3 weightedCorrection{};
    float totalWeight = 0.0F;
    const auto accumulateSocketCorrection = [&](novacore::math::Vec3 local, novacore::math::Vec3 target, float weight) {
        const auto current = cookedSocketWorldPosition(
            rig.arms.position,
            local,
            rig.arms.scale,
            rig.arms.yawDegrees,
            rig.arms.pitchDegrees,
            rig.arms.rollDegrees);
        weightedCorrection = weightedCorrection + ((target - current) * weight);
        totalWeight += weight;
        ++boundSockets;
    };

    if (cooked.rightHand.has_value()) {
        accumulateSocketCorrection(*cooked.rightHand, rig.rightHand.position, 1.0F);
    }
    if (cooked.leftHand.has_value()) {
        accumulateSocketCorrection(*cooked.leftHand, rig.leftHand.position, 1.0F);
    }
    if (cooked.weaponRoot.has_value()) {
        const auto& weaponRoot = player::firstPersonRigSocket(rig, player::FirstPersonRigSocket::WeaponRoot);
        if (weaponRoot.valid) {
            accumulateSocketCorrection(*cooked.weaponRoot, weaponRoot.worldPosition, 0.35F);
        }
    }
    if (cooked.camera.has_value()) {
        const auto& camera = player::firstPersonRigSocket(rig, player::FirstPersonRigSocket::Camera);
        if (camera.valid) {
            accumulateSocketCorrection(*cooked.camera, camera.worldPosition, 0.10F);
        }
    }
    if (totalWeight > 0.0F) {
        rig.arms.position = rig.arms.position + (weightedCorrection * (1.0F / totalWeight));
    }
    return boundSockets;
}

[[nodiscard]] std::array<float, 4> contactColor(GreyboxContactRole role) {
    switch (role) {
    case GreyboxContactRole::Ground:
        return {0.58F, 0.95F, 1.0F, 1.0F};
    case GreyboxContactRole::Step:
        return {0.98F, 0.86F, 0.26F, 1.0F};
    case GreyboxContactRole::Wall:
        return {0.22F, 0.80F, 1.0F, 1.0F};
    case GreyboxContactRole::Bounds:
        return {1.0F, 0.24F, 0.20F, 1.0F};
    case GreyboxContactRole::Ceiling:
    case GreyboxContactRole::Sweep:
        return {1.0F, 0.64F, 0.18F, 1.0F};
    }
    return {0.80F, 0.80F, 0.80F, 1.0F};
}

[[nodiscard]] bool startsWith(std::string_view value, std::string_view prefix) {
    return value.size() >= prefix.size() && value.substr(0, prefix.size()) == prefix;
}

[[nodiscard]] novacore::render::RenderMaterialFallback materialFallbackForAsset(std::string_view assetId) {
    if (startsWith(assetId, "wpn_project_")) {
        return {1.22F, 1.45F, 1.10F, 0.86F};
    }
    if (startsWith(assetId, "wpn_a2_")) {
        return {1.12F, 1.28F, 1.06F, 0.92F};
    }
    if (startsWith(assetId, "wpn_a1_") || startsWith(assetId, "wpn_")) {
        return {1.06F, 1.16F, 1.04F, 0.94F};
    }
    if (startsWith(assetId, "chr_project_")) {
        return {0.86F, 0.52F, 0.95F, 0.82F};
    }
    if (startsWith(assetId, "chr_a2_") || startsWith(assetId, "chr_a1_") || startsWith(assetId, "chr_")) {
        return {0.92F, 0.62F, 0.98F, 0.88F};
    }
    if (startsWith(assetId, "env_") || startsWith(assetId, "map_") || startsWith(assetId, "prop_")) {
        return {0.78F, 0.42F, 0.92F, 0.74F};
    }
    return {};
}

[[nodiscard]] bool usesMaterialFallbackProfile(const novacore::render::RenderMaterialFallback& material) {
    return material.rimScale != 1.0F ||
        material.specularScale != 1.0F ||
        material.contrastScale != 1.0F ||
        material.saturationScale != 1.0F;
}

[[nodiscard]] bool targetEliminated(const DevRangeRenderSceneDesc& desc) {
    const auto* lane = desc.targetRange == nullptr ? nullptr : activeTargetLane(*desc.targetRange);
    return lane != nullptr && lane->target.eliminated;
}

[[nodiscard]] bool hasTargetRange(const DevRangeRenderSceneDesc& desc) {
    return desc.targetRange != nullptr && !desc.targetRange->lanes.empty();
}

[[nodiscard]] novacore::math::Vec3 playerEyePosition(const DevRangeRenderSceneDesc& desc) {
    if (desc.player.hasCameraRig) {
        return desc.player.cameraPosition;
    }
    return desc.player.position + novacore::math::Vec3{0.0F, 1.65F, 0.0F};
}

[[nodiscard]] player::PlayerViewComponent renderView(const DevRangeRenderSceneDesc& desc) {
    return desc.player.hasCameraRig ? desc.player.cameraView : desc.player.view;
}

[[nodiscard]] const FirstPersonWeaponMount& firstPersonWeaponMount(std::string_view weaponId, bool fieldPrimary = false) {
    // Both Vesper contacts and the muzzle are read from its cooked markers.
    static constexpr FirstPersonWeaponMount fieldKit{
        kVesperAssetId, kVesperAssetId, {0.15F, -0.255F, 0.445F}, {0.0F, -0.336F, 0.453F},
        {1, 1, 1}, 0.46F, 0.34F, 9.5F, 9.0F, {1, 1, 1, 1}, {}};
    if (fieldPrimary) return fieldKit;
    static constexpr FirstPersonWeaponMount kPrimary{
        "wpn_project_rifle_m4a1",
        "wpn_a2_modular_rifle_01",
        {0.26F, -0.30F, 0.90F},
        {0.035F, -0.165F, 0.72F},
        {1.0F, 1.0F, 1.0F},
        0.46F,
        0.34F,
        9.5F,
        9.0F,
        kWeaponMeshTint,
        {{0.0F, 0.028F, 0.78F}, {0.105F, 0.052F, 0.34F}, {0.060F, -0.030F, 0.145F}, {-0.090F, -0.055F, 0.380F}},
    };
    static constexpr FirstPersonWeaponMount kSmg{
        "wpn_project_smg_fr17",
        "wpn_a2_blackout_carbine_01",
        {0.22F, -0.285F, 0.82F},
        {0.028F, -0.155F, 0.66F},
        {1.15F, 1.15F, 1.15F},
        0.50F,
        0.36F,
        8.0F,
        8.0F,
        kSmgMeshTint,
        {{0.0F, 0.024F, 0.58F}, {0.090F, 0.045F, 0.28F}, {0.052F, -0.025F, 0.125F}, {-0.075F, -0.045F, 0.295F}},
    };
    static constexpr FirstPersonWeaponMount kShotgun{
        "wpn_project_rifle_ncar",
        "wpn_a2_modular_rifle_01",
        {0.27F, -0.315F, 0.94F},
        {0.04F, -0.18F, 0.75F},
        {0.92F, 0.92F, 0.92F},
        0.44F,
        0.32F,
        10.0F,
        10.0F,
        kWeaponMeshTint,
        {{0.0F, 0.032F, 0.88F}, {0.110F, 0.050F, 0.36F}, {0.062F, -0.032F, 0.150F}, {-0.095F, -0.060F, 0.420F}},
    };
    static constexpr FirstPersonWeaponMount kSidearm{
        "wpn_project_sidearm_glock19",
        "wpn_a2_striker_sidearm_01",
        {0.18F, -0.245F, 0.68F},
        {0.020F, -0.125F, 0.54F},
        {1.35F, 1.35F, 1.35F},
        0.58F,
        0.42F,
        6.5F,
        5.5F,
        kSidearmMeshTint,
        {{0.0F, 0.011F, 0.34F}, {0.052F, 0.022F, 0.16F}, {0.038F, -0.015F, 0.052F}, {-0.040F, -0.025F, -0.025F}},
    };

    if (weaponId == "sidearm_01") {
        return kSidearm;
    }
    if (weaponId == "smg_01") {
        return kSmg;
    }
    if (weaponId == "shotgun_01") {
        return kShotgun;
    }
    return kPrimary;
}

[[nodiscard]] const FirstPersonArmMount& firstPersonArmMount(bool adsAligned) {
    static constexpr FirstPersonArmMount kA1Arms{
        "chr_a1_fp_arms_01",
        {0.08F, -0.50F, 0.78F},
        {0.018F, -0.43F, 0.62F},
        {0.84F, 0.84F, 0.84F},
        kArmsTint,
    };
    static constexpr FirstPersonArmMount kCharacterProxyArms{
        "chr_a1_fp_arms_01",
        {0.12F, -0.52F, 0.82F},
        {0.035F, -0.45F, 0.66F},
        {0.90F, 0.90F, 0.90F},
        {0.52F, 0.58F, 0.54F, 0.88F},
    };
    return adsAligned ? kA1Arms : kCharacterProxyArms;
}

[[nodiscard]] const FirstPersonBodyMount& firstPersonBodyMount() {
    static constexpr FirstPersonBodyMount kBody{
        "chr_a1_stylized_operator_01",
        "chr_a2_pilot_operator_01",
        {0.0F, -2.34F, 0.30F},
        {0.0F, -2.38F, 0.22F},
        {0.46F, 0.46F, 0.46F},
        {0.46F, 0.54F, 0.50F, 0.42F},
    };
    return kBody;
}

[[nodiscard]] std::array<float, 4> withAlpha(
    std::array<float, 4> color,
    float alphaScale) {
    color[3] *= clamp01(alphaScale);
    return color;
}

[[nodiscard]] player::FirstPersonRigMountDesc toRigMount(const FirstPersonWeaponMount& mount) {
    return player::FirstPersonRigMountDesc{
        .hipOffset = mount.hipOffset,
        .adsOffset = mount.adsOffset,
        .scale = mount.scale,
        .recoilYawScale = mount.recoilYawScale,
        .recoilPitchScale = mount.recoilPitchScale,
        .reloadPitchDegrees = mount.reloadPitchDegrees,
        .reloadRollDegrees = mount.reloadRollDegrees,
    };
}

[[nodiscard]] player::FirstPersonRigMountDesc toRigMount(const FirstPersonArmMount& mount) {
    player::FirstPersonRigMountDesc result{};
    result.hipOffset = mount.hipOffset;
    result.adsOffset = mount.adsOffset;
    result.scale = mount.scale;
    return result;
}

[[nodiscard]] player::FirstPersonRigMountDesc toRigMount(const FirstPersonBodyMount& mount) {
    player::FirstPersonRigMountDesc result{};
    result.hipOffset = mount.hipOffset;
    result.adsOffset = mount.adsOffset;
    result.scale = mount.scale;
    return result;
}

[[nodiscard]] std::array<StaticMeshPlacement, 24> staticShowcaseMeshes() {
    return {
        StaticMeshPlacement{
            "env_test_arena_kit_01",
            {0.0F, 0.0F, 0.0F},
            {1.0F, 1.0F, 1.0F},
            0.0F,
            kArenaTint,
        },
        StaticMeshPlacement{
            "chr_a1_stylized_operator_01",
            {-8.0F, 0.0F, 9.5F},
            {1.0F, 1.0F, 1.0F},
            135.0F,
            {1.0F, 1.0F, 1.0F, 1.0F},
        },
        StaticMeshPlacement{
            "wpn_a1_modern_rifle_01",
            {8.0F, 0.85F, 9.5F},
            {0.82F, 0.82F, 0.82F},
            -35.0F,
            {1.0F, 1.0F, 1.0F, 1.0F},
            0.0F, 0.0F, 0.60145F,
        },
        StaticMeshPlacement{
            "chr_proto_humanoid_01",
            {-3.2F, 0.0F, 14.0F},
            {1.0F, 1.0F, 1.0F},
            180.0F,
            kHumanoidTint,
        },
        StaticMeshPlacement{
            "map_floor_tile_01",
            {-7.0F, 0.0F, -4.0F},
            {1.0F, 1.0F, 1.0F},
            0.0F,
            kFloorTint,
        },
        StaticMeshPlacement{
            "map_wall_panel_01",
            {-10.5F, 0.0F, 10.0F},
            {1.0F, 1.0F, 1.0F},
            90.0F,
            kWallTint,
        },
        StaticMeshPlacement{
            "map_cover_crate_01",
            {-4.2F, 0.0F, 2.0F},
            {1.0F, 1.0F, 1.0F},
            0.0F,
            kCoverTint,
        },
        StaticMeshPlacement{
            "map_ramp_01",
            {4.0F, 0.0F, -2.5F},
            {1.0F, 1.0F, 1.0F},
            0.0F,
            kRampTint,
        },
        StaticMeshPlacement{
            "map_target_stand_01",
            {3.2F, 0.0F, 14.0F},
            {1.0F, 1.0F, 1.0F},
            180.0F,
            kDummyTargetTint,
        },
        StaticMeshPlacement{
            "chr_a2_pilot_operator_01",
            {-2.75F, 0.0F, -5.15F},
            {1.12F, 1.12F, 1.12F},
            180.0F,
            {0.46F, 0.78F, 0.84F, 1.0F},
        },
        StaticMeshPlacement{
            "wpn_a2_blackout_carbine_01",
            {-1.25F, 1.18F, -6.65F},
            {1.22F, 1.22F, 1.22F},
            90.0F,
            {0.68F, 0.70F, 0.64F, 1.0F},
        },
        StaticMeshPlacement{
            "wpn_a2_modular_rifle_01",
            {0.95F, 1.20F, -6.65F},
            {1.12F, 1.12F, 1.12F},
            90.0F,
            {0.56F, 0.66F, 0.70F, 1.0F},
        },
        StaticMeshPlacement{
            "wpn_a2_striker_sidearm_01",
            {2.55F, 1.08F, -6.72F},
            {1.46F, 1.46F, 1.46F},
            90.0F,
            {0.70F, 0.64F, 0.54F, 1.0F},
        },
        StaticMeshPlacement{
            "map_a2_wallrun_panel_01",
            {5.35F, 0.0F, -5.20F},
            {1.0F, 1.0F, 1.0F},
            90.0F,
            {0.20F, 0.78F, 0.88F, 1.0F},
        },
        StaticMeshPlacement{
            "map_a2_slide_ramp_01",
            {-5.65F, 0.0F, -5.80F},
            {1.0F, 1.0F, 1.0F},
            0.0F,
            {0.32F, 0.74F, 0.62F, 1.0F},
        },
        StaticMeshPlacement{
            "map_a2_cover_crate_01",
            {3.60F, 0.0F, -3.95F},
            {0.88F, 0.88F, 0.88F},
            -12.0F,
            {0.56F, 0.62F, 0.56F, 1.0F},
        },
        StaticMeshPlacement{
            "prop_a2_range_hero_01",
            {0.0F, 0.0F, -3.65F},
            {1.08F, 1.08F, 1.08F},
            180.0F,
            {0.95F, 0.50F, 0.20F, 1.0F},
        },
        StaticMeshPlacement{
            "chr_project_male1",
            {-7.55F, 0.0F, -6.75F},
            {0.92F, 0.92F, 0.92F},
            180.0F,
            {0.72F, 0.76F, 0.72F, 1.0F},
        },
        StaticMeshPlacement{
            "wpn_project_rifle_m4a1",
            {-4.95F, 1.02F, -7.78F},
            {1.00F, 1.00F, 1.00F},
            90.0F,
            {0.62F, 0.64F, 0.58F, 1.0F},
        },
        StaticMeshPlacement{
            "wpn_project_rifle_afr120",
            {-2.75F, 1.05F, -7.88F},
            {0.70F, 0.70F, 0.70F},
            90.0F,
            {0.54F, 0.64F, 0.72F, 1.0F},
        },
        StaticMeshPlacement{
            "wpn_project_rifle_ncar",
            {-0.55F, 1.04F, -7.86F},
            {0.88F, 0.88F, 0.88F},
            90.0F,
            {0.56F, 0.60F, 0.66F, 1.0F},
        },
        StaticMeshPlacement{
            "wpn_project_smg_fr17",
            {1.45F, 1.00F, -7.82F},
            {1.15F, 1.15F, 1.15F},
            90.0F,
            {0.46F, 0.62F, 0.68F, 1.0F},
        },
        StaticMeshPlacement{
            "wpn_project_sidearm_glock19",
            {3.15F, 0.92F, -7.86F},
            {1.35F, 1.35F, 1.35F},
            90.0F,
            {0.66F, 0.61F, 0.54F, 1.0F},
        },
        StaticMeshPlacement{
            "wpn_project_sidearm_p320",
            {4.55F, 0.92F, -7.86F},
            {1.30F, 1.30F, 1.30F},
            90.0F,
            {0.68F, 0.60F, 0.52F, 1.0F},
        },
    };
}

void appendBox(
    novacore::render::RenderFrameInfo& frame,
    novacore::math::Vec3 center,
    novacore::math::Vec3 halfExtents,
    std::array<float, 4> color,
    DevRangeRenderSceneStats& stats) {
    frame.worldBoxes.push_back(novacore::render::RenderBox3D{
        center,
        halfExtents,
        color,
    });
    ++stats.worldBoxCount;
}

[[nodiscard]] novacore::math::Vec3 midpoint(
    novacore::math::Vec3 a,
    novacore::math::Vec3 b) {
    return (a + b) * 0.5F;
}

[[nodiscard]] novacore::math::Vec3 segmentHalfExtents(
    novacore::math::Vec3 a,
    novacore::math::Vec3 b,
    float thickness) {
    const auto delta = b - a;
    return {
        std::max(thickness, std::abs(delta.x) * 0.5F),
        std::max(thickness, std::abs(delta.y) * 0.5F),
        std::max(thickness, std::abs(delta.z) * 0.5F),
    };
}

void appendRigSegmentBox(
    novacore::render::RenderFrameInfo& frame,
    const player::FirstPersonRigFrame& rig,
    player::FirstPersonRigJoint a,
    player::FirstPersonRigJoint b,
    float thickness,
    std::array<float, 4> color,
    DevRangeRenderSceneStats& stats) {
    const auto& jointA = player::firstPersonRigJoint(rig, a);
    const auto& jointB = player::firstPersonRigJoint(rig, b);
    appendBox(
        frame,
        midpoint(jointA.worldPosition, jointB.worldPosition),
        segmentHalfExtents(jointA.worldPosition, jointB.worldPosition, thickness),
        color,
        stats);
    ++stats.firstPersonBodyPrimitiveCount;
}

void appendFirstPersonRigPrimitives(
    novacore::render::RenderFrameInfo& frame,
    const player::FirstPersonRigFrame& rig,
    DevRangeRenderSceneStats& stats) {
    const std::array<float, 4> gloveColor{0.34F, 0.40F, 0.36F, 0.92F};
    const std::array<float, 4> sleeveColor{0.28F, 0.36F, 0.34F, 0.78F};
    const std::array<float, 4> torsoColor{0.24F, 0.32F, 0.30F, 0.18F + (rig.lookDownBodyAlpha * 0.44F)};
    const std::array<float, 4> armorColor{0.18F, 0.25F, 0.24F, 0.14F + (rig.lookDownBodyAlpha * 0.34F)};

    appendRigSegmentBox(
        frame,
        rig,
        player::FirstPersonRigJoint::RightForearm,
        player::FirstPersonRigJoint::RightHand,
        0.040F,
        sleeveColor,
        stats);
    appendRigSegmentBox(
        frame,
        rig,
        player::FirstPersonRigJoint::LeftForearm,
        player::FirstPersonRigJoint::LeftHand,
        0.042F,
        sleeveColor,
        stats);
    appendBox(frame, rig.rightHand.position, {0.052F, 0.042F, 0.070F}, gloveColor, stats);
    ++stats.firstPersonBodyPrimitiveCount;
    appendBox(frame, rig.leftHand.position, {0.055F, 0.044F, 0.075F}, gloveColor, stats);
    ++stats.firstPersonBodyPrimitiveCount;

    if (rig.lookDownBodyAlpha <= 0.03F) {
        return;
    }

    appendRigSegmentBox(
        frame,
        rig,
        player::FirstPersonRigJoint::Pelvis,
        player::FirstPersonRigJoint::Spine,
        0.160F,
        torsoColor,
        stats);
    appendRigSegmentBox(
        frame,
        rig,
        player::FirstPersonRigJoint::Spine,
        player::FirstPersonRigJoint::Chest,
        0.185F,
        torsoColor,
        stats);
    appendBox(
        frame,
        player::firstPersonRigJoint(rig, player::FirstPersonRigJoint::Pelvis).worldPosition,
        {0.245F, 0.105F, 0.145F},
        armorColor,
        stats);
    ++stats.firstPersonBodyPrimitiveCount;
    appendBox(
        frame,
        player::firstPersonRigJoint(rig, player::FirstPersonRigJoint::Chest).worldPosition,
        {0.235F, 0.145F, 0.120F},
        armorColor,
        stats);
    ++stats.firstPersonBodyPrimitiveCount;
}

void appendImpactSparks(novacore::render::RenderFrameInfo& frame, const DevRangeRenderSceneDesc& desc,
    DevRangeRenderSceneStats& stats) {
    const auto& shot = desc.player.shotFeedback;
    const float remaining = firstPersonShotAmount(desc.player, 0.14F);
    if (!shot || !shot->hit || remaining <= 0.0F) return;

    const auto view = renderView(desc);
    const auto right = rotateY({1, 0, 0}, view.yawDegrees);
    const auto up = rotateY(rotateX({0, 1, 0}, view.pitchDegrees), view.yawDegrees);
    const auto towardEye = rotateY(rotateX({0, 0, -1}, view.pitchDegrees), view.yawDegrees);
    const auto center = shot->traceEnd + towardEye * 0.025F;
    constexpr std::array<novacore::math::Vec2, 6> rays{{
        {0.76F, 0.65F}, {-0.58F, 0.81F}, {-0.79F, -0.61F}, {0.65F, -0.76F}, {0.98F, -0.17F}, {-0.98F, 0.17F}
    }};
    const float size = shot->eliminated ? 0.34F : 0.23F;
    const float radius = size * (1.0F - 0.58F * remaining);
    const float streak = size * (0.10F + 0.36F * remaining);
    // The depth-tested world line pass is opaque. Dim RGB and shorten the
    // streaks as the pulse spreads, leaving the impact center readable.
    const float light = 0.2F + 0.8F * remaining;
    const std::array<float, 4> color = shot->eliminated
        ? std::array<float, 4>{light, 0.48F * light, 0.08F * light, 1.0F}
        : std::array<float, 4>{0.36F * light, 0.92F * light, light, 1.0F};
    const std::size_t count = shot->eliminated ? rays.size() : 4U;
    for (std::size_t i = 0; i < count; ++i) {
        const auto direction = right * rays[i].x + up * rays[i].y;
        frame.worldLines.push_back({center + direction * radius, center + direction * (radius + streak), color});
    }
    stats.worldLineCount += count;
}

void appendWeaponFeedbackPrimitives(
    novacore::render::RenderFrameInfo& frame,
    const DevRangeRenderSceneDesc& desc,
    const FirstPersonPresentation& presentation,
    novacore::render::RenderMeshLayer layer,
    DevRangeRenderSceneStats& stats) {
    appendImpactSparks(frame, desc, stats);
    const float tracedFlash = firstPersonShotAmount(desc.player, 0.075F);
    const auto& weapon = desc.player.weapon;
    const auto& predictedShot = desc.player.predictedShot;
    const float predictedFlash = predictedShot && predictedShot->first == weapon.weaponId &&
        predictedShot->second == weapon.shotIndex && weapon.weaponId == desc.player.activeWeaponId
        ? clamp01(1.0F - weapon.timeSinceLastShotSeconds / 0.075F) : 0.0F;
    const float flash = std::max(tracedFlash, predictedFlash);
    if (flash <= 0.0F) {
        return;
    }

    const auto& rig = presentation.rig;
    const auto& ejection = player::firstPersonRigSocket(rig, player::FirstPersonRigSocket::EjectionPort);
    const auto muzzle = presentation.muzzleWorld ? rigidChestAttachment(*presentation.muzzleWorld) : rig.muzzle;
    const auto muzzlePosition = muzzle.position + desc.cameraTravelOffset;
    constexpr float plumeSeconds = .050F;
    const float plume = clamp01(1.0F - weapon.timeSinceLastShotSeconds / plumeSeconds);
    const float apertureScale = 1.0F - .32F * clamp01(desc.player.adsAlpha);
    if (plume > 0.0F) {
        const float energy = plume * plume;
        const float size = apertureScale * (0.63F + 0.37F * plume);
        const auto appendImpulse = [&](novacore::math::Vec3 center, novacore::math::Vec2 halfExtents,
                                       std::array<float, 4> emission) {
            frame.lightImpulses.push_back({center, halfExtents, emission, layer});
            ++stats.firstPersonFeedbackPrimitiveCount;
        };
        const auto forward = rotateY(rotateX({0.0F, 0.0F, 1.0F}, muzzle.pitchDegrees), muzzle.yawDegrees);
        appendImpulse(muzzlePosition + forward * 0.015F, {0.018F * size, 0.016F * size},
                      {1.0F, 0.57F, 0.22F, 0.64F * energy});
        appendImpulse(muzzlePosition + forward * 0.038F, {0.013F * size, 0.013F * size},
                      {1.0F, 0.86F, 0.59F, 0.50F * energy});
        if (presentation.ejectionWorld || (!desc.projectRifleReady && ejection.valid)) {
            const auto eject = presentation.ejectionWorld ? rigidChestAttachment(*presentation.ejectionWorld)
                : player::FirstPersonRigAttachment{.position = ejection.worldPosition, .yawDegrees = ejection.yawDegrees,
                      .pitchDegrees = ejection.pitchDegrees, .rollDegrees = ejection.rollDegrees};
            const auto localToWorld = player::firstPersonAttachmentMatrix(eject);
            const auto side = novacore::animation::transformDirection(localToWorld, {-1.0F, 0.45F, -0.18F});
            const auto center = eject.position + desc.cameraTravelOffset + side * (0.008F + 0.035F * (1.0F - plume));
            appendImpulse(center, {0.009F, 0.007F}, {1.0F, 0.69F, 0.35F, 0.30F * energy});
        }
    }

    if (tracedFlash <= 0.0F) {
        return;
    }
    const auto& shot = desc.player.shotFeedback;
    const auto lineColor = shot->hit
        ? std::array<float, 4>{1.0F, 0.28F, 0.18F, 0.92F}
        : std::array<float, 4>{1.0F, 0.78F, 0.22F, 0.58F};
    frame.worldLines.push_back(novacore::render::RenderLine3D{
        muzzlePosition,
        shot->traceEnd,
        lineColor,
    });
    ++stats.worldLineCount;
    ++stats.hitFeedbackLineCount;

}

void appendLanePressureVisuals(
    novacore::render::RenderFrameInfo& frame,
    const DevRangeRenderSceneDesc& desc,
    const DevTargetLane& lane,
    DevRangeRenderSceneStats& stats) {
    if (!lane.pressureActive || lane.pressure01 <= 0.02F) {
        return;
    }

    const float pressure = clamp01(lane.pressure01);
    const auto target = lane.target.position;
    const auto pressureColor = std::array<float, 4>{
        0.94F,
        0.18F + (0.30F * (1.0F - pressure)),
        0.10F,
        0.28F + (pressure * 0.42F),
    };
    appendBox(
        frame,
        {target.x, 0.035F, target.z},
        {lane.target.radiusMeters + (pressure * 0.55F), 0.028F, lane.target.radiusMeters + (pressure * 0.55F)},
        pressureColor,
        stats);
    ++stats.activeLanePressurePrimitiveCount;
    appendBox(
        frame,
        target + novacore::math::Vec3{0.0F, 0.18F + (pressure * 0.40F), 0.0F},
        {0.052F + (pressure * 0.038F), 0.24F + (pressure * 0.34F), 0.052F + (pressure * 0.038F)},
        {pressureColor[0], pressureColor[1] * 1.20F, pressureColor[2], pressureColor[3] * 0.72F},
        stats);
    ++stats.activeLanePressurePrimitiveCount;

    frame.worldLines.push_back(novacore::render::RenderLine3D{
        target,
        playerEyePosition(desc),
        {1.0F, 0.20F, 0.14F, 0.30F + (pressure * 0.40F)},
    });
    ++stats.worldLineCount;
    ++stats.activeLanePressurePrimitiveCount;
}

void appendAssetStageGuides(
    novacore::render::RenderFrameInfo& frame,
    DevRangeRenderSceneStats& stats) {
    appendBox(frame, {-2.75F, 0.08F, -5.15F}, {0.62F, 0.08F, 0.44F}, kAssetStagePlinthTint, stats);
    appendBox(frame, {-1.25F, 0.88F, -6.65F}, {0.70F, 0.08F, 0.38F}, kAssetStagePlinthTint, stats);
    appendBox(frame, {0.95F, 0.90F, -6.65F}, {0.74F, 0.08F, 0.38F}, kAssetStagePlinthTint, stats);
    appendBox(frame, {2.55F, 0.80F, -6.72F}, {0.42F, 0.07F, 0.30F}, kAssetStagePlinthTint, stats);
}

void appendWeaponPickupPads(
    novacore::render::RenderFrameInfo& frame,
    DevRangeRenderSceneStats& stats) {
    static constexpr std::array<WeaponPickupPlacement, 4> kPickups{
        WeaponPickupPlacement{{-4.95F, 0.0F, -7.78F}, {0.34F, 0.62F, 0.70F, 0.74F}},
        WeaponPickupPlacement{{-0.55F, 0.0F, -7.86F}, {0.62F, 0.58F, 0.36F, 0.74F}},
        WeaponPickupPlacement{{1.45F, 0.0F, -7.82F}, {0.26F, 0.72F, 0.84F, 0.74F}},
        WeaponPickupPlacement{{3.15F, 0.0F, -7.86F}, {0.78F, 0.64F, 0.42F, 0.74F}},
    };

    for (const auto& pickup : kPickups) {
        appendBox(frame, pickup.position + novacore::math::Vec3{0.0F, 0.035F, 0.0F}, {0.46F, 0.035F, 0.46F}, pickup.color, stats);
        appendBox(
            frame,
            pickup.position + novacore::math::Vec3{0.0F, 0.24F, 0.0F},
            {0.07F, 0.18F, 0.07F},
            {pickup.color[0] * 1.18F, pickup.color[1] * 1.18F, pickup.color[2] * 1.18F, 0.82F},
            stats);
    }
}

} // namespace

std::optional<DetachableEquipmentGeometry> splitEquipmentAttachment(
    const novacore::assets::GltfMeshData& equipment, std::string_view attachmentNode) {
    const auto node = std::ranges::find(equipment.nodes, attachmentNode, &novacore::assets::GltfNodeData::name);
    if (node == equipment.nodes.end() || node->meshIndex < 0 ||
        std::ranges::count(equipment.nodes, attachmentNode, &novacore::assets::GltfNodeData::name) != 1) {
        return std::nullopt;
    }
    const int index = static_cast<int>(node->nodeIndex);
    const auto& primitives = equipment.primitives;
    const auto part = std::ranges::find(primitives, index, &novacore::assets::GltfPrimitiveData::nodeIndex);
    if (primitives.size() < 2 || part == primitives.end() || !part->nodeTransformBaked || part->skinIndex >= 0 ||
        std::ranges::count(primitives, index, &novacore::assets::GltfPrimitiveData::nodeIndex) != 1) {
        return std::nullopt;
    }
    DetachableEquipmentGeometry result;
    result.receiver = equipment;
    result.attachment.path = equipment.path;
    result.attachment.sceneInfo = equipment.sceneInfo;
    result.attachment.materials = equipment.materials;
    result.attachment.images = equipment.images;
    result.attachment.textures = equipment.textures;
    result.attachment.samplers = equipment.samplers;
    auto selected = result.receiver.primitives.begin() + (part - primitives.begin());
    result.attachment.primitives.push_back(std::move(*selected));
    result.receiver.primitives.erase(selected);
    return result;
}

player::FirstPersonRigAttachment projectFPSPlayerAttachment(const DevRangePlayerRenderState& state) {
    player::FirstPersonRigAttachment attachment{};
    // Traversal already rotates the pelvis and spine in the sampled rig.
    // Fade out the old whole-mesh approximation as that pose takes over.
    const auto& pose = state.animation;
    const float rootWeight = state.hasAnimationFrame ? player::projectRootWeight(pose) : 0.0F;
    attachment.position = state.position + pose.thirdPersonBodyOffset * rootWeight;
    attachment.position.y += state.projectStanceOffsetY;
    attachment.scale = {1, 1, 1};
    attachment.yawDegrees = state.view.yawDegrees;
    attachment.pitchDegrees = pose.thirdPersonBodyPitchDegrees * rootWeight;
    attachment.rollDegrees = (pose.thirdPersonBodyRollDegrees - state.cameraRollDegrees * 0.18F) * rootWeight;
    attachment.alpha = 1.0F;
    return attachment;
}

std::optional<novacore::animation::Mat4> operatorWeaponMarker(
    const novacore::render::MeshCatalog& catalog, const novacore::animation::GripProfile& profile) {
    DevRangeRenderSceneDesc desc{};
    desc.meshCatalog = &catalog;
    return cookedMarkerWorld(desc,profile.weaponAsset,profile.weaponSocket,{});
}

std::optional<player::FirstPersonRigAttachment> mountedOperatorWeapon(const novacore::animation::Mat4& hand,
    const player::FirstPersonRigAttachment& body, const novacore::animation::Mat4& marker,
    const novacore::animation::GripProfile& profile) {
    const auto anchor = novacore::animation::multiply(player::firstPersonAttachmentMatrix(body),hand);
    const auto placement = novacore::animation::gripAttachmentPose(anchor,marker,profile);
    if (!placement) return std::nullopt;
    return rigidChestAttachment(*placement);
}

FirstPersonPresentation evaluateA1ObserverEquipment(const DevRangeRenderSceneDesc& desc,
    const novacore::animation::Mat4& chestMount, bool sidearm) {
    FirstPersonPresentation result{};
    result.armsAssetId = kA1ObserverAssetId;
    result.weaponAssetId = sidearm ? firstPersonWeaponMount("sidearm_01").assetId : kVesperAssetId;
    const auto motion = player::evaluateProjectWeaponMotion(desc.player.animation, desc.player.weapon,
        desc.player.activeWeaponClass, desc.player.adsAlpha, firstPersonShotAmount(desc.player, 0.115F));
    auto mount = rigidChestAttachment(chestMount);
    mount.pitchDegrees -= desc.player.view.pitchDegrees;
    result.rig.weapon = projectWeaponActionAttachment(mount, motion);
    result.weaponColor = {1, 1, 1, 1};
    result.weaponWorld = player::firstPersonAttachmentMatrix(result.rig.weapon);
    result.rightGripWorld = cookedMarkerWorld(desc, result.weaponAssetId, "socket_grip_r", result.weaponWorld);
    result.leftGripWorld = cookedMarkerWorld(desc, result.weaponAssetId, "socket_grip_l", result.weaponWorld);
    if (!sidearm) applyProjectSupportTravel(desc, motion, result);
    return result;
}

FirstPersonPresentation evaluateFirstPersonPresentation(const DevRangeRenderSceneDesc& desc) {
    FirstPersonPresentation result{};
    const auto view = renderView(desc);
    const auto eye = playerEyePosition(desc);
    const auto& mount = firstPersonWeaponMount(desc.player.activeWeaponId, desc.a1MatchPrimary);
    const auto& bodyMount = firstPersonBodyMount();
    // Identity placeholder: Project arms are attached to the same animated
    // player root as the body below, never floated in front of the camera.
    static constexpr FirstPersonArmMount projectArms{
        kProjectFPSArmsAssetId, {}, {},
        {1.0F, 1.0F, 1.0F}, {1.0F, 1.0F, 1.0F, 1.0F}};
    const auto& armsMount = desc.projectFPSPreview ? projectArms : firstPersonArmMount(desc.player.adsAlpha > 0.35F);

    player::CharacterAnimationFrame animation = desc.player.animation;
    if (!desc.player.hasAnimationFrame) {
        player::CharacterAnimationState fallbackState{};
        animation = player::evaluateCharacterAnimation(
            fallbackState,
            player::CharacterAnimationInput{
                {},
                desc.player.movementMode,
                desc.player.movementTech,
                desc.player.weapon,
                desc.player.speed01,
                desc.player.cameraRollDegrees,
                desc.player.mantleProgress01,
                1.0F / 60.0F,
                desc.player.hasWallRunContact,
                desc.player.adsAlpha > 0.35F,
                false,
                false,
                false,
            });
    }

    player::FirstPersonRigInput rigInput{};
    rigInput.cameraPosition = eye;
    rigInput.view = view;
    rigInput.animation = animation;
    rigInput.weapon = desc.player.weapon;
    rigInput.weaponClass = desc.player.activeWeaponClass;
    rigInput.movementMode = desc.player.movementMode;
    rigInput.headBobOffset = desc.player.headBobOffset;
    rigInput.weaponSwayOffset = desc.player.weaponSwayOffset;
    rigInput.weaponMount = toRigMount(mount);
    rigInput.armsMount = toRigMount(armsMount);
    const bool a1Rifle = desc.useHandConstraints && !desc.projectFPSPreview &&
        (mount.assetId == "wpn_project_rifle_m4a1" || desc.a1MatchPrimary) && desc.meshResources &&
        desc.meshResources->contains(std::string(mount.assetId));
    if (desc.useHandConstraints && !desc.projectFPSPreview) {
        // A close, centered two-handed posture for the pistol. Both hand
        // constraints target cooked contacts on its grip.
        if (a1Rifle) {
            // Normalized M4 origin is its firing grip. In ADS the sight crown
            // sits 151 mm above it. Keep both A1 shoulders within arm's reach.
            if (!desc.a1MatchPrimary) {
                rigInput.weaponMount.hipOffset = {0.13F, -0.22F, 0.40F};
                rigInput.weaponMount.adsOffset = {0.0F, -0.146F, 0.34F};
            }
            rigInput.armsMount.hipOffset = {0.04F, -0.02F, 0.24F};
            rigInput.armsMount.adsOffset = {0.0F, -0.02F, 0.24F};
        } else if (desc.player.activeWeaponClass == weapons::WeaponClass::Sidearm) {
            rigInput.armsMount.hipOffset = {0.15F, -0.20F, 0.84F};
            rigInput.armsMount.adsOffset = {0.025F, -0.11F, 0.78F};
        } else {
            rigInput.armsMount.hipOffset = {0.28F, -0.15F, 1.00F};
            rigInput.armsMount.adsOffset = {0.055F, -0.015F, 0.82F};
        }
        const float scale = a1Rifle ? 1.0F : 0.90F;
        rigInput.armsMount.scale = {scale, scale, scale};
    }
    rigInput.bodyMount = toRigMount(bodyMount);
    rigInput.weaponSockets = mount.sockets;
    rigInput.cameraRollDegrees = desc.player.cameraRollDegrees;
    rigInput.adsAlpha = desc.player.adsAlpha;
    rigInput.speed01 = desc.player.speed01;
    rigInput.mantleProgress01 = desc.player.mantleProgress01;
    rigInput.hasWallRunContact = desc.player.hasWallRunContact;
    rigInput.hasAnimationFrame = desc.player.hasAnimationFrame;
    const auto rig = player::evaluateFirstPersonRig(rigInput);

    // Correct only an active zoom trailing the weapon. Explicit hip,
    // already synchronized poses and zoom-out keep their authored weight.
    // The optic and the offsets applied after it must finish together.
    const float zoom = desc.player.adsAlpha;
    const float draw = desc.player.weapon.adsAlpha;
    const bool closing = (desc.projectRifleReady || desc.a1MatchPrimary) && zoom > 0.F && zoom < draw;
    const float sightWeight = closing ? std::max(zoom, rifleTravel(draw)) : zoom;
    const auto motion = player::evaluateProjectWeaponMotion(
        animation, desc.player.weapon, desc.player.activeWeaponClass, sightWeight,
        firstPersonShotAmount(desc.player, 0.115F));
    if (desc.projectFPSPreview && !desc.projectRifleReady && desc.useHandConstraints &&
        (desc.player.activeWeaponClass == weapons::WeaponClass::Sidearm ||
         desc.player.activeWeaponClass == weapons::WeaponClass::Smg ||
         desc.player.activeWeaponClass == weapons::WeaponClass::Shotgun)) {
        return projectSocketMountedWeapon(desc, rig, mount.assetId, eye, view, motion);
    }

    if (desc.projectRifleReady) {
        result.rig = rig;
        result.rig.arms = projectFPSPlayerAttachment(desc.player);
        const auto playerWorld = player::firstPersonAttachmentMatrix(result.rig.arms);
        if (!desc.player.rifleReadyMount) {
            throw std::runtime_error("Sampled Project Rifle Ready chest mount is missing");
        }
        const auto chestMount = novacore::animation::multiply(playerWorld, *desc.player.rifleReadyMount);
        // Bring the weapon across the chest in free carry. Keeping the
        // firing wrist only 20 cm in front of the same-side shoulder folds a
        // human forearm sharply even with a perfectly pinned palm surface.
        const auto carry = player::firstPersonAttachmentMatrix({
            .position=novacore::math::Vec3{.014F,-.066F,.028F} +
                novacore::math::Vec3{-.027F,-.001F,.012F} * desc.player.rifleIdleCarryWeight,
            .yawDegrees=3.F, .pitchDegrees=4.5F});
        const auto authoredMount = novacore::animation::multiply(chestMount,carry);
        const auto sight = cookedMarkerWorld(desc, kProjectReadyWeaponAssetId, "socket_ads_sight", {});
        if (!sight) {
            throw std::runtime_error("Authored Project M4 sight marker is missing");
        }
        auto aimedMount = projectWeaponAimMount(studioReadyCarry(desc, authoredMount), *sight, desc.player, eye, view, sightWeight);
        if (animation.reloadAlpha > 0.0F) {
            // Keep the exchange in the sampled shoulder frame. A camera-relative
            // mount pulled the wrist past its reach as the eye turned or pitched.
            // Raise the exchange as the support hand travels below the well.
            // In the normal camera this leaves the full extraction stroke and
            // the returning fingers visible beneath the receiver.
            const auto exchange = player::firstPersonAttachmentMatrix({
                .position={.09F,.100F,.125F}, .yawDegrees=43.F, .pitchDegrees=-15.F, .rollDegrees=9.F});
            const float w = animation.reloadAlpha;
            aimedMount = blendWeaponMount(aimedMount,
                novacore::animation::multiply(chestMount,exchange),w*w*(3.F-2.F*w));
        }
        result.rig.weapon = projectWeaponActionAttachment(aimedMount, motion);
        result.rifleClearance = player::clearRifle(desc.rifleObstacles, result.rig.arms, eye, result.rig.weapon,
                                                   animation.sprintCarryAlpha, motion.supportReloadAlpha);
        result.weaponWorld = player::firstPersonAttachmentMatrix(result.rig.weapon);
        if (animation.rifleShot.trigger > 0.F) {
            result.rig.trigger = rigidChestAttachment(
                player::projectTriggerTransform(result.weaponWorld, animation.rifleShot.trigger));
        }
        result.weaponAssetId = kProjectReadyWeaponAssetId;
        result.armsAssetId = kProjectFPSArmsAssetId;
        result.weaponColor = {0.97F, 0.98F, 1.0F, 1.0F};
        result.armsColor = armsMount.color;
        result.muzzleWorld = cookedMarkerWorld(desc, result.weaponAssetId, "socket_muzzle", result.weaponWorld);
        result.ejectionWorld = cookedMarkerWorld(desc, result.weaponAssetId, "socket_eject", result.weaponWorld);
        result.rightGripWorld =
            cookedMarkerWorld(desc, result.weaponAssetId, "socket_palm_contact_r", result.weaponWorld);
        result.leftGripWorld =
            cookedMarkerWorld(desc, result.weaponAssetId, "socket_palm_contact_l", result.weaponWorld);
        if (!result.muzzleWorld || !result.rightGripWorld || !result.leftGripWorld) {
            throw std::runtime_error("Authored Project M4 contact/muzzle markers are missing");
        }
        if (motion.magazineExtractionAlpha > 0.0F) {
            const auto part = cookedMarkerWorld(desc, result.weaponAssetId, "Magazine", {});
            const auto palm = cookedMarkerWorld(desc, result.weaponAssetId, "socket_reload_l", {});
            if (part && palm) {
                result.rig.magazine = rigidChestAttachment(novacore::animation::multiply(
                    result.weaponWorld, player::projectMagazineTransform(motion, *part, *palm)));
                result.magazineWorldOffset = result.rig.magazine->position - result.rig.weapon.position;
            }
        }
        applyProjectSupportTravel(desc, motion, result);
        const auto cooked = cookedSocketRig(desc, result.weaponAssetId);
        result.cookedSocketCount = cooked.socketCount;
        result.gripBoundCount = bindFirstPersonRigToCookedWeaponSockets(
            result.rig, cooked, result.rig.weapon.position, result.rig.weapon.scale, result.rig.weapon.yawDegrees,
            result.rig.weapon.pitchDegrees, result.rig.weapon.rollDegrees);
        return result;
    }

    auto weapon = rig.weapon;
    const auto& rootSocket = player::firstPersonRigSocket(rig, player::FirstPersonRigSocket::WeaponRoot);
    if (rootSocket.valid) {
        weapon.position = rootSocket.worldPosition;
        weapon.yawDegrees = rootSocket.yawDegrees;
        weapon.pitchDegrees = rootSocket.pitchDegrees;
        weapon.rollDegrees = rootSocket.rollDegrees;
    }
    if (desc.a1MatchPrimary) {
        const auto sight = cookedMarkerWorld(desc, kVesperAssetId, "socket_ads_sight", {});
        if (!sight) throw std::runtime_error("Vesper field optical reference missing");
        weapon = projectWeaponAimMount(weapon, *sight, desc.player, eye, view, sightWeight, 0.52F);
        const auto camera = player::firstPersonAttachmentMatrix({
            .position=eye, .yawDegrees=view.yawDegrees, .pitchDegrees=-view.pitchDegrees,
            .rollDegrees=-desc.player.cameraRollDegrees});
        // Aiming and leaving carry overlap. Bound the remaining travel
        // instead of multiplying the two fades and accelerating twice.
        const float sprint = std::min(animation.sprintCarryAlpha, 1.F - std::max(draw, zoom)) *
            (1.F - animation.reloadAlpha);
        if (sprint > 0.F) {
            if (const auto carry = cookedMarkerWorld(desc, kVesperAssetId, "socket_field_sprint", camera)) {
                weapon = blendWeaponMount(weapon, *carry, rifleTravel(sprint));
            }
        }
        if (animation.reloadAlpha > 0.0F) {
            // The Vesper cell sits below the high carry loop. Bring the right
            // grip across the chest and turn the working side into view before
            // solving either arm, retaining the same weapon and hand contacts.
            const auto originalExchange = player::firstPersonAttachmentMatrix({
                .position={-0.27F,-.09F,.55F},
                .yawDegrees=52.0F, .pitchDegrees=5.0F, .rollDegrees=20.0F});
            const auto exchange=cookedMarkerWorld(desc,kVesperAssetId,"socket_field_exchange",camera)
                .value_or(novacore::animation::multiply(camera,originalExchange));
            const float w = animation.reloadAlpha;
            weapon = blendWeaponMount(weapon,exchange,w*w*(3.0F-2.0F*w));
        }
        // The aligned sight replaces the generic firing pose at full ADS.
        // Restore only the fraction of the impulse lost in that blend.
        const float aimed = player::projectRifleAimWeight(sightWeight);
        auto aimedKick = player::projectShotMotion(desc.player.activeWeaponClass, sightWeight,
            std::max(animation.fireAlpha, firstPersonShotAmount(desc.player, 0.115F)));
        aimedKick.position = aimedKick.position * aimed;
        aimedKick.pitchDegrees *= aimed;
        weapon = projectWeaponActionAttachment(weapon, aimedKick);
    }
    auto weaponPosition = weapon.position;
    const auto weaponYaw = weapon.yawDegrees;
    const auto weaponPitch = weapon.pitchDegrees;
    const auto weaponRoll = weapon.rollDegrees;
    const auto primary = desc.meshResources != nullptr ? desc.meshResources->find(std::string(mount.assetId))
                                                       : MeshResourceLookup::const_iterator{};
    const bool hasPrimary =
        desc.meshResources != nullptr && primary != desc.meshResources->end() && primary->second.isValid();
    const std::string_view selectedWeaponAssetId = hasPrimary ? mount.assetId : mount.fallbackAssetId;
    result.skippedWeaponMeshCount = hasPrimary ? 0U : 1U;
    const auto cookedRig = cookedSocketRig(desc, selectedWeaponAssetId);
    result.cookedSocketCount += cookedRig.socketCount;
    if (!a1Rifle && cookedRig.muzzle.has_value()) {
        const auto& muzzleSocket = player::firstPersonRigSocket(rig, player::FirstPersonRigSocket::Muzzle);
        if (muzzleSocket.valid) {
            weaponPosition = alignMeshPositionToSocket(
                muzzleSocket.worldPosition,
                *cookedRig.muzzle,
                weapon.scale,
                weaponYaw,
                weaponPitch,
                weaponRoll);
            ++result.alignedMeshCount;
        }
    }

    auto presentedRig = rig;
    result.gripBoundCount += bindFirstPersonRigToCookedWeaponSockets(
        presentedRig,
        cookedRig,
        weaponPosition,
        weapon.scale,
        weaponYaw,
        weaponPitch,
        weaponRoll);
    const auto cookedArmsRig = cookedArmsSocketRig(desc, armsMount.assetId);
    result.cookedSocketCount += cookedArmsRig.socketCount;
    if (!desc.useHandConstraints && !desc.projectFPSPreview) {
        result.armsBoundCount += bindFirstPersonArmsMeshToRigSockets(presentedRig, cookedArmsRig);
    }
    if (desc.projectFPSPreview) {
        presentedRig.arms = projectFPSPlayerAttachment(desc.player);
    }
    result.rig = presentedRig;
    result.weaponAssetId = selectedWeaponAssetId;
    result.armsAssetId = armsMount.assetId;
    result.weaponColor = mount.color;
    result.armsColor = armsMount.color;
    result.weaponWorld = player::firstPersonAttachmentMatrix(presentedRig.weapon);
    result.muzzleWorld = cookedMarkerWorld(desc, selectedWeaponAssetId, "socket_muzzle", result.weaponWorld);
    result.ejectionWorld = cookedMarkerWorld(desc, selectedWeaponAssetId, "socket_eject", result.weaponWorld);
    result.rightGripWorld = cookedMarkerWorld(desc, selectedWeaponAssetId, "socket_grip_r", result.weaponWorld);
    result.leftGripWorld = cookedMarkerWorld(desc, selectedWeaponAssetId, "socket_grip_l", result.weaponWorld);
    if (desc.a1MatchPrimary) applyProjectSupportTravel(desc, motion, result);
    return result;
}

DevRangeRenderSceneStats DevRangeRenderSceneBuilder::append(
    novacore::render::RenderFrameInfo& frame,
    const DevRangeRenderSceneDesc& desc) const {
    DevRangeRenderSceneStats stats{};
#if defined(NOVACORE_RENDER_HAS_LOCAL_IRRADIANCE)
    // One prepared game world per render thread. A frame retains immutable
    // values only; no scene or renderer references escape to the bake.
    static thread_local AuthoredIrradiance irradiance;
    frame.localIrradiance.reset();
    const bool rebuilding = desc.preparedWorld && desc.greyboxWorld &&
        desc.preparedWorld->meshes.size() != desc.greyboxWorld->authoredMeshes.instances.size();
#endif
    if (desc.greyboxWorld == nullptr || desc.meshResources == nullptr) {
#if defined(NOVACORE_RENDER_HAS_LOCAL_IRRADIANCE)
        irradiance.invalidate();
#endif
        return stats;
    }

    frame.sky = desc.sky;
    stats.skyPassEnabled = desc.sky.enabled;
    frame.lighting = desc.lighting;
    if (desc.greyboxWorld->id == kOuterFacilityWorldId) {
        // Blue orbital twilight, warm dust at the horizon, key across the customs facade.
        frame.sky.zenithColor = {0.028F, 0.105F, 0.245F, 1.0F};
        frame.sky.horizonColor = {0.58F, 0.34F, 0.19F, 1.0F};
        frame.sky.gradientPower = 0.65F;
        frame.sky.horizonHeight = 0.42F;
        frame.sky.hazeStrength = 0.16F;
        frame.sky.cloudStrength = 0.075F;
        frame.lighting.sunDirection = {-0.64F, 0.45F, 0.75F};
        frame.lighting.fillDirection = {0.66F, 0.40F, 0.64F};
        frame.lighting.ambientIntensity = 0.49F;
    }
    if (const auto* map = desc.greyboxWorld->prototype) {
        frame.sky.enabled = true;
        stats.skyPassEnabled = true;
        frame.sky.hazeStrength = map->haze;
        frame.sky.cloudStrength = map->clouds;
        frame.sky.sunIntensity = map->sun;
        frame.sky.horizonHeight = 0.47F;
        frame.sky.gradientPower = 0.75F;
        const auto& world = *desc.greyboxWorld;
        const auto angles = world.night ? map->nightAzimuthElevation : map->dayAzimuthElevation;
        constexpr float radians = 0.01745329252F;
        const float azimuth = angles[0] * radians, elevation = angles[1] * radians;
        const novacore::math::Vec3 key{std::sin(azimuth) * std::cos(elevation), std::sin(elevation),
                                       std::cos(azimuth) * std::cos(elevation)};
        frame.lighting.sunDirection = key;
        frame.lighting.fillDirection = {-key.x, 0.35F, -key.z};
        frame.lighting.fillIntensity = 0.18F;
        frame.lighting.contrast = 1.13F;
        frame.lighting.saturation = 1.13F;
        frame.sky.zenithColor = desc.greyboxWorld->zenith;
        frame.sky.horizonColor = desc.greyboxWorld->horizon;
        frame.lighting.ambientIntensity = map->ambient;
        if (world.night) {
            frame.sky.zenithColor = {0.006F,0.014F,0.046F,1};
            frame.sky.horizonColor = {world.horizon[0] * 0.085F, world.horizon[1] * 0.115F,
                                      world.horizon[2] * 0.23F, 1};
            frame.sky.groundColor = {0.006F,0.012F,0.022F,1};
            frame.sky.sunIntensity = 0.08F;
            frame.sky.hazeStrength *= 0.65F;
            frame.lighting.ambientIntensity = 0.18F;
            frame.lighting.fillIntensity = 0.12F;
        }
#if defined(NOVACORE_RENDER_HAS_LOCAL_LIGHTS)
        const auto horizon = world.horizon;
        const auto& scattering = frame.sky.horizonColor;
        frame.lighting.heightFog = {{scattering[0],scattering[1],scattering[2]},
            map->fogDensity * (world.night ? 0.82F : 1.F), world.playerSpawn.y + 1.5F,
            0.065F, 7.0F, 0.40F};
        const bool orbital = map->slug == "helion" || map->slug == "kairon" || map->slug == "umbra";
        frame.sky.panoramaSeconds = desc.atmosphereSeconds;
        frame.sky.panoramaFlow = orbital ? 0.06F : 0.86F;
        frame.sky.panoramaScintillation = orbital ? 0.80F : world.night ? 0.2F : 0.F;
        frame.lighting.keyRadiance = world.night ? novacore::math::Vec3{0.22F,0.39F,0.70F}
            : novacore::math::Vec3{0.90F + horizon[0] * 1.10F, 0.90F + horizon[1] * 0.80F, 0.90F + horizon[2] * 0.55F};
        frame.lighting.fillRadiance = world.night ? novacore::math::Vec3{0.26F,0.40F,0.65F}
            : novacore::math::Vec3{0.78F,0.90F,1.05F};
        frame.lighting.ambientRadiance = world.night ? novacore::math::Vec3{0.17F,0.27F,0.43F}
            : novacore::math::Vec3{0.85F,0.92F,1.0F};
        if (map->slug == "nysa") {
            const auto mist = world.night ? novacore::math::Vec3{.045F,.087F,.11F}
                                          : novacore::math::Vec3{.22F,.30F,.24F};
            frame.lighting.heightFog = {mist, map->fogDensity, 1.3F, .18F, 11.5F, .24F};
            frame.lighting.keyRadiance = world.night ? novacore::math::Vec3{.32F,.46F,.69F}
                                                     : novacore::math::Vec3{1.58F,1.29F,.93F};
            frame.lighting.fillRadiance = world.night ? novacore::math::Vec3{.30F,.46F,.56F}
                                                      : novacore::math::Vec3{.72F,.89F,.92F};
            frame.sky.panoramaFlow = .63F;
        }
        const auto eye = playerEyePosition(desc);
        std::array<PrototypeLight, 8> nearest{};
        const auto end = std::partial_sort_copy(world.lights.begin(), world.lights.end(), nearest.begin(), nearest.end(),
            [eye](const auto& a, const auto& b) {
                return (a.position - eye).lengthSquared() < (b.position - eye).lengthSquared();
            });
        frame.lighting.pointLightCount = static_cast<std::uint32_t>(end - nearest.begin());
        for (std::size_t i = 0; i < frame.lighting.pointLightCount; ++i) {
            const auto& source = nearest[i];
            frame.lighting.pointLights[i] = {source.position, source.radius, source.color,
                                            source.intensity * (world.night ? 1.F : 0.30F)};
        }
#endif
    }
    frame.camera3D.enabled = true;
    frame.camera3D.position = playerEyePosition(desc) + desc.cameraTravelOffset;
    const auto view = renderView(desc);
    frame.camera3D.yawDegrees = view.yawDegrees;
    frame.camera3D.pitchDegrees = view.pitchDegrees;
    frame.camera3D.rollDegrees = desc.player.cameraRollDegrees;
    frame.camera3D.verticalFovDegrees = desc.player.hasCameraRig
        ? desc.player.verticalFovDegrees
        : desc.verticalFovDegrees;
    frame.camera3D.nearPlane = desc.nearPlane;
    frame.camera3D.farPlane = desc.greyboxWorld->prototype ? std::max(desc.farPlane, 240.F) : desc.farPlane;

    const auto targetLaneCount = desc.targetRange == nullptr ? 0U : desc.targetRange->lanes.size();
    frame.worldBoxes.reserve(frame.worldBoxes.size() + desc.greyboxWorld->primitives.size() + (targetLaneCount * 3U) + 29U);
    if (!canReuseAuthoredDraws(frame, desc)) {
        frame.worldMeshes.reserve(frame.worldMeshes.size() + desc.greyboxWorld->authoredMeshes.instances.size()
                                  + 13U + (targetLaneCount * 2U));
    }
    frame.contactShadows.reserve(frame.contactShadows.size() + 12U + targetLaneCount);

    appendWorldGeometry(frame, desc, stats);
#if defined(NOVACORE_RENDER_HAS_LOCAL_IRRADIANCE)
    irradiance.update(frame, desc, rebuilding);
#endif
    if (!desc.greyboxWorld->authored) {
        appendStaticShowcaseMeshes(frame, desc, stats);
        appendTargetLaneMeshes(frame, desc, stats);
    }
    stats.firstPersonViewmodelActive = desc.player.hasCameraRig;
    appendLocalPlayerBodyMesh(frame, desc, stats);
    // Let terrain, structures and props reject covered panorama pixels through depth.
    appendSkyboxMesh(frame, desc, stats);
    if (stats.firstPersonViewmodelActive) {
        appendFirstPersonMeshes(frame, desc, stats);
    }
    const auto& step = desc.player.movementTech;
    if (step.energyPlatformSeconds > 0.F) {
        // GameApp supplies (fixed tick + interpolation alpha) / 60.
        // A standalone scene without a clock shows the current endpoint.
        const float ticks = desc.atmosphereSeconds * 60.F;
        const float phase = ticks - std::floor(ticks);
        // A rounded time at an exact tick can multiply back to just
        // below that tick. Do not visit the end before the beginning.
        const float alpha = ticks <= 0.F ? 1.F :
            (1.F - phase <= ticks * std::numeric_limits<float>::epsilon() ? 0.F : phase);
        const auto first = frame.worldLines.size();
        appendHoloStep(frame, step, (alpha - 1.F) / 60.F);
        stats.worldLineCount += frame.worldLines.size() - first;
    }
    if (desc.showWorldDebugLines) {
        appendMovementTechVisuals(frame, desc, stats);
        appendWorldDebugLines(frame, desc, stats);
    }
    return stats;
}

novacore::render::MeshResourceHandle DevRangeRenderSceneBuilder::findMesh(
    const DevRangeRenderSceneDesc& desc,
    std::string_view assetId) const {
    if (desc.meshResources == nullptr) {
        return {};
    }

    const auto it = desc.meshResources->find(std::string(assetId));
    if (it == desc.meshResources->end()) {
        return {};
    }
    return it->second;
}

bool DevRangeRenderSceneBuilder::appendMesh(
    novacore::render::RenderFrameInfo& frame,
    const DevRangeRenderSceneDesc& desc,
    std::string_view assetId,
    novacore::math::Vec3 position,
    novacore::math::Vec3 scale,
    float yawDegrees,
    std::array<float, 4> color,
    DevRangeRenderSceneStats& stats,
    float pitchDegrees,
    float rollDegrees,
    novacore::render::RenderMeshLayer layer,
    bool castsContactShadow,
    novacore::render::MeshResourceHandle resourceOverride) const {
    const auto handle = resourceOverride.isValid() ? resourceOverride : findMesh(desc, assetId);
    if (!handle.isValid()) {
        ++stats.skippedMeshInstanceCount;
        return false;
    }

    const auto material = materialFallbackForAsset(assetId);
    frame.worldMeshes.push_back(novacore::render::RenderMesh3D{
        handle,
        std::string(assetId),
        position,
        scale,
        yawDegrees,
        pitchDegrees,
        rollDegrees,
        color,
        material,
        {},
        layer,
        layer == novacore::render::RenderMeshLayer::World,
        layer == novacore::render::RenderMeshLayer::World,
    });
    ++stats.meshInstanceCount;
    if (usesMaterialFallbackProfile(material)) {
        ++stats.materialFallbackProfileCount;
    }
    if (castsContactShadow && layer == novacore::render::RenderMeshLayer::World &&
        assetId != "env_project_skybox1") {
        const float horizontalScale = std::max(std::abs(scale.x), std::abs(scale.z));
        const float height = std::max(0.0F, position.y);
        frame.contactShadows.push_back(novacore::render::RenderContactShadow3D{
            position,
            0.018F,
            {
                std::clamp(horizontalScale * 0.52F, 0.16F, 1.35F),
                std::clamp(horizontalScale * 0.36F, 0.12F, 0.95F),
            },
            std::clamp(height, 0.0F, 3.0F),
            0.82F,
            0.86F,
        });
        ++stats.contactShadowCount;
    }
    return true;
}

void DevRangeRenderSceneBuilder::appendWorldGeometry(
    novacore::render::RenderFrameInfo& frame,
    const DevRangeRenderSceneDesc& desc,
    DevRangeRenderSceneStats& stats) const {
    if (desc.greyboxWorld == nullptr) {
        return;
    }

    bool hasCookedGeometry = false;
    if (const auto* map = desc.greyboxWorld->prototype) {
        const bool coreReady = appendMesh(frame, desc, map->core, {}, {1,1,1}, 0, {1,1,1,1}, stats,
            0, 0, novacore::render::RenderMeshLayer::World, false);
        if (coreReady) {
            if (desc.greyboxWorld->night && findMesh(desc, map->nightFixtures).isValid())
                (void)appendMesh(frame, desc, map->nightFixtures, {}, {1,1,1}, 0, {1,1,1,1}, stats,
                    0, 0, novacore::render::RenderMeshLayer::World, false);
            const auto eye = playerEyePosition(desc);
            for (const auto& base : desc.greyboxWorld->propPositions) {
                const auto asset = (base - eye).lengthSquared() < 16.F * 16.F ? map->propNear : map->propFar;
                (void)appendMesh(frame, desc, asset, base, {1,1,1}, 0, {1,1,1,1}, stats,
                    0, 0, novacore::render::RenderMeshLayer::World, false);
            }
            for (const auto& model : desc.greyboxWorld->models) {
                const bool close = (model.position - eye).lengthSquared() < 22.F * 22.F;
                const auto asset = close ? model.nearAsset : model.farAsset;
                if (!appendMesh(frame, desc, asset, model.position, {1,1,1}, model.yawDegrees, {1,1,1,1}, stats,
                    0, 0, novacore::render::RenderMeshLayer::World, false)) {
                    continue;
                }
#if defined(NOVACORE_RENDER_HAS_GEOMETRY_LODS)
                frame.worldMeshes.back().geometryLodHeightMeters = model.geometryLodHeightMeters;
#endif
            }
            if (findMesh(desc, map->atmosphere).isValid()) {
                const auto pose = prototypeAtmosphere(map->slug, desc.atmosphereSeconds);
                if (appendMesh(frame, desc, map->atmosphere, pose.position, {1,1,1}, pose.yaw, {1,1,1,1}, stats,
                        pose.pitch, pose.roll, novacore::render::RenderMeshLayer::World, false)) {
                    frame.worldMeshes.back().castsShadow = false;
                }
            }
            if (map->slug == "nysa") {
                const float time = desc.atmosphereSeconds;
                const auto corvette = prototypeAtmosphere(map->slug, time);
                for (unsigned i = 0; i < 2; ++i) {
                    const auto escort = nysaEscort(time, i);
                    if (!appendMesh(frame, desc, kNysaInterceptorAsset, escort.position, {1,1,1}, escort.yaw,
                            {1,1,1,1}, stats, escort.pitch, escort.roll, novacore::render::RenderMeshLayer::World, false))
                        continue;
                    frame.worldMeshes.back().castsShadow = false;
                    const float heading = escort.yaw * .01745329252F;
                    const auto wash = escort.position - novacore::math::Vec3{std::sin(heading)*2.25F,0,std::cos(heading)*2.25F};
                    frame.lightImpulses.push_back({wash, {.42F,.23F}, {.31F,.72F,1.F,.75F},
                                                   novacore::render::RenderMeshLayer::World});
                    const float beat = std::fmod(time + 1.78F * i, 4.36F);
                    if (beat < .96F) {
                        const float pulse = std::fmod(beat, .32F) / .32F;
                        const auto start = i == 0 ? escort.position : corvette.position;
                        const auto delta = i == 0 ? corvette.position - start : escort.position - start;
                        const auto tip = start + delta * pulse;
                        const auto tail = start + delta * std::max(0.F, pulse - .14F);
                        const std::array<float,4> plasma = i == 0 ? std::array<float,4>{.29F,.84F,1,.87F}
                                                                  : std::array<float,4>{1,.59F,.26F,.9F};
                        frame.worldLines.push_back({tail, tip, plasma});
                        ++stats.worldLineCount;
                        frame.lightImpulses.push_back({tip, {.22F,.22F}, plasma, novacore::render::RenderMeshLayer::World});
                    }
                }
                // Flare within the exposed engine sectors; wet terrain confines the fire to the housing.
                constexpr novacore::math::Vec3 throat{43.05F,1.39F,27.57F};
                if ((eye - throat).lengthSquared() < 64.F * 64.F) {
                    for (int i = 0; i < 4; ++i) {
                        const float p = std::fmod(time * (.83F + .18F * i) + .23F*i, 1.F);
                        const auto pos = throat + novacore::math::Vec3{.24F * std::sin(i * 1.8F + 5.F * p),
                            p * (.52F + .13F*i), -.15F * p};
                        frame.lightImpulses.push_back({pos, {.14F*(1.F-.6F*p),.20F*(1.F-.45F*p)},
                            {1.F,.26F + .24F*(1.F-p),.045F,.83F*(1.F-p)}, novacore::render::RenderMeshLayer::World});
                    }
                }
            }
            const float radius = std::max(desc.greyboxWorld->boundsHalfExtents.x, desc.greyboxWorld->boundsHalfExtents.z) + 3.F;
            const auto bounds = desc.greyboxWorld->boundsHalfExtents;
            const bool inside = map->slug == "nysa" ? std::abs(eye.x) < bounds.x + 3.F && std::abs(eye.z) < bounds.z + 3.F
                                                    : eye.x * eye.x + eye.z * eye.z < radius * radius;
            if (inside)
                (void)appendMesh(frame, desc, map->detail, {}, {1,1,1}, 0, {1,1,1,1}, stats,
                    0, 0, novacore::render::RenderMeshLayer::World, false);
            if (desc.greyboxWorld->studioObjects.objects.empty()) return;
            hasCookedGeometry = true;
        }
    }
    for (const auto& primitive : desc.greyboxWorld->primitives) {
        if (hasCookedGeometry && !primitive.studioAddition) continue;
        if (!desc.greyboxWorld->authored && desc.greyboxWorld->id == kOuterFacilityWorldId && primitive.id.starts_with("grove_trunk_") &&
            findMesh(desc, "map_facility_grove_01").isValid()) {
            continue; // Matching visible trunks are bundled into the grove resource.
        }
        if (primitive.rendersAsMesh) continue;
        if (primitive.kind == GreyboxPrimitiveKind::Target && hasTargetRange(desc)) {
            continue;
        }
        auto color = primitive.color;
        if (primitive.kind == GreyboxPrimitiveKind::Target && targetEliminated(desc)) {
            color = {0.10F, 0.10F, 0.10F, 1.0F};
        }
        appendBox(frame, primitive.center, primitive.halfExtents, color, stats);
    }
    appendAuthoredSceneDraws(frame, desc, stats);
}

void DevRangeRenderSceneBuilder::appendSkyboxMesh(
    novacore::render::RenderFrameInfo& frame,
    const DevRangeRenderSceneDesc& desc,
    DevRangeRenderSceneStats& stats) const {
    const auto eye = playerEyePosition(desc);
    if (const auto* map = desc.greyboxWorld->prototype) {
        const float radius = frame.camera3D.farPlane * 0.97F;
        const auto asset = desc.greyboxWorld->night ? map->nightSky : map->sky;
        const auto skyYaw = prototypeAtmosphere(map->slug, desc.atmosphereSeconds).skyYaw;
        if (findMesh(desc, asset).isValid() &&
            appendMesh(frame, desc, asset, eye, {radius,radius,radius}, skyYaw, {1,1,1,1}, stats,
                0, 0, novacore::render::RenderMeshLayer::World, false)) {
            frame.worldMeshes.back().castsShadow = false;
            frame.worldMeshes.back().receivesShadow = false;
#if defined(NOVACORE_RENDER_HAS_LOCAL_LIGHTS)
            frame.worldMeshes.back().skyPanorama = true;
#endif
        }
        return;
    }
    if (frame.sky.enabled) return;
    constexpr float kSkyboxScale = 0.16F;
    if (appendMesh(
        frame,
        desc,
        "env_project_skybox1",
        eye + novacore::math::Vec3{0.0F, -8.0F, 0.0F},
        {kSkyboxScale, kSkyboxScale, kSkyboxScale},
        0.0F,
        {0.82F, 0.90F, 1.0F, 1.0F},
        stats)) {
        frame.worldMeshes.back().castsShadow = false;
        frame.worldMeshes.back().receivesShadow = false;
        ++stats.skyFallbackMeshCount;
    }
}

void DevRangeRenderSceneBuilder::appendStaticShowcaseMeshes(
    novacore::render::RenderFrameInfo& frame,
    const DevRangeRenderSceneDesc& desc,
    DevRangeRenderSceneStats& stats) const {
    if (desc.greyboxWorld && desc.greyboxWorld->prototype) return;
    if (desc.greyboxWorld && desc.greyboxWorld->id == kOuterFacilityWorldId) {
        // Four undergrowth clusters, their matching groves, and the batched cargo yard.
        // Collision comes from the greybox. The broken ring is beyond its north boundary.
        constexpr std::array positions{
            novacore::math::Vec3{-8.0F, 0.0F, -20.0F},
            novacore::math::Vec3{8.0F, 0.0F, -20.0F},
            novacore::math::Vec3{-28.0F, 0.0F, 6.0F},
            novacore::math::Vec3{28.0F, 0.0F, 6.0F},
        };
        for (const auto& position : positions) {
            if (appendMesh(frame, desc, "prop_range_foliage_01", position,
                    {1,1,1}, 0.0F, {0.25F,0.52F,0.28F,1}, stats,
                    0.0F, 0.0F, novacore::render::RenderMeshLayer::World, false)) {
                frame.worldMeshes.back().castsShadow = false;
                frame.worldMeshes.back().receivesShadow = false;
            } else {
                appendBox(frame, position + novacore::math::Vec3{0,0.34F,0},
                    {1.25F,0.34F,0.35F}, {0.25F,0.52F,0.28F,1}, stats);
                frame.worldBoxes.back().castsShadow = false;
                frame.worldBoxes.back().receivesShadow = false;
            }
        }
        for (const auto& position : kFacilityGroveCenters) {
            if (appendMesh(frame, desc, "map_facility_grove_01", position, {1,1,1},
                    0.0F, {1,1,1,1}, stats, 0.0F, 0.0F,
                    novacore::render::RenderMeshLayer::World, false)) {
                frame.worldMeshes.back().castsShadow = false;
                frame.worldMeshes.back().receivesShadow = false;
            }
        }
        if (appendMesh(frame, desc, "map_facility_trim_01", {0,0,0}, {1,1,1},
                0.0F, {1,1,1,1}, stats, 0.0F, 0.0F,
                novacore::render::RenderMeshLayer::World, false)) {
            frame.worldMeshes.back().castsShadow = false;
            frame.worldMeshes.back().receivesShadow = true;
        }
        return;
    }
    // One opaque cluster at the right edge, clear of the central firing lanes and
    // side traversal panels. The asset is a single primitive, with no per-leaf draws.
    if (appendMesh(frame, desc, "prop_range_foliage_01", {12.0F, 0.0F, -9.0F},
            {1.0F, 1.0F, 1.0F}, 0.0F, {0.25F, 0.52F, 0.28F, 1.0F}, stats,
            0.0F, 0.0F, novacore::render::RenderMeshLayer::World, false)) {
        frame.worldMeshes.back().castsShadow = false;
        frame.worldMeshes.back().receivesShadow = false;
    } else {
        // Preserve a visible landmark if GPU mesh registration fails.
        appendBox(frame, {12.0F, 0.34F, -9.0F}, {1.25F, 0.34F, 0.35F},
            {0.25F, 0.52F, 0.28F, 1.0F}, stats);
        frame.worldBoxes.back().castsShadow = false;
        frame.worldBoxes.back().receivesShadow = false;
    }
    appendAssetStageGuides(frame, stats);
    appendWeaponPickupPads(frame, stats);
    for (const auto& placement : staticShowcaseMeshes()) {
        const bool drawn = appendMesh(
            frame,
            desc,
            placement.assetId,
            placement.position,
            placement.scale,
            placement.yawDegrees,
            placement.color,
            stats,
            placement.pitchDegrees,
            placement.rollDegrees);
#if defined(NOVACORE_RENDER_HAS_GEOMETRY_LODS)
        if (drawn) frame.worldMeshes.back().geometryLodHeightMeters = placement.geometryHeight * placement.scale.y;
#else
        (void)drawn;
#endif
    }
}

void DevRangeRenderSceneBuilder::appendTargetLaneMeshes(
    novacore::render::RenderFrameInfo& frame,
    const DevRangeRenderSceneDesc& desc,
    DevRangeRenderSceneStats& stats) const {
    if (desc.targetRange == nullptr) {
        return;
    }

    for (std::size_t index = 0; index < desc.targetRange->lanes.size(); ++index) {
        const auto& lane = desc.targetRange->lanes[index];
        const bool active = index == desc.targetRange->activeLaneIndex;
        const bool eliminated = lane.target.eliminated;
        const auto color = eliminated
            ? kEliminatedTargetTint
            : active
                ? kActiveTargetTint
                : kDummyTargetTint;

        // Facility uses anatomically sized hit zones; do not draw the legacy
        // oversized range proxy as if it were the mannequin's collision shape.
        if (!lane.target.humanoidHitZones) {
            appendBox(
                frame,
                lane.target.position,
                {lane.target.radiusMeters, 0.95F, lane.target.radiusMeters},
                {color[0] * 0.55F, color[1] * 0.55F, color[2] * 0.55F, 0.75F},
                stats);
        }
        appendLanePressureVisuals(frame, desc, lane, stats);

        const auto actorAsset = eliminated ? std::string_view("prop_target_dummy_01") : std::string_view("chr_project_male1");
        if (appendMesh(
                frame,
                desc,
                actorAsset,
                {lane.target.position.x, 0.0F, lane.target.position.z},
                eliminated ? novacore::math::Vec3{0.82F, 0.82F, 0.82F} : novacore::math::Vec3{0.92F, 0.92F, 0.92F},
                180.0F,
                color,
                stats)) {
            ++stats.targetMeshCount;
        } else if (!eliminated && appendMesh(
                frame,
                desc,
                "chr_dev_soldier_a",
                {lane.target.position.x, 0.0F, lane.target.position.z},
                {0.92F, 0.92F, 0.92F},
                180.0F,
                color,
                stats)) {
            ++stats.targetMeshCount;
        }

        (void)appendMesh(
            frame,
            desc,
            "map_target_stand_01",
            {lane.target.position.x, 0.0F, lane.target.position.z - 0.18F},
            {0.72F, 0.72F, 0.72F},
            180.0F,
            {0.24F, 0.28F, 0.28F, 1.0F},
            stats);
    }
}

void DevRangeRenderSceneBuilder::appendLocalPlayerBodyMesh(
    novacore::render::RenderFrameInfo& frame,
    const DevRangeRenderSceneDesc& desc,
    DevRangeRenderSceneStats& stats) const {
    const bool fpsBody = desc.projectFPSPreview && desc.player.hasCameraRig;
    if (!desc.player.hasMovementState || (desc.player.hasCameraRig && !fpsBody)) {
        return;
    }

    const auto view = renderView(desc);
    auto bodyRoot = projectFPSPlayerAttachment(desc.player);
    if (!fpsBody) {
        bodyRoot.yawDegrees = view.yawDegrees;
        bodyRoot.rollDegrees = desc.player.cameraRollDegrees * 0.18F +
            (desc.player.hasAnimationFrame ? desc.player.animation.thirdPersonBodyRollDegrees : 0.0F);
    }
    const auto bodyResource = findMesh(desc, fpsBody ? kProjectFPSBodyResourceId : kLocalPlayerBodyResourceId);
    if (!bodyResource.isValid()) {
        ++stats.skippedMeshInstanceCount;
        return;
    }
    // This cooked character has a metre-scale, feet-at-zero pivot. Keep its
    // local animated resource separate from static targets/showcases.
    const bool appended = appendMesh(
        frame, desc, fpsBody ? kProjectFPSBodyAssetId : kLocalPlayerBodyAssetId, bodyRoot.position + desc.cameraTravelOffset,
        bodyRoot.scale, bodyRoot.yawDegrees, {1.0F, 1.0F, 1.0F, 1.0F}, stats,
        bodyRoot.pitchDegrees, bodyRoot.rollDegrees,
        novacore::render::RenderMeshLayer::World, true, bodyResource);
    if (fpsBody && appended) {
        frame.worldMeshes.back().castsShadow = false;
        frame.worldMeshes.back().receivesShadow = false;
#if defined(NOVACORE_RENDER_HAS_LOCAL_IRRADIANCE)
        frame.worldMeshes.back().receivesLocalIrradiance = false;
#endif
    }
    stats.projectFPSBodyActive = fpsBody && appended;
    stats.localWorldModelActive = !fpsBody && appended;
}

void DevRangeRenderSceneBuilder::appendFirstPersonMeshes(
    novacore::render::RenderFrameInfo& frame,
    const DevRangeRenderSceneDesc& desc,
    DevRangeRenderSceneStats& stats) const {
    const auto firstLocalMesh = frame.worldMeshes.size();
    const auto firstLocalBox = frame.worldBoxes.size();
    // A cached fixed-tick pose owns both the selected asset and its transforms.
    // Tools/tests can evaluate immediately when no game snapshot is supplied.
    const auto fallback = desc.firstPersonPresentation == nullptr
        ? std::optional{evaluateFirstPersonPresentation(desc)} : std::nullopt;
    const auto& presentation = desc.firstPersonPresentation != nullptr
        ? *desc.firstPersonPresentation : *fallback;
    const auto& presentedRig = presentation.rig;
    const auto& rig = presentedRig;
    stats.firstPersonCookedSocketCount += presentation.cookedSocketCount;
    stats.firstPersonSocketAlignedMeshCount += presentation.alignedMeshCount;
    stats.firstPersonGripSocketBoundCount += presentation.gripBoundCount;
    stats.firstPersonArmsSocketBoundCount += presentation.armsBoundCount;
    stats.skippedMeshInstanceCount += presentation.skippedWeaponMeshCount;
    for (const auto& socket : presentedRig.sockets) {
        if (socket.valid) {
            ++stats.firstPersonSocketCount;
        }
    }
    using novacore::render::RenderMeshLayer;
    const auto weaponLayer = desc.projectFPSPreview && desc.useHandConstraints
        ? RenderMeshLayer::World : RenderMeshLayer::ViewModel;
    // The asset handle still draws the complete prop for remote players and for legacy cooks.
    const auto receiver = presentation.weaponAssetId == kVesperAssetId
        ? findMesh(desc, kVesperReceiverResourceId) : novacore::render::MeshResourceHandle{};
    const bool weaponMeshAppended = appendMesh(
        frame, desc, presentation.weaponAssetId,
        presentedRig.weapon.position + desc.cameraTravelOffset, presentedRig.weapon.scale,
        presentedRig.weapon.yawDegrees,
        withAlpha(presentation.weaponColor, presentedRig.weapon.alpha), stats,
        presentedRig.weapon.pitchDegrees, presentedRig.weapon.rollDegrees,
        weaponLayer, desc.projectRifleReady, receiver);
    appendWeaponFeedbackPrimitives(frame, desc, presentation,
        weaponMeshAppended ? weaponLayer : RenderMeshLayer::World, stats);
    if (weaponMeshAppended) {
        ++stats.firstPersonMeshCount;
    }
    if (receiver.isValid()) {
        const auto cell = findMesh(desc, kVesperCellResourceId);
        if (!cell.isValid() || !presentation.fieldCellWorld) {
            throw std::runtime_error("Detachable Vesper is missing its cell resource or evaluated pose");
        }
        const auto attachment = rigidChestAttachment(*presentation.fieldCellWorld);
        if (appendMesh(frame, desc, presentation.weaponAssetId, attachment.position + desc.cameraTravelOffset,
                rig.weapon.scale, attachment.yawDegrees, withAlpha(presentation.weaponColor, rig.weapon.alpha),
                stats, attachment.pitchDegrees, attachment.rollDegrees, weaponLayer, false, cell)) {
            ++stats.firstPersonMeshCount;
        }
    }
    if (presentation.weaponAssetId == kProjectReadyWeaponAssetId && weaponMeshAppended) {
        const auto trigger = findMesh(desc, kProjectReadyTriggerResourceId);
        if (trigger.isValid()) {
            const auto part = presentedRig.trigger.value_or(presentedRig.weapon);
            if (appendMesh(frame, desc, presentation.weaponAssetId,
                    part.position + desc.cameraTravelOffset, part.scale, part.yawDegrees,
                    withAlpha(presentation.weaponColor, part.alpha), stats,
                    part.pitchDegrees, part.rollDegrees, weaponLayer, false, trigger)) {
                ++stats.firstPersonMeshCount;
            }
        }
        const auto magazine = findMesh(desc, kProjectReadyMagazineResourceId);
        const auto mount = presentedRig.magazineMount();
        if (magazine.isValid() && appendMesh(
                frame, desc, presentation.weaponAssetId,
                mount.position + desc.cameraTravelOffset, mount.scale, mount.yawDegrees,
                withAlpha(presentation.weaponColor, presentedRig.weapon.alpha), stats,
                mount.pitchDegrees, mount.rollDegrees,
                novacore::render::RenderMeshLayer::World, false, magazine)) {
            ++stats.firstPersonMeshCount;
        }
    }

    bool armsMeshAppended = appendMesh(
        frame,
        desc,
        presentation.armsAssetId,
        presentedRig.arms.position + desc.cameraTravelOffset,
        presentedRig.arms.scale,
        presentedRig.arms.yawDegrees,
        withAlpha(presentation.armsColor, presentedRig.arms.alpha),
        stats,
        presentedRig.arms.pitchDegrees,
        presentedRig.arms.rollDegrees,
        desc.projectFPSPreview ? novacore::render::RenderMeshLayer::World : novacore::render::RenderMeshLayer::ViewModel,
        desc.projectFPSPreview,
        desc.projectFPSPreview ? findMesh(desc, kProjectFPSArmsResourceId) : novacore::render::MeshResourceHandle{});
    if (!armsMeshAppended && !desc.projectFPSPreview) {
        armsMeshAppended = appendMesh(
            frame,
            desc,
            "chr_a1_fp_arms_01",
            rig.arms.position + desc.cameraTravelOffset,
            rig.arms.scale * 0.74F,
            rig.arms.yawDegrees,
            kArmsTint,
            stats,
            rig.arms.pitchDegrees,
            rig.arms.rollDegrees,
            novacore::render::RenderMeshLayer::ViewModel,
            false);
    }
    if (armsMeshAppended) {
        ++stats.firstPersonMeshCount;
    }
    stats.projectFPSArmsActive = desc.projectFPSPreview && armsMeshAppended;
    if (stats.projectFPSArmsActive && desc.player.hasAnimationFrame) {
        // Respawning nearby can keep the camera and all mesh handles within
        // their ordinary reprojection limits despite a new skeletal pose.
        const auto generation = desc.player.animation.poseGeneration;
        if (lastFpsGeneration_ && *lastFpsGeneration_ != generation) frame.resetTemporalHistory = true;
        lastFpsGeneration_ = generation;
    }
    if (!desc.projectFPSPreview && (!armsMeshAppended || desc.showFirstPersonRigDiagnostics)) {
        appendFirstPersonRigPrimitives(frame, presentedRig, stats);
    }
    // Camera-attached Project arms/weapon also use World depth. Their layer
    // must never silently turn a partial FPS pose into a world shadow caster.
    for (auto i = firstLocalMesh; i < frame.worldMeshes.size(); ++i) {
        frame.worldMeshes[i].castsShadow = false;
        frame.worldMeshes[i].receivesShadow = false;
#if defined(NOVACORE_RENDER_HAS_LOCAL_IRRADIANCE)
        frame.worldMeshes[i].receivesLocalIrradiance = false;
#endif
    }
    for (auto i = firstLocalBox; i < frame.worldBoxes.size(); ++i) {
        frame.worldBoxes[i].castsShadow = false;
        frame.worldBoxes[i].receivesShadow = false;
#if defined(NOVACORE_RENDER_HAS_LOCAL_IRRADIANCE)
        frame.worldBoxes[i].receivesLocalIrradiance = false;
#endif
    }
}

void DevRangeRenderSceneBuilder::appendMovementTechVisuals(
    novacore::render::RenderFrameInfo& frame,
    const DevRangeRenderSceneDesc& desc,
    DevRangeRenderSceneStats& stats) const {
    const auto& tech = desc.player.movementTech;
    const auto vectors = player::viewVectors(renderView(desc));
    const auto bootBase = desc.player.position + novacore::math::Vec3{0.0F, 0.16F, 0.0F};

    if (tech.gravityInvertersActive || tech.gravityInverterGlowSeconds > 0.0F) {
        const auto right = vectors.horizontalRight;
        const auto glowColor = tech.wallRunArmTriggerPressed
            ? std::array<float, 4>{0.96F, 0.58F, 0.18F, 1.0F}
            : std::array<float, 4>{0.08F, 0.86F, 1.0F, 1.0F};
        appendBox(frame, bootBase + (right * 0.18F), {0.09F, 0.035F, 0.14F}, glowColor, stats);
        appendBox(frame, bootBase - (right * 0.18F), {0.09F, 0.035F, 0.14F}, glowColor, stats);

    }

    if (tech.mantleClimbTriggered || tech.mantleClimbSeconds > 0.0F) {
        const auto target = tech.mantleTargetPosition.lengthSquared() > 0.0001F
            ? tech.mantleTargetPosition
            : desc.player.position;
        appendBox(
            frame,
            target + novacore::math::Vec3{0.0F, 0.08F, 0.0F},
            {0.34F, 0.035F, 0.34F},
            {0.98F, 0.86F, 0.24F, 1.0F},
            stats);
    }
}

void DevRangeRenderSceneBuilder::appendWorldDebugLines(
    novacore::render::RenderFrameInfo& frame,
    const DevRangeRenderSceneDesc& desc,
    DevRangeRenderSceneStats& stats) const {
    const auto vectors = player::viewVectors(renderView(desc));
    const auto eye = playerEyePosition(desc);
    frame.worldLines.push_back(novacore::render::RenderLine3D{
        eye,
        eye + (vectors.forward * 24.0F),
        {0.40F, 0.92F, 1.0F, 1.0F},
    });
    ++stats.worldLineCount;

    if (desc.collision != nullptr && desc.collision->grounded) {
        const auto normalBase = desc.player.position + novacore::math::Vec3{0.0F, 0.08F, 0.0F};
        frame.worldLines.push_back(novacore::render::RenderLine3D{
            normalBase,
            normalBase + (desc.collision->groundNormal * 1.2F),
            desc.collision->onRamp
                ? std::array<float, 4>{0.30F, 1.0F, 0.55F, 1.0F}
                : desc.collision->stepped
                    ? std::array<float, 4>{0.95F, 0.80F, 0.24F, 1.0F}
                    : std::array<float, 4>{0.72F, 0.95F, 1.0F, 1.0F},
        });
        ++stats.worldLineCount;
    }

    if (desc.collision != nullptr && desc.collision->nearWallRunSurface) {
        const auto wallBase = desc.player.position + novacore::math::Vec3{0.0F, 1.18F, 0.0F};
        frame.worldLines.push_back(novacore::render::RenderLine3D{
            wallBase,
            wallBase + (desc.collision->wallNormal * 1.05F),
            {0.15F, 0.90F, 1.0F, 1.0F},
        });
        ++stats.worldLineCount;
        frame.worldLines.push_back(novacore::render::RenderLine3D{
            wallBase,
            wallBase + (desc.collision->wallTangent * 1.85F),
            {1.0F, 0.58F, 0.18F, 1.0F},
        });
        ++stats.worldLineCount;
    }

    if (desc.collision != nullptr && desc.collision->swept) {
        const auto sweepBase = desc.collision->sweepStartPosition + novacore::math::Vec3{0.0F, 0.18F, 0.0F};
        frame.worldLines.push_back(novacore::render::RenderLine3D{
            sweepBase,
            sweepBase + desc.collision->requestedDisplacement,
            {0.38F, 0.42F, 0.46F, 0.65F},
        });
        ++stats.worldLineCount;
        frame.worldLines.push_back(novacore::render::RenderLine3D{
            sweepBase,
            sweepBase + desc.collision->appliedDisplacement,
            desc.collision->sweepHit
                ? std::array<float, 4>{1.0F, 0.28F, 0.16F, 1.0F}
                : std::array<float, 4>{0.35F, 1.0F, 0.62F, 1.0F},
        });
        ++stats.worldLineCount;

        if (desc.collision->sweepHit) {
            const auto hitBase = sweepBase + desc.collision->appliedDisplacement;
            frame.worldLines.push_back(novacore::render::RenderLine3D{
                hitBase,
                hitBase + (desc.collision->sweepNormal * 1.25F),
                {1.0F, 0.70F, 0.16F, 1.0F},
            });
            ++stats.worldLineCount;
        }
    }

    if (desc.collision != nullptr && !desc.collision->contacts.empty()) {
        std::size_t emittedContacts = 0;
        for (const auto& contact : desc.collision->contacts) {
            if (contact.normal.lengthSquared() <= 0.0001F) {
                continue;
            }
            const auto point = contact.point.lengthSquared() > 0.0001F
                ? contact.point
                : desc.player.position + novacore::math::Vec3{0.0F, 0.16F, 0.0F};
            frame.worldLines.push_back(novacore::render::RenderLine3D{
                point + novacore::math::Vec3{0.0F, 0.06F, 0.0F},
                point + novacore::math::Vec3{0.0F, 0.06F, 0.0F} + (contact.normal * (contact.role == GreyboxContactRole::Sweep ? 1.15F : 0.72F)),
                contactColor(contact.role),
            });
            ++stats.worldLineCount;
            ++emittedContacts;
            if (emittedContacts >= 8U) {
                break;
            }
        }
    }

    if (desc.collision != nullptr && desc.collision->mantleCandidate) {
        const auto start = eye - novacore::math::Vec3{0.0F, 0.25F, 0.0F};
        frame.worldLines.push_back(novacore::render::RenderLine3D{
            start,
            desc.collision->mantleObstaclePoint,
            {0.95F, 0.78F, 0.18F, 1.0F},
        });
        ++stats.worldLineCount;
        frame.worldLines.push_back(novacore::render::RenderLine3D{
            desc.collision->mantleObstaclePoint,
            desc.collision->mantleTargetPosition + novacore::math::Vec3{0.0F, 0.08F, 0.0F},
            {0.98F, 0.92F, 0.38F, 1.0F},
        });
        ++stats.worldLineCount;
    }
}

} // namespace nemisis::dev
