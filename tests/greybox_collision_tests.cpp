#include "nemisis/dev/GreyboxCollision.hpp"
#include "nemisis/movement/MovementSystem.hpp"

#include "novacore/physics/CharacterController.hpp"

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

nemisis::dev::GreyboxCollisionQuery queryAt(novacore::math::Vec3 position) {
    nemisis::dev::GreyboxCollisionQuery query{};
    query.position = position;
    query.previousPosition = position;
    query.radius = 0.42F;
    query.height = 1.80F;
    return query;
}

void testPrototypeInsertionPoints() {
    for (const auto& map : nemisis::dev::kPrototypeMaps) {
        const auto world = nemisis::dev::loadPrototypeWorld(map);
        const auto collision = nemisis::dev::buildGreyboxPhysicsWorld(world);
        const auto atSpawn = nemisis::dev::resolveGreyboxPlayerCollision(world, collision, queryAt(world.playerSpawn));
        expect(atSpawn.grounded && (atSpawn.position - world.playerSpawn).lengthSquared() < 0.04F,
            std::string(map.title) + " insertion is grounded and clear of architecture");
        auto step = queryAt(atSpawn.position);
        step.useSweep = true;
        step.position.z += 0.5F;
        const auto forward = nemisis::dev::resolveGreyboxPlayerCollision(world, collision, step);
        expect(forward.position.z > atSpawn.position.z + 0.4F,
            std::string(map.title) + " insertion allows forward movement");
    }
}

void testBoundsClamp() {
    const auto world = nemisis::dev::createDevRangeGreyboxWorld();
    const auto result = nemisis::dev::resolveGreyboxPlayerCollision(
        world,
        queryAt({40.0F, 0.0F, -12.0F}));

    expect(result.blocked, "out-of-bounds player is corrected");
    expect(result.position.x <= world.boundsHalfExtents.x - 0.42F + 0.001F, "bounds correction clamps x");
    expect(!result.lastPrimitiveId.empty(), "bounds correction reports a source");
    expect(
        std::any_of(
            result.contacts.begin(),
            result.contacts.end(),
            [](const nemisis::dev::GreyboxContact& contact) {
                return contact.role == nemisis::dev::GreyboxContactRole::Bounds && contact.blocking;
            }),
        "bounds correction appears in greybox contact list");
}

void testNysaVaultApproach() {
    using namespace nemisis;
    const auto map = std::ranges::find(dev::kPrototypeMaps, "nysa", &dev::PrototypeMap::slug);
    const auto world = dev::loadPrototypeWorld(*map);
    const auto model = std::ranges::find(world.models, dev::kNysaSampleVaultAsset,
                                         &dev::PrototypeModel::nearAsset);
    const auto* cover = dev::findPrimitive(world, "nw_sample_freezer");
    expect(model != world.models.end() && cover, "Nysa sample vault and cover are both present");
    if (model == world.models.end() || !cover) return;
    expect(model->geometryLodHeightMeters == cover->halfExtents.y * 2.0F,
           "the screen-space LOD selector receives the vault's full height");
    expect(model->yawDegrees == 180.0F, "the canonical cabinet doors face into the northwest lab");
    const auto pivot = model->position;
    expect((cover->center - pivot - novacore::math::Vec3{0, 1.25F, 0}).lengthSquared() < .00001F &&
           (cover->halfExtents - novacore::math::Vec3{.95F, 1.25F, .50F}).lengthSquared() < .00001F,
           "the sample vault floor pivot fits the existing cover");
    const auto physics = dev::buildGreyboxPhysicsWorld(world);
    const movement::MovementSystem motor;
    player::PlayerInputCommand forward;
    forward.move.y = 1;
    // Both paths start in the lab facing the storage bay. One meets its door,
    // the other clears its left side with an ordinary standing capsule.
    for (const float offset : {0.F, -1.65F}) {
        movement::PlayerMovementState state;
        state.position = pivot + novacore::math::Vec3{offset, 0, -3.F};
        for (int tick = 0; tick < 52; ++tick) {
            const auto previous = state.position;
            state = motor.simulate(state, forward, 1.F / 60.F);
            auto query = queryAt(state.position);
            query.previousPosition = previous;
            query.useSweep = true;
            const auto collision = dev::resolveGreyboxPlayerCollision(world, physics, query);
            state.position = collision.position;
            state.velocity = dev::clipGreyboxVelocity(state.velocity, collision, false);
        }
        const float stop = pivot.z - cover->halfExtents.z - dev::kPlayerCapsuleRadius;
        expect(offset == 0.F ? std::abs(state.position.z - stop) < .025F : state.position.z > pivot.z + .5F,
               "standing approach stops at the vault face and passes in the adjacent aisle");
    }
}

