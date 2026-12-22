#include "nemisis/input/InputBindings.hpp"
#include "nemisis/input/InputCommandBuilder.hpp"
#include "nemisis/input/GameplayInputBuffer.hpp"
#include "nemisis/settings/GameSettings.hpp"
#include "novacore/core/FixedStep.hpp"

#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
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

void testMovementActionsBuildCommand() {
    auto actionMap = nemisis::input::createDefaultActionMap();
    novacore::platform::InputSnapshot snapshot;
    snapshot.setButton(
        {novacore::platform::InputControlKind::KeyboardKey, nemisis::input::key_codes::W},
        true,
        novacore::platform::InputDeviceKind::KeyboardMouse);
    snapshot.setButton(
        {novacore::platform::InputControlKind::KeyboardKey, nemisis::input::key_codes::D},
        true,
        novacore::platform::InputDeviceKind::KeyboardMouse);

    actionMap.update(snapshot);
    const auto command = nemisis::input::buildPlayerInputCommand(actionMap, 42);

    expect(command.tick == 42, "input command keeps tick");
    expect(command.move.x > 0.9F, "right action maps to positive x movement");
    expect(command.move.y > 0.9F, "forward action maps to positive y movement");
}

void testPressedActionsBuildCommand() {
    auto actionMap = nemisis::input::createDefaultActionMap();
    novacore::platform::InputSnapshot snapshot;
    snapshot.setButton(
        {novacore::platform::InputControlKind::KeyboardKey, nemisis::input::key_codes::LeftAlt},
        true,
        novacore::platform::InputDeviceKind::KeyboardMouse);
    snapshot.setButton(
        {novacore::platform::InputControlKind::MouseButton, nemisis::input::mouse_codes::Left},
        true,
        novacore::platform::InputDeviceKind::KeyboardMouse);

    actionMap.update(snapshot);
    const auto command = nemisis::input::buildPlayerInputCommand(actionMap, 7);

    expect(command.dashPressed, "dash pressed maps to input command");
    expect(command.fireHeld, "fire held maps to input command");
    expect(command.device == novacore::platform::InputDeviceKind::KeyboardMouse, "device remains keyboard/mouse");
}

void testHeldActionsBuildCommand() {
    auto actionMap = nemisis::input::createDefaultActionMap();
    novacore::platform::InputSnapshot snapshot;
    snapshot.setButton(
        {novacore::platform::InputControlKind::KeyboardKey, nemisis::input::key_codes::Space},
        true,
        novacore::platform::InputDeviceKind::KeyboardMouse);
    snapshot.setButton(
        {novacore::platform::InputControlKind::KeyboardKey, nemisis::input::key_codes::C},
        true,
        novacore::platform::InputDeviceKind::KeyboardMouse);
    snapshot.setButton(
        {novacore::platform::InputControlKind::KeyboardKey, nemisis::input::key_codes::R},
        true,
        novacore::platform::InputDeviceKind::KeyboardMouse);

    actionMap.update(snapshot);
    const auto command = nemisis::input::buildPlayerInputCommand(actionMap, 8);

    expect(command.jumpPressed && command.jumpHeld, "jump reports pressed and held on first frame");
    expect(command.mantlePressed && command.mantleHeld, "mantle shares jump hold intent");
    expect(command.slidePressed && command.slideHeld, "slide reports pressed and held");
    expect(command.reloadPressed && command.reloadHeld, "reload reports pressed and held");

    snapshot.beginFrame();
    actionMap.update(snapshot);
    const auto held = nemisis::input::buildPlayerInputCommand(actionMap, 9);
    expect(!held.jumpPressed && held.jumpHeld, "held jump does not repeat pressed");
    expect(!held.slidePressed && held.slideHeld, "held slide does not repeat pressed");
    expect(!held.reloadPressed && held.reloadHeld, "held reload does not repeat pressed");
}

