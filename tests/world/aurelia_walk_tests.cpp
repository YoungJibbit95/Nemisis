#include "nemisis/world/AuthoredWorld.hpp"
#include "nemisis/dev/GreyboxCollision.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using namespace nemisis::dev;
using novacore::math::Vec3;
using novacore::physics::PhysicsWorld;

void check(bool ok, const std::string& message) {
    if (!ok) throw std::runtime_error(message);
}

void objectLimit() {
    using namespace novacore::world;
    using namespace nemisis::world;
    WorldDocument doc{kWorldSchemaVersion, "capacity", {
        {"floor", "Floor", {0,-0.1F,0}, WorldBox{{4,0.1F,4},true}},
        {"spawn", "Spawn", {0,0,0}, WorldMarker{"spawn"}}
    }};
    const nemisis::assets::GameAssetCatalog empty;
    GreyboxWorld loaded;
    for (std::size_t i = doc.objects.size(); i <= kAuthoredPlaytestObjectLimit; ++i) {
        doc.objects.push_back({"prop-" + std::to_string(i), "Trim", {8,1,1}, WorldBox{{1,1,1},false}});
    }
    const auto extra = doc.objects.back();
    doc.objects.pop_back();
    check(!buildAuthoredWorld(doc,empty,loaded), "map at capacity rejected");
    doc.objects.push_back(extra);
    const auto error = buildAuthoredWorld(doc,empty,loaded);
    check(error && error->find("object limit") != std::string::npos &&
        loaded.primitives.size() == kAuthoredPlaytestObjectLimit - 1, "over-limit map changed the running world");
}

const GreyboxPrimitive& box(const GreyboxWorld& world, const std::string& key) {
    const auto* part = findPrimitive(world,key);
    check(part && part->blocksMovement, "missing " + key);
    return *part;
}

std::string location(Vec3 p) {
    return std::to_string(p.x) + ", " + std::to_string(p.y) + ", " + std::to_string(p.z);
}

// Advance the standing capsule horizontally. Height must come entirely from
// the game sweep, including the turn between flights and the descent.
void walk(const GreyboxWorld& world, const PhysicsWorld& physics, const std::string& id,
          Vec3& feet, Vec3 target) {
    auto delta = target - feet;
    delta.y = 0;
    const int steps = std::max(1, static_cast<int>(std::ceil(novacore::math::length(delta) / 0.125F)));
    const auto step = delta * (1.0F / static_cast<float>(steps));
    for (int i = 0; i < steps; ++i) {
        GreyboxCollisionQuery query{};
        query.previousPosition = feet;
        query.position = feet + step;
        query.useSweep = true;
        const auto result = resolveGreyboxPlayerCollision(world, physics, query);
        if (!result.grounded || result.ceilingHit ||
            std::abs(result.position.y - feet.y) > query.maxStepHeight + 0.005F) {
            throw std::runtime_error(id + " lost clearance/support at " + location(feet) +
                " toward " + location(target) + " on " + result.lastPrimitiveId);
        }
        feet = result.position;
    }
    if (novacore::math::length(feet - target) > 0.06F)
        throw std::runtime_error(id + " stopped at " + location(feet) + " expected " + location(target));
}

// Probe both directions at walking height, including the turns off the bridge.
void checkParkPaths(const GreyboxWorld& world, const PhysicsWorld& physics) {
    auto checkPath = [&](const std::string& name, const std::vector<Vec3>& path) {
        auto feet = path.front();
        for (const auto& target : path) walk(world, physics, name, feet, target);
        for (auto it = path.rbegin(); it != path.rend(); ++it) walk(world, physics, name, feet, *it);
    };
    checkPath("Fontana west", {
        {-143, 0, 43}, {-109, 0, 43}, {-103, 0, 43}});
    checkPath("Pavilion west", {
        {-143, 0, 12}, {-104, 0, 12}});
    checkPath("Pavilion east", {
        {-104, 0, 12}, {-96, .36F, 12}, {-88, 0, 12}, {-60, 0, 12}});
    checkPath("Pavilion crossing", {
        {-95, 0, 0}, {-94.25F, .36F, 3}, {-94.25F, .36F, 13.25F},
        {-95, .36F, 16}, {-96, 0, 18}});
    checkPath("Lungolago", {
        {-80, 0, -66}, {-80, 0, -51}, {-80, 0, -7}});
    checkPath("Pergola", {
        {-97, .24F, -28}, {-97, 0, -35.6F}, {-97, 0, -43},
        {-93, 0, -43}, {-93, 0, -51},
        {-80, 0, -51}});
    checkPath("East promenade", {
        {-57, 0, -67}, {-57, 0, -25}, {-57.6F, 0, -20}, {-57.6F, 0, 6},
        {-58.25F, 0, 10}, {-58.25F, 0, 22}, {-57, 0, 25}, {-57, 0, 65}});
    checkPath("West promenade", {
        {-143, 0, -67}, {-143, 0, -50}, {-141.35F, 0, -47}, {-141.35F, 0, -43.75F},
        {-143, 0, -40}, {-143, 0, 22}, {-144.65F, 0, 25}, {-144.65F, 0, 28.5F},
        {-143, 0, 32}, {-143, 0, 65}});
    checkPath("North promenade", {
        {-143, 0, -67}, {-57, 0, -67}});
    checkPath("South promenade", {
        {-143, 0, 65}, {-57, 0, 65}});
}

