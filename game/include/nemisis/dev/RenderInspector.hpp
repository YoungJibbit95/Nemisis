#pragma once

#include "nemisis/ui/GameMenu.hpp"
#include "nemisis/ui/UiCanvas.hpp"
#include "nemisis/input/InputBindings.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <optional>

namespace nemisis::dev {

// Session-only controls. Apply to a newly extracted frame, never to the map
// or the saved settings. A missing value follows the current scene.
class RenderInspector final {
    struct Field { const char* name; float min, max, step; };
    static constexpr std::array fields{
        Field{"Sky exposure",.05F,3.F,.05F}, Field{"Sun energy",0.F,8.F,.05F},
        Field{"Ambient",0.F,1.5F,.025F}, Field{"Colour saturation",0.F,2.F,.025F},
        Field{"Contrast",.5F,1.5F,.025F}, Field{"Specular",0.F,1.F,.025F},
        Field{"Contact opacity",0.F,1.F,.025F}, Field{"Shadow reach (m)",5.F,120.F,1.F}
    };
    static constexpr int reset = static_cast<int>(fields.size());
    static constexpr ui::UiRect row(int i) { return {850,155.F+44.F*i,384,40}; }
    std::array<std::optional<float>,fields.size()> overrides_{};
    std::array<float,fields.size()> scene_{};
    int cursor_ = 0;
    bool dragging_ = false;
    bool visible_ = false;
    bool stats_ = false;

