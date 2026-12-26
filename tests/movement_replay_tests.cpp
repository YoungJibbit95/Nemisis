#include "nemisis/movement/MovementSystem.hpp"
#include "nemisis/input/GameplayInputBuffer.hpp"
#include "nemisis/input/InputBindings.hpp"
#include "nemisis/player/PlayerView.hpp"
#include "nemisis/movement/MovementConfig.hpp"

#include "novacore/core/ConfigDocument.hpp"
#include "novacore/core/FixedStep.hpp"
#include "novacore/physics/CharacterController.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string_view>
#include <vector>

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
    const float delta = actual > expected ? actual - expected : expected - actual;
    expect(delta <= tolerance, message);
}

void testSprintReplay() {
    nemisis::movement::MovementSystem movement;
    nemisis::movement::PlayerMovementState state{};
    nemisis::player::PlayerInputCommand command{};
    command.move = novacore::math::Vec2{0.0F, 1.0F};
    command.sprintHeld = true;

    constexpr float dt = 1.0F / 60.0F;
    for (int i = 0; i < 90; ++i) {
        command.tick = static_cast<std::uint64_t>(i);
        state = movement.simulate(state, command, dt);
    }

    expect(state.position.z > movement.tuning().sprintSpeed, "accelerated sprint covers meaningful distance after 1.5s");
    expectNear(state.velocity.z, movement.tuning().sprintSpeed, 0.05F, "sprint replay converges to sprint speed");
    expect(state.mode == nemisis::movement::MovementMode::Grounded, "sprint replay stays grounded");
}

void testGroundAccelerationAndFrictionReplay() {
    nemisis::movement::MovementSystem movement;
    nemisis::movement::PlayerMovementState state{};
    nemisis::player::PlayerInputCommand command{};
    command.move = novacore::math::Vec2{0.0F, 1.0F};

    constexpr float dt = 1.0F / 60.0F;
    state = movement.simulate(state, command, dt);
    expect(state.velocity.z > 0.0F, "first movement tick accelerates forward");
    expect(state.velocity.z < movement.tuning().walkSpeed, "first movement tick does not snap to full speed");

    for (int i = 0; i < 30; ++i) {
        state = movement.simulate(state, command, dt);
    }
    expectNear(state.velocity.z, movement.tuning().walkSpeed, 0.05F, "ground acceleration reaches walk speed");

    command.move = {};
    const float speedBeforeFriction = state.velocity.z;
    state = movement.simulate(state, command, dt);
    expect(state.velocity.z < speedBeforeFriction, "friction slows player when input is released");
}

void testJumpDoubleJumpReplay() {
    nemisis::movement::MovementSystem movement;
    nemisis::movement::PlayerMovementState state{};
    nemisis::player::PlayerInputCommand command{};
    constexpr float dt = 1.0F / 60.0F;

    command.jumpPressed = true;
    state = movement.simulate(state, command, dt);
    expect(state.mode == nemisis::movement::MovementMode::Airborne, "jump enters airborne mode");
    expectNear(
        state.velocity.y,
        movement.tuning().jumpVelocity + (movement.tuning().gravity * dt),
        0.01F,
        "ground jump applies tuned 1.75x-height launch velocity before gravity integration");
    expect(!state.groundJumpAvailable, "ground jump is consumed after first jump");
    expect(state.hasDoubleJump, "double jump is available after first jump");
    expect(state.jumpBufferRemaining <= 0.0001F, "ground jump consumes jump buffer");
    expect(state.coyoteTimeRemaining <= 0.0001F, "ground jump consumes coyote time");

    command.jumpPressed = false;
    command.doubleJumpPressed = true;
    state = movement.simulate(state, command, dt);
    expect(!state.hasDoubleJump, "double jump is consumed");
    expect(!state.groundJumpAvailable, "double jump does not refresh ground jump");
    expect(state.tech.doubleJumpPlatformThrown, "double jump throws energy platform cue");
    expect(state.tech.energyPlatformSeconds > 0.0F, "double jump platform cue starts timer");
    for (int i = 0; i < 3; ++i) {
        state = movement.simulate(state, {}, dt);
    }
    expectNear(state.velocity.y, movement.tuning().doubleJumpImpulse, 0.001F,
               "the platform refreshes upward velocity on boot contact");
}

void testSecondSpacePressUsesAirJumpNotCoyoteGroundJump() {
    nemisis::movement::MovementSystem movement;
    nemisis::movement::PlayerMovementState state{};
    nemisis::player::PlayerInputCommand command{};
    constexpr float dt = 1.0F / 60.0F;

    command.jumpPressed = true;
    command.doubleJumpPressed = true;
    state = movement.simulate(state, command, dt);
    expect(!state.groundJumpAvailable, "first space press consumes ground jump even when double-jump action shares the key");

    command = {};
    for (int i = 0; i < 4; ++i) {
        state = movement.simulate(state, command, dt);
    }

    const float upwardVelocityBeforeSecondPress = state.velocity.y;
    command.jumpPressed = true;
    command.doubleJumpPressed = true;
    state = movement.simulate(state, command, dt);

    expect(!state.hasDoubleJump, "second space press consumes air jump");
    expect(!state.groundJumpAvailable, "second space press does not reopen ground jump while airborne");
    expect(state.tech.doubleJumpPlatformThrown, "second space press triggers energy platform cue");
    for (int i = 0; i < 3; ++i) {
        state = movement.simulate(state, {}, dt);
    }
    expect(state.velocity.y > upwardVelocityBeforeSecondPress + 0.5F, "the second space press boosts on boot contact");
}

void testBufferedDoubleJumpSurvivesCoyoteWindow() {
    nemisis::movement::MovementSystem movement;
    nemisis::movement::PlayerMovementState state{};
    state.position = {0.0F, 1.2F, 0.0F};
    state.velocity = {0.0F, 1.0F, 0.0F};
    state.mode = nemisis::movement::MovementMode::Airborne;
    state.hasDoubleJump = true;
    state.groundJumpAvailable = false;
    state.coyoteTimeRemaining = 0.04F;

    nemisis::player::PlayerInputCommand command{};
    command.jumpPressed = true;
    command.doubleJumpPressed = true;

    constexpr float dt = 1.0F / 60.0F;
    state = movement.simulate(state, command, dt);
    expect(state.hasDoubleJump, "air jump is not consumed while coyote timer blocks it");
    expect(state.doubleJumpBufferRemaining > 0.0F, "double jump press is buffered through coyote window");

    command = {};
    for (int i = 0; i < 4; ++i) {
        state = movement.simulate(state, command, dt);
    }

    expect(!state.hasDoubleJump, "buffered double jump fires once coyote window expires");
    expect(state.doubleJumpBufferRemaining <= 0.0001F, "buffered double jump is consumed after firing");
    for (int i = 0; i < 3; ++i) {
        state = movement.simulate(state, {}, dt);
    }
    expect(state.velocity.y > 6.0F, "buffered double jump applies upward impulse on platform contact");
    expect(state.tech.energyPlatformSeconds > 0.0F, "buffered double jump still emits energy platform cue");
}

