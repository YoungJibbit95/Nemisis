#include "nemisis/dev/GreyboxWorld.hpp"
#include "nemisis/dev/LoreCameraSurvey.hpp"
#include "nemisis/dev/AureliaRoute.hpp"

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

void testDevRangeGreyboxComposition() {
    const auto world = nemisis::dev::createDevRangeGreyboxWorld();

    expect(world.id == "dev_range_greybox_01", "greybox id is stable");
    expect(world.primitives.size() >= 14, "dev range has enough primitives for a first blockout");
    expect(nemisis::dev::countPrimitivesByKind(world, nemisis::dev::GreyboxPrimitiveKind::Floor) == 1, "one floor");
    expect(nemisis::dev::countPrimitivesByKind(world, nemisis::dev::GreyboxPrimitiveKind::Wall) >= 4, "walls include asset-stage collision");
    expect(nemisis::dev::countPrimitivesByKind(world, nemisis::dev::GreyboxPrimitiveKind::Cover) >= 10, "cover primitives include asset-stage proxies");
    expect(nemisis::dev::countPrimitivesByKind(world, nemisis::dev::GreyboxPrimitiveKind::Ledge) == 1, "one mantle/ledge training primitive");
    expect(nemisis::dev::countPrimitivesByKind(world, nemisis::dev::GreyboxPrimitiveKind::Ramp) >= 3, "ramp primitives include asset slide proxy");
    expect(nemisis::dev::countPrimitivesByKind(world, nemisis::dev::GreyboxPrimitiveKind::WallRunPanel) >= 5, "wallrun panels include asset proxy");
    expect(nemisis::dev::countPrimitivesByKind(world, nemisis::dev::GreyboxPrimitiveKind::Spawn) == 2, "two spawn markers");
    expect(nemisis::dev::findPrimitive(world, "target_debug_dummy") != nullptr, "target proxy exists");
    expect(nemisis::dev::findPrimitive(world, "asset_a2_slide_ramp_collision") != nullptr, "A2 slide ramp collision proxy exists");
    expect(nemisis::dev::findPrimitive(world, "asset_a2_wallrun_panel_collision") != nullptr, "A2 wallrun panel collision proxy exists");
    expect(nemisis::dev::findPrimitive(world, "asset_a2_cover_crate_collision") != nullptr, "A2 cover crate collision proxy exists");
    expect(world.playerSpawn.z < 0.0F, "player spawn starts near shooting lane entrance");
}

void testAureliaRoute() {
    using namespace nemisis::dev;
    auto last = aureliaCamera(0);
    expect(last.station == "Mercato", "route opens in the market");
    for (const auto& key : kAureliaRoute) {
        const auto shot = aureliaCamera(key.frame);
        expect(shot.station == key.camera.station && (shot.eye - key.camera.eye).lengthSquared() < 1e-8F,
               "reference route hits the recorded poses");
    }
    for (unsigned frame = 1; frame < kAureliaRouteFrames; ++frame) {
        auto shot = aureliaCamera(frame);
        expect((shot.eye - last.eye).lengthSquared() < .0101F &&
               std::abs(shot.yawDegrees - last.yawDegrees) < 2.26F, "no position or azimuth cut on the walk");
        last = shot;
    }
    expect(last.station == "Lago", "route ends at the lake");
}

void testLoreCameraSurvey() {
    using namespace nemisis::dev;
    expect(!loreSurveyCamera("orison", 0) && !loreSurveyCamera("helion", kSurveyFrames),
        "only authored maps and in-range ticks produce a camera");
    expect(!loreSurveyCamera("helion", 0, true) && !loreSurveyCamera("nysa", kColonySurveyFrames, true),
        "the expanded colony survey accepts only Nysa and its authored frame range");
    for (const auto& map : kPrototypeMaps) {
        if (map.slug != "helion" && map.slug != "nysa") continue;
        const auto world = loadPrototypeWorld(map);
        const auto& shots = map.slug == "helion" ? kHelionSurvey : kNysaSurvey;
        const auto lodModel = std::find_if(world.models.begin(), world.models.end(), [&](const auto& model) {
            const auto delta = model.position - shots.back().interest;
            return std::abs(delta.x) < .1F && std::abs(delta.z) < .1F;
        });
        expect(lodModel != world.models.end(), "LOD subject is present at the surveyed authored placement");
        bool insideSolid = false;
        for (std::uint64_t tick = 0; tick < kSurveyFrames; ++tick) {
            const auto view = loreSurveyCamera(map.slug, tick).value();
            expect(view.station == shots[tick / kSurveyShotTicks].name &&
                std::isfinite(view.yawDegrees) && std::isfinite(view.pitchDegrees),
                "every survey tick produces the named finite camera pose");
            for (const auto& primitive : world.primitives) {
                const auto distance = view.eye - primitive.center;
                const auto& e = primitive.halfExtents;
                insideSolid |= primitive.blocksMovement && std::abs(distance.x) < e.x &&
                    std::abs(distance.y) < e.y && std::abs(distance.z) < e.z;
            }
        }
        expect(!insideSolid, "no authored camera position intersects solid map collision");
        if (map.slug == "nysa") {
            bool colonyInsideSolid = false;
            for (std::uint64_t tick = 0; tick < kColonySurveyFrames; ++tick) {
                const auto camera = loreSurveyCamera(map.slug, tick, true).value();
                expect(camera.station == kNysaColonySurvey[tick / kSurveyShotTicks].name &&
                    std::isfinite(camera.yawDegrees) && std::isfinite(camera.pitchDegrees),
                    "the opt-in colony survey emits finite poses at each named station");
                for (const auto& primitive : world.primitives) {
                    const auto delta = camera.eye - primitive.center;
                    const auto& e = primitive.halfExtents;
                    colonyInsideSolid |= primitive.blocksMovement && std::abs(delta.x) < e.x &&
                        std::abs(delta.y) < e.y && std::abs(delta.z) < e.z;
                }
            }
            expect(!colonyInsideSolid, "the opt-in colony survey keeps its camera outside collision");
        }
        if (lodModel != world.models.end()) {
            const auto start = loreSurveyCamera(map.slug, kSurveyFrames - kSurveyShotTicks)->eye;
            const auto end = loreSurveyCamera(map.slug, kSurveyFrames - 1)->eye;
            expect((start - lodModel->position).lengthSquared() > 22.F*22.F &&
                (end - lodModel->position).lengthSquared() < 22.F*22.F,
                "the final dolly crosses the authored model LOD boundary");
        }
    }
}
} // namespace

int main() {
    testDevRangeGreyboxComposition();
    testAureliaRoute();
    testLoreCameraSurvey();

    if (failures > 0) {
        std::cerr << failures << " greybox world test(s) failed\n";
        return EXIT_FAILURE;
    }

    std::cout << "Nemisis greybox world tests passed\n";
    return EXIT_SUCCESS;
}