void testControllerActionsBuildCommand() {
    auto actionMap = nemisis::input::createDefaultActionMap();
    novacore::platform::InputSnapshot snapshot;
    snapshot.setAxis(
        {novacore::platform::InputControlKind::GamepadAxis, nemisis::input::gamepad_axes::LeftX},
        0.75F,
        novacore::platform::InputDeviceKind::Controller);
    snapshot.setAxis(
        {novacore::platform::InputControlKind::GamepadAxis, nemisis::input::gamepad_axes::LeftY},
        -0.5F,
        novacore::platform::InputDeviceKind::Controller);
    snapshot.setAxis(
        {novacore::platform::InputControlKind::GamepadAxis, nemisis::input::gamepad_axes::RightTrigger},
        1.0F,
        novacore::platform::InputDeviceKind::Controller);

    actionMap.update(snapshot);
    const auto command = nemisis::input::buildPlayerInputCommand(actionMap, 13);

    expect(command.move.x > 0.7F, "left stick x maps to movement x");
    expect(command.move.y > 0.4F, "left stick y maps to movement y");
    expect(command.fireHeld, "right trigger maps to fire");
    expect(command.device == novacore::platform::InputDeviceKind::Controller, "controller input becomes command device");
}

void testControllerDeadzoneDoesNotMove() {
    auto actionMap = nemisis::input::createDefaultActionMap();
    novacore::platform::InputSnapshot snapshot;
    snapshot.setAxis(
        {novacore::platform::InputControlKind::GamepadAxis, nemisis::input::gamepad_axes::LeftX},
        0.04F,
        novacore::platform::InputDeviceKind::Controller);

    actionMap.update(snapshot);
    const auto command = nemisis::input::buildPlayerInputCommand(actionMap, 14);

    expect(command.move.x == 0.0F, "left stick deadzone suppresses movement x");
}

void testMouseLookBuildsCommand() {
    auto actionMap = nemisis::input::createDefaultActionMap();
    novacore::platform::InputSnapshot snapshot;
    snapshot.addAxisDelta(
        {novacore::platform::InputControlKind::MouseAxis, nemisis::input::mouse_axes::X},
        10.0F,
        novacore::platform::InputDeviceKind::KeyboardMouse);
    snapshot.addAxisDelta(
        {novacore::platform::InputControlKind::MouseAxis, nemisis::input::mouse_axes::Y},
        -5.0F,
        novacore::platform::InputDeviceKind::KeyboardMouse);

    actionMap.update(snapshot);
    const auto command = nemisis::input::buildPlayerInputCommand(actionMap, 15);

    expect(command.look.x > 0.9F, "mouse x builds positive look x");
    expect(command.look.y > 0.4F, "mouse y builds positive look y with inverted scale");
}

void testControllerLookBuildsCommand() {
    auto actionMap = nemisis::input::createDefaultActionMap();
    novacore::platform::InputSnapshot snapshot;
    snapshot.setAxis(
        {novacore::platform::InputControlKind::GamepadAxis, nemisis::input::gamepad_axes::RightX},
        0.5F,
        novacore::platform::InputDeviceKind::Controller);
    snapshot.setAxis(
        {novacore::platform::InputControlKind::GamepadAxis, nemisis::input::gamepad_axes::RightY},
        -0.5F,
        novacore::platform::InputDeviceKind::Controller);

    actionMap.update(snapshot);
    const auto command = nemisis::input::buildPlayerInputCommand(actionMap, 16);

    expect(command.look.x > 1.1F, "right stick x builds look x");
    expect(command.look.y > 0.9F, "right stick y builds look y");
    expect(command.device == novacore::platform::InputDeviceKind::Controller, "controller look becomes command device");
}

