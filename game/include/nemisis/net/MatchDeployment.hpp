#pragma once

#include <cstddef>
#include <string_view>

namespace nemisis::net {

// A join can land on any map. The client imports the CPU catalog before
// handshaking but only the shared equipment belongs on the GPU at this point.
[[nodiscard]] constexpr bool sharedMatchAsset(std::string_view id, bool projectRig, bool physicsProps) {
    return id.starts_with("wpn_") ||
        (!projectRig && (id == "chr_a1_fp_arms_01" || id == "chr_project_male1")) ||
        (physicsProps && id == "map_a2_cover_crate_01");
}

class MatchDeployment final {
public:
    // The local operator owns no remote mesh. If a seat is reassigned
    // the previous local seat must get an initial pose before ready.
    [[nodiscard]] bool selectRoster(unsigned local, unsigned seats) {
        if (local == local_ && seats == seats_) return false;
        local_ = local;
        seats_ = seats;
        streamingFrames_ = 0;
        return true;
    }

    // Only count submitted frames of the negotiated world. The server stays
    // authoritative and the normal lobby loop continues to send heartbeats.
    [[nodiscard]] bool submitted(std::size_t pendingGeometry, bool deferredImages) {
        if (pendingGeometry) {
            streamingFrames_ = 0;
            return false;
        }
        // Streaming is optional. Permanent texture pressure must not hold
        // a seat indefinitely once geometry and the initial pose are ready.
        constexpr unsigned kImageGraceFrames = 48;
        return !deferredImages || ++streamingFrames_ >= kImageGraceFrames;
    }

private:
    unsigned local_ = 0;
    unsigned seats_ = 0;
    unsigned streamingFrames_ = 0;
};

} // namespace nemisis::net
