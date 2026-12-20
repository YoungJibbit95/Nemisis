#include "nemisis/player/PlayerView.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string_view>

namespace {

int failures = 0;

void expect(bool condition, std::string_view message) {
    if (condition) {
        return;
    }

    ++failures;
    std::cerr << "[fail] " << message << '\n';
}

void expectNear(float actual, float expected, float tolerance, std::string_view message) {
    expect(std::abs(actual - expected) <= tolerance, message);
}

void testApplyLookWrapsYawAndClampsPitch() {
    nemisis::player::PlayerViewComponent view{};

    nemisis::player::applyLook(view, novacore::math::Vec2{190.0F, 120.0F});

    expectNear(view.yawDegrees, 170.0F, 0.001F, "positive human-right look wraps clockwise world yaw into signed range");
    expectNear(view.pitchDegrees, 89.0F, 0.001F, "pitch clamps upward");

    nemisis::player::applyLook(view, novacore::math::Vec2{0.0F, -220.0F});
    expectNear(view.pitchDegrees, -89.0F, 0.001F, "pitch clamps downward");
}

void testViewVectorsUseYaw() {
    nemisis::player::PlayerViewComponent view{};
    view.yawDegrees = 90.0F;

    const auto vectors = nemisis::player::viewVectors(view);

    expect(vectors.horizontalForward.x > 0.99F, "90 degree yaw forward points along x");
    expect(std::abs(vectors.horizontalForward.z) < 0.01F, "90 degree yaw forward has near-zero z");
    expect(vectors.horizontalRight.z > 0.99F, "proper camera right at 90 degree world yaw points positive z");
}

void testCommandMovesRelativeToView() {
    nemisis::player::PlayerViewComponent view{};
    view.yawDegrees = 90.0F;

    nemisis::player::PlayerInputCommand command{};
    command.move.y = 1.0F;

    const auto transformed = nemisis::player::commandRelativeToView(command, view);

    expect(transformed.move.x > 0.99F, "forward input becomes world x at 90 degree yaw");
    expect(std::abs(transformed.move.y) < 0.01F, "forward input loses world z at 90 degree yaw");
}

void testHumanRightMatchesProperCameraAtEveryYaw() {
    using namespace nemisis::player;
    const auto dot = [](novacore::math::Vec3 a, novacore::math::Vec3 b) {
        return a.x * b.x + a.y * b.y + a.z * b.z;
    };
    for (float yaw : {-179.F, -90.F, -37.F, 0.F, 48.F, 90.F, 179.F}) {
        PlayerViewComponent view{yaw, 25};
        const auto before = viewVectors(view);
        const auto f = before.horizontalForward;
        expectNear(before.horizontalRight.x, -f.z, .00001F, "camera right equals forward cross world-up X");
        expectNear(before.horizontalRight.z, f.x, .00001F, "camera right equals forward cross world-up Z");
        PlayerInputCommand rightInput; rightInput.move = {1, 0}; rightInput.look = {2, 0};
        const auto worldRight = commandRelativeToView(rightInput, view);
        expect(dot({worldRight.move.x, 0, worldRight.move.y}, before.horizontalRight) > .999F,
               "positive right strafe moves along the proper rendered camera right");
        expect(worldRight.look.x == rightInput.look.x, "wire input retains positive human-right look semantics");
        applyLook(view, rightInput.look);
        expect(dot(viewVectors(view).horizontalForward, before.horizontalRight) > .03F,
               "positive human-right look turns toward the same side as positive right strafe");
        PlayerInputCommand forwardInput; forwardInput.move = {0, 1};
        const auto worldForward = commandRelativeToView(forwardInput, PlayerViewComponent{yaw, -80});
        expect(dot({worldForward.move.x, 0, worldForward.move.y}, before.horizontalForward) > .999F,
               "world forward/yaw and horizontal movement remain independent of pitch");
    }
}

void testLocalRadialLimitPreservesHeading() {
    using namespace nemisis::player;
    constexpr std::array<novacore::math::Vec2, 8> samples{{
        {1, 1}, {-1, 1}, {1, -1}, {-1, -1}, {.35F, -.6F}, {-.95F, .85F}, {0, 0}, {0, .1F}}};
    for (int degree = -180; degree <= 180; ++degree) {
        const float yaw = static_cast<float>(degree);
        const PlayerViewComponent view{yaw, -63.F};
        const auto basis = viewVectors(view);
        for (const auto move : samples) {
            PlayerInputCommand cmd{};
            cmd.tick = 117;
            cmd.move = move;
            cmd.look = {-2.F, .3F};
            cmd.fireHeld = cmd.adsHeld = cmd.dashPressed = true;
            const auto result = commandRelativeToView(cmd, view);
            const auto component = [&](novacore::math::Vec3 axis) {
                return result.move.x * axis.x + result.move.y * axis.z;
            };
            const float length = std::hypot(move.x, move.y);
            const float divisor = std::max(1.F, length);
            expectNear(component(basis.horizontalRight), move.x / divisor, .00001F, "camera-right intent");
            expectNear(component(basis.horizontalForward), move.y / divisor, .00001F, "camera-forward intent");
            expectNear(std::hypot(result.move.x, result.move.y), std::min(length, 1.F), .00001F,
                       "analog strength up to the unit circle at any heading");
            expect(result.tick == cmd.tick && result.look.x == cmd.look.x && result.look.y == cmd.look.y &&
                   result.fireHeld && result.adsHeld && result.dashPressed, "rotation preserves action and aim");
        }
    }
}

void testInvalidAxesCannotPoisonLaterCommands() {
    using namespace nemisis::player;
    const auto nan = std::numeric_limits<float>::quiet_NaN();
    const auto infinity = std::numeric_limits<float>::infinity();
    PlayerInputCommand cmd{};
    cmd.move = {nan, .25F};
    auto move = commandRelativeToView(cmd, {}).move;
    expect(move.x == 0.F && move.y == .25F, "a malformed side axis leaves valid analog motion intact");
    cmd.move = {-infinity, infinity};
    expect(commandRelativeToView(cmd, {}).move.lengthSquared() == 0.F, "infinite axes yield neutral motion");
    PlayerViewComponent view{15.F, 20.F};
    applyLook(view, {nan, infinity});
    applyLook(view, {3.F, -1.F});
    expect(view.yawDegrees == 12.F && view.pitchDegrees == 19.F, "a later look survives malformed displacement");
    applyLook(view, {1092.F, 0.F});
    expect(view.yawDegrees == 0.F, "a multi-turn displacement retains its signed remainder");
}

} // namespace

int main() {
    testApplyLookWrapsYawAndClampsPitch();
    testViewVectorsUseYaw();
    testCommandMovesRelativeToView();
    testHumanRightMatchesProperCameraAtEveryYaw();
    testLocalRadialLimitPreservesHeading();
    testInvalidAxesCannotPoisonLaterCommands();

    if (failures > 0) {
        std::cerr << failures << " player view test(s) failed\n";
        return EXIT_FAILURE;
    }

    std::cout << "Nemisis player view tests passed\n";
    return EXIT_SUCCESS;
}
