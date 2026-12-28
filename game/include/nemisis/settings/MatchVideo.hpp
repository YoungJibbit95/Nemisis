#pragma once

#include "nemisis/settings/GameSettings.hpp"

#include <array>
#include <optional>
#include <string_view>

namespace nemisis::settings {

// Capture the selected preset without modifying the persisted user profile.
// Native High is the RND165 reference. Ordinary High keeps its 80% target.
struct MatchVideo final {
    std::string_view name;
    GraphicsPreset preset;
    bool native = false;

    void apply(VideoSettings& video) const {
        applyGraphicsPreset(video, preset);
        if (native) video.hdrScalePercent = 100;
    }
};

[[nodiscard]] inline std::optional<MatchVideo> matchVideo(std::string_view name) {
    constexpr std::array choices{
        MatchVideo{"default", GraphicsPreset::Default},
        MatchVideo{"performance", GraphicsPreset::Performance},
        MatchVideo{"high", GraphicsPreset::High},
        MatchVideo{"high-native", GraphicsPreset::High, true},
        MatchVideo{"ultra", GraphicsPreset::Ultra},
    };
    for (const auto& choice : choices)
        if (choice.name == name) return choice;
    return std::nullopt;
}

} // namespace nemisis::settings
