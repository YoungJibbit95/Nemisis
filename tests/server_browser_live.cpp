// Started by server_browser_live.py with two isolated loopback hosts.
#include "nemisis/input/InputBindings.hpp"
#include "nemisis/net/FacilityMatch.hpp"
#include "nemisis/ui/GameMenu.hpp"
#include <chrono>
#include <iostream>
#include <thread>

namespace {
using namespace nemisis;
using namespace std::chrono_literals;
using Endpoint = novacore::net::DatagramEndpoint;
using Frame = novacore::render::RenderFrameInfo;
using Clock = std::chrono::steady_clock;
const auto directory = std::filesystem::temp_directory_path() /
    ("nemisis-browser-live-" + std::to_string(Clock::now().time_since_epoch().count()));

void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

bool shows(const Frame& frame, std::string_view text, unsigned row = 0) {
    return std::ranges::any_of(frame.debugTexts, [&](const auto& label) {
        const auto top = 178.F + 73.F * row;
        return (!row || (label.x >= 619 && label.y >= top && label.y < top + 65)) && label.text == text;
    });
}

struct Browser {
    ui::GameMenu menu;
    novacore::platform::InputActionMap actions = input::createDefaultActionMap();
    settings::GameSettings settings;
    weapons::WeaponLoadout loadout = weapons::defaultPrototypeLoadout();
    weapons::AttachmentRegistry attachments;

    Browser() {
        menu.showMainMenu(ui::MenuTab::Gamemodes);
        menu.refreshLocalServers(directory);
        click(143,425);
        require(menu.editingServer(), "Could not open Server List");
    }

    void click(float x, float y) {
        menu.update(actions, settings, loadout, attachments, {x,y,true,true,true,false});
    }

    void paste(std::string_view text) {
        click(486,284);
        require(menu.wantsServerPaste(), "Paste must request the clipboard");
        menu.pasteServer(text);
    }

    Frame render() {
        Frame frame;
        menu.appendRenderCommands(frame, {}, {}, {}, {}, 0, {}, {}, {}, {}, {}, {}, {}, {}, {});
        return frame;
    }
};

struct Player {
    Browser browser;
    std::unique_ptr<net::FacilityMatchClient> client;
    bool ready = true;

    void join(Endpoint expected, bool favorite = false) {
        if (favorite) browser.click(686,272);
        else {
            browser.paste(expected.toString());
            browser.click(335,379);
        }
        auto& menu = browser.menu;
        require(menu.consumeLocalDuelRequest() && !menu.consumeLocalDuelRequest() &&
                menu.loadingPlayableMap(), "Expected a single join through the menu");
        const auto target = Endpoint::parse(menu.matchHost(), menu.localServerPort());
        require(target == expected, "The selected host or port changed");
        client = std::make_unique<net::FacilityMatchClient>(*target);
        client->verifyServer(menu.serverRound());
        client->enableRematch();
    }

    void tick() {
        if (!client) return;
        client->tick(player::PlayerInputCommand{});
        if (ready && client->negotiatedWorld()) client->confirmMapReady();
    }

