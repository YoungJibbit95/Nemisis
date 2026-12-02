#pragma once

#include "nemisis/ui/UiCanvas.hpp"
#include <array>
#include <string_view>

namespace nemisis::ui {
inline constexpr std::array<std::string_view,4> kArmoryWeapons{"ar_01","smg_01","sidearm_01","shotgun_01"};
inline constexpr UiRect kArmoryHero{353,285,545,272.5F};

constexpr UiRect armoryCard(std::size_t index) {
    return {343+static_cast<float>(index)*223,583,214,65};
}
}
