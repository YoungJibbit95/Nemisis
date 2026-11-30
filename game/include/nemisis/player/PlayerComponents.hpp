#pragma once

#include "nemisis/weapons/WeaponTypes.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace nemisis::player {

using PlayerId = std::uint32_t;

struct PlayerIdentityComponent final {
    PlayerId playerId = 0;
    std::uint8_t teamIndex = 0;
    std::string displayName;
};

struct LocalPlayerComponent final {
    bool ownsInput = true;
};

struct PlayerLoadoutComponent final {
    std::string activeWeaponId;
    std::vector<weapons::WeaponRuntimeState> holsteredWeapons;
};

struct PlayerViewComponent final {
    float yawDegrees = 0.0F;
    float pitchDegrees = 0.0F;
};

struct PlayerHealthComponent final {
    float maxHealth = 150.0F;
    float health = 150.0F;
    bool eliminated = false;
};

struct PlayerNetworkComponent final {
    std::uint32_t connectionId = 0;
    std::uint64_t lastProcessedCommandTick = 0;
    std::uint64_t lastServerAcknowledgedTick = 0;
    std::uint16_t pendingCommandCount = 0;
    bool authoritativeProxy = false;
};

} // namespace nemisis::player
