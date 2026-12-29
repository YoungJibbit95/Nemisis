#include "nemisis/settings/ConfigHotReload.hpp"
#include "nemisis/settings/UserSettingsPersistence.hpp"

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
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

nemisis::settings::UserSettingsSnapshot makeSnapshot() {
    nemisis::settings::UserSettingsSnapshot snapshot{};
    snapshot.settings.mouse.sensitivityX = 1.75F;
    snapshot.settings.mouse.sensitivityY = 1.25F;
    snapshot.settings.mouse.adsMultiplier = 0.72F;
    snapshot.settings.controller.lookSensitivityX = 2.0F;
    snapshot.settings.controller.aimAssistEnabled = false;
    snapshot.settings.gameplay.showDamageNumbers = false;
    snapshot.settings.gameplay.showHitMarkers = false;
    snapshot.settings.gameplay.screenShakeScale = 0.25F;
    snapshot.settings.video.hudScale = 1.15F;
    snapshot.settings.video.menuSafeArea = .84F;
    snapshot.settings.video.bloomEnabled = false;
    snapshot.settings.video.shadowMethod = nemisis::settings::ShadowMethod::Sun;
    snapshot.settings.video.hdrScalePercent = 70;
    snapshot.settings.video.shadowDistanceMeters = 40;
    snapshot.settings.video.shadowResolution = 2048;
    snapshot.settings.video.localIrradianceEnabled = true;
    snapshot.settings.video.shadowCascades = 2;
    snapshot.settings.video.sunContactQuality = 2;
    snapshot.settings.video.rayContactMode = 1;
    snapshot.settings.video.detailPercent = 80;
    snapshot.settings.video.fxaaEnabled = true;
    snapshot.settings.video.gtaoEnabled = false;
    snapshot.settings.video.temporalEnabled = false;
    snapshot.settings.video.ssrEnabled = false;
    snapshot.settings.video.indirectLightEnabled = false;
    snapshot.settings.video.reducedMotion = true;
    snapshot.settings.video.materialImageBudgetMiB = 1536;
    snapshot.settings.video.materialAnisotropy = 16;
    snapshot.settings.video.pipelinedMaterialUploads = true;
    snapshot.settings.video.worldQuality = nemisis::settings::WorldQuality::Balanced;
    snapshot.settings.video.frustumCullingEnabled = false;
    snapshot.settings.video.meshRangeCullingEnabled = false;
    snapshot.settings.video.skyReflectionsEnabled = false;
    snapshot.settings.video.trainingFogEnabled = false;
    snapshot.settings.video.localMistEnabled = true;
    snapshot.settings.video.atmosphericEffectsEnabled = false;
    snapshot.loadout = nemisis::weapons::defaultPrototypeLoadout("smg_01");
    nemisis::weapons::setAttachment(snapshot.loadout, nemisis::weapons::AttachmentSlot::Magazine, "mag_ext_45_01");
    return snapshot;
}

