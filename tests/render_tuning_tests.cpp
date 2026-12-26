#include "nemisis/dev/SurfaceWeather.hpp"
#include "nemisis/world/SurfaceExposure.hpp"
#include "nemisis/render/RenderTuning.hpp"
#include "nemisis/render/ShowcaseAtmosphere.hpp"
#include "../game/src/render/SurfaceProfile.hpp"
#include "novacore/world/WorldDocument.hpp"

#include <array>
#include <cstdlib>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <limits>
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

void testNysaWalkthrough() {
    using namespace nemisis::render;
    using novacore::render::RenderFrameInfo;
    novacore::world::WorldObject tree{};
    tree.id = "tradepost-arrival-tree";
    tree.position = {7, 0, 3};
    RenderFrameInfo day;
    day.lighting.sunDirection = {0, 1, 0};
    day.sky.horizonColor[2] = .73F;
#if defined(NOVACORE_RENDER_HAS_LOCAL_LIGHTS)
    day.worldMeshes.resize(3);
    day.worldMeshes[0].assetId = "map_nysa_sky_night";
    day.worldMeshes[1].assetId = "foliage";
    day.worldMeshes[2].assetId = "map_nysa_sky";
    day.worldMeshes[2].skyPanorama = true;
#endif
    applyNysaWalkthrough(day, {&tree, 1}, 2.5F, false, true);
    expect(day.materialTexturesEnabled && day.skyEnvironmentReflectionsEnabled &&
           day.directionalShadows.enabled && day.directionalShadows.resolution == 2048,
           "Nysa inspection uses the detailed material and shadow paths");
    expect(day.lighting.sunDirection.y == 1 && day.sky.horizonColor[2] == .73F,
           "Nysa retains the authored sky and sun direction");
#if defined(NOVACORE_RENDER_HAS_LOCAL_LIGHTS)
    expect(day.worldMeshes.size() == 2 && day.worldMeshes.front().assetId == "foliage" &&
           day.worldMeshes.back().skyPanorama, "a placed panorama cannot intersect the camera sky");
#endif
    RenderFrameInfo night, still, empty;
    empty.worldMeshes.resize(1);
    empty.worldMeshes.front().assetId = "map_nysa_sky";
    applyNysaWalkthrough(night, {&tree, 1}, 2.5F, true, true);
    applyNysaWalkthrough(still, {&tree, 1}, 2.5F, false, false);
    applyNysaWalkthrough(empty, {}, -1.0F, false, true);
    expect(empty.worldMeshes.size() == 1, "preserve placement if the native panorama is missing");
#if defined(NOVACORE_RENDER_HAS_SOLAR_SKY)
    expect(day.sky.solarAtmosphere && day.sky.cloudSeconds == 2.5F && !night.sky.solarAtmosphere &&
           still.sky.cloudSeconds == 0 && empty.sky.cloudSeconds == 0, "day and weather control solar animation");
#endif
#if defined(NOVACORE_RENDER_HAS_SOLAR_FOG)
    expect(day.lighting.heightFog.solarScattering && !night.lighting.heightFog.solarScattering,
           "sun scattering only in daylight");
#endif
#if defined(NOVACORE_RENDER_HAS_ATMOSPHERIC_EFFECTS)
    expect(day.atmosphericEffects.size() == 1 && day.atmosphericEffects.front().position.z == 3 &&
           day.atmosphericEffects.front().seconds == 2.5F && night.atmosphericEffects.empty() &&
           still.atmosphericEffects.empty() && empty.atmosphericEffects.empty(),
           "windblown pollen follows the editable tree, daylight and the effects switch");
#endif
    nemisis::settings::VideoSettings video{};
    video.skyReflectionsEnabled = false;
    video.shadowResolution = 512;
    applyVideoSettings(day, video, true, true);
    expect(!day.skyEnvironmentReflectionsEnabled && day.directionalShadows.resolution == 512,
           "video overrides also apply to Nysa");
}

void testAureliaAfternoon() {
    using namespace nemisis::render;
    using novacore::render::RenderFrameInfo;
    std::array<novacore::world::WorldObject, 2> anchors{};
    anchors[0].id = "obj-0848";
    anchors[0].position = {12, 0, 3};
    anchors[1].id = "obj-0416";
    anchors[1].position = {21, 0, 4};
    RenderFrameInfo market, quiet, empty;
    applyShowcaseAtmosphere(market, "aurelia-study", anchors, 8.0F, true);
    applyShowcaseAtmosphere(quiet, "aurelia-study", anchors, 8.0F, false);
    applyShowcaseAtmosphere(empty, "aurelia-study", {}, -1.0F, true);
    expect(market.materialTexturesEnabled && market.sky.enabled && market.directionalShadows.enabled &&
           market.skyEnvironmentReflectionsEnabled, "Aurelia has lit surfaces, sky reflections and sun shadows");
    const auto& sun = market.directionalShadows;
    const float span = 4.0F * sun.distance;
    expect(sun.depthBias > 0 && sun.depthBias * span < 0.01F &&
           sun.normalBias > 0 && (sun.depthBias + sun.normalBias) * span < 0.04F &&
           sun.depthBias == quiet.directionalShadows.depthBias,
           "Aurelia keeps sun contacts close to the receiver in both weather modes");
#if defined(NOVACORE_RENDER_HAS_GTAO)
    expect(market.gtaoStrength > 0 && market.gtaoStrength == quiet.gtaoStrength,
           "Aurelia contact shading is independent of particle weather");
#endif
    expect(quiet.directionalShadows.enabled && quiet.lighting.sunDirection.y > 0.35F &&
           quiet.lighting.sunDirection.y == market.lighting.sunDirection.y, "quiet mode preserves afternoon light");
#if defined(NOVACORE_RENDER_HAS_SOLAR_SKY)
    expect(market.sky.solarAtmosphere && market.sky.cloudSeconds == 8.0F &&
           quiet.sky.cloudSeconds == 0 && empty.sky.cloudSeconds == 0, "Aurelia uses a bounded presentation clock");
#endif
#if defined(NOVACORE_RENDER_HAS_LOCAL_LIGHTS)
    expect(market.lighting.heightFog.density > 0 && market.lighting.pointLightCount == 1 &&
           market.lighting.pointLights[0].position.x == 12 && quiet.lighting.pointLightCount == 0 &&
           empty.lighting.pointLightCount == 0, "firelight follows the editable rubble and respects weather");
#endif
#if defined(NOVACORE_RENDER_HAS_ATMOSPHERIC_EFFECTS)
    expect(market.atmosphericEffects.size() == 2 && quiet.atmosphericEffects.empty() &&
           empty.atmosphericEffects.empty(), "removing the rubble and paving also removes their emitters");
#endif
    nemisis::settings::VideoSettings video{};
    video.skyReflectionsEnabled = false;
    video.shadowMethod = nemisis::settings::ShadowMethod::Off;
    applyVideoSettings(market, video, true, true);
#if defined(NOVACORE_RENDER_HAS_GTAO)
    expect(market.gtaoStrength == 0, "disabling shadows also disables screen-space contact shading");
    video.shadowMethod = nemisis::settings::ShadowMethod::Sun;
    applyVideoSettings(quiet, video, true, true);
    expect(quiet.directionalShadows.enabled && quiet.gtaoStrength == 0, "sun only skips GTAO");
    video.shadowMethod = nemisis::settings::ShadowMethod::Contact;
    applyVideoSettings(empty, video, true, true);
    expect(!empty.directionalShadows.enabled && empty.gtaoStrength > 0, "contact only keeps GTAO");
#endif
    expect(!market.skyEnvironmentReflectionsEnabled && !market.directionalShadows.enabled,
           "Aurelia still honors user shadow and reflection overrides");
}

