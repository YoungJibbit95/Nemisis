#pragma once

#include <memory>
#include <span>
#include <string_view>

namespace novacore::render {
class Renderer;
struct RenderFrameInfo;
}

namespace nemisis::settings { struct VideoSettings; }

namespace nemisis::ui {

struct LobbyStageMember {
    std::string_view operatorId;
    std::string_view weaponId;
};

class LobbyStage final {
public:
    LobbyStage();
    ~LobbyStage();
    LobbyStage(const LobbyStage&) = delete;
    LobbyStage& operator=(const LobbyStage&) = delete;

    // Lobby-only. A missing or still-loading stage leaves the normal UI background.
    // The local selection is first. Additional entries must be actual lobby members.
    [[nodiscard]] bool append(novacore::render::RenderFrameInfo& frame, novacore::render::Renderer& renderer,
        std::span<const LobbyStageMember> members, const settings::VideoSettings& video, float deltaSeconds,
        bool reducedMotion = false, float inspectionYaw = 0.0F);
    // GPU resources belong to the render thread. CPU cancellation never waits here.
    void release(novacore::render::Renderer& renderer);

private:
    struct State;
    std::unique_ptr<State> state_;
};

} // namespace nemisis::ui