void testLookSensitivitySettingsScaleCommand() {
    auto actionMap = nemisis::input::createDefaultActionMap();
    novacore::platform::InputSnapshot snapshot;
    snapshot.addAxisDelta(
        {novacore::platform::InputControlKind::MouseAxis, nemisis::input::mouse_axes::X},
        10.0F,
        novacore::platform::InputDeviceKind::KeyboardMouse);
    snapshot.addAxisDelta(
        {novacore::platform::InputControlKind::MouseAxis, nemisis::input::mouse_axes::Y},
        -10.0F,
        novacore::platform::InputDeviceKind::KeyboardMouse);
    snapshot.setButton(
        // Exercise the raw SDL right-click that Window forwards into the input snapshot.
        {novacore::platform::InputControlKind::MouseButton, 3},
        true,
        novacore::platform::InputDeviceKind::KeyboardMouse);

    nemisis::settings::GameSettings settings{};
    settings.mouse.sensitivityX = 2.0F;
    settings.mouse.sensitivityY = 1.5F;
    settings.mouse.adsMultiplier = 0.5F;

    actionMap.update(snapshot);
    const auto command = nemisis::input::buildPlayerInputCommand(actionMap, 17, settings);

    expect(command.adsHeld, "settings scale test holds ADS");
    expect(command.look.x > 0.99F && command.look.x < 1.01F, "mouse x is scaled by sensitivity and ADS multiplier");
    expect(command.look.y > 0.74F && command.look.y < 0.76F, "mouse y is scaled by sensitivity and ADS multiplier");
}

void testWeaponInteractionActionsBuildCommand() {
    auto actionMap = nemisis::input::createDefaultActionMap();
    novacore::platform::InputSnapshot snapshot;
    snapshot.setButton(
        {novacore::platform::InputControlKind::KeyboardKey, nemisis::input::key_codes::F},
        true,
        novacore::platform::InputDeviceKind::KeyboardMouse);
    snapshot.setButton(
        {novacore::platform::InputControlKind::KeyboardKey, nemisis::input::key_codes::Digit4},
        true,
        novacore::platform::InputDeviceKind::KeyboardMouse);
    snapshot.setButton(
        {novacore::platform::InputControlKind::KeyboardKey, nemisis::input::key_codes::Digit5},
        true,
        novacore::platform::InputDeviceKind::KeyboardMouse);
    snapshot.setButton(
        {novacore::platform::InputControlKind::KeyboardKey, nemisis::input::key_codes::Digit6},
        true,
        novacore::platform::InputDeviceKind::KeyboardMouse);

    actionMap.update(snapshot);
    const auto command = nemisis::input::buildPlayerInputCommand(actionMap, 18);

    expect(command.pickupWeaponPressed, "pickup weapon maps to input command");
    expect(command.switchWeaponPrimaryPressed, "primary weapon switch maps to input command");
    expect(command.switchWeaponSmgPressed, "smg weapon switch maps to input command");
    expect(command.switchWeaponSidearmPressed, "sidearm weapon switch maps to input command");
}

void testDevRangeUtilityActionsAreBound() {
    auto actionMap = nemisis::input::createDefaultActionMap();
    novacore::platform::InputSnapshot snapshot;
    snapshot.setButton(
        {novacore::platform::InputControlKind::KeyboardKey, nemisis::input::key_codes::V},
        true,
        novacore::platform::InputDeviceKind::KeyboardMouse);

    actionMap.update(snapshot);
    expect(
        actionMap.stateOrDefault(nemisis::input::actions::CycleDrillVariant).pressed,
        "cycle drill variant is bound for dev range gameplay");
}

