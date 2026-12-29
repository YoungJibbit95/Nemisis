#pragma once

#include "BotElevation.hpp"
#include "nemisis/player/PlayerView.hpp"
#include <algorithm>
#include <cmath>
#include <limits>

namespace nemisis::net::elevation {

// One pilot per active route. The owner resets it on replanning or respawn.
class Pilot {
    using Mode = movement::MovementMode;
    static constexpr movement::MovementTuning tuning{};
    static constexpr float step = dev::GreyboxCollisionQuery{}.maxStepHeight;
    unsigned leg_{}, progressTick_{}, takeoffTick_{};
    float best_ = std::numeric_limits<float>::max();
    bool launched_ = false;

    static Vec3 flat(Vec3 v) { return {v.x, 0, v.z}; }
    static float lengthXZ(Vec3 v) { return std::sqrt(v.x * v.x + v.z * v.z); }
    static Vec3 unit(Vec3 v) { return flat(v) * (1.F / std::max(.0001F, lengthXZ(v))); }
    static float along(Vec3 a, Vec3 b) { return a.x * b.x + a.z * b.z; }

    // Air movement adds acceleration along the stick. Countersteer before
    // crossing a small landing pad, using the remaining ballistic flight.
    static Vec3 landingStick(Vec3 offset, Vec3 velocity) {
        const float gravity = -tuning.gravity;
        const float remaining = std::max(.08F, (velocity.y + std::sqrt(std::max(
            0.F, velocity.y * velocity.y - 2.F * gravity * offset.y))) / gravity);
        const auto error = flat(offset) * (1.F / remaining) - flat(velocity);
        return unit(error) * std::min(1.F, lengthXZ(error) / tuning.walkSpeed);
    }

public:
    void reset() { *this = Pilot{}; }

    [[nodiscard]] Drive follow(const Plan& plan, const Duelist& actor, unsigned tick) {
        const auto& m = actor.movement;
        const bool grounded = m.mode == Mode::Grounded;
        Drive out{};
        while (leg_ < plan.count) {
            out.leg = leg_;
            const auto& edge = plan.legs[leg_];
            const bool mantle = edge.action == Travel::Mantle;
            const bool drop = edge.action == Travel::Drop;
            const bool last = leg_ + 1 == plan.count;
            const Vec3 delta = edge.to - m.position;
            const Vec3 axis = unit(edge.to - edge.from);
            const float distance = lengthXZ(delta);
            const float height = std::abs(delta.y);
            const float ahead = along(delta, axis);
            const float lateral = lengthXZ(delta - axis * ahead);
            // A capsule can touch the next stair before its centre crosses
            // the riser. Never accept a jump or the last node while in flight.
            const bool ordinary = !mantle && !drop;
            const bool close = distance <= (last ? .14F : .24F) ||
                               (!last && ahead <= 0.F && ahead > -.65F && lateral < .30F);
            const bool onFloor = grounded && (height < .16F || (ordinary && delta.y < 0 && height <= step));
            if (close && ((ordinary && !last && height <= step) || onFloor)) {
                ++leg_;
                best_ = std::numeric_limits<float>::max();
                launched_ = false;
                continue;
            }

            out.gaze = mantle || drop || distance < .05F ? axis : unit(delta);
            const float facing = along(player::viewVectors(actor.view).horizontalForward, out.gaze);
            // Count progress toward the waypoint, not distance travelled
            // along a blocking wall. Allow time to turn into a climb.
            const float error = distance + height + (mantle && !launched_ ? 1.F - facing : 0.F);
            if (error + .045F < best_) {
                progressTick_ = tick;
                best_ = error;
            }
            if (m.mode == Mode::Mantling) return out;
            const bool missedLanding = grounded && delta.y > step &&
                                       (drop || (launched_ && tick - takeoffTick_ > 2));
            if (missedLanding || tick - progressTick_ > (grounded ? 28U : 54U)) {
                out.failed = true;
                return out;
            }

            if (mantle && !launched_ && grounded && delta.y > step && ahead <= 1.45F) {
                if (facing < .975F) return out;
                launched_ = out.jumpPressed = true;
                takeoffTick_ = tick;
            }
            // The hand probe can catch a high lip on the descent. Release
            // before a normal jump lands, even if the obstacle was blocked.
            out.jumpHeld = launched_ && tick - takeoffTick_ < 35U && (out.jumpPressed || !grounded);
            if (!grounded && (drop || mantle || last)) {
                out.wish = landingStick(delta, m.velocity);
                return out;
            }

            // Continue across the lip while the capsule rim still has
            // support. Steering back to its centre here causes oscillation.
            if (drop && delta.y < -.16F && ahead < .18F && lateral < .32F) {
                out.wish = axis * .46F;
                return out;
            }
            const auto& next = last ? edge : plan.legs[leg_ + 1];
            const float turn = along(axis, unit(next.to - next.from));
            const bool brake = last || turn < .6F || next.action == Travel::Drop ||
                               next.action == Travel::Mantle;
            out.sprint = !brake && ordinary && facing > .90F && turn > .97F;
            float stick = drop ? .46F : mantle ? .75F : 1.F;
            if (brake && !out.jumpPressed)
                stick = std::min(stick, std::max(.22F, distance * 1.9F));
            out.wish = unit(delta) * stick;
            return out;
        }
        out.arrived = true;
        return out;
    }
};

} // namespace nemisis::net::elevation
