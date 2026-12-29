# Phase 5 UI integration history

## Integration candidate, 2026-10-19

The current headless game runtime candidate is
`7d6b9a57a3091bfb014d455b2aec4811d482e8d4` on
`recovery/phase5-armed-material-preview`; both engine pins use
`383505fbf283c14ded424dc7a1d6c1be47ee09e9` (engine Draft #26). It combines
the sensor/material/impact fixture, opt-in material textures, actual-view GGX
direct lighting and native shape queries with the existing UI/shadow stack.
It adds #36's distinct M4 Armed Idle and explicit developer Walk/Run compositions.
The complete212-step Release game builds; all48 non-GPU suites pass in131.64s.
Combined Ready/material/shadow/props smoke exits0 with one pose owner and correct
zero GPU readiness counters on null. #35 has all six hosted jobs green; #36 has
both standalone compilers green. New combined consumer hosted CI follows.
The earlier sensor unfiltered test invocation remains recorded as48/54, exit1:
its six explicit GPU suites fail under null and are not graphics acceptance.

The separately frozen Vulkan runtime remains `c04c78b` / engine `cca45a41` (#33/#19),
with unchanged build/content hashes. Its freshly authorized actual Ready review
**failed** weapon/grip framing; [original images](../recovery/visual/phase5/README.md)
record that result. Automation is paused while the user inspects its window.
Do not use that pose as an accepted menu-character presentation. Earlier
checkpoints below remain historical; no Phase5 visual acceptance has occurred.

The actual new quality API is `RenderFrameInfo::directionalShadows`, configured
through `DevRenderTuning` and `configs/render/dev_range_render.json`. It provides
enabled, resolution, distance and bias values. It is currently a developer
config/CLI preview, not a persisted interactive GameSettings menu. Local FPS submissions have explicit
per-instance shadow exclusions; shared world resources remain eligible.

R3 adds `RenderFrameInfo::materialTexturesEnabled` (default false), optional
`material_textures.enabled` in the existing render config and `--material-textures`.
Only gameplay World mesh submissions are eligible; legacy ViewModel and greybox
RenderBox surfaces do not gain maps. Actual embedded base-color/normal/MR/emissive
sources and UV1 survive subset/skinning copies. Unsupported alpha/UV-transform
materials use explicit factor fallback. `RenderBackendFrameStats` exposes actual
readiness, texture/fallback draw counts, resident images/bytes, budget/rejections.
These are real developer-preview contracts, not persisted quality menu controls.
The 48 CPU tests and27 SPIR-V checks do not establish texture appearance or cost.

`--physics-props` is a local Dev Range fixture, not replicated match state or a
new source of authoritative damage/ammo. The existing gameplay state APIs below
retain ownership. R3 texture/sampler descriptors are implemented and remain
separate from UI atlas descriptors, slot fences and final overlay order. No
offscreen character/weapon preview or backdrop blur is promised by this change.

Nemisis #28 introduced the RmlUi 6.1 / FreeType 2.13.3 foundation.

## Existing game-owned read APIs

Use these existing typed values at GameApp's current menu/HUD composition point;
do not read ECS or advance simulation from an RmlUi document/controller.

| UI need | Actual source / contract |
| --- | --- |
| Weapon name/class/base stats | activeAttachmentBuild_.effectiveWeapon, WeaponDefinition in weapons/WeaponTypes.hpp |
| Ammo, ADS, reload | DevSandbox::latestSample().weapon; WeaponRuntimeState::ammoInMagazine, adsAlpha, reloading, reloadProgress, reloadTimeRemaining |
| Health | latestSample().playerHealth; the same fixed-tick sample as ammo, not a new UI health owner |
| Movement | latestSample().movementMode, velocity, movementTech and tick |
| Loadout | WeaponLoadout and AttachmentRegistry in weapons/WeaponAttachments.hpp; buildWeaponWithAttachments is the existing effective-stat calculation |
| Settings | GameSettings in settings/GameSettings.hpp, existing adjustment functions and UserSettingsPersistence |
| Menu navigation | GameMenu::screen/tab/gameplayActive, showMainMenu/showDevRange/showLoadingScreen; UiShowcase returns ShowcaseAction for GameApp to apply |
| Available render settings | DevRenderTuning sky/lighting/FOV/near/far plus showWorldDebugLines; no invented quality setting may appear functional |
| Weapon/character IDs | GameAssetCatalog, DevAssetBindings::meshCatalog and existing mounts; Project character is chr_project_male1 |

`GameApp::onFrame` already passes these values to GameMenu::appendRenderCommands.
An RmlUi HUD/controller can receive immutable copies/const views at that same
composition point. Keep the fixed-tick sample tick with the HUD values. Mutations
must return validated user actions to GameApp and existing settings/loadout
functions. Never start another ammo/reload timer or persist showcase specimen
controls as real settings.

Preview selection can reuse catalog IDs. There is currently NO isolated 3D
preview render-target API. Request that small engine capability before adding a
weapon/character preview; do not construct a second device/swapchain or feed
preview transforms into the authoritative character.

## Renderer boundary to preserve

`RenderFrameInfo::ui` contains the ordered public UiDrawData packet. Positions
and clips share its width/height pixel space. Texture sources are immutable
premultiplied RGBA8 and kept alive with shared_ptr until all referencing slots
retire. NovaCore owns Vulkan objects, buffers, images, descriptors and samplers.

The engine prepares UI only after the current frame fence, then records it after
world/viewmodel and legacy overlays in the existing render pass. Resize follows
the existing idle/recreate boundary. R2 uses separate shadow layouts/resources;
it must preserve the UI's private pipeline layout and final overlay order.
The current first-use atlas upload waits for the graphics queue. This is an
explicit cost to measure, not an asynchronous streaming implementation.

Available UI effects include geometry, atlas text, vertex gradients and font
glow. Image-file loading, offscreen layers, stencil masks, advanced filters and
true backdrop blur are not supplied by the current bridge. Request capabilities
before depending on them; retain honest fallbacks. Native CPU layout tests at
720p/1080p/1440p do not establish visual resize/GPU acceptance.

## Phase 5 art direction

- Give navigation, content and HUD distinct silhouettes: angled/chamfered panels,
  restrained hexagonal details, asymmetry, layered borders and vector contours.
- Separate glass, metal and carbon surfaces with edge light, subtle texture and
  controlled depth. Avoid making every panel the same translucent rounded card.
- Add subtle menu parallax/animated gradients and layered entrances; use real
  character/weapon backgrounds only when their presentation is stable. Keep
  target visibility and text contrast; support reduced motion.
- Animate navigation, hover/selection and HUD value changes with clear hierarchy.
  Avoid constant competing glows or unbounded effects.