void testCoverPushout() {
    const auto world = nemisis::dev::createDevRangeGreyboxWorld();
    const auto result = nemisis::dev::resolveGreyboxPlayerCollision(
        world,
        queryAt({-8.0F, 0.0F, 4.0F}));

    expect(result.blocked, "player inside cover is pushed out");
    expect(result.hitCount >= 1, "cover collision increments hit count");
    expect(result.lastPrimitiveId == "cover_left_mid", "cover correction reports primitive id");
}

void testOpenLaneStaysFree() {
    const auto world = nemisis::dev::createDevRangeGreyboxWorld();
    const auto result = nemisis::dev::resolveGreyboxPlayerCollision(
        world,
        queryAt(world.playerSpawn));

    expect(!result.blocked, "player spawn is not blocked");
    expect(result.hitCount == 0, "open lane has no blocking collision");
    expect(result.grounded, "feet at floor are grounded");
    expect(result.groundPrimitiveId == "floor_main", "open lane reports floor as ground");
    expect(!result.onRamp, "open lane is not on a ramp");
    expect(!result.stepped, "open lane is not a step");
    expect(result.contacts.size() == 1, "open lane exposes one greybox contact");
    expect(result.contacts.front().role == nemisis::dev::GreyboxContactRole::Ground, "open lane contact is ground");
    expect(result.contacts.front().walkable, "open lane contact is walkable");
}

void testRampSurfaceGroundsPlayer() {
    const auto world = nemisis::dev::createDevRangeGreyboxWorld();
    const auto result = nemisis::dev::resolveGreyboxPlayerCollision(
        world,
        queryAt({-13.5F, 0.28F, -1.0F}));

    expect(result.grounded, "player snaps to ramp surface");
    expect(result.onRamp, "ramp collision reports ramp state");
    expect(!result.blocked, "walkable ramp does not block movement");
    expect(result.groundPrimitiveId == "ramp_left_slide", "ramp collision reports primitive id");
    expect(result.position.y > 0.40F && result.position.y < 0.50F, "ramp collision resolves sampled height");
    expect(result.groundNormal.y > 0.98F, "ramp normal stays walkable");
    expect(result.groundNormal.z < 0.0F, "positive-z ramp normal leans against slope");

    const auto highResult = nemisis::dev::resolveGreyboxPlayerCollision(
        world,
        queryAt({-13.5F, 0.12F, 2.65F}));
    expect(highResult.grounded, "player can ground near ramp top");
    expect(highResult.onRamp, "ramp top still reports ramp state");
    expect(highResult.groundPrimitiveId == "ramp_left_slide", "ramp top reports primitive id");
    expect(highResult.position.y > 0.82F, "ramp top resolves high surface");
}

