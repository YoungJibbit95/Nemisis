#pragma once

#include "novacore/math/Types.hpp"

#include <vector>

namespace nemisis::dev {
struct PrototypeMap;
}

namespace nemisis::net {

struct LoreDuelSpawn {
    novacore::math::Vec3 position{};
    float yawDegrees = 0;
};

struct LoreMatchLayout {
    // Network slot = team + 2 * index within team; positions refer to capsule feet.
    std::vector<LoreDuelSpawn> spawns;
    unsigned duelTeamSize = 0;
    unsigned tdmTeamSize = 0;
};

[[nodiscard]] LoreMatchLayout loadLoreMatchLayout(const dev::PrototypeMap& map);

} // namespace nemisis::net
