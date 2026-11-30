#pragma once

#include "nemisis/player/PlayerAnimation.hpp"

#include "novacore/animation/Skeleton.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace nemisis::player {

inline constexpr std::uint32_t kCanonicalPlayerRigContractVersion = 1U;

enum class PlayerRigProfile : std::uint8_t {
    ThirdPerson,
    FirstPersonArms,
};

enum class PlayerRigSocketRole : std::uint8_t {
    Root,
    Camera,
    WeaponRoot,
    HandRight,
    HandLeft,
    Head,
    Backpack,
    Vfx,
    Count,
};

enum class PlayerClipRole : std::uint8_t {
    Idle,
    WalkForward,
    WalkBackward,
    WalkLeft,
    WalkRight,
    Run,
    Sprint,
    CrouchIdle,
    CrouchMove,
    JumpStart,
    Fall,
    Land,
    HardLand,
    Slide,
    WallRunLeft,
    WallRunRight,
    WallJump,
    MantleStart,
    MantleClimb,
    MantleEnd,
    Ads,
    Fire,
    Reload,
    WeaponSwitch,
    Death,
    Count,
};

inline constexpr std::size_t kPlayerClipRoleCount = static_cast<std::size_t>(PlayerClipRole::Count);

struct PlayerRigCoverageReport final {
    std::uint32_t contractVersion = kCanonicalPlayerRigContractVersion;
    PlayerRigProfile profile = PlayerRigProfile::ThirdPerson;
    std::size_t requiredBoneCount = 0U;
    std::size_t resolvedBoneCount = 0U;
    std::size_t requiredSocketCount = 0U;
    std::size_t resolvedSocketCount = 0U;
    std::size_t clipRoleCount = kPlayerClipRoleCount;
    std::size_t authoredClipRoleCount = 0U;
    std::size_t fallbackClipRoleCount = 0U;
    std::vector<CharacterBone> missingBones;
    std::vector<PlayerRigSocketRole> missingSockets;
    std::vector<PlayerClipRole> missingClipRoles;
    std::vector<std::string> forbiddenGameplayClips;

    [[nodiscard]] bool valid() const {
        return contractVersion == kCanonicalPlayerRigContractVersion &&
            resolvedBoneCount == requiredBoneCount &&
            resolvedSocketCount == requiredSocketCount &&
            authoredClipRoleCount + fallbackClipRoleCount == clipRoleCount &&
            missingBones.empty() && missingSockets.empty() && missingClipRoles.empty();
    }
};

[[nodiscard]] inline constexpr std::string_view playerRigProfileName(PlayerRigProfile profile) {
    switch (profile) {
    case PlayerRigProfile::ThirdPerson: return "third_person";
    case PlayerRigProfile::FirstPersonArms: return "first_person_arms";
    }
    return "unknown";
}

[[nodiscard]] inline constexpr std::string_view playerRigSocketName(PlayerRigSocketRole socket) {
    switch (socket) {
    case PlayerRigSocketRole::Root: return "socket_root";
    case PlayerRigSocketRole::Camera: return "socket_camera";
    case PlayerRigSocketRole::WeaponRoot: return "socket_weapon_root";
    case PlayerRigSocketRole::HandRight: return "socket_hand_r";
    case PlayerRigSocketRole::HandLeft: return "socket_hand_l";
    case PlayerRigSocketRole::Head: return "socket_head";
    case PlayerRigSocketRole::Backpack: return "socket_backpack";
    case PlayerRigSocketRole::Vfx: return "socket_vfx";
    case PlayerRigSocketRole::Count: break;
    }
    return "unknown";
}

