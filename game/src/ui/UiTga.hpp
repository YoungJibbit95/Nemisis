#pragma once
#include "novacore/render/UiDrawData.hpp"
#include <filesystem>
#include <memory>

namespace nemisis::ui {
std::shared_ptr<const novacore::render::UiTexture> loadUiTga(const std::filesystem::path& path);
// RmlUi supplies the asset path after resolving it relative to the document.
std::shared_ptr<const novacore::render::UiTexture> loadDocumentTga(
    const std::filesystem::path& root, const std::filesystem::path& path);
}
