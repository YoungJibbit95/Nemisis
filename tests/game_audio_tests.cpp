#include "nemisis/audio/GameAudio.hpp"

#include <algorithm>
#include <chrono>
#include <iostream>
#include <set>
#include <stdexcept>
#include <thread>

using namespace nemisis;
using namespace nemisis::audio;

namespace {
void check(bool condition, const char* label) {
    if (!condition) throw std::runtime_error(label);
}

void testClips() {
    std::set<std::vector<std::int16_t>> unique;
    for (std::size_t i = 0; i < cueCount; ++i) {
        auto cue = static_cast<Cue>(i);
        auto clip = synthesize(cue);
        check(!clip.empty() && clip.size() < novacore::platform::AudioOutput::sampleRate, "clip duration");
        check(clip.front() == 0 && clip.back() == 0, "fade boundaries");
        check(*std::max_element(clip.begin(), clip.end()) > 1000, "audible signal");
        check(clip == synthesize(cue), "deterministic synthesis");
        check(unique.insert(std::move(clip)).second, "distinct effect");
    }
}

void testEvents() {
    CueHistory history;
    movement::PlayerMovementState movement;
    weapons::FireResult fire;
    player::CharacterAnimationEventMarker step{player::CharacterAnimationEvent::FootstepLeft};
    TickAudio tick{0, fire, weapons::WeaponClass::Sidearm, true, true, false,
                   &movement, std::span(&step, 1)};
    fire.fired = true;
    auto cues = collectCues(history, tick);
    auto contains = [&](Cue cue) { return cues.test(static_cast<std::size_t>(cue)); };
    check(cues.count() == 3 && contains(Cue::Hit) && contains(Cue::Sidearm) && contains(Cue::Step),
          "confirmed hit, actual firearm and footfall");
    check(collectCues(history, tick).none(), "no duplicate tick");
    fire = {};
    tick.animationEvents = {};
    tick.hit = false;
    tick.eliminated = true;
    ++tick.tick;
    check(collectCues(history, tick).none(), "unconfirmed elimination");
    fire.dryFire = true;
    ++tick.tick;
    cues = collectCues(history, tick);
    check(contains(Cue::Dry), "empty trigger");
    ++tick.tick;
    check(collectCues(history, tick).none(), "held empty trigger");
    tick.triggerHeld = false;
    fire.dryFire = false;
    ++tick.tick;
    check(collectCues(history, tick).none(), "release");
    tick.triggerHeld = true;
    fire.dryFire = true;
    ++tick.tick;
    cues = collectCues(history, tick);
    check(contains(Cue::Dry), "second trigger");
    fire.dryFire = false;
    fire.startedReload = true;
    movement.landedThisTick = true;
    movement.tech.wallRunArmTriggerPressed = true;
    movement.tech.doubleJumpPlatformThrown = true;
    ++tick.tick;
    cues = collectCues(history, tick);
    check(cues.count() == 4 && contains(Cue::Reload) && contains(Cue::Land) &&
          contains(Cue::WallLatch) && contains(Cue::Arc), "fixed-step traversal and reload");
    movement = {};
    fire = {};
    step.event = player::CharacterAnimationEvent::Land;
    tick.animationEvents = std::span(&step, 1);
    ++tick.tick;
    cues = collectCues(history, tick);
    check(cues.count() == 1 && contains(Cue::Land), "elevated surface contact");
    step.event = player::CharacterAnimationEvent::FootstepRight;
    step.weight = 0.0F;
    ++tick.tick;
    check(collectCues(history, tick).none(), "stationary crouch");
}

void deviceSmoke() {
    using namespace std::chrono_literals;
    novacore::platform::AudioOutput output;
    check(output.open(), "open bounded voice pool");
    std::vector<std::int16_t> silence(output.sampleRate);
    for (int voice = 0; voice < output.voiceCount; ++voice) check(output.play(silence, 1), "free voice");
    check(!output.play(silence, 1), "full effect pool");
    check(output.play(silence, 2), "priority preemption");
    output.close();
    GameAudio game;
    check(game.open() && game.open(), "open default audio output");
    for (const auto cue : {Cue::Step, Cue::WallLatch, Cue::Arc, Cue::Rifle, Cue::Hit, Cue::Reload}) {
        check(game.play(cue), "queue sound");
        std::this_thread::sleep_for(210ms);
    }
    game.close();
    check(!game.ready() && !game.play(Cue::Hit), "closed output");
    check(game.open() && game.play(Cue::Elimination), "device reinitialization");
    std::this_thread::sleep_for(250ms);
}
} // namespace

int main(int argc, char** argv) {
    try {
        if (argc > 1 && std::string_view(argv[1]) == "--device") deviceSmoke();
        else {
            GameAudio unopened;
            check(!unopened.ready() && !unopened.play(Cue::Hit), "silent without device");
#if !NOVACORE_HAS_SDL3
            check(!unopened.open() && !unopened.ready(), "no-dependency fallback");
#endif
            testClips();
            testEvents();
        }
    } catch (const std::exception& error) {
        std::cerr << "Game audio test failed: " << error.what() << '\n';
        return 1;
    }
    std::cout << "Game audio tests passed\n";
}
