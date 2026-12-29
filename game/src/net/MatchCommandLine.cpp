#include "nemisis/net/FacilityMatch.hpp"
#include "nemisis/net/LoreProfile.hpp"

#include <charconv>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace nemisis::net {
namespace {
bool parseBounded(
    std::string_view value, std::uint32_t& result, std::uint32_t minimum, std::uint32_t maximum) {
    const auto end = value.data() + value.size();
    const auto parsed = std::from_chars(value.data(), end, result);
    return parsed.ec == std::errc{} && parsed.ptr == end && result >= minimum && result <= maximum;
}

using Endpoint = novacore::net::DatagramEndpoint;
using MatchRules = nemisis::net::MatchRules;

std::optional<Endpoint> parseRemote(std::string_view value, std::string& host) {
    const auto divider = value.find(':');
    host = divider == std::string_view::npos ? "127.0.0.1" : std::string(value.substr(0, divider));
    const auto portText = divider == std::string_view::npos ? value : value.substr(divider + 1);
    std::uint32_t port = 0;
    if (portText.size() > 5 || !parseBounded(portText, port, 1, 65535)) return {};
    auto endpoint = Endpoint::parse(host, static_cast<std::uint16_t>(port));
    if (!endpoint || (endpoint->address >> 24) == 0 || (endpoint->address >> 24) >= 224) return {};
    return endpoint;
}

std::optional<MatchRules> parseRound(std::string_view value) {
    std::array<std::string_view, 5> fields;
    for (unsigned i = 0; i < fields.size(); ++i) {
        const auto separator = value.find(',');
        if ((separator == std::string_view::npos) != (i + 1 == fields.size())) return {};
        fields[i] = value.substr(0, separator);
        if (separator != std::string_view::npos) value.remove_prefix(separator + 1);
    }
    MatchRules rules;
    const auto map = parseMatchMap(fields[0]);
    if (!map) return {};
    rules.map = *map;
    if (fields[1] == "tdm") rules.mode = nemisis::net::MatchMode::TeamDeathmatch;
    else if (fields[1] != "duel") return {};
    std::uint32_t seconds = 0, size = 0;
    if (!parseBounded(fields[2], size, 1, nemisis::net::maxMatchPlayers / 2) ||
        !parseBounded(fields[3], rules.scoreLimit, 1, 10000) ||
        !parseBounded(fields[4], seconds, 1, 3600)) return {};
    rules.teamSize = size;
    rules.durationTicks = seconds * 60;
    if (!nemisis::net::validMatchRules(rules)) return {};
    return rules;
}
} // namespace