void checkArcadeWall(const GreyboxWorld& world, const PhysicsWorld& physics) {
    const auto& facade = box(world, "obj-0451"); // North arcade, east of the entrance.
    const float z = facade.center.z + facade.halfExtents.z + kPlayerCapsuleRadius + .05F;
    for (int step = -12; step <= 12; ++step) {
        GreyboxCollisionQuery query{};
        query.position = {facade.center.x + .20F * static_cast<float>(step), .85F, z};
        query.previousPosition = query.position - Vec3{.12F, 0, 0};
        query.wallProbeDistance = .12F;
        query.useSweep = true;
        const auto side = resolveGreyboxPlayerCollision(world, physics, query);
        check(side.wallPrimitiveId == facade.id && side.nearWallRunSurface &&
              side.wallNormal.z > .98F && side.wallKind == GreyboxPrimitiveKind::Cover,
              "north arcade lost facade contact at " + location(query.position));
    }
}

void staircase(const GreyboxWorld& world, const PhysicsWorld& physics,
               const std::string& id, int levels) {
    std::vector<Vec3> route;
    for (int level = 0; level < levels; ++level) {
        const auto key = id + "-stair-" + std::to_string(level) + "-";
        const auto& first = box(world, key + "a-0");
        const auto& last = box(world, key + "b-6");
        const auto& landing = box(world, key + "landing");
        auto axis = first.center - box(world, key + "a-1").center;
        axis.y = 0;
        axis = axis * (1.0F / novacore::math::length(axis));
        auto lower = first.center + axis * 1.05F;
        lower.y = level == 0 ? 0 : route.back().y;
        auto upper = last.center + axis * 1.05F;
        upper.y = last.center.y + last.halfExtents.y;
        auto turn = landing.center;
        turn.y += landing.halfExtents.y;
        const Vec3 lateral = {(last.center.x-first.center.x)*0.5F,0,(last.center.z-first.center.z)*0.5F};
        route.insert(route.end(), {lower,turn-lateral,turn+lateral,upper});
    }
    auto feet = route.front();
    for (const auto& target : route) walk(world,physics,id,feet,target);
    for (auto it = route.rbegin(); it != route.rend(); ++it) walk(world,physics,id,feet,*it);
    std::cout << id << " up and down " << levels << " storeys\n";
}
} // namespace

int checkAurelia(const char* root) {
    try {
        objectLimit();
        const std::filesystem::path project(root);
        nemisis::assets::GameAssetCatalog catalog;
        check(catalog.loadFromJson(project/"configs/assets/nemisis_assets.json").ok(), "catalog");
        GreyboxWorld world;
        if (auto error = nemisis::world::loadAuthoredWorld(
                project/"configs/maps/aurelia-study.world.json",catalog,world,project))
            throw std::runtime_error(*error);
        const auto physics = buildGreyboxPhysicsWorld(world);
        checkArcadeWall(world, physics);
        checkParkPaths(world, physics);
        int houses = 0;
        int storeys = 0;
        for (const auto& object : world.authoredMeshes.instances) {
            const auto& mesh = std::get<novacore::world::WorldMeshInstance>(object.data);
            if (!mesh.assetId.starts_with("env_aur_casa_")) continue;
            const int levels = mesh.assetId == "env_aur_casa_fioraio" ? 3 : 2;
            staircase(world,physics,object.id,levels);
            ++houses;
            storeys += levels;
        }
        check(houses == 10 && storeys == 25, "missing public staircases");
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Aurelia walk: " << e.what() << '\n';
        return 1;
    }
}
