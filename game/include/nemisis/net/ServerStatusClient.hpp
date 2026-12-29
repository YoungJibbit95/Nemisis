#pragma once

#include "nemisis/net/ServerStatus.hpp"
#include "novacore/net/LocalDatagram.hpp"
#include <algorithm>
#include <chrono>
#include <memory>

namespace nemisis::net {

// Only the address book supplies destinations. Replies update an existing
// request by source and sequence, never the address book or the join client.
class ServerStatusClient {
public:
    using Endpoint = novacore::net::DatagramEndpoint;
    using Clock = std::chrono::steady_clock;
    struct Result {
        std::optional<ServerStatus> status;
        int milliseconds = 0;
        bool timedOut = false;
        std::uint64_t round = 0;
        bool incompatible = false;
    };

    const Result* find(Endpoint target) const {
        const auto it = std::ranges::find(entries_, target, &Entry::target);
        return it == entries_.end() ? nullptr : &it->result;
    }

    void forget(Endpoint target) {
        std::erase_if(entries_, [target](const Entry& entry) { return entry.target == target; });
    }

    void clear() {
        entries_.clear();
        socket_.reset();
    }

    // Both receive and send use NovaCore's nonblocking IPv4 datagrams.
    // Bound the work even when many unrelated packets are waiting.
    void poll(std::span<const Endpoint> targets, Clock::time_point now, bool refresh) {
        using namespace std::chrono_literals;
        if (targets.empty()) return clear();
        std::erase_if(entries_, [&](const Entry& entry) {
            return std::ranges::find(targets, entry.target) == targets.end();
        });
        for (auto target : targets)
            if (!find(target)) entries_.push_back(Entry{target});

        if (socket_) {
            try {
                for (unsigned budget = 0; budget < 12; ++budget) {
                    const auto packet = socket_->receive();
                    if (!packet) break;
                    const auto it = std::ranges::find(entries_, packet->source, &Entry::target);
                    if (it == entries_.end() || !it->pending || now - it->sent >= timeout) continue;
                    const auto answer = decodeRoundReply(packet->bytes, it->pending);
                    if (!answer) continue;
                    if (!answer->round) {
                        // A legacy reply can race the retried versioned ping.
                        it->legacy = true;
                        continue;
                    }
                    const auto elapsed = std::chrono::ceil<std::chrono::milliseconds>(now - it->sent);
                    it->result = {answer->status, std::max(1, static_cast<int>(elapsed.count())), false,
                                  answer->round, !answer->compatible()};
                    it->pending = 0;
                }
            } catch (const std::runtime_error&) {
                socket_.reset();
            }
        }
        for (auto& entry : entries_) {
            if (entry.pending && now - entry.sent >= timeout) {
                entry.pending = 0;
                entry.result = {{}, 0, !entry.legacy, 0, entry.legacy};
            } else if (entry.pending && !entry.retried && now - entry.sent >= 350ms && socket_) {
                entry.retried = true;
                try {
                    socket_->send(entry.target, encodeStatusQuery(entry.pending, true));
                    socket_->send(entry.target, encodeStatusQuery(entry.pending));
                } catch (const std::runtime_error&) {
                    socket_.reset();
                }
            }
            const bool force = refresh && now - entry.sent >= 250ms;
            if (!force && (entry.pending || now < entry.next)) continue;
            entry.sent = now;
            entry.next = now + (entry.result.timedOut ? 2s : 1s);
            entry.pending = ++sequence_;
            entry.legacy = entry.retried = false;
            try {
                if (!socket_) socket_ = std::make_unique<novacore::net::DatagramSocket>(Endpoint::any(0));
                socket_->send(entry.target, encodeStatusQuery(entry.pending, true));
            } catch (const std::runtime_error&) {
                entry.pending = 0;
                entry.result = {{}, 0, true};
            }
        }
    }

private:
    static constexpr auto timeout = std::chrono::milliseconds(1100);
    struct Entry {
        Endpoint target;
        Result result{};
        Clock::time_point sent{}, next{};
        std::uint64_t pending{};
        bool legacy{}, retried{};
    };
    std::vector<Entry> entries_;
    std::unique_ptr<novacore::net::DatagramSocket> socket_;
    std::uint64_t sequence_ = static_cast<std::uint64_t>(Clock::now().time_since_epoch().count());
};
} // namespace nemisis::net