    void set(int i, float v) {
        const auto& f = fields[i];
        overrides_[i] = std::clamp(f.min + std::round((v-f.min)/f.step)*f.step, f.min, f.max);
    }
public:
    bool visible() const { return visible_; }
    bool stats() const { return stats_; }
    void close() { visible_=false; dragging_=false; }
    void clear() { close(); overrides_={}; }
    void show(bool stats) { visible_=true; stats_=stats; dragging_=false; cursor_=0; }
    void release() { dragging_=false; }
    void apply(novacore::render::RenderFrameInfo& frame, bool open) {
        auto& light=frame.lighting;
        const std::array values{&frame.sky.exposure,&frame.sky.sunIntensity,&light.ambientIntensity,
            &light.saturation,&light.contrast,&light.specularIntensity,&light.contactShadowOpacity,
            &frame.directionalShadows.distance};
        static_assert(values.size()==fields.size());
        for (std::size_t i=0;i<values.size();++i) {
            scene_[i]=*values[i];
            if (overrides_[i]) *values[i]=*overrides_[i];
        }
        if (overrides_[6]) light.contactShadowsEnabled=*overrides_[6]>0.F;
        if (open && visible_ && stats_) frame.cpuTimingEnabled=frame.gpuTimingEnabled=true;
    }
    void update(const novacore::platform::InputActionMap& actions,ui::MenuPointerState p) {
        if (stats_) return;
        using namespace input::actions;
        const auto hit=[&](auto id){return actions.stateOrDefault(id).pressed;};
        if (!p.available || !std::isfinite(p.x) || !std::isfinite(p.y) ||
            !(p.primaryDown || p.primaryPressed || p.primaryReleased)) dragging_=false;
        else if (p.primaryPressed) {
            dragging_=false;
            for (int i=0;i<=reset;++i) {
                const auto r=row(i);
                if (p.x<r.x||p.x>=r.x+r.width||p.y<r.y||p.y>=r.y+r.height) continue;
                cursor_=i;
                if (i==reset) overrides_={};
                else if (p.x<1010) overrides_[i].reset();
                else dragging_=true;
                break;
            }
        }
        if (dragging_) {
            const auto& f=fields[cursor_];
            set(cursor_, f.min+(f.max-f.min)*std::clamp((p.x-1010.F)/205.F,0.F,1.F));
            dragging_=p.primaryDown;
            return;
        }
        if (hit(MenuUp)) cursor_=(cursor_+reset)%(reset+1);
        if (hit(MenuDown)) cursor_=(cursor_+1)%(reset+1);
        if (hit(MenuConfirm)) {
            if (cursor_==reset) overrides_={};
            else overrides_[cursor_].reset();
        }
        if (cursor_==reset) return;
        const int dir=static_cast<int>(hit(MenuRight))-static_cast<int>(hit(MenuLeft));
        if (dir) set(cursor_,overrides_[cursor_].value_or(scene_[cursor_])+dir*fields[cursor_].step);
    }
    void draw(ui::UiCanvas& c,const novacore::render::RenderBackendFrameStats& s) const {
        constexpr ui::UiColor dim{.12F,.14F,.14F,1},fg{.91F,.94F,.96F,1},accent{.76F,.98F,.125F,1};
        if (stats_) {
            int index=0;
            const auto metric=[&](const char* title,const char* fmt,auto... args) {
                char v[80];std::snprintf(v,sizeof(v),fmt,args...);
                const auto r=row(index++);
                c.roundedRect(r,3,dim);
                c.text(861,r.y+13,1.23F,fg,title); c.text(1025,r.y+13,1.22F,accent,v);
            };
            const auto& g=s.gpuTimings;
            const auto& cpu=s.cpuTimings;
            metric("World buffer","%u x %u  %s",s.worldRenderWidth,s.worldRenderHeight,s.linearHdrActive?"HDR":"SDR");
            if (g.submittedFrame) {
                metric("World / shadow","%.2f / %.2f ms",g.worldMs,g.shadowMs);
                metric("Post / UI","%.2f / %.2f ms",g.postMs,g.uiMs);
            } else {metric("GPU world","%s","Waiting for query");metric("Post / UI","%s","No sample");}
            if (cpu.measured) metric("Record / fence","%.2f / %.2f ms",cpu.recordMs,cpu.fenceWaitMs);
            else metric("CPU","%s","Waiting for sample");
            metric("Images / budget","%.0f / %.0f MiB",s.residentMaterialImageBytes/1048576.,s.materialImageBudgetBytes/1048576.);
            metric("Reduced / rejects","%zu / %zu",s.residentReducedMaterialImageCount,
                   static_cast<std::size_t>(s.materialImageBudgetRejectCount));
            metric("Calls / culled","%zu / %zu",s.completedGpuMeshCalls,s.completedGpuMeshOcclusionRejects);
            metric("AO / SSR / GI","%s / %s / %s",s.gtaoActive?"on":"off",s.screenReflectionsActive?"on":"off",s.indirectLightingActive?"on":"off");
            metric("TAA / history","%s / %s",s.temporalResolveActive?"on":"off",s.temporalHistoryValid?"valid":"empty");
            c.text(854,565,1.12F,fg,"Completed passes   /   CPU and GPU overlap");
            return;
        }
        for (int i=0;i<=reset;++i) {
            const auto r=row(i);
            c.roundedRect(r,3,dim);
            if (i==cursor_) c.rect({r.x,r.y+3,3,34},accent);
            if (i==reset) {c.text(863,r.y+13,1.3F,fg,"Restore lighting");break;}
            const auto& f=fields[i];
            const float v=overrides_[i].value_or(scene_[i]);
            char label[32];std::snprintf(label,sizeof(label),"%.3f %s",v,overrides_[i]?"edit":"scene");
            c.text(862,r.y+13,1.18F,fg,f.name);
            c.text(1010,r.y+4,1.14F,overrides_[i]?accent:fg,label);
            c.rect({1010,r.y+25,205,4},fg);
            const float t=std::clamp((v-f.min)/(f.max-f.min),0.F,1.F);
            c.rect({1007+t*205,r.y+20,7,14},accent);
        }
        c.text(854,566,1.12F,fg,"Drag track   /   Click label or Enter to reset");
    }
};
} // namespace nemisis::dev
