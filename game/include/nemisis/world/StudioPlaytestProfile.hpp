#pragma once
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>

// The project supplies this header to its editor target. Both ends of the
// private launch pipe agree on the catalog, protocol and input revisions.
namespace novacore::editor::project_playtest {
inline constexpr auto catalog="configs/assets/nemisis_assets.json";
inline constexpr auto project="nemisis";
inline constexpr auto option="--studio-play-v1";
inline constexpr std::size_t catalogLimit=4U*1024U*1024U;
inline constexpr std::size_t mapLimit=64U*1024U*1024U;

inline bool read(const std::filesystem::path& path,std::size_t limit,std::string& bytes) {
    std::error_code ec;
    if (!std::filesystem::is_regular_file(path,ec)) return false;
    const auto size=std::filesystem::file_size(path,ec);
    if (ec||!size||size>limit) return false;
    std::ifstream input(path,std::ios::binary);
    bytes.resize(static_cast<std::size_t>(size));
    return input.read(bytes.data(),static_cast<std::streamsize>(bytes.size()))&&
        input.peek()==std::char_traits<char>::eof()&&!input.bad();
}

// Correlate revisions across processes. This is a change detector, not a
// trust boundary. Each side additionally checks full bytes on disk.
inline std::string revision(std::string_view bytes) {
    std::uint64_t value=14695981039346656037ULL;
    for (unsigned char c:bytes) value=(value^c)*1099511628211ULL;
    return std::to_string(bytes.size())+"-"+std::to_string(value);
}
} // namespace novacore::editor::project_playtest
