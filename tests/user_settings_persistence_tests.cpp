#include "nemisis/settings/UserSettingsPersistence.hpp"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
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
    snapshot.settings.video.shadowResolution = 2048;
    snapshot.settings.video.fxaaEnabled = true;
    snapshot.settings.video.materialImageBudgetMiB = 1536;
    snapshot.settings.video.materialAnisotropy = 16;
    snapshot.settings.video.worldQuality = nemisis::settings::WorldQuality::Balanced;
    snapshot.settings.video.frustumCullingEnabled = false;
    snapshot.settings.video.meshRangeCullingEnabled = false;
    snapshot.settings.video.skyReflectionsEnabled = false;
    snapshot.settings.video.trainingFogEnabled = false;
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
    expect(nemisis::weapons::selectedAttachmentId(loaded.snapshot.loadout, nemisis::weapons::AttachmentSlot::Magazine) == "mag_ext_45_01", "loaded magazine attachment survives round trip");

    auto edited = snapshot;
    edited.settings.video.materialAnisotropy = 1;
    edited.settings.controller.aimAssistEnabled = true;
    edited.settings.gameplay.showHitMarkers = true;
    expect(nemisis::settings::saveUserSettingsSnapshot(path, edited).saved, "editing replaces the existing profile");
    const auto reload = nemisis::settings::loadUserSettingsSnapshot(path, snapshot, attachments);
    expect(reload.snapshot.settings.controller.aimAssistEnabled, "profile retains an enabled aim-assist preference");
    expect(reload.loaded && reload.snapshot.settings == edited.settings, "reopening sees the complete edited settings");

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

} // namespace

int main() {
    testSerializeSaveAndLoadUserSettings();
    testMissingAndInvalidFilesUseFallback();

    if (failures > 0) {
        std::cerr << failures << " user settings persistence test(s) failed\n";
        return EXIT_FAILURE;
    }

    std::cout << "Nemisis user settings persistence tests passed\n";
    return EXIT_SUCCESS;
}
