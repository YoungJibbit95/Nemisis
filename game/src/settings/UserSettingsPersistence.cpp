#include "nemisis/settings/UserSettingsPersistence.hpp"

#include "novacore/core/ConfigDocument.hpp"
#include "novacore/io/FileSystem.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <locale>
#include <sstream>
#include <string>
#include <string_view>

#ifdef _WIN32
#include <process.h>
#else
#include <unistd.h>
#endif

namespace nemisis::settings {

namespace {

constexpr std::array<weapons::AttachmentSlot, weapons::kAttachmentSlotCount> kSlots{
    weapons::AttachmentSlot::Optic,
    weapons::AttachmentSlot::Barrel,
    weapons::AttachmentSlot::Muzzle,
    weapons::AttachmentSlot::Underbarrel,
    weapons::AttachmentSlot::Magazine,
    weapons::AttachmentSlot::Stock,
};

[[nodiscard]] std::string boolText(bool value) {
    return value ? "true" : "false";
}

[[nodiscard]] std::string quoted(std::string_view value) {
    std::string result;
    result.reserve(value.size() + 2U);
    result.push_back('"');
    for (const char character : value) {
        switch (character) {
        case '\\':
            result += "\\\\";
            break;
        case '"':
            result += "\\\"";
            break;
        case '\n':
            result += "\\n";
            break;
        case '\r':
            result += "\\r";
            break;
        case '\t':
            result += "\\t";
            break;
        default:
            result.push_back(character);
            break;
        }
    }
    result.push_back('"');
    return result;
}

[[nodiscard]] std::string slotKey(weapons::AttachmentSlot slot) {
    switch (slot) {
    case weapons::AttachmentSlot::Optic:
        return "optic";
    case weapons::AttachmentSlot::Barrel:
        return "barrel";
    case weapons::AttachmentSlot::Muzzle:
        return "muzzle";
    case weapons::AttachmentSlot::Underbarrel:
        return "underbarrel";
    case weapons::AttachmentSlot::Magazine:
        return "magazine";
    case weapons::AttachmentSlot::Stock:
        return "stock";
    case weapons::AttachmentSlot::Count:
        break;
    }
    return "unknown";
}

[[nodiscard]] weapons::WeaponLoadout loadoutFromConfig(
    const novacore::core::ConfigDocument& document,
    weapons::WeaponLoadout fallback,
    const weapons::AttachmentRegistry& attachments) {
    fallback.weaponId = document.stringOr("loadout.weapon_id", fallback.weaponId);

    for (const auto slot : kSlots) {
        const auto key = "loadout.attachments." + slotKey(slot);
        const auto id = document.stringValue(key);
        if (!id.has_value()) {
            continue;
        }
        if (id->empty() || attachments.find(*id) != nullptr) {
            weapons::setAttachment(fallback, slot, *id);
        }
    }

    return fallback;
}

} // namespace

std::filesystem::path defaultUserSettingsPath() {
    return std::filesystem::path("configs") / "user" / "nemisis_user.json";
}

std::string serializeUserSettingsSnapshot(const UserSettingsSnapshot& snapshot) {
    std::ostringstream stream;
    // JSON has no thousands separators, including for the unsigned Maximum value.
    stream.imbue(std::locale::classic());
    stream << std::fixed << std::setprecision(3);
    stream << "{\n";
    stream << "  \"mouse\": {\n";
    stream << "    \"sensitivity_x\": " << snapshot.settings.mouse.sensitivityX << ",\n";
    stream << "    \"sensitivity_y\": " << snapshot.settings.mouse.sensitivityY << ",\n";
    stream << "    \"ads_multiplier\": " << snapshot.settings.mouse.adsMultiplier << ",\n";
    stream << "    \"invert_y\": " << boolText(snapshot.settings.mouse.invertY) << "\n";
    stream << "  },\n";
    stream << "  \"controller\": {\n";
    stream << "    \"look_sensitivity_x\": " << snapshot.settings.controller.lookSensitivityX << ",\n";
    stream << "    \"look_sensitivity_y\": " << snapshot.settings.controller.lookSensitivityY << ",\n";
    stream << "    \"left_stick_deadzone\": " << snapshot.settings.controller.leftStickDeadzone << ",\n";
    stream << "    \"right_stick_deadzone\": " << snapshot.settings.controller.rightStickDeadzone << ",\n";
    stream << "    \"response_curve\": " << quoted(snapshot.settings.controller.responseCurve) << ",\n";
    stream << "    \"aim_assist\": {\n";
    stream << "      \"enabled\": " << boolText(snapshot.settings.controller.aimAssistEnabled) << ",\n";
    stream << "      \"slowdown_strength\": " << snapshot.settings.controller.aimAssistSlowdown << ",\n";
    stream << "      \"rotation_strength\": " << snapshot.settings.controller.aimAssistRotation << "\n";
    stream << "    }\n";
    stream << "  },\n";
    stream << "  \"gameplay\": {\n";
    stream << "    \"hold_to_sprint\": " << boolText(snapshot.settings.gameplay.holdToSprint) << ",\n";
    stream << "    \"toggle_ads\": " << boolText(snapshot.settings.gameplay.toggleAds) << ",\n";
    stream << "    \"show_hit_markers\": " << boolText(snapshot.settings.gameplay.showHitMarkers) << ",\n";
    stream << "    \"show_damage_numbers\": " << boolText(snapshot.settings.gameplay.showDamageNumbers) << ",\n";
    stream << "    \"screen_shake_scale\": " << snapshot.settings.gameplay.screenShakeScale << "\n";
    stream << "  },\n";
    stream << "  \"video\": {\n";
    stream << "    \"hud_scale\": " << snapshot.settings.video.hudScale << ",\n";
    stream << "    \"menu_safe_area\": " << snapshot.settings.video.menuSafeArea << ",\n";
    stream << "    \"bloom_enabled\": " << boolText(snapshot.settings.video.bloomEnabled) << ",\n";
    stream << "    \"shadow_method\": " << quoted(shadowMethodId(snapshot.settings.video.shadowMethod)) << ",\n";
    stream << "    \"hdr_scale_percent\": " << snapshot.settings.video.hdrScalePercent << ",\n";
    stream << "    \"shadow_distance_m\": " << snapshot.settings.video.shadowDistanceMeters << ",\n";
    stream << "    \"shadow_resolution\": " << snapshot.settings.video.shadowResolution << ",\n";
    stream << "    \"fxaa_enabled\": " << boolText(snapshot.settings.video.fxaaEnabled) << ",\n";
    stream << "    \"gtao_enabled\": " << boolText(snapshot.settings.video.gtaoEnabled) << ",\n";
    stream << "    \"local_irradiance\": " << boolText(snapshot.settings.video.localIrradianceEnabled) << ",\n";
    stream << "    \"shadow_cascades\": " << snapshot.settings.video.shadowCascades << ",\n";
    stream << "    \"sun_contact_quality\": " << snapshot.settings.video.sunContactQuality << ",\n";
    stream << "    \"ray_contact_mode\": " << snapshot.settings.video.rayContactMode << ",\n";
    stream << "    \"detail_percent\": " << snapshot.settings.video.detailPercent << ",\n";
    stream << "    \"temporal_enabled\": " << boolText(snapshot.settings.video.temporalEnabled) << ",\n";
    stream << "    \"ssr_enabled\": " << boolText(snapshot.settings.video.ssrEnabled) << ",\n";
    stream << "    \"indirect_light_enabled\": " << boolText(snapshot.settings.video.indirectLightEnabled) << ",\n";
    stream << "    \"reduced_motion\": " << boolText(snapshot.settings.video.reducedMotion) << ",\n";
    stream << "    \"material_image_budget_mib\": " << snapshot.settings.video.materialImageBudgetMiB << ",\n";
    stream << "    \"material_anisotropy\": " << snapshot.settings.video.materialAnisotropy << ",\n";
    stream << "    \"pipelined_material_uploads\": " << boolText(snapshot.settings.video.pipelinedMaterialUploads) << ",\n";
    stream << "    \"world_quality\": " << quoted(worldQualityId(snapshot.settings.video.worldQuality)) << ",\n";
    stream << "    \"frustum_culling_enabled\": " << boolText(snapshot.settings.video.frustumCullingEnabled) << ",\n";
    stream << "    \"mesh_range_culling_enabled\": " << boolText(snapshot.settings.video.meshRangeCullingEnabled) << ",\n";
    stream << "    \"sky_reflections_enabled\": " << boolText(snapshot.settings.video.skyReflectionsEnabled) << ",\n";
    stream << "    \"training_fog_enabled\": " << boolText(snapshot.settings.video.trainingFogEnabled) << ",\n";
    stream << "    \"local_mist_enabled\": " << boolText(snapshot.settings.video.localMistEnabled) << ",\n";
    stream << "    \"atmospheric_effects_enabled\": " << boolText(snapshot.settings.video.atmosphericEffectsEnabled) << ",\n";
    stream << "    \"show_debug_world_lines\": " << boolText(snapshot.settings.video.showDebugWorldLines) << "\n";
    stream << "  },\n";
    stream << "  \"loadout\": {\n";
    stream << "    \"weapon_id\": " << quoted(snapshot.loadout.weaponId) << ",\n";
    stream << "    \"attachments\": {\n";
    for (std::size_t index = 0; index < kSlots.size(); ++index) {
        const auto slot = kSlots[index];
        stream << "      \"" << slotKey(slot) << "\": "
               << quoted(weapons::selectedAttachmentId(snapshot.loadout, slot));
        if (index + 1U < kSlots.size()) {
            stream << ',';
        }
        stream << '\n';
    }
    stream << "    }\n";
    stream << "  }\n";
    stream << "}\n";
    return stream.str();
}

UserSettingsLoadResult loadUserSettingsSnapshot(
    const std::filesystem::path& path,
    const UserSettingsSnapshot& fallback,
    const weapons::AttachmentRegistry& attachments) {
    UserSettingsLoadResult result{};
    result.snapshot = fallback;

    if (!std::filesystem::exists(path)) {
        return result;
    }

    const auto file = novacore::io::readTextFile(path);
    if (!file.has_value()) {
        result.errors.push_back("Could not read user settings: " + path.string());
        return result;
    }

    novacore::core::ConfigDocument document;
    const auto parseResult = novacore::core::parseJsonConfig(file->text, document);
    if (!parseResult.ok()) {
        for (const auto& error : parseResult.errors) {
            result.errors.push_back("User settings parse error at " + std::to_string(error.offset) + ": " + error.message);
        }
        return result;
    }

    result.snapshot.settings = gameSettingsFromConfig(document, fallback.settings);
    result.snapshot.loadout = loadoutFromConfig(document, fallback.loadout, attachments);
    result.loaded = true;
    return result;
}

UserSettingsSaveResult saveUserSettingsSnapshot(
    const std::filesystem::path& path,
    const UserSettingsSnapshot& snapshot) {
    UserSettingsSaveResult result{};
    std::error_code error;
    const auto parent = path.parent_path();
    if (!parent.empty()) {
        std::filesystem::create_directories(parent, error);
        if (error) {
            result.errors.push_back("Could not create user settings directory: " + parent.string());
            return result;
        }
    }

    // Concurrent game instances can share a profile. Each publishes one complete snapshot.
    static std::atomic<unsigned long long> sequence{0};
#ifdef _WIN32
    const auto processId = _getpid();
#else
    const auto processId = getpid();
#endif
    auto pending = path;
    pending += ".tmp." + std::to_string(processId) + "." +
        std::to_string(sequence.fetch_add(1, std::memory_order_relaxed));
    const auto text = serializeUserSettingsSnapshot(snapshot);
    std::ofstream file(pending, std::ios::binary);
    if (!file) {
        result.errors.push_back("Could not open user settings for write: " + path.string());
        return result;
    }

    file.write(text.data(), static_cast<std::streamsize>(text.size()));
    file.close();
    if (!file) {
        result.errors.push_back("Could not write user settings: " + path.string());
    } else {
        std::filesystem::rename(pending, path, error);
        if (!error) {
            result.saved = true;
            return result;
        }
        result.errors.push_back("Could not replace user settings: " + path.string() + ": " + error.message());
    }

    std::filesystem::remove(pending, error);
    return result;
}

} // namespace nemisis::settings
