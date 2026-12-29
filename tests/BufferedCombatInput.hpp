#pragma once

#include "../game/src/input/GameplayEdges.hpp"
#include "novacore/core/FixedStep.hpp"

#include <array>
#include <cstdint>
#include <string>
#include <string_view>

namespace nemisis::buffered_tests {

enum class Course { Wall, Landing, Rebound };

struct Scenario {
    Course course;
    int side;
    bool covered;
    bool tactical = false;
};

// Small action map for the match-only target. The input-command suite also
// exercises these pulses through createDefaultActionMap and the public buffer.
class RouteInput final {
    using Control = novacore::platform::InputControl;
    using Kind = novacore::platform::InputControlKind;
    using Device = novacore::platform::InputDeviceKind;

    static constexpr Control key(std::uint16_t code) { return {Kind::KeyboardKey, code}; }
    static constexpr Control trigger{Kind::MouseButton, input::mouse_codes::Left};
    static constexpr Control aim{Kind::MouseButton, input::mouse_codes::Right};

public:
    explicit RouteInput(Scenario scenario) : scenario_(scenario) {
        using namespace input;
        const auto bind = [&](std::string_view action, Control control) {
            map_.bind({std::string(action), control});
        };
        bind(actions::MoveForward, key(key_codes::W));
        bind(actions::MoveRight, key(key_codes::D));
        bind(actions::MoveLeft, key(key_codes::A));
        bind(actions::Sprint, key(key_codes::LeftShift));
        // The standard keyboard binds both. Also retain the normal-sprint
        // launch speed of the existing wall-to-ramp contact regression.
        if (scenario.tactical) bind(actions::TacticalSprint, key(key_codes::LeftShift));
        bind(actions::Jump, key(key_codes::Space));
        bind(actions::DoubleJump, key(key_codes::Space));
        bind(actions::Mantle, key(key_codes::Space));
        bind(actions::Slide, key(key_codes::C));
        bind(actions::Dash, key(key_codes::LeftAlt));
        bind(actions::Fire, trigger);
        bind(actions::Ads, aim);
        bind(actions::Reload, key(key_codes::R));
        bind(actions::SwitchWeaponPrimary, key(key_codes::Digit4));
        bind(actions::SwitchWeaponSidearm, key(key_codes::Digit6));
    }

    void poll(unsigned completed) {
        snapshot_.beginFrame();
        const auto next = completed + 1U;
        const bool first = next != lastPoll_;
        lastPoll_ = next;
        if (scenario_.course == Course::Wall) wall(next, first);
        else landing(next, first);
        map_.update(snapshot_);
        input::captureGameplayEdges(pending_, map_, input::WeaponSlots::PrimaryAndSidearm);
    }

    player::PlayerInputCommand consume(unsigned tick) {
        player::PlayerInputCommand cmd{};
        cmd.tick = tick;
        cmd.look = pending_.mouseLookDelta;
        input::sampleGameplayLevels(map_, cmd);
        input::consumeGameplayEdges(pending_, cmd);
        return cmd;
    }

private:
    void hold(Control c, bool down) { snapshot_.setButton(c, down, Device::KeyboardMouse); }
    void tap(Control c) { hold(c, true); hold(c, false); }

    void wall(unsigned next, bool first) {
        using namespace input::key_codes;
        hold(key(W), next <= 30);
        hold(key(LeftShift), next < 30);
        hold(key(D), next >= 33 && (next < 72 ? scenario_.side > 0 : scenario_.side < 0));
        hold(key(A), next >= 33 && (next < 72 ? scenario_.side < 0 : scenario_.side > 0));
        hold(aim, (next >= 29 && next <= 31) || (next >= 41 && next <= 44) || next == 70 || next == 71);
        hold(trigger, next >= 41 && next <= 50);
        if (!first) return;
        if (next == 21 || next == 30 || next == 69) tap(key(Space));
        if (next == 35 || next == 51) tap(key(Digit6));
        if (next == 40 || next == 52) tap(key(Digit4));
        if (next == 39 || next == 75) tap(key(R));
        if (next == 30 || next == 31 || next == 35 || next == 39 || next == 51 ||
            next == 61 || next == 71 || next == 75) tap(trigger);
    }

    void landing(unsigned next, bool first) {
        using namespace input::key_codes;
        hold(key(C), true);
        hold(aim, next >= 22 && next <= 24);
        if (!first) return;
        if (next == 24) {
            if (scenario_.course == Course::Rebound) tap(key(Space));
            tap(key(Digit4));
            tap(key(Digit6));
            tap(trigger);
        }
        if (next == 25) {
            // Ordered after the shot, just before a three-step catch-up.
            pending_.mouseLookDelta.x = -20.F * scenario_.side;
            tap(key(W));
            tap(key(scenario_.side > 0 ? D : A));
            tap(key(LeftAlt));
            tap(trigger);
        }
        if (next == 28) { tap(key(R)); tap(trigger); }
        if (next == 30 || next == 32) { tap(key(Digit6)); tap(trigger); }
        if (next == 31 || next == 33) { tap(key(Digit4)); tap(trigger); }
    }

    Scenario scenario_;
    unsigned lastPoll_ = 0;
    novacore::platform::InputSnapshot snapshot_;
    novacore::platform::InputActionMap map_;
    input::GameplayInputBufferState pending_{};
};

// The irregular period spans ten ticks with a three-tick hitch after 4,
// multiple empty polls and a fractional phase to stay clear of FP boundaries.
// All scripted changes occur in actual polls, never inside catch-up batches.
template<class Step>
bool driveRoute(Scenario scenario, int hz, Step step) {
    constexpr std::array periods{.125, .5, .375, .25, .75, 1., .125, .625, .25, 3., 1., 1., 1.};
    novacore::core::FixedStepAccumulator clock({60., .25});
    RouteInput input(scenario);
    unsigned tick = 0, hitches = 0, quiet = 0;
    const unsigned end = scenario.course == Course::Wall ? (scenario.tactical ? 52U : 80U) : 34U;
    if (!hz) clock.advance(.125 / 60.);
    input.poll(0);
    for (unsigned frame = 0; frame < 500 && tick < end; ++frame) {
        clock.advance(hz ? 1. / hz : periods[frame % periods.size()] / 60.);
        const auto before = tick;
        while (clock.shouldStep() && tick < end) {
            if (!step(input.consume(++tick))) return false;
            clock.consumeStep();
        }
        if (tick == before) ++quiet;
        if (tick - before == 3) ++hitches;
        input.poll(tick);
    }
    return tick == end && (hz == 60 || quiet > 0) && (hz != 0 || hitches >= 2);
}

} // namespace nemisis::buffered_tests
