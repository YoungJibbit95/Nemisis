#pragma once

#include "nemisis/player/PlayerAnimation.hpp"
#include "novacore/platform/AudioOutput.hpp"

#include <array>
#include <bitset>
#include <optional>
#include <vector>

namespace nemisis::audio {

enum class Cue : std::size_t {
    Step, Land, WallLatch, Arc, Dry, Reload, Rifle, Sidearm, Smg, Shotgun, Hit, Elimination, Count
};
inline constexpr auto cueCount = static_cast<std::size_t>(Cue::Count);

struct CueHistory {
    std::optional<std::uint64_t> lastTick;
    bool dryLatched = false;
};

struct TickAudio {
    std::uint64_t tick;
    const weapons::FireResult& fire;
    weapons::WeaponClass weapon;
    bool triggerHeld;
    bool hit;
    bool eliminated;
    const movement::PlayerMovementState* movement;
    std::span<const player::CharacterAnimationEventMarker> animationEvents;
};

[[nodiscard]] std::bitset<cueCount> collectCues(CueHistory& history, const TickAudio& input);
[[nodiscard]] std::vector<std::int16_t> synthesize(Cue cue);

class GameAudio final {
public:
    [[nodiscard]] bool open();
    void close();
    void resetEvents();
    std::bitset<cueCount> onTick(const TickAudio& input);
    [[nodiscard]] bool play(Cue cue);
    [[nodiscard]] bool ready() const { return output_.ready(); }

private:
    novacore::platform::AudioOutput output_;
    std::array<std::vector<std::int16_t>, cueCount> clips_;
    CueHistory history_;
};

} // namespace nemisis::audio
