#include "nemisis/dev/DevTargetRange.hpp"
#include "nemisis/dev/GreyboxCollision.hpp"
#include "nemisis/net/MatchRules.hpp"
#include "nemisis/world/AuthoredWorld.hpp"
#include "novacore/assets/GltfDocument.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <initializer_list>
#include <iostream>
#include <iterator>
#include <map>
#include <numbers>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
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

const GreyboxPrimitive* box(const GreyboxWorld& world, const std::string& key) {
    const auto* part = findPrimitive(world,key);
    check(part && part->blocksMovement, "missing " + key);
    return part;
}

std::string location(Vec3 p) {
    return std::to_string(p.x) + ", " + std::to_string(p.y) + ", " + std::to_string(p.z);
}

// Collect the actual flat portions of each sweep at their resolved heights.
// Coalesce successive ticks so a long street pays for each mesh only once.
struct Lane {
    std::string name;
    Vec3 center;
    Vec3 tangent;
    Vec3 half;
    Vec3 bounds;
    std::string_view expectedMesh{};

    Vec3 local(Vec3 p) const {
        p = p - center;
        const float along = p.x*tangent.x + p.z*tangent.z;
        // Flatten a sloped sightline. Walking lanes are always level.
        return {along, p.y - along*tangent.y, p.z*tangent.x - p.x*tangent.z};
    }
};

struct WalkSurvey {
    const PhysicsWorld& physics;
    std::vector<Lane> lanes;

    void record(const std::string& id, Vec3 a, Vec3 b, float trim) {
        const auto delta = b-a;
        const float length = std::hypot(delta.x, delta.z);
        if (length < .001F) return;
        const auto axis = delta * (1.F / length);
        constexpr float radius = kPlayerCapsuleRadius;
        const Vec3 half{.5F*length+radius, .5F*(kPlayerStandingHeight-trim), radius};
        const Vec3 center = (a+b)*.5F + Vec3{0, trim+half.y, 0};
        const Vec3 bounds{std::abs(axis.x)*half.x + std::abs(axis.z)*radius, half.y,
                          std::abs(axis.z)*half.x + std::abs(axis.x)*radius};
        lanes.push_back({id, center, axis, half, bounds});
    }
};

// Separating axes of the triangle and the oriented swept lane. A triangle
// can pass through the lane with all three of its vertices outside.
bool intersectsLane(Vec3 a, Vec3 b, Vec3 c, Vec3 half) {
    auto outside = [](float x, float y, float z, float extent) {
        return (x > extent && y > extent && z > extent) ||
               (x < -extent && y < -extent && z < -extent);
    };
    if (outside(a.y,b.y,c.y,half.y) || outside(a.z,b.z,c.z,half.z) ||
        outside(a.x,b.x,c.x,half.x)) return false;
    auto separates = [&](Vec3 axis) {
        const float r = half.x*std::abs(axis.x) + half.y*std::abs(axis.y) + half.z*std::abs(axis.z);
        auto dot = [&](Vec3 p) { return axis.x*p.x + axis.y*p.y + axis.z*p.z; };
        return outside(dot(a), dot(b), dot(c), r);
    };
    const auto u = b-a, v = c-a;
    if (separates({u.y*v.z-u.z*v.y,u.z*v.x-u.x*v.z,u.x*v.y-u.y*v.x})) return false;
    for (const auto edge : {u,v,c-b}) {
        if (separates({0,-edge.z,edge.y}) || separates({edge.z,0,-edge.x}) ||
            separates({-edge.y,edge.x,0})) return false;
    }
    return true;
}

struct Bounds {
    Vec3 low, high;

    void include(Vec3 p) {
        low = {std::min(p.x,low.x),std::min(p.y,low.y),std::min(p.z,low.z)};
        high = {std::max(p.x,high.x),std::max(p.y,high.y),std::max(p.z,high.z)};
    }

    bool overlaps(const Lane& lane) const {
        const auto lo = lane.center-lane.bounds, hi = lane.center+lane.bounds;
        return hi.x >= low.x && lo.x <= high.x && hi.z >= low.z && lo.z <= high.z &&
               hi.y >= low.y && lo.y <= high.y;
    }
};

// Group nearby faces in the cooked index order. An entire storey can then
// be rejected without transforming every vertex for every individual step.
struct MeshBounds {
    static constexpr std::size_t batch = 64 * 3;
    Bounds whole{};
    std::vector<Bounds> groups;

    explicit MeshBounds(const novacore::assets::GltfPrimitiveData& prim) {
        check(!prim.indices.empty() && prim.indices.size()%3 == 0, "missing GLB triangles");
        for (std::size_t i = 0; i < prim.indices.size(); ++i) {
            const auto v = prim.positions.at(prim.indices[i]);
            if (i%batch == 0) groups.push_back({v,v});
            groups.back().include(v);
            whole.include(v);
        }
    }
};

