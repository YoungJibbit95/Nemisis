#pragma once

#include "nemisis/player/PlayerAnimation.hpp"
#include "nemisis/player/StudioPlayback.hpp"
#include "nemisis/player/PlayerHandConstraints.hpp"

#include "novacore/animation/AnimationRuntime.hpp"
#include "novacore/assets/GltfAnimationBridge.hpp"
#include "novacore/assets/GltfDocument.hpp"

#include <array>
#include <initializer_list>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace novacore::physics { class PhysicsWorld; }

namespace nemisis::player {

namespace pose_detail { struct LoadTransfer; }

struct PlayerSkeletalAnimatorStats final {
    std::size_t jointCount = 0;
    std::size_t socketCount = 0;
    std::size_t clipCount = 0;
    std::size_t skinnedPrimitiveCount = 0;
    std::size_t skinnedVertexCount = 0;
    std::uint64_t evaluatedFrameCount = 0;
    std::uint64_t failedFrameCount = 0;
    std::uint64_t sampledFrameCount = 0;
    std::uint64_t skinnedFrameCount = 0;
    std::uint64_t constrainedFrameCount = 0;
    std::uint64_t unreachableHandFrameCount = 0;
    std::uint64_t invalidHandFrameCount = 0;
    PlayerHandConstraintResult handConstraints{};
    std::string currentClip;
    std::string upperBodyClip;
    float upperBodyWeight = 0.0F;
    bool initialized = false;
    bool poseReady = false;
};

struct ProjectRifleAim final {
    float weight = 0.0F;
    float modelPitchDegrees = 0.0F;
    float modelYawDegrees = 0.0F;
};

struct ObserverGaitRoot final {
    novacore::math::Vec3 position;
    float yawDegrees = 0.0F;
};

enum class PlayerGripPose { Standard, RifleSupport, Sidearm, Vesper };

enum class SkinningOutput { Vertices, JointPalettes };
enum class PlayerMeshPart { Primary, Companion };

class PlayerSkeletalAnimator final {
  public:
    [[nodiscard]] bool initialize(const novacore::assets::GltfMeshData& meshData,
                                  const novacore::assets::GltfMeshData* companion = nullptr);
    [[nodiscard]] bool initializeShared(std::shared_ptr<const novacore::assets::GltfMeshData> meshData,
                                        SkinningOutput initialOutput,
                                        const novacore::assets::GltfMeshData* companion = nullptr);
    void reset();

    [[nodiscard]] bool update(const CharacterAnimationFrame& frame, float deltaSeconds,
                              const PlayerHandTargets* handTargets = nullptr);

    // Sample once, read eye, evaluate the shared weapon, constrain and skin once.
    [[nodiscard]] bool samplePose(const CharacterAnimationFrame& frame, float deltaSeconds,
                                  ProjectRifleAim aim = {}, PlayerGripPose grip = PlayerGripPose::Standard,
                                  std::optional<ObserverGaitRoot> observerRoot = std::nullopt);
    // Sample the surface under each Project boot after stance and root
    // placement, before hand IK and skinning. Bit 0 is left, bit 1 right.
    unsigned fitGroundedFeet(const CharacterAnimationFrame& frame, movement::MovementMode mode,
                             const novacore::physics::PhysicsWorld& world, novacore::math::Vec3 feet,
                             const novacore::animation::Mat4& worldFromRig);
    // Rotate the clavicles before choosing elbow poles and solving the palms.
    void fitRifleShoulders(float clearance);
    // Discard the pending pose if this frame cannot resolve its equipment.
    void abortSample() noexcept;
    // Install before sampling. Missing sockets, missing resources and exceptions
    // all release this frame's sample. A nested caller cannot discard its parent.
    class AbortUnskinnedSample final {
      public:
        explicit AbortUnskinnedSample(PlayerSkeletalAnimator& animator) noexcept
            : owner_(animator.samplePending_ ? nullptr : &animator) {}
        ~AbortUnskinnedSample() { if (owner_) owner_->abortSample(); }
        AbortUnskinnedSample(const AbortUnskinnedSample&) = delete;
        AbortUnskinnedSample& operator=(const AbortUnskinnedSample&) = delete;

