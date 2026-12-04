#pragma once

#include <array>
#include <string_view>

namespace nemisis::ui {

struct ShowcaseViewport {
    std::string_view argument;
    int width;
    int height;
};

inline constexpr std::array showcaseViewports{
    ShowcaseViewport{"1280x720", 1280, 720},
    ShowcaseViewport{"1920x1080", 1920, 1080},
    ShowcaseViewport{"2560x1440", 2560, 1440},
    ShowcaseViewport{"3440x1440", 3440, 1440},
    ShowcaseViewport{"3840x2160", 3840, 2160}
};

} // namespace nemisis::ui
