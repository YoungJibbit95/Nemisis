#include "nemisis/ui/GameMenu.hpp"
#include "nemisis/input/InputBindings.hpp"
#include "nemisis/ui/UiCanvas.hpp"

namespace nemisis::ui {
namespace {
constexpr std::array<std::string_view, 3> choices{"Resume training", "Settings", "Leave for main menu"};
constexpr UiRect backButton{998, 76, 222, 48};
constexpr UiRect actionRow(std::size_t row) {
    return {98, 287 + 64.0F * static_cast<float>(row), 402, 52};
}
bool contains(UiRect r, MenuPointerState p) {
    return p.available && p.x >= r.x && p.x < r.x + r.width && p.y >= r.y && p.y < r.y + r.height;
}
}

void GameMenu::updateTrainingPause(const novacore::platform::InputActionMap& actions,
        settings::GameSettings& settings, weapons::WeaponLoadout& loadout,
        const weapons::AttachmentRegistry& attachments, MenuPointerState pointer, bool pointerMoved) {
    const auto pressed = [&](std::string_view action) { return actions.stateOrDefault(action).pressed; };
    const bool back = pressed(input::actions::MenuBack) || pressed(input::actions::TrainingPause);
    if (pausePage_ == PausePage::Settings) {
        if (back || (pointer.primaryPressed && contains(backButton, pointer))) {
            if (graphicsSettingsOpen_) {
                showGraphicsSettings(false);
                return;
            }
            pausePage_ = PausePage::Actions;
            setTab(MenuTab::Play);
            selectedIndex_ = 1;
            return;
        }
        if (pressed(input::actions::MenuUp)) adjustSelection(-1);
        if (pressed(input::actions::MenuDown)) adjustSelection(1);
        if (pressed(input::actions::MenuLeft)) adjustCurrentValue(-1, settings, loadout, attachments);
        if (pressed(input::actions::MenuRight) || pressed(input::actions::MenuConfirm))
            adjustCurrentValue(1, settings, loadout, attachments);
        if (pointer.available && (pointerMoved || pointer.primaryPressed))
            updatePointer(pointer, settings, loadout, attachments);
        return;
    }

    if (back) {
        pausePage_ = PausePage::Closed;
        return;
    }
    if (pressed(input::actions::MenuDown)) selectedIndex_ = (selectedIndex_ + 1) % choices.size();
    if (pressed(input::actions::MenuUp)) selectedIndex_ = (selectedIndex_ + choices.size() - 1) % choices.size();
    bool activate = pressed(input::actions::MenuConfirm);
    if (pointerMoved || pointer.primaryPressed) {
        for (std::size_t i = 0; i < choices.size(); ++i) {
            if (contains(actionRow(i), pointer)) {
                selectedIndex_ = i;
                activate |= pointer.primaryPressed;
                break;
            }
        }
    }
    if (!activate) return;
    switch (selectedIndex_) {
    case 0:
        pausePage_ = PausePage::Closed;
        break;
    case 1:
        pausePage_ = PausePage::Settings;
        setTab(MenuTab::Settings);
        break;
    case 2:
        showMainMenu(MenuTab::Play);
        selectedIndex_ = 1;
        break;
    }
}

void GameMenu::appendTrainingPause(novacore::render::RenderFrameInfo& frame) const {
    UiCanvas canvas;
    canvas.beginFrame();
    constexpr UiColor ivory{.96F,.94F,1,1}, violet{.73F,.48F,1,1};
    UiButtonStyle style;
    style.fill = {.065F,.055F,.10F,.97F};
    style.selectedFill = {.18F,.085F,.27F,.98F};
    style.accent = violet;
    style.text = ivory;
    style.mutedText = {.83F,.80F,.92F,1};
    canvas.rect({0,0,1280,720}, {.025F,.018F,.046F, pausePage_ == PausePage::Settings ? .93F : .58F});
    if (pausePage_ == PausePage::Settings) {
        canvas.text(53, 62, 1.65F, violet, "TRAINING PAUSED");
        canvas.text(52, 94, 3.2F, ivory, "Settings");
        canvas.button(backButton, graphicsSettingsOpen_ ? "Back to settings" : "Back to pause", "", false, style);
    } else {
        canvas.panel({72,164,455,361}, {.fill={.043F,.034F,.065F,.97F}, .accent=violet, .showAccent=true});
        canvas.text(99, 194, 1.5F, violet, "FIRING RANGE");
        canvas.text(96, 224, 3.45F, ivory, "Training paused");
        for (std::size_t i=0; i<choices.size(); ++i)
            canvas.button(actionRow(i), std::string(choices[i]), "", selectedIndex_==i, style);
    }
    canvas.appendToRenderFrame(frame);
}
} // namespace nemisis::ui
