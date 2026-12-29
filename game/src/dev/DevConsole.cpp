#include "nemisis/dev/DevConsole.hpp"

#include "nemisis/dev/DevTargetRange.hpp"
#include "nemisis/input/InputBindings.hpp"
#include "nemisis/net/FacilityMatch.hpp"
#include "nemisis/ui/UiCanvas.hpp"

#include <cmath>
#include <cstdio>
#include <numbers>

namespace nemisis::dev {
namespace {
using namespace novacore;
using ui::UiRect;
constexpr UiRect panel{836, 66, 412, 535};
constexpr UiRect launcher{1080, 668, 150, 38};
#ifdef NOVACORE_RENDER_HAS_SURFACE_WEATHER
constexpr bool weatherAvailable = true;
constexpr UiRect sceneTab{850, 121, 102, 28}, renderTab{956, 121, 160, 28};
#else
constexpr bool weatherAvailable = false;
constexpr UiRect sceneTab{850, 121, 190, 28}, renderTab{1044, 121, 190, 28};
#endif
constexpr UiRect weatherTab{1120, 121, 114, 28};
constexpr UiRect lightTab{684,114,144,40}, statsTab{684,162,144,40};
constexpr UiRect movementButton{684, 66, 144, 40};
constexpr UiRect movementRow(int index) { return {850, 157.F + index*49.F, 384, 45}; }
constexpr float movementLeft = 865, movementWidth = 354;
constexpr UiRect skyButton{850, 502, 289, 40};
constexpr UiRect skyRow(int index) { return {850, 161.F + index*44.F,384,40}; }
constexpr UiRect rainRow{850, 161, 384, 88}, snowRow{850, 257, 384, 88};
constexpr UiRect dryRow{850, 361, 99, 40}, configRow{850, 407, 99, 40};
constexpr std::array looks{"Clear", "Mist", "Rain", "Snow", "Sunset", "Night", "Dusk"};
constexpr UiRect lookRow(int i) {
    if (i == 6) return {1143, 502, 91, 40};
    return {953.F + 95 * (i % 3), 361.F + 46 * (i / 3), 91, 40};
}
constexpr UiRect clockTrack{858, 552, 368, 34};
constexpr float trackLeft = 910, trackWidth = 264;
constexpr ui::UiColor surface{.043F,.055F,.057F,.965F};
constexpr ui::UiColor recessed{.12F,.14F,.14F,.96F};
constexpr ui::UiColor border{.285F,.318F,.31F,.88F};
constexpr ui::UiColor active{.186F,.235F,.093F,.99F};
constexpr ui::UiColor iris{.76F,.98F,.125F,1.F};
constexpr ui::UiColor ink{.97F,.98F,.956F,1.F};
constexpr ui::UiColor muted{.76F,.79F,.79F,1.F};
constexpr UiRect closeButton{1185, 80, 45, 28};
constexpr float rowTop = 155, rowHeight = 40, rowStep = 44;
constexpr std::array names{"Hit volumes", "Mesh shader", "Material textures", "Shadow map", "Local lights",
                           "Height fog", "Bloom", "GPU pass times", "Restore scene settings",
    "GTAO", "Temporal AA", "Screen reflections", "Indirect light", "Hi-Z visibility",
    "GPU compaction", "Multi-draw", "Frustum culling", "Restore scene settings"};
constexpr std::array<std::array<const char*,6>,18> values{{
    {"Off","On"}, {"Lit","World normals","Base colour","Roughness","Metallic","Material AO"}, {"Scene","On","Off"},
    {"Scene","Off","512","1024","2048"}, {"Scene","Off"}, {"Scene","Off","Light","Dense"},
    {"Scene","Off","Soft","Strong"}, {"Off","On"}, {"Reset"},
    {"Scene","Off","Low","High"},{"Scene","Off","On"},{"Scene","Off","Low","High"},{"Scene","Off","Low","High"},
    {"Scene","Off","On"},{"Scene","Off","On"},{"Scene","Off","On"},{"Scene","Off","On"},{"Reset"}
}};
#ifdef NOVACORE_RENDER_HAS_PBR_INSPECTION
constexpr int shaderCount=6;
#else
constexpr int shaderCount=3;
#endif
constexpr std::array counts{2,shaderCount,3,5,2,4,4,2,1, 4,3,4,4,3,3,3,3,1};
constexpr int pageSize = 9;

bool inside(ui::MenuPointerState p, UiRect r) {
    return p.available && p.x >= r.x && p.x < r.x+r.width && p.y >= r.y && p.y < r.y+r.height;
}
UiRect rowBounds(int row) { return {panel.x+14, rowTop+(row%pageSize)*rowStep, panel.width-28, rowHeight}; }

void humanoidLines(render::RenderFrameInfo& frame, math::Vec3 feet, float yawDegrees, float height) {
    const float yaw = yawDegrees * std::numbers::pi_v<float> / 180.0F;
    const float c = std::cos(yaw), s = std::sin(yaw);
    for (const auto& zone : humanoidHitZones) {
        std::array<math::Vec3,8> corners;
        for (unsigned i = 0; i < 8; ++i) {
            const auto p = zone.center + math::Vec3{(i&1) ? zone.half.x : -zone.half.x,
                (i&2) ? zone.half.y : -zone.half.y, (i&4) ? zone.half.z : -zone.half.z};
            corners[i] = feet + math::Vec3{c*p.x+s*p.z, p.y*height, -s*p.x+c*p.z};
        }
        const auto color = zone.type == player::DamageZone::Head ? ui::UiColor{1,.67F,.14F,1}
            : zone.type == player::DamageZone::Body ? ui::UiColor{.12F,1,.92F,1} : ui::UiColor{.49F,.7F,1,1};
        for (unsigned i = 0; i < 8; ++i) {
            for (unsigned edge : {1U,2U,4U}) {
                if (!(i & edge)) frame.worldLines.push_back({corners[i],corners[i|edge],color});
            }
        }
    }
}

void targetLines(render::RenderFrameInfo& frame, const DebugTargetState& target) {
    if (target.eliminated) return;
    if (target.humanoidHitZones) {
        humanoidLines(frame,target.position - math::Vec3{0,1.65F,0},0,1);
        return;
    }
    constexpr unsigned segments = 24;
    for (unsigned axis = 0; axis < 3; ++axis) {
        const auto point = [&](unsigned segment) {
            const float angle = segment * (2 * std::numbers::pi_v<float> / segments);
            const float a = target.radiusMeters*std::cos(angle), b = target.radiusMeters*std::sin(angle);
            return target.position + (axis == 0 ? math::Vec3{0,a,b} : axis == 1 ? math::Vec3{a,0,b} : math::Vec3{a,b,0});
        };
        for (unsigned i = 0; i < segments; ++i) {
            frame.worldLines.push_back({point(i),point(i+1),{.12F,1,.92F,1}});
        }
    }
}
}

void DevConsole::switchPage() {
    skyRow_ = -1;
    drag_.reset();
    timeDrag_=false;
    if (inspector_.visible()) {
        if (!inspector_.stats()) inspector_.show(true);
        else { inspector_.close(); selected_ = HitZones; }
    } else if (movementRow_ >= 0) {
        leaveMovement();
        inspector_.show(false);
    } else if (preview_.enabled() && selected_ >= (weatherAvailable ? Rain : Occlusion)) {
        movementRow_ = 0;
    } else if (selected_ < Occlusion) selected_ += pageSize;
    else if (selected_ < Rain) selected_ = weatherAvailable ? Rain : selected_ - pageSize;
    else selected_ = HitZones;
}

void DevConsole::change(int direction) {
    static_assert(Count == 2 * pageSize && Count == counts.size() && Count == names.size());
    if (selected_ == Reset || selected_ == ResetRender) {
        values_.fill(0);
        inspector_.clear();
        weather_.followConfig();
        solar_.restore();
        previewEffects_ = false;
        return;
    }
    if (selected_ == SkyPage) {
        timeDrag_ = false;
        skyRow_ = SolarPreview::Mode;
        return;
    }
    if (selected_ >= Rain) {
        if (selected_ == Dry || selected_ == Follow) {
            solar_.restore();
            previewEffects_ = false;
            if (selected_ == Dry) weather_.dry();
            else weather_.followConfig();
        } else if (selected_ >= ClearDay && selected_ <= Dusk) {
            weather_.followConfig();
            solar_.preset(selected_ - ClearDay);
            previewEffects_ = true;
        } else {
            previewEffects_ = true;
            weather_.step(selected_ == Rain ? SurfaceLayer::Rain : SurfaceLayer::Snow, direction);
        }
        return;
    }
#ifndef NOVACORE_RENDER_HAS_DEBUG_VIEW
    if (selected_ == Shader) return;
#endif
    const int count = counts[selected_];
    values_[selected_] = (values_[selected_] + count + direction) % count;
}

SurfaceLevels DevConsole::advanceWeather(double seconds, SurfaceLevels config, SurfaceStatus status) {
    if (!weatherAvailable) return {};
    if (status == SurfaceStatus::Live && values_[Textures] == 2)
        status = SurfaceStatus::MaterialsOff;
    return weather_.advance(seconds, solar_.advance(seconds, config, status), status);
}

// Surface sliders change accumulated water and snow independently of falling
// precipitation. A front owns the air, including an explicit dry "After rain".
void DevConsole::appendPrecipitation(novacore::render::RenderFrameInfo& frame) const {
#if defined(NOVACORE_RENDER_HAS_PRECIPITATION)
    if (!solar_.active() || !frame.camera3D.enabled) return;
    const auto& state = solar_.current().weather;
    if (!(state.precipitation > 0.F)) return;
    using Kind = novacore::render::RenderAtmosphericEffectKind;
    const bool snow = state.snow > state.wetness;
    frame.atmosphericEffects.push_back({
        .kind = snow ? Kind::Snow : Kind::Rain, .position = frame.camera3D.position,
        .halfExtents = {6.F, 4.F, 6.F}, .intensity = state.precipitation,
        .seconds = solar_.seconds(), .seed = 0x51c4u});
#else
    (void)frame;
#endif
}

bool DevConsole::updateWeatherPointer(ui::MenuPointerState p) {
    if (!p.available || !std::isfinite(p.x) || !std::isfinite(p.y) ||
        (!p.primaryDown && !p.primaryPressed && !p.primaryReleased)) {
        drag_.reset();
        return false;
    }
    if (p.primaryPressed) {
        for (int i = 0; i < static_cast<int>(looks.size()); ++i) {
            if (inside(p, lookRow(i))) {
                drag_.reset();
                selected_ = ClearDay + i;
                change(1);
                return true;
            }
        }
        drag_.reset();
        if (inside(p, skyButton)) {
            selected_ = SkyPage;
            change(1);
            return true;
        }
        if (inside(p, dryRow) || inside(p, configRow)) {
            selected_ = inside(p, dryRow) ? Dry : Follow;
            change(1);
            return true;
        }
        if (inside(p, rainRow) || inside(p, snowRow)) {
            const bool rain = inside(p, rainRow);
            selected_ = rain ? Rain : Snow;
            const auto row = rain ? rainRow : snowRow;
            if (p.y < row.y + 35) return true;
            if (p.x < trackLeft - 12) change(-1);
            else if (p.x > trackLeft + trackWidth + 12) change(1);
            else drag_ = rain ? SurfaceLayer::Rain : SurfaceLayer::Snow;
            if (!drag_) return true;
        }
    }
    if (!drag_) return false;
    const float fraction = std::clamp((p.x - trackLeft) / trackWidth, 0.F, 1.F);
    previewEffects_ = true;
    weather_.set(*drag_, std::round(fraction * 100.F) / 100.F);
    if (!p.primaryDown) drag_.reset();
    return true;
}

bool DevConsole::update(const novacore::platform::InputActionMap& actions, ui::MenuPointerState pointer, bool mainMenu) {
    const auto pressed = [&](std::string_view id) { return actions.stateOrDefault(id).pressed; };
    using namespace input::actions;
    if (pressed(input::actions::DevConsole) || (!open_ && mainMenu && inside(pointer,launcher) && pointer.primaryPressed)) {
        open_ = !open_;
        movementDrag_ = timeDrag_ = false;
        inspector_.release();
        drag_.reset();
        return true;
    }
    if (!open_) return false;
    if (pressed(MenuBack) || (inside(pointer,closeButton) && pointer.primaryPressed)) {
        open_ = false;
        movementDrag_ = timeDrag_ = false;
        inspector_.release();
        drag_.reset();
        return true;
    }
    if (pressed(DebugNextPage)) switchPage();
    if (pointer.primaryPressed && (inside(pointer, sceneTab) || inside(pointer, renderTab) ||
                                   (weatherAvailable && inside(pointer, weatherTab)))) {
        drag_.reset();
        skyRow_ = -1;
        inspector_.close();
        timeDrag_=false;
        leaveMovement();
        selected_ = inside(pointer, sceneTab) ? HitZones : inside(pointer, renderTab) ? Occlusion : Rain;
        return true;
    }
    if (preview_.enabled() && pointer.primaryPressed && (inside(pointer,lightTab) || inside(pointer,statsTab))) {
        leaveMovement();
        drag_.reset(); timeDrag_=false; skyRow_=-1;
        inspector_.show(inside(pointer,statsTab));
        return true;
    }
    if (preview_.enabled() && pointer.primaryPressed && inside(pointer, movementButton)) {
        inspector_.close();
        timeDrag_=false;
        drag_.reset();
        skyRow_ = -1;
        movementRow_ = 0;
        movementDrag_ = false;
        return true;
    }
    if (inspector_.visible()) { inspector_.update(actions,pointer); return true; }
    if (movementRow_ >= 0) {
        updateMovement(actions, pointer);
        return true;
    }
    if (skyRow_ >= 0) {
        if (pointer.primaryPressed) timeDrag_ = inside(pointer, clockTrack);
        if (!pointer.available || !std::isfinite(pointer.x) ||
            !(pointer.primaryPressed || pointer.primaryDown || pointer.primaryReleased)) timeDrag_ = false;
        if (timeDrag_) {
            const float fraction = std::clamp((pointer.x - clockTrack.x) / clockTrack.width, 0.F, 1.F);
            previewEffects_ = true;
            solar_.seek(static_cast<int>(std::lround(95 * fraction)));
            skyRow_ = SolarPreview::Time;
            timeDrag_ = pointer.primaryDown;
            return true;
        }
        if (pressed(MenuUp)) skyRow_ = (skyRow_ + SolarPreview::Count - 1) % SolarPreview::Count;
        if (pressed(MenuDown)) skyRow_ = (skyRow_ + 1) % SolarPreview::Count;
        if (pointer.primaryPressed) {
            for (int i = 0; i < SolarPreview::Count; ++i) {
                if (inside(pointer, skyRow(i))) {
                    skyRow_ = i;
                    changeSky(pointer.x < 1050 ? -1 : 1);
                    break;
                }
            }
        } else if (pressed(MenuLeft)) changeSky(-1);
        else if (pressed(MenuRight) || pressed(MenuConfirm)) changeSky(1);
        return true;
    }
    if (selected_ >= Rain && updateWeatherPointer(pointer)) return true;
    constexpr int rowCount = weatherAvailable ? End : Count;
    if (pressed(MenuUp)) selected_ = (selected_ + rowCount - 1) % rowCount;
    if (pressed(MenuDown)) selected_ = (selected_ + 1) % rowCount;
    if (pressed(MenuLeft)) change(-1);
    else if (pressed(MenuRight) || pressed(MenuConfirm)) change(1);
    if (pointer.primaryPressed && selected_ < Rain) {
        const int from = selected_ / pageSize * pageSize;
        for (int row = from; row < from + pageSize; ++row) {
            if (inside(pointer,rowBounds(row))) {
                selected_ = row;
                change(pointer.x >= 1109 && pointer.x < 1130 ? -1 : 1);
                break;
            }
        }
    }
    return true;
}

void DevConsole::apply(novacore::render::RenderFrameInfo& frame, const DevTargetRangeState* targets,
                       const net::MatchFrame* match, unsigned localSlot) {
    if (values_[Textures]) {
        frame.materialTexturesEnabled = values_[Textures] == 1;
        if (!frame.materialTexturesEnabled) frame.skyEnvironmentReflectionsEnabled = false;
    }
    if (values_[ShadowMap]) {
        frame.directionalShadows.enabled = values_[ShadowMap] != 1;
        if (frame.directionalShadows.enabled) frame.directionalShadows.resolution = 512U << (values_[ShadowMap]-2);
    }
    if (values_[Lights]) frame.lighting.pointLightCount = 0;
    if (values_[Fog]) frame.lighting.heightFog.density =
        values_[Fog]==1 ? 0.F : values_[Fog]==2 ? .009F : .035F;
    if (values_[Bloom]) frame.bloomStrength=values_[Bloom]==1 ? 0.F : values_[Bloom]==2 ? .2F : .75F;
    if (values_[Timings]) frame.gpuTimingEnabled=frame.cpuTimingEnabled=true;
    if (values_[Occlusion]) frame.gtaoStrength=values_[Occlusion]==1 ? 0.F : values_[Occlusion]==2 ? .3F : .95F;
    if (values_[Taa]) frame.temporalResolve=values_[Taa]==2;
    if (values_[Reflections]) frame.screenReflectionStrength=
        values_[Reflections]==1 ? 0.F : values_[Reflections]==2 ? .35F : 1.F;
    if (values_[Bounce]) frame.indirectLightingStrength=values_[Bounce]==1 ? 0.F : values_[Bounce]==2 ? .3F : 1.F;
    if (values_[Culling]) frame.worldBoxFrustumCulling=frame.worldMeshFrustumCulling=values_[Culling]==2;
    if (values_[HiZ]) frame.gpuMeshHiZ=values_[HiZ]==2;
    if (values_[Compaction]) frame.gpuMeshCompaction=values_[Compaction]==2;
    if (values_[MultiDraw]) frame.gpuMeshMultiDraw=values_[MultiDraw]==2;
    if (values_[Compaction]==2 && !values_[MultiDraw]) frame.gpuMeshMultiDraw=true;
    if (values_[HiZ]==2 || values_[Compaction]==2 || values_[MultiDraw]==2) frame.gpuDrivenMeshes=true;
    if (!frame.gpuMeshMultiDraw) frame.gpuMeshCompaction=false;
    if (!frame.worldMeshFrustumCulling) frame.gpuMeshHiZ=false;
    inspector_.apply(frame,open_);
#ifdef NOVACORE_RENDER_HAS_DEBUG_VIEW
    using novacore::render::RenderDebugView;
    constexpr std::array modes{RenderDebugView::Lit, RenderDebugView::WorldNormals, RenderDebugView::BaseColor
#ifdef NOVACORE_RENDER_HAS_PBR_INSPECTION
        ,RenderDebugView::Roughness,RenderDebugView::Metallic,RenderDebugView::Occlusion
#endif
    };
    frame.debugView = modes[values_[Shader]];
#endif
    if (!values_[HitZones]) return;
    if (match) {
        for (unsigned i = 0; i < match->rules.teamSize * 2; ++i) {
            const auto& actor = match->players[i];
            if (i == localSlot || actor.health.eliminated) continue;
            humanoidLines(frame,actor.movement.position,actor.view.yawDegrees,hitZoneHeightScale(actor.movement.crouchFraction));
        }
    } else if (targets) {
        for (const auto& lane : targets->lanes) targetLines(frame,lane.target);
    }
}

void DevConsole::updateMovement(const novacore::platform::InputActionMap& actions, ui::MenuPointerState p) {
    constexpr int reset = MovementPreview::count;
    using namespace input::actions;
    const auto pressed = [&](std::string_view id) { return actions.stateOrDefault(id).pressed; };
    if (!p.available || !std::isfinite(p.x) || !std::isfinite(p.y) ||
        (!p.primaryPressed && !p.primaryDown && !p.primaryReleased)) {
        movementDrag_ = false;
    } else if (p.primaryPressed) {
        movementDrag_ = false;
        for (int i = 0; i <= reset; ++i) {
            if (!inside(p, movementRow(i))) continue;
            movementRow_ = i;
            if (i == reset) preview_.reset();
            else movementDrag_ = p.y >= movementRow(i).y + 21;
            break;
        }
    }
    if (movementDrag_) {
        preview_.setFraction(movementRow_, (p.x - movementLeft) / movementWidth);
        if (!p.primaryDown) movementDrag_ = false;
        return;
    }
    if (pressed(MenuUp)) movementRow_ = (movementRow_ + reset) % (reset + 1);
    if (pressed(MenuDown)) movementRow_ = (movementRow_ + 1) % (reset + 1);
    if (movementRow_ == reset) {
        if (pressed(MenuConfirm)) preview_.reset();
    } else if (pressed(MenuLeft)) preview_.nudge(movementRow_, -1);
    else if (pressed(MenuRight) || pressed(MenuConfirm)) preview_.nudge(movementRow_, 1);
}

void DevConsole::drawMovement(ui::UiCanvas& canvas) const {
    for (int i = 0; i <= MovementPreview::count; ++i) {
        const auto row = movementRow(i);
        const bool focus = i == movementRow_;
        canvas.roundedRect(row, 4, focus ? active : recessed);
        if (i == MovementPreview::count) {
            canvas.text(row.x + 14, row.y + 16, 1.30F, focus ? iris : ink, "Reset movement to config");
            break;
        }
        const float value = preview_.value(i);
        char number[24];
        std::snprintf(number, sizeof(number), "%.2f", value);
        canvas.text(row.x + 14, row.y + 7, 1.25F, ink, MovementPreview::sliders[i].name);
        canvas.text(1150, row.y + 7, 1.25F, preview_.edited(i) ? iris : muted, number);
        const float length = preview_.fraction(i, value) * movementWidth;
        canvas.rect({movementLeft, row.y + 31, movementWidth, 4}, surface);
        if (length > 0) canvas.rect({movementLeft, row.y + 31, length, 4}, focus ? iris : muted);
        canvas.rect({movementLeft + preview_.marker(i)*movementWidth - 1, row.y + 27, 2, 12}, ink);
        canvas.roundedRect({movementLeft + length - 5, row.y + 26, 10, 14}, 3, iris);
    }
    canvas.text(853, 558, 1.10F, ink, "Local session only    /    White mark = config");
    canvas.text(853, 577, 1.10F, muted, "Drag or use arrows    /    Tab changes page");
}

void DevConsole::changeSky(int direction) {
    if (skyRow_ == SolarPreview::Surfaces) {
        skyRow_ = -1;
        selected_ = Rain;
        return;
    }
    if (skyRow_ == SolarPreview::Restore || skyRow_ == SolarPreview::Front) weather_.followConfig();
    solar_.adjust(skyRow_, direction);
    previewEffects_ = solar_.enabled();
}

void DevConsole::drawSky(ui::UiCanvas& canvas) const {
    char time[12], rate[24], duration[24];
    std::snprintf(time, sizeof(time), "%02d:%02d", solar_.minutes() / 60, solar_.minutes() % 60);
    std::snprintf(rate, sizeof(rate), "%d min/day", solar_.speed() / 60);
    std::snprintf(duration, sizeof(duration), "%d sec", solar_.blend());
    const std::array<const char*, SolarPreview::Count> labels{
        "Lighting", "Local solar time", "Day length", "Weather front", "Next transition",
        "Preview clock", "Reset sky & layers", "Surface controls"};
    const std::array<const char*, SolarPreview::Count> values{
        solar_.enabled() ? "Solar" : "Authored", time, solar_.speed() ? rate : "Fixed sun", solar_.front(),
        solar_.blend() ? duration : "Cut", solar_.paused() ? "Frozen" : "Running", "Restore", "Back"};
    for (int i = 0; i < SolarPreview::Count; ++i) {
        const UiRect row = skyRow(i);
        const bool selected = i == skyRow_;
        canvas.roundedRect(row, 5, selected ? active : recessed);
        canvas.text(row.x + 12, row.y + 13, 1.30F, ink, labels[i]);
        if (i < SolarPreview::Restore) canvas.text(1029, row.y + 13, 1.26F, muted, "<");
        canvas.text(1060, row.y + 13, 1.28F, selected ? iris : ink, values[i]);
        canvas.text(1208, row.y + 13, 1.26F, muted, ">");
    }
    const auto& sample = solar_.current();
    char report[56];
    std::snprintf(report, sizeof(report), "Sun %+.1f deg    Cloud %.0f%%    Haze %.0f%%",
        sample.elevationDegrees, sample.weather.cloudCover * 100.F, sample.weather.haze * 100.F);
    canvas.text(856, 531, 1.18F, solar_.active() ? iris : muted,
        solar_.active() ? report : solar_.enabled() ? "Preview requires local map and effects" : "Using authored sky");
    canvas.rect({858, 556, 368, 6}, recessed);
    const float x = 858 + 368 * std::min(1.F, solar_.minutes() / 1425.F);
    if (x > 858) canvas.rect({858, 556, x - 858, 6}, iris);
    canvas.rect({x - 3, 551, 6, 16}, ink);
    canvas.text(858, 574, 1.15F, muted, "00:00");
    canvas.text(999, 574, 1.15F, ink, "Drag time");
    canvas.text(1180, 574, 1.15F, muted, "23:45");
}

void DevConsole::drawWeather(ui::UiCanvas& canvas) const {
    if (skyRow_ >= 0) {
        drawSky(canvas);
        return;
    }
    const auto slider = [&](UiRect r, SurfaceLayer layer, int index, const char* label, ui::UiColor tint) {
        const bool focused = selected_ == index;
        const float target = weather_.target(layer), current = weather_.current(layer);
        canvas.roundedRect(r, 3, focused ? active : recessed);
        if (focused) canvas.rect({r.x, r.y + 4, 2, r.height - 8}, iris);
        canvas.text(r.x + 14, r.y + 12, 1.55F, ink, label);
        canvas.text(r.x + 151, r.y + 15, 1.12F, muted, weather_.overridden(layer) ? "MANUAL" : solar_.active() ? "SKY" : "CONFIG");
        char readout[32];
        std::snprintf(readout, sizeof(readout), "SET %3ld%%", std::lround(100.F * target));
        canvas.text(r.x + 270, r.y + 12, 1.55F, focused ? iris : ink, readout);
        const float cy = r.y + 56;
        for (const float cx : {r.x + 27, r.x + r.width - 27}) {
            canvas.roundedRect({cx - 17, cy - 15, 34, 30}, 3, surface);
            canvas.rect({cx - 6, cy - 1, 12, 2}, ink);
        }
        canvas.rect({r.x + r.width - 28, cy - 6, 2, 12}, ink);
        canvas.rect({trackLeft, cy - 4, trackWidth, 8}, surface);
        if (current > 0) canvas.rect({trackLeft, cy - 4, trackWidth * current, 8}, tint);
        canvas.rect({trackLeft + trackWidth * target - 2, cy - 9, 4, 18}, focused ? iris : ink);
        std::snprintf(readout, sizeof(readout), "LIVE %3ld%%", std::lround(100.F * current));
        canvas.text(trackLeft, r.y + 70, 1.08F, tint, readout);
    };
    slider(rainRow, SurfaceLayer::Rain, Rain, "Rain film", {.44F,.86F,1.F,1.F});
    slider(snowRow, SurfaceLayer::Snow, Snow, "Snow cover", ink);
    const auto button = [&](UiRect r, int index, const char* label, const char* hint) {
        const bool focused = selected_ == index;
        canvas.roundedRect(r, 3, focused ? active : recessed);
        if (focused) canvas.rect({r.x, r.y + 4, 2, r.height - 8}, iris);
        canvas.text(r.x + 14, r.y + 13, 1.42F, ink, label);
        canvas.text(r.x + r.width - 107, r.y + 15, 1.15F, focused ? iris : muted, hint);
    };
    const auto chip = [&](UiRect r, int index, const char* text) {
        const bool focused = selected_ == index;
        canvas.roundedRect(r, 4, focused ? active : recessed);
        canvas.text(r.x + 12, r.y + 13, 1.35F, focused ? iris : ink, text);
    };
    chip(dryRow, Dry, "Dry");
    chip(configRow, Follow, "Restore");
    for (int i = 0; i < static_cast<int>(looks.size()); ++i)
        chip(lookRow(i), ClearDay + i, looks[i]);
    const char* status = "";
    switch (weather_.status()) {
    case SurfaceStatus::Live: status = "Outdoor surfaces active"; break;
    case SurfaceStatus::LocalMapRequired: status = "Load a local map"; break;
    case SurfaceStatus::Match: status = "Unavailable in matches"; break;
    case SurfaceStatus::EffectsOff: status = "FX off / pick a preset to preview"; break;
    case SurfaceStatus::MaterialsOff: status = "Material textures disabled"; break;
    case SurfaceStatus::NoReceivers: status = "Sky + air / no exposed surfaces"; break;
    }
    const bool live = weather_.status() == SurfaceStatus::Live;
    canvas.rect({856, 472, 6, 12}, live ? iris : ui::UiColor{1.F,.64F,.24F,1.F});
    canvas.text(872, 471, 1.38F, ink, status);
    button(skyButton, SkyPage, "Sky & daylight", solar_.enabled() ? solar_.front() : "OPEN");
    canvas.rect({851, 554, 382, 1}, border);
    canvas.text(856, 568, 1.16F, muted, previewEffects_ ? "Local FX preview   /   Restore to exit" : "Presets set sky + layers   /   Local only");
}

void DevConsole::draw(novacore::render::RenderFrameInfo& frame, const novacore::render::RenderBackendFrameStats& stats,
                      bool mainMenu, bool canInspectActors) const {
    if (!open_ && !mainMenu) return;
    const auto firstRect = frame.debugRects.size(), firstLine = frame.debugLines.size(), firstText = frame.debugTexts.size();
    ui::UiCanvas canvas;
    canvas.beginFrame();
    if (!open_) {
        const float x = launcher.x + launcher.width - 137.F, y = launcher.y + 8.F;
        canvas.roundedRect({x, y, 137, 23}, 3, surface);
        canvas.rect({x + 5, y + 3, 25, 17}, recessed);
        canvas.text(x + 9, y + 5, 1.15F, iris, "F2");
        canvas.text(x + 37, y + 5, 1.2F, muted, "Dev tools");
    } else {
        canvas.panel(panel,{.fill=surface, .border=border, .accent=iris, .radius=5});
        canvas.rect({panel.x+12,panel.y,89,2},iris);
        canvas.roundedRect({panel.x+16,panel.y+15,31,26},3,active);
        canvas.line(panel.x+24,panel.y+22,panel.x+30,panel.y+27,ink);
        canvas.line(panel.x+30,panel.y+27,panel.x+24,panel.y+32,ink);
        canvas.line(panel.x+31,panel.y+32,panel.x+38,panel.y+32,ink);
        canvas.text(panel.x+57,panel.y+17,1.95F,ink,"Developer tools");
        canvas.roundedRect(closeButton,3,recessed);
        canvas.text(closeButton.x+9,closeButton.y+8,1.22F,muted,"Esc");
        canvas.line(panel.x+15,panel.y+50,panel.x+panel.width-15,panel.y+50,border);
        const bool tuning = movementRow_ >= 0 || inspector_.visible();
        if (preview_.enabled()) {
            const auto tab = [&](UiRect r, bool on, const char* name) {
                canvas.roundedRect(r,4,on ? active : surface);
                canvas.text(r.x+12,r.y+13,1.25F,on ? iris : ink,name);
            };
            tab(movementButton,movementRow_>=0,"MOVEMENT");
            tab(lightTab,inspector_.visible() && !inspector_.stats(),"LIGHTING");
            tab(statsTab,inspector_.visible() && inspector_.stats(),"FRAME STATS");
        }
        const bool weather = !tuning && selected_ >= Rain;
        const bool second = !tuning && selected_ >= Occlusion && !weather;
        canvas.rect(sceneTab, second || weather || tuning ? recessed : active);
        canvas.rect(renderTab, second ? active : recessed);
        canvas.text(sceneTab.x+15, sceneTab.y+8, 1.28F, second || weather || tuning ? muted : iris, "SCENE");
        canvas.text(renderTab.x+15, renderTab.y+8, 1.28F, second ? iris : muted, "RENDER PIPELINE");
        if (weatherAvailable) {
            canvas.rect(weatherTab, weather ? active : recessed);
            canvas.text(weatherTab.x+15, weatherTab.y+8, 1.28F, weather ? iris : muted, "WEATHER");
        }
        if (weather || tuning) {
            if (inspector_.visible()) inspector_.draw(canvas,stats);
            else if (tuning) drawMovement(canvas);
            else drawWeather(canvas);
            canvas.appendToRenderFrame(frame);
            ui::fitInterfaceCanvas(frame,stats,firstRect,firstLine,firstText);
            return;
        }
        const int from = second ? Occlusion : HitZones;
        for (int row = from; row < from + pageSize; ++row) {
            const char* value = values[row][values_[row]];
            if (!values_[row]) {
                if (row == Occlusion) value = stats.gtaoActive ? "Scene / on" : "Scene / off";
                if (row == Taa) value = stats.temporalResolveActive ? "Scene / on" : "Scene / off";
                if (row == Reflections) value = stats.screenReflectionsActive ? "Scene / on" : "Scene / off";
                if (row == Bounce) value = stats.indirectLightingActive ? "Scene / on" : "Scene / off";
            }
            if (!stats.linearHdrActive && values_[row]>=2 && (row==Taa || row==Reflections || row==Bounce))
                value="Needs HDR";
            if ((row==Compaction && values_[MultiDraw]==1) || (row==HiZ && values_[Culling]==1))
                value="Blocked";
            if (row == HitZones && !canInspectActors) value = "Range / private";
#ifndef NOVACORE_RENDER_HAS_DEBUG_VIEW
            if (row == Shader) value = "Lit only";
#endif
            const auto r = rowBounds(row);
            const bool focus = row == selected_;
            const auto glyph = focus ? ink : iris;
            canvas.roundedRect(r,3,focus ? active : recessed);
            if (focus) {
                canvas.rect({r.x,r.y+4,2,r.height-8},iris);
                canvas.line(r.x+5,r.y,r.x+r.width-5,r.y,iris);
            }
            const float x = r.x+11, y = r.y+14;
            if (row == HitZones) {
                canvas.line(x,y,x+12,y,glyph);
                canvas.line(x,y,x,y+12,glyph);
                canvas.line(x+12,y,x+12,y+12,glyph);
                canvas.line(x,y+12,x+12,y+12,glyph);
                canvas.rect({x+4,y+4,4,4},glyph);
            } else if (row == Shader || row == Textures) {
                canvas.line(x,y+6,x+6,y,glyph);
                canvas.line(x+6,y,x+12,y+6,glyph);
                canvas.line(x+12,y+6,x+6,y+12,glyph);
                canvas.line(x+6,y+12,x,y+6,glyph);
                canvas.line(x,y+6,x+12,y+6,glyph);
            } else if (row == Timings) {
                canvas.rect({x,y+8,3,4},glyph);
                canvas.rect({x+5,y+4,3,8},glyph);
                canvas.rect({x+10,y,3,12},glyph);
            } else if (row == Reset || row == ResetRender) {
                canvas.line(x,y+5,x+11,y+5,glyph);
                canvas.line(x,y+5,x+4,y+1,glyph);
                canvas.line(x,y+5,x+4,y+9,glyph);
                canvas.line(x+11,y+5,x+11,y+11,glyph);
            } else {
                canvas.line(x,y+3,x+13,y+3,glyph);
                canvas.line(x,y+9,x+13,y+9,glyph);
                canvas.rect({x+3,y+1,3,5},glyph);
                canvas.rect({x+8,y+7,3,5},glyph);
            }
            canvas.text(r.x+34,r.y+13,1.42F,ink,names[row]);
            const float valueX = r.x+r.width-125;
            canvas.roundedRect({valueX,r.y+8,116,24},2,surface);
            if (counts[row]>1) canvas.text(valueX+4,r.y+15,1.06F,muted,"<");
            canvas.text(valueX+21,r.y+15,1.04F,focus ? iris : muted,value);
        }
        const float footer = panel.y+panel.height-42;
        canvas.rect({panel.x+15,footer-5,panel.width-30,1},border);
        if (second) {
            char draws[96];
            std::snprintf(draws, sizeof(draws), "GPU calls %zu    compact %zu    Hi-Z rejects %zu",
                stats.completedGpuMeshCalls, stats.completedGpuMeshCompactedDraws, stats.completedGpuMeshOcclusionRejects);
            canvas.text(panel.x+18,footer+2,1.08F,ink,draws);
            canvas.text(panel.x+18,footer+17,1.05F,muted,"Temporary overrides    /    Tab changes page");
        } else if (values_[Timings]) {
            if (stats.gpuTimings.submittedFrame) {
                char world[32], shadow[32];
                std::snprintf(world,sizeof(world),"%.2f ms",stats.gpuTimings.worldMs);
                std::snprintf(shadow,sizeof(shadow),"%.2f ms",stats.gpuTimings.shadowMs);
                canvas.text(panel.x+18,footer+2,1.08F,muted,"GPU WORLD");
                canvas.text(panel.x+18,footer+15,1.45F,ink,world);
                canvas.text(panel.x+201,footer+2,1.08F,muted,"SHADOW MAP");
                canvas.text(panel.x+201,footer+15,1.45F,ink,shadow);
            } else {
                canvas.text(panel.x+18,footer+9,1.20F,iris,"Waiting for GPU timings");
            }
        } else {
            canvas.text(panel.x+18,footer+9,1.20F,muted,"Tab   Page      Enter   Change      Esc   Close");
        }
    }
    canvas.appendToRenderFrame(frame);
    ui::fitInterfaceCanvas(frame,stats,firstRect,firstLine,firstText);
}

} // namespace nemisis::dev
