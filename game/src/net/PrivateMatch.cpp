#include "PrivateMatch.hpp"
#include "MatchSimulation.hpp"
#include "nemisis/player/PlayerCameraRig.hpp"
#include "nemisis/player/PlayerView.hpp"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>

namespace nemisis::net {
namespace {
using Vec3 = novacore::math::Vec3;
constexpr float degrees = 180.0F / std::numbers::pi_v<float>;
float horizontal(Vec3 v) {
    return std::hypot(v.x, v.z);
}
float dot(Vec3 a, Vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
Vec3 eye(const Duelist& actor) {
    return player::gameplayEyePosition(actor.movement.position, actor.movement.mode,
                                       actor.movement.crouchFraction);
}
struct BotProfile {
    unsigned reaction, scan, burst, pause;
    float turn, aimGain, spread, strafe, pace;
};
constexpr BotProfile profile(BotDifficulty level) {
    // Times in 60 Hz ticks, turn in degrees per tick, movement as stick deflection.
    switch (level) {
    case BotDifficulty::Easy: return {32, 9, 13, 30, 2.15F, .105F, 3.8F, .22F, .72F};
    case BotDifficulty::Hard: return {14, 4, 23, 14, 3.75F, .205F, 1.45F, .39F, .90F};
    default: return {22, 6, 18, 21, 2.9F, .145F, 2.45F, .30F, .82F};
    }
}

// Stable for one aim correction, independent of how many other seats are present.
unsigned variation(unsigned slot, unsigned life, unsigned phase) {
    unsigned v = (slot + 1U) * 0x9e3779b9U + life * 31U + phase;
    v ^= v >> 16;
    v *= 0x7feb352dU;
    v ^= v >> 15;
    return v;
}
Vec3 direction(Vec3 v) {
    v.y = 0;
    const float length = horizontal(v);
    return length < .001F ? Vec3{} : v * (1.F / length);
}
unsigned firstGoal(unsigned slot) {
    // Alternate direct pressure with a side approach for each pair of seats.
    return (slot / 2) % 2 ? 2 + slot % 2 : 1 - slot % 2;
}
bool clear(const MatchArena& arena, Vec3 from, Vec3 to) {
    weapons::ShotTraceResult ray{};
    ray.origin = from;
    ray.rangeMeters = novacore::math::length(to - from);
    if (ray.rangeMeters < .01F) return false;
    ray.direction = (to - from) * (1.F / ray.rangeMeters);
    return arena.obstructionDistance(ray) + .02F >= ray.rangeMeters;
}
} // namespace

// Ground routes share four distance fields across all seats. Build them once
// from the same static collision boxes used by the character motor.
struct MatchBots::Navigation {
    static constexpr float spacing = 1.25F;
    int originX, originZ, width, height;
    std::vector<unsigned char> open;
    std::array<std::vector<int>, 4> distance;
    std::array<int, 4> destinations{};
    std::vector<const dev::GreyboxPrimitive*> panels;

