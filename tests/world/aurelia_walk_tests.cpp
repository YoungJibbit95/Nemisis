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

// An open path can still pass if cover was dropped by the runtime importer.
// Cross from the lane towards the opposite side and require the authored hit.
void checkMarketCover(const GreyboxWorld& world, const PhysicsWorld& physics) {
    auto probe = [&](const std::string& id, Vec3 from, Vec3 to) {
        GreyboxCollisionQuery query{};
        query.previousPosition = from;
        query.position = to;
        query.useSweep = true;
        const auto result = resolveGreyboxPlayerCollision(world, physics, query);
        check(result.sweepHit && result.sweepPrimitiveId == id &&
              result.grounded && result.sweepFraction < 1.0F,
              "expected " + id + " from " + location(from) + ", hit " + result.sweepPrimitiveId);
    };
    probe("a13-nord1-base", {10.6F, 0, -9.7F}, {10.6F, 0, -13});
    probe("a13-sud3-base", {23.4F, 0, -6.2F}, {23.4F, 0, -3});
    probe("a13-crollo-core", {20.65F, 0, -9.7F}, {20.65F, 0, -6.12F});
    probe("a13-crollo-core", {20.65F, 0, -6.12F}, {20.65F, 0, -9.7F});
    probe("aur-via-sole-core", {49, 0, -14}, {45.5F, 0, -14});
    probe("obj-0530", {-57, 0, -37}, {-54.5F, 0, -37});
    probe("cf-muro-sud", {-57, 0, -33}, {-54.5F, 0, -33});
}

