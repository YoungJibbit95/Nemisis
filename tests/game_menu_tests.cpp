#include "nemisis/input/InputBindings.hpp"
#include "nemisis/dev/DevConsole.hpp"
#include "nemisis/ui/UiCanvas.hpp"
#include "nemisis/dev/DevTargetRange.hpp"
#include "nemisis/dev/GreyboxWorld.hpp"
#include "nemisis/settings/GameSettings.hpp"
#include "nemisis/ui/GameMenu.hpp"
#include "nemisis/ui/LobbyParty.hpp"
#include "nemisis/weapons/WeaponAttachments.hpp"

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <string_view>
#include <thread>

namespace {

int failures = 0;

void expect(bool condition, std::string_view message) {
    if (condition) {
        return;
    }

    ++failures;
    std::cerr << "[fail] " << message << '\n';
}

void press(novacore::platform::InputActionMap& actions, std::uint16_t key) {
    novacore::platform::InputSnapshot snapshot;
    snapshot.setButton(
        {novacore::platform::InputControlKind::KeyboardKey, key},
        true,
        novacore::platform::InputDeviceKind::KeyboardMouse);
    actions.update(snapshot);
}

void release(novacore::platform::InputActionMap& actions) {
    novacore::platform::InputSnapshot snapshot;
    actions.update(snapshot);
}

void testMovementPreview() {
    using namespace nemisis;
    namespace keys = input::key_codes;
    auto actions = input::createDefaultActionMap();
    dev::DevConsole console;
    const auto key = [&](std::uint16_t code) {
        press(actions, code);
        expect(console.update(actions, {}, false), "movement consumes navigation");
        release(actions);
    };
    const auto click = [&](float x, float y, bool start = true) {
        expect(console.update(actions, {x,y,true,true,start,false}, false), "movement owns drag");
    };
    movement::MovementTuning base;
    base.gravity = -24;
    console.setLocalMovement(&base);
    key(keys::F2);
    click(704, 81);
    click(865, 190);
    expect(console.localMovement(base).gravity == -36, "left bound");
    click(1300, 237, false);
    key(keys::Escape);
    key(keys::F2);
    click(865, 190, false);
    expect(console.localMovement(base).gravity == -10, "clamped drag and close cancels capture");
    key(keys::Down);
    key(keys::Right);
    expect(console.localMovement(base).jumpVelocity > base.jumpVelocity, "keyboard edits jump");
    click(980, 520);
    expect(console.localMovement(base).gravity == -24 &&
           console.localMovement(base).jumpVelocity == base.jumpVelocity, "restore configured values");
    key(keys::Tab);
    novacore::render::RenderFrameInfo light;
    console.apply(light,nullptr,nullptr,0);
    click(1215,176);
    console.apply(light,nullptr,nullptr,0);
    expect(light.sky.exposure==3.F,"lighting slider reaches the extracted frame");
    click(870,176);
    light.sky.exposure=.77F;
    console.apply(light,nullptr,nullptr,0);
    expect(light.sky.exposure==.77F,"clearing override follows live scene");
    key(keys::Tab);
    console.apply(light,nullptr,nullptr,0);
    expect(light.cpuTimingEnabled && light.gpuTimingEnabled,"stats request timings");
    key(keys::Tab);
    key(keys::Tab);
#ifdef NOVACORE_RENDER_HAS_SURFACE_WEATHER
    key(keys::Tab);
#endif
    key(keys::Tab);
    key(keys::Right);
    expect(console.localMovement(base).gravity == -23.5F, "Tab reaches movement from scene");
    console.setLocalMovement(nullptr);
    expect(console.localMovement(base).gravity == -24, "leaving local play clears movement edits");
}

void testDeveloperRenderModes() {
    using namespace nemisis;
    auto actions=input::createDefaultActionMap();
    dev::DevConsole console;
    press(actions,input::key_codes::F2);
    expect(console.update(actions,{},false),"F2 opens");
    release(actions);
    const auto click = [&](float x,float y) { expect(console.update(actions,{x,y,true,true,true,false},false),"F2 click"); };
    novacore::render::RenderFrameInfo frame;
#ifdef NOVACORE_RENDER_HAS_PBR_INSPECTION
    for(int i=0;i<5;++i) click(1190,219);
    console.apply(frame,nullptr,nullptr,0);
    expect(frame.debugView==novacore::render::RenderDebugView::Occlusion,"PBR material inspection");
#endif
    click(1080,135);
    for(int i=0;i<8;++i) for(int j=0;j<2;++j) click(1190,170.F+i*44.F);
    console.apply(frame,nullptr,nullptr,0);
    expect(frame.gtaoStrength>0 && frame.screenReflectionStrength>0 && frame.indirectLightingStrength>0 &&
           frame.temporalResolve && frame.gpuDrivenMeshes && frame.gpuMeshHiZ &&
           frame.gpuMeshMultiDraw && frame.gpuMeshCompaction,"render overrides can enable disabled scene features");
    click(1118,434);
    console.apply(frame,nullptr,nullptr,0);
    expect(!frame.gpuMeshMultiDraw && !frame.gpuMeshCompaction,"disabled multi-draw blocks compaction");
    click(1190,520);
    frame={};
    console.apply(frame,nullptr,nullptr,0);
    expect(!frame.temporalResolve && frame.gtaoStrength==0 && !frame.gpuDrivenMeshes,"restore frame defaults");
}

void testDeveloperWeather() {
    using namespace nemisis;
    namespace keys = input::key_codes;
    auto actions = input::createDefaultActionMap();
    dev::DevConsole console;
    const auto key = [&](std::uint16_t code) {
        press(actions, code);
        expect(console.update(actions, {}, false), "console consumes its key");
        release(actions);
    };
    const auto pointer = [&](float x, float y, bool down = true, bool pressed = true) {
        expect(console.update(actions, {x,y,true,down,pressed,!down}, false), "console owns pointer");
    };
    const auto levels = [&](double dt = 1.) {
        return console.advanceWeather(dt, {.25F,.7F}, dev::SurfaceStatus::Live);
    };
    key(keys::F2);
    key(keys::Tab);
    key(keys::Tab);
    novacore::render::RenderFrameInfo frame;
    const auto shows = [&](std::string_view text) {
        return std::ranges::any_of(frame.debugTexts, [&](const auto& t) { return t.text == text; });
    };
    const auto first = levels();
    console.draw(frame, {}, false, false);
#ifdef NOVACORE_RENDER_HAS_SURFACE_WEATHER
    expect(first.rainFilm == .25F && first.snowCover == .7F && shows("WEATHER") && shows("Rain film") &&
           shows("Snow cover") && shows("Outdoor surfaces active"), "third tab shows configured layers");
    for (const auto& text : frame.debugTexts) {
        const auto bounds = ui::UiCanvas::measureText(text.text, text.scale);
        expect(text.x >= 836 && text.x + bounds.width <= 1248 && text.y >= 66 && text.y + bounds.height <= 601,
               "weather labels stay inside the developer panel");
    }
    key(keys::Right);
    key(keys::Down);
    novacore::platform::InputSnapshot pad;
    pad.setButton({novacore::platform::InputControlKind::GamepadButton, input::gamepad_buttons::DPadLeft},
                  true, novacore::platform::InputDeviceKind::Controller);
    actions.update(pad);
    expect(console.update(actions, {}, false), "D-pad edits weather");
    pad.beginFrame();
    actions.update(pad);
    expect(console.update(actions, {}, false), "holding the D-pad stays in the console");
    release(actions);
    const auto edited = levels();
    expect(edited.rainFilm == .3F && edited.snowCover == .65F, "distinct five point edits, once per edge");
    pointer(1042, 217);
    expect(levels().rainFilm == .5F, "middle of track selects 50 percent");
    pointer(976, 217, false, false);
    expect(levels().rainFilm == .25F, "a release between frames keeps the final pointer position");
    pointer(1042, 217);
    expect(levels().rainFilm == .5F, "a new drag starts from the actual pointer");
    pointer(1290, 315, true, false);
    const auto dragged = levels(.08);
    expect(dragged.rainFilm > .5F && dragged.rainFilm < 1 && dragged.snowCover == .65F,
           "drag captures just the initial layer, clamps and eases");
    pointer(1290, 315, false, false);
    pointer(870, 315);
    expect(levels().rainFilm == 1 && levels().snowCover == .6F, "release then minus nudges only snow");
    pointer(1204, 315);
    expect(levels().snowCover == .65F, "plus nudges snow");
    pointer(932, 380);
    const auto dry = levels();
    expect(dry.rainFilm == 0 && dry.snowCover == 0, "dry reset ignores nonzero config");
    key(keys::Down);
    key(keys::Enter);
    const auto restored = levels();
    expect(restored.rainFilm == .25F && restored.snowCover == .7F, "follow restores both channels");
    key(keys::Tab);
    pointer(1030, 263);
    pointer(1030, 263);
    pointer(1170, 133);
    expect(levels().snowCover == 0, "scene texture override suppresses surface effects");
    pointer(1174, 217);
    frame = {};
    console.draw(frame, {}, false, false);
    expect(shows("Material textures disabled") && shows("SET 100%") && shows("LIVE   0%") && shows("MANUAL"),
           "readouts distinguish requested and suppressed levels");
    pointer(904, 133);
    pointer(1030, 527);
    expect(levels().rainFilm == .25F, "restore scene clears weather overrides");
    pointer(1170, 133);
    pointer(1042, 217);
    key(keys::Escape);
    expect(!console.isOpen() && levels().rainFilm == .5F, "close retains the session edit");
    key(keys::F2);
    pointer(1190, 217, true, false);
    expect(levels().rainFilm == .5F, "reopening cannot resume an abandoned drag");
    pointer(988, 380); // Clear
    levels();
    frame = {};
    console.applySky(frame);
    expect(console.previewDaylight() && console.previewDaylight()->solarHour == 12., "clear daylight preview");
    pointer(1184, 521); // Dusk
    levels(2.);
    frame = {};
    console.applySky(frame);
    expect(console.previewDaylight() && console.previewDaylight()->solarHour > 15. &&
           console.previewDaylight()->solarHour < 16. && !frame.resetTemporalHistory,
           "dusk progresses without discarding history");
    levels(2.);
    expect(console.previewDaylight() && console.previewDaylight()->elevationDegrees < -4.,
           "dusk holds the sun below the horizon");
    pointer(988, 380);
    levels(4.);
    expect(console.previewDaylight() && console.previewDaylight()->solarHour == 12., "return to daylight");
    pointer(928, 427);
    levels();
    expect(!console.previewDaylight(), "restore exits the local light preview");
    pointer(1090, 522);
    pointer(1190, 180);
    levels();
    frame = {};
    frame.worldMeshes.resize(2);
    frame.worldMeshes[1].skyPanorama = true;
    console.applySky(frame);
    expect(frame.worldMeshes.size() == 1 && frame.resetTemporalHistory && frame.sky.enabled,
           "solar preview replaces the panorama and clears stale history");
    frame = {};
    pointer(1170, 224);
    levels();
    console.applySky(frame);
    console.draw(frame, {}, false, false);
    expect(shows("18:00") && frame.resetTemporalHistory, "quarter-hour seek and explicit history cut");
    for (const auto& text : frame.debugTexts) {
        const auto bounds = ui::UiCanvas::measureText(text.text, text.scale);
        expect(text.x >= 836 && text.x + bounds.width <= 1248 && text.y >= 66 && text.y + bounds.height <= 601,
               "solar preview labels stay inside the developer panel");
    }
    pointer(1170, 268);
    pointer(1170, 312);
    pointer(1170, 312);
    pointer(1170, 312);
    levels(9);
    const auto storm = levels(1);
    frame = {};
    console.applySky(frame);
    expect(storm.rainFilm > .9F && !frame.resetTemporalHistory, "front drives authorized surfaces continuously");
    key(keys::Down);
    key(keys::Down);
    key(keys::Enter);
    levels(5);
    frame = {};
    console.applySky(frame);
    const auto freeze = frame.sky.cloudSeconds;
    levels(2);
    console.applySky(frame);
    expect(frame.sky.cloudSeconds == freeze, "freeze stops cloud transport");
    pointer(1170, 312);
    expect(levels().snowCover > .9F, "new fronts take effect even with the clock frozen");
    pointer(1060, 565);
    pointer(765, 210, false, false);
    levels();
    frame = {};
    console.applySky(frame);
    console.draw(frame, {}, false, false);
    expect(shows("00:00") && frame.resetTemporalHistory, "clock drag clamps outside its track");

    pointer(1170, 133);
    pointer(1180, 380);
    expect(console.previewEffects() && levels().rainFilm > .9F, "rain preset replaces manual and frozen settings");
#if defined(NOVACORE_RENDER_HAS_PRECIPITATION)
    frame = {};
    frame.camera3D.enabled = true;
    console.appendPrecipitation(frame);
    expect(frame.atmosphericEffects.size() == 1 &&
           frame.atmosphericEffects.front().kind == novacore::render::RenderAtmosphericEffectKind::Rain,
           "F2 rainstorm produces falling rain");
#endif
    const auto skyOnly = console.advanceWeather(1, {}, dev::SurfaceStatus::NoReceivers);
    frame = {};
    console.applySky(frame);
    expect(skyOnly.rainFilm == 0 && frame.sky.dynamicDaylight, "local sky works without exposed surfaces");
    pointer(932, 427);
    expect(!console.previewEffects() && levels().rainFilm == .25F, "restore returns to authored config");
    pointer(980, 426);
    expect(levels().snowCover > .9F, "snow preset applies both layers and sky");
    frame = {};
    console.applySky(frame);
#if defined(NOVACORE_RENDER_HAS_PRECIPITATION)
    frame.camera3D.enabled = true;
    console.appendPrecipitation(frame);
    expect(frame.atmosphericEffects.size() == 1 &&
           frame.atmosphericEffects.front().kind == novacore::render::RenderAtmosphericEffectKind::Snow,
           "F2 snowfall produces drifting snow");
#endif
    const auto match = console.advanceWeather(0, {.25F,.7F}, dev::SurfaceStatus::Match);
    frame = {};
    frame.worldMeshes.resize(1);
    frame.worldMeshes[0].skyPanorama = true;
    console.applySky(frame);
    expect(frame.worldMeshes.size() == 1 && frame.resetTemporalHistory, "match keeps authored panorama");
    frame.camera3D.enabled = true;
    console.appendPrecipitation(frame);
    expect(frame.atmosphericEffects.empty(), "no preview precipitation in authoritative play");
    expect(match.rainFilm == 0 && match.snowCover == 0, "entering a match cancels both levels immediately");
#else
    expect(first.rainFilm == 0 && first.snowCover == 0 && !shows("WEATHER") && shows("Hit volumes"),
           "older engine keeps its original two pages and never claims live weather");
#endif
    key(keys::Escape);
    expect(!console.isOpen() && !console.update(actions, {}, false), "game input returns after close");
}

void testDirectDevRangeSelection() {
    auto actions = nemisis::input::createDefaultActionMap();
    nemisis::ui::GameMenu menu;

    press(actions, nemisis::input::key_codes::Digit1);
    menu.update(actions);

    expect(menu.screen() == nemisis::ui::GameScreen::Loading, "digit 1 starts dev range loading");
    expect(!menu.gameplayActive(), "loading is not gameplay active yet");
    menu.updateFrame(1.0);
    expect(menu.screen() == nemisis::ui::GameScreen::DevRange, "loading completes into dev range");
    expect(menu.gameplayActive(), "dev range activates gameplay");
}

void testLoadingWaitsForAssetsAndCanCancel() {
    auto actions = nemisis::input::createDefaultActionMap();
    nemisis::ui::GameMenu menu;
    menu.showLoadingScreen(nemisis::ui::GameScreen::OuterFacility);
    menu.updateFrame(10.0, false);
    expect(menu.loadingPlayableMap() && menu.loadingProgress() < 1.0F,
           "loading never enters gameplay while assets are pending");
    press(actions, nemisis::input::key_codes::Escape);
    menu.update(actions);
    expect(menu.screen() == nemisis::ui::GameScreen::MainMenu, "escape cancels while assets are pending");
    release(actions);
    menu.update(actions);
    menu.showLoadingScreen(nemisis::ui::GameScreen::DevRange);
    menu.updateFrame(10.0, false);
    expect(menu.loadingPlayableMap() && menu.loadingTarget() == nemisis::ui::GameScreen::DevRange,
           "another map can be selected while loading is gated");
    menu.updateFrame(1.0, true);
    expect(menu.screen() == nemisis::ui::GameScreen::DevRange, "ready assets permit the selected map to enter");
}

void testPrototypeSelection() {
    auto actions = nemisis::input::createDefaultActionMap();
    nemisis::ui::GameMenu menu;
    const auto checkMapRow = [&](std::string_view title, std::string_view description) {
        novacore::render::RenderFrameInfo frame;
        menu.appendRenderCommands(frame, {}, {}, {}, {}, 0, {}, {}, {}, {}, {}, {}, {}, {}, {});
        const auto shows = [&](std::string_view text) {
            return std::ranges::any_of(frame.debugTexts, [text](const auto& label) { return label.text == text; });
        };
        expect(shows(title) && shows(description), "the Play menu identifies the map and deployment type");
    };
    checkMapRow("Outer Facility", "Freight dock / Target practice");
    unsigned ordinal = 0;
    for (const auto& map : nemisis::dev::kPrototypeMaps) {
        press(actions, nemisis::input::key_codes::Right);
        menu.update(actions);
        const auto* world = menu.prototypePreview();
        expect(world && world->prototype == &map && world->id == map.slug,
            "map cycling loads the matching authored layout");
        checkMapRow(map.title, "Solo exploration   " + std::to_string(++ordinal) + " / 7");
        release(actions);
        menu.update(actions);
        press(actions, nemisis::input::key_codes::Enter);
        menu.update(actions);
        menu.updateFrame(2, true);
        expect(menu.gameplayActive() && menu.screenName() == map.title, "deploy opens selected prototype");
        menu.showMainMenu();
        release(actions);
        menu.update(actions);
    }
    press(actions, nemisis::input::key_codes::Right);
    menu.update(actions);
    expect(menu.aureliaSelected() && !menu.prototypePreview(), "cycling past the seventh map selects Aurelia");
    checkMapRow("Aurelia", "Park / Solo exploration");
    release(actions); menu.update(actions);
    press(actions, nemisis::input::key_codes::Enter); menu.update(actions);
    expect(menu.loadingPlayableMap() && menu.loadingTarget() == nemisis::ui::GameScreen::OuterFacility && menu.aureliaSelected(),
        "Aurelia begins playable map loading");
    novacore::render::RenderFrameInfo loading;
    menu.appendRenderCommands(loading, {}, {}, {}, {}, 0, {}, {}, {}, {}, {}, {}, {}, {}, {});
    expect(std::ranges::any_of(loading.debugTexts, [](const auto& text) { return text.text == "AURELIA / PARK"; }),
        "Aurelia loading uses its own park presentation");
    release(actions); menu.update(actions);
    press(actions, nemisis::input::key_codes::Escape); menu.update(actions);
    expect(menu.screen() == nemisis::ui::GameScreen::MainMenu && menu.aureliaSelected(), "cancel keeps Aurelia selected");
    release(actions); menu.update(actions);
    press(actions, nemisis::input::key_codes::Right); menu.update(actions);
    expect(!menu.aureliaSelected() && !menu.prototypePreview(), "right from Aurelia wraps to Outer Facility");
    release(actions); menu.update(actions);
    press(actions, nemisis::input::key_codes::Left); menu.update(actions);
    expect(menu.aureliaSelected(), "left from Outer Facility selects Aurelia");
    release(actions); menu.update(actions);
    press(actions, nemisis::input::key_codes::Enter); menu.update(actions);
    menu.updateFrame(2, true);
    expect(menu.screen() == nemisis::ui::GameScreen::OuterFacility && menu.screenName() == "Aurelia", "Aurelia completes loading");
    menu.selectAurelia();
    menu.showMainMenu(nemisis::ui::MenuTab::Gamemodes);
    release(actions); menu.update(actions);
    press(actions, nemisis::input::key_codes::Enter); menu.update(actions);
    expect(!menu.aureliaSelected() && menu.consumeLocalDuelRequest(), "local duel clears Aurelia selection");
    menu.showAureliaLoadError();
    novacore::render::RenderFrameInfo errorFrame;
    menu.appendRenderCommands(errorFrame, {}, {}, {}, {}, 0, {}, {}, {}, {}, {}, {}, {}, {}, {});
    expect(menu.aureliaSelected() && menu.screen() == nemisis::ui::GameScreen::MainMenu && menu.selectedIndex() == 0 &&
        std::ranges::any_of(errorFrame.debugTexts, [](const auto& text) { return text.text == "Aurelia could not load. Check the game log."; }),
        "Aurelia load failure returns to a retryable selection and explains the failure");
    menu.selectAurelia();
    menu.showMainMenu();
    release(actions);
    nemisis::settings::GameSettings settings;
    auto loadout = nemisis::weapons::defaultPrototypeLoadout();
    nemisis::weapons::AttachmentRegistry attachments;
    menu.update(actions, settings, loadout, attachments, {1000, 515, true, true, true, false});
    expect(!menu.aureliaSelected() && menu.consumePrivateMatchRequest() && menu.prototypePreview(),
        "private match clears Aurelia and selects its match map");
    menu.selectAurelia();
    nemisis::dev::GreyboxWorld city;
    city.authored = true;
    city.id = "aurelia-study";
    menu.setMatchWorld(city);
    menu.showOuterFacility();
    expect(menu.aureliaSelected() && menu.screenName() == "Aurelia" && !menu.prototypePreview(),
           "server deployment names the authored world without copying it into a prototype");
    menu.setMatchWorld({});
    expect(!menu.aureliaSelected(), "server map selection clears Aurelia");
    menu.selectPrototype(&nemisis::dev::kPrototypeMaps.back());
    menu.showMainMenu(nemisis::ui::MenuTab::Gamemodes);
    release(actions);
    menu.update(actions);
    press(actions, nemisis::input::key_codes::Enter);
    menu.update(actions);
    expect(!menu.prototypePreview() && menu.consumeLocalDuelRequest() &&
        menu.loadingTarget() == nemisis::ui::GameScreen::OuterFacility,
        "joining a local duel clears the solo map selection while awaiting the server");
}

void testMenuConfirmAndBack() {
    auto actions = nemisis::input::createDefaultActionMap();
    nemisis::ui::GameMenu menu;

    press(actions, nemisis::input::key_codes::E);
    menu.update(actions);
    release(actions);
    menu.update(actions);

    press(actions, nemisis::input::key_codes::Enter);
    menu.update(actions);
    expect(menu.screen() == nemisis::ui::GameScreen::Loading, "confirming gamemode starts loading");
    menu.updateFrame(1.0);
    expect(menu.screen() == nemisis::ui::GameScreen::OuterFacility && menu.consumeLocalDuelRequest() &&
        !menu.consumeLocalDuelRequest(), "the first mode joins a local duel in the playable facility once");

    release(actions);
    menu.update(actions);
    press(actions, nemisis::input::key_codes::Escape);
    menu.update(actions);
    expect(menu.screen() == nemisis::ui::GameScreen::OuterFacility && menu.trainingPaused(), "escape opens pause without leaving the facility");
}

void testTrainingPauseReturnsToTheLoadedRange() {
    using namespace nemisis;
    ui::GameMenu menu(false);
    auto actions = input::createDefaultActionMap();
    settings::GameSettings settings;
    weapons::AttachmentRegistry attachments;
    auto loadout = weapons::defaultPrototypeLoadout();
    const auto key = [&](std::uint16_t code) {
        press(actions, code);
        menu.update(actions, settings, loadout, attachments);
        release(actions);
        menu.update(actions, settings, loadout, attachments);
    };
    menu.showDevRange();
    key(input::key_codes::Escape);
    expect(menu.screen() == ui::GameScreen::DevRange && !menu.gameplayActive(),
           "opening local pause keeps the training range loaded and stops gameplay");
    key(input::key_codes::Down);
    key(input::key_codes::Enter);
    const auto initial = settings.mouse.sensitivityX;
    key(input::key_codes::Right);
    expect(settings.mouse.sensitivityX > initial && !menu.gameplayActive(),
           "training settings adjust the live game settings while paused");
    key(input::key_codes::Escape);
    expect(menu.selectedIndex() == 1, "closing settings restores focus to its pause row");
    key(input::key_codes::Up);
    key(input::key_codes::Enter);
    expect(menu.screen() == ui::GameScreen::DevRange && menu.gameplayActive(),
           "resume returns directly to the loaded firing range");
    key(input::key_codes::Escape);
    key(input::key_codes::Up);
    key(input::key_codes::Up);
    key(input::key_codes::Enter);
    expect(menu.quitRequested(), "quit from the pause menu requests application exit");
}

void testDebugToggle() {
    auto actions = nemisis::input::createDefaultActionMap();
    nemisis::ui::GameMenu menu;

    nemisis::ui::FramePacing stats;
    auto now=nemisis::ui::FramePacing::Clock::time_point{};
    stats.record(now);
    stats.record(now);
    expect(!stats.count,"first frame and duplicate timestamp are not samples");
    for (int i=0;i<240;++i) stats.record(now+=std::chrono::milliseconds(i<237?5:25));
    stats.summarize();
    expect(stats.count==240 && stats.p99==25 && stats.late==3 && stats.peak==25 &&
           stats.fps>190 && stats.fps<191,"weighted FPS, 165 Hz misses and nearest-rank p99");
    for (int i=0;i<240;++i) stats.record(now+=std::chrono::milliseconds(4));
    stats.summarize();
    expect(stats.late==0 && stats.recent(239)==4 && stats.fps==250,"frame history wraps");
    expect(menu.debugOverlayEnabled(), "debug overlay starts enabled");
    press(actions, nemisis::input::key_codes::F1);
    menu.update(actions);
    expect(!menu.debugOverlayEnabled(), "F1 toggles debug overlay");
}

void testTrainingPauseRoutesAndFocus() {
    using namespace nemisis;
    ui::GameMenu menu(false);
    auto actions = input::createDefaultActionMap();
    settings::GameSettings settings;
    weapons::AttachmentRegistry attachments;
    auto loadout = weapons::defaultPrototypeLoadout();
    bool local = true;
    const auto step = [&](novacore::platform::InputSnapshot snapshot, ui::MenuPointerState pointer = {}) {
        actions.update(snapshot);
        menu.update(actions, settings, loadout, attachments, pointer, local);
    };
    const auto pad = [&](std::uint16_t code) {
        novacore::platform::InputSnapshot snapshot;
        snapshot.setButton({novacore::platform::InputControlKind::GamepadButton, code}, true,
                           novacore::platform::InputDeviceKind::Controller);
        step(snapshot);
        step({});
    };
    menu.showDevRange();
    pad(input::gamepad_buttons::B);
    expect(menu.gameplayActive(), "the local range retains its B dash/slide action");
    pad(input::gamepad_buttons::Start);
    expect(menu.trainingPaused() && menu.selectedIndex() == 0, "Start opens pause with resume focused");
    pad(input::gamepad_buttons::DPadDown);
    pad(input::gamepad_buttons::A);
    expect(menu.tab() == ui::MenuTab::Settings && menu.selectedIndex() == 0, "controller opens the first setting");
    pad(input::gamepad_buttons::B);
    expect(menu.trainingPaused() && menu.selectedIndex() == 1, "B restores Settings-row focus");
    pad(input::gamepad_buttons::B);
    expect(menu.gameplayActive(), "B from the pause root resumes the range");
    novacore::platform::InputSnapshot middle;
    middle.setButton({novacore::platform::InputControlKind::MouseButton, input::mouse_codes::Middle},
                     true, novacore::platform::InputDeviceKind::KeyboardMouse);
    step(middle);
    step({}, {130,375,true,true,true});
    expect(menu.tab() == ui::MenuTab::Settings, "a pointer can open training settings");
#if defined(NOVACORE_RENDER_HAS_LOCAL_MIST)
    menu.setVulkanGraphicsAvailable(true);
#endif
    step({}, {640,205,true,true,true});
#if defined(NOVACORE_RENDER_HAS_LOCAL_MIST)
    pad(input::gamepad_buttons::DPadUp);
    pad(input::gamepad_buttons::DPadRight);
    expect(menu.trainingPaused() && settings.video.localMistEnabled && settings.video.trainingFogEnabled,
           "pause graphics can switch fog lighting without changing the training fog toggle");
#endif
    pad(input::gamepad_buttons::B);
    expect(menu.trainingPaused() && menu.tab() == ui::MenuTab::Settings && menu.selectedIndex() == 7,
        "back from training Graphics preserves the preferences focus and pause state");
    step({}, {1100,100,true,false});
    step({}, {1100,100,true,true,true});
    expect(menu.trainingPaused() && menu.selectedIndex() == 1, "pointer Back restores the pause focus");
    step({}, {130,312,true,false});
    step({}, {130,312,true,true,true});
    expect(menu.gameplayActive(), "the pointer resumes the loaded range");
    local = false;
    pad(input::gamepad_buttons::Start);
    expect(menu.trainingPaused(), "an external session can open the pause overlay");
    pad(input::gamepad_buttons::B);
    expect(menu.screen() == ui::GameScreen::DevRange && !menu.trainingPaused(), "back closes the pause overlay");
}

void testDuelRetryPreservesFocus() {
    using namespace nemisis;
    auto actions = input::createDefaultActionMap();
    ui::GameMenu menu;
    settings::GameSettings settings;
    weapons::AttachmentRegistry attachments;
    attachments.registerPrototypeAttachments();
    auto loadout = weapons::defaultPrototypeLoadout();
    ui::MenuPointerState pointer{120, 240, true};
    const auto update = [&] { menu.update(actions, settings, loadout, attachments, pointer); };
    const auto button = [&](std::uint16_t code) {
        novacore::platform::InputSnapshot snapshot;
        snapshot.setButton({novacore::platform::InputControlKind::GamepadButton, code}, true,
                           novacore::platform::InputDeviceKind::Controller);
        actions.update(snapshot);
        update();
        release(actions);
        update();
    };
    button(input::gamepad_buttons::RightShoulder);
    button(input::gamepad_buttons::A);
    expect(menu.consumeLocalDuelRequest(), "controller A issues the first local duel join");
    // The pointer is over a preview row when the loading screen is dismissed.
    pointer.y = 300;
    update();
    button(input::gamepad_buttons::B);
    expect(menu.screen() == ui::GameScreen::MainMenu && menu.tab() == ui::MenuTab::Gamemodes &&
           menu.selectedIndex() == 0, "a stationary pointer preserves Join focus after controller cancel");

    pointer.y = 240;
    update();
    press(actions, input::key_codes::Enter);
    update();
    expect(menu.consumeLocalDuelRequest(), "keyboard can start a new join after cancel");
    release(actions);
    menu.updateFrame(1.0, true);
    pointer.available = false; // Relative gameplay input hides the menu pointer.
    update();
    menu.showDuelConnectionError();
    update();
    pointer = {120, 360, true};
    update();
    expect(menu.selectedIndex() == 0, "a stationary pointer preserves Join focus after a connection error");
    button(input::gamepad_buttons::A);
    expect(menu.screen() == ui::GameScreen::Loading && menu.consumeLocalDuelRequest() &&
           !menu.consumeLocalDuelRequest(), "retry issues exactly one duel request after a connection error");
}

void testPlayModeEntries() {
    using namespace nemisis;
    auto actions = input::createDefaultActionMap();
    settings::GameSettings settings;
    auto loadout = weapons::defaultPrototypeLoadout();
    weapons::AttachmentRegistry attachments;
    ui::GameMenu menu;
    menu.update(actions, settings, loadout, attachments, {900, 315, true, true, true, false});
    expect(menu.tab() == ui::MenuTab::Gamemodes, "game modes button opens the real mode list");
    menu.showMainMenu();
    menu.update(actions, settings, loadout, attachments, {1110, 315, true, true, true, false});
    expect(menu.loadingPlayableMap() && menu.consumeLocalDuelRequest(), "local duel button requests the real local server");
}

void testLobbyPreparationIndicator() {
    using namespace nemisis;
    ui::GameMenu menu(false);
    novacore::render::RenderFrameInfo frame;
    menu.appendRenderCommands(frame, {}, {}, {}, {}, 0, {}, {}, {}, {}, {}, {}, {}, {}, {});
    const auto contains = [](const auto& texts) { return std::ranges::any_of(texts, [](const auto& t) {
        return t.text == "PREPARING LOBBY";
    }); };
    expect(contains(frame.debugTexts), "empty lobby displays preparation feedback");
    frame.debugTexts.clear(); frame.camera3D.enabled = true;
    frame.worldMeshes.emplace_back();
    menu.appendRenderCommands(frame, {}, {}, {}, {}, 0, {}, {}, {}, {}, {}, {}, {}, {}, {});
    expect(!contains(frame.debugTexts), "ready lobby removes preparation feedback");
}

void testModePreviewBack() {
    using namespace nemisis;
    auto actions = input::createDefaultActionMap();
    ui::GameMenu menu;
    menu.showTeamDeathmatch();
    press(actions, input::key_codes::Escape);
    menu.update(actions);
    expect(menu.screen() == ui::GameScreen::MainMenu, "Escape exits team deathmatch preview");
    release(actions); menu.update(actions);
    menu.showControl();
    novacore::platform::InputSnapshot pad;
    pad.setButton({novacore::platform::InputControlKind::GamepadButton, input::gamepad_buttons::B}, true,
        novacore::platform::InputDeviceKind::Controller);
    actions.update(pad); menu.update(actions);
    expect(menu.screen() == ui::GameScreen::MainMenu, "controller Back exits control preview");
}

void testDebugPageCycle() {
    auto actions = nemisis::input::createDefaultActionMap();
    nemisis::ui::GameMenu menu;

    expect(menu.debugPage() == nemisis::ui::DebugPage::Gameplay, "debug page starts at gameplay");
    press(actions, nemisis::input::key_codes::Tab);
    menu.update(actions);
    expect(menu.debugPage() == nemisis::ui::DebugPage::Network, "tab cycles to network page");

    release(actions);
    menu.update(actions);
    press(actions, nemisis::input::key_codes::Tab);
    menu.update(actions);
    expect(menu.debugPage() == nemisis::ui::DebugPage::Assets, "tab cycles to assets page");
    release(actions); menu.update(actions);
    press(actions, nemisis::input::key_codes::Tab); menu.update(actions);
    expect(menu.debugPage() == nemisis::ui::DebugPage::Rendering, "tab cycles to rendering page");
    release(actions); menu.update(actions);
    press(actions, nemisis::input::key_codes::Tab); menu.update(actions);
    expect(menu.debugPage() == nemisis::ui::DebugPage::Gameplay, "tab wraps to gameplay page");
}

void testMenuTabsSettingsAndLoadoutMutateRuntimeData() {
    auto actions = nemisis::input::createDefaultActionMap();
    nemisis::ui::GameMenu menu;
    nemisis::settings::GameSettings settings{};
    nemisis::weapons::AttachmentRegistry attachments;
    attachments.registerPrototypeAttachments();
    auto loadout = nemisis::weapons::defaultPrototypeLoadout();

    press(actions, nemisis::input::key_codes::Right);
    menu.update(actions, settings, loadout, attachments);
    release(actions);
    menu.update(actions, settings, loadout, attachments);
    press(actions, nemisis::input::key_codes::E);
    menu.update(actions, settings, loadout, attachments);
    release(actions);
    menu.update(actions, settings, loadout, attachments);
    press(actions, nemisis::input::key_codes::E);
    menu.update(actions, settings, loadout, attachments);
    expect(menu.tab() == nemisis::ui::MenuTab::Loadout, "E cycles to loadout tab");

    release(actions);
    menu.update(actions, settings, loadout, attachments);
    const auto originalWeapon = loadout.weaponId;
    press(actions, nemisis::input::key_codes::Right);
    menu.update(actions, settings, loadout, attachments);
    expect(loadout.weaponId != originalWeapon, "right arrow cycles selected weapon in loadout tab");

    release(actions);
    menu.update(actions, settings, loadout, attachments);
    press(actions, nemisis::input::key_codes::E);
    menu.update(actions, settings, loadout, attachments);
    release(actions);
    menu.update(actions, settings, loadout, attachments);
    press(actions, nemisis::input::key_codes::E);
    menu.update(actions, settings, loadout, attachments);
    expect(menu.tab() == nemisis::ui::MenuTab::Settings, "E cycles to settings tab");

    release(actions);
    menu.update(actions, settings, loadout, attachments);
    const float originalSensitivity = settings.mouse.sensitivityX;
    press(actions, nemisis::input::key_codes::Right);
    menu.update(actions, settings, loadout, attachments);
    expect(settings.mouse.sensitivityX > originalSensitivity, "right arrow adjusts mouse sensitivity live");
    const auto editedSettings = settings;
    release(actions);
    menu.update(actions, settings, loadout, attachments);
    press(actions, nemisis::input::key_codes::Escape);
    menu.update(actions, settings, loadout, attachments);
    expect(menu.screen() == nemisis::ui::GameScreen::MainMenu && menu.tab() == nemisis::ui::MenuTab::Play &&
        menu.selectedIndex() == 0 && !menu.quitRequested(), "back from settings returns focus to map deployment");
    expect(settings == editedSettings && menu.prototypePreview() && menu.prototypePreview()->id == "helion",
        "back retains edited settings and the selected lore map");
    release(actions);
    menu.update(actions, settings, loadout, attachments);
    press(actions, nemisis::input::key_codes::Enter);
    menu.update(actions, settings, loadout, attachments);
    menu.updateFrame(2, true);
    expect(menu.gameplayActive() && menu.screenName() == "Helion Station",
        "the selected map deploys immediately after leaving settings");
}

void testPointerNavigationActivatesMenuRows() {
    auto actions = nemisis::input::createDefaultActionMap();
    nemisis::ui::GameMenu menu;
    menu.setVulkanGraphicsAvailable(true);
    nemisis::settings::GameSettings settings{};
    nemisis::weapons::AttachmentRegistry attachments;
    attachments.registerPrototypeAttachments();
    auto loadout = nemisis::weapons::defaultPrototypeLoadout();

    menu.update(actions, settings, loadout, attachments, nemisis::ui::MenuPointerState{
        390.0F,
        40.0F,
        true,
        true,
        true,
        false,
    });
    expect(menu.tab() == nemisis::ui::MenuTab::Loadout, "pointer click selects loadout tab");

    const auto originalWeapon = loadout.weaponId;
    menu.update(actions, settings, loadout, attachments, nemisis::ui::MenuPointerState{
        220.0F,
        232.0F,
        true,
        true,
        true,
        false,
    });
    expect(loadout.weaponId != originalWeapon, "pointer click activates selected loadout row");

    menu.update(actions, settings, loadout, attachments, nemisis::ui::MenuPointerState{
        680.0F,
        40.0F,
        true,
        true,
        true,
        false,
    });
    expect(menu.tab() == nemisis::ui::MenuTab::Settings, "pointer click selects settings tab");

    const float originalSensitivity = settings.mouse.sensitivityX;
    menu.update(actions, settings, loadout, attachments, nemisis::ui::MenuPointerState{
        440.0F,
        281.0F,
        true,
        true,
        true,
        false,
    });
    expect(settings.mouse.sensitivityX > originalSensitivity, "pointer click adjusts settings row");

    menu.update(actions, settings, loadout, attachments, nemisis::ui::MenuPointerState{
        710.0F, 407.0F, true, true, true, false,
    });
    expect(!settings.gameplay.showHitMarkers && settings.gameplay.showDamageNumbers,
        "hit markers can be toggled independently from damage numbers");
    const float initialMotion = settings.gameplay.screenShakeScale;
    menu.update(actions, settings, loadout, attachments, {440.0F, 533.0F, true, true, true, false});
    expect(menu.selectedIndex() == 6U && settings.gameplay.screenShakeScale > initialMotion,
        "camera motion can be adjusted in the playable settings menu");
    menu.update(actions, settings, loadout, attachments, {710.0F, 539.0F, true, true, true, false});
    expect(menu.selectedIndex() == 0U, "the graphics row opens the graphics page");
    menu.update(actions, settings, loadout, attachments, {450.0F, 456.0F, true, true, true, false});
    expect(menu.selectedIndex() == 4U && !settings.video.bloomEnabled, "bloom can be disabled from graphics settings");

    novacore::platform::InputSnapshot controllerBack;
    controllerBack.setButton({novacore::platform::InputControlKind::GamepadButton, nemisis::input::gamepad_buttons::B},
        true, novacore::platform::InputDeviceKind::Controller);
    actions.update(controllerBack);
    menu.update(actions, settings, loadout, attachments);
    expect(menu.tab() == nemisis::ui::MenuTab::Settings && menu.selectedIndex() == 7,
        "controller B returns from Graphics to the preference row that opened it");
    release(actions);
    actions.update(controllerBack);
    menu.update(actions, settings, loadout, attachments);
    expect(menu.tab() == nemisis::ui::MenuTab::Play && menu.selectedIndex() == 0,
        "the second controller B returns from settings to the map row");
    release(actions);
    press(actions, nemisis::input::key_codes::Left);
    menu.update(actions, settings, loadout, attachments);
    expect(menu.aureliaSelected() && !menu.prototypePreview(), "left selects Aurelia");
    release(actions);
    press(actions, nemisis::input::key_codes::Right);
    menu.update(actions, settings, loadout, attachments);
    expect(!menu.prototypePreview() && !menu.aureliaSelected(), "right returns to Outer Facility");
    release(actions);
    menu.update(actions, settings, loadout, attachments, {1000, 365, true, true, true, false});
    expect(menu.loadingPlayableMap(), "the first Play row starts loading the facility");
    menu.updateFrame(1.0);
    expect(menu.screen() == nemisis::ui::GameScreen::OuterFacility && menu.gameplayActive(), "facility enters real gameplay");
    press(actions, nemisis::input::key_codes::Escape);
    menu.update(actions);
    expect(menu.trainingPaused(), "facility opens pause");
    release(actions); menu.update(actions);
    press(actions, nemisis::input::key_codes::Up); menu.update(actions);
    release(actions); menu.update(actions);
    press(actions, nemisis::input::key_codes::Enter); menu.update(actions);
    expect(menu.screen() == nemisis::ui::GameScreen::MainMenu, "return to lobby leaves the facility");
    release(actions);
    menu.update(actions, settings, loadout, attachments, {1000, 416, true, true, true, false});
    menu.updateFrame(1.0);
    expect(menu.screen() == nemisis::ui::GameScreen::DevRange, "the second Play row enters the original range");
    menu.showMainMenu(nemisis::ui::MenuTab::Play);
    const nemisis::ui::MenuPointerState hovering{1000.0F, 365.0F, true, false, false, false};
    menu.update(actions, settings, loadout, attachments, hovering);
    press(actions, nemisis::input::key_codes::Down);
    menu.update(actions, settings, loadout, attachments, hovering);
    expect(menu.selectedIndex() == 1U, "a stationary pointer preserves keyboard focus");
    menu.update(actions, settings, loadout, attachments, {1000.0F, 515.0F, true, true, true, false});
    expect(menu.consumePrivateMatchRequest() && !menu.consumePrivateMatchRequest() &&
        menu.loadingPlayableMap() && menu.prototypePreview() && menu.prototypePreview()->prototype->slug == "nysa",
        "private match schedules one local roster on Nysa from the normal Play menu");
    const auto shows = [&](std::string_view text) {
        novacore::render::RenderFrameInfo frame;
        menu.appendRenderCommands(frame, {}, {}, {}, {}, 0, {}, {}, {}, {}, {}, {}, {}, {}, {});
        return std::ranges::any_of(frame.debugTexts, [text](const auto& label) { return label.text == text; });
    };
    menu.showMatchError(nemisis::ui::MatchError::PrivateSpawn);
    expect(menu.screen() == nemisis::ui::GameScreen::MainMenu && menu.tab() == nemisis::ui::MenuTab::Play &&
           menu.selectedIndex() == 3 && shows("Team spawn blocked. Check the map in Studio."),
           "blocked private spawns explain the map problem and focus retry");
    press(actions, nemisis::input::key_codes::Enter);
    menu.update(actions);
    expect(menu.loadingPlayableMap() && menu.consumePrivateMatchRequest() && !menu.consumeLocalDuelRequest(),
           "retry stays in the private session");
    release(actions);
    menu.showMatchError(nemisis::ui::MatchError::PrivateSession);
    expect(shows("Private match failed. Check the game log."), "private failures do not suggest a server");
    menu.showDuelConnectionError();
    expect(menu.tab() == nemisis::ui::MenuTab::Gamemodes &&
           shows("Local server unavailable. Start the server and join again."), "network errors keep duel guidance");
    menu.showMainMenu();
    expect(!shows("Private match failed. Check the game log.") && shows("Nysa-3 / 2v2 / 3 bots"),
           "returning to Play clears transient errors and explains the roster");
    menu.update(actions, settings, loadout, attachments, {1000.0F, 612.0F, true, true, true, false});
    expect(menu.quitRequested(), "Exit to desktop requests an orderly shutdown");
}

void testArmoryCardsAndSettingsControls() {
    using namespace nemisis;
    ui::GameMenu menu(false);
    auto actions = input::createDefaultActionMap();
    settings::GameSettings settings;
    auto loadout = weapons::defaultPrototypeLoadout();
    weapons::AttachmentRegistry attachments;
    attachments.registerPrototypeAttachments();
    const auto click = [&](float x, float y) {
        menu.update(actions,settings,loadout,attachments,{x,y,true,true,true,false});
    };
    menu.showMainMenu(ui::MenuTab::Loadout);
    menu.showMainMenu(ui::MenuTab::Character);
    click(1010,450);
    expect(menu.operatorPreviewYaw() == 180.F, "the operator viewer can inspect the live model from behind");
    menu.showMainMenu(ui::MenuTab::Loadout);
    expect(menu.operatorPreviewYaw() == 0.F, "inspection orientation is confined to the operator tab");
    click(830,610);
    expect(loadout.weaponId=="sidearm_01" && menu.selectedIndex()==0,
           "the third armory portrait equips the sidearm and focuses the weapon");
    novacore::render::RenderFrameInfo frame;
    menu.appendRenderCommands(frame,{},{},{},{},0,{},{},{},{},settings,loadout,attachments,{},{});
    expect(std::ranges::any_of(frame.debugTexts,[](const auto& text){return text.text=="Cyclic rate";}),
           "the focused weapon displays its own data");
    menu.showMainMenu(ui::MenuTab::Settings);
    click(450,205);
    expect(menu.selectedIndex()==2,"the Interface category focuses HUD scale");
    click(636,309);
    expect(settings.video.hudScale==.75F,"a track press applies HUD scale at its lower bound");
    menu.update(actions,settings,loadout,attachments,{1000,310,true,true,false,false});
    expect(std::abs(settings.video.hudScale-1.35F)<.0001F,
           "dragging beyond the slider reaches its persisted upper bound");
    menu.update(actions,settings,loadout,attachments,{1000,310,true,false,false,true});
    click(640,205);
    expect(menu.selectedIndex()==0,"the Graphics category opens its first graphics setting");
}

void testGraphicsMenuAppliesOnlyAvailableChoices() {
    using namespace nemisis;
    ui::GameMenu menu(false);
    auto actions = input::createDefaultActionMap();
    settings::GameSettings settings;
    auto loadout = weapons::defaultPrototypeLoadout();
    weapons::AttachmentRegistry attachments;
    novacore::render::RenderBackendFrameStats stats;
    stats.swapchainWidth = 1280;
    stats.swapchainHeight = 720;
#if defined(NOVACORE_RENDER_HAS_MATERIAL_ANISOTROPY)
    stats.materialAnisotropyEnabled = 4;
    stats.materialAnisotropySupported = 7.5F;
#endif
    stats.materialImageBudgetBytes = 1024ULL * 1024 * 1024;
    stats.residentMaterialImageBytes = 512ULL * 1024 * 1024;
    stats.materialImageBudgetRejectCount = 37;
#if defined(NOVACORE_RENDER_HAS_MATERIAL_MIP_REDUCTION)
    stats.residentReducedMaterialImageCount = 3;
#endif
    const auto click = [&](float x, float y) {
        menu.update(actions, settings, loadout, attachments, {x,y,true,true,true,false});
    };
    const auto shows = [&](std::string_view text) {
        novacore::render::RenderFrameInfo frame;
        menu.appendRenderCommands(frame,{},{},{},{},0,{},{},stats,{},settings,loadout,attachments,{},{});
        return std::ranges::find(frame.debugTexts, text, &novacore::render::DebugText::text) != frame.debugTexts.end();
    };
    menu.showMainMenu(ui::MenuTab::Settings);
    click(640, 205);
    expect(shows("Graphics options require an active Vulkan renderer."), "video options show renderer availability");
    menu.setVulkanGraphicsAvailable(true);
    click(690, 288);
    expect(settings.video.shadowMethod == settings::ShadowMethod::SunAndContact, "left arrow chooses previous shadow method");
    click(870, 288);
    expect(settings.video.shadowMethod == settings::ShadowMethod::SceneDefault, "right arrow restores shadow method");
    click(430, 288);
    expect(settings.video.shadowMethod == settings::ShadowMethod::Off, "row cycles the shadow method");
    press(actions, input::key_codes::Down);
    menu.update(actions, settings, loadout, attachments);
    press(actions, input::key_codes::Right);
    menu.update(actions, settings, loadout, attachments);
    expect(settings.video.shadowResolution == 512, "keyboard adjusts real shadow map resolution");
    release(actions);
    click(430, 372);
#if defined(NOVACORE_RENDER_HAS_FXAA)
    expect(settings.video.fxaaEnabled && !settings.video.temporalEnabled && shows("FXAA"), "single-frame smoothing on Standard");
    click(430, 372);
    expect(!settings.video.fxaaEnabled && settings.video.temporalEnabled && shows("TAA") &&
           settings.video.worldQuality == settings::WorldQuality::Balanced && shows("Restart to activate HDR and TAA"),
           "temporal AA requests a history target and reports the pending restart");
    click(430, 372);
    expect(settings.video.fxaaEnabled && settings.video.temporalEnabled && shows("TAA + FXAA"), "combined smoothing");
    click(430, 372);
    expect(!settings.video.fxaaEnabled && !settings.video.temporalEnabled, "AA wraps to off");
    settings.video.worldQuality = settings::WorldQuality::Standard;
#else
    expect(!settings.video.fxaaEnabled && shows("Unavailable") &&
        shows("This renderer version has no antialiasing pass."), "the pinned renderer shows AA as read-only and unavailable");
#endif
    click(430, 414);
    expect(shows("Resident 512 / 1024 MiB active"), "the budget row shows actual renderer residency and capacity");
#if defined(NOVACORE_RENDER_HAS_MATERIAL_MIP_REDUCTION)
    expect(shows("Reduced images 3   Total rejections 37"), "the budget reports reduced resident images and cumulative rejections");
#else
    expect(shows("Total rejections 37"), "the older renderer reports cumulative rejections without a reduction counter");
#endif
    stats.materialImageBudgetBytes = 0;
    expect(shows("Waiting for image budget status"), "missing renderer status is not shown as a zero cap");
    stats.materialImageBudgetBytes = 1024ULL * 1024 * 1024;
#if defined(NOVACORE_RENDER_HAS_MATERIAL_IMAGE_BUDGET)
    expect(settings.video.materialImageBudgetMiB == 256 && shows("256 MiB"), "low VRAM tier");
    click(690, 414);
    click(690, 414);
    expect(settings.video.materialImageBudgetMiB == UINT32_MAX && shows("Maximum") && shows("Resident 512 / 1024 MiB active"),
           "device maximum is distinct from active capacity");
    click(430, 414);
    click(430, 414);
    click(430, 414);
    expect(settings.video.materialImageBudgetMiB == 512 && shows("512 MiB"),
        "a capable renderer explains the startup budget and reduced detail");
#else
    expect(settings.video.materialImageBudgetMiB == 0 && shows("Automatic"), "the pinned renderer provides budget status only");
#endif
    click(430, 456);
    expect(!settings.video.bloomEnabled, "the bloom row remains reachable above the filtering row");
    click(430, 498);
    expect(shows("Anisotropic filtering"), "filtering has its own row in the image column");
#if defined(NOVACORE_RENDER_HAS_MATERIAL_ANISOTROPY)
    expect(settings.video.materialAnisotropy == 8 && shows("8x") &&
        shows("Active 4x    Device limit 7.5x"),
        "the selected startup cap is separate from the current and supported filtering limits");
    for (const auto next : {16U, 1U, 4U}) {
        click(430, 498);
        expect(settings.video.materialAnisotropy == next, "filter tiers wrap from 16x to 1x");
    }
    press(actions, input::key_codes::Left);
    menu.update(actions, settings, loadout, attachments);
    expect(settings.video.materialAnisotropy == 1 && shows("1x"), "keyboard can disable anisotropy");
    release(actions);
    stats.materialAnisotropySupported = 1;
    stats.materialAnisotropyEnabled = 1;
    expect(shows("Anisotropy is unavailable on this device."), "a device without anisotropy reports its fallback");
#else
    expect(settings.video.materialAnisotropy == 4 && shows("This renderer version uses fixed texture filtering.") &&
        !shows("Left / Right    Adjust"), "the pinned renderer leaves the profile preference unchanged");
#endif
    click(430, 540);
    expect(!settings.video.frustumCullingEnabled, "frustum culling toggles on the last row");
    click(830, 590);
    expect(menu.selectedIndex() == 7 && shows("Next >"), "next scroll control reaches later options");
    menu.update(actions, settings, loadout, attachments, {430, 330, true, false, false, false});
    expect(menu.selectedIndex() == 8, "hover focuses the second row on the new page");
    click(430, 330);
    expect(menu.selectedIndex() == 8 && !settings.video.skyReflectionsEnabled, "click keeps the hovered row and changes its setting");
    click(280, 590);
    expect(menu.selectedIndex() == 6, "previous scroll control returns to preceding rows");
    press(actions, input::key_codes::Down);
    menu.update(actions, settings, loadout, attachments);
    expect(menu.selectedIndex() == 7, "keyboard focus scrolls to the next option");
    release(actions);
    menu.update(actions, settings, loadout, attachments, {430, 330, true, false, false, false, -1.0F});
    expect(menu.selectedIndex() == 8, "mouse wheel advances video focus");
    menu.update(actions, settings, loadout, attachments, {430, 330, true, false, false, false, 1.0F});
    expect(menu.selectedIndex() == 7, "mouse wheel reverses video focus");
    click(430, 288);
    expect(!settings.video.meshRangeCullingEnabled, "range culling is reachable");
#if defined(NOVACORE_RENDER_HAS_LOCAL_LIGHTS)
    click(430, 372);
    expect(!settings.video.trainingFogEnabled, "height fog toggles");
#endif
#if defined(NOVACORE_RENDER_HAS_SOLAR_SKY) || defined(NOVACORE_RENDER_HAS_ATMOSPHERIC_EFFECTS)
    click(430, 414);
    expect(!settings.video.atmosphericEffectsEnabled, "weather toggles");
#endif
    click(430, 456);
    click(430, 498);
    click(430, 540);
    expect(!settings.video.gtaoEnabled && settings.video.worldQuality == settings::WorldQuality::Balanced && !settings.video.ssrEnabled,
           "contact, world quality and reflection switches each update their own preference");
    click(430, 498);
    expect(settings.video.worldQuality == settings::WorldQuality::Quality && shows("World rendering"), "native HDR");
    click(430, 498);
    expect(settings.video.worldQuality == settings::WorldQuality::Standard, "standard renderer");
    click(830, 590);
    click(430, 288);
    click(430, 330);
    expect(!settings.video.indirectLightEnabled && settings.video.reducedMotion,
           "indirect lighting and motion reduction are reachable on the third page");
    stats.linearHdrActive = true;
    stats.worldRenderWidth = 1536;
    stats.worldRenderHeight = 864;
#if defined(NOVACORE_RENDER_HAS_PIPELINED_MATERIAL_UPLOADS)
    click(430, 372);
    expect(settings.video.pipelinedMaterialUploads && shows("Texture upload overlap") &&
           shows("Active mode   Serial") && shows("Requires Balanced or Quality"),
           "a pending texture preference must not claim to be active");
    stats.materialUploads.enabled = true;
    stats.materialUploads.pending = 2;
    stats.materialUploads.peakPending = 6;
    stats.materialUploads.peakStagingBytes = 2U * 1024 * 1024;
    stats.materialUploads.submissions = 32;
    stats.materialUploads.pressureWaits = 1;
    click(430, 372);
    expect(!settings.video.pipelinedMaterialUploads && shows("Active   In flight 2   Peak 6") &&
           shows("Peak staging 2048 KiB") && shows("Queued 32   Pressure waits 1"),
           "show startup counters separately from a changed preference");
#endif
#if defined(NOVACORE_RENDER_HAS_PIPELINED_MATERIAL_UPLOADS)
    click(430, 414);
    expect(shows("Performance") && settings.video.hdrScalePercent == 60 &&
        settings.video.reducedMotion && settings.video.frustumCullingEnabled,
        "performance saves 60 percent scale and preserves accessibility");
    click(430, 414);
    click(430, 414);
    expect(shows("Ultra") && settings.video.shadowResolution == 2048 &&
        settings.video.materialAnisotropy == 16 && settings.video.hdrScalePercent == 0,
        "ultra restores full resolution and higher filtering");
    click(430, 456);
    click(430, 498);
    expect(shows("Custom") && settings.video.hdrScalePercent == 50 && settings.video.shadowDistanceMeters == 15,
        "manual overrides identify a custom configuration");
#endif
#if defined(NOVACORE_RENDER_HAS_LOCAL_MIST)
    // The number of rows before fog lighting depends on renderer capabilities.
    const auto adjust = [&](std::uint16_t key) {
        press(actions, key);
        menu.update(actions, settings, loadout, attachments);
        release(actions);
        menu.update(actions, settings, loadout, attachments);
    };
    click(640, 205);
    adjust(input::key_codes::Up);
    expect(shows("Fog lighting") && shows("Height fog"), "the default keeps the map's height fog");
    stats.linearHdrActive = false;
    adjust(input::key_codes::Right);
    expect(settings.video.localMistEnabled && shows("Local mist") && shows("Requires Balanced or Quality") &&
           !shows("Local mist active"), "the saved preference is distinct from active fog lighting");
    stats.linearHdrActive = true;
    settings.video.temporalEnabled = false;
    expect(shows("Requires temporal antialiasing"), "the fog option explains the temporal AA requirement");
    settings.video.temporalEnabled = true;
    stats.localMistBudgetBlocked = true;
    expect(shows("Height fog   GPU limit") && settings.video.localMistEnabled,
           "the budget fallback leaves the saved preference intact");
    stats.localMistBudgetBlocked = false;
    stats.localMistActive = true;
    expect(shows("Local mist active"), "the graphics menu reflects actual renderer activation");
    adjust(input::key_codes::Left);
    expect(!settings.video.localMistEnabled && shows("Height fog") && !settings.video.trainingFogEnabled,
           "returning to height fog leaves training visibility alone");
#if defined(NOVACORE_RENDER_HAS_DETAIL_RECOVERY)
    adjust(input::key_codes::Up);
    adjust(input::key_codes::Right);
    expect(shows("Distance clarity") && settings.video.detailPercent == 60, "change HDR clarity in game");
#if defined(NOVACORE_RENDER_HAS_RAY_CONTACTS)
    settings.video.rayContactMode = 0;
    settings.video.sunContactQuality = 2;
    settings.video.shadowMethod = settings::ShadowMethod::SunAndContact;
    adjust(input::key_codes::Up);
    adjust(input::key_codes::Right);
    expect(shows("Ray-traced contacts") && settings.video.rayContactMode == 1 &&
           shows("Restart to request ray queries"), "request ray contacts without silently changing hardware");
    stats.rayQueriesRequested = true;
    expect(shows("No ray queries   Raster fallback"), "show unsupported hardware fallback");
    stats.rayQueriesEnabled = true;
    stats.rayContactMode = 1;
    expect(shows("Ray queries active"), "show actual contact selection");
    adjust(input::key_codes::Right);
    expect(settings.video.rayContactMode == 2 && shows("RT mask"), "select raw ray visibility");
    adjust(input::key_codes::Right);
    expect(settings.video.rayContactMode == 0 && settings.video.sunContactQuality == 2,
           "return to the same raster quality");
#endif
#if defined(NOVACORE_RENDER_HAS_SUN_CONTACTS)
    settings.video.sunContactQuality = 0;
    adjust(input::key_codes::Up);
    adjust(input::key_codes::Right);
    expect(shows("Sun contact shadows") && settings.video.sunContactQuality == 1, "select low sun contacts");
#if defined(NOVACORE_RENDER_HAS_SHADOW_CASCADES)
    settings.video.shadowCascades = 1;
    adjust(input::key_codes::Up);
    adjust(input::key_codes::Right);
    expect(shows("Sun shadow cascades") && settings.video.shadowCascades == 2, "enable near shadow map");
#if defined(NOVACORE_RENDER_HAS_LOCAL_IRRADIANCE)
    settings.video.localIrradianceEnabled = false;
    adjust(input::key_codes::Up);
    adjust(input::key_codes::Right);
    expect(shows("Local bounce light") && settings.video.localIrradianceEnabled, "enable local diffuse lighting");
#endif
#endif
#endif
#endif
#endif
    click(1120, 205);
    expect(menu.selectedIndex() == 7 && shows("GAME PREFERENCES"), "video back returns to preferences");
}

void testUnavailableAimAssistKeepsProfilePreference() {
    using namespace nemisis;
    for (const bool preference : {false, true}) {
        auto actions = input::createDefaultActionMap();
        ui::GameMenu menu;
        settings::GameSettings settings;
        settings.controller.aimAssistEnabled = preference;
        weapons::WeaponLoadout loadout;
        weapons::AttachmentRegistry attachments;
        menu.showMainMenu(ui::MenuTab::Settings);
        const auto key = [&](std::uint16_t code) {
            release(actions);
            menu.update(actions, settings, loadout, attachments);
            press(actions, code);
            menu.update(actions, settings, loadout, attachments);
        };
        for (int step = 0; step < 3; ++step) key(input::key_codes::Down);
        expect(menu.selectedIndex() == 3, "keyboard can focus the unavailable setting");
        key(input::key_codes::Right);
        expect(settings.controller.aimAssistEnabled == preference, "adjusting preserves stored aim assist");
        key(input::key_codes::Enter);
        expect(settings.controller.aimAssistEnabled == preference, "confirming preserves stored aim assist");
        const auto gamepad = [&](std::uint16_t button) {
            release(actions);
            novacore::platform::InputSnapshot pad;
            pad.setButton({novacore::platform::InputControlKind::GamepadButton, button},
                true, novacore::platform::InputDeviceKind::Controller);
            actions.update(pad);
            menu.update(actions, settings, loadout, attachments);
        };
        gamepad(input::gamepad_buttons::DPadDown);
        gamepad(input::gamepad_buttons::DPadUp);
        expect(menu.selectedIndex() == 3, "controller navigation returns to the unavailable row");
        gamepad(input::gamepad_buttons::A);
        expect(settings.controller.aimAssistEnabled == preference, "controller confirm preserves stored aim assist");

        key(input::key_codes::Down);
        release(actions);
        menu.update(actions, settings, loadout, attachments, {400, 413, true, true, true, false});
        expect(menu.selectedIndex() == 3 && settings.controller.aimAssistEnabled == preference,
            "clicking the unavailable row focuses its explanation and preserves the preference");
        novacore::render::RenderFrameInfo frame;
        menu.appendRenderCommands(frame, {}, {}, {}, {}, 0, {}, {}, {}, {}, settings, loadout, attachments, {}, {});
        const auto shows = [&](std::string_view text) {
            return std::ranges::any_of(frame.debugTexts, [text](const auto& label){ return label.text == text; });
        };
        expect(shows("Unavailable") && shows("manual in this build."), "settings state why aim assist is unavailable");
        expect(!shows("Left / Right    Adjust") && !shows("Enter / A     Select"),
            "the unavailable setting offers navigation without activation hints");
    }
}

void testHudSafeAreaCalibration() {
    using namespace nemisis;
    auto actions = input::createDefaultActionMap();
    ui::GameMenu menu;
    settings::GameSettings settings;
    weapons::WeaponLoadout loadout;
    weapons::AttachmentRegistry attachments;
    menu.showMainMenu(ui::MenuTab::Settings);

    press(actions, input::key_codes::Up);
    menu.update(actions, settings, loadout, attachments);
    press(actions, input::key_codes::Left);
    menu.update(actions, settings, loadout, attachments);
    expect(std::abs(settings.video.menuSafeArea - .95F) < .0001F,
        "keyboard moves HUD safe area inward by one percentage point");

    novacore::platform::InputSnapshot pad;
    pad.setButton({novacore::platform::InputControlKind::GamepadButton, input::gamepad_buttons::DPadRight},
        true, novacore::platform::InputDeviceKind::Controller);
    actions.update(pad);
    menu.update(actions, settings, loadout, attachments);
    expect(std::abs(settings.video.menuSafeArea - .96F) < .0001F,
        "controller moves HUD safe area outward by one percentage point");
    release(actions);

    const auto previewHealth = [&](std::string_view value) {
        novacore::render::RenderFrameInfo frame;
        menu.appendRenderCommands(frame, {}, {}, {}, {}, 0, {}, {}, {}, {}, settings, loadout, attachments, {}, {});
        const auto label = std::ranges::find(frame.debugTexts, "HP", &novacore::render::DebugText::text);
        expect(label != frame.debugTexts.end(), "focused safe area shows a HUD position preview");
        expect(std::ranges::find(frame.debugTexts, value, &novacore::render::DebugText::text) != frame.debugTexts.end(),
            "safe area percentage reflects the current runtime setting");
        return label == frame.debugTexts.end() ? 0.F : label->x;
    };
    menu.update(actions, settings, loadout, attachments, {634, 493, true, true, true, false});
    expect(std::abs(settings.video.menuSafeArea - .80F) < .0001F, "track reaches the inner safe area bound");
    const float innerHealth = previewHealth("80%");
    menu.update(actions, settings, loadout, attachments, {1100, 493, true, true, false, false});
    expect(std::abs(settings.video.menuSafeArea - 1.F) < .0001F, "drag clamps at the outer safe area bound");
    expect(previewHealth("100%") < innerHealth, "expanding the safe area moves the preview health toward the edge");
}

void testDevRangeHudUsesPlayableResponsiveLayout() {
    nemisis::ui::GameMenu menu;
    menu.showDevRange();

    nemisis::dev::DevSandboxSample sample{};
    sample.playerHealth.health = 114.0F;
    sample.playerHealth.maxHealth = 150.0F;
    sample.weapon.weaponId = "ar_01";
    sample.weapon.ammoInMagazine = 24;
    sample.weapon.adsAlpha = 0.35F;
    sample.targetRange = nemisis::dev::makeDefaultDevTargetRange();
    sample.targetRange.lanes[1].pressure01 = 0.64F;
    sample.targetRange.lanes[1].pressureActive = true;
    sample.rangeSession.score.targetsEliminated = 3;
    sample.rangeSession.score.shotsFired = 10;
    sample.rangeSession.score.shotsHit = 7;
    sample.rangeSession.drill.score = 1240;
    sample.rangeSession.drill.timeRemainingSeconds = 42.5F;
    sample.rangeSession.drill.latestTtkSeconds = 0.38F;
    sample.rangeSession.drill.recoilControlScore = 86.0F;
    nemisis::dev::ensureDevRangeLaneScore(sample.rangeSession, 1U, "center_20m", "CENTER 20M");

    nemisis::weapons::AttachmentRegistry attachments;
    attachments.registerPrototypeAttachments();
    auto loadout = nemisis::weapons::defaultPrototypeLoadout();
    nemisis::weapons::AttachmentBuildSummary attachmentSummary{};
    attachmentSummary.effectiveWeapon.id = "ar_01";
    attachmentSummary.effectiveWeapon.displayName = "NOVA RIFLE";
    attachmentSummary.effectiveMagazineSize = 30;

    novacore::render::RenderBackendFrameStats backendStats{};
    backendStats.swapchainWidth = 1920;
    backendStats.swapchainHeight = 1080;
    novacore::render::RenderFrameInfo frame{};
    menu.appendRenderCommands(
        frame,
        sample,
        nemisis::dev::GreyboxWorld{},
        "Vulkan",
        "Vulkan 1.4 test",
        0,
        {},
        {},
        backendStats,
        {},
        {},
        loadout,
        attachments,
        attachmentSummary,
        {});

    const auto hasText = [&frame](std::string_view text) {
        return std::any_of(
            frame.debugTexts.begin(),
            frame.debugTexts.end(),
            [text](const novacore::render::DebugText& command) {
                return command.text.find(text) != std::string::npos;
            });
    };

    expect(hasText("OPERATOR"), "dev range HUD keeps player health anchored as operator panel");
    expect(hasText("NOVA RIFLE"), "dev range HUD keeps loadout weapon visible");
    expect(hasText("DRILL"), "dev range HUD keeps timed drill strip visible");
    expect(hasText("PRECISION"), "dev range HUD exposes active drill variant");
    expect(hasText("ACCURACY"), "dev range HUD exposes active drill objective");
    expect(hasText("CTRL"), "dev range HUD exposes recoil-control scoring");
    expect(hasText("TTK"), "dev range HUD exposes measured TTK panel data");
    expect(hasText("CENTER 20M"), "dev range HUD exposes active lane breakdown");
    expect(hasText("PRESS 64%"), "dev range HUD exposes active lane pressure");
    expect(hasText("DEBUG Gameplay"), "debug overlay renders as compact gameplay panel");
    expect(!hasText("TARGET LANE"), "normal dev range HUD no longer renders the large target lane debug panel");
    expect(
        std::any_of(frame.debugTexts.begin(), frame.debugTexts.end(), [](const auto& label) {
            return label.text == "24" && label.x > 1600.0F && label.y > 915.0F;
        }),
        "current ammunition anchors to the bottom-right after 1920x1080 scaling");
}

void testFacilityObjectiveTracksLiveTargets() {
    nemisis::ui::GameMenu menu;
    menu.showOuterFacility();
    nemisis::dev::DevSandboxSample sample{};
    auto& lanes = sample.targetRange.lanes;
    lanes.resize(2);
    lanes[0].displayName = "Roof";
    lanes[0].target.position = {2, 0, 0};
    lanes[1].displayName = "Crane";
    lanes[1].target.position = {0, 0, 10};
    const auto hasObjective = [&](std::string_view text) {
        novacore::render::RenderFrameInfo frame{};
        menu.appendRenderCommands(frame, sample, {}, "", "", 0, {}, {}, {}, {}, {}, {}, {}, {}, {});
        return std::any_of(frame.debugTexts.begin(), frame.debugTexts.end(),
            [text](const auto& label) { return label.text == text; });
    };
    expect(hasObjective("Roof   2 m"), "facility points to the closest live target");
    lanes.front().target.eliminated = true;
    expect(hasObjective("Crane   10 m") && hasObjective("Clear the dock   1 / 2"),
        "eliminations advance the objective and distance cue");
    lanes.back().target.eliminated = true;
    expect(hasObjective("Dock secured") && hasObjective("P  Replay     Esc  Return"),
        "clearing the dock shows the replay and return controls");
}

void testMovementLabHudShowsNextActionAndResult() {
    nemisis::ui::GameMenu menu;
    menu.showDevRange();
    nemisis::dev::DevSandboxSample sample{};
    sample.rangeSession.drill.variant = nemisis::dev::DevRangeDrillVariant::MovementLab;
    const auto shows = [&](nemisis::dev::DevRangeCourseStage stage, std::string_view text) {
        sample.rangeSession.drill.courseStage = stage;
        novacore::render::RenderFrameInfo frame{};
        menu.appendRenderCommands(frame, sample, {}, "", "", 0, {}, {}, {}, {}, {}, {}, {}, {}, {});
        return std::any_of(frame.debugTexts.begin(), frame.debugTexts.end(),
            [text](const auto& label) { return label.text == text; });
    };
    using enum nemisis::dev::DevRangeCourseStage;
    expect(shows(Jump, "Jump from the slide and hold Jump"), "slide entry updates the visible course prompt");
    expect(shows(Finished, "Course complete") && shows(Missed, "Chain broken"),
        "successful and missed landings show distinct course results");
}

void testCombatFeedbackBetweenSimulationTicks() {
    nemisis::ui::GameMenu menu;
    menu.showDevRange();
    nemisis::dev::DevSandboxSample sample{};
    nemisis::settings::GameSettings settings{};
    nemisis::weapons::AttachmentRegistry attachments;
    nemisis::weapons::AttachmentBuildSummary build{};
    build.effectiveMagazineSize = 30;
    const auto render = [&](float physicalSightWeight = 0.0F) {
        novacore::render::RenderFrameInfo frame{};
        menu.appendRenderCommands(frame, sample, {}, "Vulkan", "", 0, {}, {}, {}, {},
            settings, {}, attachments, build, {}, physicalSightWeight);
        return frame;
    };
    const auto showsText = [](const auto& frame, std::string_view text) {
        return std::any_of(frame.debugTexts.begin(), frame.debugTexts.end(),
            [text](const auto& command) { return command.text == text; });
    };

    sample.weapon.ammoInMagazine = 2;
    const auto idle = render();
    expect(render(1.0F).debugLines.size() < idle.debugLines.size(), "held iron sights replace the hip crosshair");
    expect(showsText(idle, "LOW AMMO"), "low magazine is readable without aiming down sights");
    nemisis::weapons::FireResult fired{};
    fired.fired = true;
    nemisis::dev::DebugTargetHitResult hit{};
    nemisis::dev::recordShotResult(sample.rangeSession, fired, hit);
    expect(render().debugLines.size() == idle.debugLines.size(), "a missed shot has no confirmation");
    sample.rangeSession.hitFeedbackSeconds = nemisis::dev::kHitFeedbackDurationSeconds;
    sample.rangeSession.lastConfirmedHit.eliminated = true;
    sample.rangeSession.lastConfirmedHit.damageApplied = 80.F;
    const auto stale = render();
    expect(stale.debugLines.size() == idle.debugLines.size() && !showsText(stale, "-80.0"),
        "a stale timer without a confirmed training hit cannot draw damage or elimination");
    hit.hit = true;
    hit.damageApplied = 17.5F;
    nemisis::dev::recordShotResult(sample.rangeSession, fired, hit);
    nemisis::dev::tickSessionFeedback(sample.rangeSession, 2.0F / 60.0F);
    sample.weapon.reloading = true;
    const auto confirmed = render();
    expect(confirmed.debugLines.size() > idle.debugLines.size() && showsText(confirmed, "-17.5"),
        "marker and damage survive subsequent fixed ticks without a new shot");
    expect(showsText(confirmed, "RELOADING") && !showsText(confirmed, "LOW AMMO"), "reload takes priority");
    settings.gameplay.showHitMarkers = false;
    const auto numbersOnly = render();
    expect(numbersOnly.debugLines.size() == idle.debugLines.size() && showsText(numbersOnly, "-17.5"),
        "disabling markers keeps the normal crosshair and optional damage number");
    settings.gameplay.showHitMarkers = true;
    settings.gameplay.showDamageNumbers = false;
    const auto markerOnly = render();
    expect(markerOnly.debugLines.size() == confirmed.debugLines.size() && !showsText(markerOnly, "-17.5"),
        "damage numbers can be hidden independently");
    nemisis::dev::tickSessionFeedback(sample.rangeSession, 1.0F);
    expect(render().debugLines.size() == idle.debugLines.size(), "expired markers leave the crosshair clear");

    sample.weapon.reloading = false;
    const auto sight = render(1.F);
    hit.eliminated = true;
    nemisis::dev::recordShotResult(sample.rangeSession, fired, hit);
    const auto decisive = render(1.F);
    expect(decisive.debugLines.size() == sight.debugLines.size() + 24 &&
           confirmed.debugLines.size() == idle.debugLines.size() + 8,
           "training uses the shared corner fins and plain hit arms even with physical sights");
    settings.video.reducedMotion = true;
    const auto stationary = render(1.F);
    expect(std::ranges::any_of(stationary.debugLines, [](const auto& line) {
        return line.x0 == 632.F && line.y0 == 352.F && line.x1 == 625.F && line.y1 == 345.F;
    }), "training respects reduced motion independently from camera shake");
    nemisis::dev::tickSessionFeedback(sample.rangeSession, 2.F / 60.F);
    const auto remaining = sample.rangeSession.hitFeedbackSeconds;
    nemisis::dev::recordShotResult(sample.rangeSession, fired, {});
    expect(render(1.F).debugLines.size() == decisive.debugLines.size() &&
           sample.rangeSession.hitFeedbackSeconds == remaining, "a miss does not replay the preceding confirmation");
    nemisis::dev::tickSessionFeedback(sample.rangeSession, nemisis::dev::kHitFeedbackDurationSeconds);
    expect(render(1.F).debugLines.size() == sight.debugLines.size(), "training elimination expires on its own clock");
    hit.eliminated = false;
    nemisis::dev::recordShotResult(sample.rangeSession, fired, hit);
    sample.playerHealth.eliminated = true;
    settings.gameplay.showDamageNumbers = true;
    const auto dead = render(1.F);
    expect(dead.debugLines.size() == sight.debugLines.size() && !showsText(dead, "-17.5"),
           "training death cannot leave a marker or stale damage on the sight");
}

void testMapBadgeAndDiagnosticsDoNotOverlap() {
    nemisis::ui::GameMenu menu;
    menu.showDevRange(); // Direct Studio play uses this screen with an authored world.
    nemisis::dev::GreyboxWorld world;
    world.authored = true;
    world.id = "aurelia-study";
    nemisis::settings::GameSettings settings;
    settings.video.menuSafeArea = 0.8F;
    settings.video.hudScale = 1.25F;
    for (const auto height : {720U, 1080U}) {
        novacore::render::RenderBackendFrameStats stats{};
        stats.swapchainHeight = height;
        stats.swapchainWidth = height * 16U / 9U;
        novacore::render::RenderFrameInfo frame;
        menu.appendRenderCommands(frame, {}, world, {}, {}, 0, {}, {}, stats, {}, settings, {}, {}, {}, {});
        const auto find = [&](std::string_view value) {
            return std::ranges::find_if(frame.debugTexts, [&](const auto& text) { return text.text == value; });
        };
        const auto hint = find("P Respawn     Esc Pause");
        const auto debug = find("DEBUG Gameplay");
        expect(hint != frame.debugTexts.end() && debug != frame.debugTexts.end() &&
               debug->y >= hint->y + 28.F * static_cast<float>(height) / 720.F,
               "F1 diagnostics clear the authored map badge and controls at scaled resolutions");
        expect(find("Aurelia") != frame.debugTexts.end() && find("Dev Range") == frame.debugTexts.end(),
               "direct play diagnostics identify the authored world");

        nemisis::dev::DevSandboxSample sample{};
        sample.rangeSession.drill.variant = nemisis::dev::DevRangeDrillVariant::MovementLab;
        frame = {};
        menu.appendRenderCommands(frame, sample, {}, {}, {}, 0, {}, {}, stats, {}, settings, {}, {}, {}, {});
        const auto drill = find("MOVEMENT LAB  /  LEDGE RUN");
        const auto panel = find("DEBUG Gameplay");
        expect(drill != frame.debugTexts.end() && panel != frame.debugTexts.end() &&
               panel->y >= drill->y + 84.F * static_cast<float>(height) / 720.F,
               "diagnostics leave movement instructions readable with 80 percent safe area");
    }
}

void testNetworkDebugOverlayIncludesPredictionTelemetry() {
    auto actions = nemisis::input::createDefaultActionMap();
    nemisis::ui::GameMenu menu;
    menu.showDevRange();

    press(actions, nemisis::input::key_codes::Tab);
    menu.update(actions);
    expect(menu.debugPage() == nemisis::ui::DebugPage::Network, "tab selects network debug page");

    nemisis::dev::DevSandboxSample sample{};
    sample.targetRange = nemisis::dev::makeDefaultDevTargetRange();
    sample.network.pendingCommandCount = 2;
    sample.netBridge.sentCommandPackets = 8;
    sample.netBridge.receivedAckPackets = 7;
    sample.netBridge.lastAcknowledgedTick = 42;
    sample.prediction.storedSamples = 5;
    sample.prediction.unacknowledgedTickSpan = 3;
    sample.prediction.hasLatestError = true;
    sample.prediction.latestError.positionErrorMeters = 0.19F;
    sample.prediction.latestError.exceedsCorrectionThreshold = true;
    sample.snapshots.storedSnapshots = 4;
    sample.snapshots.newestServerTick = 45;
    sample.snapshots.hasNewestServerTick = true;

    nemisis::weapons::AttachmentRegistry attachments;
    attachments.registerPrototypeAttachments();
    auto loadout = nemisis::weapons::defaultPrototypeLoadout();
    nemisis::weapons::AttachmentBuildSummary attachmentSummary{};
    attachmentSummary.effectiveWeapon.id = "ar_01";
    attachmentSummary.effectiveWeapon.displayName = "NOVA RIFLE";
    attachmentSummary.effectiveMagazineSize = 30;

    novacore::render::RenderBackendFrameStats backendStats{};
    backendStats.swapchainWidth = 1280;
    backendStats.swapchainHeight = 720;
    nemisis::dev::DevRangeRenderSceneStats sceneStats{};
    sceneStats.worldBoxCount = 50;
    sceneStats.meshInstanceCount = 36;

    novacore::render::RenderFrameInfo frame{};
    menu.appendRenderCommands(
        frame,
        sample,
        nemisis::dev::GreyboxWorld{},
        "Vulkan",
        "Vulkan 1.4 test",
        0,
        {},
        {},
        backendStats,
        sceneStats,
        {},
        loadout,
        attachments,
        attachmentSummary,
        {});

    const auto hasText = [&frame](std::string_view text) {
        return std::any_of(
            frame.debugTexts.begin(),
            frame.debugTexts.end(),
            [text](const novacore::render::DebugText& command) {
                return command.text.find(text) != std::string::npos;
            });
    };

    expect(hasText("DEBUG Network"), "network debug overlay renders selected page");
    expect(hasText("PRED"), "network debug overlay labels prediction history");
    expect(hasText("5/3"), "network debug overlay shows prediction sample/span telemetry");
    expect(hasText("ERR"), "network debug overlay labels prediction error");
    expect(hasText("0.19m"), "network debug overlay shows latest prediction error magnitude");
    expect(hasText("SNAP"), "network debug overlay labels snapshot interpolation");
    expect(hasText("4 n45"), "network debug overlay shows snapshot count and newest tick");
}

void testLobbyParty() {
    using namespace nemisis;
    ui::LobbyParty party("ar_01");
    net::MatchFrame match;
    match.rules.teamSize = 3;
    match.players[0].weapon.weaponId = "smg_01";
    match.players[2].weapon.weaponId = "sidearm_01";
    match.players[4].weapon.weaponId = "shotgun_01";
    party.seatPeers(match, 0, 0);
    expect(party.members().size() == 1, "no synthetic peers without a roster");
    party.seatPeers(match, 0, 0b111111);
    const auto joined = party.members();
    expect(joined.size() == 4 && joined[0].weaponId == "ar_01" &&
        joined[1].weaponId == "sidearm_01" && joined[2].weaponId == "shotgun_01",
        "bridge has four places with current selection first and team mates before rivals");
    party.seatPeers(match, 0, 0b000101);
    expect(party.members().size() == 2, "stale peers leave the bridge");
    match.phase = net::MatchPhase::Playing;
    party.seatPeers(match, 0, 0b111111);
    expect(party.members().size() == 1, "no bridge roster during gameplay");
}

} // namespace

