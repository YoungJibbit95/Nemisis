#include "nemisis/ui/InterfaceFont.hpp"

#include <ft2build.h>
#include FT_FREETYPE_H

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace nemisis::ui {
namespace {
constexpr int atlasWidth = 1024;

struct FontSource {
    FT_Library library{};
    FT_Face face{};
    ~FontSource() {
        if (face)
            FT_Done_Face(face);
        if (library)
            FT_Done_FreeType(library);
    }
};
} // namespace

InterfaceFont::InterfaceFont(const std::filesystem::path &fontFile)
    : atlas_(std::make_shared<novacore::render::UiTexture>()) {
    atlas_->width = atlasWidth;
    int x = 1;
    int y = 1;
    int rowHeight = 0;
    const auto rasterize = [&](const std::filesystem::path &file, Face &face) {
        FontSource source;
        if (FT_Init_FreeType(&source.library) ||
            FT_New_Face(source.library, file.string().c_str(), 0, &source.face) ||
            FT_Set_Pixel_Sizes(source.face, 0, face.pixels)) {
            throw std::runtime_error("Cannot load interface font: " + file.string());
        }
        for (int i = 0; i < static_cast<int>(face.glyphs.size()); ++i) {
            if (FT_Load_Char(source.face, 32 + i, FT_LOAD_RENDER))
                throw std::runtime_error("Cannot rasterize interface glyph: " + file.string());
            const auto &g = *source.face->glyph;
            const int w = static_cast<int>(g.bitmap.width);
            const int h = static_cast<int>(g.bitmap.rows);
            if (w + 2 > atlasWidth || (w && g.bitmap.pixel_mode != FT_PIXEL_MODE_GRAY))
                throw std::runtime_error("Unsupported interface glyph bitmap: " + file.string());
            if (x + w + 1 > atlasWidth) {
                x = 1;
                y += rowHeight + 2;
                rowHeight = 0;
            }
            rowHeight = std::max(rowHeight, h);
            const auto rows = static_cast<unsigned>(y + rowHeight + 1);
            if (rows > atlas_->height) {
                atlas_->height = rows;
                atlas_->rgba.resize(atlasWidth * rows * 4);
            }
            for (int row = 0; row < h; ++row) {
                for (int col = 0; col < w; ++col) {
                    const auto coverage = g.bitmap.buffer[row * g.bitmap.pitch + col];
                    const auto offset = ((y + row) * atlasWidth + x + col) * 4;
                    std::fill_n(atlas_->rgba.data() + offset, 4, coverage);
                }
            }
            face.glyphs[i] = {static_cast<float>(g.bitmap_left), static_cast<float>(g.bitmap_top),
                static_cast<float>(w), static_cast<float>(h), static_cast<float>(g.advance.x) / 64.0F,
                float(x) / atlasWidth, float(y), float(x + w) / atlasWidth, float(y + h)};
            x += w + 2;
        }
    };
    rasterize(fontFile, gameplay_);
    rasterize(fontFile.parent_path() / "BarlowSemiCondensed-SemiBold.ttf", menuBody_);
    rasterize(fontFile.parent_path() / "ChakraPetch-BoldItalic.ttf", menuTitle_);
    // Vertical UVs are finalized once all three faces occupy the same texture.
    for (auto *face : {&gameplay_, &menuBody_, &menuTitle_})
        for (auto &glyph : face->glyphs) {
            glyph.v0 /= static_cast<float>(atlas_->height);
            glyph.v1 /= static_cast<float>(atlas_->height);
        }
}

void InterfaceFont::submit(novacore::render::RenderFrameInfo &frame, int width, int height, bool menuTypography) const {
    if (frame.debugTexts.empty() || width <= 0 || height <= 0)
        return;
    auto &ui = frame.ui;
    ui.width = static_cast<float>(width);
    ui.height = static_cast<float>(height);
    const auto firstIndex = static_cast<std::uint32_t>(ui.indices.size());
    const float viewportScale = std::min(ui.width / 1280.0F, ui.height / 720.0F);
    for (const auto &label : frame.debugTexts) {
        const bool headline = menuTypography && label.scale >= 3.0F * viewportScale;
        const auto &face = headline ? menuTitle_ : (menuTypography ? menuBody_ : gameplay_);
        // The existing layout specifies its text size as the scale of a seven-pixel cap.
        const float scale = label.scale * 10.5F / face.pixels;
        float x = label.x;
        float baseline = label.y + face.glyphs['H' - 32].top * scale;
        std::array<std::uint8_t, 4> tint{};
        for (int k = 0; k < 4; ++k) {
            const float value = k == 3 ? label.color[3] : label.color[k] * label.color[3];
            tint[k] = static_cast<std::uint8_t>(std::lround(std::clamp(value, 0.0F, 1.0F) * 255.0F));
        }
        for (unsigned char c : label.text) {
            if (c == '\n') {
                x = label.x;
                baseline += face.pixels * scale;
                continue;
            }
            if ((c & 0xC0) == 0x80)
                continue; // one fallback glyph per unsupported UTF-8 codepoint
            const auto &g = face.glyphs[(c >= 32 && c <= 126 ? c : '?') - 32];
            if (g.width > 0) {
                const float x0 = x + g.left * scale, x1 = x0 + g.width * scale;
                const float y0 = baseline - g.top * scale, y1 = y0 + g.height * scale;
                const auto base = static_cast<std::uint32_t>(ui.vertices.size());
                ui.vertices.insert(ui.vertices.end(), {{{x0, y0}, {g.u0, g.v0}, tint},
                                                       {{x1, y0}, {g.u1, g.v0}, tint},
                                                       {{x1, y1}, {g.u1, g.v1}, tint},
                                                       {{x0, y1}, {g.u0, g.v1}, tint}});
                ui.indices.insert(ui.indices.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
            }
            x += g.advance * scale;
        }
    }
    const auto count = static_cast<std::uint32_t>(ui.indices.size()) - firstIndex;
    if (count)
        ui.commands.push_back({firstIndex, count, {0.0F, 0.0F, ui.width, ui.height}, atlas_});
    frame.debugTexts.clear();
}
} // namespace nemisis::ui
