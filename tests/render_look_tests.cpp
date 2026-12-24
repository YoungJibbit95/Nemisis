#include "nemisis/player/RenderLook.hpp"
#include "nemisis/input/GameplayInputBuffer.hpp"
#include "nemisis/input/InputBindings.hpp"

#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {
using namespace nemisis;
using namespace novacore::platform;

void check(bool valid, const char* message) {
    if (!valid) throw std::runtime_error(message);
}

void buffered(int hz) {
    auto actions = input::createDefaultActionMap();
    input::GameplayInputBuffer inputBuffer;
    dev::DevRangePlayerRenderState fixed{};
    fixed.hasCameraRig = true;
    fixed.view = fixed.cameraView = {-178, 80};
    auto expected = fixed.view;
    int tick = 0;
    int phase = 0;
    int observed = 0;
    for (int i = 0; i < hz * 2; ++i) {
        phase += 60;
        while (phase >= hz) {
            phase -= hz;
            auto command = inputBuffer.consumeTick(actions, ++tick);
            player::applyLook(fixed.view, command.look);
            fixed.cameraView = fixed.view;
            check(fixed.view.yawDegrees == expected.yawDegrees &&
                  fixed.view.pitchDegrees == expected.pitchDegrees, "preview != consumed command");
            check(!player::RenderLook(fixed, inputBuffer.state().mouseLookDelta).changed(), "applied twice");
        }
        InputSnapshot sample;
        sample.addAxisDelta({InputControlKind::MouseAxis, input::mouse_axes::X},
            (i % 5 == 0 ? -3.0F : 11.0F), InputDeviceKind::KeyboardMouse);
        sample.addAxisDelta({InputControlKind::MouseAxis, input::mouse_axes::Y},
            (i % 19 == 0 ? 8.0F : -4.0F), InputDeviceKind::KeyboardMouse);
        actions.update(sample);
        inputBuffer.captureFrame(actions);
        const auto delta = inputBuffer.state().mouseLookDelta;
        auto frame = fixed;
        player::RenderLook look(fixed, delta);
        look.apply(frame);
        expected = fixed.view;
        player::applyLook(expected, delta);
        if (look.changed()) ++observed;
        check(frame.cameraView.yawDegrees == expected.yawDegrees &&
              std::abs(frame.cameraView.pitchDegrees - expected.pitchDegrees) < 1e-5F, "stale frame");
        check(inputBuffer.state().mouseLookDelta.x == delta.x, "render stole input");
    }
    inputBuffer.clear();
    check(!player::RenderLook(fixed, inputBuffer.state().mouseLookDelta).changed(), "stale after menu");
    check(observed > hz, "no visible turns");
    std::cout << hz << " Hz, " << observed << " frames with pending look\n";
}

void assembly() {
    using namespace novacore::animation;
    using novacore::math::Vec3;
    dev::DevRangePlayerRenderState fixed{};
    fixed.cameraPosition = {-58.4F, 1.65F, -35};
    fixed.hasCameraRig = true;
    fixed.view = {-179, 32};
    fixed.cameraView = {-178, 33};
    fixed.cameraRollDegrees = 11;
    const auto oldForward = player::viewVectors(fixed.cameraView).forward;
    for (int i = -90; i <= 90; ++i) {
        auto updated = fixed;
        dev::FirstPersonPresentation pose{};
        pose.rig.weapon.position = fixed.cameraPosition + oldForward;
        pose.rig.weapon.pitchDegrees = static_cast<float>(i);
        pose.rig.weapon.rollDegrees = 19;
        pose.rig.weapon.yawDegrees = 40;
        pose.rig.weapon.scale = {0.6F, 1.2F, 0.9F};
        pose.weaponWorld = player::firstPersonAttachmentMatrix(pose.rig.weapon);
        pose.leftGripWorld = pose.rightGripWorld = pose.muzzleWorld = pose.fieldCellWorld = pose.weaponWorld;
        pose.rig.arms.position = transformPoint(pose.weaponWorld, {.1F, .2F, .3F});
        pose.magazineWorldOffset = pose.rig.arms.position - pose.rig.weapon.position;
        const player::RenderLook look(fixed, {5.0F, i * .5F});
        look.apply(updated);
        look.apply(pose);
        auto near = [](Vec3 a, Vec3 b) { return (a - b).lengthSquared() < 1e-8F; };
        check(near(pose.rig.weapon.position - fixed.cameraPosition, player::viewVectors(updated.cameraView).forward),
              "sight moved off reticle");
        check(near(pose.rig.arms.position, transformPoint(*pose.leftGripWorld, {.1F, .2F, .3F})) &&
              near(pose.rig.arms.position, pose.rig.weapon.position + pose.magazineWorldOffset), "grip separated");
        const auto matrix = player::firstPersonAttachmentMatrix(pose.rig.weapon);
        for (std::size_t k = 0; k < matrix.values.size(); ++k) {
            check(std::abs(matrix.values[k] - pose.fieldCellWorld->values[k]) < 0.00005F, "cell detached");
        }
        check(updated.cameraView.yawDegrees == 177 && updated.view.yawDegrees == 176 &&
              updated.cameraRollDegrees == 11, "recoil or lean lost");
    }
    check(!player::RenderLook(fixed, {NAN, std::numeric_limits<float>::infinity()}).changed(), "invalid motion");
}
} // namespace

int main() {
    for (int hz : {30, 60, 120, 165, 240, 300}) buffered(hz);
    assembly();
}
