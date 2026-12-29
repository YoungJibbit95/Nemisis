#pragma once

#include "nemisis/assets/DevAssetBindings.hpp"
#include "nemisis/dev/DevRangeRenderScene.hpp"
#include "nemisis/dev/DevSandbox.hpp"
#include "nemisis/dev/GreyboxWorld.hpp"
#include "nemisis/player/PlayerProfile.hpp"
#include "nemisis/net/LocalServers.hpp"
#include "nemisis/ui/ServerList.hpp"
#include "nemisis/settings/GameSettings.hpp"
#include "nemisis/weapons/WeaponAttachments.hpp"

#include "novacore/platform/InputAction.hpp"
#include "novacore/render/Renderer.hpp"

#include "nemisis/ui/FramePacing.hpp"
#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

namespace nemisis::ui {

enum class GameScreen {
    MainMenu,
    Loading,
    DevRange,
    OuterFacility,
    TeamDeathmatch,
    Control,
};

enum class MenuTab {
    Play,
    Gamemodes,
    Loadout,
    Character,
    Settings,
    Account
};

enum class MatchError { DuelServer, PrivateSession, PrivateSpawn, AureliaLoad, Geometry };

enum class DebugPage {
    Gameplay,
    Network,
    Assets,
    Rendering
};

struct MenuPointerState final {
    float x = 0.0F;
    float y = 0.0F;
    bool available = false;
    bool primaryDown = false;
    bool primaryPressed = false;
    bool primaryReleased = false;
    float wheel = 0.0F;
};

// Fit only the newly appended 1280x720 canvas primitives into the swapchain.
void fitInterfaceCanvas(novacore::render::RenderFrameInfo& frame,
    const novacore::render::RenderBackendFrameStats& backend, std::size_t firstRect,
    std::size_t firstLine, std::size_t firstText, float textScale = 1.0F);

class GameMenu final {
public:
    explicit GameMenu(bool showDebugOverlay = true) : debugOverlayEnabled_(showDebugOverlay) {}
    void update(const novacore::platform::InputActionMap& actions);
    void update(
        const novacore::platform::InputActionMap& actions,
        settings::GameSettings& settings,
        weapons::WeaponLoadout& loadout,
        const weapons::AttachmentRegistry& attachments);
    void update(
        const novacore::platform::InputActionMap& actions,
        settings::GameSettings& settings,
        weapons::WeaponLoadout& loadout,
        const weapons::AttachmentRegistry& attachments,
        MenuPointerState pointer, bool allowTrainingPause = true);
    void updateFrame(double deltaSeconds, bool playableResourcesReady = true);
    void showMainMenu(MenuTab tab = MenuTab::Play);
    void setVulkanGraphicsAvailable(bool available) { vulkanGraphicsAvailable_ = available; }
    void showLoadingScreen(GameScreen target, float progress = 0.0F);
    void showDevRange();
    void showOuterFacility();
    void selectPrototype(const dev::PrototypeMap* map);
    void selectAurelia();
    [[nodiscard]] bool aureliaSelected() const { return aureliaSelected_; }
    void setMatchWorld(const dev::GreyboxWorld& world);
    [[nodiscard]] const dev::GreyboxWorld* prototypePreview() const {
        return prototypePreview_.prototype ? &prototypePreview_ : nullptr;
    }
    void showTeamDeathmatch();
    void showControl();
    bool consumeLocalDuelRequest();
    [[nodiscard]] std::uint16_t localServerPort() const { return localServerPort_; }
    [[nodiscard]] std::uint64_t serverRound() const { return serverRound_; }
    [[nodiscard]] const std::string& matchHost() const { return matchHost_; }
    [[nodiscard]] bool editingServer() const { return serverList_.open; }
    void editServer(const novacore::platform::TextEdit& event) { if (editingServer()) serverList_.edit(event); }
    void pasteServer(std::string_view text) { if (editingServer()) serverList_.paste(text); }
    [[nodiscard]] bool wantsServerPaste() const { return editingServer() && serverList_.pasteRequested; }
    void refreshLocalServers(const std::filesystem::path& root = {});
    void showServerFailure(std::string_view host, std::uint16_t port, std::string_view reason) {
        showMainMenu(MenuTab::Gamemodes);
        serverList_.connectionFailed(host, port, reason);
    }
    bool consumePrivateMatchRequest();
    void showDuelConnectionError();
    void showAureliaLoadError();
    void showMatchError(MatchError error);
    void appendRenderCommands(
        novacore::render::RenderFrameInfo& frame,
        const nemisis::dev::DevSandboxSample& sample,
        const nemisis::dev::GreyboxWorld& greyboxWorld,
        std::string_view rendererBackend,
        std::string_view vulkanSummary,
        std::size_t queuedAssets,
        const nemisis::assets::DevAssetBindingSummary& assetSummary,
        const novacore::render::MeshResourceStats& meshStats,
        const novacore::render::RenderBackendFrameStats& backendFrameStats,
        const nemisis::dev::DevRangeRenderSceneStats& sceneStats,
        const settings::GameSettings& settings,
        const weapons::WeaponLoadout& loadout,
        const weapons::AttachmentRegistry& attachments,
        const weapons::AttachmentBuildSummary& attachmentSummary,
        const player::AccountStats& accountStats,
        float physicalSightWeight = 0.0F,
        bool navigationVisible = true, bool debugOnly = false) const;

