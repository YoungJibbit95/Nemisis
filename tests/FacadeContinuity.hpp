#pragma once

#include "LocomotionReplay.hpp"

namespace locomotion_replay {

// Start on a long wall or the south face of a 4.7 x 2.4 m building.
// The inset pair matches the overlap and roof profile of OuterFacility.
inline bool facadeContinuity() {
    enum class Joint { Offset, Block, Pair, Roof, UnsupportedRoof };
    const movement::MovementSystem motor;
    const auto& tuning = motor.tuning();
    unsigned valid = 0, carried = 0, invalid = 0, released = 0;
    float penetration = 0.F, extra = 0.F;
    const auto run = [&](float side, float clearance, Joint joint, float shift, float gap, bool steer) {
        auto world = deck(0);
        auto physics = dev::buildGreyboxPhysicsWorld(world);
        using Surface = novacore::physics::SurfaceKind;
        const bool corner = joint != Joint::Offset;
        const bool supported = !gap && (!corner || steer) && joint != Joint::UnsupportedRoof;
        if (supported) ++valid;
        else ++invalid;
        if (joint == Joint::Block) {
            physics.addStaticCollider({"freight", Surface::Cover, {2.85F * side, 1.5F, -1.2F}, {2.35F, 1.5F, 1.2F}});
        } else {
            physics.addStaticCollider({"entry", Surface::WallRun, {.7F * side, 1.5F, -5}, {.2F, 1.5F, 5}});
            if (!corner) {
                physics.addStaticCollider({"next", Surface::Wall, {(.7F + shift) * side, 1.5F, 3 + gap},
                    {.2F, 1.5F, 3}});
            } else if (joint != Joint::UnsupportedRoof) {
                physics.addStaticCollider({"exit", Surface::Wall, {3.2F * side, 1.5F, gap}, {2.5F, 1.5F, .2F}});
            }
            if (joint == Joint::Roof || joint == Joint::UnsupportedRoof)
                physics.addStaticCollider({"roof", Surface::Wall, {7.7F * side, 3.1F, -10}, {7.2F, .1F, 10.2F}});
        }
        State m;
        m.position = {side * (.5F - clearance), 0, -4};
        for (int tick = 1; tick <= 48; ++tick) {
            const auto prior = m;
            player::PlayerInputCommand cmd;
            cmd.move = {0, 1};
            cmd.sprintHeld = true;
            cmd.jumpPressed = tick == 21;
            if (steer && tick >= 31) cmd.move = {side, tick <= 42 ? 1.F : 0.F};
            const auto hit = movement::stepFacilityMotor(m, motor, world, physics, cmd, {0, 0, 1}, step);
            if (tick < 24) continue;
            novacore::physics::CharacterQuery probe;
            probe.position = m.position;
            probe.radius = dev::kPlayerCapsuleRadius;
            probe.height = dev::kPlayerStandingHeight;
            probe.enableStepUp = false;
            probe.snapDownDistance = 0.F;
            const auto correction = physics.resolveCharacter(probe).position - m.position;
            penetration = std::max(penetration, std::sqrt(correction.lengthSquared()));
            const auto stride = m.position - prior.position;
            extra = std::max(extra, std::hypot(stride.x, stride.z) - tuning.wallRunSpeed * step);
            if (m.mode != Mode::WallRunning) {
                if (!supported && tick >= 31 && !m.hasWallRunContact && !m.tech.gravityInvertersActive) ++released;
                return;
            }
            if (!m.hasWallRunContact || !hit.nearWallRunSurface || m.tech.wallRunArmTriggerPressed != (tick == 24) ||
                m.lastHorizontalSpeed > tuning.wallRunSpeed + .001F ||
                !close(m.wallRunTimeRemaining, tuning.wallRunMaxDurationSeconds - (tick - 24) * step)) return;
        }
        if (supported && (corner ? m.wallRunTangent.x * side > .999F && m.position.x * side > .9F :
            m.wallRunTangent.z > .999F && m.position.z > 1.4F)) ++carried;
    };
    for (float side : {-1.F, 1.F}) for (float clearance : {.43F, .5F, .525F}) {
        for (float shift : {-.08F, -.05F, .05F, .08F}) {
            run(side, clearance, Joint::Offset, shift, 0, false);
            run(side, clearance, Joint::Offset, shift, .02F, false);
        }
        for (Joint joint : {Joint::Block, Joint::Pair, Joint::Roof}) {
            run(side, clearance, joint, 0, 0, true);
            run(side, clearance, joint, 0, 0, false);
        }
        run(side, clearance, Joint::UnsupportedRoof, 0, 0, true);
    }
    std::cout << "FACADE carried=" << carried << "/" << valid << " released=" << released << "/" << invalid
        << " penetration_mm=" << 1000 * penetration << " excess_stride_mm=" << 1000 * extra << '\n';
    return carried == valid && released == invalid && penetration < .002F && extra < .002F;
}
} // namespace locomotion_replay