void testCoyoteJumpReplay() {
    nemisis::movement::MovementSystem movement;
    nemisis::movement::PlayerMovementState state{};
    state.position = {0.0F, 0.20F, 0.0F};
    state.velocity = {2.0F, -0.5F, 0.0F};
    state.mode = nemisis::movement::MovementMode::Airborne;
    state.coyoteTimeRemaining = 0.06F;

    nemisis::player::PlayerInputCommand command{};
    command.jumpPressed = true;

    const auto jumped = movement.simulate(state, command, 1.0F / 60.0F);

    expect(jumped.mode == nemisis::movement::MovementMode::Airborne, "coyote jump stays airborne after launch");
    expectNear(jumped.velocity.y, movement.tuning().jumpVelocity + (movement.tuning().gravity / 60.0F), 0.01F, "coyote jump applies launch velocity before gravity");
    expect(jumped.jumpBufferRemaining <= 0.0001F, "coyote jump consumes jump buffer");
    expect(jumped.coyoteTimeRemaining <= 0.0001F, "coyote jump consumes coyote timer");
}

void testThrownHoloStepReplay() {
    using namespace nemisis::movement;
    MovementSystem movement;
    constexpr float dt = 1.0F / 60.0F;
    PlayerMovementState start{};
    start.mode = MovementMode::Airborne;
    start.position = {5.0F, 3.0F, -2.0F};
    start.velocity = {7.0F, -3.0F, 0.0F};
    start.airborneTimeSeconds = 0.3F;
    start.groundJumpAvailable = false;
    nemisis::player::PlayerInputCommand press{};
    press.doubleJumpPressed = true;
    const auto released = movement.simulate(start, press, dt, {1.0F, 0.0F, 0.0F});
    expect(released.holoStep.active && released.tech.energyPlatformInFlight && !released.hasDoubleJump,
           "air-jump input releases one projectile immediately");
    expect(released.holoStep.position.x > released.position.x + 0.6F &&
               released.holoStep.position.y > released.position.y + 1.0F,
           "release follows the player's facing and starts above boot height");
    expect(released.velocity.y < 0.0F, "a falling player receives no impulse on release");
    auto state = released;
    auto replay = released;
    for (int tick = 2; tick <= 4; ++tick) {
        const auto previous = state;
        state = movement.simulate(state, press, dt);
        replay = movement.simulate(replay, {}, dt);
        expect(!state.tech.doubleJumpPlatformThrown, "repeated input cannot throw a second projectile");
        expect(state.tech.energyPlatformCenter.y < previous.tech.energyPlatformCenter.y,
               "the rendered projectile descends each fixed tick");
        expectNear(state.holoStep.velocity.y - previous.holoStep.velocity.y, movement.tuning().gravity * dt,
                   0.0001F, "projectile flight integrates gravity");
        expect(state.holoStep.active == (tick < 4), "boot-plane crossing occurs on the fourth tick");
    }
    expectNear(state.velocity.y, movement.tuning().doubleJumpImpulse, 0.0001F, "contact supplies the tuned upward impulse");
    expect(!state.tech.energyPlatformInFlight && !state.hasDoubleJump, "deployed step cannot recharge the air jump");
    expect((state.position - replay.position).lengthSquared() == 0.0F &&
               (state.tech.energyPlatformCenter - replay.tech.energyPlatformCenter).lengthSquared() == 0.0F &&
               state.velocity.y == replay.velocity.y, "replaying a saved flight reproduces position, contact and boost");
    const auto center = state.tech.energyPlatformCenter;
    state = movement.simulate(state, {}, dt);
    expect((state.tech.energyPlatformCenter - center).lengthSquared() == 0.0F &&
               state.position.y > center.y, "deployed step stays at the contact point as the player rises");

    auto missed = released;
    missed.velocity.x = -9.0F; // The owner changes direction after release.
    for (int tick = 2; tick <= 4; ++tick) {
        missed = movement.simulate(missed, {}, dt);
    }
    expect(!missed.holoStep.active && missed.velocity.y < 0.0F, "missing the footprint cannot grant a boost");
    start.position.y = 0.12F;
    state = movement.simulate(start, press, dt);
    for (int tick = 2; tick <= 5; ++tick) {
        state = movement.simulate(state, {}, dt);
    }
    expect(state.mode == MovementMode::Grounded && !state.holoStep.active && state.velocity.y == 0.0F,
           "landing before the projectile arrives cancels the pending boost");
}

void testJumpBufferReplay() {
    nemisis::movement::MovementSystem movement;
    nemisis::movement::PlayerMovementState state{};
    state.position = {0.0F, 0.08F, 0.0F};
    state.velocity = {0.0F, -2.0F, 0.0F};
    state.mode = nemisis::movement::MovementMode::Airborne;
    state.hasDoubleJump = false;

    nemisis::player::PlayerInputCommand command{};
    command.jumpPressed = true;
    state = movement.simulate(state, command, 1.0F / 60.0F);
    expect(state.jumpBufferRemaining > 0.0F, "airborne jump without double jump starts buffer");

    state.mode = nemisis::movement::MovementMode::Grounded;
    state.position.y = 0.0F;
    state.velocity.y = 0.0F;
    command.jumpPressed = false;
    state = movement.simulate(state, command, 1.0F / 60.0F);
    expect(state.mode == nemisis::movement::MovementMode::Airborne, "landing consumes buffered jump on next tick");
    expect(state.velocity.y > 0.0F, "buffered jump launches upward");
}

void testLandingConsumesBufferedJumpImmediately() {
    nemisis::movement::MovementSystem movement;
    nemisis::movement::PlayerMovementState state{};
    state.position = {0.0F, 0.02F, 0.0F};
    state.velocity = {0.0F, -2.4F, 0.0F};
    state.mode = nemisis::movement::MovementMode::Airborne;
    state.hasDoubleJump = false;

    nemisis::player::PlayerInputCommand command{};
    command.jumpPressed = true;

    const auto jumped = movement.simulate(state, command, 1.0F / 60.0F);

    expect(jumped.mode == nemisis::movement::MovementMode::Airborne, "same-tick landing buffer launches instead of eating jump");
    expect(jumped.position.y <= 0.001F, "same-tick buffered launch starts from grounded foot position");
    expect(jumped.velocity.y > movement.tuning().jumpVelocity - 0.05F, "same-tick buffered launch applies full jump velocity");
    expect(jumped.jumpBufferRemaining <= 0.0001F, "same-tick buffered launch consumes jump buffer");
    expect(jumped.hasDoubleJump, "same-tick buffered launch refreshes air jump");
}