    [[nodiscard]] GameScreen screen() const;
    [[nodiscard]] MenuTab tab() const;
    [[nodiscard]] bool gameplayActive() const;
    [[nodiscard]] bool trainingPaused() const { return pausePage_ != PausePage::Closed; }
    [[nodiscard]] bool quitRequested() const { return quitRequested_; }
    [[nodiscard]] bool loadingPlayableMap() const;
    [[nodiscard]] GameScreen loadingTarget() const { return loadingTarget_; }
    [[nodiscard]] bool debugOverlayEnabled() const;
    void recordDebugFrame() {
        if (debugOverlayEnabled_ && gameplayActive()) framePacing_.record(FramePacing::Clock::now());
        else if (framePacing_.previous) framePacing_={};
    }
    [[nodiscard]] DebugPage debugPage() const;
    [[nodiscard]] float loadingProgress() const;
    [[nodiscard]] std::size_t selectedIndex() const;
    [[nodiscard]] float operatorPreviewYaw() const;
    [[nodiscard]] weapons::AttachmentSlot selectedAttachmentSlot() const;
    [[nodiscard]] std::string title() const;
    [[nodiscard]] std::string_view screenName() const;
    [[nodiscard]] std::string_view tabName() const;
    [[nodiscard]] std::string_view debugPageName() const;
    [[nodiscard]] std::array<float, 4> clearColor() const;

private:
    enum class PausePage { Closed, Actions, Settings };
    void updateTrainingPause(const novacore::platform::InputActionMap& actions,
        settings::GameSettings& settings, weapons::WeaponLoadout& loadout,
        const weapons::AttachmentRegistry& attachments, MenuPointerState pointer, bool pointerMoved);
    void appendTrainingPause(novacore::render::RenderFrameInfo& frame) const;
    PausePage pausePage_ = PausePage::Closed;
    bool pauseReturnToLobby_ = false;
    void activateSelection(
        settings::GameSettings& settings,
        weapons::WeaponLoadout& loadout,
        const weapons::AttachmentRegistry& attachments);
    void setScreen(GameScreen screen);
    void startLoading(GameScreen target);
    void setTab(MenuTab tab);
    void showGraphicsSettings(bool show);
    void adjustSelection(int delta);
    void adjustCurrentValue(
        int direction,
        settings::GameSettings& settings,
        weapons::WeaponLoadout& loadout,
        const weapons::AttachmentRegistry& attachments);
    void updatePointer(
        MenuPointerState pointer,
        settings::GameSettings& settings,
        weapons::WeaponLoadout& loadout,
        const weapons::AttachmentRegistry& attachments);
    [[nodiscard]] std::size_t itemCountForTab() const;
    void cycleDebugPage();

    GameScreen screen_ = GameScreen::MainMenu;
    GameScreen loadingTarget_ = GameScreen::DevRange;
    MenuTab tab_ = MenuTab::Play;
    DebugPage debugPage_ = DebugPage::Gameplay;
    std::size_t selectedIndex_ = 0;
    float loadingProgress_ = 0.0F;
    float uiClock_ = 0.0F;
    float tabPosition_ = 0.0F;
    float focusAge_ = 1.0F;
    std::size_t previousFocus_ = 0;
    MenuTab previousTab_ = MenuTab::Play;
    PausePage previousPause_ = PausePage::Closed;
    MenuPointerState previousPointer_{};
    int activeSlider_ = -1;
    bool graphicsSettingsOpen_ = false;
    bool vulkanGraphicsAvailable_ = false;
    bool quitRequested_ = false;
    bool localDuelRequested_ = false;
    std::uint16_t localServerPort_ = 27015;
    std::uint64_t serverRound_{};
    std::string matchHost_ = "127.0.0.1";
    ServerList serverList_;
    void updateServerList(const novacore::platform::InputActionMap& actions, MenuPointerState pointer);
    std::vector<net::local::Listing> localServers_;
    std::chrono::steady_clock::time_point nextLocalPoll_{};
    bool privateMatchRequested_ = false;
    dev::GreyboxWorld prototypePreview_;
    bool aureliaSelected_ = false;
    void cyclePrototype(int direction);
    std::optional<MatchError> matchError_;
    FramePacing framePacing_;
    bool debugOverlayEnabled_ = true;
};

} // namespace nemisis::ui
