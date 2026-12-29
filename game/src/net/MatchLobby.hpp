#pragma once

#include <chrono>
#include <cstdlib>
#include <iostream>
#include <syncstream>
#include <optional>
#include <string_view>
#include "novacore/net/LocalDatagram.hpp"

namespace nemisis::net {

// Only the local parent process consumes these lines. Unmanaged servers and
// clients continue using the existing output and local advertisement format.
inline bool matchFeedbackRequested() {
    const auto* value = std::getenv("NEMISIS_MATCH_FEEDBACK");
    return value && std::string_view(value) == "1";
}

// Setup may fail before the first client tick, including before a socket
// exists. The launcher must still receive a terminal event for that address.
inline void reportMatchJoin(novacore::net::DatagramEndpoint remote, std::string_view status) {
    if (matchFeedbackRequested())
        std::osyncstream(std::cout) << "MATCH_JOIN 1 " << remote.address << ' ' << remote.port << ' '
                                    << status << std::endl;
}

struct LobbyDecision {
    bool start = false;
    unsigned secondsToFill = 0;
};

// A connected client loading its world always keeps its seat. Start the
// optional timer only when every occupied human seat is ready.
class LobbyCountdown {
    using Clock = std::chrono::steady_clock;
    std::optional<Clock::time_point> deadline_;

public:
    LobbyDecision update(Clock::time_point now, unsigned delay, unsigned seats,
                         unsigned humans, unsigned ready) {
        if (!humans || humans != ready || humans == seats || !delay) {
            deadline_.reset();
            return {humans == seats && ready == humans && humans > 0, 0};
        }
        if (!deadline_) deadline_ = now + std::chrono::seconds(delay);
        if (now >= *deadline_) return {true, 0};
        return {false, static_cast<unsigned>(std::chrono::ceil<std::chrono::seconds>(*deadline_ - now).count())};
    }
};

} // namespace nemisis::net
