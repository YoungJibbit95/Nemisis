#pragma once

#include "nemisis/ui/UiCanvas.hpp"

#include <cstddef>
#include <utility>
#include <string>
#include <string_view>

namespace nemisis::ui {

// Only show completed steps that have been observed locally. No synthetic ETA
// or percentage. The ordinary lobby takes over after the first ready frame.
inline void drawMatchLoading(UiCanvas& hud, std::string_view map, std::size_t queued,
                             unsigned prepared, unsigned others, float textScale) {
    constexpr UiColor lime{.76F, .98F, .12F, 1};
    constexpr UiColor ink{.97F, .98F, .95F, 1};
    constexpr UiColor muted{.64F, .73F, .74F, 1};
    constexpr UiColor track{.16F, .22F, .24F, 1};
    const bool connecting = map.empty();
    const unsigned step = connecting ? 0 : queued ? 1 : 2;
    const auto heading = connecting ? std::string("CONNECTING") :
        queued ? std::string("LOADING WORLD") :
        prepared < others ? std::string("PREPARING OPERATORS") : std::string("FINISHING LOAD");
    std::string detail = connecting ? "SERVER" : std::string(map);
    if (!connecting) {
        for (auto& ch : detail) {
            if (ch >= 'a' && ch <= 'z') ch = static_cast<char>(ch - 'a' + 'A');
            else if (ch == '-') ch = ' ';
        }
        if (queued) detail += "   /   " + std::to_string(queued) + " QUEUED";
        else if (others) detail += "   /   " + std::to_string(prepared) + " OF " + std::to_string(others);
    }
    const float top = connecting ? 304.F : 504.F;
    hud.rect({416, top, 448, 106}, {.022F, .034F, .041F, .96F});
    hud.rect({416, top, 3, 106}, lime);
    hud.text(438, top + 16, 1.15F, lime, "NEMISIS");
    const auto right = [&](float y, std::string label) {
        const auto size = UiCanvas::measureText(label, 1.15F);
        hud.text(842.F - size.width * textScale, y, 1.15F, muted, std::move(label));
    };
    right(top + 16, std::move(detail));
    hud.text(438, top + 43, 1.82F, ink, heading);
    right(top + 46, "0" + std::to_string(step + 1U) + " / 03");
    for (unsigned i = 0; i < 3; ++i)
        hud.rect({438 + 136.F * i, top + 85, 132, 3}, i <= step ? lime : track);
}

} // namespace nemisis::ui
