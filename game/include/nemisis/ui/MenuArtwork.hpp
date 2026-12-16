#pragma once

#include "novacore/render/Renderer.hpp"
#include <array>
#include <filesystem>
#include <optional>
#include <string_view>

namespace nemisis::ui {
enum class MenuTab;

// Composites the normal menu art with its existing pixel-space controls.
class MenuArtwork final {
public:
    explicit MenuArtwork(const std::filesystem::path& directory);
    void submit(novacore::render::RenderFrameInfo& frame, int width, int height,
                std::optional<MenuTab> page, std::string_view weapon, bool aureliaLoading = false) const;
private:
    std::shared_ptr<const novacore::render::UiTexture> park_;
    std::array<std::shared_ptr<const novacore::render::UiTexture>, 4> portraits_;
};
}