void testAssetCollisionProxiesBlockAndGroundPlayer() {
    const auto world = nemisis::dev::createDevRangeGreyboxWorld();

    const auto crate = nemisis::dev::resolveGreyboxPlayerCollision(
        world,
        queryAt({3.60F, 0.0F, -3.95F}));
    expect(crate.blocked, "A2 cover crate collision proxy blocks player");
    expect(crate.lastPrimitiveId == "asset_a2_cover_crate_collision", "A2 crate collision reports proxy id");

    const auto ramp = nemisis::dev::resolveGreyboxPlayerCollision(
        world,
        queryAt({-5.65F, 0.08F, -5.35F}));
    expect(ramp.grounded, "A2 slide ramp proxy grounds player");
    expect(ramp.onRamp, "A2 slide ramp proxy reports ramp state");
    expect(ramp.groundPrimitiveId == "asset_a2_slide_ramp_collision", "A2 ramp collision reports proxy id");

    nemisis::dev::GreyboxCollisionQuery wallrun{};
    wallrun.position = {4.92F, 0.78F, -5.20F};
    wallrun.radius = 0.42F;
    wallrun.height = 1.80F;
    wallrun.wallProbeDistance = 0.60F;
    wallrun.enableGroundSnap = false;
    const auto wallrunResult = nemisis::dev::resolveGreyboxPlayerCollision(world, wallrun);
    expect(wallrunResult.nearWallRunSurface, "A2 wallrun panel proxy reports runnable contact");
    expect(wallrunResult.wallPrimitiveId == "asset_a2_wallrun_panel_collision", "A2 wallrun proxy reports id");
}

void testLowStepIsWalkable() {
    const auto world = nemisis::dev::createDevRangeGreyboxWorld();
    const auto result = nemisis::dev::resolveGreyboxPlayerCollision(
        world,
        queryAt({-3.5F, 0.0F, -7.0F}));

    expect(result.grounded, "player remains grounded on low step");
    expect(result.stepped, "low step reports stepped state");
    expect(!result.blocked, "low step does not block movement");
    expect(result.groundPrimitiveId == "step_training_low", "step collision reports primitive id");
    expect(result.position.y > 0.34F && result.position.y < 0.38F, "step collision resolves top height");
    expect(
        std::any_of(
            result.contacts.begin(),
            result.contacts.end(),
            [](const nemisis::dev::GreyboxContact& contact) {
                return contact.role == nemisis::dev::GreyboxContactRole::Step &&
                    contact.primitiveId == "step_training_low";
            }),
        "low step appears as explicit contact role");
}

void testRisingJumpDoesNotSnapBackToGround() {
    const auto world = nemisis::dev::createDevRangeGreyboxWorld();
    nemisis::dev::GreyboxCollisionQuery query{};
    query.position = {0.0F, 0.10F, -12.0F};
    query.radius = 0.42F;
    query.height = 1.80F;
    query.snapDownDistance = 0.35F;
    query.enableGroundSnap = false;

    const auto result = nemisis::dev::resolveGreyboxPlayerCollision(world, query);

    expect(!result.grounded, "rising player does not snap back to floor");
    expect(result.position.y > 0.09F, "rising collision preserves upward clearance");
    expect(result.groundPrimitiveId.empty(), "rising collision does not keep stale ground id");
}

void testAirborneStepUpCanBeDisabled() {
    const auto world = nemisis::dev::createDevRangeGreyboxWorld();
    nemisis::dev::GreyboxCollisionQuery query{};
    query.position = {-3.5F, 0.12F, -7.0F};
    query.radius = 0.42F;
    query.height = 1.80F;
    query.enableGroundSnap = false;
    query.enableStepUp = false;

    const auto result = nemisis::dev::resolveGreyboxPlayerCollision(world, query);

    expect(!result.grounded, "airborne player does not step onto low cover when step-up is disabled");
    expect(!result.stepped, "disabled step-up does not emit step telemetry");
}

void testLeavingRaisedSupportBecomesAirborne() {
    const auto world = nemisis::dev::createDevRangeGreyboxWorld();
    nemisis::dev::GreyboxCollisionQuery query{};
    query.position = {-9.0F, 0.36F, -4.0F};
    query.radius = 0.42F;
    query.height = 1.80F;
    query.snapDownDistance = 0.20F;

    const auto result = nemisis::dev::resolveGreyboxPlayerCollision(world, query);

    expect(!result.grounded, "player past low-step support becomes airborne");
    expect(result.groundPrimitiveId.empty(), "off-support collision does not report stale ground");
}

