#include "nemisis/net/FacilityMatch.hpp"

#include <chrono>
#include <iostream>
#include <stdexcept>
#include <string_view>
#include <thread>

int main() {
    using namespace std::chrono_literals;
    using Clock = std::chrono::steady_clock;
    const auto bind = novacore::net::DatagramEndpoint::any(0);
    novacore::net::DatagramSocket silent(bind), stalledPeer(bind), deferredPeer(bind);
    nemisis::net::FacilityMatchClient regular(silent.port()), stalled(stalledPeer.port()), deferred(deferredPeer.port());
    const auto start = Clock::now();
    stalled.tick(std::nullopt);
    while (stalledPeer.receive()) {}
    bool timedOut = false;
    while (Clock::now() - start < 12s) {
        try {
            regular.tick(std::nullopt);
        } catch (const std::runtime_error& error) {
            if (std::string_view(error.what()) != "Match server timed out" || Clock::now() - start < 10s)
                return 1;
            timedOut = true;
            break;
        }
        std::this_thread::sleep_for(20ms);
    }
    if (!timedOut) return 2;
    // Both connections get to send a JOIN after a cold synchronous start.
    // Their peers still need to complete the normal challenge and snapshot path.
    stalled.tick(std::nullopt);
    deferred.tick(std::nullopt);
    if (!stalledPeer.receive() || !deferredPeer.receive()) return 3;
    std::cout << "Silent active lobby timed out; deferred and stalled polls both resumed\n";
}
