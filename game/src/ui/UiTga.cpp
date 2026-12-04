#include "UiTga.hpp"
#include <array>
#include <fstream>
#include <vector>

namespace nemisis::ui {
using novacore::render::UiTexture;

std::shared_ptr<const UiTexture> loadUiTga(const std::filesystem::path& path) {
    constexpr unsigned maxDimension = 4096;
    constexpr auto maxFileBytes = 4LL * maxDimension * maxDimension + 1024 * 1024;
    std::ifstream input(path, std::ios::binary | std::ios::ate);
    const auto length = input.tellg();
    std::array<unsigned char, 18> header{};
    if (length < static_cast<std::streamoff>(header.size()) || length > maxFileBytes) return {};
    input.seekg(0);
    if (!input.read(reinterpret_cast<char*>(header.data()), header.size())) return {};
    const unsigned width = header[12] | (header[13] << 8);
    const unsigned height = header[14] | (header[15] << 8);
    // Uncompressed true color, left-to-right scanlines, either vertical origin.
    if (header[1] || header[2] != 2 || !width || !height || width > maxDimension || height > maxDimension ||
        (header[16] != 24 && header[16] != 32) || (header[17] & 0xD0)) return {};
    const unsigned channels = header[16] / 8;
    const auto pixelsBegin = static_cast<std::streamoff>(header.size() + header[0]);
    if (pixelsBegin + static_cast<std::streamoff>(width) * height * channels > length) return {};
    input.seekg(pixelsBegin);

    auto image = std::make_shared<UiTexture>();
    image->width = width;
    image->height = height;
    image->rgba.resize(width * height * 4);
    std::vector<unsigned char> row(width * channels);
    for (unsigned y = 0; y < height; ++y) {
        if (!input.read(reinterpret_cast<char*>(row.data()), static_cast<std::streamsize>(row.size()))) return {};
        const unsigned outputY = (header[17] & 32) ? y : height - y - 1;
        for (unsigned x = 0; x < width; ++x) {
            const auto* pixel = row.data() + x * channels;
            auto* rgba = image->rgba.data() + 4 * (outputY * width + x);
            const unsigned alpha = channels == 4 ? pixel[3] : 255;
            for (unsigned c = 0; c < 3; ++c) rgba[c] = (pixel[2 - c] * alpha + 127) / 255;
            rgba[3] = static_cast<std::uint8_t>(alpha);
        }
    }
    return image;
}

std::shared_ptr<const UiTexture> loadDocumentTga(const std::filesystem::path& root,
                                                const std::filesystem::path& path) {
    namespace fs = std::filesystem;
    if (root.empty() || path.extension() != ".tga" || (path.has_root_name() && !path.has_root_directory()))
        return {};
    for (const auto& part : path.relative_path())
        if (part == ".." || part.native().find(':') != std::filesystem::path::string_type::npos) return {};

    std::error_code error;
    const auto absolute = fs::absolute(path, error).lexically_normal();
    if (error) return {};
    const auto within = [](const fs::path& child, const fs::path& parent) {
        const auto relative = child.lexically_relative(parent);
        return !relative.empty() && relative != "." && *relative.begin() != "..";
    };
    if (!within(absolute, root)) return {};
    const auto resolved = fs::canonical(absolute, error);
    if (error) return {};
    const auto resolvedRoot = fs::canonical(root, error);
    if (error || !within(resolved, resolvedRoot) || !fs::is_regular_file(resolved, error)) return {};
    return loadUiTga(resolved);
}
}