void testSharedJumpOnDescent() {
    using namespace nemisis;
    using movement::MovementMode;
    constexpr float dt = 1.0F / 60.0F;
    const movement::MovementSystem motor;
    player::PlayerInputCommand press{};
    press.jumpPressed = press.doubleJumpPressed = press.jumpHeld = true;
    player::PlayerInputCommand held{};
    held.jumpHeld = true;
    movement::PlayerMovementState start{};
    start.mode = MovementMode::Airborne;
    start.groundJumpAvailable = false;
    start.airborneTimeSeconds = 0.3F;
    start.velocity = {3, -3, 0};
    start.position.y = 0.12F;

    // The platform needs four ticks, the floor only three. Space/A shares
    // the two bindings. Holding it after the first edge cannot add a jump.
    auto state = motor.simulate(start, press, dt);
    expect(state.holoStep.active && !state.hasDoubleJump && state.jumpBufferRemaining > 0.0F,
        "a descending throw reserves its charge and keeps the unspent ground edge");
    state = motor.simulate(state, held, dt);
    expect(state.holoStep.active && state.velocity.y < 0 && state.position.y > 0,
        "no impulse is granted before support");
    state = motor.simulate(state, held, dt);
    expect(state.mode == MovementMode::Airborne && !state.landedThisTick &&
           state.position.y == 0 && state.velocity.y == motor.tuning().jumpVelocity &&
           state.hasDoubleJump && !state.groundJumpAvailable && !state.holoStep.active &&
           !state.tech.energyPlatformInFlight && state.tech.energyPlatformSeconds == 0 &&
           state.jumpBufferRemaining == 0 && state.doubleJumpBufferRemaining == 0,
        "real support wins once and clears the pending throw without a false landing pulse");
    unsigned pulses = 0;
    for (int tick = 0; tick < 50; ++tick) {
        state = motor.simulate(state, held, dt);
        if (state.landedThisTick) ++pulses;
        expect(!state.tech.doubleJumpPlatformThrown, "holding jump cannot throw again");
    }
    expect(pulses == 1 && state.mode == MovementMode::Grounded, "a held edge cannot repeat on the next landing");

    start.position.y = 0.02F;
    const auto immediate = motor.simulate(start, press, dt);
    expect(immediate.velocity.y == motor.tuning().jumpVelocity && !immediate.tech.doubleJumpPlatformThrown,
        "a cancelled same-tick platform is not shown as a throw");
    start.position.y = 2.0F;
    state = motor.simulate(start, press, dt);
    for (int i = 0; i < 3; ++i) state = motor.simulate(state, held, dt);
    expect(state.velocity.y == motor.tuning().doubleJumpImpulse && !state.hasDoubleJump &&
           state.jumpBufferRemaining == 0 && !state.holoStep.active && state.tech.energyPlatformSeconds > 0,
        "unobstructed platform lift spends the edge instead of saving a second launch");

    // Walking off a ledge can leave the ability flag set after coyote time.
    start.groundJumpAvailable = true;
    start.hasDoubleJump = false;
    press.dashPressed = true;
    state = motor.simulate(start, press, dt);
    expect(state.velocity.y < 0 && state.jumpBufferRemaining > 0 && state.dashCooldownRemaining > 0,
        "a dash in free fall cannot turn an expired coyote jump into ground support");
    state = motor.simulate(state, held, dt);
    expect(state.velocity.y < 0 && !state.groundJumpAvailable,
        "the buffered edge cannot take a ground jump on the second airborne dash tick either");
}

void testDashDirectionAndDisplacement() {
    using namespace nemisis;
    constexpr float dt = 1.0F / 60.0F;
    movement::MovementSystem motor;
    player::PlayerInputCommand dash{};
    dash.dashPressed = true;
    struct Heading { float yaw, pitch, x, z; };
    for (Heading h : {Heading{0, 0, 0, 1}, {90, 89, 1, 0}, {180, -60, 0, -1}, {270, 20, -1, 0}}) {
        const auto forward = player::viewVectors({h.yaw, h.pitch}).forward;
        const auto next = motor.simulate({}, dash, dt, forward);
        expectNear(next.position.x, h.x * motor.tuning().dashImpulse * dt, 0.0001F,
                   "stationary dash follows horizontal facing in X");
        expectNear(next.position.z, h.z * motor.tuning().dashImpulse * dt, 0.0001F,
                   "stationary dash follows horizontal facing in Z");
    }

    movement::PlayerMovementState sprint{};
    sprint.velocity.z = motor.tuning().tacticalSprintSpeed;
    dash.move = {0, 1};
    dash.tacticalSprintHeld = true;
    const auto next = motor.simulate(sprint, dash, dt, {-1, 0, 0}, false);
    const float limit = motor.tuning().maxValidatedHorizontalSpeed;
    expectNear(next.position.z, limit * dt, 0.0001F, "sprint dash caps travel on its entry tick");
    expectNear(next.velocity.z, limit, 0.0001F, "sprint dash keeps move direction and reports capped speed");
    expectNear(next.position.x, 0, 0.0001F, "explicit dash input takes priority over facing");

    dash.move = {};
    const auto coast = motor.simulate(sprint, dash, dt, {-1, 0, 0});
    expectNear(coast.position.x, 0, 0.0001F, "coasting dash keeps preexisting horizontal momentum");
    expect(coast.position.z > 0, "coasting dash continues forward");
}

void testDashCooldownReplay() {
    nemisis::movement::MovementSystem movement;
    nemisis::movement::PlayerMovementState state{};
    nemisis::player::PlayerInputCommand command{};
    command.move = novacore::math::Vec2{1.0F, 0.0F};
    command.dashPressed = true;

    constexpr float dt = 1.0F / 60.0F;
    state = movement.simulate(state, command, dt);

    expect(state.dashCooldownRemaining > 0.0F, "dash starts cooldown");
    expect(state.velocity.x > movement.tuning().walkSpeed, "dash adds horizontal impulse");

    const float velocityAfterDash = state.velocity.x;
    state = movement.simulate(state, command, dt);
    expect(state.velocity.x <= velocityAfterDash + 0.001F, "dash cannot be repeated during cooldown");
}

void testSlideDurationAndSlideJumpReplay() {
    nemisis::movement::MovementSystem movement;
    nemisis::movement::PlayerMovementState state{};
    nemisis::player::PlayerInputCommand command{};
    command.move = novacore::math::Vec2{0.0F, 1.0F};

    constexpr float dt = 1.0F / 60.0F;
    for (int i = 0; i < 20; ++i) {
        state = movement.simulate(state, command, dt);
    }

    command.slidePressed = true;
    state = movement.simulate(state, command, dt);
    expect(state.mode == nemisis::movement::MovementMode::Sliding, "slide enters sliding mode");
    expect(state.slideTimeRemaining > 0.0F, "slide starts duration timer");
    const float slideSpeed = state.lastHorizontalSpeed;
    expect(slideSpeed > movement.tuning().sprintSpeed, "slide preserves burst speed");

    command.slidePressed = false;
    auto recoveryCommand = command;
    recoveryCommand.sprintHeld = true;
    auto recovery = state;
    float speedBeforeExit = 0.0F;
    for (int tick = 0; tick < 90 && recovery.mode == nemisis::movement::MovementMode::Sliding; ++tick) {
        speedBeforeExit = recovery.lastHorizontalSpeed;
        recovery = movement.simulate(recovery, recoveryCommand, dt);
    }
    expect(recovery.mode == nemisis::movement::MovementMode::Grounded &&
        recovery.lastHorizontalSpeed >= speedBeforeExit - 0.001F, "slide expiry carries momentum into the held sprint");
    for (int tick = 0; tick < 15; ++tick) {
        const float previousSpeed = recovery.lastHorizontalSpeed;
        recovery = movement.simulate(recovery, recoveryCommand, dt);
        expect(recovery.lastHorizontalSpeed >= previousSpeed - 0.001F &&
            recovery.lastHorizontalSpeed <= previousSpeed + movement.tuning().groundAcceleration * dt + 0.001F,
            "standing from a slide recovers sprint without braking or a one-tick impulse");
    }
    expectNear(recovery.lastHorizontalSpeed, movement.tuning().sprintSpeed, 0.001F,
        "holding sprint restores full speed after the slide");
    command.jumpPressed = true;
    state = movement.simulate(state, command, dt);
    expect(state.mode == nemisis::movement::MovementMode::Airborne, "jump from slide enters airborne mode");
    expect(state.velocity.y > 0.0F, "slide jump has upward velocity");
    expect(state.lastHorizontalSpeed > movement.tuning().sprintSpeed, "slide jump keeps momentum boost");
}

