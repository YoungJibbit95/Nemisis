# Nemisis · Studio und Authoring

[Gemeinsame Integration](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/README.md) · [NovaCore Engine](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/README.md) · [Nemisis](../README.md) · [NovaCore Studio](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/README.md)

3 Aufgaben · [Reihenfolge](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/ORDER.md) · [NovaCore Engine](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/STU.md) · [NovaCore Studio](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/STU.md)

| Aufgabe | Nexus | Stufe | Direkte Voraussetzungen |
| --- | --- | ---: | ---: |
| [STU-09 · STU-P08d · Einen realen Nemisis-Screen über vorhandenen RmlUi-Consumer migrieren](#nem-e9266f5d) | P1 · Offen | 8 | 3 |
| [STU-11 · STU-P02g · Game Playtest Admission mit Build-/World-/Manifest-Handshake absichern](#nem-9704e6a4) | P0 · Offen | 19 | 4 |
| [STU-11 · STU-P09c · Mehrprozess-Playtest mit isolierten Profiles und echten Match-Identitäten bereitstellen](#nem-9e4fa61b) | P1 · Offen | 25 | 5 |

<a name="nem-e9266f5d"></a>

## NEM · P1 | STU-09 · STU-P08d · Einen realen Nemisis-Screen über vorhandenen RmlUi-Consumer migrieren

**Offen** · Priorität `mid` · Stufe 8 · [01 · Nemisis · Development-Liste](../reference/Entwicklung.md)

**Voraussetzungen**  [ENG · STU-P03g · UI Texture Handles und Draw-Packet-Budgets für echte Preview-Ressourcen erweitern](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/STU.md#eng-ed2e9def) · [ENG · STU-P04a · Vulkan UI-Texturen an gemeinsamen RND Upload Scheduler anbinden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/STU.md#eng-aab411d4) · [NEM · HUD & Match-Replikation vergleichen](BASE.md#nem-bf5967c0)

**Direkte Folgeaufgaben**  [STU · STU-P08e · UI Document Preview und typed RML/RCSS Authoring als Game-Consumer entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/STU.md#stu-706e3e52) · [STU · STU-P10e · Gemeinsame Studio Production Acceptance über tatsächliche Workflows durchführen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/STU.md#stu-6b57d20b)

**Bestand / Quellcode:** RmlUi 6.1 (58c7515), FreeType 2.13.3 (42608f7), NEMISIS_ENABLE_RMLUI OFF. Reguläres GameMenu/GameApp/UiCanvas bleiben Ausgangspunkt; Gallery ist separater echter Showcase.

**Technische Umsetzung:**

- [ ] Bestehendes UI Design System, theme.rcss und Runtime Action-/Settings-Owner erhalten <!-- e596baaf-fb3f-5b4a-8f48-25bcf078dc1a -->
- [ ] Einen vom Owner bestätigten regulären Screen statt Gallery-Mock auf echte ViewModel-/Action-Bindings migrieren <!-- d1ec997c-f6d9-5c49-8933-4f0ab996dab9 -->
- [ ] Focus restore, keyboard/controller, reduced motion und tatsächliche Settings-Persistenz prüfen <!-- 14a14b9e-a9d3-57f8-bdda-b877920e2f1a -->
- [ ] Native RmlUi draw packet und vorhandene fallback path an gemeinsame Renderer UI Ressourcen anbinden <!-- 4982e9d5-f022-52d0-886f-71cce0276eb4 -->
- [ ] Gallery- und realen Screen-Benchmark getrennt messen, bisherige GameMenu/UI-Contracts nicht entfernen <!-- 8c02e428-b13e-5441-b0e5-b654f68acf33 -->

**Abnahme:** STU-T32: tatsächlicher Game-Screen konsumiert gültige UI-Daten; historische Gallery-Werte kein Produktionsnachweis.

**Abhängigkeiten:** ENG · P1 · STU-03 · STU-P03g · UI Texture Handles und Draw-Packet-Budgets für echte Preview-Ressourcen erweitern · ENG · P1 · STU-03 · STU-P04a · Vulkan UI-Texturen an gemeinsamen RND Upload Scheduler anbinden · NEM · P1 · HUD & Match-Replikation vergleichen

**Quellen (Audit-Stand):** [`cmake/RmlUi.cmake`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/cmake/RmlUi.cmake) · [`docs/ui/UI_DESIGN_SYSTEM.md`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/ui/UI_DESIGN_SYSTEM.md) · [`game/src/ui/GameMenu.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/ui/GameMenu.cpp) · [`game/src/ui/UiShowcase.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/ui/UiShowcase.cpp) · [`game/src/ui/RmlRenderBridge.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/ui/RmlRenderBridge.cpp)

**Status:** geplant; keine neue Implementierung oder Abnahme. Fachanalyse 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · beide Game/UI-Pins `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Dokumentation 07.12.2026. Vor Umsetzung erneut abgleichen.

`e9266f5d-ed1c-5df3-b79d-406d7c8873c5` · `Nemisis` · `studio` · `STU-09` · `aaa-plan`
<!-- Nexus 86d20181-8ccb-5acb-8edd-53e037a8dade | 2026-12-07T09:36:04.950Z | 2026-12-07T09:36:04.950Z -->

<a name="nem-9704e6a4"></a>

## NEM · P0 | STU-11 · STU-P02g · Game Playtest Admission mit Build-/World-/Manifest-Handshake absichern

**Offen** · Priorität `high` · Stufe 19 · [01 · Nemisis · Development-Liste](../reference/Entwicklung.md)

**Voraussetzungen**  [NEM · WLD-P02c · World-Schema-4-Consumer-Gate am tatsächlichen Game-/Studio-Pin durchführen](WLD.md#nem-743e66c1) · [NEM · WLD-P02d · Lokalen Playtest als abgestufte World-Validation organisieren](WLD.md#nem-5194d91a) · [STU · WLD-P10a · Abgestufte World Validation und Preview Snapshot Playtest bereitstellen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/WLD.md#stu-1bc03887) · [HQ · Revisionsregister vor Consumer-Test aktualisieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/INTEGRATION.md#hq-3d61414d)

**Direkte Folgeaufgaben**  [STU · STU-P10a · Versionierte Playtest Sessions und Preview-Snapshot Consumer organisieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/STU.md#stu-aea6faca) · [NEM · STU-P09c · Mehrprozess-Playtest mit isolierten Profiles und echten Match-Identitäten bereitstellen](#nem-9e4fa61b)

**Bestand / Quellcode:** preparePlaytest prüft existierende Dateien und dirty state, Game --check-map vorhanden. WLD abgestufte World Validation bleibt Owner; neues Gate bindet tatsächlich gestarteten Prozess an validiertes Package.

**Technische Umsetzung:**

- [ ] Game CLI/SDK Consumer publiziert Build Identity, World/Gameplay/Asset Manifest und unterstützte schemas <!-- b57d37bc-9f35-5c22-a8e4-46f0a339e7d8 -->
- [ ] Vor Start validierte gespeicherte oder temporäre Working-Copy Revision prüfen <!-- cf738e18-ebb2-5fca-ab18-8e675aa2af27 -->
- [ ] Tatsächlich geladene Revision und readiness als machine-readable handshake zurückmelden <!-- 3fd6494d-6071-570a-a73c-a09ae8fb143d -->
- [ ] Mismatch, missing/corrupt asset, failed startup, stale build und unsupported schema ablehnen <!-- 03cfb029-f2ed-5e26-8870-0f0569df2c61 -->
- [ ] Local Saved Map, Preview Snapshot und Headless/Match admission gegen gleiche Revisionsdaten prüfen <!-- de0b2753-0625-5da0-bd01-0e295d4c3f95 -->

**Abnahme:** STU-T04–05, T34–35: Start einer gültigen Datei allein reicht nicht; echte geladene Revision wird belegt.

**Abhängigkeiten:** NEM · P0 · WLD-01 · WLD-P02c · World-Schema-4-Consumer-Gate am tatsächlichen Game-/Studio-Pin durchführen · NEM · P0 · WLD-01 · WLD-P02d · Lokalen Playtest als abgestufte World-Validation organisieren · STU · P0 · WLD-10 · WLD-P10a · Abgestufte World Validation und Preview Snapshot Playtest bereitstellen · HQ · P0 · Revisionsregister vor Consumer-Test aktualisieren

**Quellen (Audit-Stand):** [`tools/world_editor/project/PlaytestLaunch.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/project/PlaytestLaunch.cpp) · [`tools/studio/Run-StudioValidation.py`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/studio/Run-StudioValidation.py) · [`game/src/main.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/main.cpp) · [`game/src/world/AuthoredWorld.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/world/AuthoredWorld.cpp)

**Status:** geplant; keine neue Implementierung oder Abnahme. Fachanalyse 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · beide Game/UI-Pins `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Dokumentation 07.12.2026. Vor Umsetzung erneut abgleichen.

`9704e6a4-8da4-5c0e-a812-d4869592fcb0` · `Nemisis` · `studio` · `STU-11` · `aaa-plan`
<!-- Nexus e225bd08-c4f6-52f1-a0d5-0a11a7420113 | 2026-12-07T09:36:04.950Z | 2026-12-07T09:36:04.950Z -->

<a name="nem-9e4fa61b"></a>

## NEM · P1 | STU-11 · STU-P09c · Mehrprozess-Playtest mit isolierten Profiles und echten Match-Identitäten bereitstellen

**Offen** · Priorität `mid` · Stufe 25 · [01 · Nemisis · Development-Liste](../reference/Entwicklung.md)

**Voraussetzungen**  [NEM · STU-P02g · Game Playtest Admission mit Build-/World-/Manifest-Handshake absichern](#nem-9704e6a4) · [STU · STU-P02c · Expliziten Stop-/Detach- und Exit-Vertrag für externe Playtests entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/STU.md#stu-805d50cc) · [NEM · Reproduzierbaren vollständigen Match-Test erstellen/prüfen](BASE.md#nem-7893fa02) · [STU · SRV-P09c · Server Inspector und Local Host Launcher in Diagnostics integrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/SRV.md#stu-56530bf8) · [STU · NET-P10b · Network Diagnostics und Command-/Baseline-Timeline in Studio](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/NET.md#stu-7a762ebb)

**Direkte Folgeaufgaben**  [STU · STU-P10e · Gemeinsame Studio Production Acceptance über tatsächliche Workflows durchführen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/STU.md#stu-6b57d20b)

**Bestand / Quellcode:** SRV-11 Local Host Launcher, NET diagnostics und hosted match harness existieren/planen. Studio benötigt wiederverwendbaren tatsächlichen Start-/Readiness- und Prozessgruppenvertrag.

**Technische Umsetzung:**

- [ ] Bestehenden Host/Client Test Harness über Session-spezifische Ports/Paths/Profile und Build/Manifest IDs aufrufen <!-- 34a8c92e-88f6-5ae7-8491-89a66070f627 -->
- [ ] Server readiness, client join, cancel, exit und cleanup als strukturierte Events publizieren <!-- 3d6b6db6-abf7-5287-99b2-8fc14d794bd4 -->
- [ ] Gameplay-Revisionsprüfung und kontrollierte lokale Impairment-Profile aus NET/SRV übernehmen <!-- f443ec5c-83fa-5b9d-9def-76c59a06540f -->
- [ ] Keine impliziten Internet-Deployments; nur autorisierte lokale Prozesse, begrenzte Logs <!-- 8f96d363-c31e-5847-b1ee-f538242df19a -->
- [ ] Zwei echte Clients, getrennte Logs, disconnect/reconnect, failed startup und teardown prüfen <!-- dda358fa-fdaa-5630-bb0e-894927c791a5 -->

**Abnahme:** STU-T34–35: echte Prozessgruppen und gemeinsame Manifest-Identitäten, keine zweite Netzwerkruntime.

**Abhängigkeiten:** NEM · P0 · STU-11 · STU-P02g · Game Playtest Admission mit Build-/World-/Manifest-Handshake absichern · STU · P0 · STU-01 · STU-P02c · Expliziten Stop-/Detach- und Exit-Vertrag für externe Playtests entwickeln · NEM · P0 · Reproduzierbaren vollständigen Match-Test erstellen/prüfen · STU · P1 · SRV-11 · SRV-P09c · Server Inspector und Local Host Launcher in Diagnostics integrieren · STU · P1 · NET-11 · NET-P10b · Network Diagnostics und Command-/Baseline-Timeline in Studio

**Quellen (Audit-Stand):** [`tools/studio/Run-StudioValidation.py`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/studio/Run-StudioValidation.py) · [`tests/hosted_match.py`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/hosted_match.py) · [`tools/world_editor/platform/EditorPlatform.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/platform/EditorPlatform.cpp)

**Status:** geplant; keine neue Implementierung oder Abnahme. Fachanalyse 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · beide Game/UI-Pins `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Dokumentation 07.12.2026. Vor Umsetzung erneut abgleichen.

`9e4fa61b-3498-5364-b57c-13fa457e3f44` · `Nemisis` · `studio` · `STU-11` · `aaa-plan`
<!-- Nexus 483ab7e0-0f36-5bd2-9569-f82d5333f028 | 2026-12-07T09:36:04.950Z | 2026-12-07T09:36:04.950Z -->
