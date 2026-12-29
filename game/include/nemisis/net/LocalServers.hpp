#pragma once

#include <algorithm>
#include <charconv>
#include <cstdint>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <vector>

namespace nemisis::net::local {
namespace fs = std::filesystem;
using namespace std::chrono_literals;

// A local advertisement is a hint. Only the normal UDP handshake can
// admit a player. No address or command is ever read from the record.
struct Listing {
    std::string id, map, mode, state;
    unsigned port{}, team{}, score{}, seconds{}, bots{}, humans{}, remaining{};
    unsigned ready{}, blue{}, red{};
    std::uint64_t round{};
    bool open() const {
        if (state == "rematch") return humans < team * 2;
        if (state == "playing") return remaining && bots && humans + bots == team * 2;
        return state == "waiting" && humans + bots < team * 2;
    }
};

inline fs::path directory() {
#ifdef _WIN32
    const auto* home = _wgetenv(L"LOCALAPPDATA");
#else
    const auto* home = std::getenv("HOME");
#endif
    if (!home || !*home) return {};
    return fs::path(home) / "Nemisis" / "LocalServers";
}

inline bool validId(std::string_view id) {
    return id.size() == 32 && id.find_first_not_of("0123456789abcdef") == std::string_view::npos;
}

inline bool read(const fs::path& path, Listing& s) {
    std::error_code ec;
    if (!fs::is_regular_file(fs::symlink_status(path, ec)) || fs::file_size(path, ec) > 256) return false;
    const auto written = fs::last_write_time(path, ec);
    const auto now = fs::file_time_type::clock::now();
    if (ec || written > now + 1s || written < now - 4s) return false;
    std::ifstream in(path);
    std::string tag, extra;
    if (!(in >> tag >> s.id >> s.port >> s.map >> s.mode >> s.team >> s.score >> s.seconds >>
          s.bots >> s.humans >> s.state >> s.remaining)) return false;
    s.ready = s.blue = s.red = 0;
    if (s.state == "rematch" && (!(in >> s.ready >> s.blue >> s.red) || s.ready > s.humans ||
        s.blue >= s.score + s.team || s.red >= s.score + s.team)) return false;
    s.round = 0;
    if (tag == "NEM2") {
        std::string stamp;
        if (!(in >> stamp)) return false;
        const auto end = stamp.data() + stamp.size();
        const auto parsed = std::from_chars(stamp.data(), end, s.round);
        if (parsed.ec != std::errc{} || parsed.ptr != end || !s.round) return false;
    } else if (tag != "NEM1") return false;
    if (in >> extra) return false;
    return validId(s.id) && path.filename() == s.id + ".live" &&
        s.port && s.port <= 65535 && s.team && s.team <= 6 && s.bots < 2 * s.team &&
        s.humans <= 2 * s.team - s.bots && s.score && s.score <= 10000 &&
        s.seconds && s.seconds <= 3600 && s.remaining <= s.seconds &&
        (s.map == "outer-facility" || s.map == "dev-range" || s.map == "helion" || s.map == "nysa" ||
         s.map == "aurelia") &&
        ((s.mode == "tdm" && (s.map != "aurelia" || s.team == 2 || s.team == 6)) ||
         (s.mode == "duel" && s.team == 1)) &&
        (s.state == "waiting" || s.state == "playing" || s.state == "finished" || s.state == "rematch");
}

inline std::vector<Listing> discover(const fs::path& root) {
    std::vector<Listing> rows;
    if (root.empty()) return rows;
    std::error_code ec;
    for (fs::directory_iterator it(root, ec), end; !ec && it != end; it.increment(ec)) {
        Listing s;
        if (it->path().extension() == ".live" && read(it->path(), s)) rows.push_back(s);
    }
    std::ranges::sort(rows, {}, &Listing::port);
    return rows;
}

class Advertisement {
    fs::path live_, stop_, temp_;
public:
    bool stopped = false;
    explicit Advertisement(const std::string& id) {
        const auto root = directory();
        if (id.empty() || root.empty()) return;
        std::error_code ec;
        fs::create_directories(root, ec);
        if (ec) return;
        live_ = root / (id + ".live");
        temp_ = root / (id + ".tmp");
        stop_ = root / (id + ".stop");
    }
    ~Advertisement() {
        if (live_.empty()) return;
        std::error_code ec;
        for (auto p : {&live_, &temp_, &stop_}) fs::remove(*p, ec);
    }
    bool update(const Listing& s) {
        if (live_.empty()) return true;
        std::error_code ec;
        if (fs::is_regular_file(stop_, ec)) { stopped = true; return false; }
        std::ofstream out(temp_);
        out << "NEM2 " << s.id << ' ' << s.port << ' ' << s.map << ' ' << s.mode << ' ' << s.team
            << ' ' << s.score << ' ' << s.seconds << ' ' << s.bots << ' ' << s.humans
            << ' ' << s.state << ' ' << s.remaining;
        if (s.state == "rematch") out << ' ' << s.ready << ' ' << s.blue << ' ' << s.red;
        out << ' ' << s.round << '\n';
        out.close();
        if (out) fs::rename(temp_, live_, ec);
        return true;
    }
};
} // namespace nemisis::net::local
