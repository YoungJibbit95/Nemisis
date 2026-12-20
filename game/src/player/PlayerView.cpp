#include "nemisis/player/PlayerView.hpp"

#include <algorithm>
#include <cmath>

namespace nemisis::player {

namespace {

constexpr float kPi = 3.14159265358979323846F;
constexpr float kPitchClampDegrees = 89.0F;

[[nodiscard]] float degreesToRadians(float degrees) {
    return degrees * (kPi / 180.0F);
}

[[nodiscard]] float wrapDegrees(float value) {
    // At very large magnitudes subtracting 360 can round back to value.
    if (value >= 360.0F || value <= -360.0F) value = std::fmod(value, 360.0F);
    if (value >= 180.0F) value -= 360.0F;
    if (value < -180.0F) value += 360.0F;
    return value;
}

[[nodiscard]] novacore::math::Vec3 normalized(novacore::math::Vec3 value) {
    const float lengthSquared = value.lengthSquared();
    if (lengthSquared <= 0.000001F) {
        return novacore::math::Vec3{0.0F, 0.0F, 1.0F};
    }

    return value * (1.0F / std::sqrt(lengthSquared));
}

} // namespace

void applyLook(PlayerViewComponent& view, novacore::math::Vec2 lookDegrees) {
    // Wire input +X means a human turn to the right. World yaw stays the
    // established rotation toward +X; a proper camera looking +Z has right -X.
    if (std::isfinite(lookDegrees.x)) view.yawDegrees = wrapDegrees(view.yawDegrees - lookDegrees.x);
    if (std::isfinite(lookDegrees.y))
        view.pitchDegrees = std::clamp(view.pitchDegrees + lookDegrees.y, -kPitchClampDegrees, kPitchClampDegrees);
}

PlayerViewVectors viewVectors(const PlayerViewComponent& view) {
    const float yaw = degreesToRadians(view.yawDegrees);
    const float pitch = degreesToRadians(view.pitchDegrees);
    const float cosPitch = std::cos(pitch);

    PlayerViewVectors vectors{};
    vectors.forward = normalized(novacore::math::Vec3{
        std::sin(yaw) * cosPitch,
        std::sin(pitch),
        std::cos(yaw) * cosPitch,
    });
    vectors.horizontalForward = normalized(novacore::math::Vec3{
        std::sin(yaw),
        0.0F,
        std::cos(yaw),
    });
    vectors.horizontalRight = normalized(novacore::math::Vec3{
        -std::cos(yaw),
        0.0F,
        std::sin(yaw),
    });
    return vectors;
}

PlayerInputCommand commandRelativeToView(PlayerInputCommand command, const PlayerViewComponent& view) {
    const auto vectors = viewVectors(view);
    // Keep local commands on the same axis domain as sanitizeMatchCommand.
    const auto axis = [](float v) { return std::isfinite(v) ? std::clamp(v, -1.F, 1.F) : 0.F; };
    const novacore::math::Vec2 local{axis(command.move.x), axis(command.move.y)};
    // Limit the stick in its local plane. Clipping individual world axes
    // changes the heading of a diagonal dash as the camera turns.
    const float lengthSquared = local.lengthSquared();
    const float scale = lengthSquared > 1.0F ? 1.0F / std::sqrt(lengthSquared) : 1.0F;
    const auto worldMove =
        (vectors.horizontalRight * (local.x * scale)) +
        (vectors.horizontalForward * (local.y * scale));

    command.move = {worldMove.x, worldMove.z};
    return command;
}

} // namespace nemisis::player