void testGameplayInputBufferCarriesEdgesAcrossFrameBeforeFixedTick() {
    auto actionMap = nemisis::input::createDefaultActionMap();
    nemisis::input::GameplayInputBuffer buffer;
    novacore::platform::InputSnapshot snapshot;
    snapshot.setButton(
        {novacore::platform::InputControlKind::KeyboardKey, nemisis::input::key_codes::Space},
        true,
        novacore::platform::InputDeviceKind::KeyboardMouse);
    snapshot.setButton(
        {novacore::platform::InputControlKind::KeyboardKey, nemisis::input::key_codes::R},
        true,
        novacore::platform::InputDeviceKind::KeyboardMouse);

    actionMap.update(snapshot);
    buffer.captureFrame(actionMap);
    expect(buffer.hasPendingEdges(), "gameplay input buffer captures jump/reload frame edges");

    snapshot.beginFrame();
    snapshot.setButton(
        {novacore::platform::InputControlKind::KeyboardKey, nemisis::input::key_codes::Space},
        false,
        novacore::platform::InputDeviceKind::KeyboardMouse);
    snapshot.setButton(
        {novacore::platform::InputControlKind::KeyboardKey, nemisis::input::key_codes::R},
        false,
        novacore::platform::InputDeviceKind::KeyboardMouse);
    actionMap.update(snapshot);

    auto command = nemisis::input::buildPlayerInputCommand(actionMap, 19);
    expect(!command.jumpPressed && !command.reloadPressed, "base command no longer sees one-frame edge after release");

    buffer.captureFrame(actionMap);
    command = buffer.consumeTick(actionMap, 19);
    expect(command.jumpPressed, "buffer restores jump edge for the next fixed tick");
    expect(command.doubleJumpPressed, "buffer restores shared double-jump edge for the next fixed tick");
    expect(command.reloadPressed, "buffer restores reload edge for the next fixed tick");
    expect(!buffer.hasPendingEdges(), "gameplay input buffer consumes latched edges exactly once");

    const auto secondCommand = buffer.consumeTick(actionMap, 20);
    expect(!secondCommand.jumpPressed && !secondCommand.reloadPressed, "consumed input buffer does not repeat edges");
}

void testLatestWeaponSelectionBeforeFixedTick() {
    using namespace nemisis::input;
    using namespace novacore::platform;
    auto actions = createDefaultActionMap();
    GameplayInputBuffer buffer;
    InputSnapshot snapshot;
    const InputControl primary{InputControlKind::KeyboardKey, key_codes::Digit4};
    const InputControl smg{InputControlKind::KeyboardKey, key_codes::Digit5};
    const InputControl sidearm{InputControlKind::KeyboardKey, key_codes::Digit6};
    const InputControl reload{InputControlKind::KeyboardKey, key_codes::R};
    const auto capture = [&] {
        actions.update(snapshot);
        buffer.captureFrame(actions);
        snapshot.beginFrame();
    };

    snapshot.setButton(primary, true, InputDeviceKind::KeyboardMouse);
    snapshot.setButton(reload, true, InputDeviceKind::KeyboardMouse);
    capture();
    snapshot.setButton(smg, true, InputDeviceKind::KeyboardMouse);
    capture();
    snapshot.setButton(sidearm, true, InputDeviceKind::KeyboardMouse);
    capture();
    capture(); // A quiet render frame must retain the newest choice.
    const auto first = buffer.consumeTick(actions, 41);
    expect(first.switchWeaponSidearmPressed && !first.switchWeaponPrimaryPressed && !first.switchWeaponSmgPressed,
           "only the latest slot selection reaches the fixed tick");
    expect(first.reloadPressed, "a newer slot selection preserves unrelated input edges");
    const auto next = buffer.consumeTick(actions, 42);
    expect(!next.switchWeaponPrimaryPressed && !next.switchWeaponSmgPressed && !next.switchWeaponSidearmPressed,
           "held slot keys do not repeat their selection in catch-up ticks");
}

void testSlotSelectionRespectsLoadout() {
    using namespace nemisis::input;
    using namespace novacore::platform;
    auto actions = createDefaultActionMap();
    GameplayInputBuffer match;
    GameplayInputBuffer range;
    InputSnapshot snapshot;
    for (const auto key : {key_codes::Digit6, key_codes::Digit5}) {
        snapshot.beginFrame();
        snapshot.setButton({InputControlKind::KeyboardKey, key}, true, InputDeviceKind::KeyboardMouse);
        actions.update(snapshot);
        match.captureFrame(actions, {}, WeaponSlots::PrimaryAndSidearm);
        range.captureFrame(actions);
    }
    const auto matchTick = match.consumeTick(actions, 12);
    const auto rangeTick = range.consumeTick(actions, 12);
    expect(matchTick.switchWeaponSidearmPressed && !matchTick.switchWeaponSmgPressed,
           "the unavailable match SMG cannot cancel a pending sidearm switch");
    expect(rangeTick.switchWeaponSmgPressed && !rangeTick.switchWeaponSidearmPressed,
           "the available range SMG supersedes a pending sidearm switch");
}

