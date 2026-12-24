#pragma once

#include "nemisis/player/PlayerComponents.hpp"
#include "nemisis/weapons/WeaponTypes.hpp"

#include "novacore/ecs/Entity.hpp"
#include "novacore/ecs/World.hpp"
#include "novacore/math/Types.hpp"

#include <string>

namespace nemisis::movement { struct PlayerMovementState; }

namespace nemisis::player {

struct LocalPlayerSpawnDesc final {
    PlayerId playerId = 1;
    std::uint8_t teamIndex = 0;
    std::string displayName = "Local Player";
    std::string activeWeaponId = "ar_01";
    novacore::math::Vec3 position{};
};

[[nodiscard]] novacore::ecs::EntityId spawnLocalPlayer(
    novacore::ecs::World& world,
    const LocalPlayerSpawnDesc& desc,
    const weapons::WeaponDefinition* activeWeapon);

// No component is written if the reference is stale or a required column is missing.
[[nodiscard]] bool mirrorLocalPlayer(
    novacore::ecs::World& world, novacore::ecs::EntityRef target,
    const movement::PlayerMovementState& movement, const PlayerViewComponent& view,
    const weapons::WeaponRuntimeState& weapon, const PlayerHealthComponent& health);

} // namespace nemisis::player
