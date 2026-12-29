#pragma once

#include "nemisis/movement/MovementTech.hpp"
#include "nemisis/movement/MovementTuning.hpp"
#include "nemisis/player/PlayerInputCommand.hpp"

#include "novacore/math/Types.hpp"

#include <optional>

namespace nemisis::movement {

enum class MovementMode {
    Grounded,
    Airborne,
    Sliding,
    Dashing,
    WallRunning,
    Mantling
};

struct HoloStepFlight final {
    novacore::math::Vec3 position{};
    novacore::math::Vec3 velocity{};
    float ageSeconds = 0.0F;
    bool active = false;
};

struct PlayerMovementState final {
    novacore::math::Vec3 position{};
    novacore::math::Vec3 velocity{};
    novacore::math::Vec3 wallRunNormal{};
    novacore::math::Vec3 wallRunTangent{};
    novacore::math::Vec3 mantleStartPosition{};
    novacore::math::Vec3 mantleTargetPosition{};
    novacore::math::Vec3 mantleNormal{};
    MovementTechState tech{};
    MovementMode mode = MovementMode::Grounded;
    bool hasDoubleJump = true;
    bool hasWallRunContact = false;
    bool groundJumpAvailable = true;
    float dashCooldownRemaining = 0.0F;
    float dashTimeRemaining = 0.0F;
    float slideCooldownRemaining = 0.0F;
    float slideTimeRemaining = 0.0F;
    float slideBufferRemaining = 0.0F;
    float wallRunTimeRemaining = 0.0F;
    float wallRunContactGraceRemaining = 0.0F;
    float wallRunDetachCooldownRemaining = 0.0F;
    float mantleTimeRemaining = 0.0F;
    float mantleProgressSeconds = 0.0F;
    float coyoteTimeRemaining = 0.0F;
    float jumpBufferRemaining = 0.0F;
    float doubleJumpBufferRemaining = 0.0F;
    float groundedTimeSeconds = 0.0F;
    float airborneTimeSeconds = 0.0F;
    float lastHorizontalSpeed = 0.0F;
    float inputMagnitude = 0.0F;
    float crouchFraction = 0.0F;
    float landingRecoveryRemaining = 0.0F;
    float lastLandingSpeed = 0.0F;
    bool crouched = false;
    bool landedThisTick = false;
    bool slideHeldConsumed = false;
    HoloStepFlight holoStep{};
};

struct WallRunContact final {
    bool available = false;
    novacore::math::Vec3 normal{};
    novacore::math::Vec3 tangent{};
    // Per-sweep facts, never stored in movement snapshots. The analytic
    // motor may omit clearance when using the implicit zero-height floor.
    std::optional<float> groundClearance{};
    bool obstructed = false;
};

struct MantleCandidate final {
    bool available = false;
    novacore::math::Vec3 targetPosition{};
    novacore::math::Vec3 normal{};
    // The hand contact can be above the destination on a running vault.
    std::optional<novacore::math::Vec3> obstaclePoint{};
    float approachSpeed = 0.F;
};

class MovementSystem final {
public:
    explicit MovementSystem(MovementTuning tuning = {});

    void setTuning(MovementTuning tuning);
    [[nodiscard]] const MovementTuning& tuning() const;

    // Called with grounded support, before steering or immediately after a landing sweep.
    bool tryBeginBufferedSlide(PlayerMovementState& state, const player::PlayerInputCommand& command) const;

    [[nodiscard]] PlayerMovementState simulate(
        PlayerMovementState state,
        const player::PlayerInputCommand& command,
        float fixedDeltaSeconds,
        novacore::math::Vec3 facing = {0.0F, 0.0F, 1.0F},
        bool legacyFloor = true) const;

    // FacilityMotor resolves the requested feet path and traversal transitions
    // before allowing an in-flight platform to launch the player.
    [[nodiscard]] PlayerMovementState simulateForSweep(
        PlayerMovementState state,
        const player::PlayerInputCommand& command,
        float fixedDeltaSeconds,
        novacore::math::Vec3 facing,
        bool legacyFloor) const;

    [[nodiscard]] PlayerMovementState applyWallRunContact(
        PlayerMovementState state,
        const player::PlayerInputCommand& command,
        WallRunContact contact,
        float fixedDeltaSeconds) const;

    [[nodiscard]] PlayerMovementState applyMantleCandidate(
        PlayerMovementState state,
        const player::PlayerInputCommand& command,
        MantleCandidate candidate,
        float fixedDeltaSeconds) const;

private:
    MovementTuning tuning_;
};

} // namespace nemisis::movement
