#include "nemisis/player/PlayerSpawn.hpp"

#include "nemisis/movement/MovementSystem.hpp"

#include "novacore/ecs/Components.hpp"

#include <string>
#include <utility>

namespace nemisis::player {

novacore::ecs::EntityId spawnLocalPlayer(
    novacore::ecs::World& world,
    const LocalPlayerSpawnDesc& desc,
    const weapons::WeaponDefinition* activeWeapon) {
    const std::string activeWeaponId = activeWeapon != nullptr ? activeWeapon->id : desc.activeWeaponId;

    novacore::ecs::TransformComponent transform{};
    transform.position = desc.position;

    movement::PlayerMovementState movementState{};
    movementState.position = desc.position;

    weapons::WeaponRuntimeState weaponState{};
    weaponState.weaponId = activeWeaponId;
    if (activeWeapon != nullptr) {
        weaponState.weaponId = activeWeapon->id;
        weaponState.ammoInMagazine = activeWeapon->magazineSize;
    }
    return world.createWith(
        novacore::ecs::NameComponent{"local_player"}, transform,
        PlayerIdentityComponent{desc.playerId, desc.teamIndex, desc.displayName},
        LocalPlayerComponent{true}, PlayerLoadoutComponent{activeWeaponId, {}},
        PlayerHealthComponent{}, PlayerViewComponent{}, PlayerNetworkComponent{},
        std::move(movementState), std::move(weaponState));
}

bool mirrorLocalPlayer(
    novacore::ecs::World& world, novacore::ecs::EntityRef target,
    const movement::PlayerMovementState& movement, const PlayerViewComponent& view,
    const weapons::WeaponRuntimeState& weapon, const PlayerHealthComponent& health) {
    using namespace novacore::ecs;
    return world.with<Write<movement::PlayerMovementState>, Write<PlayerViewComponent>,
                      Write<weapons::WeaponRuntimeState>, Write<PlayerHealthComponent>,
                      Write<TransformComponent>>(target,
        [&](EntityRef, auto& motion, auto& look, auto& equipment, auto& vitality, auto& transform) {
            // Validate the entire destination first. The string copy in the
            // equipment state is the only potentially allocating assignment.
            equipment = weapon;
            motion = movement;
            look = view;
            vitality = health;
            transform.position = movement.position;
        });
}

} // namespace nemisis::player