[[nodiscard]] inline constexpr std::string_view playerClipRoleName(PlayerClipRole role) {
    switch (role) {
    case PlayerClipRole::Idle: return "idle";
    case PlayerClipRole::WalkForward: return "walk_forward";
    case PlayerClipRole::WalkBackward: return "walk_backward";
    case PlayerClipRole::WalkLeft: return "walk_left";
    case PlayerClipRole::WalkRight: return "walk_right";
    case PlayerClipRole::Run: return "run";
    case PlayerClipRole::Sprint: return "sprint";
    case PlayerClipRole::CrouchIdle: return "crouch_idle";
    case PlayerClipRole::CrouchMove: return "crouch_move";
    case PlayerClipRole::JumpStart: return "jump_start";
    case PlayerClipRole::Fall: return "fall";
    case PlayerClipRole::Land: return "land";
    case PlayerClipRole::HardLand: return "hard_land";
    case PlayerClipRole::Slide: return "slide";
    case PlayerClipRole::WallRunLeft: return "wallrun_left";
    case PlayerClipRole::WallRunRight: return "wallrun_right";
    case PlayerClipRole::WallJump: return "wall_jump";
    case PlayerClipRole::MantleStart: return "mantle_start";
    case PlayerClipRole::MantleClimb: return "mantle_climb";
    case PlayerClipRole::MantleEnd: return "mantle_end";
    case PlayerClipRole::Ads: return "ads";
    case PlayerClipRole::Fire: return "fire";
    case PlayerClipRole::Reload: return "reload";
    case PlayerClipRole::WeaponSwitch: return "weapon_switch";
    case PlayerClipRole::Death: return "death";
    case PlayerClipRole::Count: break;
    }
    return "unknown";
}

inline constexpr std::array<CharacterBone, 17> kThirdPersonRequiredBones{
    CharacterBone::Root,
    CharacterBone::Pelvis,
    CharacterBone::SpineUpper,
    CharacterBone::Neck,
    CharacterBone::Head,
    CharacterBone::UpperArmLeft,
    CharacterBone::ForearmLeft,
    CharacterBone::HandLeft,
    CharacterBone::UpperArmRight,
    CharacterBone::ForearmRight,
    CharacterBone::HandRight,
    CharacterBone::ThighLeft,
    CharacterBone::CalfLeft,
    CharacterBone::FootLeft,
    CharacterBone::ThighRight,
    CharacterBone::CalfRight,
    CharacterBone::FootRight,
};

inline constexpr std::array<CharacterBone, 7> kFirstPersonArmsRequiredBones{
    CharacterBone::Root,
    CharacterBone::UpperArmLeft,
    CharacterBone::ForearmLeft,
    CharacterBone::HandLeft,
    CharacterBone::UpperArmRight,
    CharacterBone::ForearmRight,
    CharacterBone::HandRight,
};

inline constexpr std::array<PlayerRigSocketRole, 7> kThirdPersonRequiredSockets{
    PlayerRigSocketRole::Root,
    PlayerRigSocketRole::Camera,
    PlayerRigSocketRole::WeaponRoot,
    PlayerRigSocketRole::HandRight,
    PlayerRigSocketRole::HandLeft,
    PlayerRigSocketRole::Head,
    PlayerRigSocketRole::Vfx,
};

inline constexpr std::array<PlayerRigSocketRole, 5> kFirstPersonArmsRequiredSockets{
    PlayerRigSocketRole::Camera,
    PlayerRigSocketRole::WeaponRoot,
    PlayerRigSocketRole::HandRight,
    PlayerRigSocketRole::HandLeft,
    PlayerRigSocketRole::Vfx,
};

[[nodiscard]] inline constexpr std::span<const CharacterBone> requiredPlayerRigBones(PlayerRigProfile profile) {
    return profile == PlayerRigProfile::FirstPersonArms
        ? std::span<const CharacterBone>(kFirstPersonArmsRequiredBones)
        : std::span<const CharacterBone>(kThirdPersonRequiredBones);
}

[[nodiscard]] inline constexpr std::span<const PlayerRigSocketRole> requiredPlayerRigSockets(
    PlayerRigProfile profile) {
    return profile == PlayerRigProfile::FirstPersonArms
        ? std::span<const PlayerRigSocketRole>(kFirstPersonArmsRequiredSockets)
        : std::span<const PlayerRigSocketRole>(kThirdPersonRequiredSockets);
}

