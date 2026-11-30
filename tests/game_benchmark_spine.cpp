#include "nemisis/movement/MovementSystem.hpp"
#include "nemisis/net/SnapshotMessages.hpp"

#include <charconv>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

namespace {

struct BenchmarkResult final {
    std::string name;
    std::uint64_t iterations = 0;
    std::uint64_t totalNanoseconds = 0;
    double nanosecondsPerIteration = 0.0;
    double operationsPerSecond = 0.0;
    double checksum = 0.0;
    double gateNanosecondsPerIteration = 0.0;
    bool workloadComplete = true;
    bool passed = true;
};

struct BenchmarkOptions final {
    std::uint64_t iterations = 20'000;
    std::filesystem::path outputPath;
    bool enforceGates = false;
};

constexpr double kMovementCatastropheGateNanoseconds = 100'000.0;
constexpr double kSnapshotCatastropheGateNanoseconds = 2'000'000.0;

[[nodiscard]] std::optional<std::uint64_t> parsePositiveInteger(std::string_view value) {
    std::uint64_t result = 0;
    const auto conversion = std::from_chars(value.data(), value.data() + value.size(), result);
    if (conversion.ec != std::errc{} || conversion.ptr != value.data() + value.size() || result == 0) {
        return std::nullopt;
    }
    return result;
}

[[nodiscard]] std::optional<BenchmarkOptions> parseOptions(int argc, char** argv) {
    BenchmarkOptions options{};
    for (int index = 1; index < argc; ++index) {
        const std::string_view argument(argv[index]);
        if (argument == "--iterations") {
            if (index + 1 >= argc) {
                return std::nullopt;
            }
            const auto parsed = parsePositiveInteger(argv[++index]);
            if (!parsed.has_value()) {
                return std::nullopt;
            }
            options.iterations = *parsed;
        } else if (argument.starts_with("--iterations=")) {
            const auto parsed = parsePositiveInteger(argument.substr(std::string_view("--iterations=").size()));
            if (!parsed.has_value()) {
                return std::nullopt;
            }
            options.iterations = *parsed;
        } else if (argument == "--output") {
            if (index + 1 >= argc) {
                return std::nullopt;
            }
            options.outputPath = argv[++index];
        } else if (argument == "--enforce-gates") {
            options.enforceGates = true;
        } else {
            return std::nullopt;
        }
    }

    constexpr std::uint64_t kMaximumIterations = 10'000'000;
    if (options.iterations > kMaximumIterations) {
        return std::nullopt;
    }
    return options;
}

template <typename Callback>
[[nodiscard]] BenchmarkResult measure(
    std::string name,
    std::uint64_t iterations,
    double gateNanosecondsPerIteration,
    Callback&& callback) {
    const auto started = std::chrono::steady_clock::now();
    const double checksum = callback();
    const auto finished = std::chrono::steady_clock::now();
    const auto elapsed = std::chrono::duration_cast<std::chrono::nanoseconds>(finished - started).count();
    const auto totalNanoseconds = static_cast<std::uint64_t>(elapsed > 0 ? elapsed : 1);
    const double perIteration = static_cast<double>(totalNanoseconds) / static_cast<double>(iterations);

    return {
        std::move(name),
        iterations,
        totalNanoseconds,
        perIteration,
        1'000'000'000.0 / perIteration,
        checksum,
        gateNanosecondsPerIteration,
        checksum >= 0.0,
        checksum >= 0.0 && perIteration <= gateNanosecondsPerIteration,
    };
}

[[nodiscard]] BenchmarkResult benchmarkMovement(std::uint64_t iterations) {
    nemisis::movement::MovementSystem movement{};
    nemisis::movement::PlayerMovementState state{};
    nemisis::player::PlayerInputCommand command{};
    command.move = {0.65F, 0.75F};
    command.sprintHeld = true;

    return measure("movement.fixed_tick", iterations, kMovementCatastropheGateNanoseconds, [&]() {
        for (std::uint64_t iteration = 0; iteration < iterations; ++iteration) {
            command.tick = iteration;
            state = movement.simulate(state, command, 1.0F / 60.0F);
        }
        return static_cast<double>(state.position.x) +
            static_cast<double>(state.position.y) +
            static_cast<double>(state.position.z) +
            static_cast<double>(state.lastHorizontalSpeed);
    });
}

[[nodiscard]] BenchmarkResult benchmarkSnapshotRoundTrip(std::uint64_t iterations) {
    nemisis::movement::PlayerMovementState movement{};
    movement.position = {2.0F, 1.0F, -4.0F};
    movement.velocity = {1.5F, 0.0F, 6.0F};
    nemisis::player::PlayerViewComponent view{};
    view.yawDegrees = 35.0F;
    view.pitchDegrees = -4.0F;
    nemisis::weapons::WeaponRuntimeState weapon{};
    weapon.weaponId = "ar_01";
    weapon.ammoInMagazine = 28;

    return measure("snapshot.single_player_roundtrip", iterations, kSnapshotCatastropheGateNanoseconds, [&]() {
        double checksum = 0.0;
        for (std::uint64_t iteration = 1; iteration <= iterations; ++iteration) {
            movement.position.x += 0.001F;
            weapon.shotIndex = static_cast<std::uint32_t>(iteration & 0xFFFF'FFFFULL);

            nemisis::net::SnapshotPacket packet{};
            packet.serverTick = iteration;
            packet.players.push_back(nemisis::net::makePlayerSnapshotState(
                1,
                iteration,
                iteration - 1,
                &movement,
                &view,
                &weapon));

            const auto payload = nemisis::net::serializeSnapshotPacket(packet);
            const auto decoded = nemisis::net::deserializeSnapshotPacket(payload);
            if (!decoded.has_value() || decoded->players.size() != 1U) {
                return -1.0;
            }
            checksum += static_cast<double>(payload.size());
            checksum += static_cast<double>(decoded->serverTick & 0xFFFFU);
            checksum += static_cast<double>(decoded->players.front().state.weapon.shotIndex & 0xFFFFU);
        }
        return checksum;
    });
}

[[nodiscard]] std::string renderJson(
    const BenchmarkOptions& options,
    const std::vector<BenchmarkResult>& results,
    bool suitePassed) {
    std::ostringstream json;
    json << std::fixed << std::setprecision(3);
    json << "{\n";
    json << "  \"schema\": \"nemisis.benchmark.v1\",\n";
    json << "  \"build_type\": \"" << NEMISIS_BENCHMARK_BUILD_TYPE << "\",\n";
    json << "  \"requested_iterations\": " << options.iterations << ",\n";
    json << "  \"gates_enforced\": " << (options.enforceGates ? "true" : "false") << ",\n";
    json << "  \"passed\": " << (suitePassed ? "true" : "false") << ",\n";
    json << "  \"benchmarks\": [\n";
    for (std::size_t index = 0; index < results.size(); ++index) {
        const auto& result = results[index];
        json << "    {\"name\": \"" << result.name << "\", "
             << "\"iterations\": " << result.iterations << ", "
             << "\"total_ns\": " << result.totalNanoseconds << ", "
             << "\"ns_per_iteration\": " << result.nanosecondsPerIteration << ", "
             << "\"operations_per_second\": " << result.operationsPerSecond << ", "
             << "\"checksum\": " << result.checksum << ", "
             << "\"gate_ns_per_iteration\": " << result.gateNanosecondsPerIteration << ", "
             << "\"workload_complete\": " << (result.workloadComplete ? "true" : "false") << ", "
             << "\"passed\": " << (result.passed ? "true" : "false") << "}";
        if (index + 1U != results.size()) {
            json << ',';
        }
        json << '\n';
    }
    json << "  ]\n";
    json << "}\n";
    return json.str();
}

[[nodiscard]] bool writeOutput(const std::filesystem::path& path, std::string_view contents) {
    if (path.empty()) {
        return true;
    }
    std::error_code error;
    if (!path.parent_path().empty()) {
        std::filesystem::create_directories(path.parent_path(), error);
        if (error) {
            return false;
        }
    }
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    output.write(contents.data(), static_cast<std::streamsize>(contents.size()));
    return output.good();
}

} // namespace

int main(int argc, char** argv) {
    const auto options = parseOptions(argc, argv);
    if (!options.has_value()) {
        std::cerr << "Usage: nemisis_benchmark_spine [--iterations <1..10000000>] [--output <path>] "
                     "[--enforce-gates]\n";
        return 2;
    }

    std::vector<BenchmarkResult> results;
    results.reserve(2);
    results.push_back(benchmarkMovement(options->iterations));
    results.push_back(benchmarkSnapshotRoundTrip(options->iterations));
    if (!results.back().workloadComplete) {
        std::cerr << "Snapshot benchmark failed its round-trip integrity check\n";
        return 3;
    }

    bool suitePassed = true;
    for (const auto& result : results) {
        suitePassed = suitePassed && result.passed;
    }
    const std::string json = renderJson(*options, results, suitePassed);
    if (!writeOutput(options->outputPath, json)) {
        std::cerr << "Failed to write benchmark JSON to " << options->outputPath.string() << '\n';
        return 4;
    }
    std::cout << json;
    if (options->enforceGates && !suitePassed) {
        std::cerr << "One or more Nemisis benchmark catastrophe gates failed\n";
        return 5;
    }
    return 0;
}