void testSlideBufferMakesSprintSlideReliable() {
    nemisis::movement::MovementSystem movement;
    nemisis::movement::PlayerMovementState state{};
    state.position = {0.0F, 0.08F, 0.0F};
    state.velocity = {0.0F, -1.0F, movement.tuning().sprintSpeed};
    state.mode = nemisis::movement::MovementMode::Airborne;

    nemisis::player::PlayerInputCommand command{};
    command.move = novacore::math::Vec2{0.0F, 1.0F};
    command.sprintHeld = true;
    command.slidePressed = true;
    command.slideHeld = true;

    constexpr float dt = 1.0F / 60.0F;
    state = movement.simulate(state, command, dt);
    expect(state.slideBufferRemaining > 0.0F, "airborne slide input starts slide buffer");
    expect(state.mode == nemisis::movement::MovementMode::Airborne, "airborne buffered slide waits for ground");

    command.slidePressed = false;
    state.position.y = 0.0F;
    state.velocity.y = 0.0F;
    state.mode = nemisis::movement::MovementMode::Grounded;
    state = movement.simulate(state, command, dt);

    expect(state.mode == nemisis::movement::MovementMode::Sliding, "landing with buffered sprint slide enters sliding");
    expect(state.slideBufferRemaining <= 0.0001F, "slide consumes buffer");
    expect(state.slideHeldConsumed, "held slide is latched after starting slide");
}

void testSlideSteeringAndBraking() {
    using namespace nemisis::movement;
    MovementSystem movement;
    constexpr float dt = 1.0F / 60.0F;
    PlayerMovementState slide{};
    slide.mode = MovementMode::Sliding;
    slide.velocity = {0, 0, 9};
    slide.slideTimeRemaining = 0.7F;
    const auto replay = [&](float side, float forward) {
        auto state = slide;
        nemisis::player::PlayerInputCommand command{};
        command.move = {side, forward};
        for (int tick = 0; tick < 8; ++tick) {
            state = movement.simulate(state, command, dt);
        }
        return state;
    };
    const auto coast = replay(0, 0);
    const auto fullStick = replay(1, 0);
    const auto quarterStick = replay(0.25F, 0);
    const auto brake = replay(0, -1);
    expectNear(coast.lastHorizontalSpeed, 9.0F - 8.0F * movement.tuning().slideFriction * dt, 0.001F,
               "unsteered slide loses the tuned friction per second");
    expect(fullStick.velocity.x > 0.7F && quarterStick.velocity.x > 0.15F &&
               quarterStick.velocity.x < fullStick.velocity.x * 0.35F, "analog pressure meters the carve");
    expect(fullStick.lastHorizontalSpeed > coast.lastHorizontalSpeed - 0.15F &&
               fullStick.lastHorizontalSpeed <= coast.lastHorizontalSpeed + 0.001F,
           "a lateral carve preserves most of the forward momentum without adding speed");
    expect(brake.velocity.z > 0.0F && brake.lastHorizontalSpeed < coast.lastHorizontalSpeed - 0.8F,
           "opposite input brakes the slide without reversing it");
    auto landing = slide;
    landing.mode = MovementMode::Airborne;
    landing.position.y = 0.01F;
    landing.velocity.y = -3.0F;
    nemisis::player::PlayerInputCommand press{};
    press.move = {0.7071F, 0.7071F};
    press.slidePressed = true;
    const auto caught = movement.simulate(landing, press, dt);
    expect(caught.landedThisTick && caught.mode == MovementMode::Sliding &&
               std::abs(caught.velocity.x) < 0.5F, "buffered landing keeps the incoming direction");
}

void testSprintSlideJumpAcrossFrameRates() {
    using namespace nemisis;
    constexpr float dt = 1.0F / 60.0F;
    std::vector<movement::PlayerMovementState> reference;
    for (int hz : {30, 60, 144}) {
        movement::MovementSystem movement;
        movement::PlayerMovementState state{};
        auto actions = input::createDefaultActionMap();
        novacore::platform::InputSnapshot snapshot;
        input::GameplayInputBuffer edges;
        novacore::core::FixedStepAccumulator clock({60.0, 0.25});
        std::vector<movement::PlayerMovementState> path;
        int launches = 0;
        while (path.size() < 100) {
            const auto nextTick = clock.consumedSteps();
            snapshot.beginFrame();
            const auto key = [&](std::uint16_t code, bool down) {
                snapshot.setButton({novacore::platform::InputControlKind::KeyboardKey, code}, down,
                    novacore::platform::InputDeviceKind::KeyboardMouse);
            };
            key(input::key_codes::W, true);
            key(input::key_codes::LeftShift, true);
            key(input::key_codes::D, nextTick >= 30 && nextTick < 40);
            key(input::key_codes::C, nextTick >= 30 && nextTick < 42);
            key(input::key_codes::Space, nextTick >= 40 && nextTick < 42);
            actions.update(snapshot);
            edges.captureFrame(actions);
            clock.advance(1.0 / hz);
            while (clock.shouldStep() && path.size() < 100) {
                const auto tick = clock.consumedSteps();
                const auto command = edges.consumeTick(actions, tick);
                launches += command.jumpPressed;
                state = movement.simulate(state, player::commandRelativeToView(command, {}), dt);
                path.push_back(state);
                clock.consumeStep();
            }
        }
        expect(launches == 1, "one physical jump edge reaches exactly one fixed tick");
        expect(path[30].mode == movement::MovementMode::Sliding && std::abs(path[30].velocity.x) < 0.001F,
               "slide starts immediately along the sprint when the player also presses strafe");
        expect(path[40].mode == movement::MovementMode::Airborne && path[40].velocity.y > 0.0F &&
                   path[40].lastHorizontalSpeed > path[39].lastHorizontalSpeed,
               "the slide jump responds on the command tick and carries the carved momentum");
        expect(path[41].hasDoubleJump && !path[41].holoStep.active,
               "holding the launch button into a catch-up tick preserves the air jump");
        expect(path.back().mode == movement::MovementMode::Grounded, "the chain returns to the ground");
        if (reference.empty()) {
            reference = path;
        } else {
            for (std::size_t tick = 0; tick < path.size(); ++tick) {
                const auto& a = reference[tick];
                const auto& b = path[tick];
                if (a.mode != b.mode || a.landedThisTick != b.landedThisTick ||
                    (a.position - b.position).lengthSquared() != 0.0F ||
                    (a.velocity - b.velocity).lengthSquared() != 0.0F) {
                    std::cerr << "First divergent slide replay tick " << tick << " at " << hz << " Hz\n";
                    expect(false, "30/60/144 Hz agree on each sprint, slide, jump and landing tick");
                    break;
                }
            }
        }
    }
}

