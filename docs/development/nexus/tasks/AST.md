# Nemisis · Assets und Content-Pipeline

[Gemeinsame Integration](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/README.md) · [NovaCore Engine](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/README.md) · [Nemisis](../README.md) · [NovaCore Studio](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/README.md)

1 Aufgabe · [Reihenfolge](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/ORDER.md) · [NovaCore Engine](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AST.md) · [NovaCore Studio](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/AST.md)

| Aufgabe | Nexus | Stufe | Direkte Voraussetzungen |
| --- | --- | ---: | ---: |
| [AST-09 · AST-P06 · Game-Asset-Loading an gemeinsame Engine-Verträge migrieren](#nem-04d2ce63) | P0 · Offen | 12 | 6 |

<a name="nem-04d2ce63"></a>

## NEM · P0 | AST-09 · AST-P06 · Game-Asset-Loading an gemeinsame Engine-Verträge migrieren

**Offen** · Priorität `high` · Stufe 12 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · AST-P03 · Shared Geometry ohne Material-/Tiling-Kopien](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AST.md#eng-aff4cbc1) · [ENG · Typisierte Asset Handles, Revisionen und CPU-Leases entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AST.md#eng-dd651d0b) · [ENG · Asset-Streamer mit I/O, Decode und Residency verbinden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/RND.md#eng-94def849) · [ENG · Versionierte Asset-Packages und Client-/Server-Closure pilotieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AST.md#eng-adb82a30) · [NEM · Nysa-3 Authoring-Roundtrip am Consumer prüfen](BASE.md#nem-49af50ae) · [NEM · CORE-P08d · Bestehenden Asset-jthread als gemeinsamen Job-/IO-Consumer pilotieren](CORE.md#nem-494bd76f)

**Direkte Folgeaufgaben**  [ENG · Content-Produktionsgates, Clean Checkout und Stress-Matrix abnehmen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AST.md#eng-6fbcbb19) · [NEM · WLD-P06e · Map Loading und Visual Cell Streaming in Nemisis pilotieren](WLD.md#nem-6391addc) · [NEM · AUD-P05d · Synthetische Referenz-Cues und authored Sound Library über AST konsumieren](AUD.md#nem-665d458e)

GameApp.cpp updatePlayableResourceLoading/loadPlayableResources, DevAssetBindings, GameAssetCatalog, AuthoredMeshes und StageRuntimeData.cmake: vorhandenen jthread/StopToken/Loading-Screen/Cache erhalten, Engine LoadPlan und Asset Handles als gemeinsamen Mechanismus nutzen. Map/Operator/Item-Pflichtassets und Policy verbleiben Game. Keine doppelte Registry/Scheduler; RND-08 Render-Consumer separat erhalten. Erst am exakten Pin, keine automatische Produktionspin-Änderung.

Abnahme:

- [ ] CPU-Import, GPU-Registrierung und tatsächliche readiness klar trennen <!-- 26e8d4f2-6225-5093-bdd8-5af90169a3a1 -->
- [ ] Loading Screen responsive, Abbruch/Map-Wechsel ohne stale Assets <!-- d14d9169-b7fc-598b-8e39-cf52183f14b8 -->
- [ ] Shared Geometry bei unterschiedlichen Texture/Tiling-Overrides <!-- fa1d4ad9-5f57-5522-afa1-5cf91ccf6ac9 -->
- [ ] Required T0 Match-/Collision-/Hitbox-Assets vor Matchstart resident <!-- cc98d3f1-e075-5edd-bb24-967eeced0f2b -->
- [ ] Nysa/Facility Roundtrip, Cold/Warm und Clean Checkout am exakten Pin <!-- b477c67b-10a6-5e6e-b237-d3dff89593b9 -->

Planung 05.12.2026 · Quellcode-Audit, keine neue Implementierung oder Abnahme. Vor Umsetzung Scope, tatsächliche Revisionen und gemeinsame RND-Verträge abgleichen.

Physics Deep Dive 05.12.2026 · Ergänzung:
PHY-10 · Engine Asset-Loading und kanonische collision packages verknüpfen; kritische Simulationsdaten vor Match, unabhängig von visueller Residency.

**CORE Consumer-Ergänzung · 06.12.2026:** Bestehenden GameApp CPU-only jthread-Pfad zuerst als CORE Job-/IO-Consumer pilotieren; Stop/Join, release/acquire, abandoned cache und Main GPU Registrierung erhalten.

World Deep Dive 06.12.2026 · Ergänzung (WLD, offen):
Existing Game import/cancel/cache and upload consumer an world epoch und cell requests anbinden; complete gameplay closure before Playing.

**AUD-Integration (06.12.2026; offen):** Nemisis Audio Assets über vorhandene AST Registry und sichere Load Plans konsumieren.
Kanonische Audio-Consumer: NEM · P1 | AUD-04 · AUD-P05d · Synthetische Referenz-Cues und authored Sound Library über AST konsumieren (Task 665d458e-cc0f-5598-9dc4-c5df4701173c). Bestehende fachliche Ownership und Status unverändert; dies ist keine zusätzliche harte Voraussetzung für frühere Teilabnahmen.

**Weitere Teilschritte**

- [ ] Bestehenden GameApp CPU-only jthread-Pfad zuerst als CORE Job-/IO-Consumer pilotieren; Stop/Join, release/acquire, abandoned cache und Main GPU Registrierung erhalten. <!-- b733a95e-2bc2-50eb-aa7c-7373d762e4bc -->
- [ ] Existing Game import/cancel/cache and upload consumer an world epoch und cell requests anbinden; complete gameplay closure before Playing. <!-- 9770398e-b275-5a8a-8510-dfc6a506a31d -->
- [ ] AUD-Integration: Nemisis Audio Assets über vorhandene AST Registry und sichere Load Plans konsumieren. <!-- 77e857c4-f1de-5967-b895-9c913993d81f -->

`04d2ce63-1b4e-54b2-8870-c7cc628c07e2` · `Nemisis` · `assets` · `AST-09` · `aaa-plan`
<!-- Nexus 017cf292-7af1-5fd9-9f9e-ce95e9cb7034 | 2026-12-05T11:33:03.994Z | 2026-12-06T16:09:41.713Z -->
