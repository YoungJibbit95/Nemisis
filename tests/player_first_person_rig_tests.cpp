#include "nemisis/player/PlayerFirstPersonRig.hpp"

#include <algorithm>
#include <cmath>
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

void expectNear(float actual, float expected, float tolerance, std::string_view message) {
    expect(std::abs(actual - expected) <= tolerance, message);
}

void expectVecNear(
    novacore::math::Vec3 actual,
    novacore::math::Vec3 expected,
    float tolerance,
    std::string_view message) {
    expectNear(actual.x, expected.x, tolerance, message);
    expectNear(actual.y, expected.y, tolerance, message);
    expectNear(actual.z, expected.z, tolerance, message);
}

nemisis::player::FirstPersonRigMountDesc longGunMount() {
    nemisis::player::FirstPersonRigMountDesc mount{};
    mount.hipOffset = {0.26F, -0.30F, 0.90F};
    mount.adsOffset = {0.035F, -0.165F, 0.72F};
    mount.scale = {1.0F, 1.0F, 1.0F};
    mount.recoilYawScale = 0.46F;
    mount.recoilPitchScale = 0.34F;
    mount.reloadPitchDegrees = 9.5F;
    mount.reloadRollDegrees = 9.0F;
    return mount;
}

nemisis::player::FirstPersonRigMountDesc sidearmMount() {
    auto mount = longGunMount();
    mount.hipOffset = {0.18F, -0.245F, 0.68F};
    mount.adsOffset = {0.020F, -0.125F, 0.54F};
    mount.scale = {1.35F, 1.35F, 1.35F};
    mount.recoilYawScale = 0.58F;
    mount.recoilPitchScale = 0.42F;
    return mount;
}

nemisis::player::FirstPersonRigSocketLayout sidearmSockets() {
    return {
        {0.0F, 0.011F, 0.34F},
        {0.052F, 0.022F, 0.16F},
        {0.038F, -0.015F, 0.052F},
        {-0.040F, -0.025F, -0.025F},
    };
}

nemisis::player::FirstPersonRigMountDesc armsMount() {
    nemisis::player::FirstPersonRigMountDesc mount{};
    mount.hipOffset = {0.08F, -0.50F, 0.78F};
    mount.adsOffset = {0.018F, -0.43F, 0.62F};
    mount.scale = {0.84F, 0.84F, 0.84F};
    return mount;
}

nemisis::player::FirstPersonRigMountDesc bodyMount() {
    nemisis::player::FirstPersonRigMountDesc mount{};
    mount.hipOffset = {0.0F, -2.34F, 0.30F};
    mount.adsOffset = {0.0F, -2.38F, 0.22F};
    mount.scale = {0.46F, 0.46F, 0.46F};
    return mount;
}

nemisis::player::FirstPersonRigInput baseInput() {
    nemisis::player::FirstPersonRigInput input{};
    input.cameraPosition = {0.0F, 1.65F, 0.0F};
    input.view.yawDegrees = 0.0F;
    input.view.pitchDegrees = 0.0F;
    input.weapon.weaponId = "ar_01";
    input.weapon.ammoInMagazine = 30;
    input.weapon.timeSinceLastShotSeconds = 1.0F;
    input.weaponMount = longGunMount();
    input.armsMount = armsMount();
    input.bodyMount = bodyMount();
    input.animation = nemisis::player::evaluateCharacterAnimation(
        nemisis::player::CharacterAnimationState{},
        nemisis::player::CharacterAnimationInput{});
    input.hasAnimationFrame = true;
    return input;
}

