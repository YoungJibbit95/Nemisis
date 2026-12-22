# 🎮 Roadmap · vom spielbaren Prototyp zum überprüften Match · Teil 2

[Gemeinsame Integration](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/README.md) · [NovaCore Engine](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/README.md) · [Nemisis](../README.md) · [NovaCore Studio](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/README.md)

Nexus-Export vom 12. Dezember 2026 · [Aktueller Abgleich](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/README.md)

Datierte Messwerte und Fortschrittsanzeigen gelten für den jeweiligen Quellstand. Die verlinkten Aufgaben enthalten die Voraussetzungen und Abnahmekriterien.

<!-- Nexus note e13859a6-42cc-5f66-925f-505e22f622d4 · 2026-12-07T09:36:04.950Z -->

[Teil 1](Roadmap.md) · **Teil 2**

- [🧭 CORE-00 bis CORE-12 · Entwicklungsroadmap](#kapitel-17)
- [🧭 WLD-00–12 · World & Level Roadmap](#kapitel-18)
- [🎧 AUD · Roadmap & Agent-Packages](#kapitel-19)
- [🧭 STU · Roadmap und Agent-Packages · Nemisis](#kapitel-20)

<a name="kapitel-17"></a>

## 🧭 CORE-00 bis CORE-12 · Entwicklungsroadmap

**9. Fachbereich · offene Implementierungsplanung**

Audit 06.12.2026 · Engine Main `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game Main `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · beide Nemisis-Pins `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Codebasis der unmittelbar vorausgegangenen Fachanalyse; keine neue Implementierung oder Testausführung. Vor Arbeit erneut Revisionen/Consumer prüfen.

- **CORE-00 · 📊 Baseline & Architecture Audit** · Reproduzierbare Ausgangsdaten, Contracts und tatsächliche Consumer
- **CORE-01 · 🛡️ Correctness Foundation** · World Identity, Lifetime, IO, Config und finite Zeit
- **CORE-02 · 🗃️ ECS Storage Technology** · Hash Map / EnTT / Flecs und kompatible Backend-Fassade
- **CORE-03 · 🔎 Queries & Structural Changes** · Read-/Write-Views, Change Tracking, Command Buffer, Hierarchie
- **CORE-04 · 🧠 Lifetime & Memory** · Handle/Lease, PMR, Tracking Resource, bounded Scratch
- **CORE-05 · ⚙️ Job System** · Scheduler-Pilot, Dependencies, Scope, Lanes und erste Worker
- **CORE-06 · 🔀 System Graph** · Resource Access, Dependency Graph, deterministischer Commit
- **CORE-07 · ⏱️ Application Runtime** · Tick/Frame Context, Phase, Lifecycle, Services
- **CORE-08 · 📄 Config & Serialization** · Typed Documents, Watcher, Last Known Good, Reflection
- **CORE-09 · 🧱 Engine Module Boundaries** · Core/ECS Targets, private Backend Dependencies
- **CORE-10 · 🛠️ Studio & Diagnostics** · Trace, Memory, Job, ECS und Schema Inspector
- **CORE-11 · 🔗 Subsystem Integration** · Gemeinsame Fachsystem-Ports und Consumer-Migration
- **CORE-12 · 🏁 Production Acceptance** · Regression, Sanitizer, Benchmark, SDK, Game und Studio

- **CORE-P01 · P0** · Baseline und Core-Invariant Tests
- **CORE-P02 · P0** · Entity Identity und sichere Component-Zugriffe
- **CORE-P03 · P0** · Bounded IO und Config Correctness
- **CORE-P04 · P0** · Application Timing und Lifecycle
- **CORE-P05 · P1** · ECS Backend Evaluation und Queries
- **CORE-P06 · P1** · Command Buffers und System Graph
- **CORE-P07 · P1** · Memory Domains, Allocators und Lifetime
- **CORE-P08 · P1** · Gemeinsames Job System
- **CORE-P09 · P1** · Reflection und versionierte Serialization
- **CORE-P10 · P2** · Studio Diagnostics und Production Integration

Packages sind übergreifende Arbeitsgruppen, keine zusätzlichen nativen Duplikat-Tasks. Reihenfolge der Phasen ist Orientierung; der native Dependency-DAG ist verbindlich für technische Prerequisites. P0/P1/P2 sind Planprioritäten; einzelne Production-/Consumer-Gates können höher priorisiert sein.

---

### CORE-00 · 📊 Baseline & Architecture Audit

**Ziel:** Reproduzierbare Ausgangsdaten, Contracts und tatsächliche Consumer.

**Abnahme:** Core-Contract und echte Workloads sind dokumentiert, historische CI getrennt.

↳ [NEM · P0 · CORE-00 · CORE-P01b · Tatsächliche ECS-/Application-Consumer und Pointer-Lifetimes inventarisieren](../tasks/CORE.md#nem-b4288c36)
PlayerSpawn fügt zehn Components hinzu; GameApp verwaltet Player/Camera, GameAppMatch kopiert predicted Duelist-State in lokale ECS-Components. Dedicated Match ist kein ECS-Massenworkload.
Abnahme: CORE-T06/T08/T17/T33; tatsächliche Consumer- und Lifetime-Inventarliste sowie Replay vor Migration.

**Benötigt:** `CORE-00 · CORE-P01a · Core-/ECS-Baseline und Contract-Fixtures erfassen`

---

### CORE-05 · ⚙️ Job System

**Ziel:** Scheduler-Pilot, Dependencies, Scope, Lanes und erste Worker.

**Abnahme:** Ein ausgewählter Backend-Vertrag, sichere Cancellation/Completion.

↳ [NEM · P1 · CORE-05 · CORE-P08d · Bestehenden Asset-jthread als gemeinsamen Job-/IO-Consumer pilotieren](../tasks/CORE.md#nem-494bd76f)
GameApp::updatePlayableResourceLoading startet std::jthread, StopToken, exception_ptr und release/acquire+join. Worker importiert CPU-only; Main registriert GPU; Abbruch lässt CPU-Cache bestehen. AST-09 besitzt die Asset-Loading-Migration.
Abnahme: CORE-T19/T20/T21; AST-P06 Consumer-Gate bleibt maßgeblich; kein zweiter Asset-Streamer.

**Benötigt:** `CORE-05 · CORE-P08c · Critical/Background/IO-Lanes und Thread-Affinity trennen` · `CORE-01 · CORE-P03a · Allgemeines readTextFile gegen Seek-/Größen-/Short-Read-Fehler härten`

---

### CORE-07 · ⏱️ Application Runtime

**Ziel:** Tick/Frame Context, Phase, Lifecycle, Services.

**Abnahme:** MOV PrePoll/SRV Tick-Policy konsistent, safe stop und cleanup.

↳ [NEM · P0 · CORE-07 · CORE-P04e · Nemisis Application-Consumer auf gemeinsame Phasen und sichere Stop-Verträge migrieren](../tasks/CORE.md#nem-a854eb3a)
GameApp onFixedTick vor onFrame; lokale/match Pfade und Input/Presentation siehe MOV/GPL. Worker shutdown und render-phase sind bereits vorhanden. Kein erneuter Movement-/Server-Rewrite.
Abnahme: CORE-T14–T17/T20/T34; MOV-08 und SRV-02 bleiben canonical, Game-Pin erst nach Abnahme.

**Benötigt:** `CORE-07 · CORE-P04b · Tick-/Presentation-Kontexte und Client-Phasen kompatibel trennen` · `CORE-07 · CORE-P04c · Threadsicheren Application Stop und exception-safe Lifecycle sicherstellen` · `CORE-00 · CORE-P01b · Tatsächliche ECS-/Application-Consumer und Pointer-Lifetimes inventarisieren` · `MOV-08 · MOV-P02c · Pre-Simulation-Input-Phase und Catch-up-Timing-Vertrag integrieren`

---

### CORE-11 · 🔗 Subsystem Integration

**Ziel:** Gemeinsame Fachsystem-Ports und Consumer-Migration.

**Abnahme:** Keine zweite Job-/Memory-/World-Runtime; Fach-Gates erhalten.

↳ [NEM · P0 · CORE-11 · CORE-P02e · Lokalen Player-/Camera-ECS-Consumer und Match-Spiegel auf sichere Core-Verträge migrieren](../tasks/CORE.md#nem-d25ee22c)
PlayerSpawn erzeugt zehn Components, GameApp ensureLocalPlayer, Camera und direkte getComponent-Zugriffe; Match kopiert predicted actor. Kein Zwang, Duelist vollständig in ECS umzuschreiben.
Abnahme: CORE-T02/T06/T08/T10/T33/T34; Local Player und Camera erhalten alle erforderlichen Components, gemeinsames GPL-State-Gate bleibt.

**Benötigt:** `CORE-01 · CORE-P02d · Transaktionalen Entity Builder und Component-Lifetime-Contract entwickeln` · `CORE-02 · CORE-P05b · Gewähltes ECS-Backend über stabile World-Fassade und Storage Policies anbinden` · `CORE-03 · CORE-P05c · Typisierte ECS Queries, Read-/Write-Views und Filter implementieren` · `CORE-03 · CORE-P06c · World-lokale Entity-Hierarchie und Dirty Transform Evaluation schneiden` · `CORE-00 · CORE-P01b · Tatsächliche ECS-/Application-Consumer und Pointer-Lifetimes inventarisieren`

↳ [NEM · P0 · CORE-11 · CORE-P03f · Nemisis Config-/glTF-Consumer-Parität und Fehler-Recovery abnehmen](../tasks/CORE.md#nem-bbf1b9c3)
GameApp ConfigRegistry, Movement-/Input-/Equipment-/Render-Config, Asset Import; AST/GPL besitzen ihre fachliche Validation. CORE-08 stellt typed parser und publication.
Abnahme: CORE-T23–T30/T31; AST und GPL-Consumer-Verträge bestehen; kein stiller Content- oder Gameplaywechsel.

**Benötigt:** `CORE-08 · CORE-P03e · ConfigRegistry Last Known Good und transaktionale Publication einführen` · `CORE-08 · CORE-P03c · Typisierte Config Documents mit kollisionsfreier Legacy-Path-Fassade entwickeln` · `CORE-00 · CORE-P01b · Tatsächliche ECS-/Application-Consumer und Pointer-Lifetimes inventarisieren`

---

### CORE-12 · 🏁 Production Acceptance

**Ziel:** Regression, Sanitizer, Benchmark, SDK, Game und Studio.

**Abnahme:** Alle definierten G1–G8 nachweisbar; keine ungemessene FPS-Zusage.

↳ [NEM · P0 · CORE-12 · CORE-P10g · Nemisis Core-Consumer, Replay- und 6v6-Parität abnehmen](../tasks/CORE.md#nem-7f52d76a)
Game Headless CI 59/59 Ubuntu/Windows aus vorherigem Audit am Consumer-Pin; tatsächliche 6v6-Baseline historisch. Keine aktuellen Core-Benchmarks oder Repin.
Abnahme: CORE-T14–T22/T28–T34; Game und Core-Consumer kompatibel; keine erfundene FPS- oder 6v6-Garantie.

**Benötigt:** `CORE-12 · CORE-P01c · Core-/ECS-Contract, Benchmark, Sanitizer und SDK-Acceptance durchführen` · `CORE-11 · CORE-P02e · Lokalen Player-/Camera-ECS-Consumer und Match-Spiegel auf sichere Core-Verträge migrieren` · `CORE-07 · CORE-P04e · Nemisis Application-Consumer auf gemeinsame Phasen und sichere Stop-Verträge migrieren` · `CORE-11 · CORE-P03f · Nemisis Config-/glTF-Consumer-Parität und Fehler-Recovery abnehmen` · `CORE-05 · CORE-P08d · Bestehenden Asset-jthread als gemeinsamen Job-/IO-Consumer pilotieren` · `Reproduzierbaren vollständigen Match-Test erstellen/prüfen`

---

### 🔗 Bereits vorhandene kanonische Tasks (CORE Consumer-Ergänzungen)

Die Aufgaben behalten native IDs, Status, Prioritäten und bisherige Abhängigkeiten. Nur konkrete zusätzliche Prüfschritte bzw. notwendige neue CORE-Prerequisites sind ergänzt.

↳ [NEM · P0 · AST-09 · AST-P06 · Game-Asset-Loading an gemeinsame Engine-Verträge migrieren](../tasks/AST.md#nem-04d2ce63)
Bestehenden GameApp CPU-only jthread-Pfad zuerst als CORE Job-/IO-Consumer pilotieren; Stop/Join, release/acquire, abandoned cache und Main GPU Registrierung erhalten.

↳ [NEM · P0 · SRV-03 · SRV-P06b · Nemisis advanceMatch an einen deterministischen Tick-Systemgraph anbinden](../tasks/SRV.md#nem-b86f2ba5)
Kanonischen SRV Tick-Systemgraph über CORE SystemDescriptor/Access/Execution und Structural Commit ausführen; advanceMatch-Fachreihenfolge bleibt SRV/GPL/NET.

↳ [NEM · P0 · GPL-03 · GPL-P01c · Gemeinsame Gameplay-Systeme aus GameApp und MatchArena extrahieren](../tasks/GPL.md#nem-63d5e887)
Gemeinsame Gameplay-Systeme über Core Ports und validierte World-/Component Access nutzen, nicht Duelist allein wegen Storage-Wechsel komplett neu schreiben.

↳ [ENG · P0 · MOV-08 · MOV-P02c · Pre-Simulation-Input-Phase und Catch-up-Timing-Vertrag integrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/MOV.md#eng-eef2b91b)
CORE-07 Tick/PresentationContext und finite validation verwenden; MOV behält kanonischen Pre-Simulation-Input-Poll, event mapping und Client Catch-up. Kein zweiter PrePoll-/Scheduler-Task.

↳ [ENG · P0 · SRV-02 · SRV-P07a · Gemeinsames Simulation Timing Profile mit Sekunden-zu-Ticks-Vertrag](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-6579f5ae)
Core TickContext und time domain Verträge mit diesem kanonischen Timing Profile koppeln; Sekunden-zu-Ticks und SRV/NET/MOV-Semantik nicht duplizieren.

↳ [ENG · P1 · NET-07 · Network Entity-/Component-Registry und versionierte Owner-/Remote-Schemas](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/NET.md#eng-eeca9008)
Stabile CORE ComponentTypeId/FieldId und versionierte Schema Registry referenzieren; Network ID und explizite owner/remote Wire Schemas bleiben NET. Keine automatische Reflection-Replication.

↳ [ENG · P0 · AST-07 · Typisierte Asset Handles, Revisionen und CPU-Leases entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AST.md#eng-dd651d0b)
AST konkrete Asset Handles/Leases auf gemeinsamen CORE Handle/Weak/Borrow/Retire-Konventionen aufbauen; Revisionsbesitz bleibt AST.

↳ [ENG · P0 · GPL-01 · GPL-P02b · Semantisch transaktionalen Gameplay-Reload an AST/Core anbinden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-916b29a5)
Core typed Config/Last Known Good Publication verwenden; GPL fachliche Definition Validation und AST Revision-Swap bleiben separat.

↳ [ENG · P1 · ANM-08 · ANM-P08d · Actor-basierte Animation Jobs an gemeinsamen Core-Scheduler anbinden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-57ac8d86)
Kanonische ANM Actor Jobs konsumieren CORE JobScope/Dependency/parallelFor und Scratch; mutable actor context nicht teilen, keine konkurrierenden Worker Pools.

**Gate-Details:** [01 · Nemisis | QA, Playtests & Acceptance](Abnahme.md) · [00 · Gemeinsame Integration & Revisionsregister](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/reference/Revisionsregister.md)

**CORE Keywords:** `CORE` · `roadmap` · `packages` · `native tasks` · `dependencies` · `production gates`

---

**🏷️ Keywords:** `Nemisis` · `roadmap` · `milestones`

---

<a name="kapitel-18"></a>

## 🧭 WLD-00–12 · World & Level Roadmap

**Geplant** · Die Phasen sind Planungsreihenfolge, keine Fristen. Abhängigkeiten werden über native Task-IDs gepflegt. 10 Agent-Packages, alle offenen Tasks (0 abgeschlossen).

- **WLD-00 · Baseline & World Diagnostics** · Inventar, exact revisions, limits, CI und gemeinsame Nysa-Trace-Baseline.
- **WLD-01 · Correctness Foundation** · Schema-/Pin-Parität, Collision, bounds, spawn, bounded reader und source protection.
- **WLD-02 · World Source & Hierarchy** · Persistent IDs, typed components, settings, parents, layers und migration.
- **WLD-03 · Prefab Technology** · Local IDs, instance overrides, nested DAG und parametric construction.
- **WLD-04 · World Cooking** · Shared AST recipes/DDC, staged gameplay/visual packages und immutable WorldResource.
- **WLD-05 · Spatial World Technology** · World bounds index, mesh-local BVH, cooked spatial ranges und exact query oracle.
- **WLD-06 · Partition & Streaming** · Cells, owner/overlap, prefetch, cancellation, leases und visual residency.
- **WLD-07 · Render World Integration** · Persistent RND scene, batch compatibility, material sharing, LOD/HLOD und optional room visibility.
- **WLD-08 · Terrain & Environment** · Tiles, seam, heightfield/mesh, species/seed, environment and surface regions.
- **WLD-09 · Gameplay World** · Typed markers, spawn/traversal profiles, manifest und actual headless consumer.
- **WLD-10 · Studio World Authoring** · Outliner, prefab/construction, picking, history, cell/terrain/environment inspectors, playtest.
- **WLD-11 · Map Migration & Pilots** · Frontier, Nysa, Helion mit source/consumer parity und working copies.
- **WLD-12 · Production Acceptance** · World contract, native roundtrip, 6v6 performance, lifecycle soak und owner gates.

### 🧩 Agent-Packages

| Package | Priorität | Auftrag |
| --- | --- | --- |
| WLD-P01 | P0 | Baseline und World Diagnostics |
| WLD-P02 | P0 | Schema-/Consumer-Parität und Collision |
| WLD-P03 | P0 | Authoring Source Protection und sichere Migration |
| WLD-P04 | P1 | Persistent World Objects und Prefabs |
| WLD-P05 | P1 | Spatial Structures und Picking |
| WLD-P06 | P1 | World Cell Cooking und Streaming |
| WLD-P07 | P1 | Geometry Instancing, Materials und LOD |
| WLD-P08 | P1 | Terrain, Foliage und Environment |
| WLD-P09 | P1 | Gameplay World und Match Compatibility |
| WLD-P10 | P2 | Studio Authoring und Production Acceptance |

### 🔗 Verantwortliche Arbeitspakete

### WLD-01 · Correctness Foundation

Schema-/Pin-Parität, Collision, bounds, spawn, bounded reader und source protection.

↳ [NEM · P0 · WLD-01 · WLD-P03a · Prototype- und Match-Textreader mit kumulierten Budgets härten](../tasks/WLD.md#nem-52a093a3)
WLD-T02/T04/T15/T33; ungültiger Kandidat wird vollständig abgelehnt; normale Maps bleiben lesbar.

↳ [NEM · P0 · WLD-01 · WLD-P03b · Lore-Cooker von authored Working Copies und Publish-Pfaden entkoppeln](../tasks/WLD.md#nem-51d9a9a3)
WLD-T18/T19; Originaldatei bleibt bei Teilcook/Failure bytegleich; keine fehlenden Artefakte in publizierter Revision.

↳ [NEM · P0 · WLD-01 · WLD-P02c · World-Schema-4-Consumer-Gate am tatsächlichen Game-/Studio-Pin durchführen](../tasks/WLD.md#nem-743e66c1)
WLD-T01/T02/T10/T12/T34; aktuelle v3-Policy bleibt bis zur freigegebenen v4-Adoption erhalten.

↳ [NEM · P0 · WLD-01 · WLD-P02d · Lokalen Playtest als abgestufte World-Validation organisieren](../tasks/WLD.md#nem-5194d91a)
WLD-T03/T13/T14/T15/T32; alte Positiv-/Negativtests erhalten; Output bei Fehler unverändert.

### WLD-02 · World Source & Hierarchy

Persistent IDs, typed components, settings, parents, layers und migration.

↳ [NEM · P0 · WLD-02 · WLD-P03c · Persistente Nysa-Record-IDs und Promotion-Referenzen absichern](../tasks/WLD.md#nem-d2ab168c)
WLD-T05/T16/T17; bestehender 414-Objekte-Fixture und No-op-Roundtrip erhalten.

### WLD-06 · Partition & Streaming

Cells, owner/overlap, prefetch, cancellation, leases und visual residency.

↳ [NEM · P1 · WLD-06 · WLD-P06e · Map Loading und Visual Cell Streaming in Nemisis pilotieren](../tasks/WLD.md#nem-6391addc)
WLD-T23/T24/T36; kein falscher World Publish oder ungeplanter sync IO während Playing.

### WLD-07 · Render World Integration

Persistent RND scene, batch compatibility, material sharing, LOD/HLOD und optional room visibility.

↳ [NEM · P1 · WLD-07 · WLD-P07e · Nemisis World-Presentation auf gemeinsame Instance-/Material-/LOD-Verträge migrieren](../tasks/WLD.md#nem-158107bc)
WLD-T25–28/T35; historische visuelle Identität erhalten; Owner review offen.

### WLD-08 · Terrain & Environment

Tiles, seam, heightfield/mesh, species/seed, environment and surface regions.

↳ [NEM · P1 · WLD-08 · WLD-P08d · Nysa-Terrain-Shelf gegen gemeinsamen Terrain-/Collision-Vertrag evaluieren](../tasks/WLD.md#nem-c69ebf52)
WLD-T29/T35; dokumentierter Vergleich, keine ungeprüfte Collision-Änderung.

↳ [NEM · P1 · WLD-08 · WLD-P08e · Nysa-Biome und Lore Environment Profiles datengetrieben migrieren](../tasks/WLD.md#nem-bb258076)
WLD-T30/T33/T35; reproduzierbare Profile, keine ungewollte Map-Identitätsänderung.

### WLD-09 · Gameplay World

Typed markers, spawn/traversal profiles, manifest und actual headless consumer.

↳ [NEM · P0 · WLD-09 · WLD-P09d · Nemisis World-Package-Adapter und Gameplay-Fingerprint-Parität integrieren](../tasks/WLD.md#nem-b645f5f8)
WLD-T24/T32/T33; client/server identische gameplay-relevante Inputs, ohne Render-Pflicht.

↳ [NEM · P1 · WLD-09 · WLD-P09e · Authored Gameplay Entities im Training und Match tatsächlich konsumieren](../tasks/WLD.md#nem-0304167f)
WLD-T32/T33/T34; keine unimplementierten Objective-Modi implizit aktivieren.

### WLD-11 · Map Migration & Pilots

Frontier, Nysa, Helion mit source/consumer parity und working copies.

↳ [NEM · P1 · WLD-11 · WLD-P04g · Frontier Yard als modularen Prefab-/Material-Consumer pilotieren](../tasks/WLD.md#nem-5d5a8248)
WLD-T08/T10/T11/T25/T26/T34; bestehende 81 Objekt-Records als Referenz, kein Verlust.

↳ [NEM · P1 · WLD-11 · WLD-P06f · Nysa als komplexen World-Cell-/Terrain-/Render-Pilot migrieren](../tasks/WLD.md#nem-10b73d3e)
WLD-T16–19/T22–24/T29/T30/T35; kein gemessener FPS-Gewinn vor Abnahme.

↳ [NEM · P1 · WLD-11 · WLD-P09f · Helion als zweiten World-Package- und Multiplayer-Consumer prüfen](../tasks/WLD.md#nem-d1565fe4)
WLD-T33/T35/T36; zweiter Consumer, keine separate Match Runtime.

### WLD-12 · Production Acceptance

World contract, native roundtrip, 6v6 performance, lifecycle soak und owner gates.

↳ [NEM · P0 · WLD-12 · WLD-P10b · Nemisis World- und 6v6-Consumer-Acceptance abnehmen](../tasks/WLD.md#nem-8903ddff)
WLD-T24/T33–36; kein Freigabeversprechen bei fehlender Consumer-/Owner-Abnahme.

### 🏁 Production Gates

- [ ] G1 · Baseline / Revisions
- [ ] G2 · Schema / Collision / Source
- [ ] G3 · Hierarchy / Prefab / Cook
- [ ] G4 · Spatial / Render / Residency
- [ ] G5 · Terrain / Environment
- [ ] G6 · Gameplay / Headless
- [ ] G7 · Native Studio / Roundtrip
- [ ] G8 · Scale / Production

**G1 · Baseline / Revisions:** Exact Engine/Game/UI pins, seven .map counts, Nysa metadata, Frontier fixture, existing CI evidence; WLD-T01/02/35.

**G2 · Schema / Collision / Source:** WLD-T01–05/T10–18; supported schema, explicit proxies, spawn/clearance and protected source.

**G3 · Hierarchy / Prefab / Cook:** WLD-T06–09/T19/T31; stable IDs, typed properties, reproducible staged outputs and closure.

**G4 · Spatial / Render / Residency:** WLD-T20–28; conservative oracle, no stale publication, shared geometry, RND batch/LOD and gameplay fully resident.

**G5 · Terrain / Environment:** WLD-T29/30; seam, support/feel, seed stability, visual parity, no unintended collision change.

**G6 · Gameplay / Headless:** WLD-T13/14/24/32/33; exact manifest, no render assets, server-ready, actual local/match consumer.

**G7 · Native Studio / Roundtrip:** WLD-T16/17/31/34; reproduce current native failure, save/reopen/cook/play actual executable, HiDPI/Owner separate.

**G8 · Scale / Production:** WLD-T35/36; 1/2/12 players, actual CPU/GPU/bytes, 165 FPS target and world load/unload soak; no release claim from static tests.

WLD-P10 Gesamtpaket späterer Ausbau P2; konkrete native Roundtrip-/Production-Blocker P0, ohne Änderung bereits bestehender Status. Frontier als kleiner modularer Pilot, Nysa komplexer Cell/Terrain Pilot, Helion zweiter Multiplayer-Consumer. Vollständige Collision vor Matchbeginn; visual streaming nur presentation. Kein Big-Bang-Rewrite.

---

<a name="kapitel-19"></a>

## 🎧 AUD · Roadmap & Agent-Packages

**Geplant** **Audit 06.12.2026**

> **🧭 Reihenfolge**
>
> Phasen sind technische Abhängigkeiten, keine Termine. P0 Legacy-Korrektheit und Baseline zuerst. Neue Runtime-Tasks nutzen bestehende AST/CORE/MOV/NET/PHY/WLD-Verträge; optionale HRTF/Voice/Acoustics R&D haben eigene Evaluations-Gates.

- **AUD-00 · Baseline & Diagnostics** · Reproduzierbare aktuelle Code-/Device-/Cue-Baseline, Trace und offene Hardware-Gates.
- **AUD-01 · Correctness Foundation** · Event-Identity, Legacy Voice Selection, Preemption, Reset und Device Failure absichern.
- **AUD-02 · Audio Runtime & Backend** · SDL Referenz, miniaudio Evaluation, Backend-Fassade und Null/Offline.
- **AUD-03 · Real-time Processing** · Sample Clock, Bounded Queues, vorallokierte Buffers, Callback und Device State Machine.
- **AUD-04 · Audio Asset Pipeline** · Decoder, SoundEvent, Provenance, AST Cooking und gemeinsame Resident Clips.
- **AUD-05 · Voice Management & Mixing** · Voice Handles, Concurrency, Virtualisierung, Buses, DSP und Settings.
- **AUD-06 · Spatial Audio** · Listener/Emitters, Coordinate Adapter, Attenuation, Stereo und optional HRTF.
- **AUD-07 · Gameplay & Movement Audio** · Surface, bestätigte Kontakte, Movement Loops und Action Timeline.
- **AUD-08 · Acoustic World** · Acoustic Materials, Queries, Rooms, Reverb und optionale Probe Bakes.
- **AUD-09 · Environment & Streaming** · Ambient Regions, Decoder Streaming, Cell Residency, optionale Music.
- **AUD-10 · Network Audio** · Gemeinsame NET Events/Timeline, Remote Emitters, später separater Voice Chat.
- **AUD-11 · Studio Audio Authoring** · Content-/World-/Diagnostics-Views, SoundEvent und tatsächliche Preview.
- **AUD-12 · Production Acceptance** · Offline/Device/Hörtests, 6v6, Soak, Performance, Studio-to-Game.

### Agent-Packages
| Package | Priorität | Scope |
| --- | --- | --- |
| AUD-P01 | P0 | Baseline, Device Smoke & Diagnostics |
| AUD-P02 | P0 | Event Correctness & Prediction |
| AUD-P03 | P0 | Runtime & Backend Evaluation |
| AUD-P04 | P0 | Real-time Processing & Device Recovery |
| AUD-P05 | P1 | Assets, Mixer & Voice Management |
| AUD-P06 | P1 | 3D Spatialization & HRTF |
| AUD-P07 | P1 | Movement, Surface & Character Audio |
| AUD-P08 | P1 | Acoustic World & Environment |
| AUD-P09 | P1 | Remote Audio & Streaming |
| AUD-P10 | P2 | Studio & Production Acceptance |

---

### AUD-00 · Baseline & Diagnostics

Reproduzierbare aktuelle Code-/Device-/Cue-Baseline, Trace und offene Hardware-Gates.

- **Owner-Aufgaben dieses Projekts** · 1
- **Fachphase gesamt** · 2
- **Status** · Offen; keine Frist

↳ [NEM · P0 · AUD-00 · AUD-P01b · Lokale und Match-Audio-Cues und Replay-Differenzen inventarisieren](../tasks/AUD.md#nem-d40a32e9)
AUD-T11–16, T21–25: konkrete Trace-Fixtures mit erwarteten Event-IDs und Status.

---

### AUD-01 · Correctness Foundation

Event-Identity, Legacy Voice Selection, Preemption, Reset und Device Failure absichern.

- **Owner-Aufgaben dieses Projekts** · 3
- **Fachphase gesamt** · 6
- **Status** · Offen; keine Frist

↳ [NEM · P0 · AUD-01 · AUD-P02b · Lokalen Cue Mapper auf echte Event-Identitäten migrieren](../tasks/AUD.md#nem-f58ae0fd)
AUD-T01, T11–12, T22–24: Referenzverhalten erhalten, Datenverlust entfernt.

↳ [NEM · P0 · AUD-01 · AUD-P02c · Match-Audio von Counter-Differenzen auf tatsächliche neue Presentation-Events umstellen](../tasks/AUD.md#nem-3c13ef57)
AUD-T12–15: keine doppelten oder aus Reconciliation erfundenen Cues.

↳ [NEM · P0 · AUD-01 · AUD-P02d · Audio-World-/Life-Reset und alte Voice-Lifetimes kontrollieren](../tasks/AUD.md#nem-7ed6d641)
AUD-T15: kein unbeabsichtigter alter World-/Life-Sound nach Wechsel.

---

### AUD-02 · Audio Runtime & Backend

SDL Referenz, miniaudio Evaluation, Backend-Fassade und Null/Offline.

- **Owner-Aufgaben dieses Projekts** · 0
- **Fachphase gesamt** · 2
- **Status** · Offen; keine Frist

**Gemeinsame Consumer-Gates:** ENG · P0 | AUD-02 · AUD-P03b · SDL-Referenz und miniaudio-Backend-Piloten vergleichen, ENG · P0 | AUD-02 · AUD-P03c · Allgemeine AudioEngine-Fassade und Null-/Offline-Backend bereitstellen; kanonische Karten im jeweiligen Projekt.

---

### AUD-03 · Real-time Processing

Sample Clock, Bounded Queues, vorallokierte Buffers, Callback und Device State Machine.

- **Owner-Aufgaben dieses Projekts** · 0
- **Fachphase gesamt** · 3
- **Status** · Offen; keine Frist

**Gemeinsame Consumer-Gates:** ENG · P0 | AUD-03 · AUD-P04b · Sample Clock und blockgenaues Audio Scheduling entwickeln, ENG · P0 | AUD-03 · AUD-P04c · Bounded Audio Command Queue und Echtzeit-Ownership umsetzen, ENG · P0 | AUD-03 · AUD-P04d · Audio Device State Machine und Formatwechsel im neuen Backend integrieren; kanonische Karten im jeweiligen Projekt.

---

### AUD-04 · Audio Asset Pipeline

Decoder, SoundEvent, Provenance, AST Cooking und gemeinsame Resident Clips.

- **Owner-Aufgaben dieses Projekts** · 1
- **Fachphase gesamt** · 4
- **Status** · Offen; keine Frist

↳ [NEM · P1 · AUD-04 · AUD-P05d · Synthetische Referenz-Cues und authored Sound Library über AST konsumieren](../tasks/AUD.md#nem-665d458e)
AUD-T01, T29–30, T35: funktionierende Bank mit klarer Provenance; keine erfundene Art-Abnahme.

---

### AUD-05 · Voice Management & Mixing

Voice Handles, Concurrency, Virtualisierung, Buses, DSP und Settings.

- **Owner-Aufgaben dieses Projekts** · 1
- **Fachphase gesamt** · 6
- **Status** · Offen; keine Frist

↳ [NEM · P1 · AUD-05 · AUD-P05j · Audio Settings in GameSettings und bestehende Persistenz integrieren](../tasks/AUD.md#nem-2632c508)
AUD-T33: gespeicherte Einstellungen wirken tatsächlich im Mixer; keine Audio-Settings im autoritativen Gameplay-Manifest.

---

### AUD-06 · Spatial Audio

Listener/Emitters, Coordinate Adapter, Attenuation, Stereo und optional HRTF.

- **Owner-Aufgaben dieses Projekts** · 1
- **Fachphase gesamt** · 4
- **Status** · Offen; keine Frist

↳ [NEM · P1 · AUD-06 · AUD-P06d · Lokale Audio-Perspektive aus Camera-/Character-Vertrag publizieren](../tasks/AUD.md#nem-58442889)
AUD-T15, T17: gleiche gültige Listener-Perspektive unabhängig vom Render-Hitch.

---

### AUD-07 · Gameplay & Movement Audio

Surface, bestätigte Kontakte, Movement Loops und Action Timeline.

- **Owner-Aufgaben dieses Projekts** · 3
- **Fachphase gesamt** · 4
- **Status** · Offen; keine Frist

↳ [NEM · P1 · AUD-07 · AUD-P07b · Footstep- und Landing-Cues mit Surface und bestätigter Intensität verbinden](../tasks/AUD.md#nem-cff70c1c)
AUD-T22–24: bestätigte Kontakte stimmen mit Audio-Event und Surface überein.

↳ [NEM · P1 · AUD-07 · AUD-P07c · Movement-Abilities und kontinuierliche Surface Loops konsumieren](../tasks/AUD.md#nem-39d645e1)
AUD-T25, T12–16: genau eine gültige Loop-Instance je Scope, keine Änderung von Movement-Regeln.

↳ [NEM · P1 · AUD-07 · AUD-P07d · Equipment- und Action-Audio an gemeinsame ANM-/GPL-Timeline anbinden](../tasks/AUD.md#nem-a1fe0df9)
AUD-T12–15, T25, T35: konsistente Action Timeline und keine doppelte Wiedergabe.

---

### AUD-08 · Acoustic World

Acoustic Materials, Queries, Rooms, Reverb und optionale Probe Bakes.

- **Owner-Aufgaben dieses Projekts** · 1
- **Fachphase gesamt** · 5
- **Status** · Offen; keine Frist

↳ [NEM · P1 · AUD-08 · AUD-P08e · Nysa-/Helion-Raumabschnitt als Acoustic Consumer pilotieren](../tasks/AUD.md#nem-8bade2f5)
AUD-T26–28, T36: tatsächlicher Map-Consumer; keine vollständige Map-Hörabnahme aus Fixture ableiten.

---

### AUD-09 · Environment & Streaming

Ambient Regions, Decoder Streaming, Cell Residency, optionale Music.

- **Owner-Aufgaben dieses Projekts** · 2
- **Fachphase gesamt** · 4
- **Status** · Offen; keine Frist

↳ [NEM · P1 · AUD-09 · AUD-P09c · Datengetriebene Nemisis Map-Ambience-Profile pilotieren](../tasks/AUD.md#nem-c7563f02)
AUD-T27, T30–31, T36: tatsächlicher Consumer, keine erfundenen fertigen Map-Soundtracks.

↳ [NEM · P2 · AUD-09 · AUD-P09d · Optionalen Music-/Menu-Audio-Consumer entwickeln und validieren](../tasks/AUD.md#nem-f3e8315b)
AUD-T31–33: Music getrennt vom Gameplay, Produkt-/Sound-Design-Freigabe offen.

---

### AUD-10 · Network Audio

Gemeinsame NET Events/Timeline, Remote Emitters, später separater Voice Chat.

- **Owner-Aufgaben dieses Projekts** · 3
- **Fachphase gesamt** · 3
- **Status** · Offen; keine Frist

↳ [NEM · P1 · AUD-10 · AUD-P09e · Remote Audio Events in vorhandene NET-/GPL-Presentation-Verträge integrieren](../tasks/AUD.md#nem-435c104c)
AUD-T12–16, T21: gemeinsame Timeline und keine doppelte Replication.

↳ [NEM · P1 · AUD-10 · AUD-P09f · Entfernte Character Emitter unabhängig von Render Visibility betreiben](../tasks/AUD.md#nem-bb737a4c)
AUD-T21–25, T36: Audio unabhängig von Render LOD, kein unzulässiger Informationsgewinn gegenüber vereinbarter Spielregel.

↳ [NEM · P2 · AUD-10 · AUD-P09g · Separaten optionalen Voice-Chat-Medienpfad evaluieren](../tasks/AUD.md#nem-0a70d43d)
Optionale R&D-Abnahme, keine Voice-Chat-Freigabe als Bedingung für reguläre Audio-Production Acceptance.

---

### AUD-11 · Studio Audio Authoring

Content-/World-/Diagnostics-Views, SoundEvent und tatsächliche Preview.

- **Owner-Aufgaben dieses Projekts** · 0
- **Fachphase gesamt** · 6
- **Status** · Offen; keine Frist

**Gemeinsame Consumer-Gates:** ENG · P1 | AUD-11 · AUD-P01c · Audio Trace, Mixer-Metriken und blockbasierte Echtzeit-Diagnostics bereitstellen, STU · P1 | AUD-11 · AUD-P10a · Sound Browser und Waveform Preview in bestehenden Content-Bereich integrieren, STU · P1 | AUD-11 · AUD-P10b · Sound Event Designer und Surface-/Action-Mapping authoren, STU · P1 | AUD-11 · AUD-P10c · Mixer-, Attenuation- und Voice-Inspector in Studio integrieren, STU · P1 | AUD-11 · AUD-P10d · Acoustic Region-, Emitter- und Room-Authoring in World Workspace integrieren, STU · P1 | AUD-11 · AUD-P10e · Audio Diagnostics in bestehende Trace-/Memory-Ansichten einbinden; kanonische Karten im jeweiligen Projekt.

---

### AUD-12 · Production Acceptance

Offline/Device/Hörtests, 6v6, Soak, Performance, Studio-to-Game.

- **Owner-Aufgaben dieses Projekts** · 1
- **Fachphase gesamt** · 3
- **Status** · Offen; keine Frist

↳ [NEM · P0 · AUD-12 · AUD-P10f · Nemisis 6v6 Spatial-/Movement-Audio und Consumer-Abnahme durchführen](../tasks/AUD.md#nem-253bc594)
AUD-T21–28, T33–36: tatsächliche Spielabnahme; 165 FPS nicht aus Audiobudget ableiten.

### Gemeinsame Gates

- **AUD-G01 · Offline / compatibility** · Vorhandene Synthese-/Cue-Tests, Null/Offline, Headless/SDK; exakte Pins und Backend-Flags.
- **AUD-G02 · Device & lifecycle** · Separate --device Lane, physische Geräte/Formatwechsel, Fault Injection, Reopen/Shutdown.
- **AUD-G03 · Event / timeline** · Local/Match parity, Replay, Counter corrections, Life/World/late events und sample scheduling.
- **AUD-G04 · Assets / mixer / real-time** · Decode, Cook, Cache, Voice budget, DSP, Queue, Streaming, 1h/4h Soak und Loopback.
- **AUD-G05 · Spatial / acoustic** · Stereo math, Coordinate adapter, Hörtests, optionaler HRTF, Outdoor/Indoor/Connected Rooms, Nysa/Helion.
- **AUD-G06 · Gameplay / network** · Surface/Footsteps, Movement/Action Loops, Remote-Relevance und NET impairment.
- **AUD-G07 · Studio-to-game** · Import/Event/Surface/World/Mixer Preview, Save/Reopen/Cook, tatsächlicher Runtime-Consumer; nativer Blocker separat.
- **AUD-G08 · Production & owner** · 6v6, Hardware, Accessibility/Fairness, echte Hör- und Owner-Abnahme, dokumentierte Budgets; Voice Chat optional.

- [ ] P0: Device/Events/Timing
- [ ] Backend-Entscheidung mit Testnachweis
- [ ] Surface und Remote Timeline
- [ ] Offline/Device/Hörtests getrennt
- [ ] Studio-to-Game und Owner-Abnahme

### Quellen & Keywords (AUD)

[`game/src/GameApp.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp) · [`game/src/net/GameAppMatch.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp) · [`game/src/net/FacilityMatchClient.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatchClient.cpp) · [`game/src/net/FacilityMatchCodec.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatchCodec.cpp) · [`game/src/audio/GameAudio.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/audio/GameAudio.cpp) · [`game/src/player/PlayerAnimation.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerAnimation.cpp) · [`game/include/nemisis/player/PlayerAnimation.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/player/PlayerAnimation.hpp) · [`game/src/movement/FacilityMotor.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/movement/FacilityMotor.cpp) · [`game/include/nemisis/dev/GreyboxCollision.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/dev/GreyboxCollision.hpp) · [`game/include/nemisis/settings/GameSettings.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/settings/GameSettings.hpp) · [`game/src/settings/UserSettingsPersistence.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/settings/UserSettingsPersistence.cpp) · [`tests/game_audio_tests.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/game_audio_tests.cpp) · [CI Ubuntu Job 145109750763](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905805/job/145109750763) · [CI Windows Job 145109750548](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905805/job/145109750548)

Keywords: AUD, Audio Engine, Events, Sample Clock, Voice Lifetime, Surface Audio, Spatialization, HRTF, Acoustics, Mixer, Studio.

---

<a name="kapitel-20"></a>

## 🧭 STU · Roadmap und Agent-Packages · Nemisis

**13 Phasen, 10 übergeordnete Packages.** Keine erfundenen Termine. Neue Aufgaben offen; P0/P1/P2 sind Planungsprioritäten. Frühere Fachaufgaben bleiben kanonisch.

- **STU-00 · Baseline & Native Validation** · CI-Blocker, tatsächliche Features, Revisionsnachweise und Cold/Warm-Messungen.
- **STU-01 · Correctness Foundation** · Dirty State, Safe Save, Input Recovery und Playtest Ownership; WLD-10 Source Protection wiederverwenden.
- **STU-02 · Studio Application Architecture** · Lifecycle, Services, allgemeine Documents und Commands; existierende World-/Grip-Adapter erhalten.
- **STU-03 · UI Framework & Design System** · Dear ImGui behalten, gemeinsame Components/Properties, Docking, DPI, Draw-Packet-Verträge.
- **STU-04 · Viewport & Preview Runtime** · Offscreen Targets, Camera/Input Revision, cancellable Jobs, Resource Leases, Preview Worlds.
- **STU-05 · Content & Asset Management** · AST Import/Reimport/Cook, revisionsbasierte World Refreshes, echte Job-/Dependency-/Asset-Status.
- **STU-06 · World & Construction Tools** · CORE-/WLD-Hierarchy, Prefabs, Construction, Terrain, Collision, Cells im vorhandenen Workspace.
- **STU-07 · Character & Rig Designer** · Character Archetype, Movement Controller, Rig/IK, Attachments und First-/Third-Person.
- **STU-08 · Animation & Graph Authoring** · Gemeinsamer Graph Canvas und Timeline, persistente Animation Assets, Retarget Preview.
- **STU-09 · Materials, Gameplay, Audio & UI** · Parameterbasierte Material- und fachliche Authoring-Tools, gemeinsame Graph UI, RmlUi Preview.
- **STU-10 · Laboratories & Diagnostics** · CORE Metrics und fachliche Diagnostics, reproduzierbare Fixture Runner.
- **STU-11 · Project & Playtest Technology** · Project Manifest, statische Extensions, Prozess-Sessions, sichere CLI und Agent-Tools.
- **STU-12 · Production Acceptance** · Native UI, Hardware, Runtime-Roundtrips, Soak, Recovery und Owner-Abnahme.

| Package | Priorität | Auftrag |
| --- | --- | --- |
| STU-P01 | P0 | Native Validation, CI und Revision Compatibility |
| STU-P02 | P0 | Document Lifecycle, Save Safety und Playtest Ownership |
| STU-P03 | P0 | Studio UI Framework, Input und Design System |
| STU-P04 | P1 | Asynchronous Assets und Preview Runtime |
| STU-P05 | P1 | World-, Prefab- und Construction-Authoring |
| STU-P06 | P1 | Character Designer, Rigging und First Person |
| STU-P07 | P1 | Timeline und allgemeine Graph-Authoring-Technologie |
| STU-P08 | P2 | Material-, Gameplay-, Audio- und UI-Editor |
| STU-P09 | P1 | Diagnostics und Engine Laboratories |
| STU-P10 | P2 | Project Services, Agent Tools und Production Acceptance |

---

### STU-00 · Baseline & Native Validation

CI-Blocker, tatsächliche Features, Revisionsnachweise und Cold/Warm-Messungen.

**Gate:** Exakte Source-/Build-/Device-Identität, acht native Prüfschritte mit separater physischer/Owner-Abnahme.

**Vorhandene kanonische Fachaufgaben / gemeinsame Abhängigkeiten:**

↳ [HQ · P0 · Revisionsregister vor Consumer-Test aktualisieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/INTEGRATION.md#hq-3d61414d)
Studio Main vs. tatsächliche Game/UI-Pins, Schema 4 / 3, ImGui-Pin und sechs erfolgreiche native Schritte plus X11-Abbruch und nicht erreichten Workspace-Test getrennt dokumentieren.

↳ [HQ · P0 · #128-Kandidat gegen Game und Studio validieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/INTEGRATION.md#hq-d697e9b8)
#128-Kandidat auf exakt gepinntem Game/Editor prüfen; Save Grip und Mesh-Collision-Inspector sind kein tatsächlicher Runtime-Nachweis.

↳ [HQ · P0 · Produktionspin nach Freigabe migrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/INTEGRATION.md#hq-b7530974)
Vor Repin STU-T04–05, WLD Schema-4 und vollständige native Consumer-Gates belegen; kein automatischer Pinwechsel.

↳ [NEM · P0 · WLD-01 · WLD-P02c · World-Schema-4-Consumer-Gate am tatsächlichen Game-/Studio-Pin durchführen](../tasks/WLD.md#nem-743e66c1)
Schema-4 Gate auch als geladene World/GameplayManifest Identity im tatsächlichen Playtest melden, kein stiller Pinwechsel.

---

### STU-07 · Character & Rig Designer

Character Archetype, Movement Controller, Rig/IK, Attachments und First-/Third-Person.

**Gate:** Gespeichertes Character-/Rig-Profile tatsächlich im Nemisis-Consumer; gemeinsame Pose und Motor.

**Vorhandene kanonische Fachaufgaben / gemeinsame Abhängigkeiten:**

↳ [NEM · P1 · ANM-07 · ANM-P07b · Nemisis Equipment-Presentation auf gemeinsame Grip-/Socket-Verträge umstellen](../tasks/ANM.md#nem-001124b9)
Echte Nemisis Equipment-Presentation mit gespeichertem Studio-Grip/Rig und shared pose/camera/clip identity abgleichen.

---

### STU-09 · Materials, Gameplay, Audio & UI

Parameterbasierte Material- und fachliche Authoring-Tools, gemeinsame Graph UI, RmlUi Preview.

**Gate:** Mindestens ein vollständiger Runtime-Roundtrip je freigegebenem Dokumenttyp; optionale Graph R&D separat.

- **Neue native Tasks · 0/1** · 0 %

↳ [NEM · P1 · STU-09 · STU-P08d · Einen realen Nemisis-Screen über vorhandenen RmlUi-Consumer migrieren](../tasks/STU.md#nem-e9266f5d)
STU-T32: tatsächlicher Game-Screen konsumiert gültige UI-Daten; historische Gallery-Werte kein Produktionsnachweis.

---

### STU-11 · Project & Playtest Technology

Project Manifest, statische Extensions, Prozess-Sessions, sichere CLI und Agent-Tools.

**Gate:** Isoliertes Projekt mit exakten Revisionsverträgen bauen, prüfen und spielen.

- **Neue native Tasks · 0/2** · 0 %

↳ [NEM · P0 · STU-11 · STU-P02g · Game Playtest Admission mit Build-/World-/Manifest-Handshake absichern](../tasks/STU.md#nem-9704e6a4)
STU-T04–05, T34–35: Start einer gültigen Datei allein reicht nicht; echte geladene Revision wird belegt.

↳ [NEM · P1 · STU-11 · STU-P09c · Mehrprozess-Playtest mit isolierten Profiles und echten Match-Identitäten bereitstellen](../tasks/STU.md#nem-9e4fa61b)
STU-T34–35: echte Prozessgruppen und gemeinsame Manifest-Identitäten, keine zweite Netzwerkruntime.

**Vorhandene kanonische Fachaufgaben / gemeinsame Abhängigkeiten:**

↳ [NEM · P0 · Reproduzierbaren vollständigen Match-Test erstellen/prüfen](../tasks/BASE.md#nem-7893fa02)
Bestehenden Match-Test als gemeinsamen Studio PlaytestSession-Consumer nutzen: Build-/World-/Manifest-Handshake und isolierte Prozesse/Profiles.

↳ [NEM · P1 · Nysa-3 Authoring-Roundtrip am Consumer prüfen](../tasks/BASE.md#nem-49af50ae)
Nysa Working Copy über gemeinsame Document Transaction und versionierten Playtest öffnen; kanonische .map und Cook Sources erhalten.

↳ [NEM · P0 · WLD-01 · WLD-P02d · Lokalen Playtest als abgestufte World-Validation organisieren](../tasks/WLD.md#nem-5194d91a)
Abgestufte World Validation mit actual Game readiness/loaded revision verbinden; save/existence nicht allein playable.

↳ [NEM · P0 · WLD-02 · WLD-P03c · Persistente Nysa-Record-IDs und Promotion-Referenzen absichern](../tasks/WLD.md#nem-d2ab168c)
Nysa Record identity und byte-preserving no-edit roundtrip beim statischen ProjectMapFormat-Adapter erhalten.

### 🚦 Fünf integrierte Vertical Slices

- **1 · Reliable Studio Foundation** · Native CI, Save, Dirty State, Input, Document Transactions und Diagnostics
- **2 · World & Content Workflow** · Frontier Yard/Nysa bearbeiten, Save/Reopen/Cook/Playtest
- **3 · Character & First Person** · Import, Motor/Abilities, Rig, Equipment, tatsächlicher Game-Consumer
- **4 · Animation & Material** · Persistente Timeline/Graph/Material Instance und echte Preview
- **5 · Full Game Development Environment** · Freigegebene GPL/AUD/UI Authoring-Tools, Laboratories, Production-Gates

Nicht alle Phasen sind rein sequentiell. Native Task-Abhängigkeiten sind maßgeblich; fachliche Consumer und Pilot-Reihenfolge koordinieren. Optionale Research-Aufgaben (mehrere Viewports, Shader Graph, UI Authoring, dynamische Plugins, Embedded PIE) sind nicht automatisch Release-Pflicht.

### 🔗 Quellen und Keywords · STU

Fachanalyse 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · beide Game/UI-Pins `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Dokumentation 07.12.2026.

[`tools/world_editor/CMakeLists.txt`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/CMakeLists.txt) · [`tools/world_editor/app/EditorApplication.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/app/EditorApplication.cpp) · [`tools/world_editor/document/EditorSession.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/document/EditorSession.hpp) · [`tools/world_editor/document/WorldFile.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/document/WorldFile.cpp) · [`tools/world_editor/ui/studio/StudioUi.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/ui/studio/StudioUi.cpp) · [`tools/world_editor/ui/studio/StudioDrawData.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/ui/studio/StudioDrawData.cpp) · [`tools/world_editor/ui/studio/ImGui.cmake`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/ui/studio/ImGui.cmake) · [`tools/world_editor/workspaces/StudioWorkspace.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/workspaces/StudioWorkspace.hpp) · [`tools/studio/Run-StudioValidation.py`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/studio/Run-StudioValidation.py) · [`docs/NOVACORE_STUDIO_LAUNCHER.md`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/NOVACORE_STUDIO_LAUNCHER.md) · [`docs/ui/UI_ROADMAP.md`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/ui/UI_ROADMAP.md) · [Native CI](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905858/job/145109749214)

Keywords: STU, Studio, Editor, Document, Transactions, ImGui, Preview, RmlUi, Runtime Roundtrip, Native QA.