void testShowcaseAtmosphere() {
    using namespace nemisis::render;
    using novacore::render::RenderFrameInfo;
    novacore::world::WorldObject log{};
    log.id = "hearth-log-cross";
    log.position = {8, 0, 7};
    RenderFrameInfo pond;
    pond.worldMeshes.resize(2);
    pond.worldMeshes[0].assetId = "env_thd_pond_water";
    pond.worldMeshes[1].assetId = "shore";
    applyShowcaseAtmosphere(pond, pondWorld, {}, 2.5F, true);
    expect(pond.skyEnvironmentReflectionsEnabled && pond.directionalShadows.enabled, "pond receives sunlight");
#if defined(NOVACORE_RENDER_HAS_SURFACE_RIPPLES)
    expect(pond.worldMeshes[0].surfaceRippleSeconds == 2.5F && pond.worldMeshes[1].surfaceRippleSeconds < 0,
           "ripples only affect water placed in the pond study");
    applyShowcaseAtmosphere(pond, pondWorld, {}, 7.0F, false);
    expect(pond.worldMeshes[0].surfaceRippleSeconds == 0, "weather switch freezes pond ripples");
    RenderFrameInfo park;
    park.worldMeshes.resize(2);
    park.worldMeshes[0].assetId = "env_aur_lago_acqua";
    park.worldMeshes[1].assetId = "env_aur_giardino_bridge_deck";
    applyShowcaseAtmosphere(park, "aurelia-study", {}, 4.25F, true);
    expect(park.worldMeshes[0].surfaceRippleSeconds == 4.25F &&
           park.worldMeshes[1].surfaceRippleSeconds < 0, "Aurelia animates the pond, never the bridge");
#if defined(NOVACORE_RENDER_HAS_PLANAR_WATER)
    expect(park.planarReflectionsEnabled && pond.planarReflectionsEnabled &&
           park.worldMeshes[0].waterDepthMeters > pond.worldMeshes[0].waterDepthMeters &&
           pond.worldMeshes[0].waterDepthMeters > 0 && park.worldMeshes[1].waterDepthMeters == 0,
           "only the two water beds carry optical depth and can focus sunlight");
#endif
    applyShowcaseAtmosphere(park, "aurelia-study", {}, 6.0F, false);
    expect(park.worldMeshes[0].surfaceRippleSeconds == 0, "Aurelia freezes ripples with effects off");
    applyShowcaseAtmosphere(park, "aurelia-study", {}, -1.0F, true);
    expect(park.worldMeshes[0].surfaceRippleSeconds == 0, "negative pond time is clamped");
#endif
    RenderFrameInfo meadow;
    applyShowcaseAtmosphere(meadow, meadowWorld, {}, 2.5F, false);
    expect(meadow.materialTexturesEnabled && meadow.skyEnvironmentReflectionsEnabled &&
           meadow.directionalShadows.enabled && meadow.directionalShadows.distance == 12.0F,
           "blades use a tight shadow volume and sky reflection");
    RenderFrameInfo frame;
    const auto anchor = std::span{&log, 1U};
    applyShowcaseAtmosphere(frame, "other", anchor, 8.0F, true);
    expect(!frame.sky.enabled && !frame.directionalShadows.enabled, "other authored maps remain unchanged");
    applyShowcaseAtmosphere(frame, sundownWorld, anchor, 8.0F, true);
    expect(frame.materialTexturesEnabled && frame.sky.enabled && frame.directionalShadows.enabled &&
               frame.skyEnvironmentReflectionsEnabled,
           "the clearing shares one solar key with shadows and the sky reflection");
#if defined(NOVACORE_RENDER_HAS_LOCAL_LIGHTS)
    expect(frame.lighting.heightFog.density > 0 && frame.lighting.pointLightCount == 1 &&
           frame.lighting.pointLights[0].position.x == 8, "visible light follows the edited log");
#endif
#if defined(NOVACORE_RENDER_HAS_SOLAR_SKY)
    expect(frame.sky.solarAtmosphere && frame.sky.cloudSeconds == 8.0F, "clouds follow presentation time");
#endif
#if defined(NOVACORE_RENDER_HAS_ATMOSPHERIC_EFFECTS)
    expect(frame.atmosphericEffects.size() == 2 && frame.atmosphericEffects.back().position.z == 7,
           "dust and anchored fire submitted");
    RenderFrameInfo disabled;
    applyShowcaseAtmosphere(disabled, sundownWorld, anchor, 1.0F, false);
    expect(disabled.atmosphericEffects.empty() && disabled.lighting.pointLightCount == 0,
           "effects disabled removes both the fire and its glow");
    RenderFrameInfo missing;
    applyShowcaseAtmosphere(missing, sundownWorld, {}, 3.0F, true);
    expect(missing.atmosphericEffects.size() == 1 && missing.lighting.pointLightCount == 0,
           "removing the log leaves only drifting dust");
    log.id = "holo-projector";
    RenderFrameInfo lab;
    applyShowcaseAtmosphere(lab, "nysa-signal-lab", anchor, 1.5F, true);
    expect(lab.atmosphericEffects.empty(), "pulse expires");
    applyShowcaseAtmosphere(lab, "nysa-signal-lab", anchor, 6.125F, true);
    expect(lab.atmosphericEffects.size() == 1 && lab.atmosphericEffects[0].seconds == 0.125F,
           "projector starts another pulse in the next cycle");
#endif
}

