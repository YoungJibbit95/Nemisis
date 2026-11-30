#include "nemisis/audio/GameAudio.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace nemisis::audio {
namespace {

// A layer sweeps a resonator between two pitches while its filtered noise and
// pitch decay together. Delayed layers provide the mechanical and HUD transients.
struct Layer {
    float onset, duration, startHz, endHz, noiseMix, decaySeconds, amplitude;
};
struct Sound {
    Layer first, second;
    unsigned priority;
};
constexpr std::array<Sound, cueCount> sounds{{
    {{0, .078F, 115, 55, .54F, .023F, .29F}, {.015F, .067F, 560, 250, .85F, .020F, .17F}, 0}, // step
    {{0, .19F, 145, 44, .28F, .072F, .69F}, {.012F, .14F, 750, 190, .90F, .046F, .34F}, 1}, // landing
    {{0, .13F, 410, 1070, .12F, .074F, .40F}, {.077F, .09F, 1060, 270, .45F, .032F, .39F}, 1}, // wall latch
    {{0, .22F, 190, 970, .12F, .13F, .62F}, {.068F, .19F, 310, 1490, .06F, .075F, .26F}, 2}, // Arc platform
    {{0, .042F, 1050, 375, .66F, .009F, .58F}, {.021F, .03F, 290, 170, .45F, .010F, .32F}, 1}, // empty
    {{0, .11F, 490, 950, .73F, .042F, .51F}, {.14F, .10F, 810, 190, .52F, .029F, .69F}, 1}, // reload latch
    {{0, .17F, 215, 44, .32F, .056F, .93F}, {.006F, .15F, 1680, 380, .85F, .032F, .50F}, 2}, // rifle
    {{0, .12F, 420, 112, .19F, .043F, .89F}, {.003F, .08F, 1470, 620, .72F, .022F, .45F}, 2}, // sidearm
    {{0, .082F, 285, 95, .41F, .030F, .87F}, {.004F, .069F, 1760, 530, .65F, .017F, .41F}, 2}, // SMG
    {{0, .25F, 155, 40, .48F, .09F, .98F}, {.014F, .19F, 1160, 210, .91F, .052F, .60F}, 2}, // shotgun
    {{0, .060F, 1830, 1460, .06F, .024F, .60F}, {.016F, .058F, 2270, 2050, 0, .026F, .36F}, 3}, // hit
    {{0, .095F, 1190, 1190, .02F, .046F, .61F}, {.066F, .13F, 1810, 1870, 0, .061F, .65F}, 3}, // elimination
}};

Cue firearmCue(weapons::WeaponClass weapon) {
    switch (weapon) {
    case weapons::WeaponClass::Smg: return Cue::Smg;
    case weapons::WeaponClass::Shotgun: return Cue::Shotgun;
    case weapons::WeaponClass::Sidearm: return Cue::Sidearm;
    default: return Cue::Rifle;
    }
}

void mixLayer(std::vector<float>& mix, Layer layer, std::uint32_t seed) {
    constexpr float rate = novacore::platform::AudioOutput::sampleRate;
    const auto offset = static_cast<std::size_t>(std::lround(layer.onset * rate));
    const auto count = static_cast<std::size_t>(std::lround(layer.duration * rate));
    mix.resize(std::max(mix.size(), offset + count));
    float phase = 0.0F;
    float filteredNoise = 0.0F;
    const float decayPerSample = std::exp(-1.0F / (rate * layer.decaySeconds));
    float envelope = 1.0F;
    for (std::size_t i = 0; i < count; ++i) {
        const auto progress = static_cast<float>(i) / static_cast<float>(count);
        const float pitch = std::lerp(layer.startHz, layer.endHz, progress);
        phase += 2.0F * std::numbers::pi_v<float> * pitch / rate;
        seed = 1664525U * seed + 1013904223U;
        const float white = static_cast<float>(seed >> 8U) / 8388608.0F - 1.0F;
        filteredNoise += .42F * (white - filteredNoise);
        const float edge = std::min({1.0F, static_cast<float>(i) / 24.0F,
                                     static_cast<float>(count - 1 - i) / 96.0F});
        mix[offset + i] += std::lerp(std::sin(phase), filteredNoise, layer.noiseMix)
                           * layer.amplitude * envelope * edge;
        envelope *= decayPerSample;
    }
}
} // namespace

std::vector<std::int16_t> synthesize(Cue cue) {
    const auto index = static_cast<std::size_t>(cue);
    if (index >= cueCount) return {};
    const auto& sound = sounds[index];
    const auto seed = static_cast<std::uint32_t>(index + 1) * 277803737U;
    std::vector<float> mix;
    mixLayer(mix, sound.first, seed);
    mixLayer(mix, sound.second, seed ^ 0x739d17U);
    std::vector<std::int16_t> result(mix.size());
    std::transform(mix.begin(), mix.end(), result.begin(), [](float value) {
        return static_cast<std::int16_t>(std::lround(32767.0F * std::tanh(value)));
    });
    return result;
}

std::bitset<cueCount> collectCues(CueHistory& history, const TickAudio& input) {
    std::bitset<cueCount> cues;
    if (history.lastTick && input.tick <= *history.lastTick) return cues;
    history.lastTick = input.tick;
    auto emit = [&](Cue cue) { cues.set(static_cast<std::size_t>(cue)); };
    if (input.fire.fired) emit(firearmCue(input.weapon));
    if (input.fire.startedReload) emit(Cue::Reload);
    if (!input.triggerHeld || input.fire.startedReload || input.fire.fired) history.dryLatched = false;
    if (input.fire.dryFire && !history.dryLatched) {
        emit(Cue::Dry);
        history.dryLatched = true;
    }
    if (input.hit) emit(input.eliminated ? Cue::Elimination : Cue::Hit);
    if (input.movement) {
        if (input.movement->landedThisTick) emit(Cue::Land);
        if (input.movement->tech.wallRunArmTriggerPressed) emit(Cue::WallLatch);
        if (input.movement->tech.doubleJumpPlatformThrown) emit(Cue::Arc);
    }
    for (const auto& marker : input.animationEvents) {
        // Kinematic contacts can land on raised geometry after the movement tick.
        if (marker.event == player::CharacterAnimationEvent::Land) emit(Cue::Land);
        if (marker.weight > .02F && (marker.event == player::CharacterAnimationEvent::FootstepLeft ||
            marker.event == player::CharacterAnimationEvent::FootstepRight)) emit(Cue::Step);
    }
    return cues;
}

bool GameAudio::open() {
    if (output_.ready()) return true;
    if (!output_.open()) return false;
    for (std::size_t i = 0; i < clips_.size(); ++i) clips_[i] = synthesize(static_cast<Cue>(i));
    resetEvents();
    return true;
}

void GameAudio::close() {
    output_.close();
    clips_ = {};
    resetEvents();
}

void GameAudio::resetEvents() { history_ = {}; }

bool GameAudio::play(Cue cue) {
    const auto index = static_cast<std::size_t>(cue);
    return index < clips_.size() && output_.play(clips_[index], sounds[index].priority);
}

std::bitset<cueCount> GameAudio::onTick(const TickAudio& input) {
    std::bitset<cueCount> queued;
    if (!output_.ready()) return queued;
    const auto cues = collectCues(history_, input);
    for (std::size_t i = 0; i < cueCount; ++i) {
        if (cues.test(i)) queued.set(i, play(static_cast<Cue>(i)));
    }
    return queued;
}

} // namespace nemisis::audio
