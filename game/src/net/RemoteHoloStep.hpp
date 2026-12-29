#pragma once

#include "nemisis/movement/HoloStepCue.hpp"
#include "novacore/net/BitStream.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace nemisis::net::remote_step {
using Vec = novacore::math::Vec3;
inline constexpr std::uint8_t present = 64, flying = 128;

// 1,060 bytes in the longest 12-player snapshot leave 12 bytes per
// observer pose. The two unused pose bits select the optional record.
inline std::uint8_t flags(const movement::MovementTechState& cue, Vec feet) {
    if (!(cue.energyPlatformSeconds > 0.F && cue.energyPlatformSeconds <= movement::kEnergyPlatformCueSeconds))
        return 0;
    const auto offset = cue.energyPlatformCenter - feet;
    if (!(offset.lengthSquared() < 31.F * 31.F) ||
        !std::isfinite(cue.energyPlatformPreviousCenter.lengthSquared()) ||
        !std::isfinite(cue.energyPlatformNormal.lengthSquared())) return 0;
    return cue.energyPlatformInFlight ? present | flying : present;
}

inline void write(novacore::net::PacketWriter& out, const movement::MovementTechState& cue, Vec feet) {
    const auto relative = (movement::stepDisplayPoint(cue.energyPlatformCenter) -
        movement::stepDisplayPoint(feet)) * movement::kStepCellsPerMetre;
    for (float v : {relative.x, relative.y, relative.z}) out.writeU16(static_cast<std::uint16_t>(32768.F + v));
    const auto byte = [&](float v) {
        out.writeU8(static_cast<std::uint8_t>(128 + std::lround(std::clamp(v, -128.F, 127.F))));
    };
    // Keep the incoming segment even after impact. A lost flight packet
    // can be sampled backwards from the first observed contact.
    const auto delta = cue.energyPlatformCenter - cue.energyPlatformPreviousCenter;
    byte(delta.x * 240.F);
    byte(delta.y * 120.F);
    byte(delta.z * 240.F);
    const auto n = cue.energyPlatformNormal;
    byte(112.F * n.x / std::max(.68F, n.y));
    byte(112.F * n.z / std::max(.68F, n.y));
    out.writeU8(static_cast<std::uint8_t>(std::lround(
        (movement::kEnergyPlatformCueSeconds - cue.energyPlatformSeconds) * 60.F)));
}

inline bool read(novacore::net::PacketReader& in, movement::MovementTechState& cue, Vec feet, bool flight) {
    std::uint16_t x, y, z;
    std::uint8_t dx, dy, dz, sx, sz, age;
    if (!in.readU16(x) || !in.readU16(y) || !in.readU16(z) ||
        !in.readU8(dx) || !in.readU8(dy) || !in.readU8(dz) ||
        !in.readU8(sx) || !in.readU8(sz) || !in.readU8(age) || age > (flight ? 11 : 19)) return false;
    const Vec slope{(sx - 128) / 112.F, 1.F, (sz - 128) / 112.F};
    if (slope.lengthSquared() > 2.2F) return false;
    cue.energyPlatformNormal = slope * (1.F / std::sqrt(slope.lengthSquared()));
    cue.energyPlatformCenter = movement::stepDisplayPoint(feet) +
        Vec{x - 32768.F, y - 32768.F, z - 32768.F} * (1.F / movement::kStepCellsPerMetre);
    cue.energyPlatformPreviousCenter = cue.energyPlatformCenter -
        Vec{(dx - 128) / 240.F, (dy - 128) / 120.F, (dz - 128) / 240.F};
    cue.energyPlatformSeconds = movement::kEnergyPlatformCueSeconds - age / 60.F;
    cue.energyPlatformInFlight = flight;
    return true;
}

} // namespace nemisis::net::remote_step
