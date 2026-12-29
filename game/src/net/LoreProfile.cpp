#include "nemisis/net/LoreProfile.hpp"
#include "nemisis/net/AureliaDuel.hpp"

#include "nemisis/dev/DevTargetRange.hpp"
#include "nemisis/net/FacilityMatch.hpp"
#include "nemisis/player/PlayerCameraRig.hpp"
#include "nemisis/player/PlayerView.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <iostream>
#include <numbers>
#include <stdexcept>
#include <string>
#include <thread>

namespace nemisis::net {
namespace {
using novacore::math::Vec3;
constexpr float pi = std::numbers::pi_v<float>;

bool helionDuel(const MatchRules& rules) {
    return rules.map == MatchMap::Helion && rules.mode == MatchMode::Duel && rules.teamSize == 1;
}

bool aureliaDuel(const MatchRules& rules) {
    return rules.map == MatchMap::Aurelia && rules.mode == MatchMode::Duel && rules.teamSize == 1;
}

Vec3 mercatoDestination(Vec3 feet, unsigned slot, std::uint32_t tick) {
    // Pass the vendor on the west and the loggia pillar on the north.
    // Gate on actual feet so a delayed first input cannot skip the opening.
    if (!slot && feet.z < -5.8F) return {2.7F, 0, -4.1F};
    if (slot && feet.x > 9.8F) return {8.6F, 0, -6.1F};
    // Opposite arcs in the open aisle between the counter and the fountain.
    // The paths stay inside the gates above even with delayed snapshots.
    const float angle = static_cast<float>(tick % 156) * (2 * pi / 156) + (slot ? pi : 0);
    return {(slot ? 8.1F : 3.5F) + 1.15F * std::cos(angle), 0, -3.8F + 1.6F * std::sin(angle)};
}

bool helionSquads(const MatchRules& rules) {
    return rules.map == MatchMap::Helion && rules.mode == MatchMode::TeamDeathmatch && rules.teamSize == 6;
}

Vec3 profileDestination(Vec3 feet, unsigned slot, std::uint32_t tick, bool squads) {
    // Exit the customs hall and transit building through their northern doors.
    // Staying on the door axes also clears the planter west of the north apron.
    const bool west = (slot % 2) == 0;
    if (feet.z < 24.0F) return {west ? -14.0F : 17.0F, 0, 25.0F};
    const float seat = static_cast<float>(slot / 2);
    const float angle = static_cast<float>(tick % 180) * (2 * pi / 180) + (west ? 0 : pi) + seat;
    return {(west ? -5.0F : 5.0F) + 2 * std::cos(angle), 0,
            squads ? 25.5F + 1.2F * seat + 0.7F * std::sin(angle) : 27.0F + 2 * std::sin(angle)};
}

struct RouteSamples {
    unsigned samples = 0, moving = 0, visible = 0, movingVisible = 0;
    std::uint32_t firstTick = 0, lastTick = 0;
    std::uint32_t beforeWindowTick = 0, afterWindowTick = 0, maxGap = 0;
    float distance = 0;
    Vec3 lastFeet{};

