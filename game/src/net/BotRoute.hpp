#pragma once

#include "BotElevation.hpp"
#include "BotSurfaces.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace nemisis::net::elevation {

// One scratch area per arena, shared by successive requests from all seats.
class Planner {
    struct Visit {
        std::uint32_t search = 0;
        int parent = -1;
        Travel action = Travel::Walk;
        float cost = 0;
    };
    struct Candidate {
        int id;
        float cost, estimate;
    };
    static bool later(Candidate a, Candidate b) {
        if (a.estimate != b.estimate) return a.estimate > b.estimate;
        if (a.cost != b.cost) return a.cost < b.cost;
        return a.id > b.id;
    }

    // SurfaceGraph links follow the grid axes. Their Manhattan length is a
    // lower bound on travel, including for goals above the same XZ position.
    static float distance(Vec3 a, Vec3 b) {
        const auto d = a - b;
        return std::abs(d.x) + std::abs(d.z) + std::abs(d.y);
    }
    // A short detour via stairs beats a mantle or a landing, which need
    // space and recovery time.
    static float penalty(Travel action) {
        if (action == Travel::Mantle) return 5.F;
        if (action == Travel::Drop) return 3.F;
        return 0.F;
    }

    // Preserve each tested edge, including the take-off and landing cells.
    // A truncated plan must never look like a route to the requested floor.
    bool reconstruct(int start, int end, Plan& output) const {
        unsigned count = 0;
        for (int id = end; id != start; id = visits_[id].parent) {
            if (count == output.legs.size()) return false;
            const auto& visit = visits_[id];
            output.legs[count++] = {graph_.position(visit.parent), graph_.position(id),
                                    visit.action, visit.parent, id};
        }
        std::reverse(output.legs.begin(), output.legs.begin() + count);
        output.count = count;
        output.reached = true;
        return true;
    }

    static constexpr unsigned maxExpansions = 6144;
    static constexpr unsigned maxFrontier = 4096;
    const SurfaceGraph& graph_;
    std::vector<Visit> visits_;
    std::vector<Candidate> frontier_;
    std::uint32_t search_ = 0;

public:
    explicit Planner(const SurfaceGraph& graph) : graph_(graph), visits_(graph.size()) {
        frontier_.reserve(maxFrontier);
    }

    [[nodiscard]] std::size_t bytes() const {
        return sizeof(*this) + visits_.capacity() * sizeof(Visit) + frontier_.capacity() * sizeof(Candidate);
    }

    bool route(Vec3 feet, Vec3 goal, Plan& output, int avoidFrom = -1, int avoidTo = -1,
               bool seekExit = false) {
        output.count = 0;
        output.reached = false;
        const int start = graph_.nearest(feet);
        const int end = seekExit ? -1 : graph_.nearest(goal);
        if (start < 0 || (!seekExit && end < 0)) return false;

        if (++search_ == 0) {
            std::fill(visits_.begin(), visits_.end(), Visit{});
            ++search_;
        }
        const auto target = seekExit ? goal : graph_.position(end);
        // On a long retreat the immediate objective is a safe lower
        // landing. Prefer exits toward home without having to reach the
        // spawn across the entire map or truncating an unfinished path.
        const auto estimate = [&](Vec3 p) {
            return seekExit ? .12F * distance(p, target) : distance(p, target);
        };
        visits_[start] = {search_, -1, Travel::Walk, 0.F};
        frontier_.clear();
        frontier_.push_back({start, 0.F, estimate(graph_.position(start))});
        unsigned expanded = 0;
        while (!frontier_.empty()) {
            std::pop_heap(frontier_.begin(), frontier_.end(), later);
            const auto current = frontier_.back();
            frontier_.pop_back();
            if (current.cost > visits_[current.id].cost) continue;
            if (current.id == end || (seekExit && std::abs(graph_.position(current.id).y - goal.y) < .18F))
                return reconstruct(start, current.id, output);
            if (++expanded > maxExpansions) return false;

            const auto from = graph_.position(current.id);
            const int parent = visits_[current.id].parent;
            const auto approach = parent < 0 ? Vec3{} : from - graph_.position(parent);
            for (const auto link : graph_.links(current.id)) {
                if (current.id == avoidFrom && link.to == avoidTo) continue;
                auto& next = visits_[link.to];
                const auto to = graph_.position(link.to);
                // Avoid zigzagging between equivalent stair lanes. Even a
                // small steering cost favours a steady approach to a lip.
                const auto delta = to - from;
                const bool turn = parent >= 0 && approach.x * delta.x + approach.z * delta.z <= 0.F;
                const float cost = current.cost + distance(from, to) + penalty(link.action) + (turn ? .1F : 0.F);
                if (next.search == search_ && cost >= next.cost) continue;
                if (frontier_.size() == maxFrontier) return false;
                next = {search_, current.id, link.action, cost};
                frontier_.push_back({link.to, cost, cost + estimate(to)});
                std::push_heap(frontier_.begin(), frontier_.end(), later);
            }
        }
        return false;
    }
};

} // namespace nemisis::net::elevation