[[nodiscard]] inline constexpr std::span<const std::string_view> canonicalBoneAliases(CharacterBone bone) {
    using namespace std::literals;
    static constexpr std::array root{"root"sv};
    static constexpr std::array pelvis{"pelvis"sv, "hips"sv, "def-pelvis"sv};
    static constexpr std::array spineLower{"spine_lower"sv, "spine.001"sv, "def-spine.001"sv};
    static constexpr std::array spineUpper{"spine_upper"sv, "spine"sv, "spine.003"sv, "def-spine.003"sv};
    static constexpr std::array chest{"chest"sv, "spine.004"sv, "def-spine.004"sv};
    static constexpr std::array neck{"neck"sv, "def-neck"sv};
    static constexpr std::array head{"head"sv, "def-head"sv};
    static constexpr std::array clavicleLeft{"clavicle_l"sv, "clavicle.l"sv, "shoulder.l"sv, "def-shoulder.l"sv};
    static constexpr std::array upperArmLeft{"upper_arm_l"sv, "upper_arm.l"sv, "def-upper_arm.l"sv};
    static constexpr std::array forearmLeft{"forearm_l"sv, "forearm.l"sv, "lower_arm.l"sv, "def-forearm.l"sv};
    static constexpr std::array handLeft{"hand_l"sv, "hand.l"sv, "def-hand.l"sv};
    static constexpr std::array clavicleRight{"clavicle_r"sv, "clavicle.r"sv, "shoulder.r"sv, "def-shoulder.r"sv};
    static constexpr std::array upperArmRight{"upper_arm_r"sv, "upper_arm.r"sv, "def-upper_arm.r"sv};
    static constexpr std::array forearmRight{"forearm_r"sv, "forearm.r"sv, "lower_arm.r"sv, "def-forearm.r"sv};
    static constexpr std::array handRight{"hand_r"sv, "hand.r"sv, "def-hand.r"sv};
    static constexpr std::array thighLeft{"thigh_l"sv, "thigh.l"sv, "def-thigh.l"sv};
    static constexpr std::array calfLeft{"calf_l"sv, "calf.l"sv, "shin.l"sv, "def-shin.l"sv};
    static constexpr std::array footLeft{"foot_l"sv, "foot.l"sv, "def-foot.l"sv};
    static constexpr std::array thighRight{"thigh_r"sv, "thigh.r"sv, "def-thigh.r"sv};
    static constexpr std::array calfRight{"calf_r"sv, "calf.r"sv, "shin.r"sv, "def-shin.r"sv};
    static constexpr std::array footRight{"foot_r"sv, "foot.r"sv, "def-foot.r"sv};
    static constexpr std::array<std::string_view, 0> none{};

    switch (bone) {
    case CharacterBone::Root: return root;
    case CharacterBone::Pelvis: return pelvis;
    case CharacterBone::SpineLower: return spineLower;
    case CharacterBone::SpineUpper: return spineUpper;
    case CharacterBone::Chest: return chest;
    case CharacterBone::Neck: return neck;
    case CharacterBone::Head: return head;
    case CharacterBone::ClavicleLeft: return clavicleLeft;
    case CharacterBone::UpperArmLeft: return upperArmLeft;
    case CharacterBone::ForearmLeft: return forearmLeft;
    case CharacterBone::HandLeft: return handLeft;
    case CharacterBone::ClavicleRight: return clavicleRight;
    case CharacterBone::UpperArmRight: return upperArmRight;
    case CharacterBone::ForearmRight: return forearmRight;
    case CharacterBone::HandRight: return handRight;
    case CharacterBone::ThighLeft: return thighLeft;
    case CharacterBone::CalfLeft: return calfLeft;
    case CharacterBone::FootLeft: return footLeft;
    case CharacterBone::ThighRight: return thighRight;
    case CharacterBone::CalfRight: return calfRight;
    case CharacterBone::FootRight: return footRight;
    case CharacterBone::Count:
    case CharacterBone::Invalid: return none;
    }
    return none;
}