void testRigBuildsStableSkeletonHierarchy() {
    const auto frame = nemisis::player::evaluateFirstPersonRig(baseInput());

    const auto& root = nemisis::player::firstPersonRigJoint(frame, nemisis::player::FirstPersonRigJoint::Root);
    const auto& pelvis = nemisis::player::firstPersonRigJoint(frame, nemisis::player::FirstPersonRigJoint::Pelvis);
    const auto& chest = nemisis::player::firstPersonRigJoint(frame, nemisis::player::FirstPersonRigJoint::Chest);
    const auto& head = nemisis::player::firstPersonRigJoint(frame, nemisis::player::FirstPersonRigJoint::Head);
    const auto& rightHand = nemisis::player::firstPersonRigJoint(frame, nemisis::player::FirstPersonRigJoint::RightHand);
    const auto& leftHand = nemisis::player::firstPersonRigJoint(frame, nemisis::player::FirstPersonRigJoint::LeftHand);

    expect(root.parent == nemisis::player::FirstPersonRigJoint::Count, "root joint has no parent");
    expect(pelvis.parent == nemisis::player::FirstPersonRigJoint::Root, "pelvis is parented to first-person root");
    expect(chest.parent == nemisis::player::FirstPersonRigJoint::Spine, "chest is parented through the torso chain");
    expect(head.worldPosition.y < root.worldPosition.y, "first-person head proxy stays below the camera");
    expect(chest.worldPosition.y > pelvis.worldPosition.y, "torso chain raises from pelvis to chest");
    expect(rightHand.worldPosition.z > root.worldPosition.z + 0.60F, "right hand is in front of the camera");
    expect(leftHand.worldPosition.z > root.worldPosition.z + 0.65F, "support hand is in front of the camera");
    expect(nemisis::player::firstPersonRigJointName(nemisis::player::FirstPersonRigJoint::WeaponRoot) == "weapon_root", "joint names expose socket ids");
    expect(nemisis::player::firstPersonRigSocketName(nemisis::player::FirstPersonRigSocket::EjectionPort) == "ejection_port", "socket names expose weapon attachment ids");
}

void testAdsMovesWeaponAndHandsTowardSightline() {
    auto hip = baseInput();
    auto ads = hip;
    ads.adsAlpha = 1.0F;
    ads.weapon.adsAlpha = 1.0F;
    ads.animation.adsAlpha = 1.0F;

    const auto hipFrame = nemisis::player::evaluateFirstPersonRig(hip);
    const auto adsFrame = nemisis::player::evaluateFirstPersonRig(ads);

    expect(std::abs(adsFrame.weapon.position.x) < std::abs(hipFrame.weapon.position.x), "ADS moves weapon toward centerline");
    expect(adsFrame.weapon.position.y > hipFrame.weapon.position.y, "ADS raises weapon toward eye line");
    expect(adsFrame.weapon.position.z < hipFrame.weapon.position.z, "ADS pulls weapon closer to the player");
    expect(adsFrame.arms.position.y > hipFrame.arms.position.y, "ADS raises the arms socket with the weapon");
    expect(adsFrame.weapon.scale.x < hipFrame.weapon.scale.x, "ADS slightly shrinks weapon scale to reduce clipping");
}

void testLookDownRevealsBodyWithoutLiftingItIntoCamera() {
    auto level = baseInput();
    auto down = level;
    down.view.pitchDegrees = -54.0F;
    down.animation.firstPersonBodyOffset = {0.0F, -0.04F, 0.02F};

    const auto levelFrame = nemisis::player::evaluateFirstPersonRig(level);
    const auto downFrame = nemisis::player::evaluateFirstPersonRig(down);

    expect(downFrame.lookDownBodyAlpha > levelFrame.lookDownBodyAlpha + 0.80F, "looking down exposes the first-person body mask");
    expect(downFrame.body.alpha > levelFrame.body.alpha + 0.35F, "body render alpha rises only when the player looks down");
    expect(downFrame.body.position.y < down.cameraPosition.y - 2.0F, "body mesh root stays below the camera");
    expect(downFrame.body.pitchDegrees < 0.0F, "body inherits a small downward pitch instead of a camera-locked T pose");
}

