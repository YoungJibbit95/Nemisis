void renderHitFeedback(
    UiCanvas& canvas,
    const dev::DevRangeSessionState& session,
    const settings::GameSettings& settings) {
    const auto& hit = session.lastConfirmedHit;
    if (!hit.hit || !std::isfinite(session.hitFeedbackSeconds) || session.hitFeedbackSeconds <= 0.F) {
        return;
    }

    const float remaining = std::clamp(session.hitFeedbackSeconds / dev::kHitFeedbackDurationSeconds, 0.0F, 1.0F);
    if (settings.gameplay.showHitMarkers) {
        drawConfirmedImpact(canvas, hit.eliminated ? ConfirmedImpact::Elimination : ConfirmedImpact::Hit,
                            remaining, settings.video.reducedMotion || settings.gameplay.screenShakeScale <= 0.F);
    }
    if (settings.gameplay.showDamageNumbers && std::isfinite(hit.damageApplied) && hit.damageApplied > 0.F) {
        auto ink = hit.eliminated ? palette::Warning : palette::TextPrimary;
        ink[3] *= std::min(1.F, remaining * 2.F);
        canvas.shadowedText(665.F, 331.F, 1.40F, ink, "-" + fixedOne(hit.damageApplied),
                            {0.F, 0.F, 0.F, .68F * ink[3]}, 1.F);
    }
}

constexpr float kMapBadgeHeight = 39.F;
constexpr float kFacilityObjectiveHeight = 74.F;
constexpr float kDrillHeight = 84.F;