void testSurfaceWeather() {
    novacore::core::ConfigDocument doc;
    doc.set("weather.rain_film", "0.625");
    doc.set("weather.snow_cover", "1.5");
    const auto tuning = nemisis::render::devRenderTuningFromConfig(doc);
    const auto reset = nemisis::render::devRenderTuningFromConfig({}, tuning);
    expect(reset.rainFilm == 0.F && reset.snowCover == 0.F, "removing keys clears weather on reload");
    expect(tuning.rainFilm == .625F && tuning.snowCover == 1.F, "weather levels are independent and bounded");
    using namespace novacore::world;
    const auto deck = WorldMeshInstance{"env_aur_giardino_bridge_deck"};
    const std::vector<WorldObject> objects{
        {"a","Outside",{7,0,0},deck,"stone"},
        {"roof","Carport",{0,4,0},WorldBox{{2,.2F,3},false},"tile"},
        {"marker","Ignored",{},WorldMarker{"spawn"}},
        {"b","Inside",{0,0,0},deck},
        {"c","Above",{0,5,0},deck},
        {"d","Pond",{7,0,0},WorldMeshInstance{"env_aur_lago_acqua"}},
        {"e","Interior",{7,0,0},WorldMeshInstance{"env_aur_galleria_libreria"}},
        {"f","Character",{7,0,0},WorldMeshInstance{"operator"},"env_aur_prato_sentiero"},
        {"g","Covered seat",{2,0,3},WorldMeshInstance{"env_aur_passeggio_panca"}}};
    const std::map<std::string,novacore::assets::StaticMeshBounds> bounds{
        {deck.assetId, {{0,0,0},{1,.1F,.5F}}},
        {"env_aur_passeggio_panca", {{0,.5F,0},{.5F,.5F,.2F}}},
        {"env_aur_canopy_red", {{1,0,0},{2,.2F,.5F}}}};
    expect(nemisis::world::outdoorExposure(objects, bounds) == std::vector<std::uint8_t>{1,0,0,1,0,0,0,0},
           "exposure follows instance order, texture overrides and shelter");
    const std::vector<WorldObject> streets{
        {"g","Public ground",{0,-.2F,0},WorldBox{{150,.2F,114},true},"stone"},
        {"c","Covered",{0,-.1F,0},WorldBox{{1,.1F,1},true},"tile"},
        {"p","Path",{12,-.1F,0},WorldBox{{1,.1F,1},true},"tile"},
        {"r","Awning",{0,4,0},WorldBox{{2,.2F,3},false},"tile"}};
    expect(nemisis::world::outdoorExposure(streets, {}) == std::vector<std::uint8_t>{1,0,1,0},
           "street remains exposed while small covered slabs and roofs stay dry");
    const std::vector<WorldObject> awning{
        {"roof","Awning",{0,4,0},WorldMeshInstance{"env_aur_canopy_red",{0,90,0},{2,1,1}},"fabric"},
        {"i","Beneath offset roof",{0,0,-5},deck},
        {"j","Past short end",{0,0,3},deck},
        {"k","Partial overlap",{1.25F,0,-5},deck},
        {"l","Above awning",{0,6,-5},deck},
        {"m","Under roof edge",{9.3F,0,10},deck},
        {"box","Roof slab",{10,4,10},WorldBox{{.5F,.1F,2},false}}};
    expect(nemisis::world::outdoorExposure(awning, bounds) == std::vector<std::uint8_t>{0,0,1,0,1,0},
           "rotated off-centre roof and slab protect partial footprints without covering objects above");
    expect(nemisis::world::outdoorExposure(awning, {}).empty(), "missing roof bounds fail closed");
}

void testWeatherControls() {
    using namespace nemisis::dev;
    constexpr auto rain = SurfaceLayer::Rain, snow = SurfaceLayer::Snow;
    constexpr auto live = SurfaceStatus::Live;
    SurfaceWeather weather;
    const SurfaceLevels scene{.625F,.3F};
    auto sample = weather.advance(0, scene, live);
    expect(sample.rainFilm == scene.rainFilm && sample.snowCover == scene.snowCover,
           "configured captures have no unwanted startup ramp");
    weather.step(rain, 1);
    expect(weather.target(rain) == .68F && !weather.overridden(snow), "one edit owns only one channel");
    sample = weather.advance(1, {.25F,.9F}, live);
    expect(sample.rainFilm == .68F && sample.snowCover == .9F, "reload updates unedited values");
    weather.dry();
    sample = weather.advance(.05, scene, live);
    expect(sample.rainFilm > 0 && sample.rainFilm < .68F && sample.snowCover > 0 && sample.snowCover < .9F,
           "dry reset eases both channels");
    sample = weather.advance(.7, scene, live);
    expect(sample.rainFilm == 0 && sample.snowCover == 0, "dry reset wins over wet configuration exactly");
    weather.followConfig();
    sample = weather.advance(1, scene, live);
    expect(sample.rainFilm == .625F && sample.snowCover == .3F, "restore follows current configuration");
    for (int i = 0; i != 30; ++i) {
        weather.step(rain, -1);
        weather.step(snow, 1);
    }
    expect(weather.target(rain) == 0 && weather.target(snow) == 1, "step inputs saturate without wrapping");
    weather.followConfig();
    const float nan = std::numeric_limits<float>::quiet_NaN();
    sample = weather.advance(1, {nan,2}, live);
    expect(sample.rainFilm == 0 && sample.snowCover == 1, "unsafe configuration is bounded");
    weather.set(rain, 1);
    weather.set(snow, nan);
    sample = weather.advance(nan, {}, live);
    sample = weather.advance(-1, {}, live);
    expect(sample.rainFilm == 0 && sample.snowCover == 1 && weather.target(snow) == 0,
           "invalid elapsed time cannot advance a transition");
    expect(surfaceStatus(true,true,true,true) == SurfaceStatus::Match &&
           surfaceStatus(false,false,true,true) == SurfaceStatus::LocalMapRequired &&
           surfaceStatus(true,false,false,true) == SurfaceStatus::EffectsOff &&
           surfaceStatus(true,false,true,false) == SurfaceStatus::NoReceivers &&
           surfaceStatus(true,false,true,true) == live, "only enabled, local, exposed scenery is live");
    for (auto status : {SurfaceStatus::Match, SurfaceStatus::EffectsOff, SurfaceStatus::LocalMapRequired,
                        SurfaceStatus::NoReceivers, SurfaceStatus::MaterialsOff}) {
        sample = weather.advance(0, scene, status);
        expect(sample.rainFilm == 0 && sample.snowCover == 0, "disallowed scenes never inherit weather");
        sample = weather.advance(.1, scene, live);
        expect(sample.rainFilm > 0 && sample.rainFilm < 1 && sample.snowCover == 0,
               "returning to local surfaces fades toward the retained overrides");
    }
}

