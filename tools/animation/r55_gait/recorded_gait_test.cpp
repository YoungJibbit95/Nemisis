#include "player/locomotion/RecordedGait.hpp"
#include "player/locomotion/DirectionalGaits.hpp"

#include <algorithm>
#include <array>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string_view>

namespace {
using nemisis::player::pose_detail::recordedGait;

[[nodiscard]] auto values(float phase) {
    const auto sample = recordedGait(phase);
    return std::array{sample.leftKneeDegrees, sample.rightKneeDegrees,
                      sample.leftContact, sample.rightContact, sample.pelvisLiftMeters,
                      sample.pelvisYawDegrees, sample.chestYawDegrees};
}

bool checkDirections() {
    using namespace nemisis::player::pose_detail;
    for (const auto* cycle : {&cycles::forwardRun, &cycles::backWalk, &cycles::backRun,
                             &cycles::leftWalk, &cycles::rightWalk, &cycles::leftRun, &cycles::rightRun}) {
        auto last = sampleGait(*cycle, 0.F);
        std::array<int, 2> strikes{};
        for (int i = 1; i <= 8192; ++i) {
            const auto s = sampleGait(*cycle, i / 8192.F);
            for (float v : {s.leftContact, s.rightContact})
                if (!(v >= 0.F && v <= 1.F)) return false;
            for (float v : {s.leftKneeDegrees, s.rightKneeDegrees})
                if (!(v >= 0.F && v < 150.F)) return false;
            if (!(std::abs(s.leftKneeDegrees - last.leftKneeDegrees) < 1.F &&
                  std::abs(s.rightKneeDegrees - last.rightKneeDegrees) < 1.F &&
                  std::abs(s.pelvisLiftMeters) < .15F &&
                  std::abs(s.chestYawDegrees) < 90.F && std::abs(s.pelvisYawDegrees) < 90.F))
                return false;
            strikes[0] += last.leftContact < .5F && s.leftContact >= .5F;
            strikes[1] += last.rightContact < .5F && s.rightContact >= .5F;
            last = s;
        }
        if (strikes != std::array{1, 1}) return false;
    }
    return true;
}

bool checkCycle() {
    constexpr auto inf = std::numeric_limits<float>::infinity();
    for (float phase : {1.0F, -1.0F, std::numeric_limits<float>::max(), inf, -inf,
                        std::numeric_limits<float>::quiet_NaN(), -std::numeric_limits<float>::min()}) {
        if (values(phase) != values(0)) {
            std::cerr << "invalid or wrapped phase " << phase << '\n';
            return false;
        }
    }

    constexpr int steps = 8192;
    constexpr std::array maxDelta{0.08F, 0.08F, 0.007F, 0.007F, 0.00004F, 0.012F, 0.01F};
    auto previous = values(0);
    int leftEdges = 0;
    int rightEdges = 0;
    for (int i = 1; i <= steps; ++i) {
        const float phase = static_cast<float>(i) / steps;
        const auto row = values(phase);
        const auto [leftKnee, rightKnee, left, right, lift, hips, chest] = row;
        if (row != values(phase - 1.0F) || row != values(phase + 1.0F) ||
            std::min(leftKnee, rightKnee) < 0 || std::max(leftKnee, rightKnee) > 65 ||
            std::min(left, right) < 0 || std::max(left, right) != 1 ||
            std::abs(lift) > 0.016F || std::abs(hips) > 5 || std::abs(chest) > 4) {
            std::cerr << "cycle bounds, support or periodicity at " << phase << '\n';
            return false;
        }
        for (std::size_t k = 0; k < row.size(); ++k) {
            if (!std::isfinite(row[k]) || std::abs(row[k] - previous[k]) > maxDelta[k]) {
                std::cerr << "discontinuity at " << phase << " channel " << k << '\n';
                return false;
            }
        }
        leftEdges += (left >= 0.5F) != (previous[2] >= 0.5F);
        rightEdges += (right >= 0.5F) != (previous[3] >= 0.5F);
        previous = row;
    }
    const auto left = recordedGait(0);
    const auto right = recordedGait(0.5F);
    return leftEdges == 2 && rightEdges == 2 &&
           left.leftContact > 0.5F && left.pelvisYawDegrees < -3 && left.chestYawDegrees > 1 &&
           right.rightContact > 0.5F && right.pelvisYawDegrees > 3 && right.chestYawDegrees < -1 &&
           recordedGait(0.175F).rightKneeDegrees > 64 && recordedGait(0.675F).leftKneeDegrees > 64;
}
} // namespace

int main(int argc, char** argv) {
    if (argc == 2 && std::string_view(argv[1]) == "--sample") {
        std::cout << std::setprecision(std::numeric_limits<float>::max_digits10);
        for (float phase = 0; std::cin >> phase;) {
            for (float value : values(phase)) {
                std::cout << value << ' ';
            }
            std::cout << '\n';
        }
        return std::cin.eof() ? 0 : 1;
    }
    if (!checkCycle() || !checkDirections()) {
        std::cerr << "Recorded gait regression\n";
        return 1;
    }
    std::cout << "Recorded gait passed 8192 steps, cyclic support and phase edge cases\n";
}