void testMouseDisplacementAcrossRenderRates() {
    using namespace nemisis::input;
    using namespace novacore::platform;
    for (const int framesPerSecond : {30, 60, 144, 240}) {
        auto actions = createDefaultActionMap();
        GameplayInputBuffer buffer;
        InputSnapshot snapshot;
        novacore::core::FixedStepAccumulator clock({60.0, 0.25});
        novacore::math::Vec2 total{};
        const auto advance = [&](double seconds) {
            clock.advance(seconds);
            while (clock.shouldStep()) {
                const auto command = buffer.consumeTick(actions, clock.consumedSteps());
                total.x += command.look.x;
                total.y += command.look.y;
                clock.consumeStep();
            }
        };

        // Follow Application's order: advance pending fixed ticks, then poll this frame's input.
        // The same 240 horizontal and -120 vertical counts arrive over one second.
        int sentCounts = 0;
        for (int frame = 1; frame <= framesPerSecond; ++frame) {
            advance(1.0 / framesPerSecond);
            snapshot.beginFrame();
            const int nextCounts = (240 * frame) / framesPerSecond;
            const float dx = static_cast<float>(nextCounts - sentCounts);
            sentCounts = nextCounts;
            snapshot.addAxisDelta({InputControlKind::MouseAxis, mouse_axes::X}, dx, InputDeviceKind::KeyboardMouse);
            snapshot.addAxisDelta({InputControlKind::MouseAxis, mouse_axes::Y}, -dx * 0.5F, InputDeviceKind::KeyboardMouse);
            actions.update(snapshot);
            buffer.captureFrame(actions);
        }
        advance(0.10); // Last poll is followed by several catch-up ticks.
        expect(std::abs(total.x - 24.0F) < 0.0001F && std::abs(total.y - 12.0F) < 0.0001F,
               "physical mouse displacement is consumed exactly once at 30/60/144/240 Hz and through a hitch");
    }
}