void testSerializeSaveAndLoadUserSettings() {
    nemisis::weapons::AttachmentRegistry attachments;
    attachments.registerPrototypeAttachments();
    const auto path = std::filesystem::temp_directory_path() / "nemisis_user_settings_test" / "profile.json";
    std::filesystem::remove_all(path.parent_path());

    const auto snapshot = makeSnapshot();
    const auto text = nemisis::settings::serializeUserSettingsSnapshot(snapshot);
    expect(text.find("\"weapon_id\": \"smg_01\"") != std::string::npos, "serialized user settings include weapon id");
    expect(text.find("\"magazine\": \"mag_ext_45_01\"") != std::string::npos, "serialized user settings include attachment id");

    const auto save = nemisis::settings::saveUserSettingsSnapshot(path, snapshot);
    expect(save.ok() && save.saved, "user settings save succeeds");
    expect(std::filesystem::exists(path), "user settings file exists after save");

    const auto loaded = nemisis::settings::loadUserSettingsSnapshot(path, {}, attachments);
    expect(loaded.snapshot.settings.video == snapshot.settings.video,
        "all video preferences survive the profile save and load");
    expect(loaded.ok() && loaded.loaded, "user settings load succeeds");
    expect(loaded.snapshot.settings.mouse.sensitivityX > 1.74F, "loaded mouse sensitivity survives round trip");
    expect(!loaded.snapshot.settings.controller.aimAssistEnabled, "loaded aim assist toggle survives round trip");
    expect(!loaded.snapshot.settings.gameplay.showDamageNumbers, "loaded damage numbers toggle survives round trip");
    expect(!loaded.snapshot.settings.gameplay.showHitMarkers &&
        loaded.snapshot.settings.gameplay.screenShakeScale == snapshot.settings.gameplay.screenShakeScale &&
        loaded.snapshot.settings.video.hudScale == snapshot.settings.video.hudScale && !loaded.snapshot.settings.video.bloomEnabled,
        "hit markers, camera motion and HUD scale survive reopening the profile");
    expect(loaded.snapshot.loadout.weaponId == "smg_01", "loaded weapon id survives round trip");
    expect(loaded.snapshot.settings.video.rayContactMode == 1, "ray contact choice survives reopening the profile");
    expect(nemisis::weapons::selectedAttachmentId(loaded.snapshot.loadout, nemisis::weapons::AttachmentSlot::Magazine) == "mag_ext_45_01", "loaded magazine attachment survives round trip");

    auto edited = snapshot;
    edited.settings.video.materialAnisotropy = 1;
    edited.settings.video.pipelinedMaterialUploads = false;
    edited.settings.video.localMistEnabled = false;
    edited.settings.controller.aimAssistEnabled = true;
    edited.settings.gameplay.showHitMarkers = true;
    expect(nemisis::settings::saveUserSettingsSnapshot(path, edited).saved, "editing replaces the existing profile");
    const auto reload = nemisis::settings::loadUserSettingsSnapshot(path, snapshot, attachments);
    expect(reload.snapshot.settings.controller.aimAssistEnabled, "profile retains an enabled aim-assist preference");
    expect(reload.loaded && reload.snapshot.settings == edited.settings, "reopening sees the complete edited settings");

    for (auto budget : nemisis::settings::kMaterialImageBudgetsMiB) {
        auto candidate = snapshot;
        candidate.settings.video.materialImageBudgetMiB = budget;
        for (auto preset : nemisis::settings::kGraphicsPresets) {
            nemisis::settings::applyGraphicsPreset(candidate.settings.video, preset);
            expect(nemisis::settings::saveUserSettingsSnapshot(path, candidate).saved, "save profile and budget");
            auto other = snapshot;
            other.settings.video.materialImageBudgetMiB = budget ? 0U : 256U;
            const auto reopened = nemisis::settings::loadUserSettingsSnapshot(path, other, attachments);
            expect(reopened.loaded && reopened.snapshot.settings == candidate.settings &&
                   reopened.snapshot.settings.video.materialImageBudgetMiB == budget &&
                   nemisis::settings::graphicsPreset(reopened.snapshot.settings.video) == preset,
                   "every profile and budget survives a file round trip");
        }
    }
    {
        std::ofstream legacy(path);
        legacy << R"({"video":{"material_image_budget_mib":2048}})";
    }
    const auto legacy = nemisis::settings::loadUserSettingsSnapshot(path, snapshot, attachments);
    auto expected = snapshot.settings;
    expected.video.materialImageBudgetMiB = 2048;
    expect(legacy.loaded && legacy.snapshot.settings == expected, "load existing files without new fields");

    const auto directoryTarget = path.parent_path() / "directory";
    std::filesystem::create_directory(directoryTarget);
    const auto rejected = nemisis::settings::saveUserSettingsSnapshot(directoryTarget, edited);
    expect(!rejected.ok() && !rejected.saved && std::filesystem::is_directory(directoryTarget),
        "a failed replacement leaves the destination intact");
    for (const auto& entry : std::filesystem::directory_iterator(path.parent_path())) {
        expect(entry.path() == path || entry.path() == directoryTarget,
            "successful and failed replacements clean up their temporary files");
    }
    std::filesystem::remove_all(path.parent_path());
}

