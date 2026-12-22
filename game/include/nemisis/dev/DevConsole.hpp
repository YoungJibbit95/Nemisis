#pragma once

#include "nemisis/dev/SurfaceWeather.hpp"
#include "nemisis/ui/GameMenu.hpp"

#include <array>
#include <optional>

namespace nemisis::net { struct MatchFrame; }
namespace nemisis::ui { class UiCanvas; }
namespace nemisis::dev {
struct DevTargetRangeState;

class DevConsole final {
public:
    [[nodiscard]] bool update(const novacore::platform::InputActionMap& actions, ui::MenuPointerState pointer,
                              bool mainMenu);
    [[nodiscard]] bool isOpen() const { return open_; }
    [[nodiscard]] SurfaceLevels advanceWeather(double seconds, SurfaceLevels config, SurfaceStatus status);
    void apply(novacore::render::RenderFrameInfo& frame, const DevTargetRangeState* targets,
               const net::MatchFrame* privateMatch, unsigned localSlot) const;
    void draw(novacore::render::RenderFrameInfo& frame, const novacore::render::RenderBackendFrameStats& stats,
              bool mainMenu, bool canInspectActors) const;

private:
    enum Row { HitZones, Shader, Textures, ShadowMap, Lights, Fog, Bloom, Timings, Reset,
               Occlusion, Taa, Reflections, Bounce, HiZ, Compaction, MultiDraw, Culling, ResetRender, Count,
               Rain = Count, Snow, Dry, Follow, End };
    std::array<int, Count> values_{};
    int selected_ = 0;
    bool open_ = false;
    SurfaceWeather weather_;
    std::optional<SurfaceLayer> drag_;
    bool updateWeatherPointer(ui::MenuPointerState pointer);
    void drawWeather(ui::UiCanvas& canvas) const;
    void change(int direction);
    void switchPage();
};
}