void testSweepStopsFastLedgeTunneling() {
    const auto world = nemisis::dev::createDevRangeGreyboxWorld();
    auto query = queryAt({3.8F, 0.0F, -3.0F});
    query.previousPosition = {3.8F, 0.0F, -10.0F};
    query.useSweep = true;

    const auto result = nemisis::dev::resolveGreyboxPlayerCollision(world, query);

    expect(result.swept, "greybox collision reports sweep path");
    expect(result.sweepHit, "greybox sweep catches high-speed ledge hit");
    expect(result.sweepPrimitiveId == "ledge_training_mid", "greybox sweep reports ledge primitive");
    expect(result.position.z < -7.75F, "greybox sweep stops before ledge face");
    expect(result.blocked, "greybox sweep marks blocked movement");
    expect(!result.sweepContacts.empty(), "greybox sweep exposes sweep contacts");
    expect(
        std::any_of(
            result.contacts.begin(),
            result.contacts.end(),
            [](const nemisis::dev::GreyboxContact& contact) {
                return contact.role == nemisis::dev::GreyboxContactRole::Sweep &&
                    contact.primitiveId == "ledge_training_mid";
            }),
        "greybox sweep contact is merged into final contact list");
}

void testSweepAllowsValidLowStep() {
    const auto world = nemisis::dev::createDevRangeGreyboxWorld();
    auto query = queryAt({-3.5F, 0.0F, -6.8F});
    query.previousPosition = {-3.5F, 0.0F, -9.0F};
    query.useSweep = true;

    const auto result = nemisis::dev::resolveGreyboxPlayerCollision(world, query);

    expect(result.swept, "low-step query uses sweep");
    expect(!result.sweepHit, "valid low-step movement is not side-blocked by sweep");
    expect(result.grounded, "swept low-step movement resolves as grounded");
    expect(result.stepped, "swept low-step movement preserves step telemetry");
    expect(result.groundPrimitiveId == "step_training_low", "swept low-step movement grounds on step primitive");
}

void testMidLedgeStillBlocksWithoutMantle() {
    const auto world = nemisis::dev::createDevRangeGreyboxWorld();
    const auto result = nemisis::dev::resolveGreyboxPlayerCollision(
        world,
        queryAt({3.8F, 0.0F, -6.5F}));

    expect(result.blocked, "mid ledge blocks until mantle exists");
    expect(!result.stepped, "mid ledge is above step height");
    expect(result.lastPrimitiveId == "ledge_training_mid", "mid ledge reports primitive id");
}

void testMidLedgeReportsMantleCandidate() {
    const auto world = nemisis::dev::createDevRangeGreyboxWorld();
    nemisis::dev::GreyboxCollisionQuery query{};
    query.position = {3.8F, 0.0F, -8.05F};
    query.mantleForward = {0.0F, 0.0F, 1.0F};
    query.mantleMaxDistance = 1.45F;
    query.mantleMinHeight = 0.44F;
    query.mantleMaxHeight = 1.45F;

    const auto result = nemisis::dev::resolveGreyboxPlayerCollision(world, query);

    expect(result.mantleCandidate, "mid ledge reports mantle candidate when approached from front");
    expect(result.mantlePrimitiveId == "ledge_training_mid", "mantle candidate reports primitive id");
    expect(result.mantleKind == nemisis::dev::GreyboxPrimitiveKind::Ledge, "mantle candidate reports primitive kind");
    expect(result.mantleTargetPosition.y > 1.25F && result.mantleTargetPosition.y < 1.35F, "mantle target lands on ledge top");
    expect(result.mantleNormal.z < 0.0F, "mantle normal faces approach");

    nemisis::dev::GreyboxCollisionQuery topQuery{};
    topQuery.position = result.mantleTargetPosition;
    const auto topResult = nemisis::dev::resolveGreyboxPlayerCollision(world, topQuery);
    expect(topResult.grounded, "mantle target is grounded");
    expect(!topResult.blocked, "mantle target does not side-block");
    expect(topResult.groundPrimitiveId == "ledge_training_mid", "mantle target grounds on ledge");
}