void testReloadFireAndWallrunDriveSocketTransforms() {
    auto input = baseInput();
    input.weapon.reloading = true;
    input.weapon.reloadProgress = 0.50F;
    input.weapon.recoilPitchOffsetDegrees = 1.2F;
    input.weapon.recoilYawOffsetDegrees = -0.4F;
    input.animation.reloadAlpha = 1.0F;
    input.animation.fireAlpha = 1.0F;
    input.animation.firstPersonWeaponPitchAddDegrees = -1.8F;
    input.animation.firstPersonArmsRollAddDegrees = 4.0F;
    input.hasWallRunContact = true;
    input.cameraRollDegrees = 10.0F;

    const auto frame = nemisis::player::evaluateFirstPersonRig(input);

    expect(frame.reloadArc > 0.95F, "half reload produces full reload arc");
    expect(frame.weapon.pitchDegrees > 7.0F, "reload and recoil pitch weapon through the rig socket");
    expectNear(frame.weapon.rollDegrees, -19.0F, 0.01F, "proper weapon mesh negates camera roll before authored reload arc");
    expectNear(frame.arms.rollDegrees, -18.0F, 0.01F, "proper arms mesh negates camera roll before animation and reload arcs");
    expectNear(frame.wallRunRollDegrees, 10.0F, 0.01F, "wallrun roll diagnostic matches the camera roll");
    expect(frame.supportElbow.position.y < frame.leftHand.position.y, "support elbow stays below the support hand");
}

void testReloadCannotRestartOnTheShot() {
    using namespace nemisis::player;
    for (const bool firing : {false, true}) {
        CharacterAnimationState exchanging{}, ready{};
        auto rig = baseInput();
        auto control = rig;
        CharacterAnimationInput input{};
        input.weapon = rig.weapon;
        input.speed01 = .7F;
        float previous = 1.F;
        for (int tick = 0; tick <= 112; ++tick) {
            input.movementMode = tick < 95 ? nemisis::movement::MovementMode::Airborne :
                nemisis::movement::MovementMode::Sliding;
            input.velocity = {3.F, tick < 95 ? -5.F : 0.F, 5.F};
            input.weapon.reloading = tick < 100;
            input.weapon.reloadProgress = tick < 100 ? tick * .01F : 1.F;
            input.weaponFired = tick == 100 && firing;
            if (input.weaponFired) {
                ++input.weapon.shotIndex;
                --input.weapon.ammoInMagazine;
                input.weapon.timeSinceLastShotSeconds = 0.F;
            } else input.weapon.timeSinceLastShotSeconds += input.fixedDeltaSeconds;
            input.adsHeld = tick >= 100;
            input.weapon.adsAlpha = std::clamp((tick - 100) / 11.F, 0.F, 1.F);
            rig.weapon = input.weapon;
            rig.animation = updateCharacterAnimation(exchanging, input);
            auto regular = input;
            regular.weapon.reloading = false;
            regular.weapon.reloadProgress = 0.F;
            control.weapon = regular.weapon;
            control.animation = updateCharacterAnimation(ready, regular);
            const auto pose = evaluateFirstPersonRig(rig);
            if (tick >= 50) {
                expect(pose.reloadArc >= 0.F && pose.reloadArc <= previous + .00001F,
                       "support travel returns once, without a second dip near the shot");
                previous = pose.reloadArc;
            }
            if (tick < 100) continue;
            const auto reference = evaluateFirstPersonRig(control);
            expect(pose.reloadArc == 0.F && rig.animation.reloadAlpha == 0.F,
                   "completed exchange cannot tug on the muzzle during recovery");
            for (const auto socket : {FirstPersonRigSocket::WeaponRoot, FirstPersonRigSocket::Muzzle,
                                      FirstPersonRigSocket::RightHand, FirstPersonRigSocket::LeftHand}) {
                const auto& a = firstPersonRigSocket(pose, socket);
                const auto& b = firstPersonRigSocket(reference, socket);
                expect(a.valid && b.valid, "a real socket must exist on both rigs");
                expectVecNear(a.worldPosition, b.worldPosition, .00001F,
                              "completed reload has the same sockets as uninterrupted carry");
                expectNear(a.pitchDegrees, b.pitchDegrees, .00001F, "reload cannot bias shot pitch");
                expectNear(a.rollDegrees, b.rollDegrees, .00001F, "reload cannot bias shot roll");
            }
        }
    }
}