[[nodiscard]] inline constexpr std::span<const std::string_view> playerClipAuthoredAliases(PlayerClipRole role) {
    using namespace std::literals;
    static constexpr std::array idle{"idle"sv, "hard stand"sv, "hard_stand"sv, "stand"sv};
    static constexpr std::array walkForward{"walk_forward"sv, "walk forward"sv, "walk"sv};
    static constexpr std::array walkBackward{"walk_backward"sv, "walk backward"sv, "walk_back"sv};
    static constexpr std::array walkLeft{"walk_left"sv, "walk left"sv, "strafe_left"sv};
    static constexpr std::array walkRight{"walk_right"sv, "walk right"sv, "strafe_right"sv};
    static constexpr std::array run{"run"sv};
    static constexpr std::array sprint{"sprint"sv};
    static constexpr std::array crouchIdle{"crouch_idle"sv, "crouch idle"sv};
    static constexpr std::array crouchMove{"crouch_move"sv, "crouch move"sv, "crouch_walk"sv};
    static constexpr std::array jumpStart{"jump_start"sv, "jump start"sv, "jump"sv};
    static constexpr std::array fall{"fall"sv, "falling"sv};
    static constexpr std::array land{"land"sv, "landing"sv};
    static constexpr std::array hardLand{"hard_land"sv, "hard land"sv};
    static constexpr std::array slide{"slide"sv};
    static constexpr std::array wallRunLeft{"wallrun_left"sv, "wallrun left"sv, "wall_run_left"sv};
    static constexpr std::array wallRunRight{"wallrun_right"sv, "wallrun right"sv, "wall_run_right"sv};
    static constexpr std::array wallJump{"wall_jump"sv, "wall jump"sv};
    static constexpr std::array mantleStart{"mantle_start"sv, "mantle start"sv};
    static constexpr std::array mantleClimb{"mantle_climb"sv, "mantle climb"sv, "mantle"sv};
    static constexpr std::array mantleEnd{"mantle_end"sv, "mantle end"sv};
    static constexpr std::array ads{"ads"sv, "aim"sv};
    static constexpr std::array fire{"fire"sv, "shoot"sv};
    static constexpr std::array reload{"reload"sv};
    static constexpr std::array weaponSwitch{"weapon_switch"sv, "weapon switch"sv, "equip"sv};
    static constexpr std::array death{"death"sv, "die"sv};
    static constexpr std::array<std::string_view, 0> none{};

    switch (role) {
    case PlayerClipRole::Idle: return idle;
    case PlayerClipRole::WalkForward: return walkForward;
    case PlayerClipRole::WalkBackward: return walkBackward;
    case PlayerClipRole::WalkLeft: return walkLeft;
    case PlayerClipRole::WalkRight: return walkRight;
    case PlayerClipRole::Run: return run;
    case PlayerClipRole::Sprint: return sprint;
    case PlayerClipRole::CrouchIdle: return crouchIdle;
    case PlayerClipRole::CrouchMove: return crouchMove;
    case PlayerClipRole::JumpStart: return jumpStart;
    case PlayerClipRole::Fall: return fall;
    case PlayerClipRole::Land: return land;
    case PlayerClipRole::HardLand: return hardLand;
    case PlayerClipRole::Slide: return slide;
    case PlayerClipRole::WallRunLeft: return wallRunLeft;
    case PlayerClipRole::WallRunRight: return wallRunRight;
    case PlayerClipRole::WallJump: return wallJump;
    case PlayerClipRole::MantleStart: return mantleStart;
    case PlayerClipRole::MantleClimb: return mantleClimb;
    case PlayerClipRole::MantleEnd: return mantleEnd;
    case PlayerClipRole::Ads: return ads;
    case PlayerClipRole::Fire: return fire;
    case PlayerClipRole::Reload: return reload;
    case PlayerClipRole::WeaponSwitch: return weaponSwitch;
    case PlayerClipRole::Death: return death;
    case PlayerClipRole::Count: return none;
    }
    return none;
}

