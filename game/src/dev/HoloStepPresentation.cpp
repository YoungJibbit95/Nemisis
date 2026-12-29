#include "nemisis/dev/HoloStepPresentation.hpp"
#include "nemisis/movement/MovementTuning.hpp"
#include "novacore/render/Renderer.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

namespace nemisis::dev {
namespace {
using Vec = novacore::math::Vec3;
using Frame = novacore::render::RenderFrameInfo;
using Tint = std::array<float, 4>;
constexpr Tint ice{.70F,.97F,1.F,1.F}, plasma{.05F,.66F,1.F,1.F};
constexpr float tick = 1.F / 60.F;
constexpr float sector = std::numbers::pi_v<float> / 3.F;

Vec unit(Vec v, Vec fallback) {
    const float d = v.lengthSquared();
    return d > 1.e-9F ? v * (1.F / std::sqrt(d)) : fallback;
}

Vec perpendicular(Vec axis) {
    return unit({axis.y, -axis.x, 0}, {1,0,0});
}

Vec crossAxis(Vec a, Vec b) {
    return {a.y*b.z - a.z*b.y, a.z*b.x - a.x*b.z, a.x*b.y - a.y*b.x};
}

void glow(Frame& frame, Vec center, float radius, float power) {
    frame.lightImpulses.push_back({center, {radius, radius}, {.10F,.76F,1.F,power},
                                   novacore::render::RenderMeshLayer::World});
}

void emitter(Frame& frame, const HoloStepImage& step) {
    const auto axis = unit(step.center - step.tail, {0,-1,0});
    const auto right = perpendicular(axis);
    const auto up = crossAxis(axis, right);
    const auto nose = step.center + axis * .064F;
    const auto base = step.center - axis * .047F;
    const auto fin = [&](float angle) {
        return step.center + (right * std::cos(angle) + up * std::sin(angle)) * .054F;
    };
    const float spin = step.ageSeconds * 34.F;
    for (int i = 0; i < 3; ++i) {
        const auto tip = fin(spin + i * 2 * sector);
        frame.worldLines.push_back({nose, tip, ice});
        frame.worldLines.push_back({tip, base, plasma});
        frame.worldLines.push_back({tip, fin(spin + (i + 1) * 2 * sector), plasma});
    }
    frame.worldLines.push_back({step.tail, step.center, ice});
    glow(frame, step.center, .105F, .87F);
    glow(frame, (step.center + step.tail) * .5F, .052F, .30F);
}

void footprint(Frame& frame, const HoloStepImage& step) {
    const float age = step.ageSeconds;
    const float open = std::clamp(age / .055F, 0.F, 1.F);
    const float radius = .045F + .455F * open * (2.F - open);
    const float fade = std::clamp((movement::kEnergyPlatformCueSeconds - age) / .12F, 0.F, 1.F);
    const auto n = step.normal;
    const auto right = perpendicular(n);
    const auto forward = crossAxis(right, n);
    glow(frame, step.center, .12F + .21F * open, (.30F + .65F * (1.F - open)) * fade);
    // Six separated facets, each hinged in the actual support plane.
    // Split times and launch directions are deterministic in both views.
    for (int i = 0; i < 6; ++i) {
        const float angle = sector * i;
        const auto radial = right * std::cos(angle) + forward * std::sin(angle);
        const auto tangent = crossAxis(radial, n);
        const float seconds = std::max(0.F, age - .13F - .012F * (i % 3));
        const float size = radius * fade;
        const auto center = step.center + radial * (.70F * radius + seconds * (1.1F + .12F * i)) +
            n * (seconds * (.55F + .23F * (i % 3)) - 4.9F * seconds * seconds);
        const float tilt = (i % 2 ? -13.F : 11.F) * seconds;
        const auto edge = (tangent * std::cos(tilt) + n * std::sin(tilt)) * (.44F * size);
        const auto rim = center + radial * (.17F * size);
        const auto inset = center - radial * (.21F * size);
        const auto a = rim - edge, b = rim + edge;
        const auto c = inset + edge * .53F, d = inset - edge * .53F;
        frame.worldLines.push_back({a, b, ice});
        frame.worldLines.push_back({b, c, plasma});
        frame.worldLines.push_back({c, d, plasma});
        frame.worldLines.push_back({d, a, plasma});
        if (seconds == 0.F) frame.worldLines.push_back({inset, step.center + radial * .066F, plasma});
        glow(frame, rim, .125F * fade, .52F * fade);
    }
}
} // namespace

std::optional<HoloStepImage> sampleHoloStep(const movement::MovementTechState& cue, float offsetSeconds) {
    using namespace movement;
    if (!(cue.energyPlatformSeconds > 0.F && cue.energyPlatformSeconds <= kEnergyPlatformCueSeconds) ||
        !std::isfinite(offsetSeconds)) return {};
    const bool flight = cue.energyPlatformInFlight;
    const auto anchor = stepDisplayPoint(cue.energyPlatformCenter);
    const float elapsed = kEnergyPlatformCueSeconds - cue.energyPlatformSeconds;
    const float age = elapsed + offsetSeconds;
    if (!flight && age >= -1.e-6F) {
        if (age >= kEnergyPlatformCueSeconds) return {};
        return HoloStepImage{anchor, {}, unit(cue.energyPlatformNormal, {0,1,0}), std::max(0.F, age), false};
    }
    // A held flight sample never invents a landing. Retrace the observed
    // segment if packets were skipped, including the shorter crossing step.
    if (flight && offsetSeconds > 3.F * tick) return {};
    const float back = flight ? std::max(0.F, -offsetSeconds) : -age;
    const float duration = flight ? elapsed + tick : kStepFlightTicks * tick;
    if (back > duration + 1.e-6F) return {};
    const auto segment = anchor - cue.energyPlatformPreviousCenter;
    const float lastFraction = flight ? 1.F : (kStepFlightSeconds - (duration - tick)) / tick;
    const auto at = [&](float seconds) {
        const float t = seconds / tick;
        if (t <= 1.F) return anchor - segment * t;
        const float prior = t - 1.F;
        auto point = cue.energyPlatformPreviousCenter - segment * (prior / lastFraction);
        point.y += .5F * MovementTuning{}.gravity * tick * tick * prior * (prior + 1.F);
        return point;
    };
    return HoloStepImage{at(back), at(std::min(back + tick, duration)), {}, std::max(0.F, duration - back), true};
}

void appendHoloStep(Frame& frame, const movement::MovementTechState& cue, float offsetSeconds) {
    if (const auto image = sampleHoloStep(cue, offsetSeconds)) {
        if (image->flying) emitter(frame, *image);
        else footprint(frame, *image);
    }
}
} // namespace nemisis::dev