void testSidearmUsesShorterMuzzleAndUprightRoll() {
    auto rifle = baseInput();
    auto sidearm = rifle;
    sidearm.weaponClass = nemisis::weapons::WeaponClass::Sidearm;
    sidearm.weaponMount = sidearmMount();
    sidearm.weaponSockets = sidearmSockets();

    const auto rifleFrame = nemisis::player::evaluateFirstPersonRig(rifle);
    const auto sidearmFrame = nemisis::player::evaluateFirstPersonRig(sidearm);

    expect(rifleFrame.muzzle.position.z > rifleFrame.weapon.position.z + 0.70F, "rifle muzzle socket is near the long barrel");
    expect(sidearmFrame.muzzle.position.z < sidearmFrame.weapon.position.z + 0.50F, "sidearm muzzle socket is shorter than rifle socket");
    expectNear(sidearmFrame.weapon.rollDegrees, 0.0F, 0.01F, "sidearm uses normalized pistol roll");
}

void testCameraBasisDrivesWeaponSocketsAndHands() {
    auto input = baseInput();
    input.view.yawDegrees = 33.0F;
    input.view.pitchDegrees = 22.0F;
    input.cameraRollDegrees = -14.0F;
    input.weaponSockets = {
        {0.0F, 0.0F, 1.0F},
        {0.25F, 0.0F, 0.0F},
        {0.08F, -0.04F, 0.16F},
        {-0.10F, -0.05F, 0.42F},
    };

    const auto frame = nemisis::player::evaluateFirstPersonRig(input);
    const auto& weaponRoot = nemisis::player::firstPersonRigSocket(
        frame,
        nemisis::player::FirstPersonRigSocket::WeaponRoot);
    const auto& muzzle = nemisis::player::firstPersonRigSocket(
        frame,
        nemisis::player::FirstPersonRigSocket::Muzzle);
    const auto& rightGrip = nemisis::player::firstPersonRigSocket(
        frame,
        nemisis::player::FirstPersonRigSocket::RightGrip);
    const auto& leftGrip = nemisis::player::firstPersonRigSocket(
        frame,
        nemisis::player::FirstPersonRigSocket::LeftGrip);
    constexpr float kPi = 3.14159265358979323846F;
    const float yaw = input.view.yawDegrees * (kPi / 180.0F);
    const float pitch = input.view.pitchDegrees * (kPi / 180.0F);
    const novacore::math::Vec3 expectedForward{
        std::sin(yaw) * std::cos(pitch),
        std::sin(pitch),
        std::cos(yaw) * std::cos(pitch),
    };

    expectNear(frame.weapon.yawDegrees, 33.0F, 0.01F, "weapon yaw follows camera yaw");
    expectNear(frame.weapon.pitchDegrees, -22.0F, 0.01F, "mesh pitch uses the renderer sign needed to follow camera pitch");
    expectNear(frame.weapon.rollDegrees, 14.0F, 0.01F, "proper mesh roll uses the opposite sign to camera roll");
    expectVecNear(muzzle.worldPosition - weaponRoot.worldPosition, expectedForward, 0.0001F, "muzzle follows the same camera basis as the weapon mesh");
    expectVecNear(frame.rightHand.position, rightGrip.worldPosition, 0.0001F, "right hand remains on the firing grip");
    expectVecNear(frame.leftHand.position, leftGrip.worldPosition, 0.0001F, "left hand remains on the support grip");
}