void testMixedLookSourcesAndShortTriggerTap() {
    using namespace nemisis::input;
    using namespace novacore::platform;
    auto actions = createDefaultActionMap();
    InputSnapshot snapshot;
    GameplayInputBuffer buffer;
    nemisis::settings::GameSettings settings{};
    settings.mouse.sensitivityX = 2.0F;
    settings.mouse.adsMultiplier = 0.5F;
    settings.mouse.invertY = true;
    settings.controller.lookSensitivityX = 3.0F;
    const InputControl stick{InputControlKind::GamepadAxis, gamepad_axes::RightX};
    const InputControl ads{InputControlKind::MouseButton, mouse_codes::Right};
    const InputControl fire{InputControlKind::MouseButton, mouse_codes::Left};
    const InputControl mouseX{InputControlKind::MouseAxis, mouse_axes::X};
    const InputControl mouseY{InputControlKind::MouseAxis, mouse_axes::Y};

    snapshot.setAxis(stick, 0.5F, InputDeviceKind::Controller);
    snapshot.addAxisDelta(mouseX, 10.0F, InputDeviceKind::KeyboardMouse);
    snapshot.addAxisDelta(mouseY, 4.0F, InputDeviceKind::KeyboardMouse);
    snapshot.setButton(ads, true, InputDeviceKind::KeyboardMouse);
    snapshot.setButton(fire, true, InputDeviceKind::KeyboardMouse);
    actions.update(snapshot);
    buffer.captureFrame(actions, settings);

    snapshot.beginFrame();
    snapshot.addAxisDelta(mouseX, -3.0F, InputDeviceKind::KeyboardMouse);
    snapshot.setButton(ads, false, InputDeviceKind::KeyboardMouse);
    snapshot.setButton(fire, false, InputDeviceKind::KeyboardMouse);
    actions.update(snapshot);
    buffer.captureFrame(actions, settings);

    const auto first = buffer.consumeTick(actions, 1);
    const auto second = buffer.consumeTick(actions, 2);
    // Mouse x: 1.0 under ADS and -0.6 after release. Stick x: 0.5 * 2.4 * 3 per tick.
    expect(std::abs(first.look.x - 4.0F) < 0.0001F && std::abs(first.look.y - 0.2F) < 0.0001F,
           "mouse and stick can share an axis and use their own sensitivity and ADS timing");
    expect(std::abs(second.look.x - 3.6F) < 0.0001F && second.look.y == 0.0F,
           "only the held stick repeats during catch-up");
    expect(first.fireHeld && !second.fireHeld && !first.adsHeld,
           "a completed trigger tap survives until one simulation tick and ADS releases normally");

    snapshot.beginFrame();
    snapshot.setAxis(stick, 0.0F, InputDeviceKind::Controller);
    actions.update(snapshot);
    buffer.captureFrame(actions, settings);
    expect(buffer.consumeTick(actions, 3).look.x == 0.0F, "releasing the stick stops its turn");

    snapshot.beginFrame();
    snapshot.setAxis(stick, 0.5F, InputDeviceKind::Controller);
    snapshot.addAxisDelta(mouseX, 10.0F, InputDeviceKind::KeyboardMouse);
    snapshot.setButton(fire, true, InputDeviceKind::KeyboardMouse);
    snapshot.setButton(fire, false, InputDeviceKind::KeyboardMouse);
    actions.update(snapshot);
    buffer.captureFrame(actions, settings);
    buffer.clear();
    const auto afterClear = buffer.consumeTick(actions, 4);
    expect(afterClear.look.lengthSquared() == 0.0F && !afterClear.fireHeld,
           "clearing gameplay input discards pending look and tap at a menu or map boundary");
}

void testDirectionalTraversalChords() {
    using namespace nemisis::input;
    using namespace novacore::platform;
    auto map = createDefaultActionMap();
    InputSnapshot snapshot;
    GameplayInputBuffer buffer;
    const auto key = [&](std::uint16_t code, bool down) {
        snapshot.setButton({InputControlKind::KeyboardKey, code}, down, InputDeviceKind::KeyboardMouse);
    };
    const auto tap = [&](std::uint16_t code) { key(code, true); key(code, false); };
    const auto poll = [&] {
        map.update(snapshot);
        buffer.captureFrame(map);
        snapshot.beginFrame();
    };

    key(key_codes::D, true);
    key(key_codes::LeftAlt, true);
    poll();
    key(key_codes::D, false);
    key(key_codes::LeftAlt, false);
    poll();
    poll();
    const auto dash = buffer.consumeTick(map, 1);
    expect(dash.dashPressed && dash.move.x == 1.F && dash.move.y == 0.F,
           "release-only polls retain a co-pressed strafe dash");
    expect(buffer.consumeTick(map, 2).move.lengthSquared() == 0.F, "a completed chord leaves no movement tail");

    tap(key_codes::Space);
    tap(key_codes::W);
    poll();
    tap(key_codes::A);
    poll();
    poll();
    const auto jump = buffer.consumeTick(map, 3);
    expect(jump.jumpPressed && jump.doubleJumpPressed && jump.mantlePressed && !jump.jumpHeld &&
           jump.move.x == -1.F && jump.move.y == 0.F, "a newer steer replaces the whole vector before jump");

    tap(key_codes::D);
    tap(key_codes::C);
    poll();
    tap(key_codes::A);
    tap(key_codes::D);
    poll();
    const auto slide = buffer.consumeTick(map, 4);
    expect(slide.slidePressed && !slide.slideHeld && !slide.crouchHeld && slide.move.lengthSquared() == 0.F,
           "opposing inputs explicitly cancel pending direction without creating a hold");

    const InputControl stick{InputControlKind::GamepadAxis, gamepad_axes::LeftX};
    const InputControl button{InputControlKind::GamepadButton, gamepad_buttons::A};
    snapshot.setAxis(stick, -.36F, InputDeviceKind::Controller);
    snapshot.setButton(button, true, InputDeviceKind::Controller);
    poll();
    snapshot.setAxis(stick, .48F, InputDeviceKind::Controller);
    poll();
    snapshot.setAxis(stick, 0.F, InputDeviceKind::Controller);
    snapshot.setButton(button, false, InputDeviceKind::Controller);
    poll();
    const auto analog = buffer.consumeTick(map, 5);
    expect(analog.jumpPressed && analog.move.x == .48F, "released analog chord preserves the last active strength");

    tap(key_codes::W);
    poll();
    expect(buffer.consumeTick(map, 6).move.lengthSquared() == 0.F, "ordinary movement remains level-driven");
    tap(key_codes::Space);
    tap(key_codes::D);
    poll();
    buffer.clear();
    const auto cleared = buffer.consumeTick(map, 7);
    expect(!cleared.jumpPressed && cleared.move.lengthSquared() == 0.F, "clearing drops direction with its pulse");

    tap(key_codes::Digit6);
    tap(key_codes::Digit5);
    poll();
    const auto slot = buffer.consumeTick(map, 8);
    expect(slot.switchWeaponSmgPressed && !slot.switchWeaponSidearmPressed && !slot.switchWeaponPrimaryPressed,
           "simultaneous range keys use established primary, SMG, sidearm priority");
}

