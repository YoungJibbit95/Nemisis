#pragma once

#include "BotElevation.hpp"
#include "nemisis/movement/MovementTuning.hpp"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <vector>

namespace nemisis::net::elevation {

// Each column owns a contiguous range of standing heights. The temporary
// collision spans are discarded after the directed links have been built.
class SurfaceGraph {
    static constexpr float spacing = .5F;
    static constexpr float radius = dev::kPlayerCapsuleRadius;
    static constexpr float height = dev::kPlayerStandingHeight;
    static constexpr float step = dev::GreyboxCollisionQuery{}.maxStepHeight;
    static constexpr float skin = novacore::physics::CharacterQuery{}.skinWidth;
    static constexpr float maxDrop = 3.25F;

    struct Node {
        Vec3 feet;
        int firstLink = 0;
    };
    struct Solid {
        float bottom, top;
        float inset; // positive inside the footprint
        int rampId;
        bool mantle, walkable;
        int next;
    };
    struct Raster {
        static constexpr int saturated = -2;
        static constexpr unsigned maxSpans = 32;
        std::vector<int> head;
        std::vector<unsigned char> counts;
        std::vector<Solid> spans;
        std::vector<int> support;

        bool clear(int cell, float floor, float ceiling, bool allowStep = false) const {
            if (head[cell] == saturated) return false;
            for (int i = head[cell]; i >= 0; i = spans[i].next) {
                const auto& s = spans[i];
                if (s.top <= floor + skin || s.bottom >= ceiling - skin) continue;
                // A step touches the capsule before its centre crosses the lip.
                if (allowStep && s.walkable && s.inset < -skin && s.top <= floor + step + skin) continue;
                return false;
            }
            return true;
        }

        bool standing(int c, float floor) const {
            // A tread can raise the capsule into an overhang before its
            // centre reaches the next sample. Check that headroom too.
            float raised = floor;
            for (int i = head[c]; i >= 0; i = spans[i].next) {
                const auto& s = spans[i];
                if (s.walkable && s.inset >= -radius && s.inset < -skin && s.top <= floor + step + skin)
                    raised = std::max(raised, s.top);
            }
            return clear(c, floor, raised + height, true);
        }
    };

    int x0_, z0_, width_, depth_;
    std::vector<int> columns_;
    std::vector<Node> nodes_;
    std::vector<Link> links_;

    int cell(int x, int z) const {
        return x >= 0 && x < width_ && z >= 0 && z < depth_ ? z * width_ + x : -1;
    }

    void stamp(Raster& grid, Vec3 center, Vec3 half, float yaw, Vec3 slope, bool mantle, bool floor) const {
        const float radians = yaw * std::numbers::pi_v<float> / 180.F;
        const float cs = std::cos(radians), sn = std::sin(radians);
        // Two half-metre neighbours cover the swept capsule even at a
        // rotated corner: hypot(radius, spacing / 2) < .49 m.
        constexpr float pad = .49F;
        const float dx = std::abs(cs) * half.x + std::abs(sn) * half.z + pad;
        const float dz = std::abs(cs) * half.z + std::abs(sn) * half.x + pad;
        const int xMin = std::max(0, int(std::ceil((center.x - dx) / spacing)) - x0_);
        const int xMax = std::min(width_ - 1, int(std::floor((center.x + dx) / spacing)) - x0_);
        const int zMin = std::max(0, int(std::ceil((center.z - dz) / spacing)) - z0_);
        const int zMax = std::min(depth_ - 1, int(std::floor((center.z + dz) / spacing)) - z0_);
        const bool ramp = slope.x != 0 || slope.z != 0;
        const int rampId = ramp ? int(grid.spans.size()) + 1 : 0;
        const bool walkable = ramp ? 1.F / std::sqrt(1.F + slope.lengthSquared()) >=
            dev::GreyboxCollisionQuery{}.walkableSlopeCosine : mantle || floor;
        for (int z = zMin; z <= zMax; ++z) {
            for (int x = xMin; x <= xMax; ++x) {
                const float u = (x + x0_) * spacing - center.x, v = (z + z0_) * spacing - center.z;
                const float a = cs * u - sn * v, b = sn * u + cs * v;
                const float inset = std::min(half.x - std::abs(a), half.z - std::abs(b));
                if (inset < -pad) continue;
                const float top = ramp ? std::clamp(slope.x * a + slope.z * b, -half.y, half.y) : half.y;
                const int c = cell(x, z);
                // Bound both the temporary memory and quadratic overlap
                // checks. A saturated column is closed, including mid-edge.
                if (grid.counts[c] == Raster::maxSpans) {
                    grid.head[c] = Raster::saturated;
                    continue;
                }
                ++grid.counts[c];
                grid.spans.push_back({center.y - half.y, center.y + top, inset, rampId, mantle, walkable, grid.head[c]});
                grid.head[c] = int(grid.spans.size()) - 1;
            }
        }
    }