void testWeatherCadence() {
    using namespace nemisis::dev;
    // Split at identical wall-clock events, including interrupted fades and
    // an edit while the other channel remains in motion.
    const auto trace = [](int rate) {
        constexpr std::array irregular{.043,.001,.031,.003,.008,.077,.006};
        SurfaceWeather w;
        std::size_t n = 0;
        auto sample = w.advance(0, {}, SurfaceStatus::Live);
        const auto run = [&](double remaining) {
            while (remaining > 0) {
                const double dt = std::min(remaining, rate ? 1. / rate : irregular[n++ % irregular.size()]);
                sample = w.advance(dt, {}, SurfaceStatus::Live);
                remaining -= dt;
            }
            return sample;
        };
        w.set(SurfaceLayer::Rain, 1);
        w.set(SurfaceLayer::Snow, .8F);
        const auto a = run(.125);
        w.set(SurfaceLayer::Rain, .17F);
        const auto b = w.advance(0, {}, SurfaceStatus::Live);
        expect(a.rainFilm == b.rainFilm && a.snowCover == b.snowCover, "retarget stays continuous");
        const auto c = run(.25);
        expect(a.rainFilm > c.rainFilm && a.snowCover < c.snowCover, "retarget leaves snow progressing");
        w.dry();
        const auto d = run(.25);
        const auto e = run(.5);
        expect(e.rainFilm == 0 && e.snowCover == 0, "settled dry is exact at every cadence");
        return std::array{a,c,d,e};
    };
    const auto reference = trace(0);
    for (const int rate : {60,120,165,240}) {
        const auto actual = trace(rate);
        for (std::size_t i = 0; i < reference.size(); ++i)
            expect(std::abs(reference[i].rainFilm - actual[i].rainFilm) < 1e-6F &&
                   std::abs(reference[i].snowCover - actual[i].snowCover) < 1e-6F,
                   "weather follows elapsed time across regular and irregular frames");
    }
}

void testRenderTuningLoadsLightingAndCamera() {
    novacore::core::ConfigDocument document;
    document.set("lighting.sun_direction.x", "0");
    document.set("lighting.sun_direction.y", "10");
    document.set("lighting.sun_direction.z", "0");
    document.set("lighting.fill_direction.x", "-2");
    document.set("lighting.fill_direction.y", "1");
    document.set("lighting.fill_direction.z", "0");
    document.set("lighting.ambient_intensity", "0.52");
    document.set("lighting.fill_intensity", "0.31");
    document.set("lighting.rim_intensity", "0.24");
    document.set("lighting.specular_intensity", "0.19");
    document.set("lighting.contrast", "1.22");
    document.set("lighting.saturation", "1.15");
    document.set("sky.enabled", "true");
    document.set("sky.zenith_color.x", "0.12");
    document.set("sky.zenith_color.y", "0.22");
    document.set("sky.zenith_color.z", "0.44");
    document.set("sky.horizon_color.x", "0.55");
    document.set("sky.horizon_color.y", "0.66");
    document.set("sky.horizon_color.z", "0.77");
    document.set("sky.ground_color.x", "0.03");
    document.set("sky.ground_color.y", "0.04");
    document.set("sky.ground_color.z", "0.05");
    document.set("sky.horizon_height", "0.41");
    document.set("sky.gradient_power", "1.7");
    document.set("sky.exposure", "1.2");
    document.set("sky.sun_angular_radius_degrees", "2.2");
    document.set("sky.sun_intensity", "1.8");
    document.set("sky.haze_strength", "0.36");
    document.set("sky.cloud_strength", "0.28");
    document.set("lighting.contact_shadows_enabled", "true");
    document.set("lighting.contact_shadow_opacity", "0.52");
    document.set("lighting.contact_shadow_softness", "0.71");
    document.set("camera.vertical_fov_degrees", "82");
    document.set("camera.near_plane", "0.05");
    document.set("camera.far_plane", "250");
    document.set("debug.world_lines", "false");

    const auto tuning = nemisis::render::devRenderTuningFromConfig(document);
    expect(tuning.lighting.sunDirection.x == 0.0F, "render tuning keeps sun x");
    expect(tuning.lighting.sunDirection.y > 0.99F, "render tuning normalizes sun y");
    expect(tuning.lighting.sunDirection.z == 0.0F, "render tuning keeps sun z");
    expect(tuning.lighting.fillDirection.x < -0.89F, "render tuning normalizes fill direction x");
    expect(tuning.lighting.fillDirection.y > 0.44F, "render tuning normalizes fill direction y");
    expect(tuning.lighting.ambientIntensity > 0.51F && tuning.lighting.ambientIntensity < 0.53F, "render tuning loads ambient");
    expect(tuning.lighting.fillIntensity > 0.30F && tuning.lighting.fillIntensity < 0.32F, "render tuning loads fill intensity");
    expect(tuning.lighting.rimIntensity > 0.23F && tuning.lighting.rimIntensity < 0.25F, "render tuning loads rim intensity");
    expect(tuning.lighting.specularIntensity > 0.18F && tuning.lighting.specularIntensity < 0.20F, "render tuning loads specular intensity");
    expect(tuning.lighting.contrast > 1.21F && tuning.lighting.contrast < 1.23F, "render tuning loads contrast");
    expect(tuning.lighting.saturation > 1.14F && tuning.lighting.saturation < 1.16F, "render tuning loads saturation");
    expect(tuning.sky.enabled, "render tuning enables sky");
    expect(tuning.sky.zenithColor[2] > 0.43F && tuning.sky.zenithColor[2] < 0.45F, "render tuning loads sky zenith");
    expect(tuning.sky.horizonColor[1] > 0.65F && tuning.sky.horizonColor[1] < 0.67F, "render tuning loads sky horizon");
    expect(tuning.sky.groundColor[0] > 0.02F && tuning.sky.groundColor[0] < 0.04F, "render tuning loads sky ground");
    expect(tuning.sky.horizonHeight > 0.40F && tuning.sky.horizonHeight < 0.42F, "render tuning loads sky horizon height");
    expect(tuning.sky.gradientPower > 1.69F && tuning.sky.gradientPower < 1.71F, "render tuning loads sky power");
    expect(tuning.sky.exposure > 1.19F && tuning.sky.exposure < 1.21F, "render tuning loads sky exposure");
    expect(tuning.sky.sunAngularRadiusDegrees > 2.19F && tuning.sky.sunAngularRadiusDegrees < 2.21F, "render tuning loads sun radius");
    expect(tuning.sky.sunIntensity > 1.79F && tuning.sky.sunIntensity < 1.81F, "render tuning loads sun intensity");
    expect(tuning.sky.hazeStrength > 0.35F && tuning.sky.hazeStrength < 0.37F, "render tuning loads atmospheric haze");
    expect(tuning.sky.cloudStrength > 0.27F && tuning.sky.cloudStrength < 0.29F, "render tuning loads cloud coverage");
    expect(tuning.lighting.contactShadowsEnabled, "render tuning enables contact shadows");
    expect(tuning.lighting.contactShadowOpacity > 0.51F && tuning.lighting.contactShadowOpacity < 0.53F, "render tuning loads shadow opacity");
    expect(tuning.lighting.contactShadowSoftness > 0.70F && tuning.lighting.contactShadowSoftness < 0.72F, "render tuning loads shadow softness");
    expect(tuning.verticalFovDegrees == 82.0F, "render tuning loads FOV");
    expect(tuning.nearPlane == 0.05F, "render tuning loads near plane");
    expect(tuning.farPlane == 250.0F, "render tuning loads far plane");
    expect(!tuning.showWorldDebugLines, "render tuning loads debug line toggle");
}

