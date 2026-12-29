#pragma once

#include "nemisis/dev/DevRangeRenderScene.hpp"
#include "nemisis/player/PlayerView.hpp"

#include <algorithm>
#include <cmath>

namespace nemisis::player {

// The fixed step consumes displacement once. A render may observe several
// unconsumed samples. Always start with the immutable simulation snapshot.
class RenderLook final {
public:
    RenderLook(const dev::DevRangePlayerRenderState& player, novacore::math::Vec2 pending)
        : view_(player.view), camera_(player.hasCameraRig ? player.cameraView : player.view) {
        const auto before = camera_;
        applyLook(view_, pending);
        // Keep authored recoil and traversal lean. Only borrow the amount
        // the next command can actually turn, including at the pitch stops.
        applyLook(camera_, {pending.x, view_.pitchDegrees - player.view.pitchDegrees});
        changed_ = camera_.yawDegrees != before.yawDegrees || camera_.pitchDegrees != before.pitchDegrees;
        if (!changed_) return;

        // R_y(yaw) R_x(-pitch), same roll on both sides so it cancels.
        // Work relative to the eye to avoid cancellation on far-away maps.
        pivot_ = player.cameraPosition;
        const auto oldBasis = basis(before);
        const auto newBasis = basis(camera_);
        novacore::animation::Mat4 inverse;
        for (std::size_t row = 0; row < 3; ++row) {
            for (std::size_t col = 0; col < 3; ++col) inverse.at(row, col) = oldBasis.at(col, row);
        }
        delta_ = novacore::animation::multiply(newBasis, inverse);
    }

    [[nodiscard]] bool changed() const noexcept { return changed_; }

    void apply(dev::DevRangePlayerRenderState& player) const {
        if (!changed_) return;
        player.view = view_;
        if (player.hasCameraRig) player.cameraView = camera_;
    }

    // Rotate the drawn copy as one rigid assembly, including magazine,
    // support hand and feedback sockets. Never resample IK or fire a shot.
    void apply(dev::FirstPersonPresentation& pose) const {
        if (!changed_) return;
        auto& rig = pose.rig;
        for (auto* part : {&rig.weapon, &rig.arms, &rig.body, &rig.rightHand, &rig.leftHand,
                           &rig.supportElbow, &rig.muzzle}) {
            move(part->position, *part);
        }
        if (rig.magazine) move(rig.magazine->position, *rig.magazine);
        if (rig.trigger) move(rig.trigger->position, *rig.trigger);
        for (auto& joint : rig.joints) move(joint.worldPosition, joint);
        for (auto& socket : rig.sockets) {
            if (socket.valid) move(socket.worldPosition, socket);
        }
        shift(pose.weaponWorld);
        for (auto* matrix : {&pose.muzzleWorld, &pose.ejectionWorld, &pose.leftGripWorld,
                             &pose.rightGripWorld, &pose.fieldCellWorld}) {
            if (*matrix) shift(**matrix);
        }
        pose.magazineWorldOffset = novacore::animation::transformDirection(delta_, pose.magazineWorldOffset);
    }

private:
    using Mat = novacore::animation::Mat4;
    using Vec = novacore::math::Vec3;
    static Mat basis(PlayerViewComponent view) {
        FirstPersonRigAttachment eye{};
        eye.yawDegrees = view.yawDegrees;
        eye.pitchDegrees = -view.pitchDegrees;
        return firstPersonAttachmentMatrix(eye);
    }

    Vec rotate(Vec p) const {
        return pivot_ + novacore::animation::transformDirection(delta_, p - pivot_);
    }

    void shift(Mat& value) const {
        const auto origin = rotate(novacore::animation::matrixTranslation(value));
        value = novacore::animation::multiply(delta_, value);
        value.at(0, 3) = origin.x;
        value.at(1, 3) = origin.y;
        value.at(2, 3) = origin.z;
    }

    template<class Pose>
    void move(Vec& position, Pose& pose) const {
        position = rotate(position);
        FirstPersonRigAttachment pure{};
        pure.yawDegrees = pose.yawDegrees;
        pure.pitchDegrees = pose.pitchDegrees;
        pure.rollDegrees = pose.rollDegrees;
        const auto m = novacore::animation::multiply(delta_, firstPersonAttachmentMatrix(pure));
        constexpr float degrees = 57.295779513F;
        const float horizontal = std::hypot(m.at(0, 2), m.at(2, 2));
        pose.pitchDegrees = std::atan2(-m.at(1, 2), horizontal) * degrees;
        if (horizontal > 1e-5F) {
            pose.yawDegrees = std::atan2(m.at(0, 2), m.at(2, 2)) * degrees;
            pose.rollDegrees = std::atan2(m.at(1, 0), m.at(1, 1)) * degrees;
        } else {
            pose.yawDegrees = std::atan2(-m.at(2, 0), m.at(0, 0)) * degrees;
            pose.rollDegrees = 0;
        }
    }

    PlayerViewComponent view_, camera_;
    Mat delta_{};
    Vec pivot_{};
    bool changed_ = false;
};

} // namespace nemisis::player