struct Placement {
    Vec3 origin, scale;
    float c, s;

    explicit Placement(const novacore::world::WorldObject& object) : origin(object.position) {
        const auto& mesh = std::get<novacore::world::WorldMeshInstance>(object.data);
        check(mesh.rotationDegrees.x == 0 && mesh.rotationDegrees.z == 0, "tilted " + object.id);
        const float angle = mesh.rotationDegrees.y * (std::numbers::pi_v<float>/180.F);
        scale = mesh.scale;
        c = std::cos(angle);
        s = std::sin(angle);
    }

    Vec3 point(Vec3 p) const {
        const auto x = p.x*scale.x, z = p.z*scale.z;
        return origin + Vec3{c*x+s*z,p.y*scale.y,c*z-s*x};
    }

    Bounds apply(Bounds box) const {
        const auto center = point((box.low+box.high)*.5F);
        const auto h = (box.high-box.low)*.5F;
        const Vec3 r{std::abs(c*h.x*scale.x)+std::abs(s*h.z*scale.z),
                     std::abs(h.y*scale.y),
                     std::abs(s*h.x*scale.x)+std::abs(c*h.z*scale.z)};
        return {center-r,center+r};
    }
};

void checkVisualClearance(const GreyboxWorld& world, const WalkSurvey& survey) {
    // A wide, thin face across the stairwell has no vertex inside the lane.
    // Conversely, a slanted face beside it can overlap the bounding box only.
    constexpr Vec3 unit{1,1,1};
    check(intersectsLane({-4,0,-4},{4,0,-4},{0,0,4},unit), "missed spanning face");
    check(!intersectsLane({.4F,0,2},{2,0,.4F},{2,0,2},unit), "false corner collision");
    // Surface boxes have independent KCC and layout checks. Test imported GLBs,
    // including nonblocking scenery, with the same scale and yaw as the game.
    std::set<std::string_view> boxes;
    for (const auto& p : world.primitives) boxes.insert(p.id);
    std::map<const novacore::assets::GltfPrimitiveData*, MeshBounds> cache;
    std::vector<const Lane*> nearby;
    std::set<const Lane*> confirmed;
    std::size_t tested = 0;
    for (const auto& object : world.authoredMeshes.instances) {
        if (boxes.contains(object.id)) continue;
        const Placement placement(object);
        const auto& mesh = std::get<novacore::world::WorldMeshInstance>(object.data);
        for (const auto& prim : world.authoredMeshes.assets.at(mesh.assetId)->primitives) {
            const auto& bounds = cache.try_emplace(&prim, prim).first->second;
            const auto whole = placement.apply(bounds.whole);
            nearby.clear();
            for (const auto& lane : survey.lanes)
                if (whole.overlaps(lane)) nearby.push_back(&lane);
            if (nearby.empty()) continue;
            for (std::size_t j = 0; j < bounds.groups.size(); ++j) {
                const auto group = placement.apply(bounds.groups[j]);
                const auto first = j*MeshBounds::batch;
                const auto end = std::min(first+MeshBounds::batch, prim.indices.size());
                for (const auto* lane : nearby) {
                    if (!group.overlaps(*lane)) continue;
                    auto vertex = [&](std::size_t i) {
                        return lane->local(placement.point(prim.positions[prim.indices[i]]));
                    };
                    for (auto i = first; i < end; i += 3) {
                        ++tested;
                        if (!intersectsLane(vertex(i),vertex(i+1),vertex(i+2),lane->half)) continue;
                        if (lane->expectedMesh == object.id) {
                            confirmed.insert(lane);
                            continue;
                        }
                        throw std::runtime_error(object.id + " obstructs " + lane->name +
                            " near " + location(lane->center) + ", triangle " + std::to_string(i/3));
                    }
                }
            }
        }
    }
    check(tested > 0, "no visual geometry checked");
    for (const auto& lane : survey.lanes)
        if (!lane.expectedMesh.empty())
            check(confirmed.contains(&lane), lane.name + " missing visible " + std::string(lane.expectedMesh));
    std::cout << survey.lanes.size() << " level segments, " << tested << " GLB triangle tests\n";
}

// The controller scans every static collider for every substep. Keep its exact
// ordering and all heights, but reject distant scenery once per straight leg.
// The 2 m margin covers drift, a step, capsule radius and the wall probe.
PhysicsWorld corridor(const PhysicsWorld& source, Vec3 a, Vec3 b) {
    PhysicsWorld local;
    local.setBounds(source.boundsHalfExtents());
    local.setImplicitBoundaryCollision(source.implicitBoundaryCollision());
    constexpr float margin = 2.F;
    const float left = std::min(a.x,b.x)-margin, right = std::max(a.x,b.x)+margin;
    const float nearZ = std::min(a.z,b.z)-margin, farZ = std::max(a.z,b.z)+margin;
    for (const auto& box : source.staticColliders()) {
        const auto h = box.halfExtents;
        // The horizontal half-diagonal encloses any upright rotation.
        const float radius = box.yawDegrees == 0.F ? 0.F : std::hypot(h.x,h.z);
        const float x = std::max(radius,h.x), z = std::max(radius,h.z);
        if (box.center.x+x < left || box.center.x-x > right ||
            box.center.z+z < nearZ || box.center.z-z > farZ) continue;
        local.addStaticCollider(box);
    }
    return local;
}