void testRigSocketsExposeCameraHandsAndWeaponAttachments() {
    auto hip = baseInput();
    auto ads = hip;
    ads.adsAlpha = 1.0F;
    ads.weapon.adsAlpha = 1.0F;

    const auto hipFrame = nemisis::player::evaluateFirstPersonRig(hip);
    const auto adsFrame = nemisis::player::evaluateFirstPersonRig(ads);
    const auto& camera = nemisis::player::firstPersonRigSocket(hipFrame, nemisis::player::FirstPersonRigSocket::Camera);
    const auto& weapon = nemisis::player::firstPersonRigSocket(hipFrame, nemisis::player::FirstPersonRigSocket::WeaponRoot);
    const auto& muzzle = nemisis::player::firstPersonRigSocket(hipFrame, nemisis::player::FirstPersonRigSocket::Muzzle);
    const auto& eject = nemisis::player::firstPersonRigSocket(hipFrame, nemisis::player::FirstPersonRigSocket::EjectionPort);
    const auto& rightGrip = nemisis::player::firstPersonRigSocket(hipFrame, nemisis::player::FirstPersonRigSocket::RightGrip);
    const auto& leftGrip = nemisis::player::firstPersonRigSocket(hipFrame, nemisis::player::FirstPersonRigSocket::LeftGrip);
    const auto& adsWeapon = nemisis::player::firstPersonRigSocket(adsFrame, nemisis::player::FirstPersonRigSocket::WeaponRoot);

    expect(camera.valid, "camera socket is valid for first-person render anchoring");
    expect(weapon.valid, "weapon root socket is valid for mesh placement");
    expect(muzzle.valid, "muzzle socket is valid for traces and effects");
    expect(eject.valid, "ejection port socket is valid for brass effects");
    expect(rightGrip.valid && leftGrip.valid, "hand grip sockets are valid for arm IK targets");
    expect(camera.worldPosition.y == hip.cameraPosition.y, "camera socket follows camera position");
    expect(muzzle.worldPosition.z > weapon.worldPosition.z + 0.70F, "muzzle socket stays ahead of the weapon root");
    expect(eject.worldPosition.z > weapon.worldPosition.z + 0.25F, "ejection port is on the receiver behind the muzzle");
    expect(rightGrip.worldPosition.z < muzzle.worldPosition.z, "right grip is behind the muzzle");
    expect(leftGrip.worldPosition.z < muzzle.worldPosition.z, "left grip is behind the muzzle");
    expect(std::abs(adsWeapon.worldPosition.x) < std::abs(weapon.worldPosition.x), "ADS moves weapon socket toward the sightline");
}