    void observe(const MatchFrame& frame, unsigned slot, const dev::GreyboxWorld& world) {
        if (frame.tick < 120) {
            beforeWindowTick = frame.tick;
            return;
        }
        if (frame.tick >= 480) {
            if (!afterWindowTick) afterWindowTick = frame.tick;
            return;
        }
        if (frame.tick == lastTick) return;
        const auto& self = frame.players[slot];
        const auto& opponent = frame.players[slot ^ 1U];
        const auto& state = self.movement;
        if (samples) {
            distance += novacore::math::length(state.position - lastFeet);
            maxGap = std::max(maxGap, frame.tick - lastTick);
        }
        else firstTick = frame.tick;
        lastFeet = state.position;
        lastTick = frame.tick;
        ++samples;
        const bool inMotion = std::hypot(state.velocity.x, state.velocity.z) >= 1.0F;
        if (inMotion) ++moving;

        weapons::ShotTraceResult ray{};
        ray.origin = player::gameplayEyePosition(state.position, state.mode, state.crouchFraction);
        const auto toTorso = opponent.movement.position + Vec3{0, 1.25F, 0} - ray.origin;
        ray.rangeMeters = novacore::math::length(toTorso);
        if (ray.rangeMeters <= 0 || opponent.health.eliminated) return;
        ray.direction = toTorso * (1.0F / ray.rangeMeters);
        const auto forward = player::viewVectors(self.view).forward;
        const float facing = forward.x * ray.direction.x + forward.y * ray.direction.y + forward.z * ray.direction.z;
        if (facing < 0.8660254F) return; // Torso within 30 degrees of the look direction.
        if (dev::traceDevRangeShot({}, ray, world.primitives).distanceMeters < ray.rangeMeters - 0.001F) return;
        ++visible;
        if (inMotion) ++movingVisible;
    }
};
} // namespace

void requireLoreProfile(const MatchRules& rules, bool combat) {
    if (helionDuel(rules) || (!combat && (aureliaDuel(rules) || helionSquads(rules)))) return;
    const auto size = std::to_string(rules.teamSize);
    throw std::invalid_argument(std::string(combat ? "Unsupported combat profile: " : "Unsupported match profile: ") +
        std::string(matchMapName(rules.map)) + (rules.mode == MatchMode::Duel ? " duel " : " tdm ") +
        size + "v" + size + (combat ? ". Expected Helion duel." : ". Expected Aurelia duel, Helion duel or Helion TDM 6v6."));
}

player::PlayerInputCommand loreProfileInput(const MatchFrame& frame, unsigned slot) {
    player::PlayerInputCommand input;
    const bool squads = helionSquads(frame.rules);
    const bool mercato = aureliaDuel(frame.rules);
    if (frame.phase != MatchPhase::Playing || slot >= frame.rules.teamSize * 2 ||
        (!mercato && !squads && !helionDuel(frame.rules)))
        return input;
    const auto& self = frame.players[slot];
    if (squads)
        return loreCombatViewInput(frame, slot, self, frame.players[slot ^ 1U].movement.position);
    const auto feet = self.movement.position;
    const auto& target = frame.players[slot ^ 1U];
    const auto opponent = target.movement.position;
    const float desiredYaw = std::atan2(opponent.x - feet.x, opponent.z - feet.z) * (180 / pi);
    // The authoritative view can be two or more commands old between snapshots.
    // A damped update keeps both camera directions stable across that feedback delay.
    input.look.x = std::clamp(std::remainder(self.view.yawDegrees - desiredYaw, 360.0F) * 0.22F, -5.0F, 5.0F);
    input.look.y = std::clamp((-2.0F - self.view.pitchDegrees) * 0.22F, -2.0F, 2.0F);
    auto view = self.view;
    player::applyLook(view, input.look);
    const auto basis = player::viewVectors(view);
    const auto travel = (mercato ? mercatoDestination(feet, slot, frame.tick)
                                 : profileDestination(feet, slot, frame.tick, squads)) - feet;
    const float scale = 1.0F / std::max(0.8F, std::hypot(travel.x, travel.z));
    input.move = {(travel.x * basis.horizontalRight.x + travel.z * basis.horizontalRight.z) * scale,
                  (travel.x * basis.horizontalForward.x + travel.z * basis.horizontalForward.z) * scale};
    input.tacticalSprintHeld = mercato ? (!slot && feet.z < -5.8F) : feet.z < 24.0F;
    input.sprintHeld = input.tacticalSprintHeld;
    return input;
}

player::PlayerInputCommand loreCombatInput(const MatchFrame& frame, unsigned slot) {
    if (slot >= frame.players.size()) return {};
    return loreCombatViewInput(frame, slot, frame.players[slot], frame.players[slot ^ 1U].movement.position);
}

player::PlayerInputCommand loreCombatViewInput(const MatchFrame& frame, unsigned slot,
                                              const Duelist& self, Vec3 targetPosition, bool exerciseRespawn) {
    const bool squads = helionSquads(frame.rules);
    if (frame.phase != MatchPhase::Playing || slot >= frame.rules.teamSize * 2 || (!squads && !helionDuel(frame.rules)))
        return {};

    const auto& target = frame.players[slot ^ 1U];
    const auto& movement = self.movement;
    const auto feet = movement.position;
    const bool onApron = feet.z >= 24.0F;
    const float wave = std::cos(static_cast<float>(frame.tick % 180) * (2 * pi / 180));
    const Vec3 destination = onApron && !squads
        ? Vec3{(slot == 0 ? -1.0F : 1.0F) * (5.0F + 1.7F * wave), 0, 27.0F}
        : profileDestination(feet, slot, frame.tick, squads);
    const auto travel = destination - feet;
    const auto eye = player::gameplayEyePosition(movement.position, movement.mode, movement.crouchFraction);
    // Clear the actual door before turning across the hall. Timing the transition by
    // host tick could leave a delayed client firing into the wall for a full magazine.
    const auto targetTorso = squads
        ? player::gameplayEyePosition(targetPosition, target.movement.mode, target.movement.crouchFraction) - Vec3{0, 0.35F, 0}
        : targetPosition + Vec3{0, 1.12F, 0};
    const auto facing = onApron ? targetTorso - eye : travel;
    const float desiredYaw = std::atan2(facing.x, facing.z) * (180 / pi);
    const float desiredPitch = onApron ? std::atan2(facing.y, std::hypot(facing.x, facing.z)) * (180 / pi) : 0;
    const float yawError = std::remainder(self.view.yawDegrees - desiredYaw, 360.0F);
    const float pitchError = desiredPitch - self.view.pitchDegrees;
    player::PlayerInputCommand input;
    input.look.x = std::clamp(yawError * 0.45F, -6.0F, 6.0F);
    input.look.y = std::clamp(pitchError * 0.45F, -3.0F, 3.0F);
    auto view = self.view;
    player::applyLook(view, input.look);
    const auto basis = player::viewVectors(view);
    const float scale = (onApron ? 0.65F : 1.0F) / std::max(0.5F, std::hypot(travel.x, travel.z));
    input.move = {(travel.x * basis.horizontalRight.x + travel.z * basis.horizontalRight.z) * scale,
                  (travel.x * basis.horizontalForward.x + travel.z * basis.horizontalForward.z) * scale};
    input.sprintHeld = input.tacticalSprintHeld = !onApron;
    input.adsHeld = onApron;
    input.reloadPressed = self.weapon.ammoInMagazine == 0;
    if (squads) {
        const auto cycle = (frame.tick + slot * 11) % 108;
        input.crouchHeld = onApron && cycle >= 64 && cycle < 84;
        input.adsHeld = onApron && cycle < 44;
        input.reloadPressed = self.weapon.ammoInMagazine < 8;
        input.fireHeld = onApron && targetPosition.z >= 24.0F && frame.tick >= 210 &&
            cycle >= 8 && cycle < 29 && !target.health.eliminated;
        return input;
    }
    if (!onApron || targetPosition.z < 24.0F || target.health.eliminated ||
        std::abs(yawError) > 2.0F || std::abs(pitchError) > 1.5F) return input;

    // Alternate bursts so each perspective sees incoming fire separately from its own.
    // Stop each burst after its first confirmed impact where snapshots permit; leave both actors alive.
    constexpr std::array<unsigned, 3> openingTicks{240, 357, 476};
    for (unsigned burst = 0; burst < openingTicks.size(); ++burst) {
        const auto start = openingTicks[burst] + slot * 40;
        if (frame.tick >= start && frame.tick < start + 22) {
            input.fireHeld = self.hits <= burst && !target.health.eliminated && target.health.health > 55.0F;
            break;
        }
    }
    if (exerciseRespawn) {
        if (slot == 1 && frame.tick >= 280 && self.hits == 0)
            input.fireHeld = true;
        if (slot == 0 && frame.tick >= 400)
            input.fireHeld = target.hits > 0 && target.spawnTick == 0;
    }
    return input;
}

namespace {
enum class ProfileRun { Movement, Combat, Aurelia };

int runLoreBot(novacore::net::DatagramEndpoint remote, ProfileRun run) {
    using namespace std::chrono_literals;
    using Clock = std::chrono::steady_clock;
    FacilityMatchClient client(remote);
    const bool combat = run == ProfileRun::Combat;
    const bool crossing = run == ProfileRun::Aurelia;
    AureliaDuel duel;
    RouteSamples route;
    auto next = Clock::now();
    auto deadline = next + 300s;
    bool announced = false;
    bool playing = false;
    std::uint32_t observedTick = 0;
    while (Clock::now() < deadline) {
        const auto& observed = client.authoritative();
        const auto slot = client.slot();
        // A slow host can trail wall time. Avoid steering from stale snapshots
        // while keeping two snapshot intervals of input available for resend.
        const bool polling = !combat && aureliaDuel(observed.rules) &&
            observed.phase == MatchPhase::Playing && client.pendingInputs() >= 4;
        if (polling) {
            client.tick(std::nullopt);
        } else if (crossing) {
            // Polls must not consume a single-tick trigger press while waiting for acknowledgements.
            client.tick(duel.next(observed, slot, client.predicted()));
        } else if (combat || helionSquads(observed.rules)) {
            client.tick(loreCombatViewInput(observed, slot, client.predicted(), observed.players[slot ^ 1U].movement.position));
        } else {
            client.tick(loreProfileInput(observed, slot));
        }
        const auto& frame = client.authoritative();
        if (const auto* world = client.negotiatedWorld()) {
            if (crossing && !aureliaDuel(frame.rules))
                throw std::invalid_argument("Aurelia peer needs an Aurelia duel");
            requireLoreProfile(frame.rules, combat);
            if (!announced) {
                std::cout << "MATCH_SLOT " << client.slot() << std::endl;
                announced = true;
            }
            if (frame.phase == MatchPhase::Waiting) {
                // A timed-out lobby can renegotiate another map at this endpoint.
                // Only the market benchmark reads exclusively confirmed poses.
                client.useAuthoritativeInput(run == ProfileRun::Movement && aureliaDuel(frame.rules));
                client.confirmMapReady();
            }
            if (frame.phase == MatchPhase::Playing) {
                if (aureliaDuel(frame.rules) && (!playing || frame.tick / 60 != observedTick / 60)) {
                    const auto& feet = frame.players[client.slot()].movement.position;
                    std::cout << "MATCH_PROFILE_POSITION slot=" << client.slot() << " tick=" << frame.tick
                              << " x=" << feet.x << " y=" << feet.y << " z=" << feet.z << '\n';
                }
                observedTick = frame.tick;
                if (!playing) deadline = Clock::now() + std::chrono::seconds(frame.rules.durationTicks / 60 + 30);
                playing = true;
                route.observe(frame, client.slot(), *world);
            }
            if (frame.phase == MatchPhase::Finished) {
                const auto ack = frame.players[client.slot()].acknowledged;
                if (helionSquads(frame.rules) || aureliaDuel(frame.rules)) printMatchResult(frame);
                if (crossing) {
                    const auto& actor = frame.players[client.slot()];
                    const auto feet = actor.movement.position;
                    std::cout << "AURELIA_DUEL slot=" << client.slot() << " tick=" << frame.tick
                              << " layout=" << frame.layoutFingerprint << " shots=" << actor.weapon.shotIndex
                              << " hits=" << actor.hits << " health=" << actor.health.health
                              << " x=" << feet.x << " z=" << feet.z << " done=" << duel.finished() << '\n';
                    return !frame.interrupted && ack && duel.finished() && actor.hits == 1 ? 0 : 3;
                }
                const auto label = combat ? "MATCH_COMBAT" : "MATCH_PROFILE";
                std::cout << label << "_ROUTE slot=" << client.slot() << " samples=" << route.samples
                          << " moving=" << route.moving << " visible=" << route.visible
                          << " moving_visible=" << route.movingVisible << " distance_m=" << route.distance
                          << " first_tick=" << route.firstTick << " last_tick=" << route.lastTick
                          << " before_window_tick=" << route.beforeWindowTick << " after_window_tick=" << route.afterWindowTick
                          << " max_snapshot_gap=" << route.maxGap
                          << '\n' << label << "_FINISH tick=" << frame.tick << " interrupted=" << frame.interrupted
                          << " ack=" << ack << std::endl;
                const bool confirmedHits = !combat || (frame.players[0].hits > 0 && frame.players[1].hits > 0);
                return !frame.interrupted && ack > 0 && confirmedHits ? 0 : 3;
            }
        }
        if (polling) {
            next = Clock::now();
            std::this_thread::sleep_for(1ms);
            continue;
        }
        next += std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(1.0 / 60));
        if (Clock::now() - next > 250ms) next = Clock::now();
        std::this_thread::sleep_until(next);
    }
    throw std::runtime_error("Headless profile bot did not finish its round");
}
} // namespace

int runLoreProfileBot(novacore::net::DatagramEndpoint remote) { return runLoreBot(remote, ProfileRun::Movement); }
int runLoreCombatBot(novacore::net::DatagramEndpoint remote) { return runLoreBot(remote, ProfileRun::Combat); }
int runAureliaDuelPeer(novacore::net::DatagramEndpoint remote) { return runLoreBot(remote, ProfileRun::Aurelia); }
} // namespace nemisis::net
