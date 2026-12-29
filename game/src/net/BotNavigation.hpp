#pragma once
#include "BotPilot.hpp"
#include "BotRoute.hpp"
#include <optional>

namespace nemisis::net::elevation {

// One graph and one search workspace per match. A seat owns only the
// committed route, the pilot and a short-lived record of a missed edge.
class Navigator {
    enum class Purpose { Patrol, Approach, Retreat, Overwatch, Regroup };
    struct Journey {
        Plan plan;
        Pilot pilot;
        Vec3 target{}, rally{};
        bool returning = false;
        Purpose purpose = Purpose::Patrol;
        unsigned retry{}, failures{}, avoidUntil{};
        int avoidFrom = -1, avoidTo = -1;
        bool active = false;
    };
    SurfaceGraph graph_;
    Planner planner_;
    std::array<Vec3, 4> goals_{};
    std::array<bool, 4> layered_{};
    std::array<Journey, maxMatchPlayers> paths_{};
    unsigned seats_;
    struct Assignment {
        unsigned slot = maxMatchPlayers, reconsider = 0;
    };
    std::array<Assignment, 2> scouts_{};

    static float squareXZ(Vec3 d) { return d.x * d.x + d.z * d.z; }
    bool layered(Vec3 point) const {
        if (std::abs(point.y) > .42F) return true;
        // A ground destination under a walkway must be approached through
        // a door, even when the path on the roof is much shorter.
        for (float height = 2.F; height <= 6.F; height += .5F)
            if (graph_.nearest(point + Vec3{0, height, 0}) >= 0) return true;
        return false;
    }

    void selectLookout(Vec3 middle, unsigned team) {
        // Only use broad elevated surfaces in the connected component
        // reached from the spawn. Do not select the top of a thin wall.
        const int start = graph_.nearest(goals_[team]);
        if (start < 0) return;
        std::vector<unsigned char> visited(graph_.size());
        std::vector<int> queue{start};
        visited[start] = 1;
        float best = 65.F * 65.F;
        for (std::size_t i = 0; i < queue.size(); ++i) {
            const auto cell = queue[i];
            const auto point = graph_.position(cell);
            for (const auto link : graph_.links(cell)) {
                if (visited[link.to]) continue;
                visited[link.to] = 1;
                queue.push_back(link.to);
            }
            if (point.y < middle.y + 2.F || point.y > middle.y + 6.F) continue;
            // Larger teams can spare a wing for the nearer side approach.
            const float distance = squareXZ(point - middle) +
                (seats_ >= 6 ? .7F * squareXZ(point - goals_[team]) : 0.F);
            if (distance >= best) continue;
            bool broad = true;
            for (const Vec3 offset : {Vec3{1,0,0}, Vec3{-1,0,0}, Vec3{0,0,1}, Vec3{0,0,-1}}) {
                const int next = graph_.nearest(point + offset);
                if (next < 0 || std::abs(graph_.position(next).y - point.y) > .12F) broad = false;
            }
            if (broad) {
                best = distance;
                goals_[2 + team] = point;
            }
        }
    }

    bool scout(unsigned slot, const MatchFrame& frame, unsigned humanSeats) {
        const unsigned team = slot % 2;
        if (seats_ < 6 || !layered_[team + 2]) return false;
        auto& job = scouts_[team];
        const auto now = frame.tick;
        if (now >= job.reconsider) {
            const auto goal = goals_[team + 2];
            unsigned bestSlot = maxMatchPlayers;
            float best = 70.F * 70.F;
            unsigned available = 0;
            for (unsigned i = team; i < seats_; i += 2) {
                const auto& ally = frame.players[i];
                if (ally.health.eliminated) continue;
                ++available;
                if ((humanSeats & (1U << i)) || paths_[i].returning ||
                    ally.weapon.reloading || ally.weapon.ammoInMagazine < 8 ||
                    ally.health.health < .5F * ally.health.maxHealth || now < paths_[i].retry) continue;
                const float score = squareXZ(ally.movement.position - goal) * (i == job.slot ? .45F : 1.F);
                if (score < best) {
                    best = score;
                    bestSlot = i;
                }
            }
            job.slot = available >= 3 ? bestSlot : maxMatchPlayers;
            job.reconsider = now + 90;
        }
        return job.slot == slot;
    }

public:
    Navigator(const dev::GreyboxWorld& world, const MatchFrame& frame)
        : graph_(world, (frame.players[0].movement.position + frame.players[1].movement.position) * .5F),
          planner_(graph_), seats_(frame.rules.teamSize * 2) {
        goals_[0] = frame.players[0].movement.position;
        goals_[1] = frame.players[1].movement.position;
        const auto middle = (goals_[0] + goals_[1]) * .5F;
        selectLookout(middle, 0);
        if (seats_ >= 6) selectLookout(middle, 1);
        for (unsigned i = 0; i < goals_.size(); ++i)
            layered_[i] = (i < 2 || goals_[i].y > 0) && layered(goals_[i]);
    }
    std::size_t bytes() const {
        return sizeof(*this) - sizeof(graph_) - sizeof(planner_) + graph_.bytes() + planner_.bytes();
    }
    void reset(unsigned slot) { paths_[slot] = {}; }

