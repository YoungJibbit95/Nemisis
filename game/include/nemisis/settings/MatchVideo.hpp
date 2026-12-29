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
        // Keep geometry, texture filtering, native temporal reconstruction
        // and sun shadows identical to High Native. Budget secondary rays
        // separately from the visibility-critical raster path.
        if (name == "competitive") {
            video.ssrEnabled = false;
            video.indirectLightEnabled = false;
            video.pipelinedMaterialUploads = true;
        }
    }
};

[[nodiscard]] inline std::optional<MatchVideo> matchVideo(std::string_view name) {
    constexpr std::array choices{
        MatchVideo{"default", GraphicsPreset::Default},
        MatchVideo{"economy", GraphicsPreset::Economy},
        MatchVideo{"performance", GraphicsPreset::Performance},
        MatchVideo{"high", GraphicsPreset::High},
        MatchVideo{"high-native", GraphicsPreset::High, true},
        MatchVideo{"competitive", GraphicsPreset::High, true},
        MatchVideo{"ultra", GraphicsPreset::Ultra},
        MatchVideo{"cinematic", GraphicsPreset::Cinematic},
    };
    for (const auto& choice : choices)
        if (choice.name == name) return choice;
    return std::nullopt;
}

} // namespace nemisis::settings