void testWallRunContactAndWallJumpReplay() {
    nemisis::movement::MovementSystem movement;
    nemisis::movement::PlayerMovementState state{};
    state.position = {0.0F, 1.1F, 0.0F};
    state.velocity = {0.0F, -1.0F, 4.0F};
    state.mode = nemisis::movement::MovementMode::Airborne;
    state.airborneTimeSeconds = 0.25F;

    nemisis::player::PlayerInputCommand command{};
    command.move = novacore::math::Vec2{0.0F, 1.0F};

    constexpr float dt = 1.0F / 60.0F;
    state = movement.applyWallRunContact(
        state,
        command,
        nemisis::movement::WallRunContact{
            true,
            {1.0F, 0.0F, 0.0F},
            {0.0F, 0.0F, 1.0F},
        },
        dt);

    expect(state.mode == nemisis::movement::MovementMode::WallRunning, "wallrun contact enters wallrunning mode");
    expect(state.hasWallRunContact, "wallrun contact marks telemetry flag");
    expect(state.wallRunTimeRemaining > 1.0F, "wallrun contact starts timer");
    expect(state.velocity.z > 4.0F, "wallrun contact accelerates along wall tangent");
    expect(state.velocity.z < movement.tuning().wallRunSpeed, "wallrun entry avoids an instant speed snap");
    expect(state.tech.wallRunArmTriggerPressed, "wallrun contact presses arm gravity trigger cue");
    expect(state.tech.gravityInvertersActive, "wallrun contact activates gravity boot cue");

    command.jumpPressed = true;
    state = movement.simulate(state, command, dt);
    expect(state.mode == nemisis::movement::MovementMode::Airborne, "jumping from wallrun returns airborne");
    expect(state.velocity.x > movement.tuning().wallJumpImpulse - 0.1F, "wall jump pushes away from wall normal");
    expect(state.velocity.y > 4.0F, "wall jump gives upward impulse");
    expect(state.tech.wallJumpDetachTriggered, "wall jump triggers detach animation cue");
}

void testWallRunContactGraceReplay() {
    nemisis::movement::MovementSystem movement;
    nemisis::movement::PlayerMovementState state{};
    state.position = {0.0F, 1.1F, 0.0F};
    state.velocity = {0.0F, -0.8F, 6.0F};
    state.mode = nemisis::movement::MovementMode::Airborne;

    nemisis::player::PlayerInputCommand command{};
    command.move = novacore::math::Vec2{0.0F, 1.0F};

    constexpr float dt = 1.0F / 60.0F;
    state = movement.applyWallRunContact(
        state,
        command,
        nemisis::movement::WallRunContact{
            true,
            {1.0F, 0.0F, 0.0F},
            {0.0F, 0.0F, 1.0F},
        },
        dt);
    expect(state.wallRunContactGraceRemaining > 0.05F, "wallrun contact starts grace timer");

    state = movement.applyWallRunContact(
        state,
        command,
        nemisis::movement::WallRunContact{},
        dt);
    expect(state.mode == nemisis::movement::MovementMode::WallRunning, "wallrun grace survives a one-frame probe miss");
    expect(state.hasWallRunContact, "wallrun grace keeps contact telemetry active");

    command.jumpPressed = true;
    state = movement.simulate(state, command, dt);
    expect(state.wallRunDetachCooldownRemaining > 0.05F, "wall jump starts detach cooldown to prevent instant reattach jitter");
}

void testWallRunOnMirroredPanels() {
    using namespace nemisis::movement;
    using namespace novacore::physics;
    MovementSystem movement;
    constexpr float dt = 1.0F / 60.0F;
    for (float wallSide : {-1.0F, 1.0F}) {
        PhysicsWorld world;
        world.addStaticCollider({"panel", SurfaceKind::WallRun, {wallSide, 2.0F, 0.0F}, {0.18F, 2.0F, 4.0F}});
        auto tick = [&](PlayerMovementState state, const nemisis::player::PlayerInputCommand& command) {
            CharacterSweepQuery query{};
            query.startPosition = state.position;
            state = movement.simulate(state, command, dt);
            query.desiredDisplacement = state.position - query.startPosition;
            query.wallProbeDistance = movement.tuning().wallRunProbeDistance;
            query.enableStepUp = false;
            query.enableGroundSnap = false;
            const auto resolved = world.sweepCharacter(query).resolve;
            state.position = resolved.position;
            return movement.applyWallRunContact(state, command,
                {resolved.nearWallRunSurface, resolved.wallNormal, resolved.wallTangent}, dt);
        };

        PlayerMovementState start{};
        start.mode = MovementMode::Airborne;
        start.position = {wallSide * 0.4F, 2.0F, 0.0F};
        start.velocity = {wallSide * 7.0F, -2.0F, 0.0F};
        nemisis::player::PlayerInputCommand command{};
        auto frontal = tick(start, command);
        expect(frontal.mode == MovementMode::Airborne, "head-on panel impact cannot start a wallrun");
        expectNear(frontal.velocity.z, 0.0F, 0.0001F, "head-on impact adds no arbitrary sideways speed");

        auto distant = start;
        distant.position.x = 0.0F; // The capsule surface is 0.40 m away from the panel.
        distant.velocity = {0.0F, -2.0F, 6.0F};
        expect(tick(distant, command).mode == MovementMode::Airborne, "running through open air beside a panel cannot attach");

        for (float travel : {-1.0F, 1.0F}) {
            start.velocity = {0.0F, -2.0F, travel * 5.0F};
            command = {};
            auto run = tick(start, command);
            expect(run.mode == MovementMode::WallRunning, "parallel momentum catches either panel");
            // Hold toward the panel and slightly back, as a player can while looking across it.
            command.move = {wallSide, -travel * 0.05F};
            const auto next = tick(run, command);
            expectNear((next.velocity.z - run.velocity.z) * travel, movement.tuning().wallRunAcceleration * dt,
                       0.0001F, "sustained contact accelerates once along the incoming direction per tick");
            expectNear(next.velocity.y - run.velocity.y, movement.tuning().wallRunVerticalAcceleration * dt,
                       0.0001F, "sustained contact applies vertical acceleration once per tick");
            command.jumpPressed = true;
            const auto jump = tick(next, command);
            expect(jump.mode == MovementMode::Airborne && !jump.hasWallRunContact,
                   "wall jump detaches even while the panel is still in probe range");
            expect(jump.velocity.x * wallSide < -4.0F && jump.velocity.z * travel > 4.0F,
                   "wall jump travels away from either panel and preserves the run direction");
        }

        int referenceLanding = -1;
        novacore::math::Vec3 referenceEnd{};
        for (const int frameHz : {30, 60, 144}) {
            novacore::core::FixedStepAccumulator clock({60.0, 0.25});
            auto state = start;
            int landingTick = -1;
            while (clock.consumedSteps() < 90) {
                clock.advance(1.0 / frameHz);
                while (clock.shouldStep() && clock.consumedSteps() < 90) {
                    command = {};
                    command.tick = clock.consumedSteps();
                    command.jumpPressed = command.tick == 12;
                    state = tick(state, command);
                    if (command.jumpPressed) {
                        expect(state.tech.wallJumpDetachTriggered, "jump command detaches on tick 12 at every render rate");
                    }
                    if (state.landedThisTick) {
                        landingTick = static_cast<int>(command.tick);
                    }
                    clock.consumeStep();
                }
            }
            expect(landingTick > 12, "wall jump lands during the replay");
            if (frameHz == 30) {
                referenceLanding = landingTick;
                referenceEnd = state.position;
            } else {
                expect(landingTick == referenceLanding && (state.position - referenceEnd).lengthSquared() == 0.0F,
                       "30/60/144 Hz produce the same landing tick and position");
            }
        }
    }
}