void testRenderTuningClampsUnsafeValues() {
    novacore::core::ConfigDocument document;
    document.set("lighting.sun_direction.x", "0");
    document.set("lighting.sun_direction.y", "0");
    document.set("lighting.sun_direction.z", "0");
    document.set("lighting.ambient_intensity", "2.0");
    document.set("lighting.fill_intensity", "5.0");
    document.set("lighting.rim_intensity", "-1.0");
    document.set("lighting.specular_intensity", "2.0");
    document.set("lighting.contrast", "8.0");
    document.set("lighting.saturation", "-2.0");
    document.set("sky.horizon_height", "2.0");
    document.set("sky.gradient_power", "-1.0");
    document.set("sky.exposure", "9.0");
    document.set("sky.sun_angular_radius_degrees", "90.0");
    document.set("sky.sun_intensity", "20.0");
    document.set("sky.haze_strength", "2.0");
    document.set("sky.cloud_strength", "-2.0");
    document.set("lighting.contact_shadow_opacity", "4.0");
    document.set("lighting.contact_shadow_softness", "-1.0");
    document.set("camera.vertical_fov_degrees", "140");
    document.set("camera.near_plane", "-1");
    document.set("camera.far_plane", "0.1");

    nemisis::render::DevRenderTuning fallback{};
    fallback.lighting.sunDirection = {0.25F, 0.75F, 0.25F};
    fallback.lighting.ambientIntensity = 0.33F;
    fallback.verticalFovDegrees = 70.0F;
    fallback.nearPlane = 0.04F;
    fallback.farPlane = 100.0F;

    const auto tuning = nemisis::render::devRenderTuningFromConfig(document, fallback);
    expect(tuning.lighting.sunDirection.x == fallback.lighting.sunDirection.x, "zero sun direction falls back x");
    expect(tuning.lighting.sunDirection.y == fallback.lighting.sunDirection.y, "zero sun direction falls back y");
    expect(tuning.lighting.ambientIntensity == 0.95F, "ambient clamps high");
    expect(tuning.lighting.fillIntensity == 1.0F, "fill intensity clamps high");
    expect(tuning.lighting.rimIntensity == 0.0F, "rim intensity clamps low");
    expect(tuning.lighting.specularIntensity == 1.0F, "specular intensity clamps high");
    expect(tuning.lighting.contrast == 1.8F, "contrast clamps high");
    expect(tuning.lighting.saturation == 0.0F, "saturation clamps low");
    expect(tuning.sky.horizonHeight == 0.95F, "sky horizon clamps high");
    expect(tuning.sky.gradientPower == 0.20F, "sky power clamps low");
    expect(tuning.sky.exposure == 4.0F, "sky exposure clamps high");
    expect(tuning.sky.sunAngularRadiusDegrees == 12.0F, "sky sun radius clamps high");
    expect(tuning.sky.sunIntensity == 8.0F, "sky sun intensity clamps high");
    expect(tuning.sky.hazeStrength == 1.0F, "sky haze clamps high");
    expect(tuning.sky.cloudStrength == 0.0F, "sky clouds clamp low");
    expect(tuning.lighting.contactShadowOpacity == 1.0F, "shadow opacity clamps high");
    expect(tuning.lighting.contactShadowSoftness == 0.05F, "shadow softness clamps low");
    expect(tuning.verticalFovDegrees == 105.0F, "FOV clamps high");
    expect(tuning.nearPlane == 0.01F, "near plane clamps low");
    expect(tuning.farPlane > tuning.nearPlane, "far plane stays beyond near plane");
}