    // Face an uphill entrance long enough to finish the first scan. This
    // depends only on the geometry, even when nobody is on the landing.
    bool uphill(Vec3 feet, Vec3 facing) const {
        const auto ahead = feet + facing * 4.F;
        const int node = graph_.nearest(ahead + Vec3{0, .8F, 0});
        if (node < 0) return false;
        for (const auto link : graph_.links(node))
            if (link.action == Travel::Step || link.action == Travel::Ramp) return true;
        return false;
    }

    std::optional<Drive> step(unsigned slot, const MatchFrame& frame, unsigned humanSeats, unsigned& goal,
                              std::optional<Vec3> known, bool retreat, bool committed, bool patrolReady) {
        const auto& self = frame.players[slot];
        const unsigned tick = frame.tick;
        const bool overwatch = scout(slot, frame, humanSeats);
        auto& path = paths_[slot];
        const auto feet = self.movement.position;
        const bool grounded = self.movement.mode == movement::MovementMode::Grounded;
        if (committed && !path.active) return {};
        const bool high = feet.y > .42F;
        if (grounded && high && !overwatch && path.purpose == Purpose::Overwatch) path.returning = true;
        Purpose purpose = Purpose::Patrol;
        Vec3 target = goals_[goal];
        if (path.active && !grounded) {
            // Finish a landing even if contact changes in mid-air.
            target = path.target;
            purpose = path.purpose;
        } else if (path.returning || (retreat && high && path.purpose == Purpose::Overwatch)) {
            path.returning = true;
            target = path.rally;
            purpose = Purpose::Regroup;
        } else if (retreat && (high || (path.active && path.purpose == Purpose::Retreat))) {
            target = goals_[slot % 2];
            purpose = Purpose::Retreat;
        } else if (overwatch && !retreat && (!known || squareXZ(*known - feet) > 8.F * 8.F)) {
            // A distant sighting need not cancel a covered ascent. The
            // regular combat controller still aims and fires while moving.
            target = goals_[2 + slot % 2];
            purpose = Purpose::Overwatch;
        } else if (known && std::abs(known->y - feet.y) >
                   (path.active && path.purpose == Purpose::Approach ? .42F : 1.F)) {
            target = *known;
            purpose = Purpose::Approach;
        } else if (known) {
            path.active = false;
            return {};
        } else if (!layered_[goal] || (goal >= 2 && (!patrolReady || seats_ >= 6))) {
            if (!high && !(path.active && path.purpose == Purpose::Patrol)) {
                path.active = false;
                return {};
            }
            target = goals_[1 - slot % 2];
        }

        if (grounded && (path.purpose != purpose || (path.target - target).lengthSquared() > 4.F)) {
            path.active = false;
            path.failures = 0;
            path.purpose = purpose;
            path.target = target;
        }
        if (!path.active) {
            if (!grounded || tick < path.retry) return {};
            // One search per tick in seat order, independent of input order.
            if (tick % seats_ != slot) return Drive{};
            const bool avoid = tick < path.avoidUntil;
            const bool seekExit = purpose == Purpose::Retreat && feet.y > target.y + .42F &&
                                  squareXZ(target - feet) > 35.F * 35.F;
            if (!planner_.route(feet, target, path.plan, avoid ? path.avoidFrom : -1,
                                avoid ? path.avoidTo : -1, seekExit)) {
                path.retry = tick + 60;
                if (purpose == Purpose::Overwatch) scouts_[slot % 2].reconsider = tick + 1;
                if (purpose == Purpose::Patrol) goal = goal < 2 ? 3 : 1 - slot % 2;
                return {};
            }
            if (purpose == Purpose::Overwatch) {
                // Save a ground waypoint from the actual approach. A route
                // across the entire arena to the opposite spawn may exceed
                // the search budget from a distant gallery.
                path.rally = goals_[slot % 2];
                for (unsigned i = path.plan.count; i > 0; --i) {
                    if (path.plan.legs[i - 1].from.y > .3F) continue;
                    path.rally = path.plan.legs[i > 16 ? i - 16 : 0].from;
                    break;
                }
            }
            path.pilot.reset();
            path.active = true;
            path.target = target;
            path.purpose = purpose;
        }
        auto drive = path.pilot.follow(path.plan, self, tick);
        if (drive.arrived || drive.failed) {
            path.active = false;
            if (drive.failed && drive.leg < path.plan.count) {
                const auto& edge = path.plan.legs[drive.leg];
                path.avoidFrom = edge.source;
                path.avoidTo = edge.destination;
                path.avoidUntil = tick + 150;
                if (++path.failures < 3) return Drive{};
            }
            path.failures = 0;
            path.retry = tick + (drive.failed ? 90 : 12);
            if (purpose == Purpose::Overwatch) {
                auto& job = scouts_[slot % 2];
                job.slot = maxMatchPlayers;
                job.reconsider = tick + (drive.failed ? 90 : 720);
                goal = 1 - slot % 2;
                path.returning = high;
                path.retry = tick + 1;
                return Drive{};
            }
            if (purpose == Purpose::Regroup) {
                path.returning = false;
                goal = 1 - slot % 2;
            }
            if (purpose == Purpose::Patrol) goal = goal < 2 ? 3 : 1 - slot % 2;
            return {};
        }
        return drive;
    }
};
} // namespace nemisis::net::elevation