void testProperCameraOffsetsPreserveActualAssetBasis() {
    using namespace nemisis::player;
    using novacore::math::Vec3;
    const auto dot = [](Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; };
    const auto cross = [](Vec3 a, Vec3 b) {
        return Vec3{a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
    };
    constexpr float radians = 3.14159265358979323846F / 180;
    for (float yaw : {-130.F, 0.F, 67.F}) for (float pitch : {-70.F, 0.F, 60.F}) for (float roll : {-35.F, 0.F, 28.F}) {
        auto input = baseInput(); input.animation = {};
        input.view = {yaw, pitch}; input.cameraRollDegrees = roll;
        const float y = yaw * radians, p = pitch * radians, r = roll * radians;
        const Vec3 forward{std::sin(y) * std::cos(p), std::sin(p), std::cos(y) * std::cos(p)};
        const Vec3 right0{-std::cos(y), 0, std::sin(y)};
        const Vec3 up0{-std::sin(y) * std::sin(p), std::cos(p), -std::cos(y) * std::sin(p)};
        const auto right = right0 * std::cos(r) + up0 * std::sin(r);
        const auto up = up0 * std::cos(r) - right0 * std::sin(r);
        const auto frame = evaluateFirstPersonRig(input);
        const auto offset = input.weaponMount.hipOffset;
        expectVecNear(frame.weapon.position, input.cameraPosition + right * offset.x + up * offset.y + forward * offset.z,
                      .00001F, "artistic +X mount offsets follow proper camera-right through yaw/pitch/roll");
        const auto matrix = firstPersonAttachmentMatrix(frame.weapon);
        const auto modelX = novacore::animation::transformDirection(matrix, {1, 0, 0});
        const auto modelY = novacore::animation::transformDirection(matrix, {0, 1, 0});
        const auto modelZ = novacore::animation::transformDirection(matrix, {0, 0, 1});
        expectVecNear(modelX, right * -1, .00001F, "actual asset +X remains opposite camera-right rather than reflected");
        expectVecNear(modelY, up, .00001F, "proper asset up follows camera up");
        expectVecNear(modelZ, forward, .00001F, "proper asset forward follows gameplay forward");
        expect(dot(cross(modelX, modelY), modelZ) > .9999F, "rendered attachment remains a proper positive-determinant rotation");
        const auto socket = input.weaponSockets.rightGrip;
        expectVecNear(frame.rightHand.position,
                      frame.weapon.position + modelX * socket.x + modelY * socket.y + modelZ * socket.z,
                      .00001F, "authored firing socket uses asset-local X, never camera-relative X");
        const auto& rightArm = firstPersonRigJoint(frame, FirstPersonRigJoint::RightClavicle);
        const auto& leftArm = firstPersonRigJoint(frame, FirstPersonRigJoint::LeftClavicle);
        expect(dot(rightArm.worldPosition - leftArm.worldPosition, right) > .30F,
               "semantic proxy right clavicle stays camera-right of left while real asset geometry stays proper");
    }
}

void testLateralRecoilTranslationMatchesUnchangedWorldYaw() {
    using namespace nemisis::player;
    constexpr float radians = 3.14159265358979323846F / 180;
    for (float yaw : {-90.F, 0.F, 120.F}) for (float recoil : {-2.F, 2.F}) {
        auto input = baseInput(); input.animation = {}; input.view = {yaw, 0};
        const auto rest = evaluateFirstPersonRig(input);
        input.weapon.recoilYawOffsetDegrees = recoil;
        const auto fired = evaluateFirstPersonRig(input);
        const novacore::math::Vec3 right{-std::cos(yaw * radians), 0, std::sin(yaw * radians)};
        const auto dot = [](auto a, auto b) { return a.x * b.x + a.y * b.y + a.z * b.z; };
        const auto translation = dot(fired.weapon.position - rest.weapon.position, right);
        const auto baselineForward = novacore::animation::transformDirection(firstPersonAttachmentMatrix(rest.weapon), {0, 0, 1});
        const auto firedForward = novacore::animation::transformDirection(firstPersonAttachmentMatrix(fired.weapon), {0, 0, 1});
        const auto angularSide = dot(firedForward - baselineForward, right);
        expect(translation * recoil < 0 && translation * angularSide > 0,
               "lateral recoil presentation follows unchanged world-yaw kick on the same physical camera side");
        expectNear(fired.weapon.yawDegrees - rest.weapon.yawDegrees,
                   recoil * input.weaponMount.recoilYawScale, .00001F,
                   "camera pairing preserves actual weapon recoil yaw values");
    }
}

void testRigLoad() {
    using namespace nemisis::player;
    auto input = baseInput();
    const auto baseline = evaluateFirstPersonRig(input);
    input.animation.carry = {{.012F,-.008F,-.014F}, .7F, -.8F, 1.6F};
    const auto loaded = evaluateFirstPersonRig(input);
    expectVecNear(loaded.weapon.position - baseline.weapon.position, {-.012F,-.008F,-.014F}, .00001F,
                  "the A1 mount applies camera-right translation exactly once");
    const auto gripSpan = [](const FirstPersonRigFrame& pose) {
        const auto& left = firstPersonRigSocket(pose, FirstPersonRigSocket::LeftGrip);
        const auto& right = firstPersonRigSocket(pose, FirstPersonRigSocket::RightGrip);
        return (right.worldPosition - left.worldPosition).lengthSquared();
    };
    expectNear(gripSpan(loaded), gripSpan(baseline), .00001F, "load preserves the distance between rigid grips");
    input.adsAlpha = 1.F;
    const auto sight = evaluateFirstPersonRig(input);
    input.animation.carry = {};
    const auto aimed = evaluateFirstPersonRig(input);
    expectVecNear(sight.weapon.position, aimed.weapon.position, .00001F, "ADS excludes all new mount translation");
    expectVecNear(firstPersonRigSocket(sight, FirstPersonRigSocket::Muzzle).worldPosition,
                  firstPersonRigSocket(aimed, FirstPersonRigSocket::Muzzle).worldPosition, .00001F,
                  "ADS excludes all new muzzle rotation");
}

} // namespace

int main() {
    testRigLoad();
    testRigBuildsStableSkeletonHierarchy();
    testAdsMovesWeaponAndHandsTowardSightline();
    testLookDownRevealsBodyWithoutLiftingItIntoCamera();
    testReloadFireAndWallrunDriveSocketTransforms();
    testReloadCannotRestartOnTheShot();
    testSidearmUsesShorterMuzzleAndUprightRoll();
    testCameraBasisDrivesWeaponSocketsAndHands();
    testRigSocketsExposeCameraHandsAndWeaponAttachments();
    testProperCameraOffsetsPreserveActualAssetBasis();
    testLateralRecoilTranslationMatchesUnchangedWorldYaw();

    if (failures > 0) {
        std::cerr << failures << " first-person rig test(s) failed\n";
        return EXIT_FAILURE;
    }

    std::cout << "first-person rig tests passed\n";
    return EXIT_SUCCESS;
}