enum class JumpPoll { NoJump, WithDash, AfterDash };

void testHeldForwardWithBriefStrafe(JumpPoll timing) {
    using namespace nemisis::input;
    using namespace novacore::platform;
    for (const int side : {-1, 1}) {
        for (const int extraPolls : {0, 1, 3}) {
            for (const bool releaseInPoll : {true, false}) {
                auto map = createDefaultActionMap();
                InputSnapshot snapshot;
                GameplayInputBuffer buffer;
                const auto key = [&](std::uint16_t code, bool down) {
                    snapshot.setButton({InputControlKind::KeyboardKey, code}, down, InputDeviceKind::KeyboardMouse);
                };
                const auto poll = [&] {
                    map.update(snapshot);
                    buffer.captureFrame(map);
                    snapshot.beginFrame();
                };
                key(key_codes::W, true);
                poll();
                const auto strafe = side > 0 ? key_codes::D : key_codes::A;
                key(strafe, true);
                key(key_codes::LeftAlt, true);
                if (!releaseInPoll) poll();
                key(strafe, false);
                key(key_codes::LeftAlt, false);
                if (timing == JumpPoll::AfterDash) poll();
                if (timing != JumpPoll::NoJump) {
                    key(key_codes::Space, true);
                    key(key_codes::Space, false);
                }
                poll();
                for (int i = 0; i < extraPolls; ++i) poll();
                const auto dash = buffer.consumeTick(map, 1);
                const auto held = buffer.consumeTick(map, 2);
                expect(dash.dashPressed && dash.move.x == side && dash.move.y == 1.F,
                       "a held forward key cannot erase either side of a short diagonal dash");
                expect(dash.jumpPressed == (timing != JumpPoll::NoJump) && !held.jumpPressed,
                       "a jump shares the correct dash tick across poll boundaries");
                expect(!held.dashPressed && held.move.x == 0.F && held.move.y == 1.F,
                       "only forward remains after the dash tick");
                key(strafe, true);
                key(strafe, false);
                key(key_codes::LeftAlt, true);
                key(key_codes::LeftAlt, false);
                poll();
                key(key_codes::LeftAlt, true);
                key(key_codes::LeftAlt, false);
                poll();
                const auto redirected = buffer.consumeTick(map, 3);
                expect(redirected.dashPressed && redirected.move.x == 0.F && redirected.move.y == 1.F,
                       "a second dash can replace a pending direction");
            }
        }
    }
}