// Advance the standing capsule horizontally. Height must come entirely from
// the game sweep, including the turn between flights and the descent.
void walk(const GreyboxWorld& world, WalkSurvey& survey, const std::string& id,
          Vec3& feet, Vec3 target, float trim = .12F) {
    const auto start = feet;
    auto level = feet;
    auto delta = target - feet;
    delta.y = 0;
    const int steps = std::max(1, static_cast<int>(std::ceil(novacore::math::length(delta) / 0.125F)));
    const auto step = delta * (1.0F / static_cast<float>(steps));
    const auto physics = corridor(survey.physics, feet, target);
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
        // A sweep can slide around a narrow post and end near the target.
        // Require the whole lane to remain open, including its inside corners.
        auto drift = result.position - (start + step * static_cast<float>(i + 1));
        drift.y = 0;
        if (novacore::math::length(drift) > .06F)
            throw std::runtime_error(id + " diverted at " + location(feet) +
                " toward " + location(target) + " by " + result.sweepPrimitiveId);
        if (std::abs(result.position.y - feet.y) > 0.001F) {
            survey.record(id, level, feet, trim);
            level = result.position;
        }
        feet = result.position;
    }
    survey.record(id, level, feet, trim);
    if (novacore::math::length(feet - target) > 0.06F)
        throw std::runtime_error(id + " stopped at " + location(feet) + " expected " + location(target));
}