void testMissingAndInvalidFilesUseFallback() {
    nemisis::weapons::AttachmentRegistry attachments;
    attachments.registerPrototypeAttachments();
    const auto missingPath = std::filesystem::temp_directory_path() / "nemisis_user_settings_missing" / "profile.json";
    std::filesystem::remove_all(missingPath.parent_path());

    const auto fallback = makeSnapshot();
    const auto missing = nemisis::settings::loadUserSettingsSnapshot(missingPath, fallback, attachments);
    expect(missing.ok() && !missing.loaded, "missing user settings is not an error");
    expect(missing.snapshot.loadout.weaponId == fallback.loadout.weaponId, "missing user settings returns fallback loadout");

    std::filesystem::create_directories(missingPath.parent_path());
    {
        std::ofstream file(missingPath);
        file << "{ not json";
    }
    const auto invalid = nemisis::settings::loadUserSettingsSnapshot(missingPath, fallback, attachments);
    expect(!invalid.ok(), "invalid user settings reports parse errors");

    std::filesystem::remove_all(missingPath.parent_path());
}

void testConfigHotReload() {
    using namespace std::chrono_literals;
    using Watch = nemisis::settings::ConfigHotReload;
    const auto now = Watch::Clock::now();
    const auto dir = std::filesystem::temp_directory_path() /
        ("nemisis_config_reload_" + std::to_string(now.time_since_epoch().count()));
    if (!std::filesystem::create_directory(dir)) {
        expect(false, "create private reload fixture");
        return;
    }
    const auto input = dir / "input.json";
    const auto render = dir / "render.json";
    const auto exercise = [&] {
        Watch watch;
        std::ofstream(input) << R"({"value":1})";
        std::ofstream(render) << R"({"value":2})";
        expect(watch.watchJson("input", input).loaded && watch.watchJson("render", render).loaded,
               "initial config load is synchronous");
        expect(!watch.requestIfDue(now), "disabled watcher never schedules work");
        watch.start();
        // Different lengths also exercise filesystems with coarse timestamps.
        std::ofstream(input) << R"({"value":123})";
        std::ofstream(render) << "{ invalid";
        expect(watch.requestIfDue(now), "first eligible frame schedules a poll");
        expect(!watch.requestIfDue(now + 1s), "an outstanding batch cannot be overwritten");
        const auto collect = [&watch] {
            const auto deadline = Watch::Clock::now() + 5s;
            do {
                auto events = watch.takeCompleted();
                if (!events.empty()) return events;
                std::this_thread::sleep_for(1ms);
            } while (Watch::Clock::now() < deadline);
            return Watch::Events{};
        };
        const auto batch = collect();
        if (batch.empty()) {
            expect(false, "timeout waiting for batch config events");
            return;
        }
        bool inputLoaded = false;
        bool renderFailed = false;
        for (const auto& event : batch) {
            inputLoaded |= event.name == "input" && event.loaded;
            renderFailed |= event.name == "render" && !event.loaded && !event.errors.empty();
        }
        expect(batch.size() == 2 && inputLoaded && renderFailed, "deliver valid and malformed edits together");
        expect(watch.takeCompleted().empty(), "deliver each batch once");
        const auto* doc = watch.find("input");
        expect(doc && doc->intOr("value", 0) == 123 && !watch.find("render"),
               "owner sees updated documents after collecting the batch");
        std::ofstream(render) << R"({"value":4567})";
        expect(!watch.requestIfDue(now + 249ms) && watch.requestIfDue(now + 250ms),
               "only request another scan once its interval expires");
        const auto repaired = collect();
        if (repaired.empty()) {
            expect(false, "timeout waiting for repaired config events");
            return;
        }
        const auto* fixed = watch.find("render");
        expect(repaired.size() == 1 && repaired.front().name == "render" && repaired.front().loaded &&
               fixed && fixed->intOr("value", 0) == 4567, "a repaired file reloads without replaying old events");
        expect(watch.requestIfDue(now + 500ms), "schedule a final scan before shutdown");
        watch.stop();
        expect(!watch.requestIfDue(now + 1s), "normal shutdown joins the watcher");
    };
    exercise();
    std::filesystem::remove(input);
    std::filesystem::remove(render);
    std::filesystem::remove(dir);
}

} // namespace

int main() {
    testConfigHotReload();
    testSerializeSaveAndLoadUserSettings();
    testMissingAndInvalidFilesUseFallback();

    if (failures > 0) {
        std::cerr << failures << " user settings persistence test(s) failed\n";
        return EXIT_FAILURE;
    }

    std::cout << "Nemisis user settings persistence tests passed\n";
    return EXIT_SUCCESS;
}
