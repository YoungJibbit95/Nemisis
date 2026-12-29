#include "nemisis/weapons/WeaponSimulation.hpp"
#include "../game/src/player/locomotion/CombatCarry.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string_view>

namespace {

int failures = 0;

void expect(bool condition, std::string_view message) {
    if (condition) {
        return;
    }

    ++failures;
    std::cerr << "[fail] " << message << '\n';
}

nemisis::weapons::WeaponDefinition testWeapon() {
    nemisis::weapons::WeaponDefinition definition{};
    definition.id = "test_ar";
    definition.displayName = "Test AR";
    definition.magazineSize = 3;
    definition.fireRateRpm = 600;
    definition.adsTimeSeconds = 0.15F;
    definition.reloadTimeSeconds = 0.25F;
    definition.damage = nemisis::weapons::DamageProfile{30.0F, 24.0F, 18.0F, 1.35F};
    definition.recoilRecoveryDegreesPerSecond = 12.0F;
    definition.recoilPitchPerShotDegrees = 0.20F;
    definition.recoilYawPerShotDegrees = 0.07F;
    definition.viewKickDegrees = 0.40F;
    return definition;
}

void testFireConsumesAmmoAndStartsCooldown() {
    const auto definition = testWeapon();
    nemisis::weapons::WeaponRuntimeState state{};
    state.weaponId = definition.id;
    state.ammoInMagazine = definition.magazineSize;

    nemisis::weapons::FireRequest request{};
    request.triggerHeld = true;
    request.fixedDeltaSeconds = 1.0F / 60.0F;

    const auto result = nemisis::weapons::simulateWeaponTick(definition, state, request);

    expect(result.fired, "trigger fires when ammo and cooldown are available");
    expect(state.ammoInMagazine == 2, "fire consumes one round");
    expect(state.shotIndex == 1, "fire increments shot index");
    expect(state.fireCooldownRemaining > 0.09F, "fire starts cooldown from rpm");
}

void testWeaponSwitchKeepsEachMagazineAndTimers() {
    using namespace nemisis::weapons;
    const auto rifle = testWeapon();
    auto sidearm = rifle;
    sidearm.id = "test_sidearm";
    sidearm.magazineSize = 5;
    WeaponRuntimeState active;
    std::vector<WeaponRuntimeState> holstered;
    equipWeapon(active, holstered, rifle);
    FireRequest fire;
    fire.triggerHeld = true;
    expect(simulateWeaponTick(rifle, active, fire).fired, "fresh primary fires");
    const float cooldown = active.fireCooldownRemaining;
    equipWeapon(active, holstered, sidearm);
    expect(active.ammoInMagazine == 5 && holstered.size() == 1, "sidearm gets its initial magazine once");
    expect(simulateWeaponTick(sidearm, active, fire).fired, "sidearm fires from its own magazine");
    equipWeapon(active, holstered, rifle);
    expect(active.ammoInMagazine == 2 && active.shotIndex == 1 && active.fireCooldownRemaining == cooldown,
        "switching back keeps the primary magazine, shot sequence and remaining cooldown");
    expect(!simulateWeaponTick(rifle, active, fire).fired, "a switch cannot bypass cooldown");
    FireRequest reload;
    reload.reloadPressed = true;
    expect(simulateWeaponTick(rifle, active, reload).startedReload, "primary starts a partial reload");
    const float timeLeft = active.reloadTimeRemaining;
    equipWeapon(active, holstered, sidearm);
    expect(active.ammoInMagazine == 4 && !active.reloading, "primary reload never fills the sidearm");
    equipWeapon(active, holstered, rifle);
    expect(active.reloading && active.ammoInMagazine == 2 && active.reloadTimeRemaining == timeLeft,
        "a holstered reload resumes with its original remaining time");
    equipWeapon(active, holstered, rifle);
    expect(holstered.size() == 1 && active.reloadTimeRemaining == timeLeft,
        "re-equipping the active weapon is idempotent");
}

void testCooldownBlocksImmediateSecondShot() {
    const auto definition = testWeapon();
    nemisis::weapons::WeaponRuntimeState state{};
    state.weaponId = definition.id;
    state.ammoInMagazine = definition.magazineSize;

    nemisis::weapons::FireRequest request{};
    request.triggerHeld = true;
    request.fixedDeltaSeconds = 0.0F;
    (void)nemisis::weapons::simulateWeaponTick(definition, state, request);

    const auto blockedResult = nemisis::weapons::simulateWeaponTick(definition, state, request);

    expect(!blockedResult.fired, "cooldown blocks immediate second shot");
    expect(state.ammoInMagazine == 2, "blocked shot does not consume ammo");
    expect(state.shotIndex == 1, "blocked shot does not increment shot index");
}

void testReloadCompletesAfterReloadTime() {
    const auto definition = testWeapon();
    nemisis::weapons::WeaponRuntimeState state{};
    state.weaponId = definition.id;
    state.ammoInMagazine = 1;

    nemisis::weapons::FireRequest startReload{};
    startReload.reloadPressed = true;
    const auto startResult = nemisis::weapons::simulateWeaponTick(definition, state, startReload);

    expect(startResult.startedReload, "reload starts when magazine is not full");
    expect(state.reloading, "state enters reload");
    expect(state.ammoInMagazine == 1, "reload start does not instantly refill with timed reload");

    nemisis::weapons::FireRequest finishReload{};
    finishReload.fixedDeltaSeconds = definition.reloadTimeSeconds;
    const auto finishResult = nemisis::weapons::simulateWeaponTick(definition, state, finishReload);

    expect(finishResult.completedReload, "reload completes after reload time");
    expect(!state.reloading, "state exits reload");
    expect(state.ammoInMagazine == definition.magazineSize, "reload refills magazine");
}

void testDryFireWhenEmpty() {
    const auto definition = testWeapon();
    nemisis::weapons::WeaponRuntimeState state{};
    state.weaponId = definition.id;
    state.ammoInMagazine = 0;

    nemisis::weapons::FireRequest request{};
    request.triggerHeld = true;
    const auto result = nemisis::weapons::simulateWeaponTick(definition, state, request);

    expect(result.dryFire, "empty trigger emits dry fire");
    expect(!result.fired, "dry fire does not fire shot");
    expect(state.ammoInMagazine == 0, "dry fire keeps magazine empty");
}

void testAdsBlendAndRecoilRecovery() {
    const auto definition = testWeapon();
    nemisis::weapons::WeaponRuntimeState state{};
    state.weaponId = definition.id;
    state.ammoInMagazine = definition.magazineSize;

    nemisis::weapons::FireRequest adsRequest{};
    adsRequest.adsHeld = true;
    adsRequest.fixedDeltaSeconds = definition.adsTimeSeconds * 0.5F;
    auto result = nemisis::weapons::simulateWeaponTick(definition, state, adsRequest);
    expect(result.adsAlpha > 0.45F && result.adsAlpha < 0.55F, "ADS blends toward one over ads time");

    nemisis::weapons::FireRequest fireRequest{};
    fireRequest.triggerHeld = true;
    fireRequest.adsHeld = true;
    fireRequest.fixedDeltaSeconds = 0.0F;
    result = nemisis::weapons::simulateWeaponTick(definition, state, fireRequest);
    expect(result.fired, "ADS weapon can fire");
    expect(result.recoilPitchOffsetDegrees > 0.0F, "firing adds pitch recoil");
    expect(result.viewKickPitchDegrees > 0.0F, "firing emits visual view kick");

    const float recoilAfterShot = state.recoilPitchOffsetDegrees;
    nemisis::weapons::FireRequest recoverRequest{};
    recoverRequest.fixedDeltaSeconds = 0.25F;
    result = nemisis::weapons::simulateWeaponTick(definition, state, recoverRequest);
    expect(state.recoilPitchOffsetDegrees < recoilAfterShot, "recoil recovers over time");
}

void testMovementSpreadTelemetry() {
    const auto definition = testWeapon();
    nemisis::weapons::WeaponRuntimeState state{};
    state.weaponId = definition.id;
    state.ammoInMagazine = definition.magazineSize;

    nemisis::weapons::FireRequest request{};
    request.movementSpeed = 7.0F;
    request.airborne = true;
    request.sprinting = true;

    const auto result = nemisis::weapons::simulateWeaponTick(definition, state, request);
    expect(result.movementSpreadDegrees > 0.0F, "movement spread telemetry accounts for locomotion state");
}

void testPartialAdsUsesTraceSpread() {
    using namespace nemisis::weapons;
    auto definition = testWeapon();
    definition.adsTimeSeconds = .2F;
    definition.hipMovementSpreadPerMeter = .1F;
    definition.adsMovementSpreadPerMeter = .02F;
    definition.airborneSpreadPenaltyDegrees = .3F;
    definition.sprintSpreadPenaltyDegrees = .2F;
    WeaponRuntimeState state{};
    state.ammoInMagazine = definition.magazineSize;
    FireRequest request{};
    request.movementSpeed = 5.F;
    request.fixedDeltaSeconds = .05F;
    request.adsHeld = true;
    request.triggerHeld = true;
    const auto entering = simulateWeaponTick(definition, state, request);
    expect(entering.fired && entering.adsAlpha == .25F && std::abs(entering.movementSpreadDegrees - .4F) < .00001F,
           "a short ADS hold starts with partial movement accuracy");
    const auto held = simulateWeaponTick(definition, state, request);
    expect(!held.fired && held.adsAlpha == .5F, "ADS continues during cooldown");
    request.adsHeld = false;
    request.airborne = request.sprinting = true;
    const auto leaving = simulateWeaponTick(definition, state, request);
    expect(leaving.fired && leaving.adsAlpha == .25F && std::abs(leaving.movementSpreadDegrees - .9F) < .00001F,
           "release uses the residual ADS blend with air and sprint penalties");
    request.movementSpeed = 100.F;
    expect(simulateWeaponTick(definition, state, request).movementSpreadDegrees == 2.25F,
           "movement feedback shares the trace cap");
}

void testExchangeMeetsRealShotWindow() {
    using namespace nemisis;
    for (const bool rifle : {true, false}) {
        auto definition = testWeapon();
        definition.id = rifle ? "ar_01" : "sidearm_01";
        definition.weaponClass = rifle ? weapons::WeaponClass::AssaultRifle : weapons::WeaponClass::Sidearm;
        definition.magazineSize = rifle ? 30 : 15;
        definition.fireRateRpm = rifle ? 720 : 420;
        definition.reloadTimeSeconds = rifle ? 1.90F : 1.35F;
        definition.adsTimeSeconds = rifle ? .18F : .12F;
        weapons::WeaponRuntimeState state{};
        state.weaponId = definition.id;
        state.ammoInMagazine = 1;
        state.shotIndex = 5;
        weapons::FireRequest input{};
        input.fixedDeltaSeconds = 1.F / 60.F;
        input.triggerHeld = true;
        input.reloadPressed = true;
        input.adsHeld = true;
        float exchange = 0.F;
        bool seated = false, finished = false;
        for (int tick = 0; tick < 140; ++tick) {
            const auto result = weapons::simulateWeaponTick(definition, state, input);
            const float previous = exchange;
            exchange = player::advanceReloadExchange(exchange, state, result.fired, input.fixedDeltaSeconds);
            input.reloadPressed = false;
            expect(result.startedReload == (tick == 0), "only one reload start under trigger pressure");
            if (result.completedReload) {
                expect(seated && result.fired && state.shotIndex == 6 &&
                       state.ammoInMagazine + 1 == definition.magazineSize && state.adsAlpha == 0.F,
                       "reload completion fires exactly one round on the original tick");
                expect(previous < .065F && exchange == 0.F && state.reloadProgress == 1.F,
                       "shoulder settles before the first legal shot");
                const auto blocked = weapons::simulateWeaponTick(definition, state, input);
                expect(!blocked.fired && state.shotIndex == 6 && state.adsAlpha > 0.F &&
                       state.ammoInMagazine + 1 == definition.magazineSize &&
                       player::advanceReloadExchange(exchange, state, false, input.fixedDeltaSeconds) == 0.F,
                       "cooldown and ADS resume without reopening the exchange");
                finished = true;
                break;
            }
            expect(state.reloading && !result.fired && state.ammoInMagazine == 1 && state.shotIndex == 5,
                   "visual recovery cannot refill ammunition or release a blocked shot");
            if (state.reloadProgress > .4F && state.reloadProgress <= .79F)
                expect(exchange == 1.F, "shoulder holds the complete extraction and insertion");
            if (state.reloadProgress > .79F) {
                seated = true;
                expect(exchange < previous && previous - exchange < .065F,
                       "both loadouts return monotonically under the actual magazine clock");
            }
        }
        expect(finished, "prototype reload must end within the replay");
    }
}

} // namespace

int main() {
    testFireConsumesAmmoAndStartsCooldown();
    testWeaponSwitchKeepsEachMagazineAndTimers();
    testCooldownBlocksImmediateSecondShot();
    testReloadCompletesAfterReloadTime();
    testDryFireWhenEmpty();
    testAdsBlendAndRecoilRecovery();
    testMovementSpreadTelemetry();
    testPartialAdsUsesTraceSpread();
    testExchangeMeetsRealShotWindow();

    if (failures > 0) {
        std::cerr << failures << " weapon simulation test(s) failed\n";
        return EXIT_FAILURE;
    }

    std::cout << "Nemisis weapon simulation tests passed\n";
    return EXIT_SUCCESS;
}
