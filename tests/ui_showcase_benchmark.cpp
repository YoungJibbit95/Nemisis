#include "nemisis/input/InputBindings.hpp"
#include "nemisis/ui/UiShowcase.hpp"
#include "nemisis/ui/ShowcaseViewports.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <utility>

namespace {
using Clock = std::chrono::steady_clock;
constexpr int warmupFrames = 60;
constexpr int measuredFrames = 300;
using Samples = std::array<double, measuredFrames>;

std::pair<int,int> tabCenter(const nemisis::ui::UiShowcase& showcase, const char* id) {
    const auto box = showcase.bounds(id);
    if (box[2] <= 0 || box[3] <= 0)
        throw std::runtime_error("Missing benchmark tab");
    const auto x = static_cast<int>(box[0] + box[2] * 0.5F);
    const auto y = static_cast<int>(box[1] + box[3] * 0.5F);
    return {x, y};
}

void printPercentiles(const char* stage, Samples& samples) {
    std::ranges::sort(samples);
    for (const int percent : {50, 95, 99}) {
        const auto rank = (samples.size() * percent + 99) / 100;
        std::cout << ' ' << stage << "_p" << percent << "_ms=" << samples[rank - 1];
    }
}

void measure(int width, int height, bool switchTabs) {
    nemisis::ui::UiShowcase showcase;
    showcase.initialize();
    novacore::platform::InputSnapshot input;
    auto actions = nemisis::input::createDefaultActionMap();
    novacore::render::UiDrawData draw;
    Samples updates{}, extractions{}, totals{};
    std::size_t maxCommands{}, maxVertices{}, maxTextureBytes{};
    constexpr std::array tabs{"tab-type", "tab-input", "tab-components"};
    constexpr std::array markers{"metric-wide", "quality", "click-test"};
    for (int frame = 0; frame < warmupFrames + measuredFrames; ++frame) {
        const bool switching = switchTabs && frame > 0 && frame % 10 == 0;
        std::size_t tab = 0;
        std::pair<int,int> point{};
        if (switching) {
            tab = (frame / 10 - 1) % tabs.size();
            point = tabCenter(showcase, tabs[tab]);
        }
        const auto start = Clock::now();
        if (switching) {
            showcase.pointer(point.first, point.second, true);
            showcase.pointer(point.first, point.second, false);
        }
        actions.update(input);
        showcase.update(1.0 / 60.0, input, actions, width, height);
        showcase.render(draw);
        const double total = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
        if (switching && (showcase.focusId() != tabs[tab] || showcase.bounds(markers[tab])[2] <= 0))
            throw std::runtime_error("Selected tab did not expose its controls");
        if (frame < warmupFrames) continue;
        const auto stats = showcase.stats();
        if (stats.warningCount || draw.commands.empty() || !draw.valid() || !stats.textureBytes)
            throw std::runtime_error("Gallery did not produce a valid textured UI frame");
        const auto sample = frame - warmupFrames;
        updates[sample] = stats.updateMilliseconds;
        extractions[sample] = stats.renderMilliseconds;
        totals[sample] = total;
        maxCommands = std::max(maxCommands, stats.drawCalls);
        maxVertices = std::max(maxVertices, stats.vertices);
        maxTextureBytes = std::max(maxTextureBytes, stats.textureBytes);
    }
    std::cout << std::fixed << std::setprecision(4) << "UI_BENCH scenario="
              << (switchTabs ? "tab_cycle" : "idle") << " size=" << width << 'x' << height
              << " warmup=" << warmupFrames << " samples=" << measuredFrames;
    printPercentiles("update", updates);
    printPercentiles("extract", extractions);
    printPercentiles("total", totals);
    std::cout << " max_commands=" << maxCommands << " max_vertices=" << maxVertices
              << " max_atlas_bytes=" << maxTextureBytes << '\n';
}
}

void runUiShowcaseBenchmark() {
    for (const auto& viewport : nemisis::ui::showcaseViewports) {
        measure(viewport.width, viewport.height, false);
        measure(viewport.width, viewport.height, true);
    }
}