[[nodiscard]] inline constexpr std::span<const PlayerClipRole> playerClipFallbackRoles(
    PlayerClipRole role,
    PlayerRigProfile profile) {
    static constexpr std::array<PlayerClipRole, 0> none{};
    static constexpr std::array idle{PlayerClipRole::Idle};
    static constexpr std::array walk{PlayerClipRole::WalkForward, PlayerClipRole::Idle};
    static constexpr std::array run{PlayerClipRole::Run, PlayerClipRole::WalkForward, PlayerClipRole::Idle};
    static constexpr std::array crouch{PlayerClipRole::CrouchIdle, PlayerClipRole::Idle};
    static constexpr std::array jump{PlayerClipRole::JumpStart, PlayerClipRole::Idle};
    static constexpr std::array land{PlayerClipRole::Land, PlayerClipRole::Idle};
    static constexpr std::array combat{PlayerClipRole::Ads, PlayerClipRole::Idle};

    if (role == PlayerClipRole::Idle) {
        return none;
    }
    if (profile == PlayerRigProfile::FirstPersonArms) {
        switch (role) {
        case PlayerClipRole::Ads: return idle;
        case PlayerClipRole::Fire:
        case PlayerClipRole::Reload:
        case PlayerClipRole::WeaponSwitch: return combat;
        default: return idle;
        }
    }

    switch (role) {
    case PlayerClipRole::WalkForward: return idle;
    case PlayerClipRole::WalkBackward:
    case PlayerClipRole::WalkLeft:
    case PlayerClipRole::WalkRight: return walk;
    case PlayerClipRole::Run: return walk;
    case PlayerClipRole::Sprint:
    case PlayerClipRole::Slide:
    case PlayerClipRole::WallRunLeft:
    case PlayerClipRole::WallRunRight: return run;
    case PlayerClipRole::CrouchIdle: return idle;
    case PlayerClipRole::CrouchMove: return crouch;
    case PlayerClipRole::JumpStart: return idle;
    case PlayerClipRole::Fall:
    case PlayerClipRole::WallJump: return jump;
    case PlayerClipRole::Land: return idle;
    case PlayerClipRole::HardLand: return land;
    case PlayerClipRole::MantleStart:
    case PlayerClipRole::MantleClimb:
    case PlayerClipRole::MantleEnd: return idle;
    case PlayerClipRole::Ads: return idle;
    case PlayerClipRole::Fire:
    case PlayerClipRole::Reload:
    case PlayerClipRole::WeaponSwitch: return combat;
    case PlayerClipRole::Death: return idle;
    case PlayerClipRole::Idle:
    case PlayerClipRole::Count: return none;
    }
    return none;
}

[[nodiscard]] inline bool isForbiddenGameplayClipName(std::string_view name) {
    std::string normalized;
    normalized.reserve(name.size());
    for (const unsigned char character : name) {
        if (character >= 'A' && character <= 'Z') {
            normalized.push_back(static_cast<char>(character - 'A' + 'a'));
        } else if ((character >= 'a' && character <= 'z') || (character >= '0' && character <= '9')) {
            normalized.push_back(static_cast<char>(character));
        } else if (!normalized.empty() && normalized.back() != '_') {
            normalized.push_back('_');
        }
    }
    while (!normalized.empty() && normalized.back() == '_') {
        normalized.pop_back();
    }
    const auto matchesForbidden = [&normalized](std::string_view value) {
        return normalized == value ||
            (normalized.size() > value.size() && normalized.ends_with(value) &&
                normalized[normalized.size() - value.size() - 1U] == '_');
    };
    return matchesForbidden("t_pose") || matchesForbidden("tpose") ||
        matchesForbidden("bind_pose") || matchesForbidden("bindpose") ||
        matchesForbidden("rest_pose") || matchesForbidden("restpose");
}

[[nodiscard]] inline constexpr std::optional<CharacterBone> playerRigDirectParent(
    CharacterBone bone,
    PlayerRigProfile profile) {
    switch (bone) {
    case CharacterBone::Root: return std::nullopt;
    case CharacterBone::Pelvis: return CharacterBone::Root;
    case CharacterBone::SpineLower: return CharacterBone::Pelvis;
    case CharacterBone::SpineUpper: return CharacterBone::Pelvis;
    case CharacterBone::Chest: return CharacterBone::SpineUpper;
    case CharacterBone::Neck: return CharacterBone::SpineUpper;
    case CharacterBone::Head: return CharacterBone::Neck;
    case CharacterBone::ClavicleLeft: return CharacterBone::SpineUpper;
    case CharacterBone::UpperArmLeft:
        return profile == PlayerRigProfile::FirstPersonArms
            ? CharacterBone::Root
            : CharacterBone::SpineUpper;
    case CharacterBone::ForearmLeft: return CharacterBone::UpperArmLeft;
    case CharacterBone::HandLeft: return CharacterBone::ForearmLeft;
    case CharacterBone::ClavicleRight: return CharacterBone::SpineUpper;
    case CharacterBone::UpperArmRight:
        return profile == PlayerRigProfile::FirstPersonArms
            ? CharacterBone::Root
            : CharacterBone::SpineUpper;
    case CharacterBone::ForearmRight: return CharacterBone::UpperArmRight;
    case CharacterBone::HandRight: return CharacterBone::ForearmRight;
    case CharacterBone::ThighLeft: return CharacterBone::Pelvis;
    case CharacterBone::CalfLeft: return CharacterBone::ThighLeft;
    case CharacterBone::FootLeft: return CharacterBone::CalfLeft;
    case CharacterBone::ThighRight: return CharacterBone::Pelvis;
    case CharacterBone::CalfRight: return CharacterBone::ThighRight;
    case CharacterBone::FootRight: return CharacterBone::CalfRight;
    case CharacterBone::Count:
    case CharacterBone::Invalid: return std::nullopt;
    }
    return std::nullopt;
}