      private:
        PlayerSkeletalAnimator* owner_;
    };
    void previewStudioTake(float deltaSeconds);
    [[nodiscard]] bool skinPose(const PlayerHandTargets* handTargets = nullptr,
                                SkinningOutput output = SkinningOutput::Vertices);
    [[nodiscard]] const novacore::assets::GltfMeshData& bindMesh(PlayerMeshPart part) const;
    [[nodiscard]] std::span<const novacore::animation::Mat4> jointPalette(PlayerMeshPart part) const;
    // Materialize the already solved pose if the backend declines a palette.
    [[nodiscard]] bool ensureCpuVertices();

    [[nodiscard]] const novacore::assets::GltfMeshData* skinnedMesh() const;
    [[nodiscard]] const novacore::assets::GltfMeshData* skinnedCompanion() const;
    [[nodiscard]] const novacore::animation::GlobalPose* globalPose() const;
    [[nodiscard]] const novacore::animation::Skeleton& skeleton() const { return animationAsset_.skeleton; }
    void fitElbowPolesToHands(PlayerHandTargets& targets) const;
    bool applyVesperCup(const novacore::assets::GltfMeshData& equipment,float reloadTime,float weight);
    [[nodiscard]] bool socketTransform(std::string_view socketName, novacore::animation::Mat4& outTransform) const;
    // Translation of the landing grip from cue entry, in mesh space.
    [[nodiscard]] novacore::math::Vec3 equippedGripDisplacement() const { return equippedGripDisplacement_; }

    [[nodiscard]] float rifleIdleCarryWeight() const { return rifleIdleCarryWeight_; }

    [[nodiscard]] const PlayerSkeletalAnimatorStats& stats() const;
    [[nodiscard]] const std::vector<std::string>& warnings() const;
    [[nodiscard]] const std::vector<std::string>& errors() const;

  private:
    struct ObserverLeg final {
        novacore::animation::JointIndex thigh;
        novacore::animation::JointIndex calf;
        novacore::animation::JointIndex foot;
        novacore::math::Vec3 ankleAtRest;
        novacore::math::Quat bootAtRest;
        std::optional<novacore::math::Vec3> plantedAnkle;
    };

    struct TraversalRig final {
        novacore::animation::JointIndex pelvis{};
        std::array<std::optional<novacore::animation::JointIndex>, 2> bodyRoots{};
        std::array<std::optional<novacore::animation::JointIndex>, 2> chestRoots{};
        std::array<ObserverLeg, 2> legs{};
        float legLength = 0.0F;
    };

    struct StepHistory {
        struct Boot {
            novacore::math::Vec3 ankle{};
            novacore::math::Vec3 release{};
            bool planted = false;
        };
        std::array<Boot, 2> boots{};
        novacore::math::Vec3 origin{};
        std::uint64_t tick = 0;
    };

    [[nodiscard]] bool bindObserverGait();
    void clearPoseHistory();
    [[nodiscard]] bool startIdlePlayback();
    [[nodiscard]] bool sampleObserverGait(const CharacterAnimationFrame& frame, float deltaSeconds,
                                          const std::optional<ObserverGaitRoot>& root);
    [[nodiscard]] bool bindTraversalRig();
    [[nodiscard]] bool sampleProjectGait(const CharacterAnimationFrame& frame, const pose_detail::LoadTransfer& load);
    [[nodiscard]] bool sampleTraversalPose(const CharacterAnimationFrame& frame, float deltaSeconds);
    [[nodiscard]] const novacore::animation::AnimationClip* selectClip(CharacterAnimationClip clip) const;
    [[nodiscard]] const novacore::animation::AnimationClip*
    findClipByHints(std::initializer_list<std::string_view> hints) const;
    [[nodiscard]] bool activateClip(const novacore::animation::AnimationClip& clip, float transitionSeconds,
                                    float startTime = 0.0F);
    [[nodiscard]] bool skinMeshes(const novacore::animation::GlobalPose& pose,
                                  SkinningOutput output = SkinningOutput::Vertices);

