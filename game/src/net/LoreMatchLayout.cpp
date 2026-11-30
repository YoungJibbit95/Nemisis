#include "nemisis/net/LoreMatchLayout.hpp"

#include "nemisis/dev/GreyboxCollision.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <fstream>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <string>

namespace nemisis::net {
namespace {

template<class T>
bool readNumber(std::istringstream& row, T& value) {
    std::string token;
    if (!(row >> token)) return false;
    const auto* end = token.data() + token.size();
    const auto parsed = std::from_chars(token.data(), end, value);
    return parsed.ec == std::errc{} && parsed.ptr == end && std::isfinite(value);
}

bool spawnCapsulesOverlap(novacore::math::Vec3 a, novacore::math::Vec3 b) {
    constexpr float diameter = 2 * dev::kPlayerCapsuleRadius;
    auto separation = b - a;
    separation.y = std::max(0.0F, std::abs(separation.y) - (dev::kPlayerStandingHeight - diameter));
    return separation.lengthSquared() < diameter * diameter;
}

} // namespace

LoreMatchLayout loadLoreMatchLayout(const dev::PrototypeMap& map) {
    if (map.slug != "helion" && map.slug != "nysa")
        throw std::runtime_error("No lore match layout for " + std::string(map.slug));
    const auto path = "assets/maps/multiplayer/" + std::string(map.slug) + ".match";
    std::ifstream file(path);
    if (!file) throw std::runtime_error("Missing lore match layout: " + path);

    LoreMatchLayout layout;
    constexpr unsigned maximumTeam = 6;
    std::array<bool, maximumTeam * 2> present{};
    layout.spawns.resize(present.size());
    std::size_t lineNumber = 0;
    std::string line;
    while (std::getline(file, line)) {
        ++lineNumber;
        std::istringstream row(line);
        row.imbue(std::locale::classic());
        std::string kind;
        if (!(row >> kind)) continue;
        const auto invalid = [&](const char* reason) {
            throw std::runtime_error(path + ":" + std::to_string(lineNumber) + ": " + reason);
        };
        if (kind == "mode") {
            std::string name;
            unsigned size = 0;
            if (!(row >> name) || !readNumber(row, size)) invalid("expected mode and team size");
            if (name == "duel" && size == 1 && !layout.duelTeamSize) layout.duelTeamSize = size;
            else if (name == "tdm" && (size == 2 || (size == maximumTeam && map.slug == "helion")) &&
                     !layout.tdmTeamSize) layout.tdmTeamSize = size;
            else invalid("invalid or duplicate duel/tdm team capacity");
        } else if (kind == "spawn") {
            unsigned team = 0, index = 0;
            LoreDuelSpawn spawn;
            if (!readNumber(row, team) || team > 1 || !readNumber(row, index) || index >= maximumTeam)
                invalid("team or spawn index outside the supported roster");
            if (!readNumber(row, spawn.position.x) || !readNumber(row, spawn.position.y) ||
                !readNumber(row, spawn.position.z) || !readNumber(row, spawn.yawDegrees))
                invalid("expected finite spawn feet and yaw");
            if (std::abs(spawn.yawDegrees) > 180.0F) invalid("yaw outside [-180, 180]");
            const auto slot = team + 2 * index;
            if (present[slot]) invalid("duplicate spawn slot");
            layout.spawns[slot] = spawn;
            present[slot] = true;
        } else invalid("unknown match directive");
        std::string extra;
        if (row >> extra) invalid("unexpected trailing field");
    }
    if (file.bad()) throw std::runtime_error("Failed to read lore match layout: " + path);
    if (!layout.duelTeamSize || !layout.tdmTeamSize)
        throw std::runtime_error(path + ": missing duel or tdm capacity");
    layout.spawns.resize(layout.tdmTeamSize * 2);
    for (std::size_t slot = 0; slot < present.size(); ++slot)
        if (present[slot] != (slot < layout.spawns.size()))
            throw std::runtime_error(path + ": spawn roster differs from declared team capacity");
    for (std::size_t i = 0; i < layout.spawns.size(); ++i) {
        for (std::size_t j = 0; j < i; ++j) {
            if (spawnCapsulesOverlap(layout.spawns[i].position, layout.spawns[j].position))
                throw std::runtime_error(path + ": spawn capsules overlap");
        }
    }
    return layout;
}

} // namespace nemisis::net