void testMantleCandidateReplay() {
    nemisis::movement::MovementSystem movement;
    nemisis::movement::PlayerMovementState state{};
    state.position = {3.8F, 0.72F, -7.9F};
    state.velocity = {0.0F, -1.5F, 3.0F};
    state.mode = nemisis::movement::MovementMode::Airborne;

    nemisis::player::PlayerInputCommand command{};
    command.mantlePressed = true;

    state = movement.applyMantleCandidate(
        state,
        command,
        nemisis::movement::MantleCandidate{
            true,
            {3.8F, 1.30F, -6.95F},
            {0.0F, 0.0F, -1.0F},
        },
        1.0F / 60.0F);

    expect(state.mode == nemisis::movement::MovementMode::Mantling, "mantle candidate enters mantling mode");
    expect(state.mantleTargetPosition.y > 1.25F && state.mantleTargetPosition.y < 1.35F, "mantle candidate stores target top height");
    expect(state.position.y > 0.70F && state.position.y < 0.74F, "mantle candidate keeps current position until fixed tick interpolation");
    expect(state.velocity.lengthSquared() <= 0.0001F, "mantle candidate clears movement velocity");
    expect(state.mantleTimeRemaining > 0.0F, "mantle candidate starts exit timer");
    expect(state.mantleProgressSeconds <= 0.0001F, "mantle candidate starts interpolation progress at zero");
    expect(state.hasDoubleJump, "mantle candidate refreshes double jump on ledge");
    expect(state.tech.mantleClimbTriggered, "mantle candidate triggers climb cue");
    expect(nemisis::movement::dominantMovementTechCue(state.tech) == nemisis::movement::MovementTechCue::MantleClimb,
           "mantle climb becomes dominant tech cue");

    command.mantlePressed = false;
    for (int i = 0; i < 20; ++i) {
        state = movement.simulate(state, command, 1.0F / 60.0F);
    }
    expect(state.mode == nemisis::movement::MovementMode::Grounded, "mantle exits to grounded after timer");
    expect(state.position.y > 1.25F && state.position.y < 1.35F, "mantle exit lands exactly on target top height");
    expect(state.velocity.lengthSquared() <= 0.0001F, "mantle exit clears interpolation velocity");
}

void testCrouchTransitionReplay() {
    nemisis::movement::MovementSystem movement;
    nemisis::movement::PlayerMovementState state{};
    nemisis::player::PlayerInputCommand command{};
    command.move = {0.0F, 1.0F};
    command.crouchHeld = true;
    constexpr float dt = 1.0F / 60.0F;

    state = movement.simulate(state, command, dt);
    expect(state.crouched, "crouch press starts crouch state immediately");
    expect(state.crouchFraction > 0.0F && state.crouchFraction < 1.0F, "crouch height blends over fixed ticks");
    for (int tick = 0; tick < 12; ++tick) {
        state = movement.simulate(state, command, dt);
    }
    expectNear(state.crouchFraction, 1.0F, 0.001F, "crouch transition reaches deterministic full crouch");
    expect(state.lastHorizontalSpeed <= movement.tuning().crouchSpeed + 0.05F, "crouch transition uses crouched speed cap");

    command.crouchHeld = false;
    auto sprintCommand = command;
    sprintCommand.sprintHeld = true;
    const auto risingToSprint = movement.simulate(state, sprintCommand, dt);
    state = movement.simulate(state, command, dt);
    expect(state.crouchFraction > 0.0F && state.crouchFraction < 1.0F, "crouch release does not pop height in one tick");
    expect(risingToSprint.lastHorizontalSpeed > movement.tuning().crouchSpeed &&
        risingToSprint.lastHorizontalSpeed < movement.tuning().sprintSpeed,
        "speed recovers toward sprint as soon as the capsule begins to stand");
    for (int tick = 0; tick < 12; ++tick) {
        state = movement.simulate(state, command, dt);
    }
    expectNear(state.crouchFraction, 0.0F, 0.001F, "crouch exit converges on fixed-tick boundary");
    expect(!state.crouched, "crouch state clears after exit blend");
}

void testAirControlPreservesMomentumReplay() {
    nemisis::movement::MovementSystem movement;
    nemisis::movement::PlayerMovementState state{};
    state.position = {0.0F, 2.0F, 0.0F};
    state.velocity = {6.0F, 0.0F, 0.0F};
    state.mode = nemisis::movement::MovementMode::Airborne;
    state.groundJumpAvailable = false;

    nemisis::player::PlayerInputCommand command{};
    command.move = {0.0F, 1.0F};
    constexpr float dt = 1.0F / 60.0F;
    for (int tick = 0; tick < 20; ++tick) {
        state = movement.simulate(state, command, dt);
    }

    expect(state.velocity.z > 3.0F, "air acceleration adds deliberate forward authority");
    expect(state.velocity.x > 4.0F, "air control preserves meaningful inherited lateral momentum");
    expect(state.lastHorizontalSpeed <= movement.tuning().maxValidatedHorizontalSpeed + 0.001F,
           "air control remains inside validation speed envelope");
}

void testSimultaneousSlideJump() {
    using namespace nemisis::movement;
    const MovementSystem motor;
    const auto& tuning = motor.tuning();
    constexpr float dt = 1.F / 60.F;
    PlayerMovementState state;
    state.velocity.z = tuning.walkSpeed;
    nemisis::player::PlayerInputCommand command;
    command.jumpPressed = command.slidePressed = true;
    state = motor.simulate(state, command, dt);
    expect(state.mode == MovementMode::Airborne && state.velocity.y > 0.F &&
        state.slideTimeRemaining == 0.F && state.slideCooldownRemaining > 0.F,
        "simultaneous slide and jump launch immediately and spend the slide");
    const float entry = tuning.walkSpeed + tuning.slideImpulse;
    expectNear(state.lastHorizontalSpeed, entry, .0001F, "one tick cannot award both slide entry and exit boosts");
    expectNear(state.position.z, entry * dt, .0001F, "one slide impulse drives takeoff displacement");
    for (unsigned tick = 0; tick < 12; ++tick) {
        const float previous = state.lastHorizontalSpeed;
        state = motor.simulate(state, command, dt);
        expect(state.lastHorizontalSpeed <= previous, "repeated edges cannot stack air slide impulses");
    }
}