std::optional<int> runMatchCommandLine(int argc, char** argv, bool dedicated, std::string& joinHost,
                                       std::uint16_t& joinPort, std::uint64_t* joinRound) {
    std::optional<std::uint32_t> bots;
    std::optional<std::uint32_t> fillAfter;
    std::optional<BotDifficulty> difficulty;
    bool singleRound = false;
    bool combatClient = false;
    auto runProbe = runFacilityMatchProbe;
    std::optional<std::uint16_t> serverPort;
    std::optional<Endpoint> probe;
    std::optional<std::string_view> bindAddress;
    std::vector<MatchRules> rotation;
    std::vector<unsigned> seriesBots;
    for (int i = 1; i < argc; ++i) {
        const std::string_view argument(argv[i]);
        if (argument.starts_with("--match-server=") || argument.starts_with("--match-test-server=")) {
            std::uint32_t port = 0;
            if (serverPort || probe || joinPort ||
                !parseBounded(argument.substr(argument.find('=') + 1), port, 0, 65535)) {
                std::cerr << "Specify one match role and a UDP port in 0..65535\n";
                return 2;
            }
            serverPort = static_cast<std::uint16_t>(port);
            singleRound = argument.starts_with("--match-test-server=");
        } else if (argument.starts_with("--match-bots=")) {
            std::uint32_t count = 0;
            if (bots || !parseBounded(argument.substr(13), count, 0, maxMatchPlayers - 1)) {
                std::cerr << "Expected --match-bots=0..11 once\n";
                return 2;
            }
            bots = count;
        } else if (argument.starts_with("--fill-after")) {
            std::uint32_t seconds = 0;
            if (fillAfter || !argument.starts_with("--fill-after=") ||
                !parseBounded(argument.substr(13), seconds, 5, 120)) {
                std::cerr << "Expected --fill-after=5..120 once\n";
                return 2;
            }
            fillAfter = seconds;
        } else if (argument.starts_with("--bot-difficulty")) {
            if (!difficulty && argument == "--bot-difficulty=easy") difficulty = BotDifficulty::Easy;
            else if (!difficulty && argument == "--bot-difficulty=normal") difficulty = BotDifficulty::Normal;
            else if (!difficulty && argument == "--bot-difficulty=hard") difficulty = BotDifficulty::Hard;
            else {
                std::cerr << "Expected --bot-difficulty=easy|normal|hard once\n";
                return 2;
            }
        } else if (argument.starts_with("--series-round=")) {
            const auto value = argument.substr(15);
            const auto comma = value.rfind(',');
            const auto rules = parseRound(value.substr(0, comma));
            std::uint32_t count = 0;
            if (!rules || comma == value.npos || rotation.size() >= 64 ||
                !parseBounded(value.substr(comma + 1), count, 0, 2 * rules->teamSize - 1)) {
                std::cerr << "Expected --series-round=MAP,MODE,TEAM_SIZE,SCORE_LIMIT,SECONDS,BOTS with at least one human seat\n";
                return 2;
            }
            rotation.push_back(*rules);
            seriesBots.push_back(count);
        } else if (argument.starts_with("--round=")) {
            const auto rules = parseRound(argument.substr(8));
            if (!rules || rotation.size() >= 64) {
                std::cerr << "Expected --round=MAP,MODE,TEAM_SIZE,SCORE_LIMIT,SECONDS (up to 64 rounds)\n";
                return 2;
            }
            rotation.push_back(*rules);
        } else if (argument.starts_with("--bind=")) {
            if (bindAddress) {
                std::cerr << "Specify one bind address\n";
                return 2;
            }
            bindAddress = argument.substr(7);
        } else if (argument.starts_with("--join-round=") && !dedicated && joinRound) {
            const auto digits = argument.substr(13);
            const auto end = digits.data() + digits.size();
            std::uint64_t value{};
            const auto parsed = std::from_chars(digits.data(), end, value);
            if (*joinRound || parsed.ec != std::errc{} || parsed.ptr != end || !value) {
                std::cerr << "Expected one nonzero --join-round with --join\n";
                return 2;
            }
            *joinRound = value;
        } else if (argument.starts_with("--match-aurelia-peer=") || argument.starts_with("--match-probe=") ||
                   argument.starts_with("--match-profile-bot=") ||
                   argument.starts_with("--match-combat-bot=") || argument.starts_with("--join-local=") || argument.starts_with("--join=")) {
            const auto value = argument.substr(argument.find('=') + 1);
            const auto endpoint = parseRemote(value, joinHost);
            if (!endpoint || probe || serverPort || joinPort ||
                (argument.starts_with("--join-local=") && value.find(':') != std::string_view::npos)) {
                std::cerr << "Expected one match destination, e.g. --join=192.168.1.20:27015\n";
                return 2;
            }
            if (argument.starts_with("--match-aurelia-peer=")) {
                if (!dedicated) return 2;
                runProbe = runAureliaDuelPeer;
                probe = *endpoint;
            } else if (argument.starts_with("--match-profile-bot=") || argument.starts_with("--match-combat-bot=")) {
                if (!dedicated) return 2;
                runProbe = argument.starts_with("--match-combat-bot=") ? runLoreCombatBot : runLoreProfileBot;
                probe = *endpoint;
            } else if (argument.starts_with("--match-probe=")) probe = *endpoint;
            else if (dedicated) return 2;
            else {
                joinPort = endpoint->port;
            }
        } else if (!dedicated && (argument == "--match-combat-check" || argument == "--match-respawn-check" ||
                                  argument == "--aurelia-match-run")) {
            combatClient = true;
        } else if (dedicated || argument.starts_with("--match-") || argument.starts_with("--round") ||
                   argument.starts_with("--series-round") ||
                   argument.starts_with("--join") || argument.starts_with("--bind")) {
            std::cerr << "Unknown match option " << argument << '\n';
            return 2;
        }
    }
    if (joinRound && *joinRound && !joinPort) {
        std::cerr << "--join-round requires a game destination\n";
        return 2;
    }
    if (combatClient && !joinPort) {
        std::cerr << "Match combat checks require a graphical client with --join\n";
        return 2;
    }
    if (dedicated && !serverPort && !probe) serverPort = 27015;
    if (!seriesBots.empty() && (bots || seriesBots.size() < 2 || rotation.size() != seriesBots.size())) {
        std::cerr << "Specify 2..64 series rounds without --round or --match-bots\n";
        return 2;
    }
    if (!serverPort && (bots || difficulty || fillAfter || bindAddress || !rotation.empty())) {
        std::cerr << "--match-bots, --bot-difficulty, --fill-after, --bind and --round require a match server\n";
        return 2;
    }
    try {
        if (serverPort) {
            const auto bind = Endpoint::parse(bindAddress.value_or("127.0.0.1"), *serverPort);
            if (!bind || (singleRound && rotation.size() > 1)) {
                std::cerr << "Invalid IPv4 bind address or single-round configuration\n";
                return 2;
            }
            if (rotation.empty()) {
                rotation.emplace_back();
                if (singleRound) rotation.front().scoreLimit = 2;
            }
            return runFacilityMatchServer(*bind, rotation, singleRound, bots.value_or(0),
                                          difficulty.value_or(BotDifficulty::Normal), fillAfter.value_or(0), seriesBots);
        }
        if (probe) return runProbe(*probe);
    } catch (const std::invalid_argument& error) {
        std::cerr << error.what() << '\n';
        return 2;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return std::nullopt;
}
}