void testWallRunPanelReportsSurfaceContact() {
    const auto world = nemisis::dev::createDevRangeGreyboxWorld();
    nemisis::dev::GreyboxCollisionQuery query{};
    query.position = {-18.1F, 0.72F, -5.5F};
    query.radius = 0.42F;
    query.height = 1.80F;
    query.wallProbeDistance = 0.55F;
    query.enableGroundSnap = false;

    const auto result = nemisis::dev::resolveGreyboxPlayerCollision(world, query);

    expect(result.blocked, "wallrun panel still blocks capsule penetration");
    expect(!result.grounded, "airborne wallrun probe does not snap to floor");
    expect(result.nearWallRunSurface, "wallrun panel reports runnable surface contact");
    expect(result.wallPrimitiveId == "wallrun_left_panel_a", "wallrun contact reports primitive id");
    expect(result.wallKind == nemisis::dev::GreyboxPrimitiveKind::WallRunPanel, "wallrun contact reports primitive kind");
    expect(result.wallTangent.lengthSquared() > 0.5F, "wallrun contact provides tangent direction");
}

void testSweepReportsWallRunPanelContact() {
    const auto world = nemisis::dev::createDevRangeGreyboxWorld();
    auto query = queryAt({-19.5F, 0.72F, -4.0F});
    query.previousPosition = {-16.5F, 0.72F, -5.5F};
    query.useSweep = true;
    query.enableGroundSnap = false;
    query.wallProbeDistance = 0.55F;

    const auto result = nemisis::dev::resolveGreyboxPlayerCollision(world, query);

    expect(result.sweepHit, "greybox sweep hits wallrun panel");
    expect(result.sweepPrimitiveId == "wallrun_left_panel_a", "greybox sweep reports wallrun panel id");
    expect(result.nearWallRunSurface, "greybox sweep preserves wallrun surface telemetry");
    expect(result.sweepNormal.x > 0.5F, "greybox sweep reports wall normal");
    expect(result.appliedDisplacement.z > 0.8F, "greybox sweep keeps tangential movement");
    expect(
        std::string_view(nemisis::dev::greyboxContactRoleName(nemisis::dev::GreyboxContactRole::Wall)) == "wall",
        "greybox contact role names are stable");
}

novacore::physics::PhysicsWorld makeCornerDepenetrationWorld(bool reverseOrder) {
    novacore::physics::StaticCollider alpha{
        "alpha_wall",
        novacore::physics::SurfaceKind::Wall,
        {0.0F, 1.0F, 0.0F},
        {0.25F, 1.0F, 2.0F},
        true,
    };
    novacore::physics::StaticCollider beta{
        "beta_wall",
        novacore::physics::SurfaceKind::Wall,
        {0.0F, 1.0F, 0.0F},
        {2.0F, 1.0F, 0.25F},
        true,
    };
    novacore::physics::PhysicsWorld world;
    if (reverseOrder) {
        world.addStaticCollider(beta);
        world.addStaticCollider(alpha);
    } else {
        world.addStaticCollider(alpha);
        world.addStaticCollider(beta);
    }
    return world;
}

void testDepenetrationIsIndependentOfColliderInsertionOrder() {
    auto forwardWorld = makeCornerDepenetrationWorld(false);
    auto reverseWorld = makeCornerDepenetrationWorld(true);
    novacore::physics::CharacterQuery query{};
    query.position = {0.1F, 0.4F, 0.1F};
    query.radius = 0.42F;
    query.height = 1.8F;
    query.enableGroundSnap = false;
    query.enableStepUp = false;
    query.maxDepenetrationIterations = 8;

    const auto forward = forwardWorld.resolveCharacter(query);
    const auto reverse = reverseWorld.resolveCharacter(query);
    expect(forward.blocked && reverse.blocked, "corner overlap depenetrates in both collider orders");
    expect(std::abs(forward.position.x - reverse.position.x) <= 0.00001F,
           "depenetration x is independent of insertion order");
    expect(std::abs(forward.position.z - reverse.position.z) <= 0.00001F,
           "depenetration z is independent of insertion order");
    expect(forward.depenetrationIterations == reverse.depenetrationIterations,
           "depenetration iteration count is deterministic");
    expect(forward.contacts.size() == reverse.contacts.size(), "depenetration contact count is deterministic");
}

