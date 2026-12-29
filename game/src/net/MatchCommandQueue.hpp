#pragma once

#include "FacilityMatchCodec.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <map>
#include <optional>
#include <span>
#include <vector>

namespace nemisis::net {

inline constexpr unsigned matchInputWindow = 120;

// Only freshly admitted input returns a trace or camera sweep to its caller.
// Replay rebuilds state from an accepted authoritative snapshot.
class MatchCommandHistory final {
public:
    [[nodiscard]] std::size_t size() const { return pending_.size(); }
    void useAuthoritativeInput(bool enabled) { simulateLocally_ = !enabled; }
    [[nodiscard]] const Duelist& predicted() const { return predicted_; }
    [[nodiscard]] bool empty() const { return pending_.empty(); }
    [[nodiscard]] bool stalled() const { return pending_.size() >= matchInputWindow / 2; }
    void resume(const Duelist& confirmed) {
        pending_.clear();
        predicted_ = confirmed;
        nextInput_ = confirmed.acknowledged;
    }

    void reconcile(const MatchArena& arena, const Duelist& confirmed, MatchPhase phase) {
        predicted_ = confirmed;
        if (phase == MatchPhase::Finished) {
            pending_.clear();
            return;
        }
        while (!pending_.empty() && pending_.front().command.tick <= confirmed.acknowledged)
            pending_.pop_front();
        if (simulateLocally_)
            for (const auto& input : pending_) arena.simulate(predicted_, input.command);
    }

    std::optional<weapons::ShotTraceResult> predict(const MatchArena& arena, player::PlayerInputCommand command,
        std::uint32_t observedTick, dev::GreyboxCollisionResult* sweep = nullptr) {
        if (pending_.size() >= matchInputWindow) {
            if (sweep) *sweep = {};
            return {};
        }
        command.tick = ++nextInput_;
        sanitizeMatchCommand(command);
        pending_.push_back({command, observedTick});
        if (!simulateLocally_) {
            if (sweep) *sweep = {};
            return {};
        }
        return arena.simulate(predicted_, command, sweep);
    }

    [[nodiscard]] std::vector<MatchInput> resendBatch() const {
        if (pending_.empty()) return {};
        // Include the first gap even when the round trip exceeds eight ticks.
        const auto recent = std::min<std::size_t>(7, pending_.size() - 1);
        std::vector<MatchInput> inputs;
        inputs.reserve(1 + recent);
        inputs.push_back(pending_.front());
        inputs.insert(inputs.end(), pending_.end() - recent, pending_.end());
        return inputs;
    }

private:
    bool simulateLocally_ = true;
    Duelist predicted_{};
    std::deque<MatchInput> pending_;
    std::uint64_t nextInput_ = 0;
};

// Per-peer queue after endpoint, token and slot validation. Packets overlap.
// The first copy of a command owns its actions and observed rewind tick.
class MatchCommandQueue final {
public:
    void receive(std::uint64_t acknowledged, std::span<const MatchInput> inputs) {
        for (auto input : inputs) {
            const auto tick = input.command.tick;
            if (tick <= acknowledged || tick - acknowledged > matchInputWindow) continue;
            sanitizeMatchCommand(input.command);
            pending_.try_emplace(tick, input);
        }
    }

    [[nodiscard]] MatchInput takeNext(std::uint64_t acknowledged) {
        const auto next = pending_.begin();
        if (next == pending_.end() || next->first != acknowledged + 1) return {};
        const auto input = next->second;
        pending_.erase(next);
        return input;
    }

private:
    std::map<std::uint64_t, MatchInput> pending_;
};

} // namespace nemisis::net
