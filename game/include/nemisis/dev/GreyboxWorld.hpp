#pragma once

#include "novacore/math/Types.hpp"
#include "novacore/physics/CharacterController.hpp"
#include "nemisis/world/AuthoredMeshes.hpp"

#include <array>
#include <filesystem>
#include <istream>
#include <string>
#include <vector>
#include <string_view>

namespace nemisis::dev {

enum class GreyboxPrimitiveKind {
    Floor,
    Wall,
    Ramp,
    Cover,
    Ledge,
    WallRunPanel,
    Spawn,
    RangeMarker,
    Target
};

enum class GreyboxRampDirection {
    None,
    PositiveZ,
    NegativeZ,
    PositiveX,
    NegativeX
};

struct GreyboxPrimitive final {
    std::string id;
    GreyboxPrimitiveKind kind = GreyboxPrimitiveKind::Floor;
    novacore::math::Vec3 center{};
    novacore::math::Vec3 halfExtents{1.0F, 1.0F, 1.0F};
    std::array<float, 4> color{0.30F, 0.36F, 0.38F, 1.0F};
    bool blocksMovement = false;
    GreyboxRampDirection rampDirection = GreyboxRampDirection::None;
    float stepOverrideHeight = 0.0F;
    bool rendersAsMesh = false;
    bool studioAddition = false;
};

struct PrototypeMap final {
    std::string_view slug, title, core, detail, propNear, propFar, sky, nightSky, nightFixtures;
    std::string_view salvageNear, salvageFar, fieldNear, fieldFar, atmosphere;
    std::array<float,2> dayAzimuthElevation, nightAzimuthElevation;
    float ambient, haze, clouds, sun, fogDensity;
};

inline constexpr std::string_view kNysaInterceptorAsset = "map_nysa_interceptor";
inline constexpr std::string_view kNysaSampleVaultAsset = "env_nysa_sample_vault_01";
inline constexpr std::string_view kNysaLabPortalAsset = "env_nysa_lab_portal_01";
inline constexpr std::string_view kNysaSpectrometerAsset = "env_nysa_spectrometer_01";

// Stable string views are used by resource requests that outlive menu frames.
#define NEMISIS_MAP_ASSETS(slug) "map_" slug "_core", "map_" slug "_detail", "map_" slug "_prop_near", \
    "map_" slug "_prop_far", "map_" slug "_sky", "map_" slug "_sky_night", "map_" slug "_night_lights", \
    "map_" slug "_salvage_near", "map_" slug "_salvage_far", "map_" slug "_field_near", \
    "map_" slug "_field_far", "map_" slug "_atmos"

inline constexpr std::array<PrototypeMap, 7> kPrototypeMaps{{
    {"helion", "Helion Station", NEMISIS_MAP_ASSETS("helion"), {4,15}, {-38,12}, 0.35F, 0.02F, 0.F, 0.F, 0.0010F},
    {"kairon", "Kairon-9", NEMISIS_MAP_ASSETS("kairon"), {107,12}, {-15,17}, 0.37F, 0.09F, 0.02F, 0.65F, 0.0095F},
    {"orison", "Orison Prime", NEMISIS_MAP_ASSETS("orison"), {80,0}, {49,15}, 0.44F, 0.18F, 0.17F, 0.95F, 0.0085F},
    {"nysa", "Nysa-3", NEMISIS_MAP_ASSETS("nysa"), {38,17}, {38,24}, 0.39F, 0.16F, 0.16F, 0.65F, 0.0075F},
    {"khepra", "Khepra", NEMISIS_MAP_ASSETS("khepra"), {-2,10}, {4,12}, 0.33F, 0.12F, 0.015F, 1.15F, 0.0100F},
    {"boreas", "Boreas-17", NEMISIS_MAP_ASSETS("boreas"), {-85,24}, {-87,24}, 0.47F, 0.24F, 0.12F, 0.55F, 0.0175F},
    {"umbra", "Umbra Null", NEMISIS_MAP_ASSETS("umbra"), {58,3}, {58,3}, 0.30F, 0.015F, 0.F, 0.F, 0.0018F},
}};
#undef NEMISIS_MAP_ASSETS

struct PrototypeModel final {
    std::string_view nearAsset;
    std::string_view farAsset;
    novacore::math::Vec3 position{};
    float geometryLodHeightMeters = 0.0F;
    float yawDegrees = 0.0F;
};

struct PrototypeLight final {
    novacore::math::Vec3 position{};
    float radius = 0;
    novacore::math::Vec3 color{};
    float intensity = 0;
};

struct GreyboxWorld final {
    std::string id;
    novacore::math::Vec3 boundsHalfExtents{22.0F, 4.0F, 16.0F};
    novacore::math::Vec3 playerSpawn{0.0F, 0.0F, 0.0F};
    std::vector<GreyboxPrimitive> primitives;
    std::vector<novacore::math::Vec3> propPositions;
    std::vector<PrototypeLight> lights;
    std::vector<PrototypeModel> models;
    novacore::world::WorldDocument studioObjects;
    std::vector<novacore::physics::StaticCollider> studioColliders;
    bool night = false;
    const PrototypeMap* prototype = nullptr;
    std::array<float, 4> zenith{0.035F, 0.09F, 0.21F, 1.F};
    std::array<float, 4> horizon{0.45F, 0.38F, 0.32F, 1.F};
    bool authored = false;
    std::string playerSpawnId;
    nemisis::world::AuthoredMeshes authoredMeshes;
};

[[nodiscard]] GreyboxWorld loadPrototypeWorld(const PrototypeMap& map, const std::filesystem::path& layout = {});
[[nodiscard]] GreyboxWorld readPrototypeWorld(const PrototypeMap& map, std::istream& input, const std::string& path, bool requireIdentity);
[[nodiscard]] const PrototypeMap& nysaPrototype();
[[nodiscard]] GreyboxWorld createDevRangeGreyboxWorld();
[[nodiscard]] const GreyboxPrimitive* findPrimitive(const GreyboxWorld& world, const std::string& id);
[[nodiscard]] std::size_t countPrimitivesByKind(const GreyboxWorld& world, GreyboxPrimitiveKind kind);

} // namespace nemisis::dev