[[nodiscard]] inline constexpr CharacterBone playerRigSocketParent(
    PlayerRigSocketRole socket,
    PlayerRigProfile profile) {
    switch (socket) {
    case PlayerRigSocketRole::Root: return CharacterBone::Root;
    case PlayerRigSocketRole::Camera:
        return profile == PlayerRigProfile::FirstPersonArms ? CharacterBone::Root : CharacterBone::Head;
    case PlayerRigSocketRole::WeaponRoot:
    case PlayerRigSocketRole::HandRight: return CharacterBone::HandRight;
    case PlayerRigSocketRole::HandLeft: return CharacterBone::HandLeft;
    case PlayerRigSocketRole::Head: return CharacterBone::Head;
    case PlayerRigSocketRole::Backpack: return CharacterBone::SpineUpper;
    case PlayerRigSocketRole::Vfx:
        return profile == PlayerRigProfile::FirstPersonArms
            ? CharacterBone::HandRight
            : CharacterBone::SpineUpper;
    case PlayerRigSocketRole::Count: return CharacterBone::Invalid;
    }
    return CharacterBone::Invalid;
}

[[nodiscard]] inline novacore::animation::SkeletonContract makePlayerSkeletonContract(PlayerRigProfile profile) {
    novacore::animation::SkeletonContract contract;
    contract.name = "nemisis_player_" + std::string(playerRigProfileName(profile));
    contract.version = kCanonicalPlayerRigContractVersion;
    for (const auto bone : requiredPlayerRigBones(profile)) {
        novacore::animation::JointContractRequirement requirement;
        requirement.semantic = std::string(characterBoneName(bone));
        for (const auto alias : canonicalBoneAliases(bone)) {
            requirement.acceptedNames.emplace_back(alias);
        }
        if (const auto parent = playerRigDirectParent(bone, profile); parent.has_value()) {
            requirement.directParentSemantic = std::string(characterBoneName(*parent));
        }
        requirement.requireParentless = bone == CharacterBone::Root;
        contract.joints.push_back(std::move(requirement));
    }
    for (const auto socket : requiredPlayerRigSockets(profile)) {
        novacore::animation::SocketContractRequirement requirement;
        requirement.semantic = std::string(playerRigSocketName(socket));
        requirement.acceptedNames.push_back(requirement.semantic);
        const auto parent = playerRigSocketParent(socket, profile);
        if (parent != CharacterBone::Invalid) {
            requirement.jointSemantic = std::string(characterBoneName(parent));
        }
        requirement.requireVerifiedJointBinding = true;
        contract.sockets.push_back(std::move(requirement));
    }
    if (profile == PlayerRigProfile::ThirdPerson) {
        novacore::animation::SocketContractRequirement backpack;
        backpack.semantic = std::string(playerRigSocketName(PlayerRigSocketRole::Backpack));
        backpack.acceptedNames.push_back(backpack.semantic);
        backpack.jointSemantic = std::string(characterBoneName(CharacterBone::SpineUpper));
        backpack.required = false;
        backpack.requireVerifiedJointBinding = true;
        contract.sockets.push_back(std::move(backpack));
    }
    return contract;
}

} // namespace nemisis::player
