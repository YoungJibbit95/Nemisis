# Nemisis UI design system

<p align="center"><img src="../branding/documentation.svg" alt="Project Nemisis technical documentation" width="1040"></p>

<sub>[Repository home](../../README.md) · [Documentation](../)</sub>

## UI-0 technology decision

Use **RmlUi 6.1 + FreeType 2.13.3**, both pinned to immutable revisions in
`cmake/RmlUi.cmake`. Use Space Grotesk Regular/Bold (one family, OFL 1.1).
Notices and upstream licenses ship in `assets/ui/`. The fonts are unmodified.

| Criterion | RmlUi + NovaCore adapter | Existing UiCanvas |
| --- | --- | --- |
| Layout / animation | Existing RCSS layout, flex, transitions, dp scaling | Handwritten fixed 1280x720 layout and widget animation would expand game code |
| Fonts | FreeType rasterization, glyph advances, kerning, UTF-8 | Current measureText counts fixed bitmap cells; replacement required |
| Input | Native controls, hit testing, Tab focus, modal documents | Existing GameMenu actions/controller supported; keep during migration |
| Vulkan / SDL3 | Public CPU draw packet; engine owns all Vulkan objects | Current debug rectangles, lines and bitmap cells |
| Effects | Native rounded borders, vertex gradients, font glow; advanced effects need additional backend capabilities | All advanced effects need new primitives |
| Dependencies | RmlUi MIT; FreeType FTL; one OFL font family | Smaller initial dependency graph, larger maintenance surface |
| Cost / risk | Separate small engine integration; cached atlas textures and per-frame buffers | Would require a bespoke text/widget/layout framework |

