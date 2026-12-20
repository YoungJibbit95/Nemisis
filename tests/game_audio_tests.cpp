#include "nemisis/audio/GameAudio.hpp"
#include "../game/src/net/MatchWeaponPresentation.hpp"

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

void testFrozenMatchMotion() {
    CueHistory history{};
    movement::PlayerMovementState motion{};
    motion.landedThisTick = true;
    motion.tech.wallRunArmTriggerPressed = true;
    motion.tech.doubleJumpPlatformThrown = true;
    const player::CharacterAnimationEventMarker markers[]{
        {player::CharacterAnimationEvent::Land}, {player::CharacterAnimationEvent::FootstepLeft}};
    const weapons::FireResult fire{};
    const auto sample = [&](std::uint64_t tick, bool simulated, bool hit = false, bool elimination = false) {
        TickAudio input{tick, fire, weapons::WeaponClass::AssaultRifle, false, hit, elimination, &motion, markers};
        game::filterMatchMotionAudio(input, simulated);
        return collectCues(history, input);
    };
    const auto fresh = sample(120, true);
    check(fresh.count() == 4 && fresh.test(static_cast<std::size_t>(Cue::Land)),
          "motor and marker share one landing on an admitted step");
    check(sample(121, false).none() && sample(122, false).none(),
          "new audio tick numbers cannot replay frozen movement or markers");
    const auto hit = sample(123, false, true);
    const auto elimination = sample(124, false, true, true);
    check(hit.count() == 1 && hit.test(static_cast<std::size_t>(Cue::Hit)) &&
          elimination.count() == 1 && elimination.test(static_cast<std::size_t>(Cue::Elimination)),
          "confirmed damage and score still arrive without new movement");
    check(sample(125, true) == fresh, "motion cues resume immediately after admission");
}

void testCorrectedMatchWeaponCues() {
    using namespace nemisis::game;
    using weapons::WeaponClass;
    CueHistory history{};
    MatchMuzzleFlash flash;
    weapons::WeaponRuntimeState previous{}, active{};
    player::PlayerInputCommand command{};
    const auto sample = [&](MatchWeaponStep step, bool hit = false, bool elimination = false) {
        ++command.tick;
        const auto fire = presentMatchWeapon(flash, previous, active, command, step);
        const auto type = active.weaponId == "ar_01" ? WeaponClass::AssaultRifle : WeaponClass::Sidearm;
        const TickAudio input{command.tick, fire, type, command.fireHeld, hit, elimination, nullptr, {}};
        const auto cues = collectCues(history, input);
        check(collectCues(history, input).none(), "one presentation tick cannot queue a second sound");
        previous = active;
        return cues;
    };
    const auto only = [](const auto& cues, Cue cue) {
        return cues.count() == 1 && cues.test(static_cast<std::size_t>(cue));
    };

    constexpr MatchWeaponStep live{true, true, true};
    active.weaponId = "ar_01";
    active.shotIndex = 3;
    command.fireHeld = true;
    check(only(sample(live), Cue::Rifle) && flash && flash->second == 3, "new rifle shot and flash");
    active.timeSinceLastShotSeconds = 1.F / 60.F;
    check(sample(live).none() && flash, "normal muzzle decay is silent");
    active.shotIndex = 2;
    active.timeSinceLastShotSeconds = 1.F;
    active.reloading = true;
    active.reloadTimeRemaining = 1.F;
    active.reloadProgress = .4F;
    check(sample(live).none() && !flash, "an older prediction cannot play a reload start");
    active.shotIndex = 3;
    active.timeSinceLastShotSeconds = 2.F / 60.F;
    active.reloading = false;
    active.reloadTimeRemaining = 0.F;
    active.reloadProgress = 1.F;
    check(only(sample(live, true), Cue::Hit) && !flash, "a corrected shot preserves only the confirmed hit");
    command.fireHeld = false;
    active.shotIndex = 4;
    active.timeSinceLastShotSeconds = 1.F / 60.F;
    check(only(sample(live, true, true), Cue::Elimination) && !flash,
          "a silent correction does not mask an elimination or invent a rifle shot");

    command.fireHeld = true;
    active.weaponId = "sidearm_01";
    active.shotIndex = 1;
    active.timeSinceLastShotSeconds = 0.F;
    check(only(sample(live), Cue::Sidearm) && flash && flash->first == "sidearm_01",
          "switch and fire in one command use the new weapon");
    active.timeSinceLastShotSeconds = 2.F / 60.F;
    check(sample(live).none() && flash, "forward age remains visible");
    active.timeSinceLastShotSeconds = 1.F / 60.F;
    check(sample(live).none() && !flash, "same-index correction cannot rewind plume energy");

    active.timeSinceLastShotSeconds = 0.F;
    check(only(sample({true, false, true}), Cue::Sidearm) && flash,
          "the first shot of a new life can reuse its predecessor's index");
    check(sample({false, true, true}).none() && !flash, "no admitted step cannot repeat a frozen shot");
    active.shotIndex = 2;
    check(only(sample(live), Cue::Sidearm) && flash, "fresh input after an admission gap");
    active.timeSinceLastShotSeconds = 1.F / 60.F;
    check(sample({true, false, true}).none() && !flash, "identical IDs across lives never share a flash");
    active.shotIndex = 3;
    active.timeSinceLastShotSeconds = 0.F;
    check(only(sample(live), Cue::Sidearm) && flash, "new flash before death");
    check(sample({false, false, false}).none() && !flash, "death or terminal snapshot clears the flash");

    command.fireHeld = false;
    command.reloadHeld = true;
    active.weaponId = "ar_01";
    active.reloading = true;
    active.reloadProgress = 0.F;
    active.reloadTimeRemaining = 1.9F;
    active.timeSinceLastShotSeconds = .3F;
    check(only(sample(live), Cue::Reload), "held reload starts on the eligible command");
    active.weaponId = "sidearm_01";
    active.reloadTimeRemaining = 1.35F;
    check(only(sample(live), Cue::Reload), "new reload on switch does not inherit the previous audio latch");
    active.weaponId = "ar_01";
    active.reloadProgress = .01F;
    active.reloadTimeRemaining = 1.88F;
    check(sample(live).none(), "returning to a paused reload is silent");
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
            testFrozenMatchMotion();
            testCorrectedMatchWeaponCues();
        }
    } catch (const std::exception& error) {
        std::cerr << "Game audio test failed: " << error.what() << '\n';
        return 1;
    }
    std::cout << "Game audio tests passed\n";
}