void testChordsAcrossFixedStepBoundaries() {
    using namespace nemisis::input;
    using namespace novacore::platform;
    constexpr std::array intervals{.004, .011, .038, .006, .015};
    for (const int hz : {60, 120, 165, 240, 0}) {
        auto map = createDefaultActionMap();
        GameplayInputBuffer buffer;
        InputSnapshot snapshot;
        novacore::core::FixedStepAccumulator clock({60., .25});
        const auto tap = [&](InputControl control) {
            snapshot.setButton(control, true, InputDeviceKind::KeyboardMouse);
            snapshot.setButton(control, false, InputDeviceKind::KeyboardMouse);
        };
        bool sent = false;
        int noSteps = 0, catchUp = 0, ticks = 0;
        for (unsigned frame = 0; frame < 100 && ticks < 9; ++frame) {
            clock.advance(hz ? 1. / hz : intervals[frame % intervals.size()]);
            const int before = ticks;
            while (clock.shouldStep()) {
                const auto cmd = buffer.consumeTick(map, ++ticks);
                clock.consumeStep();
                const bool edge = ticks == 5;
                expect(cmd.fireHeld == edge && cmd.reloadPressed == edge && cmd.dashPressed == edge &&
                       cmd.switchWeaponPrimaryPressed == edge && !cmd.switchWeaponSmgPressed &&
                       !cmd.switchWeaponSidearmPressed && !cmd.adsHeld, "one poll owns one set of action edges");
                expect(cmd.move.x == (edge ? 1.F : 0.F) && cmd.move.y == (edge ? 1.F : 0.F),
                       "a diagonal dash survives a same-poll release exactly once");
            }
            if (before == ticks) ++noSteps;
            if (ticks - before > 1) ++catchUp;
            snapshot.beginFrame();
            if (ticks == 4 && !sent) {
                sent = true;
                for (auto key : {key_codes::W, key_codes::D, key_codes::LeftAlt, key_codes::R,
                                 key_codes::Digit4, key_codes::Digit5, key_codes::Digit6})
                    tap({InputControlKind::KeyboardKey, key});
                tap({InputControlKind::MouseButton, mouse_codes::Left});
                tap({InputControlKind::MouseButton, mouse_codes::Right});
            }
            map.update(snapshot);
            buffer.captureFrame(map, {}, WeaponSlots::PrimaryAndSidearm);
        }
        expect(sent && ticks >= 9 && (hz == 60 || noSteps > 0) && (hz != 0 || catchUp > 0),
               "poll follows fixed ticks across 60/120/165/240 Hz and irregular presentations");
    }
}

} // namespace

int main() {
    testMovementActionsBuildCommand();
    testPressedActionsBuildCommand();
    testHeldActionsBuildCommand();
    testControllerActionsBuildCommand();
    testControllerDeadzoneDoesNotMove();
    testMouseLookBuildsCommand();
    testControllerLookBuildsCommand();
    testLookSensitivitySettingsScaleCommand();
    testWeaponInteractionActionsBuildCommand();
    testDevRangeUtilityActionsAreBound();
    testGameplayInputBufferCarriesEdgesAcrossFrameBeforeFixedTick();
    testLatestWeaponSelectionBeforeFixedTick();
    testSlotSelectionRespectsLoadout();
    testMouseDisplacementAcrossRenderRates();
    testMixedLookSourcesAndShortTriggerTap();
    testDirectionalTraversalChords();
    for (const auto timing : {JumpPoll::NoJump, JumpPoll::WithDash, JumpPoll::AfterDash})
        testHeldForwardWithBriefStrafe(timing);
    testChordsAcrossFixedStepBoundaries();

    if (failures > 0) {
        std::cerr << failures << " input command test(s) failed\n";
        return EXIT_FAILURE;
    }

    std::cout << "Nemisis input command tests passed\n";
    return EXIT_SUCCESS;
}
