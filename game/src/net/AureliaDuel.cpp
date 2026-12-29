#include "nemisis/net/AureliaDuel.hpp"

#include "nemisis/dev/AureliaRoute.hpp"
#include "nemisis/net/FacilityMatch.hpp"
#include "nemisis/player/PlayerView.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>

namespace nemisis::net {
namespace {
using novacore::math::Vec3;
constexpr float degrees = 180.F / std::numbers::pi_v<float>;
constexpr Vec3 cover{-94.1F, 0, -38.8F}, opponent{-93, 0, -48};
constexpr Vec3 entry[] = {{9, 0, -6.2F}, {-3, 0, -4}, {-10, 0, 4}, {-12, 0, 11}};
constexpr Vec3 north[] = {{-97, 0, -38.8F}, {-97, 0, -43}, {-93, 0, -43}, opponent};
constexpr auto lakePath = std::find_if(std::begin(dev::kAureliaRoute), std::end(dev::kAureliaRoute),
    [](const auto& key) { return key.camera.station == "Lungolago"; });
static_assert(lakePath != std::end(dev::kAureliaRoute));

float distance(Vec3 a, Vec3 b) { return std::hypot(a.x - b.x, a.z - b.z); }
} // namespace

player::PlayerInputCommand AureliaDuel::next(const MatchFrame& frame, unsigned slot, const Duelist& self) {
    player::PlayerInputCommand cmd;
    if (frame.phase != MatchPhase::Playing) return cmd;
    if (frame.rules.map != MatchMap::Aurelia || frame.rules.mode != MatchMode::Duel ||
        frame.rules.teamSize != 1 || slot >= 2)
        throw std::invalid_argument("Aurelia route requires a two-player Aurelia duel");
    const auto& me = frame.players[slot];
    const auto& target = frame.players[1 - slot];
    const auto feet = self.movement.position;
    const auto enter = [&](Stage stage) {
        stage_ = stage;
        elapsed_ = 0;
        waypoint_ = 0;
    };
    const auto look = [&](float yaw, float pitch, float rate) {
        cmd.look.x = std::clamp(std::remainder(self.view.yawDegrees - yaw, 360.F), -rate, rate);
        cmd.look.y = std::clamp(pitch - self.view.pitchDegrees, -rate, rate);
    };
    const auto walk = [&](Vec3 goal) {
        const auto delta = goal - feet;
        const float gap = std::hypot(delta.x, delta.z);
        if (gap < .32F) return true;
        look(std::atan2(delta.x, delta.z) * degrees, -4, 12);
        auto view = self.view;
        player::applyLook(view, cmd.look);
        const auto basis = player::viewVectors(view);
        const auto axis = [&](Vec3 direction) {
            return (delta.x * direction.x + delta.z * direction.z) / std::max(gap, .85F);
        };
        cmd.move = {axis(basis.horizontalRight), axis(basis.horizontalForward)};
        cmd.sprintHeld = gap > .9F;
        return false;
    };

    ++elapsed_;
    switch (stage_) {
    case Stage::Approach: {
        // The second seat goes first. Both start at their normal team spawns.
        if (!slot && frame.tick < 150) return cmd;
        if (!slot && !waypoint_) ++waypoint_;
        if (waypoint_ < std::size(entry)) {
            if (walk(entry[waypoint_])) ++waypoint_;
            return cmd;
        }
        if (waypoint_ - std::size(entry) >= std::size(dev::kAureliaRoute))
            throw std::logic_error("Aurelia route has no north bridge exit");
        const auto& station = dev::kAureliaRoute[waypoint_ - std::size(entry)].camera;
        if (walk(station.eye)) {
            if (station.station == "PonteNord") enter(Stage::Cross);
            else ++waypoint_;
        }
        return cmd;
    }
    case Stage::Cross: {
        const bool last = slot ? waypoint_ + 1 == std::size(north) : waypoint_ == 1;
        if (walk(last && !slot ? cover : north[waypoint_])) {
            if (last) enter(Stage::Settle);
            else ++waypoint_;
        }
        return cmd;
    }
    case Stage::Turn:
        look(27.3F, -3.F, 20.F);
        if (elapsed_ >= 36) enter(Stage::Shore);
        return cmd;
    case Stage::Shore: {
        if (!waypoint_) {
            if (walk(north[0])) ++waypoint_;
            return cmd;
        }
        const auto* key = lakePath + (waypoint_ - 1);
        if (key == std::end(dev::kAureliaRoute)) {
            const auto& lake = key[-1].camera;
            look(lake.yawDegrees, lake.pitchDegrees, 12);
            if (std::abs(std::remainder(self.view.yawDegrees - lake.yawDegrees, 360.F)) < .1F)
                enter(Stage::Done);
        } else if (walk(key->camera.eye)) ++waypoint_;
        return cmd;
    }
    case Stage::Done:
        return cmd;
    default:
        break;
    }

    // Aim from the predicted eye at the latest observed torso. A deliberate
    // miss precedes the first hit. The other player responds only after the
    // server has reported the hit, even when the same snapshot repeats.
    const auto delta = target.movement.position - feet;
    const bool miss = !slot && (stage_ == Stage::Settle || stage_ == Stage::Miss);
    const float yaw = std::atan2(delta.x, delta.z) * degrees;
    look(yaw + (miss ? 18.F : 0.F), std::atan2(delta.y - .28F, std::hypot(delta.x, delta.z)) * degrees, 12);
    cmd.adsHeld = true;
    if (stage_ == Stage::Settle) {
        // The peer can reach its mark later under load. A quantized ADS bit
        // alone can be set while the peer is still facing away from the shooter.
        if (elapsed_ < 35) return cmd;
        if (slot) {
            if (target.hits == 1 && distance(target.movement.position, cover) < .75F) enter(Stage::Aim);
        } else if (distance(target.movement.position, opponent) < .4F && target.weapon.adsAlpha >= .98F &&
                   std::abs(std::remainder(target.view.yawDegrees - yaw - 180.F, 360.F)) < 3.F) {
            enter(Stage::Miss);
        }
    } else if (stage_ == Stage::Miss) {
        cmd.fireHeld = elapsed_ == 1;
        if (me.weapon.shotIndex && elapsed_ >= 30) enter(Stage::Aim);
    } else if (stage_ == Stage::Aim && elapsed_ >= 30) {
        cmd.fireHeld = true;
        enter(Stage::Confirm);
    } else if (stage_ == Stage::Confirm && elapsed_ >= 30 && me.hits && target.hits) {
        enter(slot ? Stage::Done : Stage::Turn);
    }
    return cmd;
}
} // namespace nemisis::net
