# Nemisis · Core und ECS

[Gemeinsame Integration](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/README.md) · [NovaCore Engine](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/README.md) · [Nemisis](../README.md) · [NovaCore Studio](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/README.md)

6 Aufgaben · [Reihenfolge](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/ORDER.md) · [NovaCore Engine](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md) · [NovaCore Studio](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/CORE.md)

| Aufgabe | Nexus | Stufe | Direkte Voraussetzungen |
| --- | --- | ---: | ---: |
| [CORE-00 · CORE-P01b · Tatsächliche ECS-/Application-Consumer und Pointer-Lifetimes inventarisieren](#nem-b4288c36) | P0 · Offen | 2 | 1 |
| [CORE-05 · CORE-P08d · Bestehenden Asset-jthread als gemeinsamen Job-/IO-Consumer pilotieren](#nem-494bd76f) | P1 · Offen | 8 | 2 |
| [CORE-07 · CORE-P04e · Nemisis Application-Consumer auf gemeinsame Phasen und sichere Stop-Verträge migrieren](#nem-a854eb3a) | P0 · Offen | 5 | 4 |
| [CORE-11 · CORE-P02e · Lokalen Player-/Camera-ECS-Consumer und Match-Spiegel auf sichere Core-Verträge migrieren](#nem-d25ee22c) | P0 · Offen | 11 | 5 |
| [CORE-11 · CORE-P03f · Nemisis Config-/glTF-Consumer-Parität und Fehler-Recovery abnehmen](#nem-bbf1b9c3) | P0 · Offen | 6 | 3 |
| [CORE-12 · CORE-P10g · Nemisis Core-Consumer, Replay- und 6v6-Parität abnehmen](#nem-7f52d76a) | P0 · Offen | 14 | 6 |

<a name="nem-b4288c36"></a>

## NEM · P0 | CORE-00 · CORE-P01b · Tatsächliche ECS-/Application-Consumer und Pointer-Lifetimes inventarisieren

**Offen** · Priorität `high` · Stufe 2 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · CORE-P01a · Core-/ECS-Baseline und Contract-Fixtures erfassen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-7a8bd1fd)

**Direkte Folgeaufgaben**  [ENG · CORE-P05a · Hash Map, EnTT und Flecs unter identischem ECS-Workload vergleichen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-9528e75b) · [NEM · CORE-P04e · Nemisis Application-Consumer auf gemeinsame Phasen und sichere Stop-Verträge migrieren](#nem-a854eb3a) · [NEM · CORE-P02e · Lokalen Player-/Camera-ECS-Consumer und Match-Spiegel auf sichere Core-Verträge migrieren](#nem-d25ee22c) · [NEM · CORE-P03f · Nemisis Config-/glTF-Consumer-Parität und Fehler-Recovery abnehmen](#nem-bbf1b9c3)

**Bestand / Quellcode:** PlayerSpawn fügt zehn Components hinzu; GameApp verwaltet Player/Camera, GameAppMatch kopiert predicted Duelist-State in lokale ECS-Components. Dedicated Match ist kein ECS-Massenworkload.

**Technische Umsetzung:**

- [ ] Alle create/destroy/get/add/remove-Aufrufe, Component-Typen und über Callback-/Framegrenzen gehaltenen Pointer/Referenzen inventarisieren. <!-- 2e67f104-d8ab-5438-b235-c4b14d06970f -->
- [ ] Player/Camera, Local/Private/Hosted Match und Studio-Playtest getrennt erfassen; State Owner und Spiegelrichtung festhalten. <!-- 2bb11294-77a1-59e2-9a0b-959a43dfdc1f -->
- [ ] Reale Trace-Fixture mit Start, Mapwechsel, Respawn, Config-Reload, Input-Hitch und Shutdown aufbauen. <!-- 7e0cf288-94b5-5dbd-b146-01d8ee28ea4b -->
- [ ] Asset jthread, release/acquire+join, MatchPhaseTimer und vorhandene Render-Timings als Consumer-Baseline erfassen. <!-- 24026c7f-ec15-5b8c-a133-34d25205cdfe -->
- [ ] Messungen der wenigen echten ECS-Entities von synthetischen großen Worlds trennen; keine FPS-Steigerung behaupten. <!-- 1f8a6668-5a84-58db-9c95-95a433c649e3 -->

**Abnahme:** CORE-T06/T08/T17/T33; tatsächliche Consumer- und Lifetime-Inventarliste sowie Replay vor Migration.

**Abhängigkeiten:** ENG · P0 | CORE-00 · CORE-P01a · Core-/ECS-Baseline und Contract-Fixtures erfassen

**Quellen (gepinnt; externe Kandidaten separat):**
- [`game/src/player/PlayerSpawn.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSpawn.cpp)
- [`game/src/GameApp.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)
- [`game/src/net/GameAppMatch.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp)
- [`game/include/nemisis/GameApp.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/GameApp.hpp)
- [`game/include/nemisis/net/MatchRules.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/net/MatchRules.hpp)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-/Owner-Abnahme. Audit 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game- und UI-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Vor Umsetzung erneut abgleichen.

`b4288c36-38b6-5700-8744-ff5dfd4c115e` · `Nemisis` · `core-ecs` · `CORE-00` · `aaa-plan`
<!-- Nexus 2070c924-ecf6-577a-b976-c52c1c12c5fa | 2026-12-06T11:26:50.395Z | 2026-12-06T11:26:50.395Z -->

<a name="nem-494bd76f"></a>

## NEM · P1 | CORE-05 · CORE-P08d · Bestehenden Asset-jthread als gemeinsamen Job-/IO-Consumer pilotieren

**Offen** · Priorität `mid` · Stufe 8 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · CORE-P08c · Critical/Background/IO-Lanes und Thread-Affinity trennen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-b9b59ae3) · [ENG · CORE-P03a · Allgemeines readTextFile gegen Seek-/Größen-/Short-Read-Fehler härten](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-984fca49)

**Direkte Folgeaufgaben**  [NEM · AST-P06 · Game-Asset-Loading an gemeinsame Engine-Verträge migrieren](AST.md#nem-04d2ce63) · [NEM · CORE-P10g · Nemisis Core-Consumer, Replay- und 6v6-Parität abnehmen](#nem-7f52d76a) · [NEM · WLD-P06e · Map Loading und Visual Cell Streaming in Nemisis pilotieren](WLD.md#nem-6391addc)

**Bestand / Quellcode:** GameApp::updatePlayableResourceLoading startet std::jthread, StopToken, exception_ptr und release/acquire+join. Worker importiert CPU-only; Main registriert GPU; Abbruch lässt CPU-Cache bestehen. AST-09 besitzt die Asset-Loading-Migration.

**Technische Umsetzung:**

- [ ] AST-09-Consumer nicht neu erfinden: konkrete vorhandene Import-/Publication-Grenzen mit Job-Fassade verbinden, vorhandenen jthread als Referenz behalten. <!-- dd6eef1b-c64b-556d-9ad0-8f3f3d01b7fc -->
- [ ] Owner von assetCatalog_/devAssetBindings_/ImportResult und option flags prüfen; immutable requests und leases statt unkontrolliertem this-capture. <!-- 53a3bcb9-e901-5085-bf97-187db7a799d4 -->
- [ ] Cancellation vor und zwischen geeigneten Importphasen; bereits gültige Cache-Resultate nur revision-aware übernehmen. <!-- 0b7f3895-0629-53f4-b194-99ff803a7333 -->
- [ ] GPU-Registration auf zuständigem Thread lassen, Mapwechsel/Loading Screen/Stop/exception und Stale Result gezielt testen. <!-- 073356f0-af35-5725-b380-bf30e797187c -->
- [ ] P99 Loading-/Frame-Kosten, Queue Wait, CPU-/Memory-Budget und Shutdown gegen bestehenden Worker vergleichen. <!-- 0012620e-dea8-5b31-b247-a624d1e8083e -->

**Abnahme:** CORE-T19/T20/T21; AST-P06 Consumer-Gate bleibt maßgeblich; kein zweiter Asset-Streamer.

**Abhängigkeiten:** ENG · P1 | CORE-05 · CORE-P08c · Critical/Background/IO-Lanes und Thread-Affinity trennen; ENG · P0 | CORE-01 · CORE-P03a · Allgemeines readTextFile gegen Seek-/Größen-/Short-Read-Fehler härten

**Quellen (gepinnt; externe Kandidaten separat):**
- [`game/src/GameApp.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)
- [`game/include/nemisis/GameApp.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/GameApp.hpp)
- [`engine/include/novacore/assets/AssetStreamer.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/assets/AssetStreamer.hpp)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-/Owner-Abnahme. Audit 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game- und UI-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Vor Umsetzung erneut abgleichen.

World Deep Dive 06.12.2026 · Ergänzung (WLD, offen):
Existing Nemisis jthread migration include cell scope/cancel and shared cache; do not publish stale world completion.

**Weitere Teilschritte**

- [ ] Existing Nemisis jthread migration include cell scope/cancel and shared cache; do not publish stale world completion. <!-- 98916043-408a-5533-a140-3c330bf12efb -->

`494bd76f-a8c4-568a-9a5d-1f4dcb3fa171` · `Nemisis` · `core-ecs` · `CORE-05` · `aaa-plan`
<!-- Nexus cb4b3452-0c12-5032-9991-6fa8d4f1e948 | 2026-12-06T11:26:50.395Z | 2026-12-06T13:18:24.828Z -->

<a name="nem-a854eb3a"></a>

## NEM · P0 | CORE-07 · CORE-P04e · Nemisis Application-Consumer auf gemeinsame Phasen und sichere Stop-Verträge migrieren

**Offen** · Priorität `high` · Stufe 5 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · CORE-P04b · Tick-/Presentation-Kontexte und Client-Phasen kompatibel trennen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-9a59dc87) · [ENG · CORE-P04c · Threadsicheren Application Stop und exception-safe Lifecycle sicherstellen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-0f5666b1) · [NEM · CORE-P01b · Tatsächliche ECS-/Application-Consumer und Pointer-Lifetimes inventarisieren](#nem-b4288c36) · [ENG · MOV-P02c · Pre-Simulation-Input-Phase und Catch-up-Timing-Vertrag integrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/MOV.md#eng-eef2b91b)

**Direkte Folgeaufgaben**  [NEM · CORE-P10g · Nemisis Core-Consumer, Replay- und 6v6-Parität abnehmen](#nem-7f52d76a)

**Bestand / Quellcode:** GameApp onFixedTick vor onFrame; lokale/match Pfade und Input/Presentation siehe MOV/GPL. Worker shutdown und render-phase sind bereits vorhanden. Kein erneuter Movement-/Server-Rewrite.

**Technische Umsetzung:**

- [ ] Kompatiblen Phase-Adapter in GameApp verwenden; MOV-PrePoll, timestamped command mapping und High-frequency Look unverändert koordinieren. <!-- 399daf44-8de2-5f9a-8735-6223aa22ace8 -->
- [ ] Fixed Simulation, read-only presentation/extraction und Maintenance/Config Commit trennen; Match Prediction/ECS Mirror aus gültigem State publizieren. <!-- 3686232c-00e3-568c-bb54-352afd225994 -->
- [ ] Catch-up Limit, dropped time und Resync anhand gemeinsamer MOV/SRV/NET-Policy und echten Input Traces testen. <!-- 476a7d19-08c8-510a-901d-5aa23001e99a -->
- [ ] Mapwechsel, Device-/Loading-Failure, Callback Exception und Stop mit laufendem Import prüfen; Assets erst nach Worker Drain freigeben. <!-- 8e6a988d-b614-596c-9781-4d5a8223a5fb -->
- [ ] Vorher/nachher Same-Build-Replay, 1v1/6v6, Input Age und Frame-/Tick-Trace vergleichen. <!-- c312590a-dfb8-5b5e-904e-af4d8f6340c3 -->

**Abnahme:** CORE-T14–T17/T20/T34; MOV-08 und SRV-02 bleiben canonical, Game-Pin erst nach Abnahme.

**Abhängigkeiten:** ENG · P0 | CORE-07 · CORE-P04b · Tick-/Presentation-Kontexte und Client-Phasen kompatibel trennen; ENG · P0 | CORE-07 · CORE-P04c · Threadsicheren Application Stop und exception-safe Lifecycle sicherstellen; NEM · P0 | CORE-00 · CORE-P01b · Tatsächliche ECS-/Application-Consumer und Pointer-Lifetimes inventarisieren; ENG · P0 | MOV-08 · MOV-P02c · Pre-Simulation-Input-Phase und Catch-up-Timing-Vertrag integrieren

**Quellen (gepinnt; externe Kandidaten separat):**
- [`game/src/GameApp.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)
- [`game/src/net/GameAppMatch.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp)
- [`game/include/nemisis/GameApp.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/GameApp.hpp)
- [`engine/src/core/Application.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/core/Application.cpp)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-/Owner-Abnahme. Audit 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game- und UI-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Vor Umsetzung erneut abgleichen.

`a854eb3a-15d2-54d0-8f92-4b2697ebdf69` · `Nemisis` · `core-ecs` · `CORE-07` · `aaa-plan`
<!-- Nexus afd32921-f549-53d6-a0b0-ebe76903ec56 | 2026-12-06T11:26:50.395Z | 2026-12-06T11:26:50.395Z -->

<a name="nem-d25ee22c"></a>

## NEM · P0 | CORE-11 · CORE-P02e · Lokalen Player-/Camera-ECS-Consumer und Match-Spiegel auf sichere Core-Verträge migrieren

**Offen** · Priorität `high` · Stufe 11 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · CORE-P02d · Transaktionalen Entity Builder und Component-Lifetime-Contract entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-d22f47f0) · [ENG · CORE-P05b · Gewähltes ECS-Backend über stabile World-Fassade und Storage Policies anbinden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-634562d8) · [ENG · CORE-P05c · Typisierte ECS Queries, Read-/Write-Views und Filter implementieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-c5d59d76) · [ENG · CORE-P06c · World-lokale Entity-Hierarchie und Dirty Transform Evaluation schneiden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-33dd1ef3) · [NEM · CORE-P01b · Tatsächliche ECS-/Application-Consumer und Pointer-Lifetimes inventarisieren](#nem-b4288c36)

**Direkte Folgeaufgaben**  [NEM · CORE-P10g · Nemisis Core-Consumer, Replay- und 6v6-Parität abnehmen](#nem-7f52d76a)

**Bestand / Quellcode:** PlayerSpawn erzeugt zehn Components, GameApp ensureLocalPlayer, Camera und direkte getComponent-Zugriffe; Match kopiert predicted actor. Kein Zwang, Duelist vollständig in ECS umzuschreiben.

**Technische Umsetzung:**

- [ ] EntityRef/WorldId und Builder in PlayerSpawn/ensureLocalPlayer/Camera nutzen; Gameplay LifeGeneration bleibt GPL/SRV. <!-- 66b4bf87-2ab0-5dc4-99e4-b931973f5101 -->
- [ ] Pointer-Lifetimes nach Backend-Migration auditieren; Komponenten nur innerhalb gültiger Views/Borrow-Scope halten. <!-- 59bb252d-1e4f-5799-b25d-7e798414037f -->
- [ ] Match State Mirror aus bestätigter/predicted Revision wie bisher übernehmen, kein konkurrierender authoritative Transform Owner. <!-- b44128d4-5fba-5aa3-9e78-00cbecd2ad3c -->
- [ ] World reset/mapwechsel, respawn, failed spawn, stale handle und local/private/hosted state parity prüfen. <!-- 3330145e-7e57-52c1-b45f-20dceded5fcb -->
- [ ] Debug- und Release-Trace mit altem Backend vergleichen; keine Gameplay-Regeln ändern und keine automatische Repin-Aktion. <!-- 682bfa47-d0d9-5a33-9cfb-e3846252109e -->

**Abnahme:** CORE-T02/T06/T08/T10/T33/T34; Local Player und Camera erhalten alle erforderlichen Components, gemeinsames GPL-State-Gate bleibt.

**Abhängigkeiten:** ENG · P0 | CORE-01 · CORE-P02d · Transaktionalen Entity Builder und Component-Lifetime-Contract entwickeln; ENG · P1 | CORE-02 · CORE-P05b · Gewähltes ECS-Backend über stabile World-Fassade und Storage Policies anbinden; ENG · P1 | CORE-03 · CORE-P05c · Typisierte ECS Queries, Read-/Write-Views und Filter implementieren; ENG · P1 | CORE-03 · CORE-P06c · World-lokale Entity-Hierarchie und Dirty Transform Evaluation schneiden; NEM · P0 | CORE-00 · CORE-P01b · Tatsächliche ECS-/Application-Consumer und Pointer-Lifetimes inventarisieren

**Quellen (gepinnt; externe Kandidaten separat):**
- [`game/src/player/PlayerSpawn.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSpawn.cpp)
- [`game/src/GameApp.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)
- [`game/src/net/GameAppMatch.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp)
- [`game/include/nemisis/GameApp.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/GameApp.hpp)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-/Owner-Abnahme. Audit 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game- und UI-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Vor Umsetzung erneut abgleichen.

`d25ee22c-4fd1-5be0-b652-b89130f27b82` · `Nemisis` · `core-ecs` · `CORE-11` · `aaa-plan`
<!-- Nexus eb914c61-52b3-53ab-ab48-59491138d56b | 2026-12-06T11:26:50.395Z | 2026-12-06T11:26:50.395Z -->

<a name="nem-bbf1b9c3"></a>

## NEM · P0 | CORE-11 · CORE-P03f · Nemisis Config-/glTF-Consumer-Parität und Fehler-Recovery abnehmen

**Offen** · Priorität `high` · Stufe 6 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · CORE-P03e · ConfigRegistry Last Known Good und transaktionale Publication einführen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-98b3b884) · [ENG · CORE-P03c · Typisierte Config Documents mit kollisionsfreier Legacy-Path-Fassade entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-f11a56a6) · [NEM · CORE-P01b · Tatsächliche ECS-/Application-Consumer und Pointer-Lifetimes inventarisieren](#nem-b4288c36)

**Direkte Folgeaufgaben**  [NEM · CORE-P10g · Nemisis Core-Consumer, Replay- und 6v6-Parität abnehmen](#nem-7f52d76a)

**Bestand / Quellcode:** GameApp ConfigRegistry, Movement-/Input-/Equipment-/Render-Config, Asset Import; AST/GPL besitzen ihre fachliche Validation. CORE-08 stellt typed parser und publication.

**Technische Umsetzung:**

- [ ] Alle bestehenden Config-Punktpfade und glTF values()/arrayIndices-Verträge gegen neue Fassade prüfen. <!-- c40c7758-d653-5dbf-9ee1-28870d522fe4 -->
- [ ] Fehlende, falsch typisierte, invalid number/unicode und duplicate/path collision fixtures; keine stillen Defaults bei ungültigem Feld. <!-- 774167c2-7307-5a0a-ab50-6c401f1f1ba5 -->
- [ ] Last Known Good und sichere Tick-/Frame-/Asset-Commit-Phase mit GameApp applyConfig und AST/GPL-Consumer integrieren. <!-- 76f8ec29-ab51-5df2-a285-06fbc9c2518a -->
- [ ] Gameplay Profiles im laufenden Match einfrieren, lokale kosmetische/authoring Änderungen nur gemäß Policy. <!-- ff2788ef-03cf-52cc-bbd6-a7de22739064 -->
- [ ] Vorher/nachher valid inputs, Asset Loading, Match Manifest, saved settings und Reimport-/Failure Recovery testen. <!-- 894b0413-8f65-5cad-ac49-f90b76cdde7f -->

**Abnahme:** CORE-T23–T30/T31; AST und GPL-Consumer-Verträge bestehen; kein stiller Content- oder Gameplaywechsel.

**Abhängigkeiten:** ENG · P0 | CORE-08 · CORE-P03e · ConfigRegistry Last Known Good und transaktionale Publication einführen; ENG · P0 | CORE-08 · CORE-P03c · Typisierte Config Documents mit kollisionsfreier Legacy-Path-Fassade entwickeln; NEM · P0 | CORE-00 · CORE-P01b · Tatsächliche ECS-/Application-Consumer und Pointer-Lifetimes inventarisieren

**Quellen (gepinnt; externe Kandidaten separat):**
- [`game/src/GameApp.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)
- [`engine/src/core/ConfigDocument.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/core/ConfigDocument.cpp)
- [`engine/src/core/ConfigRegistry.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/core/ConfigRegistry.cpp)
- [`engine/src/assets/import/gltf/GltfReadUtils.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/assets/import/gltf/GltfReadUtils.hpp)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-/Owner-Abnahme. Audit 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game- und UI-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Vor Umsetzung erneut abgleichen.

`bbf1b9c3-00c2-500c-89bf-6af879bfca9f` · `Nemisis` · `core-ecs` · `CORE-11` · `aaa-plan`
<!-- Nexus 4b032d8c-969e-5a79-8df3-f2c9fed80c25 | 2026-12-06T11:26:50.395Z | 2026-12-06T11:26:50.395Z -->

<a name="nem-7f52d76a"></a>

## NEM · P0 | CORE-12 · CORE-P10g · Nemisis Core-Consumer, Replay- und 6v6-Parität abnehmen

**Offen** · Priorität `high` · Stufe 14 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · CORE-P01c · Core-/ECS-Contract, Benchmark, Sanitizer und SDK-Acceptance durchführen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-ca416fc3) · [NEM · CORE-P02e · Lokalen Player-/Camera-ECS-Consumer und Match-Spiegel auf sichere Core-Verträge migrieren](#nem-d25ee22c) · [NEM · CORE-P04e · Nemisis Application-Consumer auf gemeinsame Phasen und sichere Stop-Verträge migrieren](#nem-a854eb3a) · [NEM · CORE-P03f · Nemisis Config-/glTF-Consumer-Parität und Fehler-Recovery abnehmen](#nem-bbf1b9c3) · [NEM · CORE-P08d · Bestehenden Asset-jthread als gemeinsamen Job-/IO-Consumer pilotieren](#nem-494bd76f) · [NEM · Reproduzierbaren vollständigen Match-Test erstellen/prüfen](BASE.md#nem-7893fa02)

**Bestand / Quellcode:** Game Headless CI 59/59 Ubuntu/Windows aus vorherigem Audit am Consumer-Pin; tatsächliche 6v6-Baseline historisch. Keine aktuellen Core-Benchmarks oder Repin.

**Technische Umsetzung:**

- [ ] Exakten Game-/Engine-Pin und gemeinsame Build-Matrix dokumentieren; neue Revision als Kandidat, nicht automatisch production pin. <!-- b31d6b1d-5e8d-5787-8c2c-f11316d9575c -->
- [ ] Player/Camera/Training/Private/Hosted, loading/mapwechsel/shutdown und Config failure vollständig prüfen. <!-- 3db9ea04-12ef-51ca-b340-fd3be20603c1 -->
- [ ] Same-build replay, wechselnde Worker counts, first divergence, immutable state publication und authority parity testen; fachliche GPl/NET/PHY/MOV-Gates referenzieren. <!-- 1929ff0d-519a-52fc-bc51-735a8c7881c9 -->
- [ ] 165-FPS-Ziel: echte CPU/GPU und Core-Framework-Overhead, allocation/worker contention und 6v6 Tick/Frame-P99 messen. <!-- 512b27ef-39ec-5124-8c57-8a7d2e8fbb8c -->
- [ ] Dauerlauf mit wiederholtem World Reset und Asset Reload; Release-/WAN-/physische GPU-/Owner-Abnahme getrennt belegen. <!-- 0f02082b-bc3b-5562-9483-8117971463cb -->

**Abnahme:** CORE-T14–T22/T28–T34; Game und Core-Consumer kompatibel; keine erfundene FPS- oder 6v6-Garantie.

**Abhängigkeiten:** ENG · P0 | CORE-12 · CORE-P01c · Core-/ECS-Contract, Benchmark, Sanitizer und SDK-Acceptance durchführen; NEM · P0 | CORE-11 · CORE-P02e · Lokalen Player-/Camera-ECS-Consumer und Match-Spiegel auf sichere Core-Verträge migrieren; NEM · P0 | CORE-07 · CORE-P04e · Nemisis Application-Consumer auf gemeinsame Phasen und sichere Stop-Verträge migrieren; NEM · P0 | CORE-11 · CORE-P03f · Nemisis Config-/glTF-Consumer-Parität und Fehler-Recovery abnehmen; NEM · P1 | CORE-05 · CORE-P08d · Bestehenden Asset-jthread als gemeinsamen Job-/IO-Consumer pilotieren; NEM · P0 | Reproduzierbaren vollständigen Match-Test erstellen/prüfen

**Quellen (gepinnt; externe Kandidaten separat):**
- [`game/src/GameApp.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)
- [`game/src/net/GameAppMatch.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp)
- [`tests/hosted_match.py`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/hosted_match.py)
- [`cmake/novacore-revision.txt`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/cmake/novacore-revision.txt)
- [Referenz](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905805)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-/Owner-Abnahme. Audit 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game- und UI-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Vor Umsetzung erneut abgleichen.

`7f52d76a-8777-5892-87f5-896e527515af` · `Nemisis` · `core-ecs` · `CORE-12` · `aaa-plan`
<!-- Nexus 2e5c51c6-d76c-54ce-bba2-ade26e57e076 | 2026-12-06T11:26:50.395Z | 2026-12-06T11:26:50.395Z -->
