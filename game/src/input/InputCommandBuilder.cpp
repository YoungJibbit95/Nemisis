#include "nemisis/input/InputCommandBuilder.hpp"

#include "nemisis/input/InputBindings.hpp"
#include "GameplayEdges.hpp"

#include <array>
#include <string_view>

namespace nemisis::input {

namespace {

[[nodiscard]] novacore::platform::InputActionState state(
    const novacore::platform::InputActionMap& actions,
    std::string_view action) {
    return actions.stateOrDefault(action);
}

[[nodiscard]] bool down(const novacore::platform::InputActionMap& actions, std::string_view action) {
    return state(actions, action).down;
}

[[nodiscard]] bool pressed(const novacore::platform::InputActionMap& actions, std::string_view action) {
    return state(actions, action).pressed;
}

[[nodiscard]] novacore::platform::InputDeviceKind dominantDevice(
    const novacore::platform::InputActionMap& actions) {
    const std::array<std::string_view, 22> actionNames{
        actions::MoveForward,
        actions::MoveBackward,
        actions::MoveLeft,
        actions::MoveRight,
        actions::MouseLookRight,
        actions::MouseLookUp,
        actions::StickLookRight,
        actions::StickLookUp,
        actions::Jump,
        actions::Dash,
        actions::Slide,
        actions::Sprint,
        actions::TacticalSprint,
        actions::Mantle,
        actions::Fire,
        actions::Ads,
        actions::Reload,
        actions::DoubleJump,
        actions::PickupWeapon,
        actions::SwitchWeaponPrimary,
        actions::SwitchWeaponSmg,
        actions::SwitchWeaponSidearm,
    };

    for (const auto action : actionNames) {
        const auto current = state(actions, action);
        if (current.down || current.pressed || current.released) {
            return current.device;
        }
    }

    return novacore::platform::InputDeviceKind::KeyboardMouse;
}

} // namespace

PlayerLookInput readPlayerLookInput(
    const novacore::platform::InputActionMap& actions,
    const settings::GameSettings& settings) {
    const bool ads = down(actions, actions::Ads);
    const auto stickX = state(actions, actions::StickLookRight);
    const auto stickY = state(actions, actions::StickLookUp);
    return {
        {state(actions, actions::MouseLookRight).value * settings::effectiveLookScaleX(settings, false, ads),
         state(actions, actions::MouseLookUp).value * settings::effectiveLookScaleY(settings, false, ads)},
        {(stickX.down ? stickX.value : 0.0F) * settings::effectiveLookScaleX(settings, true, ads),
         (stickY.down ? stickY.value : 0.0F) * settings::effectiveLookScaleY(settings, true, ads)}
    };
}

player::PlayerInputCommand buildPlayerInputCommand(
    const novacore::platform::InputActionMap& actions,
    std::uint64_t tick) {
    return buildPlayerInputCommand(actions, tick, settings::GameSettings{});
}

player::PlayerInputCommand buildPlayerInputCommand(
    const novacore::platform::InputActionMap& actions,
    std::uint64_t tick,
    const settings::GameSettings& settings) {
    const auto look = readPlayerLookInput(actions, settings);
    return buildPlayerInputCommandWithLook(actions, tick, {
        look.mouseDelta.x + look.stickPerTick.x,
        look.mouseDelta.y + look.stickPerTick.y});
}

player::PlayerInputCommand buildPlayerInputCommandWithLook(
    const novacore::platform::InputActionMap& actions,
    std::uint64_t tick,
    novacore::math::Vec2 look) {
    player::PlayerInputCommand command{};
    command.tick = tick;
    command.look = look;

    sampleGameplayLevels(actions, command);
    command.jumpPressed = pressed(actions, actions::Jump);
    command.doubleJumpPressed = pressed(actions, actions::DoubleJump);
    command.slidePressed = pressed(actions, actions::Slide);
    command.dashPressed = pressed(actions, actions::Dash);
    command.mantlePressed = pressed(actions, actions::Mantle);
    command.reloadPressed = pressed(actions, actions::Reload);
    command.pickupWeaponPressed = pressed(actions, actions::PickupWeapon);
    command.switchWeaponPrimaryPressed = pressed(actions, actions::SwitchWeaponPrimary);
    command.switchWeaponSmgPressed = pressed(actions, actions::SwitchWeaponSmg);
    command.switchWeaponSidearmPressed = pressed(actions, actions::SwitchWeaponSidearm);
    command.device = dominantDevice(actions);

    return command;
}

} // namespace nemisis::input
