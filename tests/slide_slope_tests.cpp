#include "BuildingRunReplay.hpp"
#include "CarveReplay.hpp"
#include "FacadeContinuity.hpp"
#include "SlideContact.hpp"
#include "SlideSteering.hpp"
#include "SlideTiming.hpp"
#include "TraversalChains.hpp"
#include "WallTransitions.hpp"
#include "nemisis/dev/DevTargetRange.hpp"
#include "nemisis/movement/FacilityMotor.hpp"
#include "nemisis/player/PlayerCameraRig.hpp"
#include "nemisis/weapons/WeaponSystem.hpp"
#include "../game/src/net/MatchSimulation.hpp"
#include "novacore/core/FixedStep.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <optional>
#include <vector>

namespace {
using namespace nemisis;
constexpr float dt = 1.0F / 60.0F;
constexpr std::array intervals{.004, .011, .038, .006, .015};

bool sameMovementAndWeapon(const net::Duelist& predicted, const net::Duelist& actor) {
    const auto& p = predicted.movement;
    const auto& a = actor.movement;
    return (p.position - a.position).lengthSquared() == 0 &&
        (p.velocity - a.velocity).lengthSquared() == 0 && p.mode == a.mode &&
        p.hasDoubleJump == a.hasDoubleJump && p.groundJumpAvailable == a.groundJumpAvailable &&
        p.jumpBufferRemaining == a.jumpBufferRemaining && p.doubleJumpBufferRemaining == a.doubleJumpBufferRemaining &&
        p.coyoteTimeRemaining == a.coyoteTimeRemaining && p.holoStep.active == a.holoStep.active &&
        p.holoStep.ageSeconds == a.holoStep.ageSeconds &&
        (p.holoStep.position - a.holoStep.position).lengthSquared() == 0 &&
        (p.holoStep.velocity - a.holoStep.velocity).lengthSquared() == 0 &&
        p.hasWallRunContact == a.hasWallRunContact && p.wallRunDetachCooldownRemaining == a.wallRunDetachCooldownRemaining &&
        p.tech.wallJumpDetachTriggered == a.tech.wallJumpDetachTriggered &&
        p.tech.doubleJumpPlatformThrown == a.tech.doubleJumpPlatformThrown &&
        p.landedThisTick == a.landedThisTick && p.lastLandingSpeed == a.lastLandingSpeed &&
        p.landingRecoveryRemaining == a.landingRecoveryRemaining && p.groundedTimeSeconds == a.groundedTimeSeconds &&
        p.airborneTimeSeconds == a.airborneTimeSeconds && p.crouchFraction == a.crouchFraction &&
        p.lastHorizontalSpeed == a.lastHorizontalSpeed &&
        predicted.weapon.shotIndex == actor.weapon.shotIndex && predicted.weapon.adsAlpha == actor.weapon.adsAlpha &&
        predicted.weapon.ammoInMagazine == actor.weapon.ammoInMagazine &&
        predicted.weapon.recoilPitchOffsetDegrees == actor.weapon.recoilPitchOffsetDegrees &&
        predicted.weapon.recoilYawOffsetDegrees == actor.weapon.recoilYawOffsetDegrees &&
        predicted.weapon.fireCooldownRemaining == actor.weapon.fireCooldownRemaining;
}

bool sameRay(const weapons::ShotTraceResult& a, const weapons::ShotTraceResult& b) {
    return a.seed == b.seed && a.shotIndex == b.shotIndex && a.spreadDegrees == b.spreadDegrees &&
        (a.origin - b.origin).lengthSquared() == 0 && (a.direction - b.direction).lengthSquared() == 0;
}

struct Sample {
    float speed;
    float travel;
    bool supported;
};

Sample slide(dev::GreyboxRampDirection incline, float speed, int ticks,
             movement::MovementTuning tuning = {}, bool barrier = false) {
    dev::GreyboxWorld world{};
    world.authored = true;
    const bool flat = incline == dev::GreyboxRampDirection::None;
    world.primitives.push_back({"course", flat ? dev::GreyboxPrimitiveKind::Floor : dev::GreyboxPrimitiveKind::Ramp,
        {0, 0, 0}, {8, 2, 8}, {}, true, incline});
    if (barrier) {
        world.primitives.push_back({"end_wall", dev::GreyboxPrimitiveKind::Wall,
            {0, 2, 0.85F}, {8, 3, 0.05F}, {}, true});
    }
    const auto collision = dev::buildGreyboxPhysicsWorld(world);
    movement::MovementSystem motor(tuning);
    movement::PlayerMovementState state{};
    state.mode = movement::MovementMode::Sliding;
    state.slideTimeRemaining = tuning.slideMaxDurationSeconds;
    state.crouched = true;
    state.crouchFraction = 1.0F;
    state.position.y = flat ? 2.0F : 0.0F;
    state.velocity.z = speed;
    bool supported = true;
    for (int tick = 0; tick < ticks; ++tick) {
        const auto contact = movement::stepFacilityMotor(state, motor, world, collision, {}, {0,0,1}, dt);
        supported &= contact.groundPrimitiveId == "course" && state.mode == movement::MovementMode::Sliding;
    }
    return {state.velocity.z, state.position.z, supported};
}

// From the outer panels the same wall jump crosses the left or right
// slide ramp. Only a sweep reaching its surface should spend the landing.
bool wallJumpToRamp(int sign, unsigned jumpAgain = 0) {
    using namespace net;
    MatchArena arena(MatchMap::DevRange);
    const unsigned ticks = jumpAgain ? 80 : 125;
    std::array<novacore::math::Vec3, 125> reference{};
    weapons::ShotTraceResult referenceRay{};
    for (const int hz : {60, 120, 165, 240, 0}) {
        arena.clearRewindHistory();
        MatchFrame frame;
        frame.rules.map = MatchMap::DevRange;
        frame.phase = MatchPhase::Playing;
        auto& actor = frame.players[0];
        arena.spawn(actor, 0);
        arena.spawn(frame.players[1], 1);
        actor.movement.position = {17.82F * sign, 0, -8.55F};
        actor.view = {};
        auto predicted = actor;
        std::optional<Duelist> acknowledged;
        std::vector<MatchInput> pending;
        novacore::core::FixedStepAccumulator clock({60.0, .25});
        unsigned presents = 0, wallTicks = 0, landings = 0, contact = 0;
        float largestDrop = 0.F;
        while (frame.tick < ticks && presents < 1000) {
            clock.advance(hz ? 1.0 / hz : intervals[presents % intervals.size()]);
            ++presents;
            while (clock.shouldStep() && frame.tick < ticks) {
                const auto tick = frame.tick + 1U;
                std::array<MatchInput, 2> inputs{};
                auto& cmd = inputs[0].command;
                inputs[0].observedTick = tick - 1;
                cmd.tick = tick;
                cmd.move.y = tick <= 30 ? 1.F : 0.F;
                cmd.sprintHeld = tick < 30;
                cmd.jumpPressed = cmd.doubleJumpPressed = tick == 21 || tick == 30 || tick == jumpAgain;
                cmd.jumpHeld = jumpAgain && tick >= jumpAgain;
                cmd.adsHeld = tick >= 30;
                cmd.fireHeld = tick == 31 || tick == 61 || (jumpAgain && tick == 71);
                if (tick >= 33) cmd.move.x = (tick < 72 ? 1.F : -1.F) * sign;
                const auto previousY = actor.movement.position.y;
                const float previousXSpeed = actor.movement.velocity.x;
                const auto shot = arena.simulate(predicted, cmd);
                dev::GreyboxCollisionResult hit{};
                const auto events = advanceMatch(arena, frame, inputs, &hit);
                clock.consumeStep();
                const auto& m = actor.movement;
                if (hz == 60) reference[tick - 1] = m.position;
                if ((m.position - reference[tick - 1]).lengthSquared() > 1.e-10F ||
                    !sameMovementAndWeapon(predicted, actor) ||
                    events.fired[0] != cmd.fireHeld || shot.has_value() != cmd.fireHeld) return false;
                if (m.mode == movement::MovementMode::WallRunning) ++wallTicks;
                if (tick == 30 && !m.tech.wallJumpDetachTriggered) return false;
                if (tick < 30) continue;
                largestDrop = std::max(largestDrop, previousY - m.position.y);
                if (m.landedThisTick) {
                    ++landings;
                    contact = tick;
                    if (!hit.onRamp || !hit.sweepHit || !hit.grounded ||
                        hit.groundPrimitiveId != (sign < 0 ? "ramp_left_slide" : "ramp_right_slide") ||
                        std::abs(m.position.y - hit.groundHeight) > .001F) return false;
                }
                if (tick == 61 && (m.mode != movement::MovementMode::Airborne || hit.grounded ||
                    !shot || shot->origin.y < 3.F)) return false;
                if (!jumpAgain) continue;

                // Replay two unacknowledged commands across the touchdown.
                // For the early press the snapshot contains a flying step.
                if (tick == 69) {
                    const auto message = decodeMatch(encodeMatch(frame, 0, 7));
                    if (!message || message->frame.players[0].acknowledged != tick) return false;
                    acknowledged = message->frame.players[0];
                    if (!sameMovementAndWeapon(*acknowledged, actor) ||
                        (jumpAgain == 69 && (!m.holoStep.active || m.jumpBufferRemaining <= 0))) return false;
                }
                if (tick == 70 || tick == 71) pending.push_back(inputs[0]);
                if (tick == 71) {
                    if (!acknowledged || !shot || !hit.grounded || !hit.onRamp || !hit.sweepHit ||
                        hit.groundPrimitiveId != (sign < 0 ? "ramp_left_slide" : "ramp_right_slide") ||
                        std::abs(m.position.y - hit.groundHeight) > .001F ||
                        m.mode != movement::MovementMode::Airborne || m.velocity.y != movement::MovementTuning{}.jumpVelocity ||
                        m.velocity.x * sign > -5.F || m.jumpBufferRemaining != 0 || m.doubleJumpBufferRemaining != 0 ||
                        m.holoStep.active || m.tech.energyPlatformInFlight || m.tech.doubleJumpPlatformThrown ||
                        !m.hasDoubleJump || m.groundJumpAvailable || m.coyoteTimeRemaining != 0 ||
                        m.groundedTimeSeconds != 0 || m.airborneTimeSeconds != dt || actor.weapon.adsAlpha != 1.F ||
                        shot->seed != 71 || shot->shotIndex != 3 ||
                        (shot->origin - player::gameplayEyePosition(m.position, m.mode, m.crouchFraction)).lengthSquared() != 0)
                        return false;
                    const auto packet = decodeMatchCommands(encodeMatchCommands(0, 7, pending));
                    if (!packet || packet->inputs.size() != 2) return false;
                    if (arena.simulate(*acknowledged, packet->inputs[0].command)) return false;
                    const auto replayShot = arena.simulate(*acknowledged, packet->inputs[1].command);
                    if (hz == 60) referenceRay = *shot;
                    if (!replayShot || !sameRay(*replayShot, *shot) || !sameRay(referenceRay, *shot) ||
                        !sameMovementAndWeapon(*acknowledged, actor)) return false;
                }
                if (tick == 72 && (hit.grounded || m.position.y <= previousY ||
                    (m.velocity.x - previousXSpeed) * sign <= 0)) return false;
                if (tick > 71 && (m.holoStep.active || m.tech.doubleJumpPlatformThrown || !m.hasDoubleJump))
                    return false;
            }
        }
        std::cout << (jumpAgain ? "WALL_REBOUND" : "WALL_RAMP") << " side=" << sign << " hz=" << hz
                  << " contact=" << (jumpAgain ? 71 : contact) << " largest_drop=" << largestDrop
                  << " pulses=" << landings << " jump=" << jumpAgain << '\n';
        if (frame.tick != ticks || wallTicks != 6 || largestDrop > .15F) return false;
        if (jumpAgain) {
            if (landings != 0 || actor.weapon.shotIndex != 3 || actor.weapon.ammoInMagazine != 27) return false;
        } else if (landings != 1 || contact != 71 || actor.weapon.shotIndex != 2 || actor.weapon.ammoInMagazine != 28)
            return false;
    }
    return true;
}

// In the drop cases no air charge remains. At 60 Hz a 120 ms ground edge
// is valid seven ticks before landing and expired eight ticks before it.
bool checkSupportBoundary(bool authored) {
    using movement::MovementMode;
    const movement::MovementSystem motor;
    const auto& tuning = motor.tuning();
    dev::GreyboxWorld world{};
    world.authored = authored;
    const float base = authored ? 2.F : 0.F;
    world.primitives.push_back({"deck", dev::GreyboxPrimitiveKind::Floor,
        {0, base - .25F, 0}, {8, .25F, 8}, {}, true});
    const auto collision = dev::buildGreyboxPhysicsWorld(world);
    for (const int lead : {-1, 0, 7, 8}) {
        const bool standingJump = lead < 0;
        const bool rebound = lead == 0 || lead == 7;
        const int contactTick = standingJump ? 40 : 24;
        movement::PlayerMovementState motion{};
        motion.position.y = base;
        if (!standingJump) {
            motion.position.y += 1.8F;
            motion.mode = MovementMode::Airborne;
            motion.groundJumpAvailable = motion.hasDoubleJump = false;
        }
        const int press = standingJump ? 1 : contactTick - lead;
        unsigned pulses = 0;
        for (int tick = 1; tick <= contactTick + 2; ++tick) {
            player::PlayerInputCommand cmd{};
            cmd.tick = tick;
            cmd.jumpPressed = cmd.doubleJumpPressed = tick == press;
            cmd.jumpHeld = tick >= press;
            if (tick > contactTick) cmd.move.x = 1.F;
            const auto hit = movement::stepFacilityMotor(motion, motor, world, collision, cmd, {0,0,1}, dt);
            if (motion.landedThisTick) ++pulses;
            if (tick < contactTick && (hit.grounded || motion.mode != MovementMode::Airborne)) return false;
            if (tick == contactTick) {
                std::cout << "SUPPORT base=" << base << " press=" << press << " tick=" << tick
                          << " vy=" << motion.velocity.y << " impact=" << motion.lastLandingSpeed
                          << " recovery=" << motion.landingRecoveryRemaining << '\n';
                if (!hit.grounded || std::abs(motion.position.y - base) > .001F ||
                    motion.jumpBufferRemaining != 0 || motion.doubleJumpBufferRemaining != 0 ||
                    !motion.hasDoubleJump || motion.holoStep.active) return false;
                if (rebound) {
                    if (motion.mode != MovementMode::Airborne || motion.groundJumpAvailable ||
                        motion.velocity.y != tuning.jumpVelocity || motion.landedThisTick) return false;
                } else {
                    const float impact = -tuning.gravity * contactTick * dt - (standingJump ? tuning.jumpVelocity : 0.F);
                    if (!motion.landedThisTick || motion.mode != MovementMode::Grounded ||
                        std::abs(motion.lastLandingSpeed - impact) > .001F ||
                        (motion.landingRecoveryRemaining > 0) != !standingJump) return false;
                }
            }
            if (tick == contactTick + 1) {
                if (rebound) {
                    if (hit.grounded || motion.position.y <= base || motion.velocity.y <= 0) return false;
                } else {
                    const float scale = standingJump ? 1.F : tuning.hardLandingControlScale;
                    if (std::abs(motion.velocity.x - tuning.groundAcceleration * scale * dt) > .001F ||
                        std::abs(motion.groundedTimeSeconds - 2 * dt) > .00001F) return false;
                }
            }
        }
        if (pulses != (rebound ? 0U : 1U)) return false;
    }
    movement::PlayerMovementState airOnly{};
    airOnly.mode = MovementMode::Airborne;
    airOnly.groundJumpAvailable = false;
    airOnly.position.y = base + .05F;
    airOnly.velocity.y = -4.F;
    player::PlayerInputCommand dedicated{};
    dedicated.doubleJumpPressed = true;
    movement::stepFacilityMotor(airOnly, motor, world, collision, dedicated, {0,0,1}, dt);
    if (!airOnly.landedThisTick || airOnly.mode != MovementMode::Grounded || airOnly.velocity.y != 0 ||
        airOnly.holoStep.active || airOnly.tech.doubleJumpPlatformThrown) return false;

    // A held slide catches the impact once. Returning to supported walking
    // must not replay the landing cue when the slide runs out on the deck.
    movement::PlayerMovementState slideState{};
    slideState.mode = MovementMode::Airborne;
    slideState.position.y = base + .05F;
    slideState.velocity = {0, -4, 6};
    player::PlayerInputCommand slideInput{};
    slideInput.crouchHeld = slideInput.slideHeld = true;
    for (int tick = 0; tick < 60; ++tick) {
        slideInput.slidePressed = tick == 0;
        const auto hit = movement::stepFacilityMotor(slideState, motor, world, collision, slideInput, {0,0,1}, dt);
        if (!hit.grounded || slideState.landedThisTick != (tick == 0)) return false;
        if (tick == 0 && (slideState.mode != MovementMode::Sliding || slideState.slideBufferRemaining != 0))
            return false;
    }
    return slideState.mode == MovementMode::Grounded && std::abs(slideState.groundedTimeSeconds - 1.F) < .001F;
}

bool strafeIntoWall(int sign, bool rebound) {
    using movement::MovementMode;
    dev::GreyboxWorld world{};
    world.authored = true;
    world.primitives.push_back({"deck", dev::GreyboxPrimitiveKind::Floor, {0, -.25F, 0}, {8,.25F,8}, {}, true});
    world.primitives.push_back({"stop", dev::GreyboxPrimitiveKind::Wall, {0, 1, .53F}, {3,2,.05F}, {}, true});
    const auto collision = dev::buildGreyboxPhysicsWorld(world);
    const movement::MovementSystem motor;
    movement::PlayerMovementState motion{};
    motion.mode = MovementMode::Airborne;
    motion.position.y = .05F;
    motion.velocity = {3.F * sign, -4.F, 7.F};
    motion.groundJumpAvailable = motion.hasDoubleJump = false;
    player::PlayerInputCommand cmd{};
    cmd.jumpPressed = cmd.doubleJumpPressed = rebound;
    const auto hit = movement::stepFacilityMotor(motion, motor, world, collision, cmd, {0,0,1}, dt);
    const float tangent = 3.F * (1.F - motor.tuning().airDrag * dt);
    return hit.grounded && hit.sweepHit && hit.sweepPrimitiveId == "stop" &&
        motion.velocity.z == 0 && std::abs(motion.velocity.x * sign - tangent) < .001F &&
        std::abs(motion.lastHorizontalSpeed - tangent) < .001F &&
        motion.landedThisTick == !rebound && motion.mode == (rebound ? MovementMode::Airborne : MovementMode::Grounded) &&
        motion.velocity.y == (rebound ? motor.tuning().jumpVelocity : 0.F);
}

bool dashOverRamp(int sign) {
    using movement::MovementMode;
    dev::GreyboxWorld world{};
    world.authored = true;
    const auto incline = sign > 0 ? dev::GreyboxRampDirection::PositiveZ : dev::GreyboxRampDirection::NegativeZ;
    world.primitives.push_back({"incline", dev::GreyboxPrimitiveKind::Ramp, {0,.45F,0}, {3,.45F,4}, {}, true, incline});
    const auto collision = dev::buildGreyboxPhysicsWorld(world);
    const movement::MovementSystem motor;
    movement::PlayerMovementState motion{};
    motion.mode = MovementMode::Airborne;
    motion.position = {0, .25F, -3.8F * sign};
    motion.velocity.y = -2.F;
    motion.groundJumpAvailable = false;
    player::PlayerInputCommand cmd{};
    cmd.dashPressed = true;
    cmd.move.x = static_cast<float>(sign);
    const auto hit = movement::stepFacilityMotor(motion, motor, world, collision, cmd, {0,0,1}, dt);
    const float ballistic = .25F + (-2.F + motor.tuning().gravity * dt) * dt;
    return !hit.grounded && !hit.stepped && !motion.landedThisTick && motion.mode == MovementMode::Airborne &&
        motion.position.x * sign > .1F && std::abs(motion.position.y - ballistic) < .001F &&
        motion.dashCooldownRemaining > 0 && !motion.groundJumpAvailable;
}

// Same southern approach, then either strafe into the rail or jump off
// the north edge and fire as the boots touch down and ADS starts.
bool ponteReplay(net::MatchArena& arena, bool rail) {
    using namespace net;
    using locomotion_replay::close;
    using locomotion_replay::Mode;
    using locomotion_replay::Vec;
    struct PonteSample {
        Vec position, velocity;
        bool sweepHit;
        float ads;
    };
    const auto nearVector = [](Vec a, Vec b) {
        return close(a.x, b.x) && close(a.y, b.y) && close(a.z, b.z);
    };
    constexpr unsigned landing = 145;
    const unsigned ticks = rail ? 71 : 180;
    std::vector<PonteSample> reference;
    weapons::ShotTraceResult ray{};
    for (int hz : {30, 165}) {
        arena.clearRewindHistory();
        MatchFrame frame{};
        frame.phase = MatchPhase::Playing;
        frame.rules.map = MatchMap::Aurelia;
        auto& actor = frame.players[0];
        auto& target = frame.players[1];
        arena.spawn(actor, 0);
        arena.spawn(target, 1);
        actor.movement.position = {-97, 0, -20};
        actor.view = {-180, -4};
        target.movement.position = {-97, 0, -43};
        target.view = {};
        auto predicted = actor;
        float supportHeight = 0.F;
        const auto& m = actor.movement;
        const auto fail = [&](const char* reason) {
            std::cerr << "Ponte " << reason << " rail=" << rail << " hz=" << hz << " tick=" << frame.tick
                      << " feet=" << m.position.x << ',' << m.position.y << ',' << m.position.z << '\n';
            return false;
        };
        novacore::core::FixedStepAccumulator clock({60.0, .25});
        for (int render = 0; frame.tick < ticks && render < 4 * hz; ++render) {
            clock.advance(1.0 / hz);
            while (clock.shouldStep() && frame.tick < ticks) {
                clock.consumeStep();
                const auto tick = frame.tick + 1U;
                std::array<MatchInput, 2> inputs{};
                inputs[0].observedTick = frame.tick;
                auto& cmd = inputs[0].command;
                cmd.tick = tick;
                cmd.sprintHeld = tick <= 122;
                cmd.move.y = cmd.sprintHeld ? 1.F : 0.F;
                cmd.move.x = rail && tick > 35 ? 1.F : 0.F;
                cmd.jumpPressed = tick == 105;
                cmd.adsHeld = tick >= landing;
                cmd.fireHeld = tick == landing;
                const auto shot = arena.simulate(predicted, cmd);
                dev::GreyboxCollisionResult hit{};
                const auto events = advanceMatch(arena, frame, inputs, &hit);
                if (!sameMovementAndWeapon(predicted, actor) || actor.acknowledged != tick)
                    return fail("prediction");
                const bool flying = tick >= 105 && tick < landing;
                if (hit.grounded == flying || m.mode != (flying ? Mode::Airborne : Mode::Grounded) ||
                    m.landedThisTick != (tick == landing) || (cmd.jumpPressed && m.velocity.y <= 0.F))
                    return fail("support");
                const bool stair = tick == 16 || tick == 21 || tick == 26;
                const bool curb = rail && tick == 55;
                if (stair) supportHeight += .08F;
                if (curb) supportHeight = .30F;
                if (tick == landing) supportHeight = 0.F;
                if (hit.stepped != (stair || curb) || (!flying && !close(m.position.y, supportHeight)))
                    return fail("steps");
                if (rail && tick >= 60 && (!hit.sweepHit || hit.sweepNormal.x > -.99F ||
                    !close(m.velocity.x, 0.F) || m.velocity.z > -5.F)) return fail("rail slide");
                if (hz == 30) {
                    reference.push_back({m.position, m.velocity, hit.sweepHit, actor.weapon.adsAlpha});
                } else {
                    const auto& sample = reference[tick - 1];
                    if (!nearVector(m.position, sample.position) || !nearVector(m.velocity, sample.velocity) ||
                        hit.sweepHit != sample.sweepHit || actor.weapon.adsAlpha != sample.ads) return fail("clock drift");
                }
                const unsigned shots = tick >= landing ? 1U : 0U;
                if (shot.has_value() != cmd.fireHeld || events.fired[0] != cmd.fireHeld ||
                    events.hits[0] != unsigned(cmd.fireHeld) || actor.hits != shots || actor.score != 0 ||
                    actor.weapon.weaponId != "ar_01" || actor.weapon.shotIndex != shots ||
                    actor.weapon.ammoInMagazine != 30U - shots || target.health.health != target.health.maxHealth - 28.F * shots)
                    return fail("M4 shot, ammo or damage");
                if (shot) {
                    if (hz == 30) ray = *shot;
                    if (!sameRay(*shot, ray) || shot->seed != tick || actor.weapon.fireCooldownRemaining <= 0.F ||
                        actor.weapon.adsAlpha <= 0.F || actor.weapon.adsAlpha >= 1.F) return fail("landing shot");
                    std::cout << "PONTE_M4 hz=" << hz << " tick=" << tick << " z=" << m.position.z
                              << " vz=" << m.velocity.z << " ads=" << actor.weapon.adsAlpha
                              << " ammo=" << actor.weapon.ammoInMagazine << " hp=" << target.health.health << '\n';
                }
            }
        }
        if (frame.tick != ticks) return fail("tick count");
        if (!rail && (!nearVector(m.velocity, {}) || !close(m.position.z, -37.8767F) ||
            actor.weapon.adsAlpha != 1.F || actor.weapon.fireCooldownRemaining != 0.F))
            return fail("stop");
    }
    return true;
}

// Fire on the very tick a hard fall reaches support. The same crouched ray
// must intersect the body without geometry and stop at either mid cover.
bool landingShot(int sign, bool covered, bool rebound) {
    using namespace net;
    MatchArena arena(MatchMap::DevRange);
    weapons::WeaponSystem registry;
    registry.registerPrototypeLoadout();
    const auto* rifle = registry.findWeapon("ar_01");
    if (!rifle) return false;
    const movement::MovementTuning tuning{};
    weapons::ShotTraceResult reference{};
    for (int hz : {60, 120, 165, 240, 0}) {
        arena.clearRewindHistory();
        MatchFrame frame{};
        frame.phase = MatchPhase::Playing;
        frame.rules.map = MatchMap::DevRange;
        auto& actor = frame.players[0];
        auto& target = frame.players[1];
        arena.spawn(actor, 0);
        arena.spawn(target, 1);
        const float x = sign * (covered ? 8.F : 4.5F);
        actor.view = target.view = {};
        auto& motion = actor.movement;
        motion.position = {x, 1.8F, 2.F};
        motion.mode = movement::MovementMode::Airborne;
        motion.groundJumpAvailable = false;
        motion.crouched = true;
        motion.crouchFraction = 1.F;
        target.movement.position = {x, 0, 7.F};
        dev::DevTargetRangeState range;
        auto& body = range.lanes.emplace_back().target;
        body.position = target.movement.position + novacore::math::Vec3{0, 1.65F, 0};
        body.humanoidHitZones = true;
        auto predicted = actor;
        unsigned presents = 0, pulses = 0;
        novacore::core::FixedStepAccumulator clock({60.0, .25});
        while (frame.tick < 26 && presents < 200) {
            clock.advance(hz ? 1.0 / hz : intervals[presents % intervals.size()]);
            ++presents;
            while (clock.shouldStep() && frame.tick < 26) {
                const auto tick = frame.tick + 1U;
                std::array<MatchInput, 2> inputs{};
                auto& cmd = inputs[0].command;
                inputs[0].observedTick = tick - 1;
                cmd.tick = tick;
                cmd.crouchHeld = cmd.adsHeld = true;
                cmd.jumpPressed = cmd.doubleJumpPressed = rebound && tick == 24;
                cmd.fireHeld = tick == 24 || tick == 25;
                if (tick > 24) cmd.move.x = static_cast<float>(sign);
                const auto shot = arena.simulate(predicted, cmd);
                dev::GreyboxCollisionResult hit{};
                const auto events = advanceMatch(arena, frame, inputs, &hit);
                clock.consumeStep();
                if (motion.landedThisTick) ++pulses;
                if (!sameMovementAndWeapon(predicted, actor) || events.fired[0] != (tick == 24) ||
                    shot.has_value() != (tick == 24) || events.hits[0] != unsigned(tick == 24 && !covered))
                    return false;
                if (tick < 24 && hit.grounded) return false;
                if (tick == 25 && !rebound &&
                    std::abs(motion.velocity.x * sign + tuning.groundAcceleration * tuning.hardLandingControlScale * dt)
                        > .001F) return false;
                if (!shot) continue;
                if (hz == 60) reference = *shot;
                const auto contact = dev::traceDevRangeShot(range, *shot, arena.world().primitives);
                const float spread = rifle->adsSpreadDegrees + (rebound ? rifle->airborneSpreadPenaltyDegrees : 0.F);
                if (hz == 60) {
                    std::cout << "LANDING_SHOT x=" << x << " tick=" << tick << " rebound=" << rebound
                              << " eye=" << shot->origin.y << " spread=" << shot->spreadDegrees
                              << " distance=" << contact.distanceMeters << " hits=" << events.hits[0] << '\n';
                }
                if (!hit.grounded || !sameRay(*shot, reference) || shot->seed != 24 || shot->shotIndex != 1 ||
                    actor.weapon.adsAlpha != 1.F || std::abs(shot->spreadDegrees - spread) > .0001F ||
                    std::abs(shot->origin.y - 1.18F) > .001F ||
                    !dev::traceShotToDebugTarget(body, *shot).hit || contact.targetLane.has_value() == covered ||
                    (covered && std::abs(contact.distanceMeters - 1.F) > .01F)) return false;
                if (rebound) {
                    if (motion.mode != movement::MovementMode::Airborne || motion.velocity.y != tuning.jumpVelocity ||
                        motion.tech.doubleJumpPlatformThrown || motion.holoStep.active) return false;
                } else if (!motion.landedThisTick || std::abs(motion.lastLandingSpeed - 8.8F) > .001F ||
                           motion.landingRecoveryRemaining <= 0) return false;
            }
        }
        if (frame.tick != 26 || pulses != (rebound ? 0U : 1U) || actor.hits != unsigned(!covered) ||
            (target.health.health < target.health.maxHealth) == covered ||
            actor.weapon.shotIndex != 1 || actor.weapon.ammoInMagazine + 1 != rifle->magazineSize) return false;
    }
    return true;
}
}