void testAirSteeringBudget() {
    using namespace nemisis::movement;
    MovementTuning tuning;
    tuning.airDrag = 0.F;
    MovementSystem motor(tuning);
    constexpr float dt = 1.F / 60.F;
    for (const float speed : {tuning.airMaxSpeed, tuning.slideMaxSpeed}) {
        PlayerMovementState state{};
        state.mode = MovementMode::Airborne;
        state.position.y = 100.F;
        state.velocity.z = speed;
        state.groundJumpAvailable = state.hasDoubleJump = false;
        nemisis::player::PlayerInputCommand command;
        // Alternating oblique inputs used to add forward speed on both halves
        // of a turn, even when already carrying a full slide jump.
        float peak = speed;
        for (int tick = 0; tick < 60; ++tick) {
            command.move = {tick % 2 == 0 ? 1.F : -1.F, .3F};
            const auto before = state.position;
            state = motor.simulate(state, command, dt);
            if (tick == 0) expect(state.velocity.x > .2F, "air steering acts in the current tick");
            peak = std::max(peak, state.lastHorizontalSpeed);
            expectNear((state.position.z - before.z) / dt, state.velocity.z, .0001F,
                       "air movement spends only the resolved velocity");
        }
        expectNear(peak, speed, .0002F, "changing air direction cannot pump speed past the carried budget");
        expectNear(state.lastHorizontalSpeed, speed, .0002F, "steering preserves faster inherited momentum");
    }
}

void testBriefWallContactTakeoff() {
    using namespace nemisis::movement;
    const MovementSystem motor;
    const auto& tuning = motor.tuning();
    constexpr float dt = 1.F / 60.F;
    for (const float side : {-1.F, 1.F}) {
        PlayerMovementState state;
        state.mode = MovementMode::Airborne;
        state.position.y = 2.F;
        state.velocity.z = tuning.wallRunEntryMinSpeed * side;
        const WallRunContact panel{true, {1,0,0}, {0,0,1}};
        state = motor.applyWallRunContact(state, {}, panel, dt);
        const float earned = state.velocity.z * side + tuning.wallRunAcceleration * dt;
        nemisis::player::PlayerInputCommand jump;
        jump.jumpPressed = true;
        state = motor.simulate(state, jump, dt);
        expectNear(state.velocity.z * side, earned, .0001F, "quick wall jump carries only earned tangent speed");
        expectNear(state.velocity.x, tuning.wallJumpImpulse, .0001F, "quick wall jump retains authored normal impulse");
        state = motor.applyWallRunContact(state, jump, panel, dt);
        expect(state.mode == MovementMode::Airborne && !state.hasWallRunContact,
               "same contact cannot reapply a wall impulse");
    }
}

void testLandingAndBufferedSlideTransitionReplay() {
    nemisis::movement::MovementSystem movement;
    nemisis::movement::PlayerMovementState hardLanding{};
    hardLanding.position = {0.0F, 0.05F, 0.0F};
    hardLanding.velocity = {0.0F, -10.0F, 0.0F};
    hardLanding.mode = nemisis::movement::MovementMode::Airborne;

    hardLanding = movement.simulate(hardLanding, {}, 1.0F / 60.0F);
    expect(hardLanding.landedThisTick, "floor crossing emits one deterministic landing tick");
    expect(hardLanding.lastLandingSpeed >= 10.0F, "landing records pre-resolution impact speed");
    expect(hardLanding.landingRecoveryRemaining > 0.0F, "hard landing starts bounded control recovery");
    hardLanding = movement.simulate(hardLanding, {}, 1.0F / 60.0F);
    expect(!hardLanding.landedThisTick, "landing pulse does not repeat while grounded");

    nemisis::movement::PlayerMovementState slideLanding{};
    slideLanding.position = {0.0F, 0.03F, 0.0F};
    slideLanding.velocity = {0.0F, -2.5F, movement.tuning().sprintSpeed};
    slideLanding.mode = nemisis::movement::MovementMode::Airborne;
    nemisis::player::PlayerInputCommand slide{};
    slide.move = {0.0F, 1.0F};
    slide.sprintHeld = true;
    slide.slidePressed = true;
    slide.slideHeld = true;
    slideLanding = movement.simulate(slideLanding, slide, 1.0F / 60.0F);
    expect(slideLanding.landedThisTick, "buffered slide landing records landing transition");
    expect(slideLanding.mode == nemisis::movement::MovementMode::Sliding,
           "buffered slide is consumed on the landing tick without grounded jitter");
    expect(slideLanding.lastHorizontalSpeed <= movement.tuning().slideMaxSpeed + 0.001F,
           "slide entry uses deterministic maximum speed");
}

void testWallRunTransitionDoesNotRetriggerReplay() {
    nemisis::movement::MovementSystem movement;
    nemisis::movement::PlayerMovementState state{};
    state.position = {0.0F, 1.2F, 0.0F};
    state.velocity = {0.0F, -0.5F, 5.0F};
    state.mode = nemisis::movement::MovementMode::Airborne;
    nemisis::player::PlayerInputCommand command{};
    command.move = {0.0F, 1.0F};
    const nemisis::movement::WallRunContact contact{true, {1.0F, 0.0F, 0.0F}, {0.0F, 0.0F, 1.0F}};
    constexpr float dt = 1.0F / 60.0F;

    state = movement.applyWallRunContact(state, command, contact, dt);
    expect(state.tech.wallRunArmTriggerPressed, "first wallrun contact emits entry cue");
    state = movement.simulate(state, command, dt);
    expect(!state.tech.wallRunArmTriggerPressed, "wallrun entry cue clears on following simulation tick");
    state = movement.applyWallRunContact(state, command, contact, dt);
    expect(!state.tech.wallRunArmTriggerPressed, "persistent wall contact does not retrigger entry cue");
    expect(state.mode == nemisis::movement::MovementMode::WallRunning, "persistent contact keeps stable wallrun mode");
}