    template<class Direction>
    static Vec3 gradient(Direction dir, Vec3 half) {
        switch (dir) {
        case Direction::PositiveX: return {half.y / half.x, 0, 0};
        case Direction::NegativeX: return {-half.y / half.x, 0, 0};
        case Direction::PositiveZ: return {0, 0, half.y / half.z};
        case Direction::NegativeZ: return {0, 0, -half.y / half.z};
        default: return {};
        }
    }

    void sample(Raster& grid, const dev::GreyboxWorld& world) {
        for (int c = 0; c < width_ * depth_; ++c) {
            columns_[c] = size();
            for (int i = grid.head[c]; i >= 0; i = grid.spans[i].next) {
                const auto& s = grid.spans[i];
                if (!world.authored && s.top + height > world.boundsHalfExtents.y) continue;
                if (!s.walkable || s.inset < -skin || !grid.standing(c, s.top)) continue;
                bool duplicate = false;
                for (int j = columns_[c]; j < size(); ++j)
                    if (std::abs(nodes_[j].feet.y - s.top) < skin) duplicate = true;
                if (duplicate) continue;
                nodes_.push_back({{(x0_ + c % width_) * spacing, s.top, (z0_ + c / width_) * spacing}});
                grid.support.push_back(i);
            }
        }
        columns_.back() = size();
    }

