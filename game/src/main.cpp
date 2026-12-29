#include "nemisis/GameApp.hpp"
#include "nemisis/dev/LoreCameraSurvey.hpp"
#include "nemisis/dev/AureliaRoute.hpp"
#include "nemisis/ui/ShowcaseViewports.hpp"
#include "nemisis/world/AuthoredWorld.hpp"
#include "nemisis/world/CheckedPlaytest.hpp"

#include "novacore/core/Application.hpp"

#include <algorithm>
#include <charconv>
#include <cstdlib>
#include <cstdint>
#include <string_view>
#include <iostream>
#include <exception>
#include <memory>
#include <chrono>
#include <optional>
#include <thread>
#include <vector>

namespace {

bool parseBounded(
    std::string_view value, std::uint32_t& result, std::uint32_t minimum, std::uint32_t maximum) {
    const auto end = value.data() + value.size();
    const auto parsed = std::from_chars(value.data(), end, result);
    return parsed.ec == std::errc{} && parsed.ptr == end && result >= minimum && result <= maximum;
}

} // namespace

int main(int argc, char** argv) {
    // Isolated local map profile. Other preview/network flags cannot override it.
    for (int i=1; i<argc; ++i) {
        if (std::string_view(argv[i]) != "--map") continue;
        const bool check = argc == 4 && std::string_view(argv[3]) == "--check-map";
        const bool studio = argc == 4 && std::string_view(argv[3]) == novacore::editor::project_playtest::option;
        const bool quality = argc >= 4 && std::string_view(argv[3]) == "--quality-preview";
        const std::string_view mode = argc == 4 ? std::string_view(argv[3]) : std::string_view{};
        const bool route = mode == "--aurelia-route" || mode == "--aurelia-route=cinematic" ||
                           mode == "--aurelia-route=competitive";
        const bool competitive = mode == "--competitive";
        const int baseArgs = (quality || route || competitive) ? 4 : 3;
        const bool smoke = argc == baseArgs + 1 && std::string_view(argv[baseArgs]) == "--vulkan-smoke";
        if (i != 1 || (argc != baseArgs && !check && !smoke && !studio) || std::string_view(argv[2]).empty()) {
            std::cerr << "Usage: nemisis_game --map FILE [--check-map | [--quality-preview] [--vulkan-smoke] | --competitive | --aurelia-route[=cinematic|competitive]]\n"; return 2;
        }
        try {
            const bool prototypeLayout = std::filesystem::path(argv[2]).extension() == ".map";
            if (check) {
                nemisis::assets::GameAssetCatalog catalog;
                const auto loaded = catalog.loadFromJson("configs/assets/nemisis_assets.json");
                if (!loaded.ok()) { std::cerr << "Asset catalog unavailable: " << loaded.errors.front() << '\n'; return 1; }
                if (prototypeLayout) {
                    auto world = nemisis::dev::loadPrototypeWorld(nemisis::dev::nysaPrototype(), argv[2]);
                    if (auto error = nemisis::world::loadStudioMeshInstances(world.studioObjects, catalog, world.authoredMeshes))
                        throw std::runtime_error(*error);
                    std::cout << "Nysa-3 prototype validated: boxes=" << world.primitives.size() << " models=" << world.models.size()
                        << " props=" << world.propPositions.size() << " lights=" << world.lights.size() << " studio_objects=" << world.studioObjects.objects.size() << " studio_mesh_colliders=" << world.studioColliders.size() << '\n';
                    return 0;
                }
                nemisis::dev::GreyboxWorld world;
                if (auto error = nemisis::world::loadAuthoredWorld(argv[2],catalog,world)) {
                    std::cerr << *error << '\n'; return 1;
                }
                std::cout << "Authored world validated (CPU): " << world.id << " boxes=" << world.primitives.size()
                    << " spawn=" << world.playerSpawnId << " meshes=" << world.authoredMeshes.instances.size()
                    << " mesh_assets=" << world.authoredMeshes.assets.size() << '\n';
                return 0;
            }
            std::optional<nemisis::world::CheckedPlaytest> prepared;
            if (studio) prepared.emplace(nemisis::world::checkStudioPlaytest(argv[2],std::cin,std::cerr));
            nemisis::game::GameAppOptions options{};
            options.qualityPreview = quality;
            if (route || competitive) {
                if (prototypeLayout) throw std::runtime_error("Aurelia route requires an authored world");
                options.aureliaRoute = route;
                options.matchVideo = nemisis::settings::matchVideo(
                    mode == "--aurelia-route" ? "high-native" :
                    mode == "--aurelia-route=cinematic" ? "cinematic" : "competitive");
            }
            if (quality || route || competitive) {
                options.profileWidth = 1920;
                options.profileHeight = 1080;
            }
            if (prototypeLayout) {
                options.prototypeLayout = argv[2];
                options.prototype = &nemisis::dev::nysaPrototype();
                options.fullGame = true;
                options.startInFacility = true;
                options.prototypeLayoutSmoke = smoke;
            } else {
                options.authoredMap=argv[2]; options.autoEnterDevRange=true; options.lockDevRange=true;
                options.authoredVulkanSmoke=smoke;
            }
            options.preferVulkanRenderer=true; options.requireVulkanRenderer=true;
            options.materialTextures=true;
#if defined(NEMISIS_PROJECT_FPS_PREVIEW) && defined(NEMISIS_ENABLE_HAND_IK)
            options.projectRifleReady=true;
            options.projectFPSPreview=true;
            options.firstPersonHandIK=true;
#endif
            // GameApp owns large fixed-size simulation buffers. Keep it off
            // the Windows executable's default thread stack in every profile.
            for (;;) {
                auto game=std::make_unique<nemisis::game::GameApp>(options);
                if (prepared) {
                    game->adoptCheckedPlaytest(std::move(*prepared));
                    prepared.reset();
                }
                novacore::core::Application app({"nemisis_authored_map",60.0,route ? nemisis::dev::kAureliaRouteFrames : (smoke ? 120U : 0U)});
                app.run(*game);
                if (smoke || !game->restartSavedMap()) break;
                // Destroy window, colliders, streaming state and GPU resources
                // together before opening the same authored path again.
            }
            return 0;
        } catch (const std::exception& error) {
            std::cerr << "Authored world playtest failed: " << error.what() << '\n'; return 1;
        }
    }
    novacore::core::ApplicationDesc desc{};
    desc.name = "nemisis_game";
    desc.fixedTickHz = 60.0;
    desc.maxFrames = 0;

    nemisis::game::GameAppOptions gameOptions{};
    gameOptions.fullGame = argc == 1;
    std::uint32_t measuredFrames = 60;
    bool profileSizeExplicit = false;
    bool smokeTest = false;
    bool stationaryReference = false;
    std::optional<std::uint32_t> surveyCaptureFrame;
    for (int i = 1; i < argc; ++i) {
        if (std::string_view(argv[i]) == "--quality-preview") {
            std::cerr << "--quality-preview requires an isolated --map FILE invocation\n";
            return 2;
        }
    }
    if (const auto result = nemisis::net::runMatchCommandLine(argc, argv, false,
            gameOptions.matchHost, gameOptions.localMatchPort, &gameOptions.joinRound)) return *result;
    if (gameOptions.localMatchPort) {
        gameOptions.fullGame = true;
        gameOptions.startInFacility = true;
    }
    for (int i = 1; i < argc; ++i) {
        const std::string_view argument(argv[i]);
        if (argument == "--menu-interaction-smoke") {
            if (argc != 2) return 2;
            gameOptions.fullGame = true;
            gameOptions.preferVulkanRenderer = gameOptions.requireVulkanRenderer = true;
            gameOptions.runInteractionProbe = true;
            desc.maxFrames = 12000;
        } else if (argument == "--private-match-smoke") {
            gameOptions.fullGame = true;
            gameOptions.runPrivateMatchSmoke = true;
            smokeTest = true;
        } else if (argument == "--game-deploy-smoke-test") {
            gameOptions.fullGame = true;
            gameOptions.runDeploymentSmoke = true;
            smokeTest = true;
        } else if (argument == "--map-reference-run" || argument == "--map-reference-run=idle" ||
                   argument == "--map-reference-run=survey" || argument == "--map-reference-run=colony") {
            stationaryReference = argument == "--map-reference-run=idle";
            gameOptions.prototypeColonySurvey = argument == "--map-reference-run=colony";
            gameOptions.prototypeCameraSurvey = argument == "--map-reference-run=survey" ||
                                                gameOptions.prototypeColonySurvey;
            gameOptions.prototypeReferenceRun = true;
            gameOptions.fullGame = true;
            gameOptions.profileRange = true;
        } else if (argument.starts_with("--survey-frame=")) {
            constexpr std::string_view prefix = "--survey-frame=";
            std::uint32_t index{};
            if (!parseBounded(argument.substr(prefix.size()), index, 0, nemisis::dev::kColonySurveyFrames - 1)) {
                std::cerr << "--survey-frame expects a zero-based frame within the survey route\n";
                return 2;
            }
            surveyCaptureFrame = index;
        } else if (argument.starts_with("--time=")) {
            const auto time = argument.substr(7);
            if (time != "day" && time != "night") {
                std::cerr << "--time expects day or night\n";
                return 2;
            }
            gameOptions.prototypeNight = time == "night";
            gameOptions.fullGame = true;
        } else if (argument.starts_with("--map=")) {
            const auto slug = argument.substr(6);
            for (const auto& map : nemisis::dev::kPrototypeMaps)
                if (map.slug == slug) gameOptions.prototype = &map;
            if (!gameOptions.prototype || gameOptions.prototype->slug != slug || gameOptions.localMatchPort) {
                std::cerr << "--map expects a standalone prototype: helion, kairon, orison, nysa, khepra, boreas, umbra\n";
                return 2;
            }
            gameOptions.fullGame = true;
            gameOptions.startInFacility = true;
        } else if (argument == "--game" || argument == "--outer-facility") {
            gameOptions.fullGame = true;
            if (argument == "--outer-facility") { gameOptions.startInFacility = true; }
        } else if (argument == "--ui-showcase") {
#if NEMISIS_HAS_RMLUI
            gameOptions.uiShowcase = true;
            gameOptions.autoEnterDevRange = false;
            gameOptions.lockDevRange = false;
#else
            std::cerr << "--ui-showcase requires -DNEMISIS_ENABLE_RMLUI=ON\n";
            return 2;
#endif
        } else if (argument.starts_with("--ui-size=")) {
            const auto size = argument.substr(10);
            const auto& viewports = nemisis::ui::showcaseViewports;
            const auto preset = std::ranges::find(viewports, size, &nemisis::ui::ShowcaseViewport::argument);
            if (preset == viewports.end()) {
                std::cerr << "Supported --ui-size values:";
                for (const auto& viewport : viewports) std::cerr << ' ' << viewport.argument;
                std::cerr << '\n';
                return 2;
            }
            gameOptions.uiPreviewWidth = preset->width;
            gameOptions.uiPreviewHeight = preset->height;
        } else if (argument == "--aurelia-match-run") {
            gameOptions.aureliaDuelCheck = true;
            gameOptions.matchCombatCheck = true;
        } else if (argument == "--match-combat-check") {
            gameOptions.matchCombatCheck = true;
        } else if (argument == "--match-respawn-check") {
            gameOptions.matchCombatCheck = true;
            gameOptions.matchRespawnCheck = true;
        } else if (argument == "--profile-match") {
            gameOptions.profileMatch = true;
        } else if (argument == "--cpu-skinning") {
            gameOptions.forceCpuSkinning = true;
        } else if (argument.starts_with("--profile-match-video=")) {
            const auto value = argument.substr(std::string_view("--profile-match-video=").size());
            if (gameOptions.matchVideo || !(gameOptions.matchVideo = nemisis::settings::matchVideo(value))) {
                std::cerr << "Expected one video preset: default, economy, performance, high, high-native, competitive, ultra or cinematic\n";
                return 2;
            }
        } else if (argument == "--profile-match-combat") {
            gameOptions.profileMatchCombat = true;
        } else if (argument == "--profile-no-frustum") {
            gameOptions.profileNoFrustum = true;
        } else if (argument == "--profile-no-ranges") {
            gameOptions.profileNoRanges = true;
        } else if (argument == "--profile-range" || argument.starts_with("--profile-range=")) {
            if (argument.starts_with("--profile-range=")) {
                const auto count = argument.substr(std::string_view("--profile-range=").size());
                const auto end = count.data() + count.size();
                const auto parsed = std::from_chars(count.data(), end, measuredFrames);
                if (parsed.ec != std::errc{} || parsed.ptr != end || measuredFrames == 0) {
                    std::cerr << "--profile-range expects a positive frame count\n";
                    return 2;
                }
            }
            gameOptions.profileRange = true;
        } else if (argument == "--profile-facility-ticks" || argument.starts_with("--profile-facility-ticks=")) {
            constexpr std::string_view prefix = "--profile-facility-ticks=";
            if (!argument.starts_with(prefix) ||
                !parseBounded(argument.substr(prefix.size()), gameOptions.facilityProfileTicks, 1, 36000)) {
                std::cerr << "--profile-facility-ticks expects 1 to 36000 ticks\n";
                return 2;
            }
        } else if (argument == "--profile-size" || argument.starts_with("--profile-size=")) {
            constexpr std::string_view prefix = "--profile-size=";
            const auto size = argument.starts_with(prefix) ? argument.substr(prefix.size()) : std::string_view{};
            const auto divider = size.find('x');
            std::uint32_t width = 0;
            std::uint32_t height = 0;
            if (divider == std::string_view::npos ||
                !parseBounded(size.substr(0, divider), width, 320, 3840) ||
                !parseBounded(size.substr(divider + 1), height, 200, 2160)) {
                std::cerr << "--profile-size expects WIDTHxHEIGHT within 320x200 and 3840x2160\n";
                return 2;
            }
            gameOptions.profileWidth = static_cast<std::int32_t>(width);
            gameOptions.profileHeight = static_cast<std::int32_t>(height);
            profileSizeExplicit = true;
        } else if (argument == "--physics-props") {
            gameOptions.physicsProps = true;
        } else if (argument == "--directional-shadows") {
            gameOptions.directionalShadows = true;
        } else if (argument == "--material-textures") {
            gameOptions.materialTextures = true;
        } else if (argument == "--smoke-test") {
            smokeTest = true;
        } else if (argument == "--a1-match-presentation" || argument == "--a1-field-kit") {
#if defined(NEMISIS_ENABLE_HAND_IK)
            gameOptions.a1MatchPresentation = true;
            if (argument == "--a1-field-kit") gameOptions.fullGame = true;
#else
            std::cerr << "A1 match presentation requires hand IK support\n";
            return 2;
#endif
        } else if (argument == "--project-rifle-ready") {
#if defined(NEMISIS_PROJECT_FPS_PREVIEW) && defined(NEMISIS_ENABLE_HAND_IK)
            gameOptions.projectRifleReady = true;
            gameOptions.projectFPSPreview = true;
            gameOptions.firstPersonHandIK = true;
            gameOptions.autoEnterDevRange = true;
            gameOptions.lockDevRange = true;
#else
            std::cerr << "Project Rifle Ready requires Project FPS candidate and hand IK build options\n";
            return 2;
#endif
        } else if (argument == "--project-fps-look-down") {
            gameOptions.projectFPSLookDown = true;
        } else if (argument == "--project-fps-preview") {
#if defined(NEMISIS_PROJECT_FPS_PREVIEW)
            gameOptions.projectFPSPreview = true;
            gameOptions.autoEnterDevRange = true;
            gameOptions.lockDevRange = true;
#else
            std::cerr << "Project FPS preview requires -DNEMISIS_BUILD_PROJECT_FPS_CANDIDATE=ON\n";
            return 2;
#endif
        } else if (argument == "--first-person-hand-ik") {
#if defined(NEMISIS_ENABLE_HAND_IK)
            gameOptions.firstPersonHandIK = true;
#else
            std::cerr << "Hand IK requires -DNEMISIS_ENABLE_HAND_IK=ON at configure time\n";
            return 2;
#endif
        } else if (argument == "--menu") {
            gameOptions.autoEnterDevRange = false;
            gameOptions.lockDevRange = false;
        } else if (argument == "--traversal-check" || argument == "--project-traversal-check") {
#if defined(NEMISIS_PROJECT_FPS_PREVIEW) && defined(NEMISIS_ENABLE_HAND_IK)
            if (argc != 2) return 2;
            gameOptions.traversalCheck = true;
            // A1 can brace on both sides. The ready Project rifle owns its trigger hand.
            gameOptions.projectFPSPreview = argument == "--project-traversal-check";
            gameOptions.projectRifleReady = gameOptions.projectFPSPreview;
            gameOptions.firstPersonHandIK = true;
            gameOptions.materialTextures = true;
            gameOptions.requireVulkanRenderer = true;
#else
            std::cerr << "Traversal check needs Project FPS and hand IK\n";
            return 2;
#endif
        } else if (argument == "--a1-landing-check" || argument == "--a1-handling-check" || argument == "--a1-cell-interrupt-check" ||
                   argument == "--m4-handling-check" || argument == "--a1-showcase-survey") {
            if (argument == "--a1-cell-interrupt-check") {
                const std::string_view phase = argc == 3 ? argv[2] : "";
                if (phase == "entry") gameOptions.cellInterruptTick = 117;
                else if (phase == "detached") gameOptions.cellInterruptTick = 161;
                else if (phase == "return") gameOptions.cellInterruptTick = 199;
                else {
                    std::cerr << "--a1-cell-interrupt-check requires entry, detached or return\n";
                    return 2;
                }
                ++i;
            } else if (argc != 2) {
                std::cerr << argument << " runs a standalone A1 capture\n";
                return 2;
            }
            gameOptions.a1LandingCheck = argument == "--a1-landing-check";
            gameOptions.a1HandlingCheck = argument == "--a1-handling-check" || argument == "--m4-handling-check" ||
                gameOptions.cellInterruptTick != 0;
            if (argument == "--m4-handling-check") {
                gameOptions.projectFPSPreview = true;
                gameOptions.projectRifleReady = true;
                gameOptions.firstPersonHandIK = true;
            }
            gameOptions.a1ShowcaseSurvey = argument == "--a1-showcase-survey";
            gameOptions.materialTextures = gameOptions.a1ShowcaseSurvey || gameOptions.a1HandlingCheck;
            if (gameOptions.a1HandlingCheck) {
                gameOptions.startInFacility = true;
                gameOptions.profileWidth = 1920;
                gameOptions.profileHeight = 1080;
                for (const auto& map : nemisis::dev::kPrototypeMaps) {
                    if (map.slug == "nysa") gameOptions.prototype = &map;
                }
            }
            gameOptions.autoEnterDevRange = true;
            gameOptions.lockDevRange = true;
        } else if (argument == "--sdl-debug" || argument == "--no-vulkan") {
            gameOptions.preferVulkanRenderer = false;
            gameOptions.requireVulkanRenderer = false;
            gameOptions.autoEnterDevRange = false;
            gameOptions.lockDevRange = false;
        } else if (argument == "--vulkan") {
            gameOptions.preferVulkanRenderer = true;
            gameOptions.requireVulkanRenderer = true;
        } else if (argument == "--dev-range") {
            gameOptions.autoEnterDevRange = true;
            gameOptions.lockDevRange = true;
        } else if (argument == "--vulkan-smoke-test") {
            smokeTest = true;
            gameOptions.preferVulkanRenderer = true;
            gameOptions.requireVulkanRenderer = true;
            gameOptions.autoEnterDevRange = false;
            gameOptions.lockDevRange = false;
        } else if (argument == "--vulkan-dev-range-smoke-test") {
            smokeTest = true;
            gameOptions.preferVulkanRenderer = true;
            gameOptions.requireVulkanRenderer = true;
            gameOptions.autoEnterDevRange = true;
            gameOptions.lockDevRange = true;
        } else if (argument == "--menu-flow-smoke-test") {
            smokeTest = true;
            gameOptions.preferVulkanRenderer = true;
            gameOptions.requireVulkanRenderer = true;
            gameOptions.autoEnterDevRange = false;
            gameOptions.lockDevRange = false;
            gameOptions.runMenuFlowSmoke = true;
        } else if (argument == "--sdl-debug-smoke-test") {
            smokeTest = true;
            gameOptions.preferVulkanRenderer = false;
            gameOptions.requireVulkanRenderer = false;
            gameOptions.autoEnterDevRange = false;
            gameOptions.lockDevRange = false;
        }
    }

    if (gameOptions.aureliaDuelCheck &&
        (gameOptions.matchRespawnCheck || gameOptions.joinRound || gameOptions.a1MatchPresentation)) {
        std::cerr << "The M4 duel cannot use a respawn check, --join-round or an A1 presentation\n";
        return 2;
    }
    if (gameOptions.matchCombatCheck) {
        if (!gameOptions.localMatchPort || !gameOptions.preferVulkanRenderer || gameOptions.profileMatch ||
            gameOptions.profileRange || gameOptions.facilityProfileTicks || gameOptions.prototypeReferenceRun ||
            gameOptions.uiShowcase || smokeTest || gameOptions.profileNoFrustum ||
            gameOptions.profileNoRanges) {
            std::cerr << "--match-combat-check requires --join and the normal Vulkan match route\n";
            return 2;
        }
        gameOptions.requireVulkanRenderer = true;
    }
    if (gameOptions.matchVideo && !gameOptions.profileMatch) {
        std::cerr << "--profile-match-video requires --profile-match\n";
        return 2;
    }
    if (gameOptions.profileMatchCombat && !gameOptions.profileMatch) {
        std::cerr << "--profile-match-combat requires --profile-match\n";
        return 2;
    }
    if (gameOptions.profileMatch) {
        if (!gameOptions.localMatchPort || gameOptions.profileRange || gameOptions.facilityProfileTicks ||
            gameOptions.prototypeReferenceRun || gameOptions.uiShowcase || smokeTest || profileSizeExplicit ||
            gameOptions.profileNoFrustum || gameOptions.profileNoRanges || !gameOptions.preferVulkanRenderer) {
            std::cerr << "--profile-match requires --join with the normal Vulkan match route and no other profile\n";
            return 2;
        }
        gameOptions.profileWidth = 1920;
        gameOptions.profileHeight = 1080;
        gameOptions.requireVulkanRenderer = true;
        // Standalone measurements default to uncapped presentation. The runner
        // may also request the automatic policy used by the normal game.
        if (!std::getenv("NOVACORE_PRESENT_MODE")) {
#ifdef _WIN32
            _putenv_s("NOVACORE_PRESENT_MODE", "immediate");
#else
            setenv("NOVACORE_PRESENT_MODE", "immediate", 0);
#endif
        }
    }
    if (gameOptions.facilityProfileTicks != 0) {
        if (gameOptions.profileRange || gameOptions.projectFPSLookDown) {
            std::cerr << "--profile-facility-ticks uses a fixed route and cannot be combined with --profile-range or --project-fps-look-down\n";
            return 2;
        }
        gameOptions.fullGame = true;
        gameOptions.startInFacility = true;
        gameOptions.profileRange = true;
    }
    if ((gameOptions.profileNoFrustum || gameOptions.profileNoRanges) &&
        !(gameOptions.facilityProfileTicks || gameOptions.prototypeReferenceRun)) {
        std::cerr << "--profile-no-frustum and --profile-no-ranges require a timed Facility or prototype reference run\n";
        return 2;
    }
    if (profileSizeExplicit && !gameOptions.profileRange && !gameOptions.matchCombatCheck && !gameOptions.runPrivateMatchSmoke) {
        std::cerr << "--profile-size requires a profiling mode or graphical combat check\n";
        return 2;
    }
    if (gameOptions.prototype && gameOptions.localMatchPort) {
        std::cerr << "Prototype maps are available in standalone exploration mode\n";
        return 2;
    }
    if (gameOptions.fullGame) {
        gameOptions.materialTextures = true;
        gameOptions.physicsProps = !gameOptions.localMatchPort && novacore::physics::RigidBodyWorld::backendAvailable();
#if defined(NEMISIS_PROJECT_FPS_PREVIEW) && defined(NEMISIS_ENABLE_HAND_IK)
        gameOptions.projectRifleReady = true;
        gameOptions.projectFPSPreview = true;
        gameOptions.firstPersonHandIK = true;
#endif
    }
    if (gameOptions.uiShowcase) {
        if (gameOptions.runMenuFlowSmoke || gameOptions.projectFPSPreview || gameOptions.firstPersonHandIK || gameOptions.physicsProps || gameOptions.directionalShadows || gameOptions.materialTextures) {
            std::cerr << "UI showcase cannot be combined with other preview profiles\n"; return 2;
        }
        if (!gameOptions.preferVulkanRenderer) {
            std::cerr << "--ui-showcase requires the Vulkan renderer\n"; return 2;
        }
        gameOptions.requireVulkanRenderer = true;
        gameOptions.autoEnterDevRange = false;
        gameOptions.lockDevRange = false;
    }
    if (gameOptions.physicsProps) {
        if (!novacore::physics::RigidBodyWorld::backendAvailable()) {
            std::cerr << "--physics-props requires NovaCore configured with -DNOVACORE_ENABLE_JOLT=ON\n";
            return 2;
        }
        gameOptions.autoEnterDevRange = true;
        gameOptions.lockDevRange = true;
    }
    if (gameOptions.directionalShadows || gameOptions.materialTextures) {
        gameOptions.autoEnterDevRange = true;
        gameOptions.lockDevRange = true;
    }
    if (smokeTest) {
        desc.maxFrames = (gameOptions.runDeploymentSmoke || gameOptions.runPrivateMatchSmoke) ? 0 : gameOptions.runMenuFlowSmoke ? 58 : gameOptions.physicsProps ? 120 :
            (gameOptions.firstPersonHandIK || gameOptions.projectFPSPreview) ? 60 : 5;
    }
    if (gameOptions.profileRange) {
        if (gameOptions.uiShowcase || smokeTest || gameOptions.localMatchPort) {
            std::cerr << "Profiling requires a standalone Vulkan run\n";
            return 2;
        }
        gameOptions.requireVulkanRenderer = true;
        gameOptions.preferVulkanRenderer = true;
        gameOptions.autoEnterDevRange = true;
        gameOptions.lockDevRange = true;
        if (gameOptions.facilityProfileTicks == 0) {
            desc.maxFrames = nemisis::game::kRangeProfileWarmupFrames + measuredFrames;
        }
    }

    if (gameOptions.projectFPSLookDown && !gameOptions.projectFPSPreview) {
        std::cerr << "--project-fps-look-down requires --project-fps-preview\n";
        return 2;
    }
    if (gameOptions.a1MatchPresentation && !gameOptions.localMatchPort && !profileSizeExplicit) {
        gameOptions.profileWidth = 1920;
        gameOptions.profileHeight = 1080;
    }
    if (gameOptions.fullGame || gameOptions.a1HandlingCheck) {
        gameOptions.autoEnterDevRange = gameOptions.profileRange && !gameOptions.startInFacility;
        gameOptions.lockDevRange = false;
    }
    if (gameOptions.projectFPSPreview && gameOptions.firstPersonHandIK && !gameOptions.projectRifleReady) {
        std::cerr << "Project hand IK is blocked: five weighted deform segments, nonuniform animated scales "
                     "and unapproved palm frames. Run --project-fps-preview without --first-person-hand-ik.\n";
        return 2;
    }

    if (gameOptions.prototypeReferenceRun && !gameOptions.prototype) {
        std::cerr << "--map-reference-run requires --map=<slug>\n";
        return 2;
    }
    if (stationaryReference) gameOptions.profileRange = false; // Use the normal stationary input path.
    if (surveyCaptureFrame && !gameOptions.prototypeCameraSurvey) {
        std::cerr << "--survey-frame requires --map-reference-run=survey or =colony\n";
        return 2;
    }
    if (surveyCaptureFrame && !gameOptions.prototypeColonySurvey &&
        *surveyCaptureFrame >= nemisis::dev::kSurveyFrames) {
        std::cerr << "--survey-frame is outside the survey route\n";
        return 2;
    }
    if (gameOptions.prototypeCameraSurvey &&
        !nemisis::dev::loreSurveyCamera(gameOptions.prototype->slug, 0, gameOptions.prototypeColonySurvey)) {
        std::cerr << "The camera survey requires --map=helion or --map=nysa; colony requires nysa\n";
        return 2;
    }
    try {
        auto game = std::make_unique<nemisis::game::GameApp>(gameOptions);
        novacore::core::Application app(desc);
        if (gameOptions.scriptedReference()) {
            // Fixed capture cadence makes the world, camera, animation and sky
            // phase identical when comparing a map's day and night rendering.
            game->onStartup();
            const auto surveyFrames = gameOptions.prototypeColonySurvey
                ? nemisis::dev::kColonySurveyFrames : nemisis::dev::kSurveyFrames;
            std::uint64_t frameCount = stationaryReference ? 360 : 120;
            if (gameOptions.prototypeCameraSurvey) frameCount = surveyCaptureFrame.value_or(surveyFrames - 1) + 1;
            if (gameOptions.a1ShowcaseSurvey) frameCount = 128;
            if (gameOptions.a1LandingCheck) frameCount = 200;
            if (gameOptions.traversalCheck) frameCount = 300;
            if (gameOptions.a1HandlingCheck) frameCount = 270;
            std::vector<double> handlingFrameMs;
            if (gameOptions.a1HandlingCheck) handlingFrameMs.reserve(frameCount);
            auto lastPresent = std::chrono::steady_clock::now();
            for (std::uint64_t index = 0; index < frameCount; ++index) {
                const novacore::core::FrameContext frame{index, index, 1./60., 1./60., 0};
                game->onFixedTick(frame);
                game->onFrame(frame);
                if (gameOptions.a1HandlingCheck) {
                    const auto now = std::chrono::steady_clock::now();
                    handlingFrameMs.push_back(std::chrono::duration<double, std::milli>(now - lastPresent).count());
                    lastPresent = now;
                }
                if (game->shouldQuit()) throw std::runtime_error("Reference run interrupted");
            }
            for (std::size_t i = 0; i < handlingFrameMs.size(); ++i) {
                std::cout << "a1_present_ms," << i << ',' << handlingFrameMs[i] << '\n';
            }
            if (surveyCaptureFrame) {
                // Leave the exact requested present on screen for an external capture.
                std::cout << "survey_capture_ready," << *surveyCaptureFrame << std::endl;
                std::this_thread::sleep_for(std::chrono::seconds(4));
            }
            game->onShutdown();
        } else {
            app.run(*game);
        }
    } catch (const std::exception& error) {
        std::cerr << "Nemisis startup/runtime failed: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
