# 🎮 Playtest-Labor · Teil 2

[Gemeinsame Integration](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/README.md) · [NovaCore Engine](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/README.md) · [Nemisis](../README.md) · [NovaCore Studio](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/README.md)

Nexus-Export vom 12. Dezember 2026 · [Aktueller Abgleich](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/README.md)

Datierte Messwerte und Fortschrittsanzeigen gelten für den jeweiligen Quellstand. Die verlinkten Aufgaben enthalten die Voraussetzungen und Abnahmekriterien.

<!-- Nexus note cea8be7a-8033-54e1-83e7-bf1791d12755 · 2026-12-07T09:36:04.950Z -->

[Teil 1](Abnahme.md) · **Teil 2**

- [🧪 STU · QA, Regressionen und Production Gates · Nemisis](#kapitel-19)

<a name="kapitel-19"></a>

## 🧪 STU · QA, Regressionen und Production Gates · Nemisis

**36 neue geplante Tests, nicht ausgeführt.** STU-T01–36 sind Planungs-IDs. Native CI, Headless, Software-Vulkan, physische GPU und Owner-Abnahme bleiben getrennt.

- **Neue Regressionstests** · 36
- **Neue Production Gates** · 8
- **Neu ausgeführte Studio-/Hardware-Tests** · 0

### 📌 Vorhandene Evidenz

[Native CI 04.12.2026](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905858/job/145109749214): sechs vorherige Schritte erfolgreich, Construction **x11 not available** vor Readiness, Workspace nicht erreicht. [Headless Engine 22/22](https://github.com/YoungJibbit95/Novacore-Engine/actions/runs/47498348281) und [Game 59/59 Ubuntu/Windows](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905805) sind historische Nachweise, nicht neu ausgeführt. Optionale ImGui UI-/pose-tests nur bei entsprechendem Build; keine Behauptung, diese seien in Headless-Läufen enthalten.

- **CPU contracts** · novacore_world_editor_cpu/help/input/assets; optional studio_ui, --pose-test
- **Smoke** · --studio-smoke / --vulkan-smoke, real backend und matching submitted extent
- **Full** · CPU + AuthoredWorld KCC + Game Vulkan
- **Native** · Linux X11/Xvfb + lavapipe: automatisierte Interaction Suites
- **Physical / Owner** · Windows/Linux, echte GPU/Device/HiDPI und Designer-/Walking-Abnahme offen

### Regressionstest-Matrix

| Test-ID | Szenario | Abnahmekriterium |
| --- | --- | --- |
| STU-T01 | Native SDL Startup | Original CI-Umgebung und lokales natives Fenster mit dokumentiertem Driver; verfügbare Window und Backend nachweisen. |
| STU-T02 | Native Vulkan Startup | Echter vulkan-world Backend, swapchain, extent, mindestens 3 submissions, actual UI/scene draws, keine pipeline failures. |
| STU-T03 | Xvfb Lifecycle | Alle acht Native Suites isoliert starten; DISPLAY/Xauthority/SDL driver/ICD, Exit/Timeout und report.json vollständig. |
| STU-T04 | Engine-/Game-Pin-Mismatch | Main und exakten Game/UI-Pin vergleichen; schema-/build mismatch sichtbar, keine stille Substitution. |
| STU-T05 | World Schema Compatibility | Schema 1–3 und Main Schema 4 in unterstütztem Consumer, save/reopen/check-map/Collision; unsupported ablehnen. |
| STU-T06 | Multi-Document Dirty State | Map clean/Grip dirty, mehrere dirty Docs, Close/Open/Projectwechsel und catalog reload; Save/Discard/Cancel explizit. |
| STU-T07 | External Source Change | Nach Laden Source extern ändern, Save verweigert ohne explizite Konfliktauflösung; Save Copy erhält beide Revisionen. |
| STU-T08 | Safe Save Failure | Read-only, write/rename fault, unerreichbarer Pfad; alte gültige Datei und Working Revision bleiben erhalten. |
| STU-T09 | Document Recovery | Separaten Autosave-Kandidaten nach unterbrochenem Prozess identifizieren, validieren und ausdrücklich wiederherstellen. |
| STU-T10 | Transaction Undo/Redo | Room batch, multi-property, slider/gizmo/graph; exakt ein Edit und korrektes rollback/redo samt IDs und schema. |
| STU-T11 | History Memory Budget | Große Payloads und 128 kleine Edits, Budgetgrenze und redo branch; kein stiller Teilcommit. |
| STU-T12 | Multi-Object Editing | Kompatible gemeinsame Felder, Mixed Value und stable ordered selection; invalide Kombination atomar abweisen. |
| STU-T13 | Invalid Property Value | NaN/Inf, trailing chars, out of range, stale field/asset/schema; Draft erhalten, kein invalid commit. |
| STU-T14 | Workspace Isolation | World Save in Content/Diagnostics blockieren, dirty state erhalten, gesture und preview jobs bei Switch absichern. |
| STU-T15 | Input Focus Loss | Focus/Alt-Tab, Popup, Escape, held mouse/keys, relative capture; Gesture kontrolliert beenden. |
| STU-T16 | Input Queue Overflow | 2048er Overflow mit motion/text/release, no mutation, input resync und fresh gesture; keine unkontrollierte Session-Aufgabe. |
| STU-T17 | Dock Resize | Umzug/Resize zwischen Frames; Picking nur gegen tatsächlich gezeigte Region/Camera revision, kein stale hit. |
| STU-T18 | HiDPI / Monitor Change | 100/125/150/200% DPI, 960×540 bis 4K/ultrawide, echte Auswahl, Font, clipping und physische Monitorwechsel. |
| STU-T19 | Layout Migration | Persönliche .ini laden, fehlende Panels und schema migration/reset; Document bytes unverändert. |
| STU-T20 | UI Geometry Limits | 1 Mio/3 Mio/10k Grenzen, invalid index, NaN, callback, unknown texture und fractional scissor; sichere Ablehnung. |
| STU-T21 | UI Texture Upload | Cold vs. warm texture upload, actual queue wait und descriptor budget; warm editing ohne ungeplanten globalen wait. |
| STU-T22 | Preview Cancellation | A→B→A, cancel, close und project change; altes Job Result wird nicht veröffentlicht. |
| STU-T23 | Preview Reimport | Gleiche Asset ID mit neuer ContentRevision; neue Preview, gültiger last-known-good state bei Fehler. |
| STU-T24 | Preview Resource Lifetime | Repeated open/suspend/resume/close, resize, offscreen and GPU fence completion; keine premature frees. |
| STU-T25 | Asset Browser Scaling | 171/1k/10k/20k Records, filter/cache/clipper, thumbnail budgets, dependency view und warm resource update messen. |
| STU-T26 | Rig Profile Roundtrip | Grip/Socket/clip/offset ändern, save/reopen, tatsächliches Nemisis Item/Rig auf identischer revision vergleichen. |
| STU-T27 | Pose Editing | Working pose vs. persistent asset unterscheiden; cancel/bind reset/imported bytes erhalten; CPU/GPU pose parity. |
| STU-T28 | Animation Graph | Typed graph, invalid edge/cycle nach fachlichem Vertrag, compile, save/reopen und ANM runtime actual output. |
| STU-T29 | Material Instance | Persistente PBR-Parameter und Asset References im echten Shader und Nemisis Consumer; kein preview-only Wert als gespeichert. |
| STU-T30 | Shader Compile Failure | Invalid source/ports/bindings/variant pressure; keine ungültige Pipeline publizieren, letzte gültige weiterhin rendern. |
| STU-T31 | Gameplay Authoring | Character/Ability Component dependencies prüfen, gemeinsamer Motor/GPL simulation, Save/Reopen und Server-Manifest. |
| STU-T32 | UI Document Preview | RML/RCSS und tatsächliche Action/Settings-Bindings mit RmlUi, focus/input/resolution/reduced-motion; game roundtrip. |
| STU-T33 | Audio Event Authoring | Sound/Surface/Bus/Spatial Profile in gemeinsamer AUD Runtime, actual event und device/preview roundtrip. |
| STU-T34 | Playtest Process Lifecycle | Saved/preview snapshot, invalid manifest, stop/exit/detach, failure/timeout und ownership/cleanup prüfen. |
| STU-T35 | Multiplayer Playtest | Lokale Host + zwei Clients, isolierte paths/ports, manifest identity, join/cancel/reconnect und teardown mit NET/SRV. |
| STU-T36 | Studio Production Soak | Wiederholte Projekt/Workspace/Previewwechsel, native UI/Hardware/Owner, memory/resource/process stability und source hashes. |

---

### STU-G01 · Native Startup & Compatibility

**Tests:** STU-T01–05. Exakte Pins, 8/8 native Schritte, real SDL/Vulkan; physische Gates separat.

- [ ] Exakte Revision, Fixture und Testumgebung festgehalten
- [ ] Vorgesehene Prüfungen tatsächlich ausgeführt und Resultate archiviert
- [ ] Fehler-/Skip-/Capability-Grenzen separat dokumentiert
- [ ] Consumer- beziehungsweise Owner-Abnahme nachgewiesen

---

### STU-G02 · Document Reliability

**Tests:** STU-T06–13. Map/Grip Dirty, source conflict, recovery, bounded history, transactions ohne Teilcommit.

- [ ] Exakte Revision, Fixture und Testumgebung festgehalten
- [ ] Vorgesehene Prüfungen tatsächlich ausgeführt und Resultate archiviert
- [ ] Fehler-/Skip-/Capability-Grenzen separat dokumentiert
- [ ] Consumer- beziehungsweise Owner-Abnahme nachgewiesen

---

### STU-G03 · Native UI & Input

**Tests:** STU-T14–19. Fokus, Overflow, Docking, DPI, layout, echte Pointer/Keyboard/Gesture-Interaktion.

- [ ] Exakte Revision, Fixture und Testumgebung festgehalten
- [ ] Vorgesehene Prüfungen tatsächlich ausgeführt und Resultate archiviert
- [ ] Fehler-/Skip-/Capability-Grenzen separat dokumentiert
- [ ] Consumer- beziehungsweise Owner-Abnahme nachgewiesen

---

### STU-G04 · Renderer, Preview & Content

**Tests:** STU-T20–25. Geometry/texture validation, async upload, cancellation, correct revisions und memory/fence lifecycle.

- [ ] Exakte Revision, Fixture und Testumgebung festgehalten
- [ ] Vorgesehene Prüfungen tatsächlich ausgeführt und Resultate archiviert
- [ ] Fehler-/Skip-/Capability-Grenzen separat dokumentiert
- [ ] Consumer- beziehungsweise Owner-Abnahme nachgewiesen

---

### STU-G05 · World & Character

**Tests:** STU-T05,10–13,26–27,31. Frontier/Nysa working copies und Character/First Person gegen tatsächliche Runtime; vorhandene WLD/ANM/MOV/GPL-Gates.

- [ ] Exakte Revision, Fixture und Testumgebung festgehalten
- [ ] Vorgesehene Prüfungen tatsächlich ausgeführt und Resultate archiviert
- [ ] Fehler-/Skip-/Capability-Grenzen separat dokumentiert
- [ ] Consumer- beziehungsweise Owner-Abnahme nachgewiesen

---

### STU-G06 · Graph / Material / UI / Audio

**Tests:** STU-T28–33. Je freigegebenem Typ Save/Reopen/Cook/Actual Consumer; optionale Research-Kandidaten nicht als fertig behandeln.

- [ ] Exakte Revision, Fixture und Testumgebung festgehalten
- [ ] Vorgesehene Prüfungen tatsächlich ausgeführt und Resultate archiviert
- [ ] Fehler-/Skip-/Capability-Grenzen separat dokumentiert
- [ ] Consumer- beziehungsweise Owner-Abnahme nachgewiesen

↳ [NEM · P1 · STU-09 · STU-P08d · Einen realen Nemisis-Screen über vorhandenen RmlUi-Consumer migrieren](../tasks/STU.md#nem-e9266f5d)
STU-T32: tatsächlicher Game-Screen konsumiert gültige UI-Daten; historische Gallery-Werte kein Produktionsnachweis.

---

### STU-G07 · Project, Laboratories & Playtests

**Tests:** STU-T34–35. Exakte Sessions, safe preview snapshot, source protection, local host/2 clients, trace namespaces.

- [ ] Exakte Revision, Fixture und Testumgebung festgehalten
- [ ] Vorgesehene Prüfungen tatsächlich ausgeführt und Resultate archiviert
- [ ] Fehler-/Skip-/Capability-Grenzen separat dokumentiert
- [ ] Consumer- beziehungsweise Owner-Abnahme nachgewiesen

↳ [NEM · P0 · STU-11 · STU-P02g · Game Playtest Admission mit Build-/World-/Manifest-Handshake absichern](../tasks/STU.md#nem-9704e6a4)
STU-T04–05, T34–35: Start einer gültigen Datei allein reicht nicht; echte geladene Revision wird belegt.

↳ [NEM · P1 · STU-11 · STU-P09c · Mehrprozess-Playtest mit isolierten Profiles und echten Match-Identitäten bereitstellen](../tasks/STU.md#nem-9e4fa61b)
STU-T34–35: echte Prozessgruppen und gemeinsame Manifest-Identitäten, keine zweite Netzwerkruntime.

---

### STU-G08 · Production & Owner

**Tests:** STU-T36. Physical Windows/Linux, DPI/interaction, profile/memory/soak, manuelle Designer-Workflows und freigegebener Umfang.

- [ ] Exakte Revision, Fixture und Testumgebung festgehalten
- [ ] Vorgesehene Prüfungen tatsächlich ausgeführt und Resultate archiviert
- [ ] Fehler-/Skip-/Capability-Grenzen separat dokumentiert
- [ ] Consumer- beziehungsweise Owner-Abnahme nachgewiesen

### ⚡ Benchmark- und Soak-Matrix

- **World Objects** · 17, 100, 1.000, 10.000, 50.000 synthetisch
- **Asset Catalog** · 171, 1.000, 10.000, 20.000
- **Graph nodes** · 50, 250, 1.000, 5.000 synthetisch
- **Views** · 1, 2, 4 (spätere Evaluation)
- **Resolution / DPI** · 960×540 bis 4K und Ultrawide, 100/125/150/200 Prozent
- **Lifecycle** · Cold/warm, cancel/reimport, resize/minimize, workspace/project switch, close/stop/detach
- **Hardware** · Windows/Linux, definierte CPU/GPU/Driver/Display; physische Owner-Abnahme getrennt

Vorgeschlagene Zielbudgets: interaktives Studio zunächst 60 FPS; UI Build + Conversion CPU P99 ≤1,0 ms; unveränderte World Resource Update P99 ≤0,25 ms; Import außerhalb UI Hot Path; kein ungeplanter blocking GPU upload im vereinbarten Warm Path; null ungültige publizierte Document Revisionen; begrenzte History/Preview memory. Noch keine Messung. 165 FPS Game = 6,06 ms; keine Übertragung historischer Gallery-Werte auf Studio/Spiel. Capture CPU/GPU/critical path, startup/cold/warm, input latency, resource memory, queue waits, source hashes und soak.

### 🔗 Quellen und Keywords · STU

Fachanalyse 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · beide Game/UI-Pins `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Dokumentation 07.12.2026.

[`tools/world_editor/CMakeLists.txt`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/CMakeLists.txt) · [`tools/world_editor/app/EditorApplication.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/app/EditorApplication.cpp) · [`tools/world_editor/document/EditorSession.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/document/EditorSession.hpp) · [`tools/world_editor/document/WorldFile.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/document/WorldFile.cpp) · [`tools/world_editor/ui/studio/StudioUi.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/ui/studio/StudioUi.cpp) · [`tools/world_editor/ui/studio/StudioDrawData.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/ui/studio/StudioDrawData.cpp) · [`tools/world_editor/ui/studio/ImGui.cmake`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/ui/studio/ImGui.cmake) · [`tools/world_editor/workspaces/StudioWorkspace.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/workspaces/StudioWorkspace.hpp) · [`tools/studio/Run-StudioValidation.py`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/studio/Run-StudioValidation.py) · [`docs/NOVACORE_STUDIO_LAUNCHER.md`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/NOVACORE_STUDIO_LAUNCHER.md) · [`docs/ui/UI_ROADMAP.md`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/ui/UI_ROADMAP.md) · [Native CI](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905858/job/145109749214)

Keywords: STU, Studio, Editor, Document, Transactions, ImGui, Preview, RmlUi, Runtime Roundtrip, Native QA.