    // Test the whole volume swept in two phases: vertical at the low
    // endpoint, horizontal at the high one. In particular a floor below a
    // bridge is never a landing until the capsule has cleared its edge.
    void connect(const Raster& grid, int c, int from, int dx, int dz) {
        const auto& a = grid.spans[grid.support[from]];
        const int x = c % width_, z = c / width_;
        for (int distance = 1; distance <= 3; ++distance) {
            const int dest = cell(x + dx * distance, z + dz * distance);
            if (dest < 0) return;
            for (int to = columns_[dest]; to < columns_[dest + 1]; ++to) {
                const auto& b = grid.spans[grid.support[to]];
                const float rise = b.top - a.top;
                const float high = std::max(a.top, b.top);
                const int lowCell = rise > 0 ? c : dest;
                Travel action;
                if (std::abs(rise) <= step + skin || (a.rampId && a.rampId == b.rampId)) {
                    if (distance != 1) continue;
                    action = a.rampId || b.rampId ? Travel::Ramp :
                        std::abs(rise) > skin ? Travel::Step : Travel::Walk;
                    if (action != Travel::Walk && !grid.clear(lowCell, high, high + height, true)) continue;
                } else {
                    if (rise > 0) {
                        if (!b.mantle || rise < step + .02F || rise > movement::MovementTuning{}.mantleMaxHeight ||
                            b.inset < radius || distance * spacing - b.inset > movement::MovementTuning{}.mantleMaxRange)
                            continue;
                        action = Travel::Mantle;
                    } else {
                        if (-rise > maxDrop || distance > 2 || b.inset < radius) continue;
                        action = Travel::Drop;
                    }
                    if (!grid.clear(lowCell, std::min(a.top, b.top), high + height)) continue;
                    bool blocked = false;
                    for (int k = 1; k < distance; ++k)
                        if (!grid.clear(cell(x + dx * k, z + dz * k), high, high + height)) blocked = true;
                    if (blocked) continue;
                }
                links_.push_back({to, action});
                return;
            }
        }
    }

public:
    SurfaceGraph(const dev::GreyboxWorld& world, Vec3 center) {
        // A 35 m radius covers the prototype arenas. Large Studio locations
        // need the side approaches as well as the spawn lane (Aurelia's
        // western stairwell is 51 m from the midpoint of the two spawns).
        const int extent = world.authored ? 108 : 70;
        const auto axis = [extent](float bound, float origin, int& first) {
            const int limit = std::max(0, int(std::floor((bound - radius) / spacing)));
            const int reach = std::min(limit, extent);
            first = std::clamp(int(std::round(origin / spacing)), reach - limit, limit - reach) - reach;
            return reach * 2 + 1;
        };
        width_ = axis(world.boundsHalfExtents.x, center.x, x0_);
        depth_ = axis(world.boundsHalfExtents.z, center.z, z0_);
        const int count = width_ * depth_;
        Raster grid;
        grid.head.assign(count, -1);
        grid.counts.resize(count);
        grid.spans.reserve(count * 2);
        for (const auto& p : world.primitives) {
            if (!p.blocksMovement) continue;
            using Kind = dev::GreyboxPrimitiveKind;
            stamp(grid, p.center, p.halfExtents, 0, gradient(p.rampDirection, p.halfExtents),
                  p.kind == Kind::Cover || p.kind == Kind::Ledge, p.kind == Kind::Floor);
        }
        // The motor also consumes prototype Studio obstacles (e.g. Nysa's
        // rotated boxes). Only authored extras are part of the match layout.
        const auto extras = world.authored ? matchExtraColliders(world) :
            std::span<const novacore::physics::StaticCollider>(world.studioColliders);
        for (const auto& p : extras) {
            if (!p.blocksMovement) continue;
            using Kind = novacore::physics::SurfaceKind;
            stamp(grid, p.center, p.halfExtents, p.yawDegrees, gradient(p.rampDirection, p.halfExtents),
                  p.kind == Kind::Cover || p.kind == Kind::Ledge, p.kind == Kind::Floor);
        }
        columns_.resize(count + 1);
        sample(grid, world);
        links_.reserve(nodes_.size() * 4);
        for (int c = 0; c < count; ++c) {
            for (int n = columns_[c]; n < columns_[c + 1]; ++n) {
                nodes_[n].firstLink = int(links_.size());
                connect(grid, c, n, 1, 0);
                connect(grid, c, n, -1, 0);
                connect(grid, c, n, 0, 1);
                connect(grid, c, n, 0, -1);
            }
        }
    }

    [[nodiscard]] int size() const { return int(nodes_.size()); }
    [[nodiscard]] Vec3 position(int id) const { return nodes_[id].feet; }
    [[nodiscard]] std::span<const Link> links(int id) const {
        const int end = id + 1 == size() ? int(links_.size()) : nodes_[id + 1].firstLink;
        return std::span<const Link>(links_).subspan(nodes_[id].firstLink, end - nodes_[id].firstLink);
    }
    [[nodiscard]] int nearest(Vec3 feet) const {
        const int c = cell(int(std::round(feet.x / spacing)) - x0_, int(std::round(feet.z / spacing)) - z0_);
        if (c < 0) return -1;
        for (int n = columns_[c]; n < columns_[c + 1]; ++n)
            if (std::abs(nodes_[n].feet.y - feet.y) <= step + skin) return n;
        return -1;
    }
    [[nodiscard]] std::size_t bytes() const {
        return sizeof(*this) + columns_.capacity() * sizeof(int) + nodes_.capacity() * sizeof(Node) +
            links_.capacity() * sizeof(Link);
    }
};

} // namespace nemisis::net::elevation