void testRenderTuningPreservesFallbacksWhenMissing() {
    novacore::core::ConfigDocument document;
    nemisis::render::DevRenderTuning fallback{};
    fallback.lighting.ambientIntensity = 0.44F;
    fallback.sky.enabled = false;
    fallback.sky.exposure = 0.80F;
    fallback.verticalFovDegrees = 78.0F;
    fallback.showWorldDebugLines = false;

    const auto tuning = nemisis::render::devRenderTuningFromConfig(document, fallback);
    expect(tuning.lighting.ambientIntensity == 0.44F, "missing ambient preserves fallback");
    expect(!tuning.sky.enabled, "missing sky toggle preserves fallback");
    expect(tuning.sky.exposure == 0.80F, "missing sky exposure preserves fallback");
    expect(tuning.verticalFovDegrees == 78.0F, "missing FOV preserves fallback");
    expect(!tuning.showWorldDebugLines, "missing debug toggle preserves fallback");
}

void testDevRangeProfileSunIsVisibleAtLevelPitch() {
    const auto path = std::filesystem::path{NEMISIS_SOURCE_ROOT} / "configs/render/dev_range_render.json";
    std::ifstream file(path);
    expect(file.good(), "actual Dev Range profile opens");
    const std::string text{std::istreambuf_iterator<char>{file}, std::istreambuf_iterator<char>{}};
    novacore::core::ConfigDocument document;
    expect(novacore::core::parseJsonConfig(text, document).ok(), "actual Dev Range profile parses");
    const auto tuning = nemisis::render::devRenderTuningFromConfig(document);
    expect(tuning.rainFilm == 0 && tuning.snowCover == 0, "shipped training profile stays dry");
#if defined(NOVACORE_RENDER_HAS_LOCAL_LIGHTS)
    expect(tuning.facilityHeightFog.density > 0.0F && tuning.facilityHeightFog.startDistance == 8.0F,
        "shipped Facility atmosphere leaves the first eight metres clear");
    expect(tuning.lighting.heightFog.density == 0.0F, "Dev Range keeps its separate clear air");
#endif
    const auto sun = tuning.lighting.sunDirection;
    const float elevation = std::atan2(sun.y, std::sqrt(sun.x * sun.x + sun.z * sun.z));
    constexpr float radians = 3.14159265358979323846F / 180.F;
    expect(elevation > 10.F * radians && elevation < 30.F * radians,
           "profile uses a low above-horizon sun rather than the previous 62.7-degree elevation");
    expect(elevation < tuning.verticalFovDegrees * radians * .5F,
           "level camera can see the sun when facing its azimuth");
    const nemisis::render::DevRenderTuning fallback;
    expect(std::abs(sun.y - fallback.lighting.sunDirection.y) < 1e-5F,
           "missing profile uses the same sun elevation");
}

void testDirectionalShadowQualityBounds() {
    novacore::core::ConfigDocument document;
    document.set("facility.sky_reflections", "true");
    document.set("facility.directional_shadows", "true");
    const auto facility = nemisis::render::devRenderTuningFromConfig(document);
    expect(facility.facilitySkyReflections && facility.facilityDirectionalShadows,
        "facility can enable sky reflections and shadows independently of the test range");
    expect(!nemisis::render::devRenderTuningFromConfig(document).directionalShadows.enabled,
        "unvalidated shadow preview stays off by default");
    document.set("directional_shadows.enabled", "true");
    document.set("directional_shadows.resolution", "2048");
    document.set("directional_shadows.distance_m", "60");
    document.set("directional_shadows.depth_bias", "0.001");
    document.set("directional_shadows.normal_bias", "0.003");
    const auto valid = nemisis::render::devRenderTuningFromConfig(document).directionalShadows;
    expect(valid.enabled && valid.resolution == 2048 && valid.distance == 60 &&
        valid.depthBias == .001F && valid.normalBias == .003F,
        "shadow quality config reaches the real public renderer settings");
    document.set("directional_shadows.resolution", "-1e30");
    document.set("directional_shadows.distance_m", "300");
    document.set("directional_shadows.depth_bias", "nan");
    document.set("directional_shadows.normal_bias", "-1");
    const auto bounded = nemisis::render::devRenderTuningFromConfig(document).directionalShadows;
    expect(bounded.resolution == 1024 && bounded.distance == 150 &&
        bounded.depthBias == .0007F && bounded.normalBias == 0,
        "invalid resolution/nonfinite bias falls back and finite values stay in engine limits");
}

