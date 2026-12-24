#include "nemisis/net/MatchRules.hpp"

#include "nemisis/dev/OuterFacility.hpp"
#include "nemisis/movement/FacilityMotor.hpp"
#include "nemisis/net/FacilityMatch.hpp"
#include "nemisis/player/PlayerCameraRig.hpp"
#include "nemisis/player/PlayerHealth.hpp"
#include "nemisis/weapons/WeaponMetrics.hpp"
#include "nemisis/weapons/WeaponSimulation.hpp"
#include "nemisis/weapons/WeaponSystem.hpp"
#include "nemisis/world/AuthoredWorld.hpp"
#include "novacore/net/BitStream.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>
#include <string>
#include <utility>

namespace nemisis::net {
namespace {
constexpr float stepSeconds = 1.0F / 60.0F;
constexpr std::array<std::string_view, 5> mapSlugs{"outer-facility", "dev-range", "helion", "nysa", "aurelia"};
constexpr unsigned aureliaTeamSize = 2;

LoreMatchLayout aureliaLayout() {
    // Market approach and eastern passage, interleaved by team. Feet and yaw
    // are intentionally independent of the Studio map's solo arrival marker.
    return {{
        {{0.0F, 0.0F, -13.0F}, 65.0F}, {{14.0F, 0.0F, -6.0F}, -115.0F},
        {{-3.0F, 0.0F, -15.0F}, 75.0F}, {{13.0F, 0.0F, -10.0F}, -105.0F},
    }, 1, aureliaTeamSize};
}

dev::GreyboxWorld loadMatchWorld(MatchMap map) {
    if (map == MatchMap::OuterFacility) return dev::createOuterFacilityWorld();
    if (map == MatchMap::DevRange) return dev::createDevRangeGreyboxWorld();
    if (const auto* prototype = matchPrototype(map)) return dev::loadPrototypeWorld(*prototype);
    if (map == MatchMap::Aurelia) {
        assets::GameAssetCatalog catalog;
        const auto loaded = catalog.loadFromJson("configs/assets/nemisis_assets.json");
        if (!loaded.ok())
            throw std::runtime_error("Aurelia match asset catalog: " + loaded.errors.front());
        dev::GreyboxWorld authored;
        if (const auto error = world::loadAuthoredWorld(kAureliaMatchMapPath, catalog, authored))
            throw std::runtime_error("Aurelia match map: " + *error);
        return authored;
    }
    throw std::invalid_argument("Unknown match map");
}

std::uint64_t fingerprint(const dev::GreyboxWorld& world, const LoreMatchLayout& match) {
    // Canonical little-endian values. Presentation assets and JSON formatting can change independently.
    novacore::net::PacketWriter layout;
    const auto writeVector = [&](novacore::math::Vec3 v) {
        layout.writeFloat(v.x);
        layout.writeFloat(v.y);
        layout.writeFloat(v.z);
    };
    const auto writeId = [&](std::string_view id) {
        layout.writeU32(static_cast<std::uint32_t>(id.size()));
        layout.writeBytes(id);
    };
    writeId(world.id);
    writeVector(world.boundsHalfExtents);
    layout.writeU32(match.duelTeamSize);
    layout.writeU32(match.tdmTeamSize);
    for (const auto& spawn : match.spawns) {
        writeVector(spawn.position);
        layout.writeFloat(spawn.yawDegrees);
    }
    for (const auto& box : world.primitives) {
        if (!box.blocksMovement) continue;
        writeId(box.id);
        layout.writeU8(static_cast<std::uint8_t>(box.kind));
        writeVector(box.center);
        writeVector(box.halfExtents);
        layout.writeU8(static_cast<std::uint8_t>(box.rampDirection));
        layout.writeFloat(box.stepOverrideHeight);
    }
    for (const auto& collider : matchExtraColliders(world)) {
        if (!collider.blocksMovement) continue;
        writeId(collider.id);
        layout.writeU8(static_cast<std::uint8_t>(collider.kind));
        writeVector(collider.center);
        writeVector(collider.halfExtents);
        layout.writeU8(static_cast<std::uint8_t>(collider.rampDirection));
        layout.writeFloat(collider.stepOverrideHeight);
        writeVector(collider.velocity);
        layout.writeFloat(collider.yawDegrees);
    }
    std::uint64_t hash = 14695981039346656037ULL;
    for (const auto byte : layout.finish()) hash = (hash ^ byte) * 1099511628211ULL;
    return hash ? hash : 1; // Zero identifies maps using the original wire format.
}
}

std::string_view matchMapName(MatchMap map) {
    const auto index = static_cast<std::size_t>(map);
    return index < mapSlugs.size() ? mapSlugs[index] : std::string_view{};
}

std::optional<MatchMap> parseMatchMap(std::string_view slug) {
    const auto found = std::ranges::find(mapSlugs, slug);
    if (found == mapSlugs.end()) return {};
    return static_cast<MatchMap>(found - mapSlugs.begin());
}

const dev::PrototypeMap* matchPrototype(MatchMap map) {
    const auto found = std::ranges::find(dev::kPrototypeMaps, matchMapName(map), &dev::PrototypeMap::slug);
    return found == dev::kPrototypeMaps.end() ? nullptr : &*found;
}

bool matchUsesLayoutFingerprint(MatchMap map) {
    return map == MatchMap::Helion || map == MatchMap::Nysa || map == MatchMap::Aurelia;
}

bool validMatchRules(const MatchRules& rules, const LoreMatchLayout* layout) {
    if (matchMapName(rules.map).empty()) return false;
    if (!rules.scoreLimit || rules.scoreLimit > 10'000 || !rules.durationTicks || rules.durationTicks > 60 * 60 * 60)
        return false;
    switch (rules.mode) {
    case MatchMode::Duel: return rules.teamSize == 1 && (!layout || rules.teamSize == layout->duelTeamSize);
    case MatchMode::TeamDeathmatch: {
        if (rules.map == MatchMap::Aurelia)
            return rules.teamSize == aureliaTeamSize && (!layout || rules.teamSize == layout->tdmTeamSize);
        if (!matchPrototype(rules.map)) return rules.teamSize >= 1 && rules.teamSize <= maxMatchPlayers / 2;
        return (rules.teamSize == 2 || (rules.map == MatchMap::Helion && rules.teamSize == 6)) &&
            (!layout || rules.teamSize <= layout->tdmTeamSize);
    }
    }
    return false;
}

MatchArena::MatchArena(MatchMap map)
    : map_(map), world_(loadMatchWorld(map)),
      collision_(dev::buildGreyboxPhysicsWorld(world_)) {
    if (map_ == MatchMap::Aurelia) layout_ = aureliaLayout();
    else if (world_.prototype) layout_ = loadLoreMatchLayout(*world_.prototype);
    if (layout_) {
        for (std::size_t slot = 0; slot < layout_->spawns.size(); ++slot) {
            const auto& spawn = layout_->spawns[slot];
            dev::GreyboxCollisionQuery query;
            query.position = query.previousPosition = spawn.position;
            if (map_ == MatchMap::Aurelia) {
                query.enableGroundSnap = false;
                query.enableStepUp = false;
            }
            const auto contact = dev::resolveGreyboxPlayerCollision(world_, collision_, query);
            if (!contact.grounded || contact.ceilingHit || (contact.position - spawn.position).lengthSquared() > 0.0001F)
                throw InvalidMatchSpawn("Invalid team spawn in map collision: " + world_.id +
                    " team=" + std::to_string(slot % 2 + 1) + " slot=" + std::to_string(slot / 2 + 1));
        }
        layoutFingerprint_ = fingerprint(world_, *layout_);
    }
    weapons::WeaponSystem registry;
    registry.registerPrototypeLoadout();
    rifle_ = *registry.findWeapon("ar_01");
    sidearm_ = *registry.findWeapon("sidearm_01");
}

bool MatchArena::supports(const MatchRules& rules) const {
    return rules.map == map_ && validMatchRules(rules, layout_ ? &*layout_ : nullptr);
}

void MatchArena::spawn(Duelist& actor, unsigned slot) const {
    constexpr std::array<float, maxMatchPlayers / 2> lateralOffsets{0, -2, 2, -4, 4, 6};
    const unsigned team = slot % 2;
    actor.movement = {};
    if (layout_) {
        const auto& spawn = layout_->spawns.at(slot);
        actor.movement.position = spawn.position;
        actor.view = {spawn.yawDegrees, 0.0F};
    } else {
        actor.movement.position = world_.playerSpawn;
        actor.movement.position.x += lateralOffsets.at(slot / 2);
        if (team == 1) actor.movement.position.z += map_ == MatchMap::DevRange ? 27.0F : 10.0F;
        actor.view = {team == 1 ? 180.0F : 0.0F, -1.0F};
    }
    actor.weapon = {};
    actor.weapon.weaponId = rifle_.id;
    actor.weapon.ammoInMagazine = rifle_.magazineSize;
    actor.holstered = {};
    actor.holstered.weaponId = sidearm_.id;
    actor.holstered.ammoInMagazine = sidearm_.magazineSize;
    actor.respawn = 0;
    player::resetHealth(actor.health);
}

std::optional<weapons::ShotTraceResult> MatchArena::simulate(Duelist& actor, const player::PlayerInputCommand& input,
        dev::GreyboxCollisionResult* movementSweep) const {
    if (actor.health.eliminated) {
        if (movementSweep) *movementSweep = {};
        return {};
    }
    player::applyLook(actor.view, input.look);
    const auto forward = player::viewVectors(actor.view).forward;
    auto sweep = movement::stepFacilityMotor(actor.movement, motor_, world_, collision_,
        player::commandRelativeToView(input, actor.view), forward, stepSeconds);
    if (movementSweep) *movementSweep = std::move(sweep);
    const auto& motion = actor.movement;
    const auto speed = std::hypot(motion.velocity.x, motion.velocity.z);
    const bool airborne = motion.mode == movement::MovementMode::Airborne;
    const bool sprint = input.sprintHeld || input.tacticalSprintHeld;
    const auto slot = player::requestedWeaponSlot(input.switchWeaponPrimaryPressed, false,
        input.switchWeaponSidearmPressed);
    const bool switchToPrimary = slot == player::WeaponSelection::Primary && actor.weapon.weaponId != rifle_.id;
    const bool switchToSidearm = slot == player::WeaponSelection::Sidearm && actor.weapon.weaponId != sidearm_.id;
    if (switchToPrimary || switchToSidearm) {
        std::swap(actor.weapon, actor.holstered);
        actor.weapon.adsAlpha = 0.0F;
    }
    const auto& weapon = actor.weapon.weaponId == rifle_.id ? rifle_ : sidearm_;
    const auto fire = weapons::simulateWeaponTick(weapon, actor.weapon,
        {input.fireHeld, input.reloadPressed || input.reloadHeld, input.adsHeld, airborne, sprint, speed, stepSeconds});
    if (!fire.fired) return {};
    return weapons::buildShotTrace(weapon, {
        player::gameplayEyePosition(motion.position, motion.mode, motion.crouchFraction), forward,
        static_cast<std::uint32_t>(input.tick), fire.shotIndex, speed, fire.adsAlpha,
        fire.recoilPitchOffsetDegrees, fire.recoilYawOffsetDegrees, input.adsHeld, airborne, sprint});
}

void MatchArena::clearRewindHistory() {
    for (auto& sample : history_) sample.recorded = false;
}

void MatchArena::record(const MatchFrame& frame) {
    auto& sample = history_[frame.tick % history_.size()];
    sample.tick = frame.tick;
    sample.recorded = true;
    for (unsigned i = 0; i < 2 * frame.rules.teamSize; ++i) {
        const auto& actor = frame.players[i];
        sample.poses[i] = {actor.movement.position, actor.view.yawDegrees,
            dev::hitZoneHeightScale(actor.movement.crouchFraction),
            actor.spawnTick, !actor.health.eliminated};
    }
}

float MatchArena::obstructionDistance(const weapons::ShotTraceResult& shot) const {
    float distance = dev::traceDevRangeShot({}, shot, world_.primitives).distanceMeters;
    for (const auto& collider : matchExtraColliders(world_)) {
        if (!collider.blocksMovement) continue;
        // Use the same yaw-local frame as the movement collider and the same
        // slab test as the legacy solid cover.
        const float angle = collider.yawDegrees * (std::numbers::pi_v<float> / 180.0F);
        const float cosine = std::cos(angle), sine = std::sin(angle);
        const auto local = [=](novacore::math::Vec3 vector) -> novacore::math::Vec3 {
            return {cosine * vector.x - sine * vector.z, vector.y,
                sine * vector.x + cosine * vector.z};
        };
        auto ray = shot;
        ray.origin = local(shot.origin - collider.center);
        ray.direction = local(shot.direction);
        ray.rangeMeters = distance;
        dev::GreyboxPrimitive box;
        box.halfExtents = collider.halfExtents;
        box.blocksMovement = true;
        distance = dev::traceDevRangeShot({}, ray, {&box, 1}).distanceMeters;
    }
    return distance;
}

void MatchArena::resolveShot(MatchFrame& frame, unsigned shooter, const weapons::ShotTraceResult& shot,
                             std::uint32_t viewedTick) const {
    const auto playerCount = frame.rules.teamSize * 2;
    if (shooter >= playerCount) return;
    // An old or future report cannot extend the server's rewind window. A shot
    // from a newly spawned shooter also cannot interact with its previous life.
    if (viewedTick > frame.tick || frame.tick - viewedTick > maxRewindTicks ||
        viewedTick < frame.players[shooter].spawnTick) viewedTick = frame.tick;
    const auto& requested = history_[viewedTick % history_.size()];
    const auto& sample = requested.recorded && requested.tick == viewedTick
        ? requested : history_[frame.tick % history_.size()];
    if (!sample.recorded || (sample.tick != viewedTick && sample.tick != frame.tick)) return;

    // Trace the static map once. Transform the ray into each historical model's
    // yaw and crouch scale; retain the ray parameter in world metres.
    auto nearestDistance = obstructionDistance(shot);
    std::optional<unsigned> nearestPlayer;
    player::DamageZone nearestZone{};
    dev::DebugTargetState humanoid;
    humanoid.position = {0, 1.65F, 0};
    humanoid.humanoidHitZones = true;
    for (unsigned i = 0; i < playerCount; ++i) {
        const auto& pose = sample.poses[i];
        if (i == shooter || !pose.alive) continue;
        const float yaw = pose.yawDegrees * std::numbers::pi_v<float> / 180.0F;
        const float cosine = std::cos(yaw);
        const float sine = std::sin(yaw);
        const auto local = [&](novacore::math::Vec3 v) -> novacore::math::Vec3 {
            return {cosine * v.x - sine * v.z, v.y / pose.heightScale, sine * v.x + cosine * v.z};
        };
        auto localShot = shot;
        localShot.origin = local(shot.origin - pose.feet);
        localShot.direction = local(shot.direction);
        localShot.rangeMeters = nearestDistance;
        const auto hit = dev::traceShotToDebugTarget(humanoid, localShot);
        if (!hit.hit || hit.distanceMeters >= nearestDistance) continue;
        nearestDistance = hit.distanceMeters;
        nearestPlayer = i;
        nearestZone = hit.zone;
    }
    if (!nearestPlayer || *nearestPlayer % 2 == shooter % 2) return;
    auto& target = frame.players[*nearestPlayer];
    if (target.health.eliminated || target.spawnTick != sample.poses[*nearestPlayer].spawnTick) return;
    auto& attacker = frame.players[shooter];
    const auto& weapon = attacker.weapon.weaponId == rifle_.id ? rifle_ : sidearm_;
    const auto damage = player::applyDamage(target.health, {
        weapons::damageAtDistance(weapon, nearestDistance, false), nearestZone,
        weapon.damage.headMultiplier, 0.85F, shooter + 1, frame.tick});
    if (damage.damageApplied > 0) ++attacker.hits;
    if (damage.eliminated) {
        ++attacker.score;
        ++frame.teamScores[shooter % 2];
        target.respawn = 90;
    }
}

} // namespace nemisis::net