    std::shared_ptr<const novacore::assets::GltfMeshData> sourceMesh_;
    novacore::assets::GltfMeshData skinnedMesh_;
    novacore::assets::GltfAnimationAsset animationAsset_;
    novacore::assets::GltfAnimationAsset primarySkinAsset_;
    novacore::assets::GltfAnimationAsset companionSkinAsset_;
    novacore::assets::GltfMeshData companionSource_;
    novacore::assets::GltfMeshData companionSkinned_;
    std::vector<std::size_t> primaryPoseMap_;
    std::vector<std::size_t> companionPoseMap_;
    novacore::animation::GlobalPose partPose_;
    std::vector<novacore::animation::Mat4> primaryPalette_;
    std::vector<novacore::animation::Mat4> companionPalette_;
    bool cpuVerticesCurrent_ = false;
    bool hasCompanion_ = false;
    studio::ArmTake studioTake_;
    bool studioFrame_ = false;
    bool samplePending_ = false;
    std::uint32_t poseGeneration_ = 0;
    novacore::animation::AnimationRuntime runtime_;
    PlayerHandConstraintRig handRig_{};
    std::optional<WallBracePose> lastBrace_{};
    float withdrawalAge_ = 0.0F;
    novacore::animation::LocalPose constrainedLocal_;
    novacore::animation::GlobalPose constrainedGlobal_;
    bool constrainedPoseReady_ = false;
    std::array<ObserverLeg, 2> observerLegs_{};
    std::optional<novacore::animation::JointIndex> observerPelvis_;
    novacore::animation::JointIndex observerSpine_{};
    std::optional<novacore::math::Vec3> previousObserverOrigin_;
    novacore::math::Vec3 observerTravel_{};
    float observerGaitPhase_ = 0.0F;
    float observerGaitWeight_ = 0.0F;
    TraversalRig traversalRig_{};
    StepHistory supportHistory_{};
    float traversalRise_ = 0.0F;
    float traversalFall_ = 0.0F;
    float traversalStrafe_ = 0.0F;
    std::array<novacore::animation::JointIndex, 2> projectAimChest_{};
    const novacore::animation::AnimationClip* activeClip_ = nullptr;
    const novacore::animation::AnimationClip* landClip_ = nullptr;
    const novacore::animation::AnimationClip* gloveCarryClip_ = nullptr;
    const novacore::animation::AnimationClip* gloveReloadClip_ = nullptr;
    std::optional<novacore::math::Vec3> equippedGripAnchor_;
    novacore::math::Vec3 equippedGripDisplacement_{};
    float gripFadeRemaining_ = 0.0F;
    float rifleIdleCarryWeight_ = 0.0F;
    const novacore::animation::AnimationClip* readyClip_ = nullptr;
    const novacore::animation::AnimationClip* armedIdleClip_ = nullptr;
    const novacore::animation::AnimationClip* readyWalkClip_ = nullptr;
    const novacore::animation::AnimationClip* readyRunClip_ = nullptr;
    const novacore::animation::AnimationClip* sidearmGripClip_ = nullptr;
    novacore::animation::LayerMask upperBodyMask_;
    bool upperBodyMaskReady_ = false;
    PlayerSkeletalAnimatorStats stats_;
    std::vector<std::string> warnings_;
    std::vector<std::string> errors_;

    // The last committed free grip, in arm model space. Sampling and querying
    // sockets never publish new history. No camera or world contact is cached.
    std::optional<std::array<novacore::math::Vec3, 2>> previousGripPoles_;
    PlayerGripPose sampledGrip_ = PlayerGripPose::Standard;
    RifleShot sampledShot_{};
    float sampledAds_ = 0.F;
    float gripDelta_ = 0.F;
};

} // namespace nemisis::player