void roundTrip(const GreyboxWorld& world, WalkSurvey& survey,
               const std::string& name, std::initializer_list<Vec3> path) {
    auto feet = *path.begin();
    for (const auto& target : path) walk(world, survey, name, feet, target);
    for (auto it = std::rbegin(path); it != std::rend(path); ++it)
        walk(world, survey, name, feet, *it);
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
void checkMarketPaths(const GreyboxWorld& world, WalkSurvey& survey) {
    auto checkPath = [&](const std::string& name, const std::vector<Vec3>& path) {
        auto feet = path.front();
        auto advance = [&](Vec3 target) {
            walk(world, survey, name, feet, target);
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

// Follow the twelve street links from verify_vicoli, including the turns
// into the park and both flanks of the central market.
void checkStreetPaths(const GreyboxWorld& world, WalkSurvey& survey) {
    roundTrip(world, survey, "Fioraio terrace", {{-55.5F,0,-23.05F}, {-51,0,-23.05F}});
    roundTrip(world, survey, "Pietra frontage", {{-50.5F,0,42.25F}, {-45.5F,0,42.25F}});
    roundTrip(world, survey, "Colomba frontage", {{-50.25F,0,29}, {-50.25F,0,41.5F}});
    roundTrip(world, survey, "Lino frontage", {{-54.05F,0,-61.75F}, {-54.05F,0,-46}});
    roundTrip(world, survey, "Fioraio", {
        {-26,0,0}, {-30,0,0}, {-30,0,-6.5F}, {-45,0,-6.5F}, {-50,0,-7},
        {-50,0,-13}, {-56,0,-14.5F}, {-56,0,-23.5F}, {-62,0,-23.5F}});
    roundTrip(world, survey, "Osteria", {
        {-26,0,0}, {-28,0,4}, {-32,0,5}, {-34,0,7}, {-45,0,7},
        {-57,0,7}, {-58.75F,0,6}, {-62,0,6}});
    roundTrip(world, survey, "Vetrai", {
        {19,0,0}, {25,0,0}, {25,0,-4}, {35.5F,0,-4}, {35.5F,0,-9},
        {48,0,-9}, {48,0,0}, {56,0,0}});
    roundTrip(world, survey, "Spezie", {
        {19,0,0}, {19,0,5.6F}, {28,0,5.9F}, {32,0,7}, {35.5F,0,8.5F},
        {48,0,8.5F}, {48,0,0}, {56,0,0}});
    roundTrip(world, survey, "Seta", {
        {0,0,-82}, {5,0,-79}, {15,0,-74}, {15,0,-54}, {6,0,-54},
        {6,0,-49}, {1,0,-47}, {-4,0,-46.5F}, {-6,0,-45}, {-6,0,-32},
        {5,0,-30}, {5,0,-16}, {0,0,-13}});
    roundTrip(world, survey, "Lino", {
        {0,0,-82}, {-4.5F,0,-79}, {-4.5F,0,-58}, {-13.5F,0,-58}, {-24,0,-56},
        {-37,0,-60}, {-54.5F,0,-62}, {-54.5F,0,-46}, {-63,0,-43}});
    roundTrip(world, survey, "Campana", {
        {0,0,-82}, {-5,0,-78}, {-5,0,-75.5F}, {-30,0,-75.5F}, {-42,0,-76},
        {-42,0,-62}, {-38,0,-61}, {-37,0,-46}, {-54,0,-46}, {-63,0,-43}});
    roundTrip(world, survey, "Copista", {
        {0,0,-82}, {14,0,-82}, {15,0,-71}, {33,0,-67}, {33,0,-53},
        {44,0,-49}, {47,0,-39}, {47,0,-32}, {48,0,-20}, {56,0,-20}});
    roundTrip(world, survey, "Pietra", {
        {0,0,82}, {-4,0,86}, {-34.5F,0,85}, {-34.5F,0,63.5F}, {-40.3F,0,63.5F},
        {-40.3F,0,53}, {-38,0,43}, {-51,0,42}, {-60,0,40}});
    roundTrip(world, survey, "Colomba", {
        {0,0,82}, {-3,0,74}, {-6,0,68}, {-18,0,67}, {-18,0,63.5F},
        {-24,0,63.5F}, {-23.5F,0,52.5F}, {-37.1F,0,52.5F}, {-37.1F,0,29}, {-52,0,29},
        {-60,0,30}});
    roundTrip(world, survey, "Stampa", {
        {0,0,82}, {4,0,77}, {26,0,77}, {26,0,74}, {29.5F,0,64},
        {48,0,61.5F}, {61,0,62}, {61,0,49}, {67,0,47}, {69,0,42}});
    roundTrip(world, survey, "Legno", {
        {0,0,82}, {5,0,74}, {6,0,60}, {7.5F,0,55}, {32.4F,0,55},
        {32.4F,0,44}, {48,0,44}, {48,0,30}, {48,0,20}, {56,0,20}});
}

// Probe both directions at walking height, including the turns off the bridge.
void checkParkPaths(const GreyboxWorld& world, WalkSurvey& survey) {
    auto checkPath = [&](const std::string& name, std::initializer_list<Vec3> path) {
        roundTrip(world, survey, name, path);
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
        {-97, .24F, -28}, {-97, .16F, -35.6F}, {-97, 0, -43},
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

// Two players can pass here without weaving around furniture. Shift both
// coordinates of a corner so the side lanes continue through the bend.
void checkParkLanes(const GreyboxWorld& world, WalkSurvey& survey) {
    for (const float d : {-.9F, 0.F, .9F}) {
        const auto lane = [&](const std::string& label, std::initializer_list<Vec3> route) {
            roundTrip(world, survey, label + " offset " + std::to_string(d), route);
        };
        lane("Edicole", {{-143.18F+d,0,-67}, {-143.18F+d,0,65}});
        lane("Rosa and Limone", {{-57.65F+d,0,-67}, {-57.65F+d,0,65}});
        lane("North gravel", {{-143,0,-67+d}, {-57,0,-67+d}});
        lane("South gravel", {{-143,0,65+d}, {-57,0,65+d}});
        lane("Lakeside", {{-80+d,0,-67}, {-80+d,0,-6}});
        lane("Pergola to lake", {
            {-97,0,-43+d}, {-93+d,0,-43+d}, {-93+d,0,-51+d}, {-80,0,-51+d}});
        lane("Bridge to pavilion", {
            {-97+d,0,-43}, {-97+d,.08F,-36.3F}, {-97+d,.16F,-35.7F},
            {-97+d,.24F,-29}, {-97+d,.16F,-22.3F}, {-97+d,.08F,-21.7F},
            {-97+d,0,-11+d}, {-89+d,0,-11+d}, {-89+d,0,d}, {-95,0,d}});
        lane("Fountain garden", {
            {-96+d,0,17}, {-96+d,0,29+d}, {-109+d,0,29+d}, {-109+d,0,43+d}, {-143,0,43+d}});
        lane("Fountain terrace", {{-109,0,43+d}, {-101.5F,0,43+d}});
        // The columns and bench narrow the stone terrace by 12 cm per side.
        const float gap = 11.22F + d * (.78F / .9F);
        lane("Belvedere", {
            {-143,0,12+d}, {-109,0,12+d}, {-104,0,gap}, {-96,.36F,gap},
            {-88,0,gap}, {-83,0,12+d}, {-57.65F,0,12+d}});
        lane("Cafe door", {{-62,0,-35+d}, {-54.5F,.067F,-35+d}});
        lane("Osteria gate", {
            {-62,0,6+d}, {-58.75F,0,6+d}, {-57,0,7+d}, {-45,0,7+d}});
        lane("Fioraio gate", {{-62,0,-23.5F+d}, {-55,0,-23.5F+d}});
    }
}

void checkRiva(const GreyboxWorld& world, WalkSurvey& survey) {
    roundTrip(world, survey, "Serra by the citrus stall", {
        {-57.6F,0,-14}, {-54.3F,0,-14}, {-50,0,-13}, {-50,0,-7}});
    roundTrip(world, survey, "Rosa below the clock", {
        {-57.6F,0,-14}, {-57.6F,0,1.58F}, {-54.5F,0,1.58F}});
    // At the pergola a planter used to sit on both running shoulders.
    // The stone lookout branches west just before the bridge stairs.
    for (const float side : {-1.F, 0.F, 1.F}) {
        const float x = -80.F + side * 1.38F;
        const float z = -39.5F + side * .76F;
        roundTrip(world, survey, "Glicini", {{x,0,-49}, {x,0,-34}});
        roundTrip(world, survey, "Riva lookout", {
            {-97,0,-43}, {-97,0,z}, {-100,0,z}, {-100,0,-39.5F}});
    }
}

void checkApprodo(const GreyboxWorld& world, WalkSurvey& survey) {
    // The dry channel between the two shoulders opens onto two low risers.
    // Probe the treads as well as the final platform, including the return.
    float worst = 0;
    for (const float x : {-128.28F, -127.95F, -127.69F}) {
        Vec3 feet{x, 0, -44.53F};
        auto advance = [&](float z, float y, float trim) {
            walk(world, survey, "Approdo", feet, {x,y,z}, trim);
            worst = std::max(worst, std::abs(feet.y-y));
            check(worst < .008F, "Approdo support at " + location(feet));
        };
        advance(-43.82F, .031F, .12F);
        advance(-40.66F, .031F, .12F);
        advance(-39.96F, .186F, .22F);
        advance(-38.37F, .392F, .22F);
        advance(-37.82F, .392F, .12F);
        advance(-38.37F, .392F, .12F);
        advance(-39.96F, .186F, .22F);
        advance(-40.66F, .031F, .22F);
        advance(-43.82F, .031F, .12F);
        advance(-44.53F, 0, .12F);
    }
    std::cout << "Approdo three lanes both ways, max height error " << worst*1000.F << " mm\n";
    roundTrip(world, survey, "Approdo wind rose", {
        {-128.28F,.392F,-38.34F}, {-127.69F,.392F,-38.34F}});

    // Requiring the actual hit also detects a missing paired rock core.
    const auto probe = [&](const char* id, Vec3 from, Vec3 to) {
        GreyboxCollisionQuery query{};
        query.previousPosition = from;
        query.position = to;
        query.useSweep = true;
        const auto result = resolveGreyboxPlayerCollision(world, survey.physics, query);
        check(result.sweepHit && result.sweepPrimitiveId == id && result.sweepFraction < 1.F,
              std::string("Approdo expected ") + id + ", hit " + result.sweepPrimitiveId);
    };
    probe("approdo-tramontana-core", {-127.95F,.031F,-43.38F}, {-130,.031F,-43.38F});
    probe("approdo-levante-core", {-125.63F,0,-41.8F}, {-125.63F,0,-39.4F});
    probe("approdo-risacca-core", {-124.92F,0,-36}, {-124.92F,0,-37.9F});
}

void checkScorcio(const GreyboxWorld& world, WalkSurvey& survey) {
    // Keep a single continuous foot position from the promenade, over the
    // two landing risers, then back down and onto the bridge, in both directions.
    const std::vector<Vec3> route{
        {-143.18F,0,-45.3F}, {-138.15F,0,-45.3F}, {-137.5F,0,-44.98F},
        {-136.37F,0,-43.47F}, {-135.69F,0,-43.06F}, {-134.47F,0,-42.97F},
        {-133.45F,0,-43.26F}, {-131.63F,0,-45.08F}, {-130.73F,0,-45.51F},
        {-128.95F,0,-45.49F}, {-127.95F,0,-44.53F}, {-127.95F,.031F,-43.82F},
        {-127.95F,.031F,-40.66F}, {-127.95F,.186F,-39.96F}, {-127.95F,.392F,-38.37F},
        {-127.95F,.392F,-37.82F}, {-127.95F,.392F,-38.37F}, {-127.95F,.186F,-39.96F},
        {-127.95F,.031F,-40.66F}, {-127.95F,.031F,-41.7F}, {-126.1F,0,-41.78F},
        {-125.74F,0,-42.56F}, {-125.71F,0,-44.46F}, {-125.38F,0,-45.22F},
        {-124.47F,0,-45.8F}, {-121,0,-45.65F}, {-116,0,-45.65F},
        {-113.84F,0,-45.25F}, {-111.22F,0,-44.32F}, {-108.95F,0,-44.12F},
        {-105.8F,0,-45.65F}, {-102,0,-44.86F}, {-99.33F,0,-44.01F},
        {-97,0,-43.82F}, {-97,0,-43}, {-97,.08F,-36.3F}, {-97,.16F,-35.7F}, {-97,.24F,-29}};
    Vec3 feet = route.front();
    float worst = 0;
    const auto visit = [&](Vec3 target) {
        const bool riser = std::abs(target.y-feet.y) > .14F;
        walk(world, survey, "Scorcio", feet, target, riser ? .22F : .12F);
        worst = std::max(worst, std::abs(target.y-feet.y));
        check(worst < .008F, "Scorcio support at " + location(feet));
    };
    for (auto it = route.begin()+1; it != route.end(); ++it) visit(*it);
    for (auto it = route.rbegin()+1; it != route.rend(); ++it) visit(*it);
    std::cout << "Scorcio park-landing-bridge both ways, max height error "
              << worst*1000.F << " mm\n";
}


void checkPonteNord(const GreyboxWorld& world, WalkSurvey& survey) {
    // Both duel starts join Fiera at Mercato. The northern branch connects
    // Scorcio to the firing position and the opponent's lateral movement.
    roundTrip(world, survey, "Mercato A", {
        {0,0,-13}, {-3,0,-4}, {-10,0,4}, {-12,0,11}, {-20,0,11}});
    roundTrip(world, survey, "Mercato B", {
        {14,0,-6}, {9,0,-6.2F}, {-3,0,-4}, {-10,0,4}, {-12,0,11}, {-20,0,11}});
    constexpr Vec3 stop{-94.1F,0,-38.8F}, target{-93,0,-48};
    roundTrip(world, survey, "PonteNord", {
        {-97,.08F,-36.3F}, {-97,0,-38.8F}, stop, {-97,0,-38.8F},
        {-97,0,-43}, {-93,0,-43}, target, {-94,0,-48}, {-92,0,-48}});

    GreyboxCollisionQuery query{};
    query.previousPosition = stop;
    query.position = {-94.1F,0,-41};
    query.useSweep = true;
    const auto hit = resolveGreyboxPlayerCollision(world, survey.physics, query);
    check(hit.sweepHit && hit.sweepPrimitiveId == "ref-riparo-ponte.collider.1" &&
          hit.grounded && hit.sweepFraction < 1.F, "PonteNord expected trough, hit " + hit.sweepPrimitiveId);

    // Compare the box trace and actual imported GLBs along the same line.
    const auto sight = [&](float height, std::string_view expectedMesh) {
        const auto from = stop + Vec3{0,height,0};
        const auto to = target + Vec3{0,1.2F,0};
        const auto d = to-from;
        const float distance = novacore::math::length(d);
        const nemisis::weapons::ShotTraceResult shot{from, d*(1.F/distance), distance};
        const auto contact = traceDevRangeShot({}, shot, world.primitives);
        const float length = std::hypot(d.x,d.z);
        if (expectedMesh.empty())
            check(contact.distanceMeters >= distance-.001F, "PonteNord chest shot blocked");
        else
            check(std::abs(contact.distanceMeters - .856F*distance / -d.z) < .01F,
                  "PonteNord low shot missed stone face");
        constexpr float radius = .035F;
        const Vec3 bounds{.5F*std::abs(d.x)+radius, .5F*std::abs(d.y)+radius, .5F*std::abs(d.z)+radius};
        survey.lanes.push_back({"PonteNord sight", (from+to)*.5F, d*(1.F/length),
                                {.5F*length,radius,radius}, bounds, expectedMesh});
    };
    sight(1.66F, {});
    sight(.8F, "ref-riparo-ponte");
}

void checkCanneto(const GreyboxWorld& world, WalkSurvey& survey) {
    // Continue from the existing Scorcio route to the low gap between the willow and the azalea.
    roundTrip(world, survey, "Canneto", {
        {-113.84F,0,-45.25F}, {-112.58F,0,-44.84F},
        {-112.58F,0,-42.25F}, {-112.58F,0,-40.41F}, {-112.58F,0,-39.91F}});
}


void checkBelvedere(const GreyboxWorld& world, WalkSurvey& survey) {
    // Continue directly from the last Scorcio contact to the market loop.
    roundTrip(world, survey, "Belvedere bridge to Fiera", {
        {-97,.24F,-29}, {-97,.16F,-22.3F}, {-97,.08F,-21.7F}, {-97,0,-11},
        {-89,0,-11}, {-89,0,0}, {-95,0,0}, {-94.25F,0,.65F},
        {-94.25F,.36F,2.65F}, {-94.25F,.36F,11.22F},
        {-89.5F,.36F,11.22F}, {-87.7F,0,11.22F}, {-83,0,12},
        {-57.65F,0,12}, {-57.65F,0,7}, {-45,0,7}, {-34,0,7}, {-32,0,5},
        {-28,0,4}, {-26,0,0}});
    roundTrip(world, survey, "Belvedere covered flank", {
        {-87,0,12}, {-84.9F,0,12}, {-84.9F,0,16.05F}, {-81.1F,0,16.05F},
        {-81.1F,0,12}, {-76.6F,0,12}, {-72,0,12}});
    const auto probe = [&](const char* id, Vec3 from, Vec3 to) {
        GreyboxCollisionQuery query{};
        query.previousPosition = from;
        query.position = to;
        query.useSweep = true;
        const auto result = resolveGreyboxPlayerCollision(world, survey.physics, query);
        check(result.sweepHit && result.sweepPrimitiveId == id && result.sweepFraction < 1.F,
              std::string("Belvedere expected ") + id + ", hit " + result.sweepPrimitiveId);
    };
    probe("riparo-belvedere-core", {-83,0,16.1F}, {-83,0,13.2F});
    probe("loggiato-belvedere-pier-1-0", {-76.6F,0,12}, {-76.6F,0,10});
    std::cout << "Belvedere bridge to Fiera, covered flank, pier and trough checked both routes\n";
}


void checkFornace(const GreyboxWorld& world, WalkSurvey& survey) {
    // The market approach joins the Fioraio route at both ends. Two different
    // flights let players cross the upper level without turning back.
    float maximumError = 0;
    for (const float side : {-.36F, 0.F, .36F}) {
        const float west = -44.3F + side;
        const float east = -35.7F + side;
        const std::vector<Vec3> stops{
            {-30,0,-6.5F}, {-40,0,-6.5F}, {-40,0,-11.2F}, {west,0,-11.2F},
            {west,3.24F,-21.45F}, {east,3.24F,-21.45F}, {east,0,-11.2F},
            {-32.95F,0,-11.2F}, {-32.95F,0,-6.5F}, {-30,0,-6.5F}};
        Vec3 feet = stops.front();
        auto visit = [&](Vec3 target) {
            walk(world, survey, "Fornace stair circuit", feet, target);
            maximumError = std::max(maximumError, std::abs(feet.y-target.y));
            check(maximumError < .008F, "Fornace floor contact at " + location(feet));
        };
        for (auto it = stops.begin()+1; it != stops.end(); ++it) visit(*it);
        for (auto it = stops.rbegin()+1; it != stops.rend(); ++it) visit(*it);
    }
    roundTrip(world, survey, "Fornace ground floor", {
        {-40,0,-6.5F}, {-40,0,-11.2F}, {-41.95F,0,-11.2F},
        {-41.95F,0,-21.7F}, {-38.05F,0,-21.7F}, {-38.05F,0,-11.2F},
        {-32.95F,0,-11.2F}, {-32.95F,0,-6.5F}});
    const auto probe = [&](const char* id, Vec3 from, Vec3 to) {
        GreyboxCollisionQuery query{};
        query.previousPosition = from;
        query.position = to;
        query.useSweep = true;
        const auto result = resolveGreyboxPlayerCollision(world, survey.physics, query);
        check(result.sweepHit && result.sweepPrimitiveId == id && result.sweepFraction < 1.F,
              std::string("Fornace expected ") + id + ", hit " + result.sweepPrimitiveId);
    };
    probe("fornace-parapetto", {-40,3.24F,-21.45F}, {-40,3.24F,-19.5F});
    probe("fornace-e-davanzale", {-35.7F,3.24F,-21.45F}, {-33,3.24F,-21.45F});
    probe("fornace-w-davanzale", {-44.3F,3.24F,-21.45F}, {-47,3.24F,-21.45F});
    probe("ceramica-banco-core", {-40,0,-13}, {-40,0,-16});
    probe("ceramica-loggia-core", {-40,3.24F,-21.45F}, {-40,3.24F,-23});
    std::cout << "Fornace two entrances, court, both stair flights in three lanes and loggia, "
              << "landing error " << maximumError*1000.F << " mm\n";
}


void checkFiera(const GreyboxWorld& world, WalkSurvey& survey) {
    // Both park approaches, the opening between cases and herb bed, and
    // the two rows under the new fabric spans. No teleports between corners.
    roundTrip(world, survey, "Fiera park loop", {
        {-62,0,6}, {-58.75F,0,6}, {-57,0,7}, {-45,0,7}, {-34,0,7},
        {-32,0,5}, {-28,0,4}, {-26,0,0}, {-30,0,0}, {-30,0,-6.5F},
        {-45,0,-6.5F}, {-50,0,-7}, {-50,0,-13}, {-56,0,-14.5F},
        {-56,0,-23.5F}, {-62,0,-23.5F}});
    roundTrip(world, survey, "Fiera passage", {
        {-30,0,-6.5F}, {-30,0,-4.64F}, {-27.6F,0,-4.64F}, {-26.5F,0,-4.1F},
        {-23,0,-4.1F}, {-20,0,-8},
        {-20,0,-12}, {-20,0,-17.5F}, {-25,0,-17.5F}});
    roundTrip(world, survey, "Fiera south", {
        {-26,0,0}, {-26,0,6}, {-24,0,11}, {-20,0,11}, {-20,0,17}});
    std::cout << "Fiera both park entrances, low cover passage and both textile rows, both ways\n";
}


void checkGalleriaStairs(const GreyboxWorld& world, WalkSurvey& survey) {
    // Both flights used to lose support on the way down. Ascend from the
    // street, turn onto the mosaic balcony, then walk the same route back.
    for (const float side : {-1.F, 1.F}) {
        for (const float offset : {-1.1F, 0.F, 1.1F}) {
            const float z = side * (31.2F + offset);
            roundTrip(world, survey, "Galleria stairs at z=" + std::to_string(z), {
                {57,0,z}, {61.28F,.70F,z}, {69.4F,3.15F,z}, {72,3.5F,z},
                {72,3.7F,side*36}, {110,3.7F,side*36}});
        }
    }
}

void checkArcadeWall(const GreyboxWorld& world, const PhysicsWorld& physics) {
    const auto& facade = *box(world, "obj-0451"); // North arcade, east of the entrance.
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

void housePassage(const GreyboxWorld& world, WalkSurvey& survey,
                  const novacore::world::WorldObject& object) {
    const Placement placement(object);
    const auto waypoint = [&](float x, float z) { return placement.point({x,0,z}); };
    roundTrip(world, survey, object.id + " shop", {
        waypoint(-2.72F,-5.7F), waypoint(-2.72F,-3.14F), waypoint(-3.15F,-3.14F),
        waypoint(-3.15F,2.6F), waypoint(3.15F,2.6F), waypoint(3.15F,3.14F),
        waypoint(2.72F,3.14F), waypoint(2.72F,5.7F)});
}

void staircase(const GreyboxWorld& world, WalkSurvey& survey,
               const std::string& id, int levels, float offset) {
    std::vector<Vec3> route;
    for (int level = 0; level < levels; ++level) {
        const auto key = id + "-stair-" + std::to_string(level) + "-";
        const auto& first = *box(world, key + "a-0");
        const auto& last = *box(world, key + "b-6");
        const auto& landing = *box(world, key + "landing");
        auto axis = first.center - box(world, key + "a-1")->center;
        axis.y = 0;
        axis = axis * (1.0F / novacore::math::length(axis));
        auto lower = first.center + axis * 1.05F;
        lower.y = level == 0 ? 0 : route.back().y;
        auto upper = last.center + axis * 1.05F;
        upper.y = last.center.y + last.halfExtents.y;
        auto turn = landing.center;
        turn.y += landing.halfExtents.y;
        const Vec3 lateral = {(last.center.x-first.center.x)*0.5F,0,(last.center.z-first.center.z)*0.5F};
        const Vec3 shift = lateral * (offset / novacore::math::length(lateral));
        route.insert(route.end(), {lower+shift,turn-lateral+shift,turn+lateral+shift,upper+shift});
    }
    auto feet = route.front();
    // At a step edge the nose of the next tread enters the foot allowance.
    // Casa rises are at most 27 cm with another 3 cm of oak and brass trim.
    for (const auto& target : route) walk(world,survey,id,feet,target,.30F);
    for (auto it = route.rbegin(); it != route.rend(); ++it) walk(world,survey,id,feet,*it,.30F);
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
                project/nemisis::net::kAureliaMatchMapPath,catalog,world,project))
            throw std::runtime_error(*error);
        const auto physics = buildGreyboxPhysicsWorld(world);
        checkArcadeWall(world, physics);
        checkMarketCover(world, physics);
        WalkSurvey survey{physics, {}};
        checkStreetPaths(world, survey);
        checkMarketPaths(world, survey);
        checkFiera(world, survey);
        checkParkPaths(world, survey);
        checkParkLanes(world, survey);
        checkRiva(world, survey);
        checkApprodo(world, survey);
        checkScorcio(world, survey);
        checkPonteNord(world, survey);
        checkCanneto(world, survey);
        checkBelvedere(world, survey);
        checkFornace(world, survey);
        checkGalleriaStairs(world, survey);
        int houses = 0;
        int storeys = 0;
        for (const auto& object : world.authoredMeshes.instances) {
            const auto& mesh = std::get<novacore::world::WorldMeshInstance>(object.data);
            if (!mesh.assetId.starts_with("env_aur_casa_")) continue;
            const int levels = mesh.assetId == "env_aur_casa_fioraio" ? 3 : 2;
            housePassage(world, survey, object);
            for (const float offset : {-.24F, 0.F, .24F})
                staircase(world,survey,object.id,levels,offset);
            std::cout << object.id << " up and down " << levels << " storeys, three lanes\n";
            ++houses;
            storeys += levels;
        }
        checkVisualClearance(world, survey);
        check(houses == 10 && storeys == 25, "missing public staircases");
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Aurelia walk: " << e.what() << '\n';
        return 1;
    }
}
