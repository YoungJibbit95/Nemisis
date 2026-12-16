#include "nemisis/ui/MenuArtwork.hpp"
#include "UiTga.hpp"
#include "nemisis/ui/MenuLayout.hpp"
#include "nemisis/ui/GameMenu.hpp"

#include "novacore/core/Log.hpp"
#include <algorithm>
#include <cmath>

namespace nemisis::ui {
namespace {
using namespace novacore::render;
using Vec2 = std::array<float, 2>;
using Tint = std::array<std::uint8_t, 4>;

void quad(UiDrawData& ui, Vec2 a, Vec2 b, Vec2 c, Vec2 d, Tint ink, Vec2 uv0={0,0}, Vec2 uv1={1,1}) {
    const auto base = static_cast<std::uint32_t>(ui.vertices.size());
    ui.vertices.insert(ui.vertices.end(), {{a,uv0,ink}, {b,{uv1[0],uv0[1]},ink},
                                          {c,uv1,ink}, {d,{uv0[0],uv1[1]},ink}});
    ui.indices.insert(ui.indices.end(), {base, base+1, base+2, base, base+2, base+3});
}

void rectangle(UiDrawData& ui, float x, float y, float w, float h, Tint ink,
               Vec2 uv0={0,0}, Vec2 uv1={1,1}) {
    quad(ui,{x,y},{x+w,y},{x+w,y+h},{x,y+h},ink,uv0,uv1);
}
}

MenuArtwork::MenuArtwork(const std::filesystem::path& directory) {
    park_ = loadUiTga(directory / "aurelia_park.tga");
    for (std::size_t i=0; i<portraits_.size(); ++i)
        portraits_[i] = loadUiTga(directory / "armory" / (std::string(kArmoryWeapons[i]) + ".tga"));
}

void MenuArtwork::submit(RenderFrameInfo& frame, int width, int height, std::optional<MenuTab> page, std::string_view weapon, bool aureliaLoading) const {
    if (width < 1 || height < 1) return;
    auto& ui = frame.ui;
    const float w = ui.width = static_cast<float>(width), h = ui.height = static_cast<float>(height);
    const auto finish = [&](std::uint32_t first, std::shared_ptr<const UiTexture> image={}) {
        const auto count = static_cast<std::uint32_t>(ui.indices.size()) - first;
        if (count) ui.commands.push_back({first,count,{0,0,w,h},std::move(image)});
    };
    const float scale = std::min(w/1280, h/720);
    const float x = (w-1280*scale)*.5F, y = (h-720*scale)*.5F;
    const auto picture=[&](UiRect rect,const std::shared_ptr<const UiTexture>& texture) {
        if(!texture) return;
        const auto first=static_cast<std::uint32_t>(ui.indices.size());
        rectangle(ui,x+rect.x*scale,y+rect.y*scale,rect.width*scale,rect.height*scale,{255,255,255,255});
        finish(first,texture);
    };
    if (aureliaLoading && park_) {
        // A 16:9 in-game capture, with the inspection overlay outside the panorama.
        const auto first = static_cast<std::uint32_t>(ui.indices.size());
        rectangle(ui, x + 70 * scale, y + 132 * scale, 721 * scale, 298 * scale,
            {255,255,255,255}, {0.F,.08F}, {1.F,.815F});
        finish(first, park_);
    }
    if (aureliaLoading || page!=MenuTab::Loadout) return;
    const auto it=std::ranges::find(kArmoryWeapons,weapon);
    if (it!=kArmoryWeapons.end()) picture(kArmoryHero,portraits_[it-kArmoryWeapons.begin()]);
    for (std::size_t i=0;i<portraits_.size();++i) {
        const auto card=armoryCard(i);
        picture({card.x+(card.width-94)/2,card.y+1,94,47},portraits_[i]);
    }
}
}