    bool playing() const {
        return client && client->authoritative().phase == net::MatchPhase::Playing;
    }
};

void exercise(Endpoint first, Endpoint second, Endpoint silent) {
    Browser watch;
    for (auto ep : {silent, second, first}) {
        watch.paste(ep.toString());
        watch.click(107,380);
    }
    watch.click(1100,222);
    Player host, guest, alternate;
    host.ready = false;
    bool stopped = false;
    const auto wait = [&](const char* stage, auto predicate, Clock::duration budget = 6s) {
        const auto deadline = Clock::now() + budget;
        while (Clock::now() < deadline) {
            watch.menu.refreshLocalServers(directory);
            host.tick();
            guest.tick();
            try {
                alternate.tick();
            } catch (const std::runtime_error&) {
                if (!stopped || alternate.client->connectionStatus() != "lost") throw;
                auto& menu = alternate.browser.menu;
                menu.showServerFailure(menu.matchHost(), menu.localServerPort(), alternate.client->connectionStatus());
                alternate.client.reset();
            }
            const auto frame = watch.render();
            if (predicate(frame)) {
                std::cout << "BROWSER " << stage << std::endl;
                return;
            }
            std::this_thread::sleep_for(16ms);
        }
        throw std::runtime_error(stage);
    };
    wait("two hosts and no reply", [&](const Frame& f) {
        return shows(f,first.toString(),1) && shows(f,"Outer Facility / DUEL",1) && shows(f,"LOBBY",1) &&
               shows(f,"0/2 P  1 B",1) && shows(f,"JOIN 1",1) && shows(f,second.toString(),2) &&
               shows(f,"Dev Range / TDM 2v2",2) && shows(f,"JOIN 1",2) && shows(f,"0/4 P  3 B",2) &&
               shows(f,silent.toString(),3) && shows(f,"NO REPLY   /   RETRYING",3) &&
               std::ranges::any_of(f.debugTexts, [](const auto& label) { return label.text.ends_with(" ms"); });
    });
    // Keep an unsaved endpoint separate from the three saved rows.
    Browser direct;
    direct.click(1120,271);
    direct.menu.editServer({novacore::platform::TextEdit::Kind::Insert,
                            first.port == 27015 ? first.host() : first.toString()});
    wait("typed address before saving", [&](const Frame&) {
        direct.menu.refreshLocalServers(directory);
        const auto f = direct.render();
        return shows(f,"Outer Facility / DUEL") && shows(f,"LOBBY   /   1 OPEN") && shows(f,"2 / 5");
    });
    direct.click(107,380);
    direct.click(144,577);
    host.join(first, true);
    alternate.join(second);
    wait("load reservation fills lobby", [&](const Frame& f) {
        return host.client->negotiatedWorld() && alternate.playing() && shows(f,"LOBBY",1) &&
               shows(f,"FULL",1) && shows(f,"LIVE",2) && shows(f,"JOIN 3",2);
    });
    watch.click(686,272);
    watch.click(335,379);
    require(watch.menu.editingServer() && !watch.menu.consumeLocalDuelRequest() &&
            shows(watch.render(),"Server full. Wait for a free seat."), "Known full lobby was joinable");
    host.ready = true;
    wait("replaceable bot", [&](const Frame& f) {
        return host.playing() && shows(f,"LIVE",1) && shows(f,"JOIN 1",1) &&
               !shows(f,"Server full. Wait for a free seat.");
    });
    guest.join(first);
    wait("full live duel", [&](const Frame& f) {
        return guest.playing() && shows(f,"LIVE",1) && shows(f,"FULL",1) && shows(f,"2/2 P  0 B",1);
    });
    wait("rematch full", [&](const Frame& f) {
        return host.client->rematchAvailable() && guest.client->rematchAvailable() &&
               shows(f,"REMATCH",1) && shows(f,"FULL",1);
    }, 13s);
    guest.client.reset();
    wait("rematch open", [&](const Frame& f) { return shows(f,"REMATCH",1) && shows(f,"JOIN 1",1); });
    host.client->setRematchReady(true);
    wait("second round", [&](const Frame& f) { return host.playing() && shows(f,"LIVE",1); });
    host.client.reset();
    stopped = true;
    std::cout << "STOP SECOND" << std::endl;
    wait("offline", [&](const Frame& f) {
        return shows(f,"NO REPLY   /   RETRYING",2) && shows(f,"LOBBY",1);
    });
    wait("lost connection restored favorites", [&](const Frame&) {
        if (alternate.client || !alternate.browser.menu.editingServer()) return false;
        alternate.browser.menu.refreshLocalServers(directory);
        const auto f = alternate.browser.render();
        return shows(f,"Connection lost. Check the host and retry.") &&
               shows(f,first.toString(),1) && shows(f,second.toString(),2) && shows(f,silent.toString(),3);
    }, 14s);
    std::cout << "RESTART SECOND" << std::endl;
    wait("new round on same address", [&](const Frame&) {
        alternate.browser.menu.refreshLocalServers(directory);
        const auto f = alternate.browser.render();
        return shows(f,"Outer Facility / DUEL",2) && shows(f,"RETRY        /      ENTER");
    });
    alternate.browser.click(335,379);
    auto& menu = alternate.browser.menu;
    require(menu.consumeLocalDuelRequest() && menu.serverRound() &&
            Endpoint::parse(menu.matchHost(), menu.localServerPort()) == second, "Retry lost the selected host");
    alternate.client = std::make_unique<net::FacilityMatchClient>(second);
    alternate.client->verifyServer(menu.serverRound());
    alternate.client->enableRematch();
    wait("retry from retained list reaches new match", [&](const Frame&) {
        return alternate.playing() && alternate.client->authoritative().rules.mode == net::MatchMode::Duel &&
            alternate.client->authoritative().players[alternate.client->slot()].acknowledged > 5;
    });
    novacore::net::DatagramSocket older(Endpoint::loopback(0));
    watch.paste(Endpoint::loopback(older.port()).toString());
    wait("incompatible protocol marked before join", [&](const Frame& f) {
        while (const auto q = older.receive()) {
            const auto id = net::decodeStatusQuery(q->bytes);
            require(id.has_value(), "Browser contacted the handshake on an incompatible host");
            auto answer = net::encodeStatusReply(*id, {net::MatchMap::DevRange, net::MatchMode::Duel,
                1, net::ServerPhase::Waiting, 0, 1, 0}, 84);
            answer[20] = 5;
            older.send(q->source, answer);
        }
        return shows(f,"INCOMPATIBLE VERSION");
    });
    watch.click(335,379);
    require(watch.menu.editingServer() && !watch.menu.consumeLocalDuelRequest(),
            "An incompatible server was joinable");
}
} // namespace

int main(int argc, char** argv) {
    try {
        require(argc == 4, "Expected three explicit loopback destinations");
        const auto address = [](const char* text) {
            const auto endpoint = Endpoint::destination(text, 27015);
            require(endpoint && endpoint->host() == "127.0.0.1", "Only loopback hosts allowed");
            return *endpoint;
        };
        require(std::filesystem::create_directory(directory), "Isolated favorites directory");
        struct Cleanup {
            ~Cleanup() {
                std::error_code ec;
                std::filesystem::remove(directory / "favorites.txt", ec);
                std::filesystem::remove(directory, ec);
            }
        } cleanup;
        exercise(address(argv[1]), address(argv[2]), address(argv[3]));
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Browser failed at " << e.what() << '\n';
        return 1;
    }
}
