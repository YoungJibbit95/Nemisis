#include "nemisis/ui/MenuArtwork.hpp"
#include "nemisis/ui/MenuLayout.hpp"
#include "nemisis/ui/GameMenu.hpp"

#include "novacore/core/Log.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>

namespace nemisis::ui {
namespace {
using namespace novacore::render;
using Vec2 = std::array<float, 2>;
using Tint = std::array<std::uint8_t, 4>;


std::shared_ptr<const UiTexture> loadArt(const std::filesystem::path& path) {
    // All menu images are authored as uncompressed 24/32-bit true-colour TGA.
    std::ifstream input(path, std::ios::binary);
    std::array<unsigned char,18> h{};
    if (!input.read(reinterpret_cast<char*>(h.data()), h.size())) return {};
    const unsigned w = h[12] | (h[13] << 8), height = h[14] | (h[15] << 8);
    if (h[1] || h[2] != 2 || !w || !height || w > 4096 || height > 4096 ||
        (h[16] != 24 && h[16] != 32) || (h[17] & 0xD0)) return {};
    const unsigned channels = h[16] / 8;
    input.seekg(h[0], std::ios::cur);
    auto image = std::make_shared<UiTexture>();
    image->width = w;
    image->height = height;
    image->rgba.resize(w * height * 4);
    std::vector<unsigned char> row(w * channels);
    for (unsigned y = 0; y < height; ++y) {
        if (!input.read(reinterpret_cast<char*>(row.data()), static_cast<std::streamsize>(row.size()))) return {};
        const unsigned outputY = (h[17] & 32) ? y : height - y - 1;
        for (unsigned x = 0; x < w; ++x) {
            const auto* src = row.data() + x * channels;
            auto* dst = image->rgba.data() + 4 * (outputY * w + x);
            const unsigned alpha = channels == 4 ? src[3] : 255;
            for (unsigned c = 0; c < 3; ++c) dst[c] = (src[2-c] * alpha + 127) / 255;
            dst[3] = static_cast<std::uint8_t>(alpha);
        }
    }
    return image;
}

Tint tint(std::array<float,4> color) {
    Tint result{};
    for (int c=0; c<4; ++c) {
        const float value = c == 3 ? color[3] : color[c] * color[3];
        result[c] = static_cast<std::uint8_t>(std::lround(255 * std::clamp(value, 0.0F, 1.0F)));
    }
    return result;
}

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
    operatorPortrait_=loadArt(directory / "field_operator.tga");
    hangar_ = loadArt(directory / "orbital_hangar.tga");
    if (!hangar_) novacore::core::logWarning("ui", "Cannot read the orbital hangar backdrop");
    for (std::size_t i=0; i<portraits_.size(); ++i)
        portraits_[i] = loadArt(directory / "armory" / (std::string(kArmoryWeapons[i]) + ".tga"));
}

void MenuArtwork::submit(RenderFrameInfo& frame, int width, int height, std::optional<MenuTab> page, std::string_view weapon) const {
    if (!hangar_ || width < 1 || height < 1) return;
    auto& ui = frame.ui;
    const float w = ui.width = static_cast<float>(width), h = ui.height = static_cast<float>(height);
    const auto finish = [&](std::uint32_t first, std::shared_ptr<const UiTexture> image={}) {
        const auto count = static_cast<std::uint32_t>(ui.indices.size()) - first;
        if (count) ui.commands.push_back({first,count,{0,0,w,h},std::move(image)});
    };
    auto first = static_cast<std::uint32_t>(ui.indices.size());
    const float cover = std::max(w / hangar_->width, h / hangar_->height);
    const float u = w / (2 * cover * hangar_->width), v = h / (2 * cover * hangar_->height);
    rectangle(ui,0,0,w,h,{255,255,255,255},{.5F-u,.5F-v},{.5F+u,.5F+v});
    finish(first, hangar_);
    first = static_cast<std::uint32_t>(ui.indices.size());
    for (const auto& r : frame.debugRects) rectangle(ui,r.x,r.y,r.width,r.height,tint(r.color));
    for (const auto& line : frame.debugLines) {
        const float dx=line.x1-line.x0, dy=line.y1-line.y0, length=std::hypot(dx,dy);
        if (length < .01F) continue;
        const float nx=-.5F*dy/length, ny=.5F*dx/length;
        quad(ui,{line.x0+nx,line.y0+ny},{line.x1+nx,line.y1+ny},
                {line.x1-nx,line.y1-ny},{line.x0-nx,line.y0-ny},tint(line.color));
    }
    finish(first);
    frame.debugRects.clear();
    frame.debugLines.clear();
    const float scale = std::min(w/1280, h/720);
    const float x = (w-1280*scale)*.5F, y = (h-720*scale)*.5F;
    const auto picture=[&](UiRect rect,const std::shared_ptr<const UiTexture>& texture) {
        if(!texture) return;
        first=static_cast<std::uint32_t>(ui.indices.size());
        rectangle(ui,x+rect.x*scale,y+rect.y*scale,rect.width*scale,rect.height*scale,{255,255,255,255});
        finish(first,texture);
    };
    if (page) picture({981,19,37,37},operatorPortrait_);
    if (page==MenuTab::Character) picture({64,259,267,267},operatorPortrait_);
    if (page!=MenuTab::Loadout) return;
    const auto it=std::ranges::find(kArmoryWeapons,weapon);
    if (it!=kArmoryWeapons.end()) picture(kArmoryHero,portraits_[it-kArmoryWeapons.begin()]);
    for (std::size_t i=0;i<portraits_.size();++i) {
        const auto card=armoryCard(i);
        picture({card.x+(card.width-94)/2,card.y+1,94,47},portraits_[i]);
    }
}
}