void renderDevRangeHud(
    novacore::render::RenderFrameInfo& frame,
    const dev::DevSandboxSample& sample,
    const weapons::AttachmentBuildSummary& attachmentSummary,
    const settings::GameSettings& settings,
    const HudLayout& layout,
    bool facility,
    const dev::GreyboxWorld& world,
    float physicalSightWeight,
    bool navigationVisible) {
    const float crosshairGap = 6.0F +
        (sample.fire.movementSpreadDegrees * 1.4F) -
        (std::clamp(sample.weapon.adsAlpha, 0.0F, 1.0F) * 1.6F);

    MatchHudState vitals;
    vitals.health = sample.playerHealth.health;
    vitals.maxHealth = sample.playerHealth.maxHealth;
    vitals.eliminated = sample.playerHealth.eliminated;
    vitals.weaponId = sample.weapon.weaponId;
    vitals.weaponName = attachmentSummary.effectiveWeapon.displayName;
    vitals.ammo = sample.weapon.ammoInMagazine;
    vitals.magazineSize = attachmentSummary.effectiveMagazineSize;
    vitals.reloading = sample.weapon.reloading;
    vitals.reloadProgress = sample.weapon.reloadProgress;
    vitals.safeArea = settings.video.menuSafeArea;
    UiCanvas combat;
    combat.beginFrame();
    drawCombatSight(combat, sample.weapon.weaponId, physicalSightWeight, std::max(4.0F, crosshairGap), 12.0F);
    if (!vitals.eliminated) renderHitFeedback(combat, sample.rangeSession, settings);
    drawCombatVitals(combat, vitals);
    if (navigationVisible && !vitals.eliminated && !world.authored && (world.prototype || facility)) {
        drawCombatMap(combat, world, sample.position, sample.view.yawDegrees, vitals.safeArea);
    }
    novacore::render::RenderFrameInfo instruments{};
    combat.appendToRenderFrame(instruments);
    for (auto& rect : instruments.debugRects) {
        rect.x = hudX(layout, rect.x);
        rect.y = hudY(layout, rect.y);
        rect.width *= layout.scale;
        rect.height *= layout.scale;
        frame.debugRects.push_back(rect);
    }
    for (auto& line : instruments.debugLines) {
        line.x0 = hudX(layout, line.x0);
        line.x1 = hudX(layout, line.x1);
        line.y0 = hudY(layout, line.y0);
        line.y1 = hudY(layout, line.y1);
        frame.debugLines.push_back(line);
    }
    for (auto& text : instruments.debugTexts) {
        text.x = hudX(layout, text.x);
        text.y = hudY(layout, text.y);
        text.scale *= layout.textScale;
        frame.debugTexts.push_back(std::move(text));
    }
    if (sample.movementMode == movement::MovementMode::Sliding) {
        addHudText(frame, layout, 604.0F, 406.0F, 1.05F, palette::Accent, "SLIDE");
    } else if (sample.movementMode == movement::MovementMode::WallRunning) {
        addHudText(frame, layout, 595.0F, 406.0F, 1.05F, palette::Accent, "WALL RUN");
    }

    if (world.authored) {
        const float x = layout.safeInsetX, y = layout.safeInsetY;
        appendUiRect(frame, hudRect(layout, x, y, 188, kMapBadgeHeight), {.038F,.049F,.052F,.90F});
        appendUiRect(frame, hudRect(layout, x, y, 3, kMapBadgeHeight), {.76F,.98F,.12F,1});
        const std::string title = world.id == "aurelia-study" ? "AURELIA  /  PARK" : world.id;
        addHudText(frame, layout, x + 10, y + 5,
            UiCanvas::fitTextScale(title, 170.F * layout.scale / layout.textScale, 1.5F), palette::TextPrimary, title);
        addHudText(frame, layout, x + 10, y + 23, 1.08F, palette::TextSecondary, "P Respawn     Esc Pause");
        return;
    }
    if (const auto* prototype = world.prototype) {
        constexpr UiColor glass{0.038F, 0.049F, 0.052F, 0.92F};
        constexpr UiColor iris{0.76F, 0.98F, 0.12F, 1.0F};
        constexpr UiColor silver{0.85F, 0.88F, 0.88F, 1.0F};
        const float x = layout.safeInsetX, y = layout.safeInsetY;
        const auto title = std::string(prototype->title);
        const float space = layout.scale / layout.textScale;
        appendUiRect(frame, hudRect(layout, x + 4, y, 173.0F, 21.0F), glass);
        appendUiRect(frame, hudRect(layout, x, y + 4, 4.0F, 17.0F), glass);
        appendUiRect(frame, hudRect(layout, x + 179, y, 48.0F, 21.0F), glass);
        addHudLine(frame, layout, x, y + 5, x + 5, y, iris);
        addHudLine(frame, layout, x + 5, y, x + 85, y, iris);
        appendUiRect(frame, hudRect(layout, x, y + 23.0F, 227.0F, kMapBadgeHeight - 23.F), glass);
        addHudText(frame, layout, x + 9, y + 4, UiCanvas::fitTextScale(title, 157.0F * space, 1.5F),
                   palette::TextPrimary, title);
        addHudText(frame, layout, x + 184, y + 6, 1.0F, world.night ? iris : palette::Warning,
                   world.night ? "NIGHT" : "DAY");
        addHudText(frame, layout, x + 8, y + 26, UiCanvas::fitTextScale("T Light   P Respawn   Esc Pause", 212.0F * space, 1.0F),
                   silver, "T Light   P Respawn   Esc Pause");

        // The game subtracts a rightward mouse delta from view yaw. Map north
        // faces world +Z, so clockwise bearing runs in the opposite direction.
        constexpr std::array<const char*, 8> winds{"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
        const float bearing = std::isfinite(sample.view.yawDegrees) ? std::remainder(-sample.view.yawDegrees, 360.0F) : 0.0F;
        const int centerTick = static_cast<int>(std::round(bearing / 15.0F));
        appendUiRect(frame, hudRect(layout, 534.0F, y, 212.0F, 19.0F), glass);
        for (int tick = centerTick - 4; tick <= centerTick + 4; ++tick) {
            const float dx = (tick * 15.0F - bearing) * 1.65F;
            if (std::abs(dx) > 99.0F) continue;
            const float px = 640.0F + dx;
            const float height = tick % 3 == 0 ? 5.0F : 3.0F;
            addHudLine(frame, layout, px, y + 18.0F - height, px, y + 18.0F, silver);
            if (tick % 3 == 0) {
                const auto* label = winds[static_cast<std::size_t>((tick / 3 + 8) % 8)];
                const float halfWidth = UiCanvas::measureText(label, 1.0F).width * 0.5F / space;
                addHudText(frame, layout, px - halfWidth, y + 2.0F, 1.0F, silver, label);
            }
        }
        addHudLine(frame, layout, 636.0F, y + 22.0F, 640.0F, y + 18.0F, iris);
        addHudLine(frame, layout, 640.0F, y + 18.0F, 644.0F, y + 22.0F, iris);
        return;
    }
    if (facility) {
        const auto total = dev::totalTargetCount(sample.targetRange);
        const auto remaining = dev::aliveTargetCount(sample.targetRange);
        const float x = layout.safeInsetX;
        const float y = layout.safeInsetY;
        addHudPanel(frame, layout, x, y, 280.0F, kFacilityObjectiveHeight, 3.0F, palette::Accent, true);
        addHudText(frame, layout, x + 14, y + 9, 1.35F, palette::Accent, "HELION  /  FREIGHT DOCK");
        std::string detail = "Entering dock";
        if (total > 0 && remaining == 0) {
            detail = "P  Replay     Esc  Return";
        } else if (remaining > 0) {
            const dev::DevTargetLane* nearest = nullptr;
            float distance = std::numeric_limits<float>::max();
            for (const auto& lane : sample.targetRange.lanes) {
                if (lane.target.eliminated) continue;
                const float meters = novacore::math::length(lane.target.position - sample.position);
                if (meters < distance) {
                    nearest = &lane;
                    distance = meters;
                }
            }
            if (nearest) detail = nearest->displayName + "   " + std::to_string(std::lround(distance)) + " m";
        }
        const std::string objective = total && !remaining ? "Dock secured" :
            "Clear the dock   " + std::to_string(total - remaining) + " / " + std::to_string(total);
        addHudText(frame, layout, x + 14, y + 28, 1.9F, palette::TextPrimary, objective);
        addHudText(frame, layout, x + 14, y + 52, 1.3F, palette::TextSecondary, detail);
        return;
    }
    if (sample.rangeSession.drill.variant == dev::DevRangeDrillVariant::MovementLab) {
        const auto& drill = sample.rangeSession.drill;
        addHudPanel(frame, layout, 416, layout.safeInsetY, 508, kDrillHeight, 10, palette::Success, true);
        addHudText(frame, layout, 434, layout.safeInsetY + 10, 1.15F, palette::TextSecondary,
            "MOVEMENT LAB  /  LEDGE RUN");
        addHudText(frame, layout, 434, layout.safeInsetY + 31, 1.65F, palette::TextPrimary,
            std::string(dev::devRangeCourseInstruction(drill.courseStage)));
        addHudText(frame, layout, 434, layout.safeInsetY + 61, 1.05F, palette::TextSecondary,
            fixedOne(drill.elapsedSeconds) + " s     P  Restart     V  Change drill");
        return;
    }
    addHudPanel(frame, layout, 386.0F, layout.safeInsetY, 508.0F, kDrillHeight, 10.0F, palette::Success, true);
    addHudText(
        frame,
        layout,
        404.0F,
        layout.safeInsetY + 12.0F,
        0.92F,
        palette::TextSecondary,
        "DRILL " + std::string(dev::devRangeDrillVariantName(sample.rangeSession.drill.variant)) +
            " " + std::string(dev::devRangeDrillStatusName(sample.rangeSession.drill.status)));
    addHudMetric(frame, layout, 404.0F, layout.safeInsetY + 33.0F, "TIME", fixedOne(sample.rangeSession.drill.timeRemainingSeconds));
    addHudMetric(frame, layout, 528.0F, layout.safeInsetY + 33.0F, "SCORE", std::to_string(sample.rangeSession.drill.score));
    addHudMetric(frame, layout, 676.0F, layout.safeInsetY + 33.0F, "TTK", secondsOrDash(sample.rangeSession.drill.latestTtkSeconds));
    addHudMetric(frame, layout, 786.0F, layout.safeInsetY + 33.0F, "CTRL", percent(sample.rangeSession.drill.recoilControlScore / 100.0F));
    addHudText(
        frame,
        layout,
        786.0F,
        layout.safeInsetY + 14.0F,
        0.70F,
        palette::TextSecondary,
        std::string(dev::devRangeDrillObjectiveLabel(sample.rangeSession.drill.variant)));
    addHudProgress(
        frame,
        layout,
        {404.0F, layout.safeInsetY + 59.0F, 470.0F, 7.0F},
        dev::devRangeDrillProgress(sample.rangeSession.drill),
        {0.04F, 0.055F, 0.055F, 0.94F},
        sample.rangeSession.drill.status == dev::DevRangeDrillStatus::Complete ? palette::Warning : palette::Success);

    const auto activeLaneIndex = sample.targetRange.lanes.empty()
        ? 0U
        : std::min(sample.targetRange.activeLaneIndex, sample.targetRange.lanes.size() - 1U);
    const auto* activeLaneScore = dev::activeDevRangeLaneScore(sample.rangeSession, activeLaneIndex);
    const auto* activeLane = dev::activeTargetLane(sample.targetRange);
    const auto laneLabel = activeLaneScore != nullptr && !activeLaneScore->laneName.empty()
        ? activeLaneScore->laneName
        : (activeLane != nullptr
            ? activeLane->displayName
            : std::string("NO LANE"));
    const float lanePressure = activeLane != nullptr ? activeLane->pressure01 : 0.0F;
    addHudText(
        frame,
        layout,
        404.0F,
        layout.safeInsetY + 68.0F,
        0.74F,
        palette::TextSecondary,
        "LANE " + laneLabel +
            "  ACC " + (activeLaneScore != nullptr ? percent(dev::devRangeLaneAccuracy(*activeLaneScore)) : "0%") +
            "  BEST " + (activeLaneScore != nullptr ? secondsOrDash(activeLaneScore->bestTtkSeconds) : "--") +
            "  PRESS " + percent(lanePressure) +
            "  LIVE " + std::to_string(dev::aliveTargetCount(sample.targetRange)) + "/" +
            std::to_string(dev::totalTargetCount(sample.targetRange)));

    if (!sample.rangeSession.eventText.empty()) {
        addHudText(frame, layout, 536.0F, 248.0F, 1.70F, palette::Accent, sample.rangeSession.eventText);
    }
    if (sample.rangeSession.targetRespawnSeconds > 0.0F) {
        addHudText(frame, layout, 530.0F, 316.0F, 1.00F, palette::Warning, "RESPAWN " + fixedOne(sample.rangeSession.targetRespawnSeconds));
    }
}

void renderPlaceholderMode(novacore::render::RenderFrameInfo& frame, GameScreen screen) {
    const bool tdm = screen == GameScreen::TeamDeathmatch;
    addHeader(frame, tdm ? "TEAM DEATHMATCH" : "CONTROL", "PLACEHOLDER MODE  -  ESC BACK");
    addPanel(frame, 76.0F, 236.0F, 640.0F, 148.0F, 10.0F, palette::Accent, true);
    addText(frame, 98.0F, 272.0F, 3.0F, palette::TextPrimary, tdm ? "MATCH FLOW NEXT" : "OBJECTIVES NEXT");
    addText(frame, 100.0F, 322.0F, 2.0F, palette::TextSecondary, "SPAWNS TEAMS SCOREBOARD SERVER AUTH");
    addText(frame, 100.0F, 352.0F, 2.0F, palette::Accent, "This screen already uses loading, tab shell, and gamepad menu navigation.");
}

void renderFramePacing(novacore::render::RenderFrameInfo& frame, const HudLayout& layout,
                       const FramePacing& stats, const novacore::render::RenderBackendFrameStats& backend,
                       float x, float y) {
    const auto ink=palette::TextSecondary;
    const auto hot=palette::Warning;
    const auto good=palette::Success;
    addHudPanel(frame,layout,x,y,364.F,100.F,10.F,palette::Accent,true);
    const auto text=[&](float dx,float dy,float size,auto color,std::string value) {
        addHudText(frame,layout,x+dx,y+dy,size,color,std::move(value));
    };
    if (!stats.shown) {
        text(14,14,.91F,ink,"FPS  /  SAMPLING FRAME TIMES");
        return;
    }
    text(14,10,1.14F,stats.mean<=FramePacing::budget?good:hot,std::to_string(std::lround(stats.fps))+" FPS");
    text(14,33,.88F,ink,fixedTwo(stats.mean)+" MS AVG");
    const auto top=y+10.F, bottom=y+46.F;
    const auto level=[&](double ms) {
        return bottom-static_cast<float>(std::min(ms/16.667,1.0))*(bottom-top);
    };
    const auto target=level(FramePacing::budget);
    addHudLine(frame,layout,x+144,target,x+349,target,{.53F,.74F,.8F,.65F});
    // Two pixels per completed interval, newest on the right.
    for (std::size_t i=0;i<std::min<std::size_t>(stats.count,103);++i) {
        const auto ms=stats.recent(i);
        const float u=x+349-2*static_cast<float>(i);
        addHudLine(frame,layout,u,bottom,u,level(ms),ms<=FramePacing::budget?good:hot);
    }
    text(14,55,.75F,ink,"P99 "+fixedTwo(stats.p99)+"   MAX "+fixedTwo(stats.peak)+" MS");
    text(224,55,.75F,stats.late?hot:good,">6.06  "+std::to_string(stats.late)+"/"+std::to_string(stats.shown));
    const auto& g=backend.gpuTimings;
    const auto& c=backend.cpuTimings;
    text(14,77,.75F,ink,"CPU BACKEND "+(c.measured?fixedTwo(c.backendMs):std::string("--"))+" MS");
    text(195,77,.75F,ink,"GPU WORLD "+(g.submittedFrame?fixedTwo(g.worldMs):std::string("--"))+" MS");
}

void renderDebugOverlay(
    novacore::render::RenderFrameInfo& frame,
    const FramePacing& framePacing,
    DebugPage debugPage,
    std::string_view debugPageName,
    std::string_view screenName,
    const dev::DevSandboxSample& sample,
    std::string_view rendererBackend,
    std::string_view vulkanSummary,
    std::size_t queuedAssets,
    const assets::DevAssetBindingSummary& assetSummary,
    const novacore::render::MeshResourceStats& meshStats,
    const novacore::render::RenderBackendFrameStats& backendFrameStats,
    const dev::DevRangeRenderSceneStats& sceneStats,
    const HudLayout& layout) {
    const float x = layout.safeInsetX;
    const float y = layout.safeInsetY;
    renderFramePacing(frame,layout,framePacing,backendFrameStats,x,y+172.F);
    addHudPanel(frame, layout, x, y, 364.0F, 166.0F, 10.0F, palette::Accent, true);
    addHudText(frame, layout, x + 14.0F, y + 13.0F, 1.08F, {0.76F, 0.98F, 0.12F, 1.0F}, "DEBUG " + std::string(debugPageName));
    addHudText(frame, layout, x + 256.0F, y + 13.0F, 0.78F, palette::TextSecondary, "TAB PAGE");
    addHudLine(frame, layout, x + 14.0F, y + 35.0F, x + 346.0F, y + 35.0F, {0.08F, 0.28F, 0.32F, 0.82F});

    switch (debugPage) {
    case DebugPage::Rendering: {
        const auto& s = backendFrameStats;
        const auto& g = s.gpuTimings;
        const auto& c = s.cpuTimings;
        const auto row = [&](int index, std::string label, std::string value) {
            addHudMetric(frame, layout, x+14, y+48+20*static_cast<float>(index), label, value, 332.F);
        };
        const auto ms = [](double t) {
            const auto digits = std::to_string(t);
            return digits.substr(0, digits.find('.') + 3);
        };
        row(0, "WORLD", std::to_string(s.worldRenderWidth) + "x" + std::to_string(s.worldRenderHeight) +
            (s.linearHdrActive ? " HDR" : " SDR") + (s.temporalResolveActive ? " TAA" : "") + (s.gtaoActive ? " GTAO" : ""));
        row(1, "GPU MS", g.submittedFrame ? "W " + ms(g.worldMs) + "  S " + ms(g.shadowMs) +
            "  POST " + ms(g.postMs) + "  UI " + ms(g.uiMs) : "Sampling");
        row(2, "CPU MS", c.measured ? "REC " + ms(c.recordMs) + "  WAIT " + ms(c.fenceWaitMs) +
            "  OUT " + ms(c.presentMs) : "Sampling");
        row(3, "LOD", std::to_string(s.worldMeshVisibility.lodReducedIndices / 3) + " tris saved   " +
            std::to_string(s.completedGpuMeshOcclusionRejects) + " Hi-Z");
        row(4, "TEX", std::to_string(s.residentMaterialImageBytes >> 20) + "/" +
            std::to_string(s.materialImageBudgetBytes >> 20) + " MiB   " +
            std::to_string(s.lastMaterialFallbackDrawCount) + " fallback");
        break;
    }
    case DebugPage::Gameplay:
        addHudMetric(frame, layout, x + 14.0F, y + 48.0F, "SCREEN", std::string(screenName));
        addHudMetric(frame, layout, x + 14.0F, y + 68.0F, "MODE", std::string(movementModeName(sample.movementMode)));
        addHudMetric(frame, layout, x + 14.0F, y + 88.0F, "POS", vec3Summary(sample.position));
        addHudMetric(
            frame,
            layout,
            x + 14.0F,
            y + 108.0F,
            "KCC",
            std::to_string(sample.collision.hitCount) + "h " +
                std::to_string(sample.collision.contacts.size()) + "c " +
                std::string(sample.collision.nearWallRunSurface
                        ? "WallRun"
                        : sample.collision.mantleCandidate
                            ? "Mantle"
                        : sample.collision.onRamp
                            ? "Ramp"
                            : sample.collision.stepped ? "Step" : yesNo(sample.collision.blocked)));
        addHudMetric(
            frame,
            layout,
            x + 14.0F,
            y + 128.0F,
            "JUMP",
            "c " + fixedTwo(sample.coyoteTimeRemaining) +
                " b " + fixedTwo(sample.jumpBufferRemaining) +
                " dj " + fixedTwo(sample.doubleJumpBufferRemaining));
        addHudMetric(
            frame,
            layout,
            x + 190.0F,
            y + 48.0F,
            "WEAPON",
            shortId(sample.weapon.weaponId, 13));
        addHudMetric(
            frame,
            layout,
            x + 190.0F,
            y + 68.0F,
            "AMMO",
            std::to_string(sample.weapon.ammoInMagazine) + " s" + std::to_string(sample.weapon.shotIndex));
        addHudMetric(
            frame,
            layout,
            x + 190.0F,
            y + 88.0F,
            "TECH",
            shortId(std::string(movement::movementTechCueName(movement::dominantMovementTechCue(sample.movementTech))), 12));
        addHudMetric(frame, layout, x + 190.0F, y + 108.0F, "WALL", fixedTwo(sample.wallRunTimeRemaining));
        addHudMetric(
            frame,
            layout,
            x + 190.0F,
            y + 128.0F,
            "SWEEP",
            sample.collision.sweepHit
                ? shortId(sample.collision.sweepPrimitiveId, 8) + " " + fixedTwo(sample.collision.sweepFraction)
                : sample.collision.swept ? contactRoleSummary(sample.collision) : "off");
        break;
    case DebugPage::Network:
        addHudMetric(frame, layout, x + 14.0F, y + 48.0F, "CMD TX", std::to_string(sample.netBridge.sentCommandPackets));
        addHudMetric(frame, layout, x + 14.0F, y + 68.0F, "CMD RX", std::to_string(sample.netBridge.receivedCommandPackets));
        addHudMetric(frame, layout, x + 14.0F, y + 88.0F, "PENDING", std::to_string(sample.network.pendingCommandCount));
        addHudMetric(frame, layout, x + 14.0F, y + 108.0F, "ACK", std::to_string(sample.netBridge.lastAcknowledgedTick));
        addHudMetric(
            frame,
            layout,
            x + 14.0F,
            y + 128.0F,
            "PRED",
            std::to_string(sample.prediction.storedSamples) + "/" +
                std::to_string(sample.prediction.unacknowledgedTickSpan));
        addHudMetric(frame, layout, x + 190.0F, y + 48.0F, "ACK TX", std::to_string(sample.netBridge.sentAckPackets));
        addHudMetric(frame, layout, x + 190.0F, y + 68.0F, "ACK RX", std::to_string(sample.netBridge.receivedAckPackets));
        addHudMetric(frame, layout, x + 190.0F, y + 88.0F, "SCENE", std::to_string(sceneStats.worldBoxCount) + "B " + std::to_string(sceneStats.meshInstanceCount) + "M");
        addHudMetric(frame, layout, x + 190.0F, y + 108.0F, "SKIP", std::to_string(sceneStats.skippedMeshInstanceCount));
        addHudMetric(
            frame,
            layout,
            x + 190.0F,
            y + 128.0F,
            "ERR",
            sample.prediction.hasLatestError
                ? fixedTwo(sample.prediction.latestError.positionErrorMeters) + "m"
                : "--");
        addHudMetric(
            frame,
            layout,
            x + 14.0F,
            y + 148.0F,
            "SNAP",
            std::to_string(sample.snapshots.storedSnapshots) + " n" +
                std::to_string(sample.snapshots.newestServerTick));
        break;
    case DebugPage::Assets:
        addHudMetric(frame, layout, x + 14.0F, y + 48.0F, "RENDER", std::string(rendererBackend));
        addHudMetric(frame, layout, x + 14.0F, y + 68.0F, "VULKAN", shortId(std::string(vulkanSummary), 20));
        addHudMetric(frame, layout, x + 14.0F, y + 88.0F, "SWAP", std::to_string(backendFrameStats.swapchainWidth) + "x" + std::to_string(backendFrameStats.swapchainHeight));
        addHudMetric(frame, layout, x + 14.0F, y + 108.0F, "FRAME", std::to_string(backendFrameStats.submittedFrames));
        addHudMetric(frame, layout, x + 190.0F, y + 48.0F, "MESH CPU", std::to_string(meshStats.registeredResources) + "/" + std::to_string(assetSummary.requiredAssetCount));
        addHudMetric(frame, layout, x + 190.0F, y + 68.0F, "GPU", std::to_string(meshStats.residentResources) + "r " + std::to_string(meshStats.pendingUploadResources) + "p");
        addHudMetric(
            frame,
            layout,
            x + 190.0F,
            y + 88.0F,
            "DRAW",
            std::to_string(backendFrameStats.lastSkyDrawCount) + "S " +
                std::to_string(backendFrameStats.lastWorldBoxCount) + "B " +
                std::to_string(backendFrameStats.lastWorldMeshCount) + "M");
        addHudMetric(frame, layout, x + 190.0F, y + 108.0F, "UI", std::to_string(backendFrameStats.lastUiRectCount) + "R " + std::to_string(backendFrameStats.lastUiTextCount) + "T");
        addHudMetric(
            frame,
            layout,
            x + 190.0F,
            y + 128.0F,
            "MAT",
            std::to_string(sceneStats.materialFallbackProfileCount) + "f " +
                std::to_string(sceneStats.activeLanePressurePrimitiveCount) + "p");
        addHudMetric(
            frame,
            layout,
            x + 14.0F,
            y + 128.0F,
            "QUEUE",
            std::to_string(meshStats.uploadQueueLength + queuedAssets) + " q " +
                std::to_string(meshStats.gpuUploadSuccessCount) + "/" +
                std::to_string(meshStats.gpuUploadAttemptCount) + " up");
        break;
    }
}
