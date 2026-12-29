#pragma once

#include "nemisis/dev/MovementTuning.hpp"
#include "nemisis/dev/RenderInspector.hpp"

#include "nemisis/dev/SurfaceWeather.hpp"
#include "nemisis/dev/SolarPreview.hpp"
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
    [[nodiscard]] bool previewEffects() const { return previewEffects_; }
    void setLocalMovement(const movement::MovementTuning* config) {
        preview_.setSource(config);
        if (!config) { leaveMovement(); inspector_.clear(); }
    }
    movement::MovementTuning localMovement(const movement::MovementTuning& config) const {
        return preview_.apply(config);
    }
    void appendPrecipitation(novacore::render::RenderFrameInfo& frame) const;
    void applySky(novacore::render::RenderFrameInfo& frame) { solar_.apply(frame); }
    [[nodiscard]] const novacore::render::DaylightSample* previewDaylight() const {
        return solar_.active() ? &solar_.current() : nullptr;
    }
    void apply(novacore::render::RenderFrameInfo& frame, const DevTargetRangeState* targets,
               const net::MatchFrame* privateMatch, unsigned localSlot);
    void draw(novacore::render::RenderFrameInfo& frame, const novacore::render::RenderBackendFrameStats& stats,
              bool mainMenu, bool canInspectActors) const;

private:
    enum Row { HitZones, Shader, Textures, ShadowMap, Lights, Fog, Bloom, Timings, Reset,
               Occlusion, Taa, Reflections, Bounce, HiZ, Compaction, MultiDraw, Culling, ResetRender, Count,
               Rain = Count, Snow, Dry, Follow, ClearDay, Mist, Rainstorm, Snowfall, Sunset, Night, Dusk, SkyPage, End };
    std::array<int, Count> values_{};
    int selected_ = 0;
    bool open_ = false;
    SurfaceWeather weather_;
    SolarPreview solar_;
    bool timeDrag_ = false, previewEffects_ = false;
    RenderInspector inspector_;
    MovementPreview preview_;
    int movementRow_ = -1;
    bool movementDrag_ = false;
    void leaveMovement() { movementRow_ = -1; movementDrag_ = false; }
    void updateMovement(const novacore::platform::InputActionMap& actions, ui::MenuPointerState pointer);
    void drawMovement(ui::UiCanvas& canvas) const;
    int skyRow_ = -1;
    void changeSky(int direction);
    void drawSky(ui::UiCanvas& canvas) const;
    std::optional<SurfaceLayer> drag_;
    bool updateWeatherPointer(ui::MenuPointerState pointer);
    void drawWeather(ui::UiCanvas& canvas) const;
    void change(int direction);
    void switchPage();
};
}
