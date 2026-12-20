#include "nemisis/input/GameplayInputBuffer.hpp"

#include "GameplayEdges.hpp"
#include "nemisis/input/InputCommandBuilder.hpp"

namespace nemisis::input {

void GameplayInputBuffer::clear() {
    pending_ = {};
    stickLookPerTick_ = {};
}

void GameplayInputBuffer::captureFrame(
    const novacore::platform::InputActionMap& actions, const settings::GameSettings& settings, WeaponSlots slots) {
    const auto look = readPlayerLookInput(actions, settings);
    pending_.mouseLookDelta.x += look.mouseDelta.x;
    pending_.mouseLookDelta.y += look.mouseDelta.y;
    stickLookPerTick_ = look.stickPerTick;
    captureGameplayEdges(pending_, actions, slots);
}

player::PlayerInputCommand GameplayInputBuffer::consumeTick(
    const novacore::platform::InputActionMap& actions, std::uint64_t tick) {
    // Mouse motion is displacement. A held stick requests another rotation each simulation tick.
    auto command = buildPlayerInputCommandWithLook(actions, tick, {
        pending_.mouseLookDelta.x + stickLookPerTick_.x,
        pending_.mouseLookDelta.y + stickLookPerTick_.y});
    consumeGameplayEdges(pending_, command);
    return command;
}

const GameplayInputBufferState& GameplayInputBuffer::state() const {
    return pending_;
}

bool GameplayInputBuffer::hasPendingEdges() const {
    return pending_.firePressed ||
        hasTraversalEdge(pending_) ||
        pending_.reloadPressed ||
        pending_.pickupWeaponPressed ||
        pending_.switchWeaponPrimaryPressed ||
        pending_.switchWeaponSmgPressed ||
        pending_.switchWeaponSidearmPressed;
}

} // namespace nemisis::input