void testCapsuleSweepUsesRoundedCorner() {
    novacore::physics::PhysicsWorld world;
    world.addStaticCollider(novacore::physics::StaticCollider{
        "corner_block",
        novacore::physics::SurfaceKind::Wall,
        {0.0F, 1.0F, 0.0F},
        {0.5F, 1.0F, 0.5F},
        true,
    });
    novacore::physics::CharacterSweepQuery query{};
    query.startPosition = {-1.2F, 0.25F, 1.2F};
    query.desiredDisplacement = {0.3F, 0.0F, -0.3F};
    query.radius = 0.5F;
    query.height = 1.8F;
    query.enableGroundSnap = false;
    query.enableStepUp = false;

    const auto result = world.sweepCharacter(query);
    expect(!result.hit, "rounded capsule corner does not collide with empty expanded-AABB corner");
    expect(result.resolve.position.x > -0.91F && result.resolve.position.z < 0.91F,
           "rounded capsule corner sweep applies full clear displacement");
}

void testVerticalCapsuleSweepCatchesFastLanding() {
    novacore::physics::PhysicsWorld world;
    world.addStaticCollider(novacore::physics::StaticCollider{
        "drop_step",
        novacore::physics::SurfaceKind::Cover,
        {0.0F, 0.2F, 0.0F},
        {1.0F, 0.2F, 1.0F},
        true,
        novacore::physics::RampDirection::None,
        0.4F,
    });
    novacore::physics::CharacterSweepQuery query{};
    query.startPosition = {0.0F, 2.0F, 0.0F};
    query.desiredDisplacement = {0.0F, -3.0F, 0.0F};
    query.radius = 0.42F;
    query.height = 1.8F;
    query.enableStepUp = false;

    const auto result = world.sweepCharacter(query);
    expect(result.hit, "vertical capsule sweep catches high-speed landing");
    expect(result.hitColliderId == "drop_step", "vertical capsule sweep reports landed collider");
    expect(result.hitNormal.y > 0.99F, "vertical capsule landing exposes walkable up normal");
    expect(result.resolve.grounded, "vertical capsule landing ends grounded");
    expect(std::abs(result.resolve.position.y - 0.4F) <= 0.01F,
           "vertical capsule landing resolves to top surface without tunneling");
}

void testCrouchClearanceThroughLowPassage() {
    using namespace nemisis;
    dev::GreyboxWorld world;
    world.primitives.push_back({"duct_roof", dev::GreyboxPrimitiveKind::Wall,
        {0.0F, 1.50F, 0.0F}, {2.0F, 0.10F, 1.0F}, {}, true});
    const auto physics = dev::buildGreyboxPhysicsWorld(world);
    auto q = queryAt({0.0F, 0.0F, -0.5F});
    q.previousPosition = {0.0F, 0.0F, -2.0F};
    q.useSweep = true;
    expect(dev::resolveGreyboxPlayerCollision(world, physics, q).position.z < -1.0F,
           "standing capsule is stopped at a 1.40 m opening");
    q.height = dev::playerCapsuleHeight(1.0F);
    const auto inside = dev::resolveGreyboxPlayerCollision(world, physics, q);
    expect(std::abs(inside.position.z + 0.5F) < 0.001F && std::abs(inside.position.y) < 0.01F,
           "short capsule can enter the opening with its feet on the ground");
    expect(!dev::canStandFromCrouch(physics, inside.position, 1.0F),
           "releasing crouch cannot expand the capsule through the roof");
    q.previousPosition = inside.position;
    q.position.z = 2.0F;
    const auto outside = dev::resolveGreyboxPlayerCollision(world, physics, q);
    expect(outside.position.z > 1.99F && dev::canStandFromCrouch(physics, outside.position, 1.0F),
           "the capsule can leave the opening and regain standing clearance");

    movement::MovementSystem motor;
    movement::PlayerMovementState stance;
    stance.position = inside.position;
    stance.crouchFraction = 1.0F;
    stance.crouched = true;
    for (int tick = 0; tick < 12; ++tick) {
        player::PlayerInputCommand command;
        command.crouchHeld = !dev::canStandFromCrouch(physics, stance.position, stance.crouchFraction);
        stance = motor.simulate(stance, command, 1.0F / 60.0F);
    }
    expect(stance.crouchFraction == 1.0F && (stance.position - inside.position).lengthSquared() < 0.0001F,
           "repeated stand attempts cause no drift or displacement under the roof");
    stance.position = outside.position;
    for (int tick = 0; tick < 12; ++tick) {
        stance = motor.simulate(stance, {}, 1.0F / 60.0F);
    }
    expect(!stance.crouched && dev::playerCapsuleHeight(stance.crouchFraction) == dev::kPlayerStandingHeight &&
           (stance.position - outside.position).lengthSquared() < 0.0001F,
           "returning to standing in the clear keeps foot position continuous");
}