void testVideoSettingsUseRenderedFrameContracts() {
    using nemisis::settings::ShadowMethod;
    nemisis::settings::VideoSettings video;
    novacore::render::RenderFrameInfo authored;
    authored.directionalShadows = {true, 256, 45, .001F, .002F};
    authored.lighting.contactShadowsEnabled = true;
    authored.skyEnvironmentReflectionsEnabled = true;
    authored.worldMeshRangeCulling = false; // Explicit profiling override.
    authored.bloomStrength = .16F;
#if defined(NOVACORE_RENDER_HAS_LOCAL_LIGHTS)
    authored.lighting.heightFog.density = .01F;
#endif
#if defined(NOVACORE_RENDER_HAS_SOLAR_SKY)
    authored.sky.solarAtmosphere = true;
    authored.sky.cloudSeconds = 12.0F;
#endif
#if defined(NOVACORE_RENDER_HAS_ATMOSPHERIC_EFFECTS)
    authored.atmosphericEffects.emplace_back();
#endif
    {
        using namespace nemisis::settings;
        auto choice = video;
        novacore::render::RendererCreateInfo startup;
        auto preview = authored;
        applyGraphicsPreset(choice, GraphicsPreset::Performance);
        nemisis::render::applyVideoStartupSettings(startup, choice);
        nemisis::render::applyVideoSettings(preview, choice, true, true, startup.linearHdr);
        expect(startup.linearHdr && startup.linearHdrScale == .6F && preview.temporalResolve &&
            !preview.directionalShadows.enabled && !preview.lighting.contactShadowsEnabled &&
            preview.screenReflectionStrength == 0 && preview.indirectLightingStrength == 0,
            "performance reduces pixel count and disables expensive lighting");
        applyGraphicsPreset(choice, GraphicsPreset::Ultra);
        choice.shadowDistanceMeters = 60;
        nemisis::render::applyVideoStartupSettings(startup, choice);
        nemisis::render::applyVideoSettings(preview, choice, true, true, startup.linearHdr);
        expect(startup.linearHdrScale == 1.F && preview.directionalShadows.enabled &&
            preview.directionalShadows.distance == 60.F && preview.directionalShadows.resolution == 2048 &&
            preview.screenReflectionStrength > 0, "ultra supports a wider sun shadow radius");
        applyGraphicsPreset(choice, GraphicsPreset::Default);
        expect(choice == video, "default preset restores original rendering settings");
        choice.hdrScalePercent = 50;
        nemisis::render::applyVideoStartupSettings(startup, choice);
        expect(!startup.linearHdr && startup.linearHdrScale == 1.F, "standard remains native");
    }
    auto defaults = authored;
    nemisis::render::applyVideoSettings(defaults, video, true, true);
    expect(defaults.directionalShadows.enabled && defaults.directionalShadows.resolution == 256 &&
        defaults.lighting.contactShadowsEnabled && defaults.skyEnvironmentReflectionsEnabled &&
        !defaults.worldMeshRangeCulling && defaults.bloomStrength == .16F,
        "defaults retain the scene's authored effects and explicit profiling overrides");

    video.shadowResolution = 512;
    video.bloomEnabled = false;
    video.fxaaEnabled = true;
    video.materialImageBudgetMiB = 1536;
    video.frustumCullingEnabled = false;
    video.meshRangeCullingEnabled = false;
    video.skyReflectionsEnabled = false;
    video.trainingFogEnabled = false;
    video.atmosphericEffectsEnabled = false;
    for (const auto method : {ShadowMethod::Off, ShadowMethod::Contact, ShadowMethod::Sun, ShadowMethod::SunAndContact}) {
        video.shadowMethod = method;
        auto frame = authored;
        frame.worldMeshRangeCulling = true;
        nemisis::render::applyVideoSettings(frame, video, true, true);
        expect(frame.directionalShadows.enabled == (method == ShadowMethod::Sun || method == ShadowMethod::SunAndContact) &&
            frame.lighting.contactShadowsEnabled == (method == ShadowMethod::Contact || method == ShadowMethod::SunAndContact),
            "shadow methods select the correct independent render passes");
        expect(frame.directionalShadows.resolution == 512 && frame.directionalShadows.distance == 45 &&
            frame.directionalShadows.depthBias == .001F,
            "resolution changes retain the authored projection and bias");
        expect(!frame.worldMeshFrustumCulling && !frame.worldBoxFrustumCulling && !frame.worldMeshRangeCulling &&
            !frame.skyEnvironmentReflectionsEnabled && frame.bloomStrength == 0,
            "optimization and effect choices reach the real rendering controls");
#if defined(NOVACORE_RENDER_HAS_FXAA)
        expect(frame.antiAliasing == novacore::render::RenderAntiAliasing::Fxaa, "FXAA selects the real world pass");
#endif
#if defined(NOVACORE_RENDER_HAS_LOCAL_LIGHTS)
        expect(frame.lighting.heightFog.density == 0, "local sessions respect the training fog toggle");
#endif
#if defined(NOVACORE_RENDER_HAS_SOLAR_SKY)
        expect(frame.sky.solarAtmosphere && frame.sky.cloudSeconds == 0, "training weather can pause authored cloud motion");
#endif
#if defined(NOVACORE_RENDER_HAS_ATMOSPHERIC_EFFECTS)
        expect(frame.atmosphericEffects.empty(), "training weather can suppress the optional effects pass");
#endif
    }
    auto online = authored;
    nemisis::render::applyVideoSettings(online, video, true, false);
#if defined(NOVACORE_RENDER_HAS_LOCAL_LIGHTS)
    expect(online.lighting.heightFog.density == .01F, "match visibility keeps the authored height fog");
#endif
#if defined(NOVACORE_RENDER_HAS_ATMOSPHERIC_EFFECTS)
    expect(online.atmosphericEffects.size() == 1, "matches retain the map's atmospheric effects");
#endif
    novacore::render::RenderFrameInfo menu;
    nemisis::render::applyVideoSettings(menu, video, false, false);
    expect(!menu.directionalShadows.enabled, "the graphics menu does not start a world shadow pass");
    for (const auto quality : nemisis::settings::kWorldQualityLevels) {
        auto profile = video;
        profile.worldQuality = quality;
        profile.skyReflectionsEnabled = true;
        profile.frustumCullingEnabled = true;
        novacore::render::RendererCreateInfo info;
        nemisis::render::applyVideoStartupSettings(info, profile);
        const bool hdr = quality != nemisis::settings::WorldQuality::Standard;
        expect(info.linearHdr == hdr && info.materialBlockCompression == hdr &&
            info.materialStreamImagesPerFrame == (hdr ? 12U : 0U), "bounded material uploads follow the world profile");
        expect(info.linearHdrScale == (quality == nemisis::settings::WorldQuality::Balanced ? 0.8F : 1.0F),
            "only balanced mode scales the world target");
        auto world = authored;
        world.worldMeshFrustumCulling = true;
        nemisis::render::applyVideoSettings(world, profile, true, true, info.linearHdr);
        expect(world.temporalResolve == hdr && world.gpuDrivenWorldBoxes == hdr && world.gpuDrivenMeshes == hdr &&
            world.gpuMeshMultiDraw == hdr && world.gpuMeshCompaction == hdr &&
            world.gpuMeshHiZ == hdr &&
            (world.indirectLightingStrength > 0) == hdr && (world.screenReflectionStrength > 0) == hdr,
            "both enhanced modes enable the opaque HDR effects");
        profile.worldQuality = hdr ? nemisis::settings::WorldQuality::Standard : nemisis::settings::WorldQuality::Quality;
        profile.frustumCullingEnabled = false;
        nemisis::render::applyVideoSettings(world, profile, true, true, info.linearHdr);
        expect(world.temporalResolve == hdr && world.gpuDrivenWorldBoxes == hdr && world.gpuDrivenMeshes == hdr &&
            world.gpuMeshMultiDraw == hdr && world.gpuMeshCompaction == hdr && !world.gpuMeshHiZ &&
            (world.indirectLightingStrength > 0) == hdr && (world.screenReflectionStrength > 0) == hdr,
            "pending profile edits do not change the running renderer");
        profile.skyReflectionsEnabled = false;
        nemisis::render::applyVideoSettings(world, profile, true, true, info.linearHdr);
        expect(world.screenReflectionStrength == 0, "reflection toggle also disables local reflections");
        profile.skyReflectionsEnabled = true;
        profile.gtaoEnabled = profile.temporalEnabled = profile.ssrEnabled = profile.indirectLightEnabled = false;
        world.gtaoStrength = 1.0F;
        world.lighting.contactShadowsEnabled = true;
        nemisis::render::applyVideoSettings(world, profile, true, true, info.linearHdr);
        expect(!world.temporalResolve && world.screenReflectionStrength == 0 &&
            world.indirectLightingStrength == 0 && world.gtaoStrength == 0 &&
            world.gpuDrivenMeshes == hdr && world.lighting.contactShadowsEnabled,
            "per-effect overrides leave mesh submission and contact shadows intact");
    }
#if defined(NOVACORE_RENDER_HAS_MATERIAL_IMAGE_BUDGET)
    novacore::render::RendererCreateInfo startup;
    nemisis::render::applyVideoStartupSettings(startup, video);
    expect(startup.materialImageBudgetBytes == 1536ULL * 1024 * 1024, "material image budget is supplied in bytes at startup");
#endif
#if defined(NOVACORE_RENDER_HAS_MATERIAL_ANISOTROPY)
    for (const auto tier : {1U, 4U, 8U, 16U}) {
        novacore::render::RendererCreateInfo info;
        info.materialAnisotropy = 0;
        video.materialAnisotropy = tier;
        nemisis::render::applyVideoStartupSettings(info, video);
        expect(info.materialAnisotropy == tier, "renderer startup receives the saved anisotropy cap");
    }
#endif
}