static void testManualServers() {
    using namespace nemisis;
    using Edit = novacore::platform::TextEdit;
    namespace fs = std::filesystem;
    const auto root = fs::temp_directory_path() /
        ("nemisis-address-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    if (!fs::create_directory(root)) { expect(false, "temporary address directory"); return; }
    auto actions = input::createDefaultActionMap();
    settings::GameSettings settings;
    auto loadout = weapons::defaultPrototypeLoadout();
    weapons::AttachmentRegistry attachments;
    ui::GameMenu menu;
    const auto click = [&](float x, float y) {
        menu.update(actions, settings, loadout, attachments, {x,y,true,true,true,false});
    };
    menu.showMainMenu(ui::MenuTab::Gamemodes);
    menu.refreshLocalServers(root);
    click(143,425);
    expect(menu.editingServer(), "Server List gives the address field keyboard focus");
    menu.editServer({Edit::Kind::Insert, "192.0.2.7:65536"});
    click(330,374);
    expect(!menu.consumeLocalDuelRequest() && menu.editingServer(), "out-of-range port cannot initiate a connection");
    menu.editServer({Edit::Kind::Backspace});
    menu.editServer({Edit::Kind::Insert, "4"});
    for (const bool replace : {false,true}) {
        menu.pasteServer("192.168.100.100:12345");
        if (replace) menu.editServer({Edit::Kind::SelectAll});
        menu.editServer({Edit::Kind::Insert, replace?"x":"6"});
        click(104,380);
        click(335,379);
        press(actions,input::key_codes::Enter);
        menu.update(actions,settings,loadout,attachments);
        release(actions);
        expect(menu.editingServer() && !menu.consumeLocalDuelRequest(),
               "rejected insert cannot add or connect to a stale destination");
    }
    menu.editServer({Edit::Kind::Insert, "192.0.2.7:65534"});
    click(107,380);
    click(107,380);
    ui::ServerList disk;
    disk.load(root);
    expect(disk.saved == std::vector<std::string>{"192.0.2.7:65534"}, "favorites persist and deduplicate");
    click(486,284);
    expect(menu.wantsServerPaste(), "only a paste action requests the clipboard");
    menu.pasteServer("not an address");
    click(330,374);
    expect(!menu.consumeLocalDuelRequest(), "invalid clipboard cannot connect to previous destination");
    menu.editServer({Edit::Kind::Paste});
    menu.pasteServer("  192.0.2.4:30701\r\n");
    click(330,374);
    expect(menu.matchHost()=="192.0.2.4" && menu.localServerPort()==30701 &&
           menu.consumeLocalDuelRequest() && !menu.consumeLocalDuelRequest() && !menu.editingServer(),
           "manual connect submits exactly one remote destination");
    menu.showMainMenu(ui::MenuTab::Gamemodes);
    click(143,425);
    menu.editServer({Edit::Kind::SelectAll});
    menu.editServer({Edit::Kind::Insert, "bad"});
    click(687,271);
    expect(menu.consumeLocalDuelRequest() && menu.matchHost()=="192.0.2.7" && menu.localServerPort()==65534,
           "saved server click uses the saved destination");
    menu.showMainMenu(ui::MenuTab::Gamemodes);
    click(143,425);
    click(1119,270);
    click(144,577);
    click(118,241);
    expect(menu.consumeLocalDuelRequest() && menu.matchHost()=="127.0.0.1" && menu.localServerPort()==27015,
           "local shortcut restores loopback after remote connections");
    ui::ServerList empty;
    empty.load(root);
    expect(empty.saved.empty(), "removal survives restart");
    fs::remove(root/"favorites.txt");
    fs::remove(root);
}

static void testAddressStatus() {
    using namespace nemisis;
    using namespace std::chrono_literals;
    using Endpoint = novacore::net::DatagramEndpoint;
    using Socket = novacore::net::DatagramSocket;
    Socket host(Endpoint::loopback(0)), other(Endpoint::loopback(0));
    const auto address = Endpoint::loopback(host.port()).toString();
    const auto spare = Endpoint::loopback(other.port()).toString();
    const auto receive = [](Socket& socket) {
        for (int i = 0; i < 250; ++i) {
            if (const auto packet = socket.receive()) return *packet;
            std::this_thread::sleep_for(1ms);
        }
        throw std::runtime_error("Missing explicit server query");
    };
    const net::ServerStatus playing{net::MatchMap::Aurelia, net::MatchMode::TeamDeathmatch, 2,
                                    net::ServerPhase::Playing, 2, 2, 2};
    auto malformed = net::encodeStatusReply(1, playing);
    auto query = net::encodeStatusQuery(1);
    expect(malformed.size() == query.size() && !net::decodeStatusQuery(malformed) &&
           !net::decodeStatusReply(query, 1) && !net::decodeStatusReply(malformed, 2),
           "read-only equal-size status cannot be confused with a request or replayed");
    malformed.back() = 7;
    query.back() = 1;
    expect(!net::decodeStatusReply(malformed, 1) && !net::decodeStatusQuery(query),
           "reject invalid open-seat counts and reserved bits");

    ui::ServerList list;
    list.open = true;
    list.paste(spare);
    list.add();
    list.paste(address);
    list.add();
    const auto start = ui::ServerList::Clock::now();
    list.poll(false, start);
    const auto first = receive(host);
    const auto firstId = net::decodeStatusQuery(first.bytes).value();
    const auto sparePacket = receive(other);
    expect(!host.receive(), "favorite and matching input are polled only once");
    list.remove(0);
    expect(list.input.empty() && list.saved == std::vector<std::string>{spare} && !list.status(address),
           "remove also invalidates the matching input and pending request");
    host.send(first.source, net::encodeStatusReply(firstId, playing, 99));
    list.poll(false, start + 5ms);
    expect(!list.status(address) && list.saved.size() == 1, "late reply cannot recreate a removed row");
    list.paste(address);
    list.poll(false, start + 10ms);
    const auto next = receive(host);
    const auto secondId = net::decodeStatusQuery(next.bytes).value();
    expect(secondId != firstId, "new request after re-adding the same endpoint");
    host.send(next.source, net::encodeStatusReply(firstId, playing, 99));
    other.send(next.source, net::encodeStatusReply(secondId, playing, 99));
    const auto otherId = net::decodeStatusQuery(sparePacket.bytes).value();
    const net::ServerStatus full{net::MatchMap::DevRange, net::MatchMode::Duel, 1,
                                 net::ServerPhase::Waiting, 1, 1, 0};
    other.send(sparePacket.source, net::encodeStatusReply(otherId, full, 100));
    for (int i = 0; i < 100 && !list.status(spare)->status; ++i) {
        std::this_thread::sleep_for(1ms);
        list.poll(false, start + 15ms);
    }
    expect(!list.status(address)->status && list.status(spare)->status &&
           !list.status(spare)->status->freeSeats(), "endpoint and query sequence must both match");
    host.send(next.source, net::encodeStatusReply(secondId, playing, 101));
    for (int i = 0; i < 100 && !list.status(address)->status; ++i) {
        std::this_thread::sleep_for(1ms);
        list.poll(false, start + 34ms);
    }
    const auto* row = list.status(address);
    expect(row && row->status && row->status->freeSeats() == 2 && row->milliseconds == 24 &&
           list.joinTarget() == Endpoint::loopback(host.port()) && list.joinRound == 101,
           "fresh round identity and replaceable live bots");
    list.paste(spare);
    expect(!list.joinTarget(), "reserved human plus one fixed bot fills a waiting duel");
    list.poll(false, start + 1100ms);
    const auto expired = receive(other);
    other.send(expired.source, net::encodeStatusReply(net::decodeStatusQuery(expired.bytes).value(), full, 102));
    list.poll(false, start + 2300ms);
    expect(list.status(spare)->timedOut && !list.status(spare)->status && list.joinTarget(),
           "late response after timeout must not keep a stale full state");
    list.close();
    list.poll(true);
    expect(!list.status(spare), "closing the address book stops polling");
}

static void testLocalBrowser() {
    using namespace nemisis;
    namespace fs = std::filesystem;
    const auto root = fs::temp_directory_path() /
        ("nemisis-browser-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    if (!fs::create_directory(root)) { expect(false, "isolated local directory"); return; }
    const auto record = [&](char ch, const char* data, bool stamped = false) {
        const std::string id(32, ch);
        const auto path = root / (id + ".live");
        std::ofstream(path) << (stamped ? "NEM2 " : "NEM1 ") << id << ' ' << data;
        return path;
    };
    const auto open = record('a', "30201 helion tdm 2 20 180 3 0 waiting 180");
    const auto full = record('b', "30200 dev-range duel 1 4 25 0 2 playing 10");
    const auto live = record('e', "30203 dev-range duel 1 4 25 1 1 playing 10 18446744073709551614", true);
    const auto stale = record('c', "30202 nysa duel 1 5 25 1 0 waiting 25");
    fs::last_write_time(stale, fs::file_time_type::clock::now() - std::chrono::seconds(10));
    const auto invalid = record('d', "70000 helion duel 1 10 25 0 0 waiting 25");
    auto rows = net::local::discover(root);
    expect(rows.size() == 3 && !rows[0].open() && rows[1].open() && rows[2].open(),
           "fresh valid loopback listings, sorted by port, including live bot seats");
    auto actions = input::createDefaultActionMap();
    settings::GameSettings settings;
    auto loadout = weapons::defaultPrototypeLoadout();
    weapons::AttachmentRegistry attachments;
    ui::GameMenu menu;
    menu.showMainMenu(ui::MenuTab::Gamemodes);
    menu.refreshLocalServers(root);
    menu.update(actions, settings, loadout, attachments, {730,260,true,true,true,false});
    expect(!menu.consumeLocalDuelRequest(), "a full human round cannot be joined");
    menu.update(actions, settings, loadout, attachments, {730,318,true,true,true,false});
    expect(menu.consumeLocalDuelRequest() && menu.localServerPort() == 30201 && !menu.consumeLocalDuelRequest(),
           "one join request for the selected advertised port");
    menu.showMainMenu(ui::MenuTab::Gamemodes);
    menu.update(actions, settings, loadout, attachments, {730,376,true,true,true,false});
    expect(menu.consumeLocalDuelRequest() && menu.localServerPort() == 30203 &&
           menu.serverRound() == 18446744073709551614ULL, "join the selected live bot round");
    menu.showServerFailure("127.0.0.1", 30203, "incompatible");
    expect(menu.editingServer() && menu.tab() == ui::MenuTab::Gamemodes, "return to address selection");
    menu.update(actions, settings, loadout, attachments, {376,375,true,true,true,false});
    expect(menu.consumeLocalDuelRequest() && menu.localServerPort() == 30203, "retry uses the failed address");
    for (auto file : {open, full, live, stale, invalid, root}) fs::remove(file);
}

int main() {
    testManualServers();
    testAddressStatus();
    testLocalBrowser();
    testDeveloperRenderModes();
    testDeveloperWeather();
    testMovementPreview();
    testLobbyParty();
    testTrainingPauseReturnsToTheLoadedRange();
    testTrainingPauseRoutesAndFocus();
    testDirectDevRangeSelection();
    testLoadingWaitsForAssetsAndCanCancel();
    testMenuConfirmAndBack();
    testDuelRetryPreservesFocus();
    testPrototypeSelection();
    testDebugToggle();
    testPlayModeEntries();
    testLobbyPreparationIndicator();
    testModePreviewBack();
    testDebugPageCycle();
    testMenuTabsSettingsAndLoadoutMutateRuntimeData();
    testPointerNavigationActivatesMenuRows();
    testArmoryCardsAndSettingsControls();
    testGraphicsMenuAppliesOnlyAvailableChoices();
    testHudSafeAreaCalibration();
    testUnavailableAimAssistKeepsProfilePreference();
    testDevRangeHudUsesPlayableResponsiveLayout();
    testCombatFeedbackBetweenSimulationTicks();
    testFacilityObjectiveTracksLiveTargets();
    testMovementLabHudShowsNextActionAndResult();
    testMapBadgeAndDiagnosticsDoNotOverlap();
    testNetworkDebugOverlayIncludesPredictionTelemetry();

    if (failures > 0) {
        std::cerr << failures << " game menu test(s) failed\n";
        return EXIT_FAILURE;
    }

    std::cout << "Nemisis game menu tests passed\n";
    return EXIT_SUCCESS;
}
