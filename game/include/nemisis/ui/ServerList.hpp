#pragma once

#include "nemisis/net/ServerStatusClient.hpp"
#include "novacore/platform/Window.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace nemisis::ui {

// The open address book polls its favorites and a settled address field.
// Local advertisements, clipboard contents and other addresses are never scanned.
class ServerList {
public:
    using Endpoint = novacore::net::DatagramEndpoint;
    using Clock = net::ServerStatusClient::Clock;
    static constexpr std::size_t capacity = 5;
    bool open = false;
    bool selected = false;
    bool pasteRequested = false;
    bool retry = false;
    std::uint64_t joinRound{};
    std::string input;
    std::string notice;
    std::vector<std::string> saved;

    void close() {
        open = pasteRequested = false;
        browser_.clear();
    }

    const net::ServerStatusClient::Result* status(std::string_view address) const {
        const auto endpoint = Endpoint::destination(address, 27015);
        return endpoint ? browser_.find(*endpoint) : nullptr;
    }

    void poll(bool refresh = false, Clock::time_point now = Clock::now()) {
        if (!open) return;
        std::array<Endpoint, capacity + 1> targets{};
        std::size_t count = 0;
        for (const auto& address : saved) {
            if (count == capacity) break;
            if (const auto ep = Endpoint::destination(address, 27015)) targets[count++] = *ep;
        }
        if (refresh) afterEdit_ = {};
        if (now >= afterEdit_ && !pasteRequested)
            if (const auto ep = Endpoint::destination(input, 27015)) targets[count++] = *ep;
        browser_.poll(std::span(targets).first(count), now, refresh);
        if (const auto* row = status(input); row && row->status && row->status->freeSeats() &&
            !row->incompatible && (notice == fullNotice || notice == endedNotice ||
                                   (notice == versionNotice && !retry))) notice.clear();
    }

    void connectionFailed(std::string_view host, std::uint16_t port, std::string_view reason) {
        open = selected = true;
        browser_.clear();
        retry = true;
        pasteRequested = false;
        input = std::string(host) + ":" + std::to_string(port);
        afterEdit_ = {};
        if (reason == "full") notice = fullNotice;
        else if (reason == "busy") notice = "Round in progress. Try the next lobby.";
        else if (reason == "expired") notice = "Round ended while joining. Try again.";
        else if (reason == "incompatible") notice = versionNotice;
        else if (reason == "changed") notice = "Round changed. Check the new map and retry.";
        else if (reason == "map-error") notice = "Map failed to load. Check game files.";
        else if (reason == "setup-error") notice = "Match setup failed. Check game files and network.";
        else if (reason == "lost") notice = "Connection lost. Check the host and retry.";
        else notice = "No response. Check host, port and version.";
    }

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
        retry = false;
        using Kind = novacore::platform::TextEdit::Kind;
        notice.clear();
        if (event.kind != Kind::SelectAll)
            afterEdit_ = Clock::now() + std::chrono::milliseconds(650);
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
        retry = false;
        pasteRequested = false;
        afterEdit_ = {};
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

    std::optional<Endpoint> joinTarget() {
        joinRound = 0;
        const auto value = target();
        if (!value) return {};
        const auto* row = browser_.find(*value);
        if (row && row->incompatible) {
            notice = versionNotice;
            poll(true);
            return {};
        }
        if (row && row->status && !row->status->freeSeats()) {
            notice = row->status->phase == net::ServerPhase::Finished ? endedNotice : fullNotice;
            return {};
        }
        // Even a direct retry is checked again by the game before admission.
        if (row) joinRound = row->round;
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
        const auto removed = Endpoint::destination(saved[index], 27015);
        if (removed) {
            browser_.forget(*removed);
            if (Endpoint::destination(input, 27015) == removed) {
                input.clear();
                selected = false;
            }
        }
        saved.erase(saved.begin() + index);
        persist();
    }

private:
    static constexpr auto versionNotice = "Map or rules differ. Check game versions.";
    static constexpr auto fullNotice = "Server full. Wait for a free seat.";
    static constexpr auto endedNotice = "Round ended. Waiting for the next lobby.";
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
    net::ServerStatusClient browser_;
    Clock::time_point afterEdit_{};
};
} // namespace nemisis::ui
