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
constexpr UiRect launcher{1030, 660, 212, 38};
constexpr UiRect closeButton{1185, 80, 45, 28};
constexpr float rowTop = 155, rowHeight = 40, rowStep = 44;
constexpr std::array names{"Hit volumes", "Mesh shader", "Material textures", "Shadow map", "Local lights",
                           "Height fog", "Bloom", "GPU pass times", "Restore scene settings"};
constexpr std::array<std::array<const char*,5>,9> values{{
    {"Off","On"}, {"Lit","World normals","Base colour"}, {"Scene","On","Off"},
    {"Scene","Off","512","1024","2048"}, {"Scene","Off"}, {"Scene","Off"}, {"Scene","Off"},
    {"Off","On"}, {"Reset"}
}};
constexpr std::array counts{2,3,3,5,2,2,2,2,1};

bool inside(ui::MenuPointerState p, UiRect r) {
    return p.available && p.x >= r.x && p.x < r.x+r.width && p.y >= r.y && p.y < r.y+r.height;
}
UiRect rowBounds(int row) { return {panel.x+14, rowTop+row*rowStep, panel.width-28, rowHeight}; }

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

void DevConsole::change(int direction) {
    if (selected_ == Reset) { values_.fill(0); return; }
#ifndef NOVACORE_RENDER_HAS_DEBUG_VIEW
    if (selected_ == Shader) return;
#endif
    const int count = counts[selected_];
    values_[selected_] = (values_[selected_] + count + direction) % count;
}

bool DevConsole::update(const novacore::platform::InputActionMap& actions, ui::MenuPointerState pointer, bool mainMenu) {
    const auto pressed = [&](std::string_view id) { return actions.stateOrDefault(id).pressed; };
    using namespace input::actions;
    if (pressed(input::actions::DevConsole) || (!open_ && mainMenu && inside(pointer,launcher) && pointer.primaryPressed)) {
        open_ = !open_;
        return true;
    }
    if (!open_) return false;
    if (pressed(MenuBack) || (inside(pointer,closeButton) && pointer.primaryPressed)) {
        open_ = false;
        return true;
    }
    if (pressed(MenuUp)) selected_ = (selected_ + Count - 1) % Count;
    if (pressed(MenuDown)) selected_ = (selected_ + 1) % Count;
    if (pressed(MenuLeft)) change(-1);
    else if (pressed(MenuRight) || pressed(MenuConfirm)) change(1);
    if (pointer.primaryPressed) {
        for (int row = 0; row < Count; ++row) {
            if (inside(pointer,rowBounds(row))) {
                selected_ = row;
                change(1);
                break;
            }
        }
    }
    return true;
}

void DevConsole::apply(novacore::render::RenderFrameInfo& frame, const DevTargetRangeState* targets,
                       const net::MatchFrame* match, unsigned localSlot) const {
    if (values_[Textures]) {
        frame.materialTexturesEnabled = values_[Textures] == 1;
        if (!frame.materialTexturesEnabled) frame.skyEnvironmentReflectionsEnabled = false;
    }
    if (values_[ShadowMap]) {
        frame.directionalShadows.enabled = values_[ShadowMap] != 1;
        if (frame.directionalShadows.enabled) frame.directionalShadows.resolution = 512U << (values_[ShadowMap]-2);
    }
    if (values_[Lights]) frame.lighting.pointLightCount = 0;
    if (values_[Fog]) frame.lighting.heightFog.density = 0;
    if (values_[Bloom]) frame.bloomStrength = 0;
    if (values_[Timings]) frame.gpuTimingEnabled = true;
#ifdef NOVACORE_RENDER_HAS_DEBUG_VIEW
    using novacore::render::RenderDebugView;
    constexpr std::array modes{RenderDebugView::Lit, RenderDebugView::WorldNormals, RenderDebugView::BaseColor};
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

void DevConsole::draw(novacore::render::RenderFrameInfo& frame, const novacore::render::RenderBackendFrameStats& stats,
                      bool mainMenu, bool canInspectActors) const {
    if (!open_ && !mainMenu) return;
    const auto firstRect = frame.debugRects.size(), firstLine = frame.debugLines.size(), firstText = frame.debugTexts.size();
    ui::UiCanvas canvas;
    canvas.beginFrame();
    constexpr ui::UiColor surface{.074F,.055F,.108F,.97F};
    constexpr ui::UiColor recessed{.105F,.085F,.146F,.96F};
    constexpr ui::UiColor border{.35F,.29F,.43F,.94F};
    constexpr ui::UiColor active{.245F,.143F,.36F,.99F};
    constexpr ui::UiColor iris{.78F,.57F,1.F,1.F};
    constexpr ui::UiColor ink{.96F,.94F,1.F,1.F};
    constexpr ui::UiColor muted{.78F,.74F,.84F,1.F};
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
        canvas.text(panel.x+20,panel.y+63,1.13F,muted,"Up / Down   Select     Enter   Change");
        for (int row = 0; row < Count; ++row) {
            const char* value = values[row][values_[row]];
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
            } else if (row == Reset) {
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
            canvas.text(valueX+8,r.y+15,1.15F,focus ? iris : muted,value);
        }
        const float footer = panel.y+panel.height-42;
        canvas.rect({panel.x+15,footer-5,panel.width-30,1},border);
        if (values_[Timings]) {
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
            canvas.text(panel.x+18,footer+9,1.20F,muted,"F2 / Esc   Close");
        }
    }
    canvas.appendToRenderFrame(frame);
    ui::fitInterfaceCanvas(frame,stats,firstRect,firstLine,firstText);
}

} // namespace nemisis::dev