    int index(int x, int z) const {
        return z * width + x;
    }
    Vec3 position(int i) const {
        return {(i % width - originX) * spacing, 0, (i / width - originZ) * spacing};
    }
    int nearest(Vec3 position) const {
        const int x = std::clamp(static_cast<int>(std::lround(position.x / spacing)) + originX, 1, width - 2);
        const int z =
            std::clamp(static_cast<int>(std::lround(position.z / spacing)) + originZ, 1, height - 2);
        if (open[index(x, z)])
            return index(x, z);
        int best = -1;
        float bestDistance = 1e9F;
        for (int dz = -5; dz <= 5; ++dz)
            for (int dx = -5; dx <= 5; ++dx) {
                if (x + dx <= 0 || x + dx >= width - 1 || z + dz <= 0 || z + dz >= height - 1)
                    continue;
                const int cell = index(x + dx, z + dz);
                const float range = (this->position(cell) - position).lengthSquared();
                if (open[cell] && range < bestDistance) {
                    best = cell;
                    bestDistance = range;
                }
            }
        return best;
    }
    Navigation(const dev::GreyboxWorld& world, const MatchFrame& frame)
        : originX(static_cast<int>(std::ceil(world.boundsHalfExtents.x / spacing))),
          originZ(static_cast<int>(std::ceil(world.boundsHalfExtents.z / spacing))), width(2 * originX + 1),
          height(2 * originZ + 1), open(width * height, 1) {
        for (int z = 0; z < height; ++z)
            for (int x = 0; x < width; ++x)
                if (x == 0 || z == 0 || x == width - 1 || z == height - 1)
                    open[index(x, z)] = 0;
        const auto markBlocked = [&](Vec3 center, Vec3 half, float yaw) {
            if (center.y + half.y < .35F || center.y - half.y > 1.7F) return;
            const float angle = yaw * (std::numbers::pi_v<float> / 180.0F);
            const float cosine = std::cos(angle), sine = std::sin(angle);
            // Conservatively enclose the oriented footprint on the routing grid.
            const float halfX = std::abs(cosine) * half.x + std::abs(sine) * half.z;
            const float halfZ = std::abs(sine) * half.x + std::abs(cosine) * half.z;
            const auto lower = [&](float v, float ext, int offset) {
                return static_cast<int>(std::ceil((v - ext - .65F) / spacing)) + offset;
            };
            const auto upper = [&](float v, float ext, int offset) {
                return static_cast<int>(std::floor((v + ext + .65F) / spacing)) + offset;
            };
            for (int z = std::max(1, lower(center.z, halfZ, originZ));
                 z <= std::min(height - 2, upper(center.z, halfZ, originZ)); ++z)
                for (int x = std::max(1, lower(center.x, halfX, originX));
                     x <= std::min(width - 2, upper(center.x, halfX, originX)); ++x)
                    open[index(x, z)] = 0;
        };
        for (const auto& box : world.primitives) {
            if (!box.blocksMovement) continue;
            markBlocked(box.center, box.halfExtents, 0.0F);
            if (box.kind == dev::GreyboxPrimitiveKind::WallRunPanel) panels.push_back(&box);
        }
        for (const auto& collider : matchExtraColliders(world))
            if (collider.blocksMovement) markBlocked(collider.center, collider.halfExtents, collider.yawDegrees);
        const auto home = frame.players[0].movement.position, away = frame.players[1].movement.position;
        const Vec3 middle = (home + away) * .5F;
        const auto lane = direction(away - home);
        const auto side = Vec3{-lane.z, 0, lane.x} * std::clamp(horizontal(away - home) * .55F, 6.F, 20.F);
        const std::array goals{home, away, middle + side, middle - side};
        std::vector<int> queue;
        queue.reserve(open.size());
        for (unsigned g = 0; g < goals.size(); ++g) {
            auto& field = distance[g];
            field.assign(open.size(), -1);
            destinations[g] = nearest(goals[g]);
            if (destinations[g] < 0)
                continue;
            queue.clear();
            queue.push_back(destinations[g]);
            field[destinations[g]] = 0;
            for (std::size_t i = 0; i < queue.size(); ++i) {
                const int cell = queue[i];
                for (int next : {cell - 1, cell + 1, cell - width, cell + width}) {
                    if (!open[next] || field[next] >= 0)
                        continue;
                    field[next] = field[cell] + 1;
                    queue.push_back(next);
                }
            }
        }
    }
    // Approach a long face at a shallow angle. Only the regular motor can
    // attach, reject an obstructed entry, or detach at the end of the panel.
    Vec3 wallApproach(Vec3 feet, Vec3 velocity, Vec3 route) const {
        for (const auto* box : panels) {
            const auto half = box->halfExtents;
            const auto delta = feet - box->center;
            if (delta.y + 1.4F > half.y || delta.y + .5F < -half.y) continue;
            const bool alongZ = half.z > half.x;
            const Vec3 axis = alongZ ? Vec3{0,0,1} : Vec3{1,0,0};
            const Vec3 normal = alongZ ? Vec3{1,0,0} : Vec3{0,0,1};
            const auto side = dot(delta, normal);
            const auto gap = std::abs(side) - (alongZ ? half.x : half.z) - dev::kPlayerCapsuleRadius;
            if (gap < -.02F || gap > 1.15F || std::abs(dot(axis, velocity)) < 4.1F) continue;
            const auto tangent = axis * std::copysign(1.F, dot(axis, velocity));
            const auto along = dot(delta, tangent);
            const auto extent = alongZ ? half.z : half.x;
            if (along < -extent - .5F || along > extent - 2.F || dot(tangent, route) < .55F) continue;
            return direction(tangent - normal * std::copysign(.28F, side));
        }
        return {};
    }
    Vec3 step(Vec3 feet, unsigned& goal, unsigned slot) const {
        const int cell = nearest(feet);
        if (cell < 0)
            return {};
        for (unsigned attempt = 0; attempt < distance.size(); ++attempt) {
            const auto& field = distance[goal];
            if (field[cell] > 1) {
                int chosen = cell;
                for (int next : {cell - width, cell + 1, cell + width, cell - 1})
                    if (field[next] >= 0 && field[next] < field[chosen])
                        chosen = next;
                // Look through a second straight grid edge, keeping corners on their centreline.
                const int ahead = chosen + (chosen - cell);
                if (ahead >= 0 && ahead < static_cast<int>(open.size()) && field[ahead] >= 0 &&
                    field[ahead] < field[chosen])
                    chosen = ahead;
                return position(chosen) - feet;
            }
            goal = goal < 2 ? 2 + (slot / 2) % 2 : 1 - slot % 2;
        }
        return {};
    }
};

PrivateMatch::PrivateMatch(const MatchRules& rules) : arena_(rules.map) {
    if (!arena_.supports(rules))
        throw std::invalid_argument("Invalid private match roster or map");
    frame_.rules = rules;
    frame_.remaining = rules.durationTicks;
    frame_.layoutFingerprint = arena_.layoutFingerprint();
    arena_.startRoster(frame_);
    bots_ = std::make_unique<MatchBots>(arena_, frame_);
}

MatchBots::~MatchBots() = default;
MatchBots::MatchBots(const MatchArena& arena, const MatchFrame& frame, BotDifficulty difficulty)
    : arena_(arena), frame_(frame), difficulty_(difficulty) {
    for (unsigned i = 0; i < frame.rules.teamSize * 2; ++i) bots_[i].goal = firstGoal(i);
    nav_ = std::make_unique<Navigation>(arena_.world(), frame_);
}
PrivateMatch::~PrivateMatch() = default;
void PrivateMatch::ready() {
    if (frame_.phase == MatchPhase::Waiting)
        frame_.phase = MatchPhase::Playing;
}
player::PlayerInputCommand MatchBots::botInput(unsigned slot) {
    player::PlayerInputCommand input{};
    auto& bot = bots_[slot];
    const auto& self = frame_.players[slot];
    const auto tick = frame_.tick;
    if (self.health.eliminated)
        return input;
    if (bot.life != self.spawnTick) {
        bot = {};
        bot.life = self.spawnTick;
        bot.goal = firstGoal(slot);
    }
    const auto tuning = profile(difficulty_);
    const auto& motion = self.movement;
    const auto feet = motion.position, origin = eye(self);
    const auto forward = player::viewVectors(self.view).forward;
    if (bot.target >= 0) {
        const auto& other = frame_.players[bot.target];
        if (other.health.eliminated || other.spawnTick != bot.targetLife) {
            bot.target = -1;
            bot.seen = 0;
        }
    }

    // Sample the environment, then turn towards the remembered position.
    // Avoid swapping targets for a one-step change in range.
    if (tick % tuning.scan == slot % tuning.scan) {
        int target = -1;
        float closest = 58.F;
        for (unsigned i = 1 - slot % 2; i < 2 * frame_.rules.teamSize; i += 2) {
            const auto& opponent = frame_.players[i];
            if (opponent.health.eliminated) continue;
            const auto torso = eye(opponent) - Vec3{0, .38F, 0};
            const auto offset = torso - origin;
            const float range = novacore::math::length(offset);
            const float priority = range * (static_cast<int>(i) == bot.target ? .8F : 1.F);
            if (range < .01F || range > 58.F || priority >= closest ||
                dot(offset, forward) < .36F * range || !clear(arena_, origin, torso)) continue;
            target = static_cast<int>(i);
            closest = priority;
            bot.lastSeen = torso;
        }
        if (target >= 0) {
            if (target != bot.target) {
                bot.acquired = tick;
                bot.targetLife = frame_.players[target].spawnTick;
            }
            bot.seen = tick;
        }
        bot.target = target;
    }
    const bool engaged = bot.target >= 0;
    const bool searching = !engaged && bot.seen && tick - bot.seen < 48;
    const auto age = tick - bot.acquired;
    const auto reaction = tuning.reaction + variation(slot, bot.life, bot.acquired) % 7;
    const bool tracking = engaged && age >= reaction / 2;
    const auto toward = bot.lastSeen - origin;
    const float range = horizontal(toward);
    const auto route = nav_->step(feet, bot.goal, slot);
    const auto routeDir = direction(route);
    const auto speed = horizontal(motion.velocity);
    const bool grounded = motion.mode == movement::MovementMode::Grounded;
    const bool transit = !engaged && !searching;
    const bool sprint = transit && dot(forward, routeDir) > .86F &&
        (tick + slot * 37U) % 220U < 64U;
    Vec3 desired = routeDir * tuning.pace;
    if (tracking) {
        if (tick >= bot.nextStrafe) {
            const auto seed = variation(slot, bot.life, tick);
            bot.side = bot.side == 0 ? (seed & 1 ? 1.F : -1.F) : -bot.side;
            bot.strafeUntil = tick + 37 + seed % 39;
            bot.nextStrafe = bot.strafeUntil + 20 + (seed >> 8) % 35;
        }
        const auto heading = direction(toward);
        const float side = tick < bot.strafeUntil ? bot.side * tuning.strafe : 0.F;
        desired = Vec3{heading.z, 0, -heading.x} * side;
        if (range > 15.F) desired = desired + heading * .48F;
        if (range < 4.F) desired = desired - heading * .24F;
    } else if (searching) {
        desired = direction(toward) * .52F;
    }

    // A slide breaks a fast approach. A stalled route can use a jump or
    // mantle, and a nearby runnable wall can carry a straight traverse.
    bot.blockedTicks = transit && grounded && speed < .6F && horizontal(bot.wish) > .6F
        ? bot.blockedTicks + 1 : 0;
    if (grounded && tick >= bot.nextManeuver && !searching) {
        const auto wall = transit ? nav_->wallApproach(feet, motion.velocity, routeDir) : Vec3{};
        const auto shin = feet + Vec3{0, .55F, 0};
        const bool hurdle = transit && speed > 3.8F && tick % 6 == slot % 6 &&
            !clear(arena_, shin, shin + routeDir * 2.F) && clear(arena_, origin, origin + routeDir * 2.F);
        if (horizontal(wall) > .5F && dot(direction(motion.velocity), wall) < .98F) {
            // Correct the approach while the feet still have traction. Air
            // control alone cannot undo a running start away from a wall.
            desired = wall;
        } else if (horizontal(wall) > .5F || bot.blockedTicks >= 14 || hurdle) {
            input.jumpPressed = input.jumpHeld = true;
            bot.committed = horizontal(wall) > .5F ? wall : routeDir;
            bot.commitUntil = tick + 32;
        } else if (speed > 4.65F && motion.slideCooldownRemaining <= 0.F &&
                   ((engaged && age < reaction && range > 8.F) ||
                    (sprint && horizontal(route) > 1.8F && tick - bot.life > 48 &&
                     dot(direction(motion.velocity), routeDir) > .96F))) {
            input.slidePressed = input.slideHeld = true;
            bot.committed = direction(motion.velocity);
            bot.commitUntil = tick + 18;
        }
        if (input.jumpPressed || input.slidePressed)
            bot.nextManeuver = tick + 168 + variation(slot, bot.life, tick) % 123;
    }
    if (tick < bot.commitUntil) {
        desired = bot.committed;
        input.slideHeld = input.slidePressed || motion.mode == movement::MovementMode::Sliding;
        input.jumpHeld = input.jumpPressed || motion.mode == movement::MovementMode::Airborne;
    }
    if (motion.mode == movement::MovementMode::WallRunning) desired = motion.wallRunTangent;

    // Rate-limit the world-space stick, including when a turn crosses +/-180.
    const auto change = desired - bot.wish;
    const auto delta = horizontal(change);
    if (delta > .055F) bot.wish = bot.wish + change * (.055F / delta);
    else bot.wish = desired;
    const auto aim = tracking || searching ? toward : bot.wish;
    float desiredYaw = horizontal(aim) > .01F ? std::atan2(aim.x, aim.z) * degrees : self.view.yawDegrees;
    float desiredPitch = tracking || searching ? std::atan2(aim.y, horizontal(aim)) * degrees : 0.F;
    if (tracking) {
        const auto noise = variation(slot, bot.life, bot.acquired + age / 14);
        const float width = tuning.spread * (1.F + 6.F / std::max(range, 4.F));
        desiredYaw += (static_cast<float>(noise & 1023U) / 511.5F - 1.F) * width;
        desiredPitch += (static_cast<float>((noise >> 10) & 1023U) / 511.5F - 1.F) * width * .72F;
    }
    const float yawError = std::remainder(self.view.yawDegrees - desiredYaw, 360.F);
    const float pitchError = desiredPitch - self.view.pitchDegrees;
    input.look = {std::clamp(yawError * tuning.aimGain, -tuning.turn, tuning.turn),
                  std::clamp(pitchError * tuning.aimGain, -tuning.turn * .7F, tuning.turn * .7F)};
    auto view = self.view;
    player::applyLook(view, input.look);
    const auto basis = player::viewVectors(view);
    input.move = {dot(bot.wish, basis.horizontalRight), dot(bot.wish, basis.horizontalForward)};
    input.adsHeld = tracking && grounded && !input.slidePressed;
    input.sprintHeld = sprint && !input.slideHeld;
    input.reloadPressed = !self.weapon.reloading &&
                          (self.weapon.ammoInMagazine == 0 || (!engaged && self.weapon.ammoInMagazine < 8));
    if (input.adsHeld && age >= reaction && !self.weapon.reloading && !input.reloadPressed &&
        (age - reaction) % (tuning.burst + tuning.pause) < tuning.burst &&
        std::abs(yawError) < 3.2F && std::abs(pitchError) < 3.2F) {
        // Occlusion can change between scans. Never use a fresh position
        // to steer the weapon here; the extra check only vetoes a shot.
        const auto target = eye(frame_.players[bot.target]) - Vec3{0, .38F, 0};
        input.fireHeld = clear(arena_, origin, target);
    }
    return input;
}
void PrivateMatch::tick(player::PlayerInputCommand input, std::uint32_t viewedTick,
                        dev::GreyboxCollisionResult* sweep) {
    if (frame_.phase != MatchPhase::Playing)
        return;
    std::array<MatchInput, maxMatchPlayers> inputs{};
    const unsigned count = 2 * frame_.rules.teamSize;
    for (unsigned slot = 0; slot < count; ++slot) {
        auto command = slot == 0 ? input : bots_->botInput(slot);
        sanitizeMatchCommand(command);
        command.tick = frame_.tick + 1;
        inputs[slot] = {command, slot == 0 ? viewedTick : frame_.tick};
    }
    advanceMatch(arena_, frame_, std::span(inputs).first(count), sweep);
}
} // namespace nemisis::net