Upstream references: [RmlUi](https://github.com/mikke89/RmlUi/tree/6.1),
[render interface](https://mikke89.github.io/RmlUiDoc/pages/cpp_manual/interfaces/render.html),
[Space Grotesk and license](https://github.com/floriankarsten/space-grotesk),
[FreeType license](https://freetype.org/license.html).

This spike intentionally implements the basic RmlUi render interface. No RmlUi
sample Vulkan backend, independent device/swapchain or SDL renderer is used.
Native linear vertex gradients and font-atlas glow work on that interface.
Filters, backdrop blur, arbitrary gradient shaders, offscreen layers, stencil
clip masks remain open. The adapter can load local uncompressed TGA images.
The visible panel explicitly labels the transparent blur fallback. Avoid RCSS
box-shadow/filter/mask/opacity layers that require unsupported optional methods.
Rounded panel geometry works; scroll clipping is rectangular.

## Existing UI audit

- GameMenu owns screen/tab/selection/loading state. GameApp retains settings,
  loadout, persistence and game transitions; UiCanvas owns frame commands only.
- Window polls SDL once into InputSnapshot. InputActionMap adds edges/device
  information. RmlUi consumes these snapshots/actions, not SDL events directly.
- Current menu/HUD coordinates and pointer mapping are 1280x720. UiCanvas appends
  debug primitives to RenderFrameInfo. NovaCore draws rectangles, then text,
  then lines, which cannot preserve arbitrary widget painter ordering.
- The new `RenderFrameInfo::ui` keeps RmlUi painter order in one ordered draw list
  after legacy overlays, inside the existing Vulkan render pass.
- Existing UiCanvas uses a 5x7 bitmap font and fixed character width. It remains
  a legacy bridge for unconverted screens, never the showcase typography path.
- New layout uses actual drawable size plus dp ratio based on 720p, FreeType
  metrics and flex panels. Pointer coordinates share Window's current size
  space; the backend converts scissors to swapchain pixels. Mixed-DPI/monitor
  transitions still need separate hardware acceptance.
- Mouse capture stays with GameApp's existing gameplay transition. Showcase
  runs over MainMenu, so fixed-tick gameplay and gameplay edge capture remain
  inactive. Launch Dev Range closes the document before capture is restored.
- Settings and loadouts retain their current GameSettings,
  UserSettingsPersistence, WeaponLoadout and AttachmentRegistry owners. Showcase
  controls are explicitly local specimens and never persist pretend settings.
- Existing UI canvas/menu and settings/loadout tests remain unchanged. The new
  native tests additionally exercise the actual RmlUi document and input path.

## Tokens and components

`assets/ui/theme.rcss` is the shared theme source. Palette: background #080F17,
surface #101C2A, elevated #192A38, cyan #16D9EB, blue #4D7DFF, highlight #8CF7FF,
text #F1F7FA, secondary text #93A7B8, success #35E3A1, warning #FFB65C,
danger #FF5B72. All geometry/font sizes use dp; regular/bold are real font faces.

Buttons: primary, secondary, ghost, navigation; normal/hover/focus/pressed/
selected/disabled. RmlUi button tags are registered as native input button
controls to preserve disabled and focus semantics. Controls: checkbox/toggle,
range slider, dropdown, radio group, tabs, cards, progress specimen, modal,
notification and keyboard hints. Settings changes are local previews. Focus
and hover transitions last 100–150 ms. Reduced Motion removes movement and
transitions immediately. No animation queue or continuous idle animation.

## Gameplay HUD safe area

Open Settings in the main menu and select **HUD safe area** in the Combat
Interface column. Drag the slider or adjust it one percentage point at a time
with Left/Right or the D-pad. At 80% the HUD sits farther inside the picture.
At 100% it uses the widest placement. The HUD preview shows the corner guides
and health and ammunition anchors as the value changes. **HUD scale** remains
the separate control for text size.

The range and hosted-match HUDs read the same `video.menu_safe_area` value.
The existing profile saves it in `configs/user/nemisis_user.json`. To inspect
placement in play, return to Play and enter the firing range after adjusting
the slider. Launch `nemisis_game --menu` to open the frontend directly.

[Before calibration](evidence/hud-safe-area-before.png) ·
[80% safe area](evidence/hud-safe-area-after.png) ·
[100% safe area](evidence/hud-safe-area-wide.png)

All three images show frame 10 of the native 1280×720 Vulkan menu-flow smoke on
an RTX 3070 Ti. The first uses Nemisis `9de295e67033f24cfb267b772318d7aee22d40c5`.
The other two use `ae625ccdec6e202b292f111884b04baedd231e7f`. All three use
NovaCore `6b00d0579eac518190238fe461173fab470be5e5`. The two comparison
runs read an isolated profile with `video.menu_safe_area` set to `0.80`. The
wide example reads `1.00`.

To repeat the capture on Windows, set `$game` to the absolute path of the
Release executable built with SDL3 and Vulkan. Run the following in the game
source root. The temporary directory owns the profile, framebuffer and log.

```powershell
$run = New-Item -ItemType Directory -Path (Join-Path $env:TEMP ([guid]::NewGuid()))
Copy-Item configs -Destination $run -Recurse
New-Item -ItemType Junction -Path "$run/assets" -Target (Resolve-Path assets) | Out-Null
New-Item -ItemType Directory -Path "$run/configs/user" -Force | Out-Null
'{"video":{"menu_safe_area":0.80}}' | Set-Content -Encoding ascii "$run/configs/user/nemisis_user.json"
$env:NOVACORE_CAPTURE_BGRA = "$run/settings.bgra"
$env:NOVACORE_CAPTURE_FRAMES = "12"
py -3 -B tools/run_background_test.py --cwd "$run" --log "$run/menu.log" --audit "$run/desktop.json" -- "$game" --game --menu-flow-smoke-test
Remove-Item Env:NOVACORE_CAPTURE_BGRA, Env:NOVACORE_CAPTURE_FRAMES
ffmpeg -v error -f rawvideo -pixel_format bgra -video_size 1280x720 -i "$run/settings.bgra" -vf 'select=eq(n\,10)' -frames:v 1 "$run/settings.png"
```

### Gallery selection and keyboard focus

From the repository root, launch the Vulkan build of `nemisis_game` with
`--ui-showcase --ui-size=1280x720`. The cyan stripe identifies the selected
gallery tab. The light border identifies the focused button. Press Tab to
move focus, then activate a gallery tab with Enter. On Components, toggle
Reduce motion and check that its status changes between Standard and Reduced.
Run `nemisis_ui_showcase_tests` from the same directory to exercise pointer,
keyboard, controller, modal and dropdown behavior against these assets.

These 1280 × 720 images show the third Vulkan frame on an RTX 3070 Ti using
the same CLion Debug executable. The visible Components page submitted 80 UI
draws before the asset change and 71 afterward. [Before](evidence/gallery-controls-before-720p.png)
· [After](evidence/gallery-controls-after-720p.png).

### Operator portrait in Input lab

Open **Input lab → Show portrait** to display the same 320 × 320 project artwork
used by the game menu. Hide and reopen it using the focused button. Components
keeps its existing draw list. [720p Vulkan capture](evidence/gallery-operator-portrait-720p.png)

The RmlUi image resolves relative to its document inside the configured UI
asset root. Opening the preview prepares its intrinsic dimensions before draw.
The shared menu decoder accepts left-to-right, uncompressed 24- or 32-bit TGA
up to 4096 × 4096, checks the pixel payload, handles both vertical origins and
converts BGR(A) to premultiplied RGBA8. An unavailable image displays a local
status message. Paths that leave the UI root, including symbolic links, are
rejected.

At 1280 × 720, the native Vulkan test recorded 71 UI draws on Components
and zero decoded file bytes before opening the portrait. The first open
retained 409,600 CPU image bytes. Eight open/close cycles reused the same
texture. Closing removes its draw command. RmlUi retains the image until
texture release, and existing submitted packets retain shared ownership.
Glyph atlas storage is reported separately. These byte counts cover bridge
CPU storage. GPU allocation, upload latency and total process memory require
separate measurements.

## Renderer ownership and cost

The game sends premultiplied RGBA8 atlas sources and indexed, transformed
vertices through a dependency-light public NovaCore packet. The engine owns
buffers, images, views, descriptors, sampler and pipeline. Buffers are reused
per in-flight slot and updated only after that slot's fence. Each slot retains
texture sources until completion. Expired textures are retired only after all
slot references disappear. Swapchain recreation waits for device idle and
rebuilds the adapter with the new render pass. No raw Vulkan API leaks to game.

New atlas textures use an immediate upload on the engine's existing graphics
queue and wait for that queue. This is a deliberate spike limitation, not a
performance improvement claim. Optimize only after measuring actual hitches.
Packets reject invalid texture sizes, indices, non-finite vertices and clips.
CPU update/layout, draw extraction, draw count, vertex count and atlas bytes are
available from UiShowcase::stats and logged when the showcase closes. GPU pass
time, dedicated layout time and long-session memory measurements remain open.

## Reproduce

Use the exact engine adapter revision recorded in UI_ROADMAP.md; the ordinary
game pin stays unchanged until the separate engine PR is reviewed.

```powershell
cmake -S . -B build/ui-preview -G Ninja -DCMAKE_BUILD_TYPE=Release `
  -DNOVACORE_ENGINE_ROOT=../Novacore-Engine -DNEMISIS_ENABLE_RMLUI=ON `
  -DNOVACORE_ENABLE_SDL3=ON -DNOVACORE_ENABLE_VULKAN=ON
cmake --build build/ui-preview --parallel 2
ctest --test-dir build/ui-preview -R nemisis_ui_showcase --output-on-failure
.\build\ui-preview\nemisis_game.exe --ui-showcase
```

Run from the repository root when runtime copying is disabled. Standard runtime
staging copies the UI/font/license tree beside the executable. An SDK with glslc
and SDL3 are required for graphics. `--ui-showcase` rejects a null/SDL renderer;
`--ui-showcase --smoke-test` is a bounded five-frame live Vulkan launch.

Acceptance: inspect Components, Typography and Input lab; hover/focus/press;
drag/adjust slider; checkbox/dropdown/radio; modal focus trap and Escape/B;
launch Dev Range and return with Escape; normal close. Inspect 1280x720,
1920x1080, 2560x1440, 3440x1440 and 3840x2160. The Vulkan smoke checks the
draw count and swapchain extent reported together at shutdown.
