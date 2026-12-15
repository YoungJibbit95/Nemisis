#pragma once

#include "novacore/core/ConfigRegistry.hpp"

#include <atomic>
#include <chrono>
#include <exception>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

namespace nemisis::settings {

// The game thread owns the documents until it requests a poll. A single
// worker then owns the same registry, including its original file snapshots.
// The next request must follow delivery and application of the entire batch.
class ConfigHotReload final {
public:
    using Events = std::vector<novacore::core::ConfigReloadEvent>;
    using Clock = std::chrono::steady_clock;

    ~ConfigHotReload() { stop(); }

    [[nodiscard]] novacore::core::ConfigReloadEvent watchJson(std::string name, std::filesystem::path path) {
        requireOwner();
        return registry_.watchJson(std::move(name), std::move(path));
    }

    // The returned view is valid only until the next request.
    [[nodiscard]] const novacore::core::ConfigDocument* find(std::string_view name) const {
        requireOwner();
        return registry_.find(name);
    }

    void start() {
        if (!worker_.joinable()) worker_ = std::jthread([this] { run(); });
    }

    void stop() {
        if (!worker_.joinable()) return;
        state_.store(State::Stopping);
        state_.notify_one();
        worker_.join();
        events_.clear();
        error_ = {};
        nextPoll_ = Clock::time_point::min();
        state_.store(State::Idle);
    }

    bool requestIfDue(Clock::time_point now) {
        if (now < nextPoll_ || !worker_.joinable() || state_.load() != State::Idle) return false;
        nextPoll_ = now + std::chrono::milliseconds(250);
        state_.store(State::Requested);
        state_.notify_one();
        return true;
    }

    [[nodiscard]] Events takeCompleted() {
        if (state_.load() != State::Ready) return {};
        state_.store(State::Idle);
        if (error_) std::rethrow_exception(std::exchange(error_, {}));
        return std::move(events_);
    }

private:
    enum class State { Idle, Requested, Ready, Stopping };

    void requireOwner() const {
        if (state_.load() != State::Idle) throw std::logic_error("Config poll has not been collected");
    }

    void run() {
        for (;;) {
            auto state = state_.load();
            if (state == State::Stopping) return;
            if (state != State::Requested) {
                state_.wait(state);
                continue;
            }
            try {
                events_ = registry_.pollReloads();
            } catch (...) {
                error_ = std::current_exception();
            }
            // A shutdown during filesystem I/O must never be overwritten.
            if (!state_.compare_exchange_strong(state, State::Ready)) return;
        }
    }

    novacore::core::ConfigRegistry registry_;
    Clock::time_point nextPoll_ = Clock::time_point::min();
    Events events_;
    std::exception_ptr error_;
    std::atomic<State> state_{State::Idle};
    std::jthread worker_;
};

} // namespace nemisis::settings