int main() {
    if (!locomotion_replay::run()) return 1;
    net::MatchArena ponte(net::MatchMap::Aurelia);
    if (!ponteReplay(ponte, true) || !ponteReplay(ponte, false)) return 1;
    if (!locomotion_replay::slideContact() || !locomotion_replay::slideSteering() ||
        !locomotion_replay::slideTiming()) {
        std::cerr << "Slide touchdown, steering or launch timing failed\n";
        return 1;
    }
    if (!locomotion_replay::carveReplay()) {
        std::cerr << "Slide replay on the west facade, freight stack or training ramp failed\n";
        return 1;
    }
    if (!locomotion_replay::facadeContinuity() || !locomotion_replay::wallTransitions()) return 1;
    for (bool west : {true, false}) {
        if (!locomotion_replay::buildingRun(west)) {
            std::cerr << "Building traversal failed on " << (west ? "Outer Facility" : "Helion") << '\n';
            return 1;
        }
    }
    using locomotion_replay::Chain;
    for (auto route : {Chain::West, Chain::East, Chain::Wall, Chain::Vault, Chain::Climb, Chain::CorrectedLanding}) {
        if (!locomotion_replay::traversalChain(route)) {
            std::cerr << "Traversal chain failed on route " << static_cast<int>(route) << '\n';
            return 1;
        }
    }
    if (!wallJumpToRamp(-1) || !wallJumpToRamp(1)) {
        std::cerr << "Wall jump must reach the ramp in free flight with identical predicted and authoritative shots\n";
        return 1;
    }
    for (bool authored : {false, true}) {
        if (!checkSupportBoundary(authored)) {
            std::cerr << "Ground edge, impact or slide exit failed, authored=" << authored << '\n';
            return 1;
        }
    }
    for (int side : {-1, 1}) {
        if (!dashOverRamp(side) || !strafeIntoWall(side, false) || !strafeIntoWall(side, true)) {
            std::cerr << "Air dash or simultaneous wall/floor contact failed on side " << side << '\n';
            return 1;
        }
        for (unsigned press : {69U, 71U}) {
            if (!wallJumpToRamp(side, press)) {
                std::cerr << "Wall rebound or snapshot replay failed on side " << side << " press=" << press << '\n';
                return 1;
            }
        }
        for (bool covered : {false, true}) for (bool rebound : {false, true}) {
            if (!landingShot(side, covered, rebound)) {
                std::cerr << "Landing shot failed on side " << side << " covered=" << covered
                          << " rebound=" << rebound << '\n';
                return 1;
            }
        }
    }
    using enum nemisis::dev::GreyboxRampDirection;
    const auto flat = slide(None, 9.0F, 12);
    const auto up = slide(PositiveZ, 9.0F, 12);
    const auto down = slide(NegativeZ, 9.0F, 12);
    std::cout << "SLIDE_SLOPE speed_mps up=" << up.speed << " flat=" << flat.speed
              << " down=" << down.speed << " travel_m up=" << up.travel
              << " flat=" << flat.travel << " down=" << down.travel << '\n';
    const auto tuning = nemisis::movement::MovementTuning{};
    const float expectedFlat = 9.0F - tuning.slideFriction * 12 * dt;
    // At a rise/run of 1/4 the horizontal component of gravity along the
    // supporting plane has magnitude |g| * (1/4) / (1 + (1/4)^2).
    const float delta = std::abs(tuning.gravity) * (4.0F / 17.0F) * 12 * dt;
    const bool physics = flat.supported && up.supported && down.supported &&
        std::abs(flat.speed - expectedFlat) < 0.002F &&
        std::abs(up.speed - (expectedFlat - delta)) < 0.002F &&
        std::abs(down.speed - (expectedFlat + delta)) < 0.002F &&
        up.travel < flat.travel && flat.travel < down.travel;
    auto capped = tuning;
    capped.slideFriction = 0;
    capped.maxValidatedHorizontalSpeed = 9.0F;
    const auto fast = slide(NegativeZ, 9.0F, 12, capped);
    const auto stopped = slide(PositiveZ, 9.0F, 12, tuning, true);
    std::cout << "SLIDE_WALL travel_m=" << stopped.travel << " speed_mps=" << stopped.speed << '\n';
    const bool stoppedAtWall = stopped.travel > 0.30F && stopped.travel < 0.39F && std::abs(stopped.speed) < 0.001F;
    const auto nearWall = slide(PositiveZ, 9.0F, 2, tuning, true);
    const auto noWall = slide(PositiveZ, 9.0F, 2, tuning);
    nemisis::dev::GreyboxCollisionResult corner{};
    corner.blocked = corner.swept = corner.onRamp = corner.grounded = true;
    nemisis::dev::GreyboxContact wall{};
    wall.blocking = true;
    wall.normal = {1, 0, 0};
    corner.sweepContacts.push_back(wall);
    wall.normal = {-0.7071068F, 0, 0.7071068F};
    corner.sweepContacts.push_back(wall);
    const auto clipped = nemisis::dev::clipGreyboxVelocity({-1, 0, -3}, corner, false);
    if (!physics || !stoppedAtWall || std::abs(nearWall.speed - noWall.speed) > 0.001F ||
        clipped.lengthSquared() > 0.0001F || !fast.supported || fast.speed > capped.maxValidatedHorizontalSpeed + 0.001F) {
        std::cerr << "The supported slide must follow the ramp gradient and speed limit\n";
        return 1;
    }
}
