# Nemisis · Dedicated Server

[Gemeinsame Integration](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/README.md) · [NovaCore Engine](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/README.md) · [Nemisis](../README.md) · [NovaCore Studio](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/README.md)

20 Aufgaben · [Reihenfolge](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/ORDER.md) · [NovaCore Engine](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md) · [NovaCore Studio](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/SRV.md)

| Aufgabe | Nexus | Stufe | Direkte Voraussetzungen |
| --- | --- | ---: | ---: |
| [SRV-00 · SRV-P01b · Server-Ressourcenbaseline und System-Slices erfassen](#nem-9b86fe40) | P0 · Offen | 4 | 3 |
| [SRV-01 · SRV-P03a · HostedRound mechanisch in Runtime-, Match- und Transport-Verantwortungen schneiden](#nem-d028d569) | P0 · Offen | 5 | 2 |
| [SRV-02 · SRV-P02d · Host-Überlastungs- und Deadline-Recovery-Policy anbinden](#nem-7ac8578b) | P0 · Offen | 19 | 4 |
| [SRV-03 · SRV-P06b · Nemisis advanceMatch an einen deterministischen Tick-Systemgraph anbinden](#nem-b86f2ba5) | P0 · Offen | 20 | 7 |
| [SRV-04 · SRV-P04a · Allocation-, Lobby- und Ready-Deadlines ergänzen](#nem-a6cd608d) | P0 · Offen | 21 | 3 |
| [SRV-04 · SRV-P04b · Match Roster, Slot Reservation und Team-Zuordnung validieren](#nem-7fc66a8b) | P1 · Offen | 22 | 3 |
| [SRV-04 · SRV-P04c · Playing Disconnect und Reconnect als Match-Policy integrieren](#nem-8c137f18) | P0 · Offen | 23 | 5 |
| [SRV-04 · SRV-P06c · Autoritative Spawn- und Respawn-Validierung erweitern](#nem-b346d109) | P1 · Offen | 20 | 4 |
| [SRV-04 · SRV-P03c · Immutable Match Result und terminale Zustandszustellung definieren](#nem-fc773f4e) | P0 · Offen | 23 | 4 |
| [SRV-05 · SRV-P05b · Gameplay Eye Geometry von Camera Presentation isolieren](#nem-666daea3) | P1 · Offen | 21 | 4 |
| [SRV-06 · SRV-P05c · Expliziten Server Package Root und Gameplay-Manifest-Consumer anbinden](#nem-1efc27fe) | P0 · Offen | 21 | 4 |
| [SRV-07 · SRV-P08c · CPU Scheduling und Multi-Process Capacity Benchmark durchführen](#nem-923f7317) | P1 · Offen | 21 | 4 |
| [SRV-08 · SRV-P04e · Runtime-Failure-Klassifikation und begrenzte Management-Hooks integrieren](#nem-9edfc2fb) | P1 · Offen | 25 | 5 |
| [SRV-09 · SRV-P05d · Eigenständiges Linux-x86-64 Release Package und Clean-Install-Test herstellen](#nem-5668f6c4) | P1 · Offen | 22 | 3 |
| [SRV-09 · SRV-P05e · systemd Host Supervisor, Berechtigungs- und Shutdown-Profil pilotieren](#nem-1ee53831) | P1 · Offen | 26 | 4 |
| [SRV-09 · SRV-P05f · OCI Container und versionierte Release-/Rollback-Runbooks evaluieren](#nem-ded0b173) | P2 · Offen | 27 | 3 |
| [SRV-10 · SRV-P10b · Fleet Controller, Ready Reserve und Rolling Update als Pilot evaluieren](#nem-adf68b53) | P2 · Offen | 29 | 4 |
| [SRV-10 · SRV-P10c · Regionale QoS- und Matchmaking-/Online-Service-Verträge spezifizieren](#nem-740361ba) | P2 · Offen | 29 | 4 |
| [SRV-11 · SRV-P09a · Bestehende Headless Probes zu Server Load Harness erweitern](#nem-8627b62d) | P1 · Offen | 13 | 3 |
| [SRV-12 · SRV-P01c · Server Production Readiness, Capacity/Soak/Recovery und Owner-Gates abnehmen](#nem-c9fdbf0f) | P0 · Offen | 27 | 12 |

<a name="nem-9b86fe40"></a>

## NEM · P0 | SRV-00 · SRV-P01b · Server-Ressourcenbaseline und System-Slices erfassen

**Offen** · Priorität `high` · Stufe 4 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [NEM · NET-P01 · Historische 6v6-Baseline mit heutiger Revision wiederholen](NET.md#nem-801e51af) · [ENG · SRV-P01a · Deadline-, Tick- und Clock-Telemetrie definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-5bb76e9b) · [ENG · Query- und Tick-Kosten im echten KCC/6v6 messen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-16e1c113)

**Direkte Folgeaufgaben**  [ENG · SRV-P08a · Server Memory Scope, Allocator-Budgets und High-Water Telemetrie definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-612691ea) · [NEM · SRV-P08c · CPU Scheduling und Multi-Process Capacity Benchmark durchführen](#nem-923f7317) · [NEM · SRV-P09a · Bestehende Headless Probes zu Server Load Harness erweitern](#nem-8627b62d)

**Bestand / Quellcode:** Der kanonische 6v6-Replay/Benchmark ist NET-P01 (bereits vorhanden). SRV ergänzt Prozess-CPU, RSS/PSS soweit verfügbar, Map Load Peaks, Tick-Phasen und Scheduler-Kosten auf exakt gepinntem Consumer. Keine neue behauptete Messung.

**Technische Umsetzung:**

- [ ] Historischen Dev-Range-Workload in NET-P01 wiederverwenden, Builds/CPU/OS/Pins/Map/Seed erfassen. <!-- 4569f9c5-1c7f-5648-9511-1734dbbe05cf -->
- [ ] Receive, command selection, Movement/Physics, Gameplay, History, Encode und Send separat instrumentieren. <!-- afa10ae5-97f7-53f4-a4bb-289c00c7457b -->
- [ ] Prozess-CPU-Sekunden, RSS/Peak, Workerzahl, Allocation/Queue High-Water und Startup Time erfassen. <!-- 615d8bc2-5fd7-5415-abfe-4212fd5fe904 -->
- [ ] Messung auf isolierter Release-Referenz und getrennten Clients mit dokumentierter Fremdlast wiederholen. <!-- 2a14eb16-16b7-5844-bbf3-e138ab878957 -->
- [ ] Raw Trace und MATCH_STATS samt tatsächlicher Deadline-Miss-Rate exportieren; keine P99-Addition. <!-- 28b2ca8b-ba4e-5c1c-988a-b766c67ba3cc -->

**Abnahme:** SRV-T21/T23: nachvollziehbarer Vergleich zum 22.11.2026-Beleg; gemeinsame Messbasis mit NET/PHY ohne doppelte Benchmark-Infrastruktur.

**Abhängigkeiten:** NEM · P0 | NET-00 · NET-P01 · Historische 6v6-Baseline mit heutiger Revision wiederholen; ENG · P0 · SRV-00 · Deadline-, Tick- und Clock-Telemetrie definieren; ENG · P0 | PHY-00 · Query- und Tick-Kosten im echten KCC/6v6 messen

**Quellen (gepinnt):**
- [game/src/net/FacilityMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatch.cpp)
- [game/src/net/MatchSimulation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchSimulation.cpp)
- [tests/hosted_match.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/hosted_match.py)
- [docs/recovery/PROGRESS.md#L1447-L1472](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/PROGRESS.md#L1447-L1472)
- [.github/workflows/ci.yml](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/.github/workflows/ci.yml)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-Nachweis. Audit 06.12.2026; Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Game 2abcee7e51987c221c7bb60c9b6f2874d54ce116; Consumer-Pin 4957f2de14a10a8a49c74bc18d77e3904e5375bf vor Integration prüfen.

`9b86fe40-8b61-578d-9f26-7fd9edde3248` · `Nemisis` · `dedicated-server` · `SRV-00` · `aaa-plan`
<!-- Nexus bf7d4ddc-18ec-5f67-840c-d3ba33913824 | 2026-12-06T06:48:59.410Z | 2026-12-06T06:48:59.410Z -->

<a name="nem-d028d569"></a>

## NEM · P0 | SRV-01 · SRV-P03a · HostedRound mechanisch in Runtime-, Match- und Transport-Verantwortungen schneiden

**Offen** · Priorität `high` · Stufe 5 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · SRV-P02b · Generische Dedicated Runtime mit Simulation Delegate entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-ecf5761f) · [NEM · Reproduzierbaren vollständigen Match-Test erstellen/prüfen](BASE.md#nem-7893fa02)

**Direkte Folgeaufgaben**  [NEM · SRV-P02d · Host-Überlastungs- und Deadline-Recovery-Policy anbinden](#nem-7ac8578b) · [NEM · SRV-P04a · Allocation-, Lobby- und Ready-Deadlines ergänzen](#nem-a6cd608d) · [ENG · SRV-P05g · Server Runtime-, Scheduler- und unabhängige SDK-/Package-Gates abnehmen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-e6e28aaf)

**Bestand / Quellcode:** HostedRound enthält Peer-/Challenge-Verwaltung, Simulation, Rotation, Snapshots, Timing und Statistiken in einer privaten Klasse. Erst mechanisch extrahieren, ohne die akzeptierte 60-Hz-Semantik oder Match-Policy gleichzeitig zu ändern.

**Technische Umsetzung:**

- [ ] Bestehende HostedRound-Input-/Ready-/Playing-/Finished-Verträge durch Replays charakterisieren. <!-- 7d634f1c-5c17-5e11-a05c-24772498da16 -->
- [ ] Host Adapter, Match Controller und Diagnostics-Sinks schrittweise aus FacilityMatch.cpp lösen. <!-- c8ebb041-c15b-58f6-9e54-af0dd5bdb8f3 -->
- [ ] advanceMatch und gemeinsame nemisis_match Library weiterhin für Host/Private/Prediction verwenden. <!-- 289f52a1-0f6b-5607-8cc5-6770be91de2d -->
- [ ] CLI-Rollen, Port 0, Map Rotation und vorhandene MATCH_* Ausgaben kompatibel erhalten. <!-- b51478ca-0dae-5788-8b53-9345f98803ec -->
- [ ] local_facility_duel und hosted_match auf altem und neuem Pfad mit gleichem Fixture vergleichen. <!-- 94e4b580-260a-50b1-b529-b337abb59810 -->

**Abnahme:** SRV-T01/T17/T21: gleiche akzeptierte Match-Ergebnisse und Tests; keine zweite Simulationsimplementierung.

**Abhängigkeiten:** ENG · P0 · SRV-01 · Generische Dedicated Runtime mit Simulation Delegate entwickeln; NEM · P0 | Reproduzierbaren vollständigen Match-Test erstellen/prüfen

**Quellen (gepinnt):**
- [game/src/net/FacilityMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatch.cpp)
- [game/src/net/MatchSimulation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchSimulation.cpp)
- [game/src/net/MatchServerMain.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchServerMain.cpp)
- [game/src/net/MatchCommandLine.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchCommandLine.cpp)
- [cmake/FacilityMatch.cmake](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/cmake/FacilityMatch.cmake)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-Nachweis. Audit 06.12.2026; Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Game 2abcee7e51987c221c7bb60c9b6f2874d54ce116; Consumer-Pin 4957f2de14a10a8a49c74bc18d77e3904e5375bf vor Integration prüfen.

`d028d569-7674-5aa6-804e-cbb663f3acf4` · `Nemisis` · `dedicated-server` · `SRV-01` · `aaa-plan`
<!-- Nexus d9565485-998a-5a61-ba39-2f79cb027ddf | 2026-12-06T06:48:59.410Z | 2026-12-06T06:48:59.410Z -->

<a name="nem-7ac8578b"></a>

## NEM · P0 | SRV-02 · SRV-P02d · Host-Überlastungs- und Deadline-Recovery-Policy anbinden

**Offen** · Priorität `high` · Stufe 19 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · SRV-P02c · Absoluten Fixed-Tick Scheduler mit bounded Catch-up entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-8755321e) · [NEM · SRV-P03a · HostedRound mechanisch in Runtime-, Match- und Transport-Verantwortungen schneiden](#nem-d028d569) · [NEM · NET-P02b · Match Command Gaps und Pending-Queue-Recovery korrigieren](NET.md#nem-dbe38394) · [ENG · Connection Quality, Send Pacing und adaptive Snapshot Budgets](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/NET.md#eng-c46aafb8)

**Direkte Folgeaufgaben**  [NEM · SRV-P04e · Runtime-Failure-Klassifikation und begrenzte Management-Hooks integrieren](#nem-9edfc2fb)

**Bestand / Quellcode:** Der vorhandene Rebase schützt vor unbegrenztem Rückstand, aber keine ausdrückliche Betriebs-Health-Reaktion. NET besitzt Command Recovery/Pacing; SRV bestimmt den Runtime-Zustand und welche nichtkritische Arbeit ausgesetzt werden darf.

**Technische Umsetzung:**

- [ ] On Schedule, Slightly Late, Transient Overload, Persistent Overload und Severe Stall definieren. <!-- bc357a48-eac0-56a3-8063-6e3f95dfd2cc -->
- [ ] Nichtkritische Diagnostics/Replication-Qualität begrenzen, erforderliche autoritative Queries erhalten. <!-- 1499d968-9e38-5f54-8dd0-f471551fd915 -->
- [ ] Keine zusätzliche Gameplay-Zeit oder mehrere alte Commands als zusätzliche Ticks einschieben. <!-- db7d63a6-b035-51e8-b7d2-742be5e550a2 -->
- [ ] Degraded/Drain und kontrollierten Abbruch bei persistenter Budgetverletzung an Health koppeln. <!-- 5e388688-58f8-59c6-9e78-663f89475bc6 -->
- [ ] CPU-Stalls injizieren und Simulation Clock, Match Clock, Command-Age sowie Recovery protokollieren. <!-- 6ea32718-2330-5639-b3cb-3cf8f95271ea -->

**Abnahme:** SRV-T04/T05/T23: reproduzierbare Recovery ohne unzulässigen Zeitsprung; Schwellwerte aus Benchmark ableiten.

**Abhängigkeiten:** ENG · P0 · SRV-02 · Absoluten Fixed-Tick Scheduler mit bounded Catch-up entwickeln; NEM · P0 · SRV-01 · HostedRound mechanisch in Runtime-, Match- und Transport-Verantwortungen schneiden; NEM · P0 | NET-01 · NET-P02b · Match Command Gaps und Pending-Queue-Recovery korrigieren; ENG · P1 | NET-08 · Connection Quality, Send Pacing und adaptive Snapshot Budgets

**Quellen (gepinnt):**
- [game/src/net/FacilityMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatch.cpp)
- [game/src/net/MatchSimulation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchSimulation.cpp)
- [game/src/net/GameAppMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-Nachweis. Audit 06.12.2026; Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Game 2abcee7e51987c221c7bb60c9b6f2874d54ce116; Consumer-Pin 4957f2de14a10a8a49c74bc18d77e3904e5375bf vor Integration prüfen.

`7ac8578b-edd1-5a1d-aea4-b54c91a10f03` · `Nemisis` · `dedicated-server` · `SRV-02` · `aaa-plan`
<!-- Nexus 2b45c9cf-4d51-52ab-9406-8ef51d11a7ba | 2026-12-06T06:48:59.410Z | 2026-12-06T06:48:59.410Z -->

<a name="nem-b86f2ba5"></a>

## NEM · P0 | SRV-03 · SRV-P06b · Nemisis advanceMatch an einen deterministischen Tick-Systemgraph anbinden

**Offen** · Priorität `high` · Stufe 20 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · SRV-P06a · Isolierte MatchInstance und immutable Simulation Snapshots definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-eaff4db6) · [ENG · SRV-P07a · Gemeinsames Simulation Timing Profile mit Sekunden-zu-Ticks-Vertrag](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-6579f5ae) · [ENG · Desired Motion / Resolved Collision als generischen Character-Vertrag schneiden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-e8930e09) · [ENG · Canonical Physics State, deterministische Hashes und historische Query-Snapshots](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-146543f4) · [NEM · Kanonischen Movement State und vollständige Prediction Serialization migrieren](MOV.md#nem-9b0d04d7) · [NEM · Simultaneous Gameplay Resolution als explizite Match-Regel definieren](NET.md#nem-3202f4a6) · [ENG · CORE-P06e · System Graph Execution, Parallel Batches und deterministischen Publish-Vertrag implementieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-9f23abff)

**Direkte Folgeaufgaben**  [ENG · SRV-P08b · Single-writer Server Job- und Snapshot-Publish-Vertrag evaluieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-fede2200) · [ENG · SRV-P09b · Autoritativen Headless Replay Runner und Checkpoint-Contract entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-4d679af2) · [NEM · ANM-P09c · Gameplay Pose in NET Hitbox-/SRV-Consumer anbinden](ANM.md#nem-807e4596) · [ENG · GPL-P01b · Schmalen GameplayTickContext und gemeinsame System-Ports definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-fa7adce2) · [NEM · GPL-P08b · Gemeinsame GPL-Commit-Phasen in Nemisis Match/Training integrieren](GPL.md#nem-0cdadc6a)

**Bestand / Quellcode:** advanceMatch simuliert alle Spieler, erfasst History und wendet anschließend Gameplay-Ergebnisse in Slot-Reihenfolge an. NET-10 entscheidet Gleichzeitigkeit; PHY/MOV liefern bestätigte Motion. SRV integriert die Systemphasen, nicht erneut deren Policies.

**Technische Umsetzung:**

- [ ] Begin/Commands, Kinematic Preparation, Desired Motion, Collision, Gameplay, Pose/History und Publish als Phasen dokumentieren. <!-- 0504a945-437a-5b20-9244-2bca43d21b2d -->
- [ ] Bestehende Bewegung und Matchregeln zuerst mechanisch in den Phasen erhalten. <!-- f5c793e5-6ec1-5bb3-a289-c8f67ae0bd50 -->
- [ ] NET-10 Event-Konfliktentscheidung über eindeutige Commit-Phase konsumieren. <!-- 858523f4-b136-597f-841f-b67e839e92e4 -->
- [ ] Read-only Replication Snapshot nach bestätigtem Tick veröffentlichen; keine IO/DB in der Simulation. <!-- 7ae27bb5-f558-523e-ab6a-bfdc7da46883 -->
- [ ] Private Host und Dedicated Host per identischem Command Replay auf gleiche State-Hashes prüfen. <!-- ea80a557-4487-51d3-9172-dedee3d4f236 -->

**Abnahme:** SRV-T02/T17/T20/T22: deterministische Phasen und gemeinsame Simulation; Gameplay-Änderungen separat abnehmen.

**Abhängigkeiten:** ENG · P0 · SRV-03 · Isolierte MatchInstance und immutable Simulation Snapshots definieren; ENG · P0 · SRV-02 · Gemeinsames Simulation Timing Profile mit Sekunden-zu-Ticks-Vertrag; ENG · P0 | PHY-04 · Desired Motion / Resolved Collision als generischen Character-Vertrag schneiden; ENG · P0 | PHY-09 · Canonical Physics State, deterministische Hashes und historische Query-Snapshots; NEM · P0 | MOV-09 · Kanonischen Movement State und vollständige Prediction Serialization migrieren; NEM · P0 | NET-10 · Simultaneous Gameplay Resolution als explizite Match-Regel definieren

**Quellen (gepinnt):**
- [game/src/net/MatchSimulation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchSimulation.cpp)
- [game/src/net/MatchRules.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchRules.cpp)
- [game/src/net/FacilityMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatch.cpp)
- [game/src/net/PrivateMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/PrivateMatch.cpp)
- [engine/include/novacore/ecs/World.hpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/ecs/World.hpp)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-Nachweis. Audit 06.12.2026; Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Game 2abcee7e51987c221c7bb60c9b6f2874d54ce116; Consumer-Pin 4957f2de14a10a8a49c74bc18d77e3904e5375bf vor Integration prüfen.

**GPL-Consumer-Vertrag (06.12.2026, geplant):** GPL Intent/Action/Effect/Rules Commit in vorhandene Tick-Systemphasen integrieren, keine zweite Clock.

**CORE Consumer-Ergänzung · 06.12.2026:** Kanonischen SRV Tick-Systemgraph über CORE SystemDescriptor/Access/Execution und Structural Commit ausführen; advanceMatch-Fachreihenfolge bleibt SRV/GPL/NET.

**Weitere Teilschritte**

- [ ] GPL Intent/Action/Effect/Rules Commit in vorhandene Tick-Systemphasen integrieren, keine zweite Clock. <!-- 19525f56-0c52-51e6-911f-3f49ceb79aae -->
- [ ] Kanonischen SRV Tick-Systemgraph über CORE SystemDescriptor/Access/Execution und Structural Commit ausführen; advanceMatch-Fachreihenfolge bleibt SRV/GPL/NET. <!-- 3361e9bb-58d6-5486-ae51-3c242816be2f -->

`b86f2ba5-e3a4-54c5-843d-4105002cd16f` · `Nemisis` · `dedicated-server` · `SRV-03` · `aaa-plan`
<!-- Nexus 3b8af384-6bf6-5b50-9dd2-542a8d0e2a2f | 2026-12-06T06:48:59.410Z | 2026-12-06T11:26:50.395Z -->

<a name="nem-a6cd608d"></a>

## NEM · P0 | SRV-04 · SRV-P04a · Allocation-, Lobby- und Ready-Deadlines ergänzen

**Offen** · Priorität `high` · Stufe 21 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · SRV-P03b · Process-, Match- und Session-Lifecycle mit validierten Transitionen trennen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-446cbe16) · [NEM · SRV-P03a · HostedRound mechanisch in Runtime-, Match- und Transport-Verantwortungen schneiden](#nem-d028d569) · [NEM · Match Compatibility Manifest und Ready-/Lifecycle-Integration](NET.md#nem-5f802b07)

**Direkte Folgeaufgaben**  [NEM · SRV-P04b · Match Roster, Slot Reservation und Team-Zuordnung validieren](#nem-7fc66a8b)

**Bestand / Quellcode:** Alle Slots müssen Token und Ready besitzen, bevor der Timer läuft; grafischer Client wartet auf eingereichten Map-Frame und gestaffelte Remote-Ressourcen. Peer Timeout 8 s, aber keine gesamte Lobby Deadline. NET-03 bleibt Owner des Compatibility/Ready-Wire-Vertrags.

**Technische Umsetzung:**

- [ ] Bestehende Ready Barrier und Lobby-Heartbeat-Regressions erhalten. <!-- 56b13422-603c-5bfc-9f4e-7e7f9c1b10a2 -->
- [ ] Explizite Allocation/Connect/Content Ready/Start Deadlines als validiertes Server Profile definieren. <!-- e11b29d8-18a8-53c3-9bbf-696c2fb1aed4 -->
- [ ] Privaten Community-Waiting-Modus von reserviertem Competitive Match unterscheiden. <!-- 07baf03e-0cde-5adf-8250-93c5e2896d58 -->
- [ ] Roster unvollständig, Ready spät, Peer ersetzt, Map-Mismatch und Timeout eindeutig behandeln. <!-- c3925304-ff85-5335-b62d-64626e3724b0 -->
- [ ] Ready-State und Grund an Client/Monitoring veröffentlichen, keine Render-Bereitschaft serverseitig vortäuschen. <!-- 4367abb6-f0cd-5470-9b87-14dfefafa12c -->

**Abnahme:** SRV-T08/T09: Timer bleibt bis bestätigtem Start stehen; unvollständige reservierte Lobby endet definiert; keine erfundenen Standardfristen.

**Abhängigkeiten:** ENG · P0 · SRV-04 · Process-, Match- und Session-Lifecycle mit validierten Transitionen trennen; NEM · P0 · SRV-01 · HostedRound mechanisch in Runtime-, Match- und Transport-Verantwortungen schneiden; NEM · P0 | NET-03 · Match Compatibility Manifest und Ready-/Lifecycle-Integration

**Quellen (gepinnt):**
- [game/src/net/FacilityMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatch.cpp)
- [game/src/net/FacilityMatchClient.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatchClient.cpp)
- [game/src/GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)
- [game/src/net/GameAppMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp)
- [tests/hosted_match.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/hosted_match.py)
- [tests/match_lobby_timeout_tests.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/match_lobby_timeout_tests.cpp)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-Nachweis. Audit 06.12.2026; Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Game 2abcee7e51987c221c7bb60c9b6f2874d54ce116; Consumer-Pin 4957f2de14a10a8a49c74bc18d77e3904e5375bf vor Integration prüfen.

`a6cd608d-a110-5b18-a4ab-84c314a7e29c` · `Nemisis` · `dedicated-server` · `SRV-04` · `aaa-plan`
<!-- Nexus c9e7315d-5572-534c-9e75-01bd45fd6791 | 2026-12-06T06:48:59.410Z | 2026-12-06T06:48:59.410Z -->

<a name="nem-7fc66a8b"></a>

## NEM · P1 | SRV-04 · SRV-P04b · Match Roster, Slot Reservation und Team-Zuordnung validieren

**Offen** · Priorität `mid` · Stufe 22 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · SRV-P03b · Process-, Match- und Session-Lifecycle mit validierten Transitionen trennen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-446cbe16) · [NEM · SRV-P04a · Allocation-, Lobby- und Ready-Deadlines ergänzen](#nem-a6cd608d) · [ENG · Geschützte Session-, Connection- und Epoch-Verträge integrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/NET.md#eng-19ca9db9)

**Direkte Folgeaufgaben**  [NEM · SRV-P04c · Playing Disconnect und Reconnect als Match-Policy integrieren](#nem-8c137f18) · [ENG · SRV-P10a · Server Instance Inventory und Allocation Lifecycle entwerfen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-ac601b83) · [ENG · GPL-P03c · Character-Archetype, Possession und Life-Generation-Vertrag schneiden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-8652600d) · [ENG · GPL-P08c · Game Mode Interface und explizite Team Identity schneiden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-3b417de8)

**Bestand / Quellcode:** Join-Reihenfolge vergibt Slots und Teams alternieren per slot % 2. Langfristig braucht ein zugeteilter Match stabile Reservation, Identität, Team und Slot unabhängig vom Endpoint. Kein eigenständiger Account-Service in diesem Slice.

**Technische Umsetzung:**

- [ ] Roster-Datenvertrag mit MatchInstanceId, Player Identity, Team, Slot und Reservation definieren. <!-- cbf8a071-2638-556a-9892-9d263ea5980f -->
- [ ] Map-Kapazität und eindeutige Slots vor Admission validieren; Direct-Connect-Fallback erhalten. <!-- ebb98201-e270-5c86-8ccd-c452361aac29 -->
- [ ] Session Tickets über NET-Vertrag konsumieren, keine IP-Adresse als Identität. <!-- 1931ff23-2a9b-522d-ba72-7fa50429c33c -->
- [ ] Doppelte Reservation, falsche Epoch, Teamwechsel und konkurrierende Admission ablehnen. <!-- 7598bab6-55e9-54f6-a87d-aa8977526275 -->
- [ ] Party-/Team-Balance als spätere Game-/Backend-Policy dokumentieren. <!-- 60772fdd-3005-55f1-a383-b4b881e02a76 -->

**Abnahme:** SRV-T08/T11/T12/T26: keine doppelt belegten Slots, konsistente reservierte Teams und gültige Direct-Connect-Legacy-Pfade.

**Abhängigkeiten:** ENG · P0 · SRV-04 · Process-, Match- und Session-Lifecycle mit validierten Transitionen trennen; NEM · P0 · SRV-04 · Allocation-, Lobby- und Ready-Deadlines ergänzen; ENG · P1 | NET-03 · Geschützte Session-, Connection- und Epoch-Verträge integrieren

**Quellen (gepinnt):**
- [game/src/net/FacilityMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatch.cpp)
- [game/src/net/MatchRules.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchRules.cpp)
- [game/src/net/LoreMatchLayout.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/LoreMatchLayout.cpp)
- [assets/maps/multiplayer/helion.match](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/assets/maps/multiplayer/helion.match)
- [assets/maps/multiplayer/nysa.match](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/assets/maps/multiplayer/nysa.match)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-Nachweis. Audit 06.12.2026; Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Game 2abcee7e51987c221c7bb60c9b6f2874d54ce116; Consumer-Pin 4957f2de14a10a8a49c74bc18d77e3904e5375bf vor Integration prüfen.

**GPL-Consumer-Vertrag (06.12.2026, geplant):** Explizite Participant-/Team-Identity in Game Mode Rules konsumieren; bestehendes Roster bleibt kanonisch.

**Weitere Teilschritte**

- [ ] Explizite Participant-/Team-Identity in Game Mode Rules konsumieren; bestehendes Roster bleibt kanonisch. <!-- 70e46ad4-fbd4-5dd7-a416-9e07bb1ebb5e -->

`7fc66a8b-bd50-5b64-ba1f-af532caa5262` · `Nemisis` · `dedicated-server` · `SRV-04` · `aaa-plan`
<!-- Nexus c21e39e8-36e2-5981-b516-27801e17cc07 | 2026-12-06T06:48:59.410Z | 2026-12-06T10:18:02.646Z -->

<a name="nem-8c137f18"></a>

## NEM · P0 | SRV-04 · SRV-P04c · Playing Disconnect und Reconnect als Match-Policy integrieren

**Offen** · Priorität `high` · Stufe 23 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · SRV-P03b · Process-, Match- und Session-Lifecycle mit validierten Transitionen trennen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-446cbe16) · [NEM · SRV-P04b · Match Roster, Slot Reservation und Team-Zuordnung validieren](#nem-7fc66a8b) · [ENG · Geschützte Session-, Connection- und Epoch-Verträge integrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/NET.md#eng-19ca9db9) · [NEM · NET-P02b · Match Command Gaps und Pending-Queue-Recovery korrigieren](NET.md#nem-dbe38394) · [ENG · Message Delivery Classes und getrennte ACK-Ebenen schneiden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/NET.md#eng-6dc80feb)

**Direkte Folgeaufgaben**  [NEM · SRV-P01c · Server Production Readiness, Capacity/Soak/Recovery und Owner-Gates abnehmen](#nem-c9fdbf0f)

**Bestand / Quellcode:** Waiting Peer nach 8 s freigeben, Playing Peer unterbricht heute die gesamte Runde. Playing lastSeen folgt akzeptierten Commands; ohne neue/pending Commands fehlt separater Heartbeat in diesem Pfad. NET liefert geschützte Session/Transport und Command Recovery.

**Technische Umsetzung:**

- [ ] Transport, Player Session und Match Policy trennen; Connection Heartbeat unabhängig von Gameplay Input konsumieren. <!-- cedcdcd6-13de-56c3-a1b5-651b437df4c4 -->
- [ ] Slot während definierter Reconnect-Frist reservieren, fehlende Eingaben über NET-Policy neutralisieren. <!-- 3a6744cf-bcc9-5ffd-aa3c-351914fa5fed -->
- [ ] Reconnect über gültige Identität/Epoch/Life prüfen und aktuellen Full State samt neuem Prediction Window liefern. <!-- d21f70f2-f6d9-5ad4-91b1-e0b77f4b2da1 -->
- [ ] Timeout-, Abandon- und Infrastrukturabbruch-Policy mit Owner abstimmen; keine Balance-Änderung ohne Gate. <!-- 80158592-81bb-5466-8e23-c84c38cbc020 -->
- [ ] Unterbrechung, Reconnect nach Lebenswechsel, alte Nachrichten und Timeout in 1v1/6v6 testen. <!-- 5494962b-5924-5b8b-8418-7dd2974e9414 -->

**Abnahme:** SRV-T10–12: kein versehentlicher Match-Abbruch bei erlaubter Recovery; keine Übernahme alten Clientzustands.

**Abhängigkeiten:** ENG · P0 · SRV-04 · Process-, Match- und Session-Lifecycle mit validierten Transitionen trennen; NEM · P1 · SRV-04 · Match Roster, Slot Reservation und Team-Zuordnung validieren; ENG · P1 | NET-03 · Geschützte Session-, Connection- und Epoch-Verträge integrieren; NEM · P0 | NET-01 · NET-P02b · Match Command Gaps und Pending-Queue-Recovery korrigieren; ENG · P0 | NET-03 · Message Delivery Classes und getrennte ACK-Ebenen schneiden

**Quellen (gepinnt):**
- [game/src/net/FacilityMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatch.cpp)
- [game/src/net/FacilityMatchClient.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatchClient.cpp)
- [game/src/net/MatchSimulation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchSimulation.cpp)
- [game/include/nemisis/net/FacilityMatch.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/net/FacilityMatch.hpp)
- [tests/match_lobby_timeout_tests.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/match_lobby_timeout_tests.cpp)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-Nachweis. Audit 06.12.2026; Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Game 2abcee7e51987c221c7bb60c9b6f2874d54ce116; Consumer-Pin 4957f2de14a10a8a49c74bc18d77e3904e5375bf vor Integration prüfen.

`8c137f18-c54c-504c-8184-e8ad59ca3ce9` · `Nemisis` · `dedicated-server` · `SRV-04` · `aaa-plan`
<!-- Nexus 0c6eb254-0df5-5c37-bd12-13c59a5f4a7a | 2026-12-06T06:48:59.410Z | 2026-12-06T06:48:59.410Z -->

<a name="nem-b346d109"></a>

## NEM · P1 | SRV-04 · SRV-P06c · Autoritative Spawn- und Respawn-Validierung erweitern

**Offen** · Priorität `mid` · Stufe 20 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · SRV-P06a · Isolierte MatchInstance und immutable Simulation Snapshots definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-eaff4db6) · [ENG · Gemeinsame Ray-/Shape-/Overlap-Query-API mit Filter und Fehlerstatus schneiden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-d7a18692) · [ENG · Character-/Dynamic-Body- und Character-Pair-Policies definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-d91b1305) · [ENG · PHY-P10a · Cooked Collision Shapes laden und World/Server anbinden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-f1fec137)

**Direkte Folgeaufgaben**  [ENG · GPL-P03c · Character-Archetype, Possession und Life-Generation-Vertrag schneiden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-8652600d) · [NEM · GPL-P03d · Lokale Reset- und Match-Respawn-Operationen zusammenführen](GPL.md#nem-f18c2241) · [ENG · WLD-P09c · Authored Spawn-/Traversal-Profile und Clearance-Reports bereitstellen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/WLD.md#eng-a094bcf2)

**Bestand / Quellcode:** Lore-Layouts validieren Slots, endliche Position/Yaw, Capsule-Overlap und beim Arena-Bau Boden/Collision. spawn() weist feste Positionen zu; aktuelle Dynamic Occupancy wird dort nicht allgemein neu bewertet. Gameplay-Balance bleibt Game-Policy.

**Technische Umsetzung:**

- [ ] Spawn Candidates über gekochte Map-/Layout-Revision und stabile IDs laden. <!-- 3476ac79-f14b-5b4a-aacf-ddefc410dc2b -->
- [ ] Clearance, Support, Bounds und relevante dynamische Bodies zum bestätigten Tick prüfen. <!-- 8ea9a827-ba6c-5d78-9836-f72128bfd10e -->
- [ ] Occupancy/Player Interaction aus PHY-Policy und Spawn-Schutz aus Gameplay übernehmen. <!-- 70ed0e08-9e8e-5ced-a0f0-10fd312d93c2 -->
- [ ] Deterministisch alternative gültige Candidates beziehungsweise kontrollierten Fail-State auswählen. <!-- a971f18d-f244-5d2f-906a-1c57b080795d -->
- [ ] Helion/Nysa-Roster, belegte/ungültige Spawns, Rotation und Lebensgeneration testen. <!-- 80043c11-db38-5ada-ae7d-ad2f5991f4d6 -->

**Abnahme:** SRV-T18: kein ungültiger Spawn im definierten aktuellen World State; bestehende Spawn- und Movement-Tests erhalten.

**Abhängigkeiten:** ENG · P0 · SRV-03 · Isolierte MatchInstance und immutable Simulation Snapshots definieren; ENG · P0 | PHY-03 · Gemeinsame Ray-/Shape-/Overlap-Query-API mit Filter und Fehlerstatus schneiden; ENG · P1 | PHY-06 · Character-/Dynamic-Body- und Character-Pair-Policies definieren; ENG · P1 | PHY-10 · PHY-P10a · Cooked Collision Shapes laden und World/Server anbinden

**Quellen (gepinnt):**
- [game/src/net/MatchRules.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchRules.cpp)
- [game/src/net/LoreMatchLayout.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/LoreMatchLayout.cpp)
- [game/src/net/MatchSimulation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchSimulation.cpp)
- [assets/maps/multiplayer/helion.match](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/assets/maps/multiplayer/helion.match)
- [assets/maps/multiplayer/nysa.match](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/assets/maps/multiplayer/nysa.match)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-Nachweis. Audit 06.12.2026; Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Game 2abcee7e51987c221c7bb60c9b6f2874d54ce116; Consumer-Pin 4957f2de14a10a8a49c74bc18d77e3904e5375bf vor Integration prüfen.

**GPL-Consumer-Vertrag (06.12.2026, geplant):** Spawn Candidate bleibt SRV/PHY; GPL Character-Life/Inventory-Init wird erst nach gültigem Candidate committed.

World Deep Dive 06.12.2026 · Ergänzung (WLD, offen):
WLD SpawnDefinition/team/group/clearance profile und actual seam/overlap/respawn validation aus canonical gameplay package konsumieren.

**Weitere Teilschritte**

- [ ] Spawn Candidate bleibt SRV/PHY; GPL Character-Life/Inventory-Init wird erst nach gültigem Candidate committed. <!-- b85084a4-3a09-5931-b0a0-e7d2ab233617 -->
- [ ] WLD SpawnDefinition/team/group/clearance profile und actual seam/overlap/respawn validation aus canonical gameplay package konsumieren. <!-- 3a0f3ee6-6785-5e43-96d9-c5fb17866e29 -->

`b346d109-b310-52df-bbc1-8c890649e7ce` · `Nemisis` · `dedicated-server` · `SRV-04` · `aaa-plan`
<!-- Nexus 32faa029-af29-528a-b7f6-7fc42a1bad02 | 2026-12-06T06:48:59.410Z | 2026-12-06T13:18:24.828Z -->

<a name="nem-fc773f4e"></a>

## NEM · P0 | SRV-04 · SRV-P03c · Immutable Match Result und terminale Zustandszustellung definieren

**Offen** · Priorität `high` · Stufe 23 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · SRV-P03b · Process-, Match- und Session-Lifecycle mit validierten Transitionen trennen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-446cbe16) · [ENG · Message Delivery Classes und getrennte ACK-Ebenen schneiden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/NET.md#eng-6dc80feb) · [NEM · Autoritative Gameplay Event IDs und Prediction-/Feedback-Dedup integrieren](NET.md#nem-281b54ec) · [NEM · Simultaneous Gameplay Resolution als explizite Match-Regel definieren](NET.md#nem-3202f4a6)

**Direkte Folgeaufgaben**  [ENG · SRV-P04d · Bounded Result Outbox und idempotente Übergabe vorbereiten](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-2ccbe5de) · [ENG · SRV-P03e · Stop-Token, Drain und RAII-Shutdown-Vertrag implementieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-cbdaae7b)

**Bestand / Quellcode:** Finished sendet ungefähr alle vier Pulses, endet nach 40 terminalen Pulses (~0,667 s bei 60 Hz), ohne explizite Result-Bestätigung oder Persistenz. Match End bei Timer oder Score. Result-Gründe und Fairness-Regeln gemeinsam mit Game und NET festlegen.

**Technische Umsetzung:**

- [ ] MatchResult mit MatchInstanceId, Epoch, Build/Manifest, End Tick, Result Reason und bestätigtem Team-/Player-State definieren. <!-- 1e05cab5-e411-5015-b8b0-a5051f99f7ac -->
- [ ] Score/Timer/Tie/Interrupt/Infrastructure Failure als eindeutige Endgründe modellieren. <!-- 21625297-a2cb-5a62-8384-e9d396b3cef0 -->
- [ ] Logisch genau einmal finalisieren, danach keine Gameplay-Mutation erlauben. <!-- 2a585692-1d0e-533b-b739-25902c9efccb -->
- [ ] Zuverlässigen Delivery-/Receipt-Vertrag aus NET verwenden; bei Verlust Ergebnis abrufbar halten. <!-- 2cc99ee7-3220-523e-8504-4f1691b84ca0 -->
- [ ] Terminal Packet Loss, erneute Abfrage, Round Rotation und doppelte Events prüfen. <!-- 1cbe953b-f0c2-51db-9d6c-60d3b48fa133 -->

**Abnahme:** SRV-T13/T14/T17: finaler State bleibt unveränderlich und nachvollziehbar auch nach verlorenem Endpaket.

**Abhängigkeiten:** ENG · P0 · SRV-04 · Process-, Match- und Session-Lifecycle mit validierten Transitionen trennen; ENG · P0 | NET-03 · Message Delivery Classes und getrennte ACK-Ebenen schneiden; NEM · P1 | NET-05 · Autoritative Gameplay Event IDs und Prediction-/Feedback-Dedup integrieren; NEM · P0 | NET-10 · Simultaneous Gameplay Resolution als explizite Match-Regel definieren

**Quellen (gepinnt):**
- [game/src/net/FacilityMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatch.cpp)
- [game/src/net/FacilityMatchClient.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatchClient.cpp)
- [game/src/net/MatchSimulation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchSimulation.cpp)
- [game/include/nemisis/net/FacilityMatch.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/net/FacilityMatch.hpp)
- [game/src/net/FacilityMatchCodec.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatchCodec.cpp)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-Nachweis. Audit 06.12.2026; Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Game 2abcee7e51987c221c7bb60c9b6f2874d54ce116; Consumer-Pin 4957f2de14a10a8a49c74bc18d77e3904e5375bf vor Integration prüfen.

`fc773f4e-d0c5-5037-bb61-baa7a820a4b4` · `Nemisis` · `dedicated-server` · `SRV-04` · `aaa-plan`
<!-- Nexus fa552d1a-a92b-5b60-9cfd-bacbbc177d12 | 2026-12-06T06:48:59.410Z | 2026-12-06T06:48:59.410Z -->

<a name="nem-666daea3"></a>

## NEM · P1 | SRV-05 · SRV-P05b · Gameplay Eye Geometry von Camera Presentation isolieren

**Offen** · Priorität `mid` · Stufe 21 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · SRV-P05a · Engine Target-Abhängigkeiten und Server-only Build-Grenzen schneiden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-3e317ec3) · [NEM · Bestätigte Stance Height und Landing Events in Nemisis übernehmen](MOV.md#nem-9a71f2a1) · [NEM · MOV-P09b · Collision-aware Camera Travel und visuelle Reconciliation verbessern](MOV.md#nem-6c46614c) · [NEM · NET-P09 · Gameplay-Hitbox-Rig/Gameplay-Pose als Match-Consumer integrieren](NET.md#nem-62c563a0)

**Direkte Folgeaufgaben**  [NEM · SRV-P05d · Eigenständiges Linux-x86-64 Release Package und Clean-Install-Test herstellen](#nem-5668f6c4) · [NEM · ANM-P06c · Gemeinsame Body-/Arms-/Eye-/Equipment Pose Publication konsolidieren](ANM.md#nem-99a2caad)

**Bestand / Quellcode:** nemisis_match kompiliert PlayerCameraRig.cpp; der Host braucht gameplayEyePosition, nicht Head Bob/FOV/Roll/visuelle Reconciliation. MOV besitzt Camera-/Stance-Verträge, NET besitzt Gameplay-Pose.

**Technische Umsetzung:**

- [ ] Gameplay Eye Position und autoritative View Basis als presentation-unabhängige API extrahieren. <!-- 5e3d1c35-a8ed-5822-81d9-cb77c628ffe2 -->
- [ ] Aufrufer MatchRules, PrivateMatch und lokale Presentation kompatibel migrieren. <!-- 71086334-a566-5a60-a25c-b817a7006221 -->
- [ ] Bestätigte Capsule Height/Stance aus PHY/MOV verwenden, keine Render-/IK-Pose als Autorität. <!-- fe8afe22-fabd-58bf-8737-6af874d4723e -->
- [ ] Reduzierte CPU Gameplay-Pose über NET-/Animation-Vertrag einbinden; kein GPU Skinning im Host. <!-- 717589b3-82e5-5f3e-99ef-3a378f6dc0b1 -->
- [ ] Identische Eye-/View- und Gameplay-Query-Fixtures in Headless und Client prüfen. <!-- a19a59ac-1f2a-59bd-9859-22521e1483dc -->

**Abnahme:** SRV-T19/T20: keine unbeabsichtigte Änderung an Eye Geometry und Prediction; keine Render-Abhängigkeit im Gameplay-Vertrag.

**Abhängigkeiten:** ENG · P1 · SRV-05 · Engine Target-Abhängigkeiten und Server-only Build-Grenzen schneiden; NEM · P0 | MOV-04 · Bestätigte Stance Height und Landing Events in Nemisis übernehmen; NEM · P1 | MOV-08 · MOV-P09b · Collision-aware Camera Travel und visuelle Reconciliation verbessern; NEM · P1 | NET-10 · NET-P09 · Gameplay-Hitbox-Rig/Gameplay-Pose als Match-Consumer integrieren

**Quellen (gepinnt):**
- [cmake/FacilityMatch.cmake](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/cmake/FacilityMatch.cmake)
- [game/src/net/MatchRules.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchRules.cpp)
- [game/src/net/PrivateMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/PrivateMatch.cpp)
- [game/src/net/GameAppMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-Nachweis. Audit 06.12.2026; Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Game 2abcee7e51987c221c7bb60c9b6f2874d54ce116; Consumer-Pin 4957f2de14a10a8a49c74bc18d77e3904e5375bf vor Integration prüfen.

`666daea3-9b9d-5d47-ad34-312d0397015f` · `Nemisis` · `dedicated-server` · `SRV-05` · `aaa-plan`
<!-- Nexus 04391214-1265-5863-b27e-c8d15b8c0a4b | 2026-12-06T06:48:59.410Z | 2026-12-06T06:48:59.410Z -->

<a name="nem-1efc27fe"></a>

## NEM · P0 | SRV-06 · SRV-P05c · Expliziten Server Package Root und Gameplay-Manifest-Consumer anbinden

**Offen** · Priorität `high` · Stufe 21 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · Versionierte Asset-Packages und Client-/Server-Closure pilotieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AST.md#eng-adb82a30) · [ENG · PHY-P10a · Cooked Collision Shapes laden und World/Server anbinden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-f1fec137) · [NEM · Match Compatibility Manifest und Ready-/Lifecycle-Integration](NET.md#nem-5f802b07) · [NEM · MOV-P07b · Gemeinsame Training-/Match-Profile und Compatibility Gate anbinden](MOV.md#nem-7f40aa9a)

**Direkte Folgeaufgaben**  [NEM · SRV-P05d · Eigenständiges Linux-x86-64 Release Package und Clean-Install-Test herstellen](#nem-5668f6c4) · [ENG · SRV-P05g · Server Runtime-, Scheduler- und unabhängige SDK-/Package-Gates abnehmen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-e6e28aaf) · [NEM · GPL-P09a · GPL Definition Closure in vorhandenes Match Compatibility Manifest integrieren](GPL.md#nem-ae86e681) · [ENG · WLD-P09a · Gameplay-/Visual-World-Package und getrennte Revisionsverträge spezifizieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/WLD.md#eng-776a2f5e) · [NEM · WLD-P09d · Nemisis World-Package-Adapter und Gameplay-Fingerprint-Parität integrieren](WLD.md#nem-b645f5f8)

**Bestand / Quellcode:** Helion/Nysa nutzen relative assets/maps/prototypes/*.map und multiplayer/*.match. CMake kopiert vier Gameplay-Dateien. Alle Rotation Maps werden vor Socket-Bind geladen; fehlendes Nysa-Asset muss vor MATCH_LISTEN scheitern. AST besitzt bereits Cooking/Closure, NET das Compatibility Manifest.

**Technische Umsetzung:**

- [ ] Expliziten Package Root und versionierten Gameplay Closure aus AST lesen, CWD nicht als implizite Autorität. <!-- fe7590cf-5f14-59e9-ad8e-16fc5e4906ce -->
- [ ] Map, Spawns, Surface Types, Collision, Hitbox Rig, Movement, Abilities und Rules validieren und Hash prüfen. <!-- bba0fdc2-3efe-5802-af4b-90f43014687e -->
- [ ] Aktuelle Legacy-Map-Pfade als kontrollierten Development-Modus erhalten; keine Render-Assets als Serverpflicht. <!-- 21f4e0e6-8bd1-517f-ba4a-4249812bfb02 -->
- [ ] File-/Shape-/Collider-/Grid-/Memory-Limits vor Loading/Allocation prüfen; transaktionale Ablehnung. <!-- f3984ff2-cb6a-581b-98b1-6b8ed3200146 -->
- [ ] Clean-CWD, missing/corrupt/mismatch package und unsupported Rotation ohne falsches Ready testen. <!-- 61c84638-1f85-5ee9-9080-459fc56810fe -->

**Abnahme:** SRV-T06/T07/T19: Host startet unabhängig vom Checkout mit passender Closure; alle Negativfälle scheitern eindeutig.

**Abhängigkeiten:** ENG · P0 | AST-06 · Versionierte Asset-Packages und Client-/Server-Closure pilotieren; ENG · P1 | PHY-10 · PHY-P10a · Cooked Collision Shapes laden und World/Server anbinden; NEM · P0 | NET-03 · Match Compatibility Manifest und Ready-/Lifecycle-Integration; NEM · P0 | MOV-09 · MOV-P07b · Gemeinsame Training-/Match-Profile und Compatibility Gate anbinden

**Quellen (gepinnt):**
- [cmake/FacilityMatch.cmake](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/cmake/FacilityMatch.cmake)
- [game/src/net/LoreMatchLayout.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/LoreMatchLayout.cpp)
- [game/src/dev/GreyboxWorld.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/dev/GreyboxWorld.cpp)
- [game/src/net/MatchRules.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchRules.cpp)
- [game/src/net/MatchCommandLine.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchCommandLine.cpp)
- [cmake/StageRuntimeData.cmake](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/cmake/StageRuntimeData.cmake)
- [tests/hosted_match.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/hosted_match.py)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-Nachweis. Audit 06.12.2026; Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Game 2abcee7e51987c221c7bb60c9b6f2874d54ce116; Consumer-Pin 4957f2de14a10a8a49c74bc18d77e3904e5375bf vor Integration prüfen.

**GPL-Consumer-Vertrag (06.12.2026, geplant):** GPL Gameplay Closure im Package Root und Manifest-Consumer prüfen; kein Content-Schema duplizieren.

World Deep Dive 06.12.2026 · Ergänzung (WLD, offen):
Gameplay closure aus WLD/AST, no render assets, exact package root and map revision; missing critical file fails before readiness.

**Weitere Teilschritte**

- [ ] GPL Gameplay Closure im Package Root und Manifest-Consumer prüfen; kein Content-Schema duplizieren. <!-- 22bcccd8-7805-549b-9e3b-e317d65fad6f -->
- [ ] Gameplay closure aus WLD/AST, no render assets, exact package root and map revision; missing critical file fails before readiness. <!-- bb4b268f-7e51-521b-afcf-8df247082c86 -->

`1efc27fe-1918-5eee-8b63-e10291d4633c` · `Nemisis` · `dedicated-server` · `SRV-06` · `aaa-plan`
<!-- Nexus 6bb5c4a9-9e64-5906-b1eb-f26cad34978d | 2026-12-06T06:48:59.410Z | 2026-12-06T13:18:24.828Z -->

<a name="nem-923f7317"></a>

## NEM · P1 | SRV-07 · SRV-P08c · CPU Scheduling und Multi-Process Capacity Benchmark durchführen

**Offen** · Priorität `mid` · Stufe 21 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [NEM · SRV-P01b · Server-Ressourcenbaseline und System-Slices erfassen](#nem-9b86fe40) · [ENG · SRV-P08a · Server Memory Scope, Allocator-Budgets und High-Water Telemetrie definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-612691ea) · [ENG · SRV-P07a · Gemeinsames Simulation Timing Profile mit Sekunden-zu-Ticks-Vertrag](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-6579f5ae) · [NEM · NET-P10a · Bestehenden UDP-Impairment-Relay für reproduzierbare Profile ausbauen](NET.md#nem-ef396702)

**Direkte Folgeaufgaben**  [NEM · SRV-P05f · OCI Container und versionierte Release-/Rollback-Runbooks evaluieren](#nem-ded0b173) · [ENG · SRV-P10a · Server Instance Inventory und Allocation Lifecycle entwerfen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-ac601b83) · [NEM · SRV-P01c · Server Production Readiness, Capacity/Soak/Recovery und Owner-Gates abnehmen](#nem-c9fdbf0f)

**Bestand / Quellcode:** Ein Match pro Prozess/Port ist aktueller Host-Vertrag und erste Production-Empfehlung. Historischer P99 7,4 ms ist keine mittlere CPU-Zeit und keine belastbare Dichte-Angabe. Kapazität aus tatsächlich bestandenen Laststufen ableiten.

**Technische Umsetzung:**

- [ ] 1/2/4/8 parallele Server-Prozesse auf dokumentierter Hardware mit getrennten Clients messen. <!-- 288ab037-c401-5e14-b2ea-7161bd9bdb17 -->
- [ ] CPU-Zeit, Start Lateness, Deadline Miss, RSS/PSS, Netzwerk und Ressourcenreserve erfassen. <!-- c84ca3b3-cd73-592f-98a6-c269b5bc155a -->
- [ ] OS Default versus Affinity, SMT, Worker Placement und cgroup CPU Quotas A/B vergleichen. <!-- 8f059731-a36f-5164-ba6a-13276c5da7e5 -->
- [ ] 60 Hz zunächst, 90/120/128 nur mit gleichen Profiles und erneuter Parität; Deadline- und CPU-Telemetrie getrennt. <!-- 9a86fd33-085b-5c19-8ee1-8d42a427bc3d -->
- [ ] Sichere Laststufe aus wiederholt bestandenen Gates minus dokumentierter Reserve bestimmen, keine erfundenen Hostzahlen. <!-- c5148380-9fa4-5064-85a8-37ae870ce8aa -->

**Abnahme:** SRV-T21/T22/T23/T24: Referenzkapazität samt Hardware/Map/Rate/Net/Seed/Reserve; keine Zahl aus P99 allein.

**Abhängigkeiten:** NEM · P0 · SRV-00 · Server-Ressourcenbaseline und System-Slices erfassen; ENG · P1 · SRV-06 · Server Memory Scope, Allocator-Budgets und High-Water Telemetrie definieren; ENG · P0 · SRV-02 · Gemeinsames Simulation Timing Profile mit Sekunden-zu-Ticks-Vertrag; NEM · P0 | NET-11 · NET-P10a · Bestehenden UDP-Impairment-Relay für reproduzierbare Profile ausbauen

**Quellen (gepinnt):**
- [game/src/net/FacilityMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatch.cpp)
- [tests/hosted_match.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/hosted_match.py)
- [game/src/net/LoreProfile.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/LoreProfile.cpp)
- [docs/recovery/PROGRESS.md#L1447-L1472](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/PROGRESS.md#L1447-L1472)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-Nachweis. Audit 06.12.2026; Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Game 2abcee7e51987c221c7bb60c9b6f2874d54ce116; Consumer-Pin 4957f2de14a10a8a49c74bc18d77e3904e5375bf vor Integration prüfen.

`923f7317-36c7-5bf0-a35b-c98851cc85fb` · `Nemisis` · `dedicated-server` · `SRV-07` · `aaa-plan`
<!-- Nexus e9b9e837-bf79-5bc2-b78f-8a8094549ee8 | 2026-12-06T06:48:59.410Z | 2026-12-06T06:48:59.410Z -->

<a name="nem-9edfc2fb"></a>

## NEM · P1 | SRV-08 · SRV-P04e · Runtime-Failure-Klassifikation und begrenzte Management-Hooks integrieren

**Offen** · Priorität `mid` · Stufe 25 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · SRV-P03d · Server Health, Readiness und Simulation Liveness definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-a324c1a7) · [ENG · SRV-P03e · Stop-Token, Drain und RAII-Shutdown-Vertrag implementieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-cbdaae7b) · [ENG · SRV-P04d · Bounded Result Outbox und idempotente Übergabe vorbereiten](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-2ccbe5de) · [NEM · SRV-P02d · Host-Überlastungs- und Deadline-Recovery-Policy anbinden](#nem-7ac8578b) · [ENG · Geschützte Session-, Connection- und Epoch-Verträge integrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/NET.md#eng-19ca9db9)

**Direkte Folgeaufgaben**  [NEM · SRV-P05e · systemd Host Supervisor, Berechtigungs- und Shutdown-Profil pilotieren](#nem-1ee53831) · [NEM · SRV-P10b · Fleet Controller, Ready Reserve und Rolling Update als Pilot evaluieren](#nem-adf68b53) · [NEM · SRV-P01c · Server Production Readiness, Capacity/Soak/Recovery und Owner-Gates abnehmen](#nem-c9fdbf0f)

**Bestand / Quellcode:** Startup-Exceptions werden in CLI klassifiziert; aktiver Match-Fehler, Supervisor Replacement und administrative Drain-Regeln sind noch keine vollständige Production Policy. Kein ungeschütztes öffentliches RCON.

**Technische Umsetzung:**

- [ ] Asset/Bind/Config/Simulation/Service/Process Failure als unterschiedliche Gründe behandeln. <!-- 94f3a804-9c0a-58e3-b166-f59c83059833 -->
- [ ] Management read-only Status und authentifizierte Drain/Stop/Profile-next-match Hooks über getrennten Kanal. <!-- 90541745-4bc1-5267-b552-e145138e4f29 -->
- [ ] Development/QA/Community/Competitive Profiles und erlaubte Debug-Funktionen einschränken. <!-- 657f5eb8-58c6-5923-a90a-ee688659ef8c -->
- [ ] Crash Artifacts und Match Infrastructure Abort mit Result Identity speichern; kein sofortiger nahtloser Live-Failover versprechen. <!-- a0c01058-663b-5325-ba93-344c5b47bb33 -->
- [ ] Fault Injection für Hang, Dienstfehler, invalid state und unerwarteten Exit mit Supervisor-Integration prüfen. <!-- 78dec016-ca3b-592d-8f37-86263419964e -->

**Abnahme:** SRV-T16/T25/T27/T28: Fehlerklassifikation, kontrollierte Recovery und keine unautorisierten Zustandsänderungen.

**Abhängigkeiten:** ENG · P0 · SRV-08 · Server Health, Readiness und Simulation Liveness definieren; ENG · P0 · SRV-08 · Stop-Token, Drain und RAII-Shutdown-Vertrag implementieren; ENG · P1 · SRV-04 · Bounded Result Outbox und idempotente Übergabe vorbereiten; NEM · P0 · SRV-02 · Host-Überlastungs- und Deadline-Recovery-Policy anbinden; ENG · P1 | NET-03 · Geschützte Session-, Connection- und Epoch-Verträge integrieren

**Quellen (gepinnt):**
- [game/src/net/FacilityMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatch.cpp)
- [game/src/net/MatchCommandLine.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchCommandLine.cpp)
- [game/src/net/MatchSimulation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchSimulation.cpp)
- [docs/HOSTING.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/HOSTING.md)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-Nachweis. Audit 06.12.2026; Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Game 2abcee7e51987c221c7bb60c9b6f2874d54ce116; Consumer-Pin 4957f2de14a10a8a49c74bc18d77e3904e5375bf vor Integration prüfen.

`9edfc2fb-1330-55f8-9ec2-4382ac07dbad` · `Nemisis` · `dedicated-server` · `SRV-08` · `aaa-plan`
<!-- Nexus 7ef3eef2-5295-5108-8746-87ec93f0ebff | 2026-12-06T06:48:59.410Z | 2026-12-06T06:48:59.410Z -->

<a name="nem-5668f6c4"></a>

## NEM · P1 | SRV-09 · SRV-P05d · Eigenständiges Linux-x86-64 Release Package und Clean-Install-Test herstellen

**Offen** · Priorität `mid` · Stufe 22 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · SRV-P05a · Engine Target-Abhängigkeiten und Server-only Build-Grenzen schneiden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-3e317ec3) · [NEM · SRV-P05c · Expliziten Server Package Root und Gameplay-Manifest-Consumer anbinden](#nem-1efc27fe) · [NEM · SRV-P05b · Gameplay Eye Geometry von Camera Presentation isolieren](#nem-666daea3)

**Direkte Folgeaufgaben**  [NEM · SRV-P05e · systemd Host Supervisor, Berechtigungs- und Shutdown-Profil pilotieren](#nem-1ee53831) · [NEM · SRV-P05f · OCI Container und versionierte Release-/Rollback-Runbooks evaluieren](#nem-ded0b173) · [ENG · SRV-P10a · Server Instance Inventory und Allocation Lifecycle entwerfen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-ac601b83) · [ENG · SRV-P05g · Server Runtime-, Scheduler- und unabhängige SDK-/Package-Gates abnehmen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-e6e28aaf)

**Bestand / Quellcode:** Linux-Clang Headless Debug CI besteht, aber kein eigenständiges server-linux-release Preset/Release-Installationsgate nachgewiesen. Headless Release enthält nur erforderliche CPU-Libraries, Gameplay-Daten und Lizenzen. AST Closure verwenden.

**Technische Umsetzung:**

- [ ] Server-only Release Preset auf vorhandenen CMake-Optionen aufbauen; exakte Engine-/Game- und Third-Party Pins prüfen. <!-- 38b5983d-c5d0-57ee-b6a5-f4ba768c1d81 -->
- [ ] Binary, Manifest, server config, Gameplay Closure, Lizenzen und separat archivierte Debug Symbols paketieren. <!-- c3dc1ea7-06c9-568e-b3e4-97dbd0de0813 -->
- [ ] Tatsächliche Linker-/Laufzeitabhängigkeiten und Binary Size dokumentieren; keine Vulkan/SDL/UI-Pflicht. <!-- 2b60f567-a555-536a-be2a-8c797fc5fc49 -->
- [ ] Paket in sauberer Linux-Umgebung ohne Checkout/IDE installieren und alle unterstützten Maps starten. <!-- a6f26bdf-c7dc-56d4-aad3-061ac3a39708 -->
- [ ] Hosted 1v1/6v6, fehlendes Asset, unzulässiges Profil, Versionsmismatch und Windows Consumer prüfen. <!-- c620edd4-c9ad-591f-a9e7-f4c53497d8c5 -->

**Abnahme:** SRV-T19/T20/T21: installierbares Package startet und spielt vollständigen Match außerhalb des Build Trees; keine ungeprüfte Repin-/Release-Freigabe.

**Abhängigkeiten:** ENG · P1 · SRV-05 · Engine Target-Abhängigkeiten und Server-only Build-Grenzen schneiden; NEM · P0 · SRV-06 · Expliziten Server Package Root und Gameplay-Manifest-Consumer anbinden; NEM · P1 · SRV-05 · Gameplay Eye Geometry von Camera Presentation isolieren

**Quellen (gepinnt):**
- [CMakeLists.txt](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/CMakeLists.txt)
- [CMakePresets.json](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/CMakePresets.json)
- [cmake/FacilityMatch.cmake](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/cmake/FacilityMatch.cmake)
- [cmake/StageRuntimeData.cmake](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/cmake/StageRuntimeData.cmake)
- [.github/workflows/ci.yml](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/.github/workflows/ci.yml)
- [docs/HOSTING.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/HOSTING.md)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-Nachweis. Audit 06.12.2026; Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Game 2abcee7e51987c221c7bb60c9b6f2874d54ce116; Consumer-Pin 4957f2de14a10a8a49c74bc18d77e3904e5375bf vor Integration prüfen.

`5668f6c4-f07d-5c64-a0ed-4469eeaa7906` · `Nemisis` · `dedicated-server` · `SRV-09` · `aaa-plan`
<!-- Nexus a59cea40-9b33-5685-80e6-09789f7f81b5 | 2026-12-06T06:48:59.410Z | 2026-12-06T06:48:59.410Z -->

<a name="nem-1ee53831"></a>

## NEM · P1 | SRV-09 · SRV-P05e · systemd Host Supervisor, Berechtigungs- und Shutdown-Profil pilotieren

**Offen** · Priorität `mid` · Stufe 26 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [NEM · SRV-P05d · Eigenständiges Linux-x86-64 Release Package und Clean-Install-Test herstellen](#nem-5668f6c4) · [ENG · SRV-P03d · Server Health, Readiness und Simulation Liveness definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-a324c1a7) · [ENG · SRV-P03e · Stop-Token, Drain und RAII-Shutdown-Vertrag implementieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-cbdaae7b) · [NEM · SRV-P04e · Runtime-Failure-Klassifikation und begrenzte Management-Hooks integrieren](#nem-9edfc2fb)

**Direkte Folgeaufgaben**  [NEM · SRV-P05f · OCI Container und versionierte Release-/Rollback-Runbooks evaluieren](#nem-ded0b173) · [NEM · SRV-P10b · Fleet Controller, Ready Reserve und Rolling Update als Pilot evaluieren](#nem-adf68b53) · [NEM · SRV-P01c · Server Production Readiness, Capacity/Soak/Recovery und Owner-Gates abnehmen](#nem-c9fdbf0f)

**Bestand / Quellcode:** Heute manuelle Prozesse pro Port; kein nachgewiesener Supervisor. Erst lokalen/privaten Linux-Testdienst betreiben, keine öffentliche Freigabe ohne geschützten NET-Transport und Management-Vertrag.

**Technische Umsetzung:**

- [ ] Nicht privilegierten Service User und expliziten Package Root/WorkingDirectory konfigurieren. <!-- 405c5ca8-6222-50a5-91d0-1663016172ed -->
- [ ] Readiness und Simulation Watchdog an tatsächlichen Runtime Progress koppeln, Restart-Policy und Stop Deadline definieren. <!-- 97ced280-32e6-5cea-9ffc-bf9f644b909e -->
- [ ] CPU/Memory/IO-Ressourcenprofil, getrennte Logs und persistente Result Outbox berücksichtigen. <!-- 496b6158-cdcc-5ecc-ab33-d51930957229 -->
- [ ] Start, Bind Failure, Drain, SIGTERM, unerwarteten Exit und kontrollierten Ersatz testen. <!-- 72316641-11f6-5752-a9a9-6cdf2bfb8160 -->
- [ ] Runbook mit Installation/Status/Stop/Rollback, keine Secrets in Repository oder Logs. <!-- c4ef75a8-2d4e-5aa6-bdff-f2a7fb3b2e0f -->

**Abnahme:** SRV-T15/T16/T19/T25: wiederholbares privates Testdeployment mit kontrolliertem Exit; kein öffentlicher Host ohne zusätzliche Gates.

**Abhängigkeiten:** NEM · P1 · SRV-09 · Eigenständiges Linux-x86-64 Release Package und Clean-Install-Test herstellen; ENG · P0 · SRV-08 · Server Health, Readiness und Simulation Liveness definieren; ENG · P0 · SRV-08 · Stop-Token, Drain und RAII-Shutdown-Vertrag implementieren; NEM · P1 · SRV-08 · Runtime-Failure-Klassifikation und begrenzte Management-Hooks integrieren

**Quellen (gepinnt):**
- [docs/HOSTING.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/HOSTING.md)
- [game/src/net/FacilityMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatch.cpp)
- [game/src/net/MatchCommandLine.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchCommandLine.cpp)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-Nachweis. Audit 06.12.2026; Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Game 2abcee7e51987c221c7bb60c9b6f2874d54ce116; Consumer-Pin 4957f2de14a10a8a49c74bc18d77e3904e5375bf vor Integration prüfen.

`1ee53831-f2b6-5d0c-bae2-f7552fa96fa2` · `Nemisis` · `dedicated-server` · `SRV-09` · `aaa-plan`
<!-- Nexus c6d0bc59-df6d-5eae-8137-ed08db6b2afc | 2026-12-06T06:48:59.410Z | 2026-12-06T06:48:59.410Z -->

<a name="nem-ded0b173"></a>

## NEM · P2 | SRV-09 · SRV-P05f · OCI Container und versionierte Release-/Rollback-Runbooks evaluieren

**Offen** · Priorität `low` · Stufe 27 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [NEM · SRV-P05d · Eigenständiges Linux-x86-64 Release Package und Clean-Install-Test herstellen](#nem-5668f6c4) · [NEM · SRV-P05e · systemd Host Supervisor, Berechtigungs- und Shutdown-Profil pilotieren](#nem-1ee53831) · [NEM · SRV-P08c · CPU Scheduling und Multi-Process Capacity Benchmark durchführen](#nem-923f7317)

**Direkte Folgeaufgaben**  [NEM · SRV-P10b · Fleet Controller, Ready Reserve und Rolling Update als Pilot evaluieren](#nem-adf68b53)

**Bestand / Quellcode:** Container ist eine Deployment-Option nach funktionierendem eigenständigem Release, kein Ersatz für Headless-/Simulation-Gates. Keine vorhandene Container-Installation behaupten.

**Technische Umsetzung:**

- [ ] Immutable minimal runtime image aus validiertem Server Package erstellen; Build Tools/Authoring Assets ausschließen. <!-- 1be9864b-7c48-5834-a73c-aa665c5e267a -->
- [ ] Non-root, externe Config, Ressourcenlimits und persistente Result Outbox definieren. <!-- 543efbd8-9905-5a53-babc-86173527e40c -->
- [ ] Readiness, Health, Stop/Drain und graceful termination mit realem Host testen. <!-- fea12781-4b19-5d2f-8cb0-2bc89d50aa72 -->
- [ ] Canary und Rollback auf vorher validierten Build/Manifest durchführen; aktive Matches nicht live austauschen. <!-- 696b2808-9836-53a1-af65-d988f4dd8c81 -->
- [ ] Image digest, Dependencies, Lizenz-/SBOM-Inventar, Startzeit und Ressourcenvergleich dokumentieren. <!-- 05c631b7-2f4e-5997-a1fa-83fb4de9baa4 -->

**Abnahme:** SRV-T19/T25/T28: reproduzierbarer Container-Kandidat und unabhängiger Paketpfad; nur nach gemessenem Nutzen freigeben.

**Abhängigkeiten:** NEM · P1 · SRV-09 · Eigenständiges Linux-x86-64 Release Package und Clean-Install-Test herstellen; NEM · P1 · SRV-09 · systemd Host Supervisor, Berechtigungs- und Shutdown-Profil pilotieren; NEM · P1 · SRV-07 · CPU Scheduling und Multi-Process Capacity Benchmark durchführen

**Quellen (gepinnt):**
- [CMakePresets.json](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/CMakePresets.json)
- [cmake/FacilityMatch.cmake](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/cmake/FacilityMatch.cmake)
- [docs/HOSTING.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/HOSTING.md)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-Nachweis. Audit 06.12.2026; Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Game 2abcee7e51987c221c7bb60c9b6f2874d54ce116; Consumer-Pin 4957f2de14a10a8a49c74bc18d77e3904e5375bf vor Integration prüfen.

`ded0b173-d1ed-537e-834f-3fc3ef1ee952` · `Nemisis` · `dedicated-server` · `SRV-09` · `aaa-plan`
<!-- Nexus c91d67cc-3335-5b26-a27d-4da832a8aa55 | 2026-12-06T06:48:59.410Z | 2026-12-06T06:48:59.410Z -->

<a name="nem-adf68b53"></a>

## NEM · P2 | SRV-10 · SRV-P10b · Fleet Controller, Ready Reserve und Rolling Update als Pilot evaluieren

**Offen** · Priorität `low` · Stufe 29 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · SRV-P10a · Server Instance Inventory und Allocation Lifecycle entwerfen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-ac601b83) · [NEM · SRV-P05e · systemd Host Supervisor, Berechtigungs- und Shutdown-Profil pilotieren](#nem-1ee53831) · [NEM · SRV-P05f · OCI Container und versionierte Release-/Rollback-Runbooks evaluieren](#nem-ded0b173) · [NEM · SRV-P04e · Runtime-Failure-Klassifikation und begrenzte Management-Hooks integrieren](#nem-9edfc2fb)

**Bestand / Quellcode:** Manuelle Prozesse/systemd zuerst. Agones/Kubernetes als späterer Kandidat, erst nach gemessener Lastgrenze und verifiziertem Lifecycle; keine Clusterinstallation im Audit.

**Technische Umsetzung:**

- [ ] Host Controller über vorhandene Health/Drain/Allocation-Schnittstellen anbinden. <!-- cad61fb7-605d-5bdb-98b6-143f41115f3e -->
- [ ] Cold Start und Ready Reserve aus realen Allocation-/Startup-Zeiten ableiten. <!-- 807b6f25-17d8-595a-9896-7060a93e5466 -->
- [ ] Neue Version auf Canary, neue Allocations umleiten, alte aktive Matches drainen. <!-- 317616c9-c222-5fc9-b2fd-60f65bf1dc72 -->
- [ ] Agones Fleet/Allocation/Autoscaling als Research vergleichen; keine eigenen konkurrierenden Orchestratoren entwickeln. <!-- c0081a60-aa84-59b7-92cc-082503a3476b -->
- [ ] Versioned Rollout, Rollback, Node-/Process-Failure und fehlende Kapazität im Testpool prüfen. <!-- 16686480-bf46-5f97-8756-dc1c8ae5e6cf -->

**Abnahme:** SRV-T25/T26: Pilot erhält laufende Matches bei normalen Updates und vermeidet Überbuchung; Entscheidung über größere Fleet offen.

**Abhängigkeiten:** ENG · P2 · SRV-10 · Server Instance Inventory und Allocation Lifecycle entwerfen; NEM · P1 · SRV-09 · systemd Host Supervisor, Berechtigungs- und Shutdown-Profil pilotieren; NEM · P2 · SRV-09 · OCI Container und versionierte Release-/Rollback-Runbooks evaluieren; NEM · P1 · SRV-08 · Runtime-Failure-Klassifikation und begrenzte Management-Hooks integrieren

**Quellen (gepinnt):**
- [docs/HOSTING.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/HOSTING.md)
- [docs/recovery/ROADMAP.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/ROADMAP.md)
- [game/src/net/FacilityMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatch.cpp)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-Nachweis. Audit 06.12.2026; Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Game 2abcee7e51987c221c7bb60c9b6f2874d54ce116; Consumer-Pin 4957f2de14a10a8a49c74bc18d77e3904e5375bf vor Integration prüfen.

`adf68b53-8b2c-55b7-9ba4-7edf830fb2e1` · `Nemisis` · `dedicated-server` · `SRV-10` · `aaa-plan`
<!-- Nexus 69511127-fefe-54a7-a7e3-aa2e635f8415 | 2026-12-06T06:48:59.410Z | 2026-12-06T06:48:59.410Z -->

<a name="nem-740361ba"></a>

## NEM · P2 | SRV-10 · SRV-P10c · Regionale QoS- und Matchmaking-/Online-Service-Verträge spezifizieren

**Offen** · Priorität `low` · Stufe 29 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · SRV-P10a · Server Instance Inventory und Allocation Lifecycle entwerfen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-ac601b83) · [NEM · Facility mit zwei echten Clients manuell abnehmen](BASE.md#nem-e09692a3) · [NEM · 6v6 und weitere Modi entscheiden](BASE.md#nem-41c6f3f3) · [NEM · SRV-P01c · Server Production Readiness, Capacity/Soak/Recovery und Owner-Gates abnehmen](#nem-c9fdbf0f)

**Bestand / Quellcode:** Recovery Roadmap verschiebt Matchmaking, Accounts und Progression ausdrücklich hinter verifizierten Zweispieler-Match. Daher Research/Entscheidung, keine Feature-Zusage. Single-region Playtest vor mehreren Regionen.

**Technische Umsetzung:**

- [ ] Identity/Party/Queue/Allocation/Session Ticket/Result Service als getrennte spätere Control-Plane-Verträge dokumentieren. <!-- a60f32ba-7d20-535e-a3c5-bf58d5b3493e -->
- [ ] QoS Messplan mit RTT, Jitter, Loss, Gruppenausreißern und verfügbarer Region-Kapazität erstellen. <!-- a44e6d01-90e9-570c-bf1b-11fe9085f045 -->
- [ ] Skill/Party/Queue Age/Mode/Build Kriterien als Owner-Entscheidungen, keine Ranked-Policy erfinden. <!-- 7014869c-8fe7-5f0c-94fb-204b2b1a1f3e -->
- [ ] Messbare Cold Start-, Ready Reserve- und Betriebs-/Kostenparameter aus Capacity Tests verwenden. <!-- 9e1be80e-120b-5942-a0a1-9a8433323793 -->
- [ ] Minimalen Single-region Allocation Pilot gegen Multi-region-Kandidaten vergleichen und Freigabe dokumentieren. <!-- cd8b3495-869a-59cc-8e63-9d6a351d1348 -->

**Abnahme:** Entscheidungsnachweis nach SRV-12/NET-Gates; kein vorgezogener Account-/Progression-/Matchmaking-Build.

**Abhängigkeiten:** ENG · P2 · SRV-10 · Server Instance Inventory und Allocation Lifecycle entwerfen; NEM · P0 | Facility mit zwei echten Clients manuell abnehmen; NEM · P2 | 6v6 und weitere Modi entscheiden; NEM · P0 · SRV-12 · Server Production Readiness, Capacity/Soak/Recovery und Owner-Gates abnehmen

**Quellen (gepinnt):**
- [docs/recovery/ROADMAP.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/ROADMAP.md)
- [docs/HOSTING.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/HOSTING.md)
- [game/include/nemisis/net/MatchRules.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/net/MatchRules.hpp)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-Nachweis. Audit 06.12.2026; Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Game 2abcee7e51987c221c7bb60c9b6f2874d54ce116; Consumer-Pin 4957f2de14a10a8a49c74bc18d77e3904e5375bf vor Integration prüfen.

`740361ba-25de-5ec1-b8e4-578a93e97802` · `Nemisis` · `dedicated-server` · `SRV-10` · `aaa-plan`
<!-- Nexus 4a00400f-c1db-535a-b894-e934d79016b8 | 2026-12-06T06:48:59.410Z | 2026-12-06T06:48:59.410Z -->

<a name="nem-8627b62d"></a>

## NEM · P1 | SRV-11 · SRV-P09a · Bestehende Headless Probes zu Server Load Harness erweitern

**Offen** · Priorität `mid` · Stufe 13 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [NEM · SRV-P01b · Server-Ressourcenbaseline und System-Slices erfassen](#nem-9b86fe40) · [NEM · NET-P10a · Bestehenden UDP-Impairment-Relay für reproduzierbare Profile ausbauen](NET.md#nem-ef396702) · [ENG · PHY-P10a · Cooked Collision Shapes laden und World/Server anbinden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-f1fec137)

**Direkte Folgeaufgaben**  [STU · SRV-P09c · Server Inspector und Local Host Launcher in Diagnostics integrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/SRV.md#stu-56530bf8) · [NEM · SRV-P01c · Server Production Readiness, Capacity/Soak/Recovery und Owner-Gates abnehmen](#nem-c9fdbf0f)

**Bestand / Quellcode:** PrivateMatch nutzt gemeinsame advanceMatch; Navigation 1,25 m Grid und vier Distance Fields. Externe Probes nutzen echte UDP und Prediction; Profile-/Combat-Bots existieren. Nicht die KI selbst neu bauen. Grid-Dimensionen/Multiplikation bei großen Maps begrenzen.

**Technische Umsetzung:**

- [ ] In-process, externe Headless, grafische und getrennte WAN-Workloads explizit unterscheiden. <!-- 843e911f-00dc-5607-aede-6da894783ae8 -->
- [ ] Idle/Locomotion/Advanced Movement/Dense Collision/Active Match/Dynamic World/Churn/Soak Profile definieren. <!-- 4e3d3ce8-8e47-5729-b02d-dddb92303e2b -->
- [ ] Vorhandene Probes und NET Impairment Relay mit Seed/Duration/Map/Rate wiederverwenden. <!-- 8aa172f2-b6b2-51d4-bf54-8be9bf0f8a25 -->
- [ ] Private Navigation bounds/checked width*height und gesamtes Grid-/Distance-Field-Budget vor Allokation testen. <!-- c0216b00-cf8a-5498-a92a-7e8c1239cb66 -->
- [ ] Process Launcher, Result Consensus, CPU/RSS/Deadline-Export und bounded cleanup implementieren. <!-- 05f2293f-4a48-58a8-a707-edde00201794 -->

**Abnahme:** SRV-T21–24: reproduzierbare echte Workload-Klassen, Negativtests für Grid/Process Failure, keine Vermischung von Client-/Server-CPU.

**Abhängigkeiten:** NEM · P0 · SRV-00 · Server-Ressourcenbaseline und System-Slices erfassen; NEM · P0 | NET-11 · NET-P10a · Bestehenden UDP-Impairment-Relay für reproduzierbare Profile ausbauen; ENG · P1 | PHY-10 · PHY-P10a · Cooked Collision Shapes laden und World/Server anbinden

**Quellen (gepinnt):**
- [game/src/net/FacilityMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatch.cpp)
- [game/src/net/PrivateMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/PrivateMatch.cpp)
- [game/src/net/LoreProfile.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/LoreProfile.cpp)
- [tests/hosted_match.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/hosted_match.py)
- [tools/match_test_network.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/match_test_network.py)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-Nachweis. Audit 06.12.2026; Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Game 2abcee7e51987c221c7bb60c9b6f2874d54ce116; Consumer-Pin 4957f2de14a10a8a49c74bc18d77e3904e5375bf vor Integration prüfen.

**GPL-Consumer-Vertrag (06.12.2026, geplant):** Headless Load Harness um definierte Gameplay-Scenarios, Effect-/Inventory-/Action-Traces ergänzen.

**Weitere Teilschritte**

- [ ] Headless Load Harness um definierte Gameplay-Scenarios, Effect-/Inventory-/Action-Traces ergänzen. <!-- 5ec49692-fb70-55b6-b4b8-a5618cb19e75 -->

`8627b62d-795f-5ad6-81a6-d05b833fdee1` · `Nemisis` · `dedicated-server` · `SRV-11` · `aaa-plan`
<!-- Nexus da3a25f6-4940-5d9f-a4a3-898010454415 | 2026-12-06T06:48:59.410Z | 2026-12-06T10:18:02.646Z -->

<a name="nem-c9fdbf0f"></a>

## NEM · P0 | SRV-12 · SRV-P01c · Server Production Readiness, Capacity/Soak/Recovery und Owner-Gates abnehmen

**Offen** · Priorität `high` · Stufe 27 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · SRV-P05g · Server Runtime-, Scheduler- und unabhängige SDK-/Package-Gates abnehmen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-e6e28aaf) · [NEM · SRV-P08c · CPU Scheduling und Multi-Process Capacity Benchmark durchführen](#nem-923f7317) · [NEM · SRV-P05e · systemd Host Supervisor, Berechtigungs- und Shutdown-Profil pilotieren](#nem-1ee53831) · [NEM · SRV-P04e · Runtime-Failure-Klassifikation und begrenzte Management-Hooks integrieren](#nem-9edfc2fb) · [NEM · SRV-P04c · Playing Disconnect und Reconnect als Match-Policy integrieren](#nem-8c137f18) · [ENG · SRV-P04d · Bounded Result Outbox und idempotente Übergabe vorbereiten](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-2ccbe5de) · [NEM · SRV-P09a · Bestehende Headless Probes zu Server Load Harness erweitern](#nem-8627b62d) · [STU · SRV-P09c · Server Inspector und Local Host Launcher in Diagnostics integrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/SRV.md#stu-56530bf8) · [NEM · NET-P10d · Match/WAN/Fairness- und Langzeit-Abnahme durchführen](NET.md#nem-ab36ad4a) · [NEM · Reproduzierbaren vollständigen Match-Test erstellen/prüfen](BASE.md#nem-7893fa02) · [NEM · Facility mit zwei echten Clients manuell abnehmen](BASE.md#nem-e09692a3) · [NEM · 6v6 und weitere Modi entscheiden](BASE.md#nem-41c6f3f3)

**Direkte Folgeaufgaben**  [ENG · SRV-P10a · Server Instance Inventory und Allocation Lifecycle entwerfen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-ac601b83) · [NEM · SRV-P10c · Regionale QoS- und Matchmaking-/Online-Service-Verträge spezifizieren](#nem-740361ba) · [NEM · ANM-P06e · Nemisis First-/Third-Person und 6v6 Animation Production Acceptance](ANM.md#nem-a0e561eb) · [NEM · GPL-P01e · Nemisis Gameplay Production Acceptance mit 1v1 und 6v6 abnehmen](GPL.md#nem-a0306746)

**Bestand / Quellcode:** NET-P10d bleibt kanonische Match/WAN/Fairness-Abnahme; SRV ergänzt betriebliche Kapazität, Release, Shutdown, Result Outbox, Supervisor und mehrstündige Last. Erste Zielwerte sind Planung, nicht heutige SLO-Messung.

**Technische Umsetzung:**

- [ ] G1–G8 inklusive bestehendem 1v1-Gate, danach autorisiertem 6v6 auf unterstützten Maps; NET WAN/Security/Fairness verlinken. <!-- 2722fbbf-dbf7-599f-9f79-632e69806954 -->
- [ ] Referenzhardware, getrennte Clients, 10min/1h/4h/24h Soak und 1/2/4/8 Match-Prozesse stufenweise prüfen. <!-- 82d8f42f-4ec1-5f04-907f-e7a444e22063 -->
- [ ] SRV-T01–28 mit realen Logs, Budget/Queue/Memory/Results, CPU Stall, Dienstfehler, Stop/Crash, Rollback und Reconnect. <!-- 8c6fc792-e408-554b-80cb-5f5c752c99a5 -->
- [ ] 60 Hz zunächst P99 ≤8 ms, Start Lateness P99 ≤1 ms, Deadline Miss <0,1% als vorgeschlagene Engineering Gates evaluieren. <!-- 1aa42585-d833-51d9-a77b-6164363b8301 -->
- [ ] Sichere Kapazität und Betriebsreserve, Rollback Runbook, bekannte Risiken und separate Owner-Freigabe dokumentieren. <!-- b02008a2-29fc-5aa7-978a-22158599f950 -->

**Abnahme:** G6–G8: gemessene Betriebsstabilität und bestätigte Result Integrity; keine ungeplanten Abbrüche oder unbounded Leaks im definierten Soak; Fleet erst danach.

**Abhängigkeiten:** ENG · P0 · SRV-12 · Server Runtime-, Scheduler- und unabhängige SDK-/Package-Gates abnehmen; NEM · P1 · SRV-07 · CPU Scheduling und Multi-Process Capacity Benchmark durchführen; NEM · P1 · SRV-09 · systemd Host Supervisor, Berechtigungs- und Shutdown-Profil pilotieren; NEM · P1 · SRV-08 · Runtime-Failure-Klassifikation und begrenzte Management-Hooks integrieren; NEM · P0 · SRV-04 · Playing Disconnect und Reconnect als Match-Policy integrieren; ENG · P1 · SRV-04 · Bounded Result Outbox und idempotente Übergabe vorbereiten; NEM · P1 · SRV-11 · Bestehende Headless Probes zu Server Load Harness erweitern; STU · P1 · SRV-11 · Server Inspector und Local Host Launcher in Diagnostics integrieren; NEM · P0 | NET-12 · NET-P10d · Match/WAN/Fairness- und Langzeit-Abnahme durchführen; NEM · P0 | Reproduzierbaren vollständigen Match-Test erstellen/prüfen; NEM · P0 | Facility mit zwei echten Clients manuell abnehmen; NEM · P2 | 6v6 und weitere Modi entscheiden

**Quellen (gepinnt):**
- [game/src/net/FacilityMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatch.cpp)
- [tests/hosted_match.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/hosted_match.py)
- [docs/recovery/PROGRESS.md#L1447-L1472](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/PROGRESS.md#L1447-L1472)
- [docs/recovery/ROADMAP.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/ROADMAP.md)
- [.github/workflows/ci.yml](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/.github/workflows/ci.yml)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-Nachweis. Audit 06.12.2026; Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Game 2abcee7e51987c221c7bb60c9b6f2874d54ce116; Consumer-Pin 4957f2de14a10a8a49c74bc18d77e3904e5375bf vor Integration prüfen.

`c9fdbf0f-797d-5e9f-bbf4-97795ae3c574` · `Nemisis` · `dedicated-server` · `SRV-12` · `aaa-plan`
<!-- Nexus 7de4096a-6135-541e-80dc-589e8d65355d | 2026-12-06T06:48:59.410Z | 2026-12-06T06:48:59.410Z -->