void testJumpUnderLowRoof(novacore::math::Vec2 move) {
    using namespace nemisis;
    dev::GreyboxWorld world;
    constexpr float underside = 2.20F;
    world.primitives.push_back({"low_roof", dev::GreyboxPrimitiveKind::Wall,
        {0.0F, underside + 0.1F, 0.0F}, {4.0F, 0.1F, 4.0F}, {}, true});
    const auto physics = dev::buildGreyboxPhysicsWorld(world);
    movement::MovementSystem motor;
    movement::PlayerMovementState state;
    player::PlayerInputCommand command;
    command.move = move;
    constexpr float dt = 1.0F / 60.0F;
    for (int tick = 0; tick < 30; ++tick) {
        command.jumpPressed = tick == 0;
        const auto start = state.position;
        state = motor.simulate(state, command, dt);
        auto query = queryAt(state.position);
        query.previousPosition = start;
        query.useSweep = true;
        query.enableGroundSnap = false;
        query.enableStepUp = false;
        const auto collision = dev::resolveGreyboxPlayerCollision(world, physics, query);
        state.position = collision.position;
        const auto incoming = state.velocity;
        state.velocity = dev::clipGreyboxVelocity(incoming, collision, false);
        expect(state.position.y + query.height <= underside + 0.001F, "capsule head stays below the roof");
        if (!collision.ceilingHit) {
            continue;
        }
        expect(std::any_of(collision.contacts.begin(), collision.contacts.end(), [](const auto& contact) {
            return contact.primitiveId == "low_roof" && contact.role == dev::GreyboxContactRole::Ceiling &&
                contact.normal.y < -0.99F && contact.blocking && !contact.walkable;
        }), "roof is reported as a blocking downward ceiling contact");
        expect(incoming.y > 0.0F && state.velocity.y == 0.0F, "ceiling immediately cancels rising jump speed");
        expect(!collision.grounded && state.mode == movement::MovementMode::Airborne, "a head bump is airborne");
        expect(state.velocity.x == incoming.x && state.velocity.z == incoming.z,
            "roof preserves both horizontal velocity components");
        if (move.x != 0.0F) {
            expect(state.position.x > start.x && state.position.z > start.z,
                "diagonal jump continues along the underside during the impact tick");
        }
        const auto falling = motor.simulate(state, command, dt);
        expect(falling.velocity.y < 0.0F && falling.position.y < state.position.y,
            "gravity takes the player away from the roof on the next tick");
        return;
    }
    expect(false, "upward sweep reaches the roof during a real jump");
}

