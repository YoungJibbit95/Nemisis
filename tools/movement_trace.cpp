#include "nemisis/movement/FacilityMotor.hpp"
#include "nemisis/movement/MovementConfig.hpp"
#include "nemisis/player/PlayerAnimation.hpp"
#include "nemisis/player/PlayerCameraRig.hpp"

#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <string>

namespace {
using namespace nemisis;
constexpr float dt = 1.0F / 60.0F;
using Clock = std::chrono::steady_clock;

void measure(std::string_view route, const movement::MovementSystem& motor,
             const dev::GreyboxWorld& world, const novacore::physics::PhysicsWorld& collision,
             movement::PlayerMovementState state = {}) {
    player::CameraRigState camera{};
    player::CharacterAnimationState animation{};
    bool reachedLedge = false;
    for (unsigned tick = 1; tick <= 150; ++tick) {
        player::PlayerInputCommand input{};
        input.tick = tick;
        if (route == "stop" || route == "reverse") {
            input.move.y = tick <= 45 ? 1.0F : (route == "reverse" ? -1.0F : 0.0F);
        } else if (route == "jump") {
            input.jumpPressed = tick == 16;
        } else if (route == "mantle") {
            input.move.y = reachedLedge ? 0.0F : 1.0F;
            input.sprintHeld = true;
            input.jumpPressed = tick == 7;
            input.jumpHeld = tick >= 7 && !reachedLedge;
        } else if (route == "wall") {
            input.move.y = tick < 35 ? 1.0F : 0.0F;
            input.sprintHeld = true;
            input.jumpPressed = tick == 18;
            input.doubleJumpPressed = tick == 26;
        } else {
            input.move.y = 1.0F;
            input.sprintHeld = true;
            input.slidePressed = tick == 46;
        }
        const auto previous = state.velocity;
        const auto start = Clock::now();
        const auto hit = movement::stepFacilityMotor(state, motor, world, collision, input, {0, 0, 1}, dt);
        const auto solved = Clock::now();
        reachedLedge |= state.mode == movement::MovementMode::Mantling;
        player::CameraRigInput view{};
        view.playerPosition = state.position;
        view.playerVelocity = state.velocity;
        view.movementMode = state.mode;
        view.crouchFraction = state.crouchFraction;
        view.wallRunNormal = state.wallRunNormal;
        view.sprintHeld = input.sprintHeld;
        const auto eye = player::updateCameraRig(camera, view);
        player::CharacterAnimationInput pose{};
        pose.velocity = state.velocity;
        pose.movementMode = state.mode;
        pose.movementTech = state.tech;
        pose.hasWallRunContact = state.hasWallRunContact;
        if (motor.tuning().mantleDurationSeconds > 0) {
            pose.mantleProgress01 = state.mantleProgressSeconds / motor.tuning().mantleDurationSeconds;
        }
        pose.speed01 = eye.speed01;
        pose.cameraRollDegrees = eye.rollDegrees;
        pose.sprintHeld = input.sprintHeld;
        pose.crouchHeld = state.crouched;
        const auto poseStart = Clock::now();
        const auto frame = player::updateCharacterAnimation(animation, pose);
        const auto poseEnd = Clock::now();
        const auto micros = [](auto a, auto b) { return std::chrono::duration<double, std::micro>(b-a).count(); };
        std::cout << route << ',' << tick << ',' << state.position.z << ',' << state.position.y
                  << ',' << state.velocity.z << ',' << state.velocity.y << ',' << (state.velocity.z-previous.z)/dt
                  << ',' << static_cast<int>(state.mode) << ',' << hit.grounded << ',' << hit.groundPrimitiveId
                  << ',' << hit.groundNormal.y << ',' << hit.contacts.size() << ',' << state.position.x
                  << ',' << hit.wallPrimitiveId << ',' << hit.mantlePrimitiveId
                  << ',' << eye.position.z << ',' << eye.position.y << ',' << eye.rollDegrees
                  << ',' << player::characterAnimationClipName(frame.locomotionClip) << ',' << frame.locomotionTransitionAlpha
                  << ',' << micros(start,solved) << ',' << micros(poseStart,poseEnd)
                  << ',' << state.velocity.x << ',' << (state.velocity.x-previous.x)/dt << ',' << (state.velocity.y-previous.y)/dt
                  << ',' << hit.groundNormal.x << ',' << hit.groundNormal.z << ',' << static_cast<int>(hit.groundKind)
                  << ',' << eye.position.x << ',' << eye.view.yawDegrees << ',' << eye.view.pitchDegrees
                  << ',' << state.tech.wallJumpDetachTriggered << ',' << state.tech.doubleJumpPlatformThrown
                  << ',' << input.move.y << ',' << input.jumpPressed << ',' << input.slidePressed
                  << ',' << input.sprintHeld << ',' << input.jumpHeld << ',' << input.doubleJumpPressed
                  << ',' << state.crouched << ',' << frame.crouchAlpha << '\n';
    }
}
}

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "Pass the player_movement.json path\n";
        return 2;
    }
    std::ifstream input(argv[1]);
    novacore::core::ConfigDocument config;
    std::string json{std::istreambuf_iterator<char>(input), {}};
    if (json.empty() || !novacore::core::parseJsonConfig(json, config).ok()) {
        std::cerr << "Cannot read movement tuning\n";
        return 2;
    }
    nemisis::movement::MovementSystem motor(nemisis::movement::movementTuningFromConfig(config));
    nemisis::dev::GreyboxWorld world{};
    world.boundsHalfExtents = {100, 20, 100};
    world.primitives.push_back({"lab_floor", nemisis::dev::GreyboxPrimitiveKind::Floor,
                                {0,-0.5F,0}, {100,0.5F,100}, {}, true});
    const auto collision = nemisis::dev::buildGreyboxPhysicsWorld(world);
    std::cout << std::setprecision(9)
              << "route,tick,z_m,y_m,vz_mps,vy_mps,az_mps2,mode,grounded,ground_id,normal_y,contacts,"
                 "x_m,wall_id,ledge_id,camera_z_m,camera_y_m,camera_roll_deg,clip,transition,motor_us,animation_state_us,"
                 "vx_mps,ax_mps2,ay_mps2,normal_x,normal_z,ground_kind,camera_x_m,camera_yaw_deg,camera_pitch_deg,"
                 "wall_jump,platform_throw,forward_input,jump_press,slide_press,"
                 "sprint_held,jump_held,double_jump_press,crouched,crouch_alpha\n";
    for (const auto route : {"stop", "reverse", "jump", "slide"}) {
        measure(route, motor, world, collision);
    }
    const auto range = nemisis::dev::createDevRangeGreyboxWorld();
    const auto rangeCollision = nemisis::dev::buildGreyboxPhysicsWorld(range);
    const auto* ledge = nemisis::dev::findPrimitive(range, "ledge_training_mid");
    const auto* wall = nemisis::dev::findPrimitive(range, "wallrun_left_panel_a");
    if (!ledge || !wall) return 3;
    nemisis::movement::PlayerMovementState start{};
    start.position = {ledge->center.x, 0, ledge->center.z - ledge->halfExtents.z - 2.1F};
    measure("mantle", motor, range, rangeCollision, start);
    start.position = {wall->center.x + wall->halfExtents.x + nemisis::dev::kPlayerCapsuleRadius + 0.02F,
                      1.1F, wall->center.z - wall->halfExtents.z + 0.4F};
    start.velocity.z = motor.tuning().sprintSpeed;
    start.mode = nemisis::movement::MovementMode::Airborne;
    start.groundJumpAvailable = false;
    measure("wall", motor, range, rangeCollision, start);
}