void testIdenticalCommandReplayIsStable() {
    nemisis::movement::MovementSystem movement;
    std::vector<nemisis::player::PlayerInputCommand> commands(180);
    for (std::size_t tick = 0; tick < commands.size(); ++tick) {
        auto& command = commands[tick];
        command.tick = static_cast<std::uint64_t>(tick);
        command.move = tick < 120 ? novacore::math::Vec2{0.35F, 0.94F} : novacore::math::Vec2{-0.8F, 0.2F};
        command.sprintHeld = tick < 55;
        command.jumpPressed = tick == 32;
        command.doubleJumpPressed = tick == 58;
        command.slidePressed = tick == 110;
        command.slideHeld = tick >= 110 && tick < 126;
        command.crouchHeld = tick >= 125 && tick < 145;
        command.dashPressed = tick == 150;
    }

    const auto replay = [&](nemisis::movement::PlayerMovementState state) {
        for (const auto& command : commands) {
            state = movement.simulate(state, command, 1.0F / 60.0F);
        }
        return state;
    };
    const auto first = replay({});
    const auto second = replay({});
    expectNear(first.position.x, second.position.x, 0.000001F, "replayed x position is bit-stable within float epsilon");
    expectNear(first.position.y, second.position.y, 0.000001F, "replayed y position is bit-stable within float epsilon");
    expectNear(first.position.z, second.position.z, 0.000001F, "replayed z position is bit-stable within float epsilon");
    expectNear(first.velocity.x, second.velocity.x, 0.000001F, "replayed x velocity is stable");
    expectNear(first.velocity.z, second.velocity.z, 0.000001F, "replayed z velocity is stable");
    expect(first.mode == second.mode, "replayed movement mode is stable");
    expectNear(first.crouchFraction, second.crouchFraction, 0.000001F, "replayed crouch transition is stable");
}

void testMovementTuningConfigReplay() {
    constexpr std::string_view json = R"({
        "sprint_speed": 10.0,
        "ground": { "acceleration": 55.0, "turn_acceleration": 71.0, "friction": 12.0 },
        "slide": { "max_duration": 1.1, "min_entry_speed": 4.6, "max_speed": 12.0, "steering_acceleration": 9.0, "jump_boost": 3.0, "buffer_time": 0.18 },
        "dash": { "impulse": 12.0, "cooldown": 1.25 },
        "air": { "max_speed": 8.75, "drag": 0.2, "counter_acceleration": 29.0, "control": 0.5 },
        "double_jump": { "min_airborne_time": 0.04, "buffer_time": 0.19 },
        "jump": { "coyote_time": 0.12, "buffer_time": 0.14 },
        "wall_run": {
            "speed": 9.0,
            "max_speed": 11.0,
            "acceleration": 27.0,
            "max_duration": 1.5,
            "wall_jump_impulse": 7.0,
            "min_height": 0.7,
            "probe_distance": 0.6,
            "contact_grace": 0.11,
            "detach_cooldown": 0.18
        },
        "crouch": { "enter_time": 0.07, "exit_time": 0.13 },
        "landing": { "hard_speed": 9.0, "recovery_time": 0.2, "control_scale": 0.6 }
    })";

    novacore::core::ConfigDocument document;
    const auto result = novacore::core::parseJsonConfig(json, document);
    expect(result.ok(), "movement tuning json parses");

    const auto tuning = nemisis::movement::movementTuningFromConfig(document);
    expectNear(tuning.sprintSpeed, 10.0F, 0.001F, "sprint speed loads from config");
    expectNear(tuning.groundAcceleration, 55.0F, 0.001F, "ground acceleration loads from config");
    expectNear(tuning.groundTurnAcceleration, 71.0F, 0.001F, "ground turn acceleration loads from config");
    expectNear(tuning.slideMaxDurationSeconds, 1.1F, 0.001F, "slide duration loads from config");
    expectNear(tuning.slideJumpBoost, 3.0F, 0.001F, "slide jump boost loads from config");
    expectNear(tuning.slideBufferSeconds, 0.18F, 0.001F, "slide buffer loads from config");
    expectNear(tuning.slideMinEntrySpeed, 4.6F, 0.001F, "slide minimum entry speed loads from config");
    expectNear(tuning.slideMaxSpeed, 12.0F, 0.001F, "slide maximum speed loads from config");
    expectNear(tuning.dashImpulse, 12.0F, 0.001F, "dash impulse loads from config");
    expectNear(tuning.airMaxSpeed, 8.75F, 0.001F, "air max speed loads from config");
    expectNear(tuning.airCounterAcceleration, 29.0F, 0.001F, "air counter acceleration loads from config");
    expectNear(tuning.airControl, 0.5F, 0.001F, "air control loads from config");
    expectNear(tuning.wallRunSpeed, 9.0F, 0.001F, "wall run speed loads from config");
    expectNear(tuning.wallRunMaxSpeed, 11.0F, 0.001F, "wall run max speed loads from config");
    expectNear(tuning.wallRunAcceleration, 27.0F, 0.001F, "wall run acceleration loads from config");
    expectNear(tuning.coyoteTimeSeconds, 0.12F, 0.001F, "coyote time loads from config");
    expectNear(tuning.jumpBufferSeconds, 0.14F, 0.001F, "jump buffer loads from config");
    expectNear(tuning.doubleJumpMinAirborneSeconds, 0.04F, 0.001F, "double jump min airborne time loads from config");
    expectNear(tuning.doubleJumpBufferSeconds, 0.19F, 0.001F, "double jump buffer loads from config");
    expectNear(tuning.wallRunMinHeight, 0.7F, 0.001F, "wall run min height loads from config");
    expectNear(tuning.wallRunProbeDistance, 0.6F, 0.001F, "wall run probe distance loads from config");
    expectNear(tuning.wallRunContactGraceSeconds, 0.11F, 0.001F, "wall run contact grace loads from config");
    expectNear(tuning.wallRunDetachCooldownSeconds, 0.18F, 0.001F, "wall run detach cooldown loads from config");
    expectNear(tuning.crouchEnterSeconds, 0.07F, 0.001F, "crouch enter time loads from config");
    expectNear(tuning.crouchExitSeconds, 0.13F, 0.001F, "crouch exit time loads from config");
    expectNear(tuning.hardLandingRecoverySeconds, 0.2F, 0.001F, "landing recovery loads from config");
}

} // namespace

int main() {
    testSprintReplay();
    testGroundAccelerationAndFrictionReplay();
    testJumpDoubleJumpReplay();
    testSecondSpacePressUsesAirJumpNotCoyoteGroundJump();
    testBufferedDoubleJumpSurvivesCoyoteWindow();
    testThrownHoloStepReplay();
    testCoyoteJumpReplay();
    testJumpBufferReplay();
    testLandingConsumesBufferedJumpImmediately();
    testSharedJumpOnDescent();
    testDashDirectionAndDisplacement();
    testDashCooldownReplay();
    testSlideDurationAndSlideJumpReplay();
    testSlideBufferMakesSprintSlideReliable();
    testSlideSteeringAndBraking();
    testSprintSlideJumpAcrossFrameRates();
    testWallRunContactAndWallJumpReplay();
    testWallRunContactGraceReplay();
    testWallRunOnMirroredPanels();
    testMantleCandidateReplay();
    testCrouchTransitionReplay();
    testAirControlPreservesMomentumReplay();
    testSimultaneousSlideJump();
    testAirSteeringBudget();
    testBriefWallContactTakeoff();
    testLandingAndBufferedSlideTransitionReplay();
    testWallRunTransitionDoesNotRetriggerReplay();
    testIdenticalCommandReplayIsStable();
    testMovementTuningConfigReplay();

    if (failures > 0) {
        std::cerr << failures << " movement replay test(s) failed\n";
        return EXIT_FAILURE;
    }

    std::cout << "Nemisis movement replay tests passed\n";
    return EXIT_SUCCESS;
}