void testSecondaryRoofContactAfterWall() {
    using namespace nemisis::dev;
    GreyboxWorld world;
    world.primitives = {
        {"side_wall", GreyboxPrimitiveKind::Wall, {1.0F, 1.0F, 0.0F}, {0.1F, 1.0F, 3.0F}, {}, true},
        {"roof", GreyboxPrimitiveKind::Wall, {0.0F, 2.4F, 0.0F}, {3.0F, 0.1F, 3.0F}, {}, true},
    };
    auto query = queryAt({1.2F, 0.75F, 1.0F});
    query.previousPosition = {};
    query.useSweep = true;
    query.enableGroundSnap = false;
    query.enableStepUp = false;
    const auto collision = resolveGreyboxPlayerCollision(world, query);
    expect(collision.sweepPrimitiveId == "side_wall" && collision.ceilingHit,
        "wall-first diagonal sweep retains the secondary roof impact");
    const auto velocity = clipGreyboxVelocity({12.0F, 7.5F, 10.0F}, collision, false);
    expect(velocity.x == 0.0F && velocity.y == 0.0F && velocity.z == 10.0F,
        "wall and roof stop their incoming axes while preserving travel along the crease");
}

void testGroundSnapDistanceAndSlopeLimit() {
    novacore::physics::PhysicsWorld floorWorld;
    novacore::physics::CharacterQuery floorQuery{};
    floorQuery.position = {0.0F, 0.2F, 0.0F};
    floorQuery.snapDownDistance = 0.3F;
    const auto floor = floorWorld.resolveCharacter(floorQuery);
    expect(floor.grounded, "ground snap acquires floor within configured distance");
    expect(std::abs(floor.groundSnapDistance - 0.2F) <= 0.001F,
           "ground snap reports deterministic correction distance");

    novacore::physics::PhysicsWorld steepWorld;
    steepWorld.addStaticCollider(novacore::physics::StaticCollider{
        "steep_ramp",
        novacore::physics::SurfaceKind::Ramp,
        {0.0F, 1.0F, 0.0F},
        {1.0F, 1.0F, 0.5F},
        true,
        novacore::physics::RampDirection::PositiveZ,
    });
    novacore::physics::CharacterQuery steepQuery{};
    steepQuery.position = {0.0F, 0.95F, 0.0F};
    steepQuery.walkableSlopeCosine = 0.68F;
    steepQuery.snapDownDistance = 0.2F;
    const auto steep = steepWorld.resolveCharacter(steepQuery);
    expect(!steep.grounded, "slope above walkable limit is not accepted as ground");
    expect(steep.groundColliderId.empty(), "rejected steep slope does not leak ground identity");
}

} // namespace

int main() {
    testBoundsClamp();
    testPrototypeInsertionPoints();
    testNysaVaultApproach();
    testCrouchClearanceThroughLowPassage();
    testCoverPushout();
    testOpenLaneStaysFree();
    testRampSurfaceGroundsPlayer();
    testAssetCollisionProxiesBlockAndGroundPlayer();
    testLowStepIsWalkable();
    testRisingJumpDoesNotSnapBackToGround();
    testAirborneStepUpCanBeDisabled();
    testLeavingRaisedSupportBecomesAirborne();
    testSweepStopsFastLedgeTunneling();
    testSweepAllowsValidLowStep();
    testMidLedgeStillBlocksWithoutMantle();
    testMidLedgeReportsMantleCandidate();
    testWallRunPanelReportsSurfaceContact();
    testSweepReportsWallRunPanelContact();
    testDepenetrationIsIndependentOfColliderInsertionOrder();
    testCapsuleSweepUsesRoundedCorner();
    testVerticalCapsuleSweepCatchesFastLanding();
    testJumpUnderLowRoof({});
    testJumpUnderLowRoof({0.7F, 0.7F});
    testSecondaryRoofContactAfterWall();
    testGroundSnapDistanceAndSlopeLimit();

    if (failures > 0) {
        std::cerr << failures << " greybox collision test(s) failed\n";
        return EXIT_FAILURE;
    }

    std::cout << "Nemisis greybox collision tests passed\n";
    return EXIT_SUCCESS;
}