// Two market lanes, both cross passages, the arcade and the shop flanks.
// Heights are surveyed floor levels. The KCC must actually step up and down.
void checkMarketPaths(const GreyboxWorld& world, const PhysicsWorld& physics) {
    auto checkPath = [&](const std::string& name, const std::vector<Vec3>& path) {
        auto feet = path.front();
        auto advance = [&](Vec3 target) {
            walk(world, physics, name, feet, target);
            // The Pensione floor is only 5 cm high, below the general walk tolerance.
            if (std::abs(feet.y - target.y) > 0.01F)
                throw std::runtime_error(name + " wrong floor height at " + location(target));
        };
        for (const auto& target : path) advance(target);
        for (auto it = path.rbegin(); it != path.rend(); ++it) advance(*it);
    };

    checkPath("Loggia north to Galleria", {
        {8.9F, 0, -9.6F}, {10.6F, 0, -9.7F}, {13.8F, 0, -9.8F},
        {17, 0, -9.76F}, {20.4F, 0, -9.7F}, {23.4F, 0, -9.75F},
        {26.5F, 0, -9.85F}, {30, 0, -10}, {35.5F, 0, -9},
        {48, 0, -9}, {48, 0, 0}, {56, 0, 0}});
    checkPath("Loggia south to Vetrai", {
        {8.9F, 0, -6.27F}, {10.6F, 0, -6.24F}, {13.9F, 0, -6.16F},
        {17, 0, -6.22F}, {20.5F, 0, -6.12F}, {23.4F, 0, -6.2F},
        {25, 0, -6.16F}, {25, 0, -4}, {35.5F, 0, -4},
        {35.5F, 0, -9}});
    checkPath("Loggia crossing", {
        {18, 0, -16.8F}, {18, 0, -13.7F}, {15.26F, 0, -13.1F},
        {15.26F, 0, -10}, {15.26F, 0, -5.35F}, {15.26F, 0, -2},
        {18, 0, 0}, {19, 0, 0}});
    checkPath("Loggia east bypass", {
        {18, 0, -16.8F}, {18.8F, 0, -13.5F}, {19.7F, 0, -11.4F},
        {19.8F, 0, -9.9F}, {24.95F, 0, -9.9F}, {25.2F, 0, -6.1F},
        {25.2F, 0, -4}, {25.2F, 0, 0}, {22, 0, 0},
        {19, 0, 0}});
    checkPath("Loggia mosaic", {
        {8.9F, 0, -8}, {10.6F, 0, -8}, {11.62F, 0, -8},
        {11.62F, 0, -9.75F}, {14.6F, 0, -9.76F}});
    checkPath("Loggia return", {
        {10.6F, 0, -8}, {11.62F, 0, -8}, {11.62F, 0, -6.2F},
        {13.8F, 0, -6.16F}, {13.8F, 0, -3}, {15.4F, 0, -1.7F},
        {18, 0, 0}});
    checkPath("Galleria doors", {
        {48, 0, -20}, {52, 0, -20}, {57, 0, -20},
        {57, 0, -14}, {57, 0, -9}, {57, 0, 0},
        {55, 0, 0}, {52, 0, 0}, {48, 0, 0}});
    checkPath("Citrus cart", {
        {48, 0, -20}, {46.2F, 0, -21}, {48.9F, 0, -19},
        {49, 0, -10}, {48, 0, -9}});

    checkPath("Caffe Porta nord", {
        {-48, 0, -44}, {-48, 0.067F, -39}, {-50.5F, 0.067F, -37.9F},
        {-54.52F, 0.067F, -37.9F}, {-54.52F, 0.067F, -35}, {-58.4F, 0, -35}});
    checkPath("Caffe Porta sud", {
        {-48, 0, -23}, {-48, 0.067F, -30.8F}, {-50.5F, 0.067F, -32.1F},
        {-54.52F, 0.067F, -32.1F}, {-54.52F, 0.067F, -35}, {-58.4F, 0, -35}});
    checkPath("Caffe Banco ovest", {
        {-48, 0, -44}, {-48, 0.067F, -38.5F}, {-50.75F, 0.067F, -37},
        {-50.75F, 0.067F, -32.8F}, {-48, 0.067F, -31}, {-48, 0, -23}});
    checkPath("Caffe Banco est", {
        {-48, 0, -44}, {-48, 0.067F, -38.5F}, {-44.95F, 0.067F, -37.35F},
        {-44.95F, 0.067F, -32.5F}, {-48, 0.067F, -31}, {-48, 0, -23}});

    checkPath("Edicola ovest", {
        {-25, 0, -52.6F}, {-25, 0, -49.25F}, {-28.13F, 0, -46.9F},
        {-28.13F, 0, -39.55F}, {-25, 0, -36.83F}, {-25, 0, -33.4F}});
    checkPath("Edicola est", {
        {-25, 0, -52.6F}, {-25, 0, -49.25F}, {-21.87F, 0, -46.9F},
        {-21.87F, 0, -39.55F}, {-25, 0, -36.83F}, {-25, 0, -33.4F}});
    checkPath("Ottica ovest", {
        {18, 0, -52.6F}, {18, 0, -49.25F}, {14.87F, 0, -46.9F},
        {14.87F, 0, -39.55F}, {18, 0, -36.83F}, {18, 0, -33.4F}});
    checkPath("Ottica est", {
        {18, 0, -52.6F}, {18, 0, -49.25F}, {21.13F, 0, -46.9F},
        {21.13F, 0, -39.55F}, {18, 0, -36.83F}, {18, 0, -33.4F}});
    checkPath("Trattoria ovest", {
        {-25, 0, 33.4F}, {-25, 0, 36.75F}, {-28.13F, 0, 39.1F},
        {-28.13F, 0, 46.45F}, {-25, 0, 49.17F}, {-25, 0, 52.6F}});
    checkPath("Trattoria est", {
        {-25, 0, 33.4F}, {-25, 0, 36.75F}, {-21.87F, 0, 39.1F},
        {-21.87F, 0, 46.45F}, {-25, 0, 49.17F}, {-25, 0, 52.6F}});
    checkPath("Ciclofficina ovest", {
        {22, 0, 33.4F}, {22, 0, 36.75F}, {18.87F, 0, 39.1F},
        {18.87F, 0, 46.45F}, {20.96F, 0, 47.85F}, {20.96F, 0, 50},
        {20.96F, 0, 52.6F}});
    checkPath("Ciclofficina est", {
        {22, 0, 33.4F}, {22, 0, 36.75F}, {25.13F, 0, 39.1F},
        {25.13F, 0, 46.45F}, {20.96F, 0, 47.85F}, {20.96F, 0, 50},
        {20.96F, 0, 52.6F}});
    checkPath("Pensione ovest", {
        {-45, 0, 63.4F}, {-45, 0.05F, 66.75F}, {-48.13F, 0.05F, 69.1F},
        {-48.13F, 0.05F, 76.45F}, {-45, 0.05F, 79.17F}, {-45, 0, 82.6F}});
    checkPath("Pensione est", {
        {-45, 0, 63.4F}, {-45, 0.05F, 66.75F}, {-41.87F, 0.05F, 69.1F},
        {-41.87F, 0.05F, 76.45F}, {-45, 0.05F, 79.17F}, {-45, 0, 82.6F}});
    checkPath("Portineria ovest", {
        {45, 0, -85.6F}, {45, 0, -82.25F}, {41.87F, 0, -79.9F},
        {41.87F, 0, -72.55F}, {45, 0, -69.83F}, {45, 0, -66.4F}});
    checkPath("Portineria est", {
        {45, 0, -85.6F}, {45, 0, -82.25F}, {48.13F, 0, -79.9F},
        {48.13F, 0, -72.55F}, {45, 0, -69.83F}, {45, 0, -66.4F}});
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
        checkMarketCover(world, physics);
        checkMarketPaths(world, physics);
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
