#include "UiTga.hpp"
#include <array>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <vector>

void testUiTga() {
    namespace fs = std::filesystem;
    using nemisis::ui::loadDocumentTga;
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto root = fs::temp_directory_path() / ("nemisis-ui-image-" + std::to_string(stamp));
    if (!fs::create_directory(root)) throw std::runtime_error("could not create fixture directory");
    const auto imagePath = root / "probe.tga";
    struct Cleanup {
        fs::path file;
        ~Cleanup() {
            std::error_code ignored;
            fs::remove(file.parent_path() / "nested" / "link.tga", ignored);
            fs::remove(file.parent_path() / "nested", ignored);
            fs::remove(file, ignored);
            fs::remove(file.parent_path(), ignored);
        }
    } cleanup{imagePath};
    std::array<unsigned char, 18> header{};
    header[0] = 1; // One image ID byte precedes the pixels.
    header[2] = 2;
    header[12] = 1;
    header[14] = 2;
    auto write = [&](const std::vector<unsigned char>& pixels) {
        std::ofstream out(imagePath, std::ios::binary);
        out.write(reinterpret_cast<const char*>(header.data()), header.size());
        out.put('x');
        out.write(reinterpret_cast<const char*>(pixels.data()), static_cast<std::streamsize>(pixels.size()));
        if (!out) throw std::runtime_error("failed to write TGA fixture");
    };
    header[16] = 32;
    header[17] = 8; // BGRA, bottom row first.
    write({0, 0, 255, 0, 0, 100, 200, 128});
    auto image = loadDocumentTga(root, imagePath);
    if (!image || image->width != 1 || image->height != 2 ||
        image->rgba != std::vector<std::uint8_t>{100, 50, 0, 128, 0, 0, 0, 0})
        throw std::runtime_error("BGRA orientation or premultiplied alpha mismatch");

    header[16] = 24;
    header[17] = 32; // BGR, top row first.
    write({255, 0, 0, 0, 255, 0});
    image = loadDocumentTga(root, imagePath);
    if (!image || image->rgba != std::vector<std::uint8_t>{0, 0, 255, 255, 0, 255, 0, 255})
        throw std::runtime_error("top-origin BGR orientation or opaque alpha mismatch");
    if (loadDocumentTga(root, root / ".." / root.filename() / "probe.tga") ||
        loadDocumentTga(root / "subdirectory", imagePath) || loadDocumentTga(root, root / "missing.tga"))
        throw std::runtime_error("invalid document path accepted");
    const auto nested = root / "nested";
    fs::create_directory(nested);
    std::error_code symlinkError;
    fs::create_symlink(imagePath, nested / "link.tga", symlinkError);
    if (!symlinkError && loadDocumentTga(nested, nested / "link.tga"))
        throw std::runtime_error("document image escaped through a symbolic link");
    write({0, 0, 0});
    if (loadDocumentTga(root, imagePath)) throw std::runtime_error("truncated TGA accepted");
    header[13] = 16; // 4097 pixels wide.
    write(std::vector<unsigned char>(4097 * 2 * 3));
    if (loadDocumentTga(root, imagePath)) throw std::runtime_error("oversized TGA accepted");
}
