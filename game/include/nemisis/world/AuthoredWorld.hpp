#pragma once
#include "nemisis/assets/GameAssetCatalog.hpp"
#include "nemisis/dev/GreyboxWorld.hpp"
#include "novacore/world/WorldDocument.hpp"
#include <filesystem>
#include <optional>
#include <string>

namespace nemisis::world {
// Admission ceiling for a complete playtest, including markers. Never a reserve size.
inline constexpr std::size_t kAuthoredPlaytestObjectLimit = 8192;
static_assert(kAuthoredPlaytestObjectLimit <= novacore::world::kWorldObjectLimit);
// Transactional adapter. One grounded spawn, explicit box geometry.
// Schema 2 static meshes render without implicit collision. Unsupported assets
// and markers are errors, not silent omissions.
[[nodiscard]] std::optional<std::string> buildAuthoredWorld(
    const novacore::world::WorldDocument& document,
    const assets::GameAssetCatalog& catalog, dev::GreyboxWorld& out,
    const std::filesystem::path& projectRoot=".");
[[nodiscard]] std::optional<std::string> loadAuthoredWorld(
    const std::filesystem::path& path, const assets::GameAssetCatalog& catalog, dev::GreyboxWorld& out,
    const std::filesystem::path& projectRoot=".");
} // namespace nemisis::world
