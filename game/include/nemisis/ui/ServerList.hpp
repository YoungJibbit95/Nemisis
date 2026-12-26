#pragma once

#include "novacore/net/LocalDatagram.hpp"
#include "novacore/platform/Window.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace nemisis::ui {

// A manual address book, separate from the local server advertisements.
// No network activity occurs until the player explicitly requests a connection.
class ServerList {
public:
    using Endpoint = novacore::net::DatagramEndpoint;
    static constexpr std::size_t capacity = 5;
    bool open = false;
    bool selected = false;
    bool pasteRequested = false;
    std::string input;
    std::string notice;
    std::vector<std::string> saved;

    void load(const std::filesystem::path& directory) {
        if (directory.empty() || !path_.empty()) return;
        path_ = directory / "favorites.txt";
        std::ifstream file(path_);
        char line[64];
        for (std::size_t i = 0; i < capacity && file.getline(line, sizeof line); ++i) {
            const auto target = Endpoint::destination(line, 27015);
            if (target && std::ranges::find(saved, target->toString()) == saved.end())
                saved.push_back(target->toString());
        }
    }

    void edit(const novacore::platform::TextEdit& event) {
        using Kind = novacore::platform::TextEdit::Kind;
        notice.clear();
        switch (event.kind) {
        case Kind::SelectAll: selected = !input.empty(); return;
        case Kind::Backspace:
            if (selected) input.clear();
            else if (!input.empty()) input.pop_back();
            break;
        case Kind::Paste: pasteRequested = true; return;
        case Kind::Insert:
            if (event.text.find_first_not_of("0123456789.:") != std::string::npos ||
                (selected ? 0 : input.size()) + event.text.size() > 21) {
                input.clear();
                selected = false;
                notice = "Use an IPv4 address and optional port.";
                return;
            }
            if (selected) input.clear();
            input += event.text;
            break;
        }
        selected = false;
    }

    void paste(std::string_view text) {
        pasteRequested = false;
        const auto target = Endpoint::destination(text, 27015);
        // Never display unrelated clipboard contents or connect to a stale address.
        input = target ? target->toString() : "";
        notice = target ? "" : "Clipboard has no valid IPv4 address.";
        selected = false;
    }

    std::optional<Endpoint> target() {
        auto value = Endpoint::destination(input, 27015);
        if (!value) notice = "Enter an IPv4 address and a port from 1 to 65535.";
        return value;
    }

    void add() {
        const auto value = target();
        if (!value) return;
        input = value->toString();
        if (std::ranges::find(saved, input) != saved.end()) {
            notice = "Already on your list.";
            return;
        }
        if (saved.size() == capacity) {
            notice = "List full. Remove a server to add another.";
            return;
        }
        saved.insert(saved.begin(), input);
        selected = true;
        persist();
    }

    void remove(std::size_t index) {
        if (index >= saved.size()) return;
        saved.erase(saved.begin() + index);
        persist();
    }

private:
    void persist() {
        notice = "Changes kept for this session only.";
        if (path_.empty()) return;
        std::error_code ec;
        std::filesystem::create_directories(path_.parent_path(), ec);
        if (ec) return;
        std::ofstream out(path_);
        for (const auto& address : saved) out << address << '\n';
        out.close();
        if (out) notice.clear();
    }
    std::filesystem::path path_;
};
} // namespace nemisis::ui
