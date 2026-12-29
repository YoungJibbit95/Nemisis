#include "PrivateMatch.hpp"
#include "BotNavigation.hpp"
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
    unsigned reaction, scan, burst, pause, memory, pressure;
    float turn, aimGain, spread, strafe, pace, minimumCosine;
    float correction, leadTicks;
};
constexpr BotProfile profile(BotDifficulty level) {
    // Times in 60 Hz ticks, turn in degrees per tick, movement as stick deflection.
    switch (level) {
    case BotDifficulty::Easy: return {32, 9, 13, 30, 33, 44, 2.15F, .105F, 4.35F, .22F, .72F, .57F, .35F, 0.F};
    case BotDifficulty::Hard: return {14, 4, 23, 14, 78, 24, 3.75F, .205F, 1.95F, .39F, .90F, .33F, 1.F, 4.5F};
    default: return {22, 6, 18, 21, 54, 33, 2.9F, .145F, 3.0F, .30F, .82F, .45F, .86F, 2.F};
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
bool protectedFrom(const MatchArena& arena, Vec3 feet, Vec3 observedTorso) {
    const auto muzzle = observedTorso + Vec3{0, .38F, 0};
    return !clear(arena, muzzle, feet + Vec3{0, 1.65F, 0}) &&
           !clear(arena, muzzle, feet + Vec3{0, 1.2F, 0});
}
bool allyInLane(const MatchFrame& frame, unsigned slot, Vec3 origin, Vec3 forward, float distance) {
    for (unsigned i = slot % 2; i < frame.rules.teamSize * 2; i += 2) {
        const auto& ally = frame.players[i];
        if (i == slot || ally.health.eliminated) continue;
        const auto delta = ally.movement.position - origin;
        const float along = dot(delta, forward);
        if (along <= 0.F || along >= distance) continue;
        const auto closest = origin + forward * along;
        if (horizontal(closest - ally.movement.position) < dev::kPlayerCapsuleRadius + .12F &&
            closest.y >= ally.movement.position.y && closest.y < eye(ally).y + .24F) return true;
    }
    return false;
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
    elevation::Navigator levels;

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
          height(2 * originZ + 1), open(width * height, 1), levels(world, frame) {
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
    // A landing has to be open at this point. Snapping to the nearest
    // walkable neighbour could hide an obstruction or the end of a lane.
    int openCell(Vec3 point) const {
        const int x = static_cast<int>(std::lround(point.x / spacing)) + originX;
        const int z = static_cast<int>(std::lround(point.z / spacing)) + originZ;
        if (x <= 0 || z <= 0 || x >= width - 1 || z >= height - 1) return -1;
        return open[index(x, z)] ? index(x, z) : -1;
    }

    // Look past the current two-cell waypoint. A corner or dead end
    // cancels the run-up even on an otherwise clear part of the map.
    bool runway(Vec3 feet, Vec3 heading, unsigned goal) const {
        int cell = nearest(feet);
        if (cell < 0) return false;
        const auto start = position(cell);
        for (int step = 1; step <= 5; ++step) {
            const auto point = start + heading * (step * spacing);
            const int next = openCell(point);
            if (next < 0 || distance[goal][next] < 0 || distance[goal][next] >= distance[goal][cell])
                return false;
            cell = next;
        }
        return true;
    }

    // Look past a low obstacle only when the landing saves a real detour
    // through the walkable grid. The motor still owns takeoff and mantle.
    Vec3 shortcut(const MatchArena& arena, Vec3 feet, Vec3 velocity, unsigned goal) const {
        if (destinations[goal] < 0) return {};
        const auto direct = direction(position(destinations[goal]) - feet);
        if (dot(direct, direction(velocity)) < .93F) return {};
        const int from = nearest(feet);
        const auto landing = feet + direct * (4.F * spacing);
        const int to = openCell(landing);
        const auto& field = distance[goal];
        if (from < 0 || to < 0 || field[to] < 0 || field[from] - field[to] < 6) return {};
        const auto shin = feet + Vec3{0, .50F, 0};
        if (clear(arena, shin, shin + direct * 2.05F)) return {};
        constexpr movement::MovementTuning motor{};
        const Vec3 shoulder{0, motor.mantleMaxHeight + .03F, 0};
        if (!clear(arena, feet + shoulder, landing + shoulder)) return {};
        // The 60 Hz motor applies gravity before integrating the first jump step.
        constexpr float peak = motor.jumpVelocity * (motor.jumpVelocity / (-2.F * motor.gravity) - .5F / 60.F);
        const Vec3 arc{0, peak, 0};
        const bool mantle = !clear(arena, feet + arc, landing + arc);
        const Vec3 overhead{0, dev::kPlayerStandingHeight + (mantle ? motor.mantleMaxHeight : peak), 0};
        if (!clear(arena, feet + overhead, landing + overhead)) return {};
        return direct;
    }

    // Approach a long face at a shallow angle. Only the regular motor can
    // attach, reject an obstructed entry, or detach at the end of the panel.
    Vec3 wallApproach(Vec3 feet, Vec3 velocity, Vec3 route, unsigned goal) const {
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
            if (along < -extent - .5F || extent - along < 5.F * spacing ||
                dot(tangent, route) < .55F || !runway(feet, tangent, goal)) continue;
            return direction(tangent - normal * std::copysign(.28F, side));
        }
        return {};
    }
    // Sample the entire approach, not just the destination. The routing
    // grid already expands obstacles by the player's clearance.
    bool walkable(Vec3 feet, Vec3 offset) const {
        const int steps = static_cast<int>(std::ceil(horizontal(offset) / (spacing * .4F)));
        for (int j = 1; j <= steps; ++j) {
            const auto sample = feet + offset * (static_cast<float>(j) / steps);
            if (openCell(sample) < 0) return false;
        }
        return true;
    }

    // Keep the entire approach clear of friendly capsules, including a
    // teammate already occupying the piece of cover we want to use.
    bool freePath(const MatchFrame& frame, unsigned slot, Vec3 feet, Vec3 offset) const {
        const auto axis = direction(offset);
        const float length = horizontal(offset);
        for (unsigned i = slot % 2; i < frame.rules.teamSize * 2; i += 2) {
            const auto& ally = frame.players[i];
            if (i == slot || ally.health.eliminated) continue;
            const auto delta = ally.movement.position - feet;
            const float along = dot(delta, axis);
            if (along <= 0.F || std::abs(delta.y) > 1.8F) continue;
            if (horizontal(delta - axis * std::min(length, along)) < 1.2F) return false;
        }
        return true;
    }

    // Test the whole aim cone, including pitch. Use only our confirmed
    // sighting, even when the partner can still see the opponent.
    bool covers(const MatchArena& arena, const MatchFrame& frame, unsigned ally, Vec3 threat) const {
        const auto& actor = frame.players[ally];
        const auto origin = eye(actor);
        const auto offset = threat - origin;
        const float distance = novacore::math::length(offset);
        if (distance < .01F || dot(player::viewVectors(actor.view).forward, offset) < .98F * distance)
            return false;
        return !allyInLane(frame, ally, origin, offset * (1.F / distance), distance) &&
               clear(arena, origin, threat);
    }

    // Infer a shared lane from the match frame. This works for human
    // teammates and is independent of the order bots submit commands.
    unsigned partnerFor(const MatchArena& arena, const MatchFrame& frame, unsigned slot, Vec3 threat) const {
        const auto feet = frame.players[slot].movement.position;
        for (unsigned i = slot % 2; i < frame.rules.teamSize * 2; i += 2) {
            const auto& ally = frame.players[i];
            if (i == slot || ally.health.eliminated || horizontal(ally.movement.position - feet) > 12.F)
                continue;
            // Cover a magazine change even when our partner just ducked
            // behind a wall. Only flank off a live, unobstructed angle.
            if (ally.weapon.reloading) {
                const auto offset = threat - eye(ally);
                if (dot(player::viewVectors(ally.view).forward, offset) > .80F * novacore::math::length(offset))
                    return i;
            } else if (covers(arena, frame, i, threat)) return i;
        }
        return maxMatchPlayers;
    }

    // Prefer a new firing angle near the edge of cover, on our side of
    // the supporting shooter's lane. Rank on the grid before tracing LOS.
    std::optional<Vec3> wingPosition(const MatchArena& arena, const MatchFrame& frame, unsigned slot,
                                     Vec3 feet, Vec3 support, Vec3 threat) const {
        const auto axis = direction(threat - support);
        const Vec3 right{axis.z, 0, -axis.x};
        const float lateral = dot(feet - support, right);
        const float side = std::abs(lateral) > .3F ? std::copysign(1.F, lateral) :
                           ((slot / 2) % 2 ? 1.F : -1.F);
        struct Candidate { float score; Vec3 point; };
        std::array<Candidate, 12> choices{};
        unsigned count = 0;
        for (float sign : {side, -side}) {
            if (sign != side && std::abs(lateral) > .65F) continue;
            for (float reach : {5.4F, 4.2F, 3.F}) {
                for (float advance : {2.6F, 0.F}) {
                    const auto offset = right * (sign * reach) + axis * advance;
                    const auto point = feet + offset;
                    const float gap = std::abs(dot(point - support, right));
                    const float range = horizontal(point - threat);
                    if (gap < 3.F || range < 3.8F || !walkable(feet, offset) ||
                        !freePath(frame, slot, feet, offset)) continue;
                    const bool edge = openCell(point + axis * spacing) < 0 ||
                                      openCell(point + right * (sign * spacing)) < 0;
                    choices[count++] = {gap / range + (edge ? .09F : 0.F), point};
                }
            }
        }
        // At most three extra rays, once per manoeuvre, staggered by seat.
        for (unsigned i = 0; i < std::min(3U, count); ++i) {
            const auto best = std::max_element(choices.begin(), choices.begin() + count,
                [](const Candidate& a, const Candidate& b) { return a.score < b.score; });
            if (clear(arena, best->point + Vec3{0, 1.65F, 0}, threat)) return best->point;
            best->score = -1.F;
        }
        return {};
    }

    // A retreat breaks the known firing line at head and chest height.
    // A flank needs a clear angle back to the last observed position.
    std::optional<Vec3> positionFor(const MatchArena& arena, const MatchFrame& frame, unsigned slot,
                                    Vec3 feet, Vec3 threat, float side, bool retreat) const {
        const auto axis = direction(threat - feet);
        const Vec3 lateral{axis.z * side, 0, -axis.x * side};
        const auto advance = axis * (retreat ? -.75F : .65F);
        for (const float length : {2.1F, 3.6F, 4.8F}) {
            for (float sign : {1.F, -1.F}) {
                for (auto heading : {lateral * sign, direction(lateral * sign + advance)}) {
                    const auto offset = heading * length;
                    if (!walkable(feet, offset) || !freePath(frame, slot, feet, offset)) continue;
                    const auto point = feet + offset;
                    if (retreat ? protectedFrom(arena, point, threat)
                                : clear(arena, point + Vec3{0, 1.65F, 0}, threat)) return point;
                }
            }
        }
        return {};
    }

    Vec3 step(Vec3 feet, unsigned& goal, unsigned slot, unsigned bias) const {
        const int cell = nearest(feet);
        if (cell < 0)
            return {};
        for (unsigned attempt = 0; attempt < distance.size(); ++attempt) {
            const auto& field = distance[goal];
            if (field[cell] > 1) {
                int chosen = cell;
                // Stable tie breaking for an entire route. Equal paths need
                // not make every teammate march around the same corner.
                const std::array offsets{-width, 1, width, -1};
                for (unsigned i = 0; i < offsets.size(); ++i) {
                    const int next = cell + offsets[(i + bias) % offsets.size()];
                    if (field[next] >= 0 && field[next] < field[chosen])
                        chosen = next;
                }
                // Look through a second straight grid edge, keeping corners on their centreline.
                const int ahead = chosen + (chosen - cell);
                if (ahead >= 0 && ahead < static_cast<int>(open.size()) && field[ahead] >= 0 &&
                    field[ahead] < field[chosen])
                    chosen = ahead;
                return position(chosen) - feet;
            }
            goal = goal < 2 ? 2 + (slot / 2 + bias) % 2 : 1 - slot % 2;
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
std::size_t MatchBots::navigationBytes() const {
    std::size_t bytes = sizeof(Navigation) - sizeof(nav_->levels) + nav_->levels.bytes() +
                        nav_->open.capacity() + nav_->panels.capacity() * sizeof(nav_->panels[0]);
    for (const auto& field : nav_->distance) bytes += field.capacity() * sizeof(int);
    return bytes;
}
MatchBots::MatchBots(const MatchArena& arena, const MatchFrame& frame, BotDifficulty difficulty, unsigned roundSeed)
    : arena_(arena), frame_(frame), difficulty_(difficulty), roundSeed_(roundSeed) {
    for (unsigned i = 0; i < frame.rules.teamSize * 2; ++i) bots_[i].goal = firstGoal(i);
    nav_ = std::make_unique<Navigation>(arena_.world(), frame_);
}
PrivateMatch::~PrivateMatch() = default;
void PrivateMatch::ready() {
    if (frame_.phase == MatchPhase::Waiting)
        frame_.phase = MatchPhase::Playing;
}
void MatchBots::fillInputs(std::span<MatchInput> inputs, std::uint16_t humanSeats) {
    for (unsigned slot = 0; slot < inputs.size(); ++slot) {
        if (humanSeats & (1U << slot)) continue;
        auto command = botInput(slot, humanSeats);
        sanitizeMatchCommand(command);
        command.tick = frame_.tick + 1;
        inputs[slot] = {command, frame_.tick};
    }
}

player::PlayerInputCommand MatchBots::botInput(unsigned slot, std::uint16_t humanSeats) {
    player::PlayerInputCommand input{};
    auto& bot = bots_[slot];
    const auto& self = frame_.players[slot];
    const auto tick = frame_.tick;
    if (self.health.eliminated)
        return input;
    // A seat can return from a human without a respawn. Discard its old
    // target, burst and route commitments before making a fresh observation.
    if (bot.life != self.spawnTick || tick > bot.previousInput + 1) {
        bot = {};
        nav_->levels.reset(slot);
        bot.life = self.spawnTick;
        bot.goal = variation(slot, bot.life ^ roundSeed_, 17) % 3 == 0 ? 2 + slot % 2 : firstGoal(slot);
    }
    bot.previousInput = tick;
    const auto tuning = profile(difficulty_);
    const auto& motion = self.movement;
    const auto feet = motion.position, origin = eye(self);
    const auto forward = player::viewVectors(self.view).forward;
    const auto lifeSeed = bot.life ^ (roundSeed_ * 0x9e3779b9U);
    const auto [visibleTorso, tracking, pressured] = observe(slot, lifeSeed, origin, forward);
    const auto age = tick - bot.acquired;
    const auto unseen = tick - bot.confirmed;
    const bool searching = !tracking && bot.remembers;
    const float phase = searching ? static_cast<float>(unseen) / tuning.memory : 0.F;
    const float lead = std::min(phase * 3.F, (1.F - phase) * 1.5F);
    const auto toward = bot.lastSeen + bot.searchOffset * lead - origin;
    const float range = horizontal(toward);
    const auto speed = horizontal(motion.velocity);
    const bool grounded = motion.mode == movement::MovementMode::Grounded;
    // A glimpse shorter than the perception delay cannot steer or trigger
    // a defensive slide. A reload or badly wounded player can break contact.
    const bool low = self.weapon.ammoInMagazine <= 5;
    const bool hurt = self.health.health <= self.health.maxHealth * .48F;
    // Keep route selection on the same perception clock as aim and search.
    const auto known = tracking || searching ? std::optional{bot.lastSeen - Vec3{0, 1.27F, 0}} : std::nullopt;
    // Let a newly spawned wing scan its lane before taking an optional detour.
    const bool patrolReady = tick - bot.life >= tuning.reaction + 2 * tuning.scan;
    const auto drive = nav_->levels.step(slot, frame_, humanSeats, bot.goal, known,
                                         low || hurt || self.weapon.reloading, tick < bot.nextManeuver,
                                         patrolReady);
    const auto route = drive ? drive->gaze :
                       nav_->step(feet, bot.goal, slot, variation(slot, lifeSeed, bot.nextRoute) % 4);
    const auto routeDir = direction(route);
    const bool team = frame_.rules.teamSize > 1;
    const auto previousPartner = bot.partner;
    const auto previousLife = bot.partnerLife;
    const bool coordinate = !drive && team && grounded && tick >= bot.coverUntil && !self.weapon.reloading &&
                            !low && !hurt && (tracking || searching);
    const bool plan = coordinate && tracking && tick % maxMatchPlayers == slot;
    if (plan) {
        bot.partner = nav_->partnerFor(arena_, frame_, slot, bot.lastSeen);
        if (bot.partner < maxMatchPlayers) bot.partnerLife = frame_.players[bot.partner].spawnTick;
    } else if (bot.partner < maxMatchPlayers) {
        const auto& ally = frame_.players[bot.partner];
        if (!coordinate || ally.health.eliminated || ally.spawnTick != bot.partnerLife ||
            (bot.wing && !nav_->covers(arena_, frame_, bot.partner, bot.lastSeen)))
            bot.partner = maxMatchPlayers;
    }
    const auto* partner = bot.partner < maxMatchPlayers ? &frame_.players[bot.partner] : nullptr;
    const bool coveringReload = partner && partner->weapon.reloading;
    const auto sideBias = bot.side ? bot.side : (variation(slot, lifeSeed, bot.seen) & 1 ? 1.F : -1.F);
    if (!drive && grounded && tracking && tick >= bot.nextCover && tick >= bot.coverUntil &&
        (self.weapon.reloading || low || hurt || (pressured && !coveringReload))) {
        bot.nextCover = tick + 110 + variation(slot, lifeSeed, tick) % 58;
        if (const auto shelter = nav_->positionFor(arena_, frame_, slot, feet, bot.lastSeen, sideBias, true)) {
            bot.cover = *shelter;
            bot.coverUntil = tick + 74;
            bot.reloadBy = tick + 52;
            bot.flankUntil = 0;
        }
    }
    // Keep a selected retreat throughout the magazine change, even after
    // the opponent disappears. Never query its current position to exit.
    if (tick < bot.coverUntil && self.weapon.reloading)
        bot.coverUntil = std::max(bot.coverUntil, tick + 10);
    const bool withdrawing = tick < bot.coverUntil && grounded;
    const bool tucked = withdrawing && horizontal(bot.cover - feet) < .38F &&
                        (self.weapon.reloading || protectedFrom(arena_, feet, bot.lastSeen));
    const bool exiting = bot.coverUntil && tick == bot.coverUntil;
    const bool screened = tracking && allyInLane(frame_, slot, origin, forward, range);

    // A human covering the lane takes precedence regardless of seat order.
    // Between bots the lower seat stays put. Both read the same frame.
    const bool supported = partner && !withdrawing && !coveringReload &&
                           (slot > bot.partner || (humanSeats & (1U << bot.partner))) &&
                           partner->weapon.ammoInMagazine > 5 &&
                           partner->health.health > partner->health.maxHealth * .48F;
    const bool changedPartner = previousPartner != bot.partner || previousLife != bot.partnerLife;
    if (bot.wing && (changedPartner || !supported)) {
        bot.wing = false;
        bot.flankUntil = 0;
        bot.nextWing = tick;
        // Avoid immediately continuing a cancelled push as a solo flank.
        if (searching) bot.nextFlank = bot.confirmed + tuning.memory;
    }
    updateFlank(slot, plan, supported, range);
    if (!drive && !bot.wing && !withdrawing && grounded && !self.weapon.reloading &&
        (exiting || ((searching || screened) && tick >= bot.nextFlank))) {
        bot.nextFlank = tick + 90;
        if (const auto angle = nav_->positionFor(arena_, frame_, slot, feet, bot.lastSeen, sideBias, false)) {
            bot.flank = *angle;
            // A search ends even when the last sidestep was chosen late.
            // Returning from cover is an independent, committed maneuver.
            bot.flankUntil = searching ? std::min(tick + 55, bot.confirmed + tuning.memory) : tick + 55;
        }
    }
    const bool flanking = tick < bot.flankUntil && !withdrawing && (bot.wing || !tracking || screened);
    const bool transit = !tracking && !searching && !withdrawing && !flanking;
    Vec3 desired = routeDir * tuning.pace;
    if (tracking) {
        if (tick >= bot.nextStrafe) {
            const auto seed = variation(slot, lifeSeed, tick);
            bot.side = seed & 1 ? 1.F : -1.F;
            bot.strafeUntil = tick + 45 + seed % 33;
            bot.nextStrafe = bot.strafeUntil + 20 + (seed >> 8) % 35;
        }
        const auto heading = direction(toward);
        const auto stride = .72F + .28F * (variation(slot, lifeSeed, bot.strafeUntil) % 8) / 7.F;
        const float side = tick < bot.strafeUntil ? bot.side * tuning.strafe * stride : 0.F;
        desired = Vec3{heading.z, 0, -heading.x} * side;
        // Keep the supporting gun on its lane while the partner moves or
        // reloads. A short outward strafe opens the angle without chasing.
        if (partner && !flanking) {
            const auto relative = partner->movement.position - feet;
            if (dot(desired, relative) > 0.F) desired = desired * -1.F;
            if (horizontal(relative) > 5.F) desired = desired * .4F;
            if (!nav_->walkable(feet, desired * 2.F)) desired = {};
        }
        if (range > 15.F) desired = desired + heading * .48F;
        if (range < 4.F) desired = desired - heading * .24F;
    } else if (searching) {
        desired = range < 2.F ? Vec3{} : direction(toward) * .5F;
    }
    if (flanking) {
        const auto offset = bot.flank - feet;
        desired = direction(offset) * std::min(tuning.pace, horizontal(offset));
    }
    if (withdrawing) desired = tucked ? Vec3{} : direction(bot.cover - feet) * tuning.pace;
    if (drive) desired = drive->wish;

    // A vanished contact can leave the search heading straight into cover.
    // Break out sideways using static geometry and the last confirmed bearing.
    if (!drive && searching && grounded && !withdrawing && !flanking && speed < .25F &&
        horizontal(bot.wish) > .34F && horizontal(desired) > .3F && unseen >= 10) {
        const auto axis = direction(desired);
        const Vec3 right{axis.z, 0, -axis.x};
        for (const float side : {sideBias, -sideBias}) {
            const auto offset = (right * side - axis * .25F) * 1.5F;
            if (!nav_->walkable(feet, offset) || !nav_->freePath(frame_, slot, feet, offset)) continue;
            bot.flank = feet + offset;
            bot.flankUntil = std::min(tick + 24, bot.confirmed + tuning.memory);
            desired = direction(offset) * .65F;
            break;
        }
    }

    // Give way before two capsules meet. Prefer an open shoulder on a
    // shared approach, brake in a narrow passage, and leave traversal alone.
    bool yielding = false;
    if (team && grounded && tick >= bot.commitUntil && !tucked &&
        (!drive || (!drive->jumpHeld && std::abs(feet.y) < .1F))) {
        for (unsigned i = slot % 2; i < frame_.rules.teamSize * 2; i += 2) {
            const auto& ally = frame_.players[i];
            if (i == slot || ally.health.eliminated) continue;
            const auto delta = ally.movement.position - feet;
            if (std::abs(delta.y) > 1.8F || horizontal(delta) > 1.65F || dot(delta, desired) <= 0.F) continue;
            yielding = true;
            const auto axis = direction(delta);
            desired = desired - axis * dot(desired, axis);
            const Vec3 right{axis.z, 0, -axis.x};
            if (horizontal(desired) < .24F && nav_->walkable(feet, right * 1.25F))
                desired = right * .48F;
            break;
        }
    }
    const bool sprint = transit && !yielding && tick - bot.life >= 24 && !self.weapon.reloading &&
        self.weapon.ammoInMagazine >= 8 && dot(forward, routeDir) > .86F && horizontal(route) > 1.55F;

    // A tall wall isn't a jump cue. Replan instead of repeatedly jumping
    // against it. Only a clear upper ray or runnable panel permits takeoff.
    bot.blockedTicks = !drive && transit && grounded && speed < .6F && (yielding || horizontal(bot.wish) > .6F)
        ? bot.blockedTicks + 1 : 0;
    if (bot.blockedTicks >= 24 && tick >= bot.nextRoute) {
        bot.nextRoute = tick + 90;
        bot.goal = bot.goal < 2 ? 2 + variation(slot, lifeSeed, tick) % 2 : 1 - slot % 2;
        bot.blockedTicks = 0;
    }
    if (!drive && grounded && transit && !yielding && !self.weapon.reloading && self.weapon.ammoInMagazine >= 8 &&
        speed > 3.6F && tick >= bot.nextManeuver) {
        const auto wall = nav_->wallApproach(feet, motion.velocity, routeDir, bot.goal);
        const bool wallRun = horizontal(wall) > .5F;
        const auto takeoff = wallRun ? wall : nav_->shortcut(arena_, feet, motion.velocity, bot.goal);
        if (wallRun && dot(direction(motion.velocity), wall) < .98F) {
            // Correct the approach while the feet still have traction. Air
            // control alone cannot undo a running start away from a wall.
            desired = wall;
        } else if (horizontal(takeoff) > .5F) {
            input.jumpPressed = input.jumpHeld = true;
            bot.committed = takeoff;
            bot.commitUntil = tick + 42;
        } else if (tick - bot.life >= 48 && speed > 5.F && motion.slideCooldownRemaining <= 0.F && sprint &&
                   dot(direction(motion.velocity), routeDir) > .96F &&
                   nav_->runway(feet, direction(motion.velocity), bot.goal)) {
            input.slidePressed = input.slideHeld = true;
            bot.committed = direction(motion.velocity);
            bot.commitUntil = tick + 18;
        }
        if (input.jumpPressed || input.slidePressed)
            bot.nextManeuver = bot.commitUntil + 54;
    }
    if (tick < bot.commitUntil && (transit || !grounded)) {
        desired = bot.committed;
        input.slideHeld = input.slidePressed || motion.mode == movement::MovementMode::Sliding;
        input.jumpHeld = input.jumpPressed || motion.mode == movement::MovementMode::Airborne;
    }
    if (motion.mode == movement::MovementMode::WallRunning) desired = motion.wallRunTangent;

    // Rate-limit the world-space stick, including when a turn crosses +/-180.
    const auto change = desired - bot.wish;
    const auto delta = horizontal(change);
    if (drive) {
        bot.wish = desired;
        input.jumpPressed = drive->jumpPressed;
        input.jumpHeld = drive->jumpHeld;
    } else if (delta > .055F) bot.wish = bot.wish + change * (.055F / delta);
    else bot.wish = desired;
    const bool steer = drive && (!tracking || drive->jumpHeld || horizontal(drive->wish) < .01F);
    const bool scanStairs = !patrolReady && !known && grounded && !input.jumpHeld &&
                            nav_->levels.uphill(feet, direction(forward));
    const auto aim = scanStairs ? forward : steer ? drive->gaze : tracking ? bot.aimPoint - origin :
                     searching || withdrawing || flanking ? toward : bot.wish;
    float desiredYaw = horizontal(aim) > .01F ? std::atan2(aim.x, aim.z) * degrees : self.view.yawDegrees;
    float desiredPitch = !steer && (tracking || searching) ? std::atan2(aim.y, horizontal(aim)) * degrees : 0.F;
    if (!steer && tracking) {
        const auto noise = variation(slot, lifeSeed, bot.acquired + age / 14);
        const float width = tuning.spread * (1.F + 6.F / std::max(range, 4.F)) * (pressured ? 1.18F : 1.F);
        desiredYaw += (static_cast<float>(noise & 1023U) / 511.5F - 1.F) * width;
        desiredPitch += (static_cast<float>((noise >> 10) & 1023U) / 511.5F - 1.F) * width * .72F;
    } else if (!steer && searching) {
        // Check the likely exit first, then sweep back across the last sighting.
        desiredYaw += bot.searchSide * 14.F * phase * std::sin(phase * 2.F * std::numbers::pi_v<float>);
    }
    const float yawError = std::remainder(self.view.yawDegrees - desiredYaw, 360.F);
    const float pitchError = desiredPitch - self.view.pitchDegrees;
    const float gain = steer ? 1.F : tuning.aimGain * (tracking && pressured ? .84F : 1.F);
    input.look = {std::clamp(yawError * gain, -tuning.turn, tuning.turn),
                  std::clamp(pitchError * gain, -tuning.turn * .7F, tuning.turn * .7F)};
    auto view = self.view;
    player::applyLook(view, input.look);
    const auto basis = player::viewVectors(view);
    input.move = {dot(bot.wish, basis.horizontalRight), dot(bot.wish, basis.horizontalForward)};
    // Keep moving toward cover without slowing to ADS. A wounded bot can
    // still return unaimed fire while the same visible target is in its sights.
    const bool canEngage = !steer && tracking && grounded && !input.slidePressed && !screened && !tucked;
    input.adsHeld = canEngage && !withdrawing && !self.weapon.reloading;
    input.sprintHeld = drive ? drive->sprint && !yielding && !tracking && !self.weapon.reloading && tick - bot.life >= 24
                             : sprint && !input.slideHeld;
    const bool reloadWindow = withdrawing ? tucked || tick >= bot.reloadBy : !tracking;
    input.reloadPressed = !self.weapon.reloading && ((self.weapon.ammoInMagazine == 0 && !withdrawing) ||
                          (reloadWindow && self.weapon.ammoInMagazine < 8));
    const float error = std::max(std::abs(yawError), std::abs(pitchError));
    if (tracking && tick < bot.burstUntil && error > 5.5F)
        bot.settleUntil = std::max(bot.settleUntil, tick + tuning.scan);
    const bool deliberate = pressured || range > 20.F;
    if (canEngage && self.weapon.ammoInMagazine && !self.weapon.reloading && !input.reloadPressed &&
        tick >= bot.settleUntil && (tick < bot.burstUntil || tick >= bot.nextBurst) &&
        error < (deliberate ? 2.6F : 3.2F)) {
        // The current line of sight can veto a shot, never steer it.
        const auto now = visibleTorso - origin;
        const auto distance = novacore::math::length(now);
        input.fireHeld = dot(now, basis.forward) > .94F * distance &&
                         !allyInLane(frame_, slot, origin, basis.forward, distance) &&
                         clear(arena_, origin, origin + basis.forward * distance);
        if (input.fireHeld && tick >= bot.nextBurst) {
            const auto seed = variation(slot, lifeSeed, tick + 73);
            const auto length = tuning.burst - 4 + seed % 9;
            bot.burstUntil = tick + (deliberate ? 2 * length / 3 : length);
            bot.nextBurst = bot.burstUntil + tuning.pause - 5 + (seed >> 8) % 13 + (deliberate ? tuning.scan : 0);
        }
    }
    return input;
}

MatchBots::Perception MatchBots::observe(unsigned slot, unsigned lifeSeed, Vec3 origin, Vec3 forward) {
    auto& bot = bots_[slot];
    const auto& self = frame_.players[slot];
    const auto tick = frame_.tick;
    const auto tuning = profile(difficulty_);
    // Flinch once per exchange, even when several pellets or consecutive
    // shots land. Pressure carries no information about the attacker.
    if (self.health.health < bot.previousHealth) {
        if (tick >= bot.pressureUntil) bot.settleUntil = tick + tuning.scan;
        bot.pressureUntil = tick + tuning.pressure;
    }
    bot.previousHealth = self.health.health;
    const bool pressured = tick < bot.pressureUntil;

    // Check the current line of sight every tick, including between scans.
    // Only the slower scans can acquire a target or correct the aim.
    const bool scan = tick % tuning.scan == slot % tuning.scan;
    int target = -1;
    float closest = 58.F;
    Vec3 visibleTorso{};
    for (unsigned i = 1 - slot % 2; i < 2 * frame_.rules.teamSize; i += 2) {
        const bool current = static_cast<int>(i) == bot.target;
        if (!scan && !current) continue;
        const auto& opponent = frame_.players[i];
        if (opponent.health.eliminated) continue;
        const auto torso = eye(opponent) - Vec3{0, .38F, 0};
        const auto offset = torso - origin;
        const float distance = novacore::math::length(offset);
        const float priority = distance * (current ? .8F : 1.F);
        if (distance < .01F || distance > 58.F || priority >= closest ||
            dot(offset, forward) < tuning.minimumCosine * distance || !clear(arena_, origin, torso)) continue;
        target = static_cast<int>(i);
        closest = priority;
        visibleTorso = torso;
    }
    const bool changed = target != bot.target ||
                         (target >= 0 && frame_.players[target].spawnTick != bot.targetLife);
    if (changed) {
        // Freeze one short, unobstructed continuation of the last observed
        // motion. A brief glimpse of another player must not replace it.
        if (bot.remembers && bot.target >= 0 && bot.seen == bot.confirmed) {
            const auto travel = bot.observedStep * (.3F * tuning.memory);
            const auto offset = travel * (2.F / std::max(2.F, horizontal(travel)));
            bot.searchOffset = clear(arena_, bot.lastSeen, bot.lastSeen + offset) ? offset : Vec3{};
            const auto heading = direction(bot.lastSeen - origin);
            const float lateral = heading.z * offset.x - heading.x * offset.z;
            bot.searchSide = std::abs(lateral) < .1F ? (variation(slot, lifeSeed, bot.confirmed) & 1 ? 1.F : -1.F)
                                                      : std::copysign(1.F, lateral);
        }
        bot.target = scan ? target : -1;
        bot.nextBurst = bot.burstUntil = tick;
        bot.observedStep = {};
        if (bot.target >= 0) {
            bot.acquired = tick;
            bot.targetLife = frame_.players[target].spawnTick;
        }
    }
    const bool engaged = bot.target >= 0;
    const auto age = tick - bot.acquired;
    const auto reaction = tuning.reaction + variation(slot, lifeSeed, bot.acquired) % 7;
    if (scan && engaged) {
        bot.aimPoint = visibleTorso;
        if (!changed) {
            const auto elapsed = std::max(1U, tick - bot.seen);
            auto step = (visibleTorso - bot.observed) * (1.F / elapsed);
            step.y = 0;
            const float speed = horizontal(step);
            if (speed < .28F && elapsed <= tuning.scan) {
                // A reversal invalidates the old lead. Wait until the next
                // observation before committing another shot.
                const float previousSpeed = horizontal(bot.observedStep);
                if (speed > .015F && previousSpeed > .015F &&
                    dot(step, bot.observedStep) < -.35F * speed * previousSpeed) {
                    bot.observedStep = {};
                    if (age >= reaction) bot.settleUntil = tick + tuning.scan;
                }
                bot.observedStep = bot.observedStep * .42F + step * .58F;
                const auto correction = step * ((tuning.correction - 1.F) * elapsed) +
                                        bot.observedStep * tuning.leadTicks;
                if (horizontal(correction) > .005F && clear(arena_, origin, visibleTorso + correction))
                    bot.aimPoint = visibleTorso + correction;
            } else bot.observedStep = {};
        }
        bot.observed = visibleTorso;
        bot.seen = tick;
    }
    const bool tracking = engaged && bot.seen - bot.acquired >= reaction;
    if (tracking) {
        bot.remembers = true;
        bot.lastSeen = bot.observed;
        bot.confirmed = bot.seen;
    }
    if (tick - bot.confirmed >= tuning.memory) bot.remembers = false;
    return {visibleTorso, tracking, pressured};
}

void MatchBots::updateFlank(unsigned slot, bool plan, bool supported, float range) {
    auto& bot = bots_[slot];
    const auto tick = frame_.tick;
    if (bot.wing && (tick >= bot.flankUntil || horizontal(bot.wingThreat - bot.lastSeen) > 4.F)) {
        bot.wing = false;
        bot.flankUntil = 0;
    }
    if (plan && supported && !bot.wing && tick >= bot.nextWing && range > 5.F) {
        const auto feet = frame_.players[slot].movement.position;
        const auto support = frame_.players[bot.partner].movement.position;
        const auto axis = direction(bot.lastSeen - support);
        const float gap = std::abs(dot(feet - support, Vec3{axis.z, 0, -axis.x}));
        bot.nextWing = tick + 36;
        if (gap < 4.5F) {
            if (const auto point = nav_->wingPosition(arena_, frame_, slot, feet, support, bot.lastSeen)) {
                bot.wing = true;
                bot.wingThreat = bot.lastSeen;
                bot.flank = *point;
                bot.flankUntil = tick + 122;
                bot.nextWing = tick + 156;
            }
        }
    }
}

void PrivateMatch::tick(player::PlayerInputCommand input, std::uint32_t viewedTick,
                        dev::GreyboxCollisionResult* sweep) {
    if (frame_.phase != MatchPhase::Playing)
        return;
    std::array<MatchInput, maxMatchPlayers> inputs{};
    const unsigned count = 2 * frame_.rules.teamSize;
    sanitizeMatchCommand(input);
    input.tick = frame_.tick + 1;
    inputs[0] = {input, viewedTick};
    bots_->fillInputs(std::span(inputs).first(count), 1U);
    advanceMatch(arena_, frame_, std::span(inputs).first(count), sweep);
}
} // namespace nemisis::net
