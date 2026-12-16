#pragma once

#include "nemisis/input/InputBindings.hpp"
#include "nemisis/ui/GameMenu.hpp"

#include <chrono>
#include <stdexcept>
#include <thread>

namespace nemisis::ui {

// Explicit --menu-interaction-smoke only. Use virtual canvas input through the real menu,
// without modifying OS input or saving a player's preferences. Keep shot numbers stable.
class MenuInteractionProbe final {
public:
    void advance(std::uint64_t frame, novacore::platform::InputActionMap& actions, MenuPointerState& pointer,
                 const GameMenu& menu, bool consoleOpen) const {
        pointer = {};
        const auto press = [&](auto key) {
            novacore::platform::InputSnapshot snapshot;
            snapshot.setButton({novacore::platform::InputControlKind::KeyboardKey, key},
                               true, novacore::platform::InputDeviceKind::KeyboardMouse);
            actions.update(snapshot);
        };
        const auto click = [&](float x, float y) { pointer = {x, y, true, true, true, false}; };
        if (frame < 900 && !stageReady) std::this_thread::sleep_for(std::chrono::milliseconds(12));
        if (frame == 900 && !stageReady) throw std::runtime_error("Bridge was not submitted");
        if (frame > 1380 && frame < 2400 && !menu.gameplayActive()) std::this_thread::sleep_for(std::chrono::milliseconds(5));
        if (frame <= 900 || (frame - 900) % 40) return;
        switch ((frame - 900) / 40) {
        case 1: click(675, 36); break;
        case 2:
            if (menu.tab() != MenuTab::Settings) throw std::runtime_error("Settings tab failed");
            click(695, 208); break;
        case 3: click(810, 590); break;
        case 4: click(396, 38); break;
        case 5: click(259, 38); break;
        case 6: click(539, 38); break;
        case 7: click(817, 38); break;
        case 8: click(115, 38); break;
        case 9: press(input::key_codes::F2); break;
        case 10:
            if (!consoleOpen) throw std::runtime_error("F2 failed");
            click(1110, 136); break;
        case 11: press(input::key_codes::Escape); break;
        case 12:
            if (consoleOpen || menu.tab() != MenuTab::Play) throw std::runtime_error("Focus failed");
            click(978, 415); break;
        default: break;
        }
    }

    bool stageReady = false;
    unsigned playableFrames = 0;
    bool complete = false;
    enum class Visit { Range, LeaveRange, Bridge, Cancel, Retry, Park, LeavePark, Switch, Facility };
    Visit visit = Visit::Range;
    unsigned worldFrames = 0;

    void inRange(novacore::platform::InputActionMap& actions, MenuPointerState& pointer, const GameMenu& menu) {
        const auto escape = [&] {
            novacore::platform::InputSnapshot key;
            key.setButton({novacore::platform::InputControlKind::KeyboardKey, input::key_codes::Escape},
                true, novacore::platform::InputDeviceKind::KeyboardMouse);
            actions.update(key);
        };
        const auto click = [&](float x, float y) { pointer = {x, y, true, true, true, false}; };
        if (visit != Visit::Range) {
            if (menu.loadingPlayableMap() && visit != Visit::Cancel) {
                std::this_thread::sleep_for(std::chrono::milliseconds(8));
                return;
            }
            switch (visit) {
            case Visit::LeaveRange:
            case Visit::LeavePark:
                if (!menu.trainingPaused()) throw std::runtime_error("Pause did not open");
                click(290, 505);
                visit = visit == Visit::LeaveRange ? Visit::Bridge : Visit::Switch;
                return;
            case Visit::Bridge:
            case Visit::Retry:
                if (menu.screen() != GameScreen::MainMenu || !menu.aureliaSelected())
                    throw std::runtime_error("Aurelia missing from the lobby");
                click(958, 369);
                visit = visit == Visit::Bridge ? Visit::Cancel : Visit::Park;
                return;
            case Visit::Cancel:
                if (!menu.loadingPlayableMap()) throw std::runtime_error("Aurelia did not start loading");
                escape();
                visit = Visit::Retry;
                return;
            case Visit::Park:
                if (!menu.gameplayActive() || menu.screenName() != "Aurelia")
                    throw std::runtime_error("Aurelia deployment failed");
                if (++worldFrames == 120) {
                    escape();
                    visit = Visit::LeavePark;
                }
                return;
            case Visit::Switch:
                if (menu.screen() != GameScreen::MainMenu) throw std::runtime_error("Aurelia did not exit");
                click(1205, 369);
                visit = Visit::Facility;
                return;
            case Visit::Facility:
                if (menu.aureliaSelected() || menu.prototypePreview()) throw std::runtime_error("Wrong next map");
                if (menu.screen() == GameScreen::MainMenu) click(958, 369);
                else if (menu.gameplayActive() && menu.screenName() == "Outer Facility") complete = true;
                else throw std::runtime_error("Facility deployment failed");
                return;
            case Visit::Range: break;
            }
        }
        if (menu.screen() != GameScreen::DevRange) return;
        ++playableFrames;
        if (playableFrames == 60) escape();
        if (playableFrames == 100) {
            if (!menu.trainingPaused()) throw std::runtime_error("Escape did not pause the game");
            pointer = {290, 375, true, true, true, false};
        }
        if (playableFrames == 140) pointer = {695, 208, true, true, true, false};
        if (playableFrames == 180 || playableFrames == 220 || playableFrames == 260) escape();
        if (playableFrames == 290) {
            if (!menu.gameplayActive()) throw std::runtime_error("Esc failed to resume the range");
            escape();
            visit = Visit::LeaveRange;
        }
    }
};

} // namespace nemisis::ui
