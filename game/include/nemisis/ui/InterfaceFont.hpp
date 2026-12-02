#pragma once

#include "novacore/render/Renderer.hpp"

#include <array>
#include <filesystem>
#include <memory>

namespace nemisis::ui {

// One atlas draw for the labels produced by the normal menu and gameplay HUD.
class InterfaceFont final {
  public:
    explicit InterfaceFont(const std::filesystem::path &fontFile);
    void submit(novacore::render::RenderFrameInfo &frame, int width, int height, bool menuTypography = false) const;

  private:
    struct Glyph {
        float left{}, top{}, width{}, height{}, advance{};
        float u0{}, v0{}, u1{}, v1{};
    };
    struct Face {
        std::array<Glyph, 95> glyphs{};
        int pixels;
    };
    Face gameplay_{{}, 36};
    Face menuBody_{{}, 40};
    Face menuTitle_{{}, 96};
    std::shared_ptr<novacore::render::UiTexture> atlas_;
};

} // namespace nemisis::ui