#if defined(NOVACORE_RENDER_HAS_LOCAL_LIGHTS)
void testAtmosphereBounds() {
    novacore::core::ConfigDocument document;
    document.set("facility.height_fog.density_per_m", "-1");
    document.set("facility.height_fog.radiance.x", "8");
    document.set("facility.height_fog.radiance.y", "-1");
    document.set("facility.height_fog.start_distance_m", "-2");
    document.set("facility.height_fog.height_falloff_per_m", "10");
    document.set("facility.height_fog.anisotropy", "4");
    document.set("lighting.height_fog.density_per_m", "0.025");
    const auto tuning = nemisis::render::devRenderTuningFromConfig(document);
    const auto& facility = tuning.facilityHeightFog;
    expect(facility.density == 0.0F && facility.radiance.x == 4.0F && facility.radiance.y == 0.0F &&
        facility.startDistance == 0.0F && facility.heightFalloff == 1.0F && facility.anisotropy == 0.8F,
        "Facility height fog config remains inside finite load and scattering bounds");
    expect(tuning.lighting.heightFog.density == 0.025F, "general scene fog can be authored independently");
}
#endif

} // namespace

int main() {
#if defined(NOVACORE_RENDER_HAS_SURFACE_PROFILE)
    using Profile = novacore::render::RenderSurfaceProfile;
    using nemisis::render::authoredSurfaceProfile;
    expect(authoredSurfaceProfile("env_aur_myrtle", {}) == Profile::ThinFoliage &&
           authoredSurfaceProfile("env_aur_erba_4m", {}) == Profile::ThinFoliage &&
           authoredSurfaceProfile("env_botany_meadow_mat_1m_far", {}) == Profile::ThinFoliage,
           "Aurelia shrub leaves and grass LODs transmit sunlight");
    expect(authoredSurfaceProfile("world-surface:0::...", "tex_thd_meadow_grass_basecolor") == Profile::Terrain &&
           authoredSurfaceProfile("env_aur_selva_forrest_ground_01", {}) == Profile::Terrain &&
           authoredSurfaceProfile("world-surface:0::...", "tex_acg_dark_gravel_basecolor") == Profile::Terrain,
           "imported soil and textured park ground use world-space detail");
    expect(authoredSurfaceProfile("env_aur_myrtle", "tex_acg_black_brick_basecolor") == Profile::Standard &&
           authoredSurfaceProfile("env_aur_cypress", {}) == Profile::Standard &&
           authoredSurfaceProfile("env_aur_passeggio_edera", {}) == Profile::Standard &&
           authoredSurfaceProfile("unlisted", {}) == Profile::Standard,
           "overrides, mixed atlases and unlisted materials retain the ordinary response");
#endif
    {
        novacore::core::ConfigDocument post;
        post.set("post.bloom_strength", "2");
        post.set("post.bloom_threshold", "-1");
        const auto tuning = nemisis::render::devRenderTuningFromConfig(post);
        expect(tuning.bloomStrength == 1.0F && tuning.bloomThreshold == 0.0F,
               "post-process controls stay within their shader domain");
        expect(nemisis::render::DevRenderTuning{}.bloomStrength == 0.0F, "default profile avoids the bloom pass");
    }
    testNysaWalkthrough();
    testAureliaAfternoon();
    testShowcaseAtmosphere();
    testDirectionalShadowQualityBounds();
    testVideoSettingsUseRenderedFrameContracts();
#if defined(NOVACORE_RENDER_HAS_LOCAL_LIGHTS)
    testAtmosphereBounds();
#endif
    testSurfaceWeather();
    testWeatherControls();
    testWeatherCadence();
    testRenderTuningLoadsLightingAndCamera();
    testRenderTuningClampsUnsafeValues();
    testRenderTuningPreservesFallbacksWhenMissing();
    testDevRangeProfileSunIsVisibleAtLevelPitch();

    if (failures > 0) {
        std::cerr << failures << " render tuning test(s) failed\n";
        return EXIT_FAILURE;
    }

    std::cout << "Nemisis render tuning tests passed\n";
    return EXIT_SUCCESS;
}
