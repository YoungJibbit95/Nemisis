# Nemisis · Welt und Level

[Gemeinsame Integration](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/README.md) · [NovaCore Engine](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/README.md) · [Nemisis](../README.md) · [NovaCore Studio](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/README.md)

15 Aufgaben · [Reihenfolge](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/ORDER.md) · [NovaCore Engine](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/WLD.md) · [NovaCore Studio](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/WLD.md)

| Aufgabe | Nexus | Stufe | Direkte Voraussetzungen |
| --- | --- | ---: | ---: |
| [WLD-01 · WLD-P03a · Prototype- und Match-Textreader mit kumulierten Budgets härten](#nem-52a093a3) | P0 · Offen | 4 | 3 |
| [WLD-01 · WLD-P03b · Lore-Cooker von authored Working Copies und Publish-Pfaden entkoppeln](#nem-51d9a9a3) | P0 · Offen | 9 | 2 |
| [WLD-01 · WLD-P02c · World-Schema-4-Consumer-Gate am tatsächlichen Game-/Studio-Pin durchführen](#nem-743e66c1) | P0 · Offen | 18 | 4 |
| [WLD-01 · WLD-P02d · Lokalen Playtest als abgestufte World-Validation organisieren](#nem-5194d91a) | P0 · Offen | 11 | 3 |
| [WLD-02 · WLD-P03c · Persistente Nysa-Record-IDs und Promotion-Referenzen absichern](#nem-d2ab168c) | P0 · Offen | 10 | 2 |
| [WLD-09 · WLD-P09d · Nemisis World-Package-Adapter und Gameplay-Fingerprint-Parität integrieren](#nem-b645f5f8) | P0 · Offen | 34 | 5 |
| [WLD-07 · WLD-P07e · Nemisis World-Presentation auf gemeinsame Instance-/Material-/LOD-Verträge migrieren](#nem-158107bc) | P1 · Offen | 36 | 4 |
| [WLD-06 · WLD-P06e · Map Loading und Visual Cell Streaming in Nemisis pilotieren](#nem-6391addc) | P1 · Offen | 36 | 3 |
| [WLD-08 · WLD-P08d · Nysa-Terrain-Shelf gegen gemeinsamen Terrain-/Collision-Vertrag evaluieren](#nem-c69ebf52) | P1 · Offen | 35 | 4 |
| [WLD-08 · WLD-P08e · Nysa-Biome und Lore Environment Profiles datengetrieben migrieren](#nem-bb258076) | P1 · Offen | 37 | 3 |
| [WLD-09 · WLD-P09e · Authored Gameplay Entities im Training und Match tatsächlich konsumieren](#nem-0304167f) | P1 · Offen | 35 | 4 |
| [WLD-11 · WLD-P04g · Frontier Yard als modularen Prefab-/Material-Consumer pilotieren](#nem-5d5a8248) | P1 · Offen | 37 | 5 |
| [WLD-11 · WLD-P06f · Nysa als komplexen World-Cell-/Terrain-/Render-Pilot migrieren](#nem-10b73d3e) | P1 · Offen | 38 | 7 |
| [WLD-11 · WLD-P09f · Helion als zweiten World-Package- und Multiplayer-Consumer prüfen](#nem-d1565fe4) | P1 · Offen | 39 | 3 |
| [WLD-12 · WLD-P10b · Nemisis World- und 6v6-Consumer-Acceptance abnehmen](#nem-8903ddff) | P0 · Offen | 40 | 8 |

<a name="nem-52a093a3"></a>

## NEM · P0 | WLD-01 · WLD-P03a · Prototype- und Match-Textreader mit kumulierten Budgets härten

**Offen** · Priorität `high` · Stufe 4 · [01 · Nemisis · Development-Liste](../reference/Entwicklung.md)

**Voraussetzungen**  [ENG · WLD-P01a · World-Verträge und Map-Inventar als reproduzierbare Baseline erfassen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/WLD.md#eng-5f82c907) · [ENG · CORE-P03a · Allgemeines readTextFile gegen Seek-/Größen-/Short-Read-Fehler härten](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-984fca49) · [ENG · CORE-P03b · JSON-Grammatik, Unicode, Limits und numerische Konvertierung absichern](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-5335fc4a)

**Direkte Folgeaufgaben**  [NEM · WLD-P02d · Lokalen Playtest als abgestufte World-Validation organisieren](#nem-5194d91a)

**Bestand / Quellcode:** GreyboxWorld.cpp liest line-by-line, finite Prüfung und positive bounds vorhanden; nur studio-world JSON begrenzt. .match prüft Slots, Spawn-Overlap.

**Technische Umsetzung:**

- [ ] Maximale Datei-/Zeilen-/Record-/ID-/Koordinaten-/Light-/Collider-Budgets pro Profil definieren. <!-- 8f335bc4-2237-5619-ac93-62b8186c454b -->
- [ ] Bounded CORE-Reader verwenden und IO-Fehler sowie trailing/duplicate/unknown records sauber trennen. <!-- 5b212002-6b12-5d45-8a32-ae6ae8542f6b -->
- [ ] Studio-Overlay samt nativen Records gemeinsam begrenzen; Schema-Kompatibilität bewahren. <!-- 9c2081a9-7441-5cc3-bfb6-e57a8746b1bf -->
- [ ] Fehlende/ungültige .match-Referenzen und falsche Layout-Identität vor Publication erkennen. <!-- c0422794-a394-50a4-99a1-31fb55c5e992 -->
- [ ] Fuzz-/Fault-Injection und alle sieben unveränderten Map-Fixtures prüfen. <!-- 61729ccc-4681-57ee-954a-b9fab653703d -->

**Abnahme:** WLD-T02/T04/T15/T33; ungültiger Kandidat wird vollständig abgelehnt; normale Maps bleiben lesbar.

**Abhängigkeiten:** ENG · P0 | WLD-00 · WLD-P01a · World-Verträge und Map-Inventar als reproduzierbare Baseline erfassen; ENG · P0 | CORE-01 · CORE-P03a · Allgemeines readTextFile gegen Seek-/Größen-/Short-Read-Fehler härten; ENG · P0 | CORE-01 · CORE-P03b · JSON-Grammatik, Unicode, Limits und numerische Konvertierung absichern

**Quellen (gepinnt):** [`game/src/dev/GreyboxWorld.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/dev/GreyboxWorld.cpp) · [`game/src/net/LoreMatchLayout.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/LoreMatchLayout.cpp) · [`engine/include/novacore/world/WorldJson.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/world/WorldJson.hpp)

**Status:** geplant; keine Implementierung oder neue Abnahme. Audit 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game/UI-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Vor Umsetzung erneut abgleichen.

`52a093a3-eba7-56ed-afe1-dbe78e42a525` · `Nemisis` · `world-level` · `WLD-01` · `aaa-plan`
<!-- Nexus 19422d0f-502d-5c41-ae44-6e08e77253de | 2026-12-06T13:18:24.828Z | 2026-12-06T13:18:24.828Z -->

<a name="nem-51d9a9a3"></a>

## NEM · P0 | WLD-01 · WLD-P03b · Lore-Cooker von authored Working Copies und Publish-Pfaden entkoppeln

**Offen** · Priorität `high` · Stufe 9 · [01 · Nemisis · Development-Liste](../reference/Entwicklung.md)

**Voraussetzungen**  [ENG · WLD-P01a · World-Verträge und Map-Inventar als reproduzierbare Baseline erfassen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/WLD.md#eng-5f82c907) · [ENG · Bestehende Cooker in versionierte Rezepte und Build Graph integrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AST.md#eng-d5bcdb3e)

**Direkte Folgeaufgaben**  [NEM · WLD-P03c · Persistente Nysa-Record-IDs und Promotion-Referenzen absichern](#nem-d2ab168c) · [ENG · WLD-P06a · World-Cook-Rezepte und fachliche Dependency-/Invalidierungsregeln festlegen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/WLD.md#eng-e7e7445a)

**Bestand / Quellcode:** cook_lore_maps.py:153–210 schreibt .map vor Layer-Filter 258–304; studio-world wird nicht aus Python-Recipe erhalten. Launcher empfiehlt Kopien außerhalb kanonischer Pfade.

**Technische Umsetzung:**

- [ ] Source Recipe, Artist Overrides, Workspace Copy und Generated Output eindeutig inventarisieren. <!-- 130a2098-1935-50d9-a5cb-f38df7ade9dd -->
- [ ] Partial --layer/--model-kit darf kanonische Layouts nicht umschreiben; explicit full layout cook separat machen. <!-- 6e722e61-37e4-56b2-a97c-3e712a4786d7 -->
- [ ] In staging erzeugen, Dependency Closure und komplette Outputs prüfen, Manifest erst nach erfolgreichem Commit publizieren. <!-- 1e177a71-b5f6-5cc6-80b5-58c0b42df8e1 -->
- [ ] Bestehende Studio-Overlays durch expliziten Import/merge erhalten; keine automatische Konfliktauflösung oder Überschreibung. <!-- 0478f3ca-4c26-51e1-a9c0-8fb2141ff6b3 -->
- [ ] Sentinel-Overlay, partial cook, Fehlereinbruch nach .map/GLB und reproduzierbare No-op-Cooks testen. <!-- 6c2f08c4-0094-5b84-adf4-98c4c1e39f4c -->

**Abnahme:** WLD-T18/T19; Originaldatei bleibt bei Teilcook/Failure bytegleich; keine fehlenden Artefakte in publizierter Revision.

**Abhängigkeiten:** ENG · P0 | WLD-00 · WLD-P01a · World-Verträge und Map-Inventar als reproduzierbare Baseline erfassen; ENG · P0 | AST-04 · Bestehende Cooker in versionierte Rezepte und Build Graph integrieren

**Quellen (gepinnt):** [`tools/assets/cook_lore_maps.py`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/assets/cook_lore_maps.py) · [`docs/NOVACORE_STUDIO_LAUNCHER.md`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/NOVACORE_STUDIO_LAUNCHER.md)

**Status:** geplant; keine Implementierung oder neue Abnahme. Audit 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game/UI-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Vor Umsetzung erneut abgleichen.

`51d9a9a3-8da6-5543-a0fb-b2d6daedcf03` · `Nemisis` · `world-level` · `WLD-01` · `aaa-plan`
<!-- Nexus 91811ec4-fb2f-51c6-8b36-07e653c69446 | 2026-12-06T13:18:24.828Z | 2026-12-06T13:18:24.828Z -->

<a name="nem-743e66c1"></a>

## NEM · P0 | WLD-01 · WLD-P02c · World-Schema-4-Consumer-Gate am tatsächlichen Game-/Studio-Pin durchführen

**Offen** · Priorität `high` · Stufe 18 · [01 · Nemisis · Development-Liste](../reference/Entwicklung.md)

**Voraussetzungen**  [ENG · WLD-P02a · World-Schema- und Consumer-Capabilities explizit verhandeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/WLD.md#eng-8a00365f) · [NEM · Authored Collision Proxy Roundtrip und gemeinsamen Facility-Motor integrieren](PHY.md#nem-2383a676) · [STU · #128 Mesh-Box-Kollision am Kandidaten prüfen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/BASE.md#stu-a7d8fd76) · [HQ · #128-Kandidat gegen Game und Studio validieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/INTEGRATION.md#hq-d697e9b8)

**Direkte Folgeaufgaben**  [NEM · WLD-P04g · Frontier Yard als modularen Prefab-/Material-Consumer pilotieren](#nem-5d5a8248) · [NEM · STU-P02g · Game Playtest Admission mit Build-/World-/Manifest-Handshake absichern](STU.md#nem-9704e6a4)

**Bestand / Quellcode:** Consumer-Pin 4957f2d enthält v3 WorldDocument, aber bereits AuthoredCollision-Helper. Engine Main v4. Aktuelle AuthoredMeshes absichtlich dekorativ.

**Technische Umsetzung:**

- [ ] Game- und UI-Pin separat bestätigen; Kandidaten nicht still substituieren. <!-- 14307406-c294-5e27-9fd4-bacf6447c70a -->
- [ ] V3-Worlds unverändert laden; v4 als unterstützten Kandidaten erst nach Loader-/Editor-Parität aktivieren. <!-- 3070adab-9533-5bcc-a3ee-97baa062a4f7 -->
- [ ] Vorhandene PHY-10 Task für explizite Proxy-Instantiation nutzen und fehlende Metadata mit konkretem Fehler behandeln. <!-- c171b5c6-139e-55ab-80da-8031d0b2a4b9 -->
- [ ] Native und standalone Map-Adapter gegen dieselben Schema-/Collision-Fixtures prüfen; Engine/UI-Build-Version sichtbar machen. <!-- e008d52f-5dab-5dcc-8afc-ca28d8d7ff00 -->
- [ ] Ergebnisse am exakten SDK-/Consumer-Paar dokumentieren, Repin bleibt bestehendem HQ-Freigabegate vorbehalten. <!-- dd765353-3e82-5fd0-9c51-9fbce811b1fd -->

**Abnahme:** WLD-T01/T02/T10/T12/T34; aktuelle v3-Policy bleibt bis zur freigegebenen v4-Adoption erhalten.

**Abhängigkeiten:** ENG · P0 | WLD-01 · WLD-P02a · World-Schema- und Consumer-Capabilities explizit verhandeln; NEM · P0 | PHY-10 · Authored Collision Proxy Roundtrip und gemeinsamen Facility-Motor integrieren; STU · P0 | #128 Mesh-Box-Kollision am Kandidaten prüfen; HQ · P0 | #128-Kandidat gegen Game und Studio validieren

**Quellen (gepinnt):** [`game/src/world/AuthoredWorld.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/world/AuthoredWorld.cpp) · [`game/src/world/AuthoredMeshes.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/world/AuthoredMeshes.cpp) · [`engine/include/novacore/physics/AuthoredCollision.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/physics/AuthoredCollision.hpp) · [`cmake/novacore-revision.txt`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/cmake/novacore-revision.txt)

**Status:** geplant; keine Implementierung oder neue Abnahme. Audit 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game/UI-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Vor Umsetzung erneut abgleichen.

**STU-Integration · 07.12.2026:** Schema-4 Gate auch als geladene World/GameplayManifest Identity im tatsächlichen Playtest melden, kein stiller Pinwechsel.
Gemeinsame STU-Aufgabe: NEM · P0 · STU-11 · STU-P02g · Game Playtest Admission mit Build-/World-/Manifest-Handshake absichern (native ID `9704e6a4-8da4-5c0e-a812-d4869592fcb0`). Bestehender Fach-Scope und Status bleiben erhalten.

**Weitere Teilschritte**

- [ ] Schema-4 Gate auch als geladene World/GameplayManifest Identity im tatsächlichen Playtest melden, kein stiller Pinwechsel. <!-- ba9fc954-4d92-56d2-a0cb-835b96ac9e1c -->

`743e66c1-b011-59b3-be47-b3689c746c39` · `Nemisis` · `world-level` · `WLD-01` · `aaa-plan`
<!-- Nexus d590a041-5917-5218-b163-75a132211b95 | 2026-12-06T13:18:24.828Z | 2026-12-07T09:36:04.950Z -->

<a name="nem-5194d91a"></a>

## NEM · P0 | WLD-01 · WLD-P02d · Lokalen Playtest als abgestufte World-Validation organisieren

**Offen** · Priorität `high` · Stufe 11 · [01 · Nemisis · Development-Liste](../reference/Entwicklung.md)

**Voraussetzungen**  [ENG · WLD-P02b · Playable-, Collision-, Render- und Recovery-Bounds trennen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/WLD.md#eng-835a8343) · [NEM · WLD-P03a · Prototype- und Match-Textreader mit kumulierten Budgets härten](#nem-52a093a3) · [ENG · Gemeinsame Ray-/Shape-/Overlap-Query-API mit Filter und Fehlerstatus schneiden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-d7a18692)

**Direkte Folgeaufgaben**  [STU · WLD-P10a · Abgestufte World Validation und Preview Snapshot Playtest bereitstellen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/WLD.md#stu-1bc03887) · [NEM · STU-P02g · Game Playtest Admission mit Build-/World-/Manifest-Handshake absichern](STU.md#nem-9704e6a4)

**Bestand / Quellcode:** AuthoredWorld.cpp 4096 limit, ein spawn, einzelne tragende Box, conservative overlap, tatsächliche resolveCharacter; output candidate transactional.

**Technische Umsetzung:**

- [ ] Strukturell gültig, Assets resolved, locally playable und multiplayer valid als getrennte Resultate ausgeben. <!-- 3417ddb9-a19e-5655-a62a-14644968acbd -->
- [ ] Bestehende ein-Spawn-Policy als Legacy-Profile erhalten; neue Profile ausdrücklich validieren. <!-- e56a965d-8cfb-5c74-91e3-e0a465669866 -->
- [ ] Naht zweier Bodenplatten, genaue Capsule Clearance, unsupported shapes, floating spawn und Bounds gegen PHY-Query prüfen. <!-- 806c7522-12ae-5b29-878f-e23329c58580 -->
- [ ] Keine automatische Bewegung oder verborgene Collider bei fehlender Geometry erzeugen. <!-- 146d2115-ac0e-5c55-8af3-45c5f7085a42 -->
- [ ] Lokalen Adapter und Match Spawn Contract gegen dieselben Fixtures laufen lassen. <!-- d49fbbcf-4141-59c0-a441-dfbcc7b32207 -->

**Abnahme:** WLD-T03/T13/T14/T15/T32; alte Positiv-/Negativtests erhalten; Output bei Fehler unverändert.

**Abhängigkeiten:** ENG · P0 | WLD-01 · WLD-P02b · Playable-, Collision-, Render- und Recovery-Bounds trennen; NEM · P0 | WLD-01 · WLD-P03a · Prototype- und Match-Textreader mit kumulierten Budgets härten; ENG · P0 | PHY-03 · Gemeinsame Ray-/Shape-/Overlap-Query-API mit Filter und Fehlerstatus schneiden

**Quellen (gepinnt):** [`game/src/world/AuthoredWorld.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/world/AuthoredWorld.cpp) · [`tests/world/authored_world_tests.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/world/authored_world_tests.cpp) · [`game/src/net/MatchRules.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchRules.cpp)

**Status:** geplant; keine Implementierung oder neue Abnahme. Audit 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game/UI-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Vor Umsetzung erneut abgleichen.

**STU-Integration · 07.12.2026:** Abgestufte World Validation mit actual Game readiness/loaded revision verbinden; save/existence nicht allein playable.
Gemeinsame STU-Aufgabe: NEM · P0 · STU-11 · STU-P02g · Game Playtest Admission mit Build-/World-/Manifest-Handshake absichern (native ID `9704e6a4-8da4-5c0e-a812-d4869592fcb0`). Bestehender Fach-Scope und Status bleiben erhalten.

**Weitere Teilschritte**

- [ ] Abgestufte World Validation mit actual Game readiness/loaded revision verbinden; save/existence nicht allein playable. <!-- 5a77bb82-2ab4-597a-a470-c042532a0e34 -->

`5194d91a-0c70-5090-9268-2273efd6b24b` · `Nemisis` · `world-level` · `WLD-01` · `aaa-plan`
<!-- Nexus de8abef8-4195-5f4c-a426-45d60ec7f6bd | 2026-12-06T13:18:24.828Z | 2026-12-07T09:36:04.950Z -->

<a name="nem-d2ab168c"></a>

## NEM · P0 | WLD-02 · WLD-P03c · Persistente Nysa-Record-IDs und Promotion-Referenzen absichern

**Offen** · Priorität `high` · Stufe 10 · [01 · Nemisis · Development-Liste](../reference/Entwicklung.md)

**Voraussetzungen**  [NEM · WLD-P03b · Lore-Cooker von authored Working Copies und Publish-Pfaden entkoppeln](#nem-51d9a9a3) · [ENG · WLD-P02a · World-Schema- und Consumer-Capabilities explizit verhandeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/WLD.md#eng-8a00365f)

**Direkte Folgeaufgaben**  [NEM · WLD-P06f · Nysa als komplexen World-Cell-/Terrain-/Render-Pilot migrieren](#nem-10b73d3e) · [STU · WLD-P03d · Byte-bounded Editor History, sichere Source Revision und Recovery ergänzen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/WLD.md#stu-1b36d65b) · [STU · STU-P10c · Statisch registrierte Editor Extensions für Projekt- und Fachadapter entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/STU.md#stu-38610f2a)

**Bestand / Quellcode:** NysaEditorMap.cpp vergibt nysa.model.N/light.N/prop.N nach Reihenfolge, Promotion studio.<id>; fixed references aus .match und baked layers.

**Technische Umsetzung:**

- [ ] Einmaligen Legacy-Import mit stabiler Record Identity und nachvollziehbarem Mapping planen. <!-- 16143675-8733-5bce-aef7-84f512770192 -->
- [ ] Delete/Reorder/Promotion darf IDs anderer Records nicht verändern; alte IDs mit kontrollierter Migration auflösen. <!-- 8ece165f-ad33-52af-9154-83260c8c56bb -->
- [ ] Original-Bytes für No-op und unveränderte Lines erhalten; native unsupported edits nicht verlieren. <!-- 1e0a516a-7d32-5568-9c71-69f2ac46d1f1 -->
- [ ] Geschützte Referenzen und Promoted Geometry samt zugehöriger Proxy-IDs explizit erhalten oder Migration ablehnen. <!-- aff63c33-ef09-578e-8992-ea4abf0b6643 -->
- [ ] Doppelte IDs, wiederholte Promotion, Save/Reopen und Verweise auf gelöschte Records testen. <!-- a1729d86-3dcc-515e-a2e1-ca989b93c81c -->

**Abnahme:** WLD-T05/T16/T17; bestehender 414-Objekte-Fixture und No-op-Roundtrip erhalten.

**Abhängigkeiten:** NEM · P0 | WLD-01 · WLD-P03b · Lore-Cooker von authored Working Copies und Publish-Pfaden entkoppeln; ENG · P0 | WLD-01 · WLD-P02a · World-Schema- und Consumer-Capabilities explizit verhandeln

**Quellen (gepinnt):** [`game/src/world/NysaEditorMap.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/world/NysaEditorMap.cpp) · [`tests/nysa_editor_map_tests.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/nysa_editor_map_tests.cpp)

**Status:** geplant; keine Implementierung oder neue Abnahme. Audit 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game/UI-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Vor Umsetzung erneut abgleichen.

**STU-Integration · 07.12.2026:** Nysa Record identity und byte-preserving no-edit roundtrip beim statischen ProjectMapFormat-Adapter erhalten.
Gemeinsame STU-Aufgabe: STU · P1 · STU-11 · STU-P10c · Statisch registrierte Editor Extensions für Projekt- und Fachadapter entwickeln (native ID `38610f2a-b092-541b-b07b-d1f0d12c505c`). Bestehender Fach-Scope und Status bleiben erhalten.

**Weitere Teilschritte**

- [ ] Nysa Record identity und byte-preserving no-edit roundtrip beim statischen ProjectMapFormat-Adapter erhalten. <!-- 3075ee26-bfdf-5935-88a9-2c30b3b54863 -->

`d2ab168c-5d3b-5782-b53c-78d825993802` · `Nemisis` · `world-level` · `WLD-02` · `aaa-plan`
<!-- Nexus 5aaf9fc8-5dfd-5ff1-a519-0558f12dbb83 | 2026-12-06T13:18:24.828Z | 2026-12-07T09:36:04.950Z -->

<a name="nem-b645f5f8"></a>

## NEM · P0 | WLD-09 · WLD-P09d · Nemisis World-Package-Adapter und Gameplay-Fingerprint-Parität integrieren

**Offen** · Priorität `high` · Stufe 34 · [01 · Nemisis · Development-Liste](../reference/Entwicklung.md)

**Voraussetzungen**  [ENG · WLD-P09a · Gameplay-/Visual-World-Package und getrennte Revisionsverträge spezifizieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/WLD.md#eng-776a2f5e) · [ENG · WLD-P09c · Authored Spawn-/Traversal-Profile und Clearance-Reports bereitstellen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/WLD.md#eng-a094bcf2) · [NEM · Match Compatibility Manifest und Ready-/Lifecycle-Integration](NET.md#nem-5f802b07) · [NEM · SRV-P05c · Expliziten Server Package Root und Gameplay-Manifest-Consumer anbinden](SRV.md#nem-1efc27fe) · [NEM · Authored Collision Proxy Roundtrip und gemeinsamen Facility-Motor integrieren](PHY.md#nem-2383a676)

**Direkte Folgeaufgaben**  [NEM · WLD-P09e · Authored Gameplay Entities im Training und Match tatsächlich konsumieren](#nem-0304167f) · [NEM · WLD-P06f · Nysa als komplexen World-Cell-/Terrain-/Render-Pilot migrieren](#nem-10b73d3e) · [NEM · WLD-P09f · Helion als zweiten World-Package- und Multiplayer-Consumer prüfen](#nem-d1565fe4)

**Bestand / Quellcode:** MatchMap enum derzeit OuterFacility/DevRange/Helion/Nysa; fingerprint schreibt ordered blocking boxes/spawns; legacy paths getrennt.

**Technische Umsetzung:**

- [ ] Prototype/.match/WorldJSON Import in shared candidate WorldSource überführen; Legacy Loader als Oracle. <!-- 3b094692-670f-5521-a3b9-8f63452ec013 -->
- [ ] Canonical geometry/Surface/Spawn/Marker data in AST/WLD gameplay closure ausgeben. <!-- 0f313a51-6c41-54ae-94af-8700a1817e37 -->
- [ ] SRV Package Root/Map Cache und NET Compatibility Manifest Consumer verwenden; pre-match complete collision preload. <!-- 80228872-7f99-56f4-be7c-d7f55bf30b09 -->
- [ ] FNV layout compatibility, gameplay revision, visual revision und source revision getrennt vergleichen. <!-- 6c12cdd4-faa2-5ae6-8234-6114b41f5691 -->
- [ ] Legacy/Helion/Nysa, visual-only change, geometry/spawn change und mismatched package tests. <!-- e7e73f3f-18cc-5156-bc88-5c9860cb349c -->

**Abnahme:** WLD-T24/T32/T33; client/server identische gameplay-relevante Inputs, ohne Render-Pflicht.

**Abhängigkeiten:** ENG · P1 | WLD-04 · WLD-P09a · Gameplay-/Visual-World-Package und getrennte Revisionsverträge spezifizieren; ENG · P1 | WLD-09 · WLD-P09c · Authored Spawn-/Traversal-Profile und Clearance-Reports bereitstellen; NEM · P0 | NET-03 · Match Compatibility Manifest und Ready-/Lifecycle-Integration; NEM · P0 | SRV-06 · SRV-P05c · Expliziten Server Package Root und Gameplay-Manifest-Consumer anbinden; NEM · P0 | PHY-10 · Authored Collision Proxy Roundtrip und gemeinsamen Facility-Motor integrieren

**Quellen (gepinnt):** [`game/src/net/MatchRules.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchRules.cpp) · [`game/src/net/LoreMatchLayout.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/LoreMatchLayout.cpp) · [`game/src/world/AuthoredWorld.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/world/AuthoredWorld.cpp)

**Status:** geplant; keine Implementierung oder neue Abnahme. Audit 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game/UI-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Vor Umsetzung erneut abgleichen.

`b645f5f8-5196-539e-a9ff-1d46ea8e3555` · `Nemisis` · `world-level` · `WLD-09` · `aaa-plan`
<!-- Nexus 0943f6ec-72c5-541d-b4db-94e71b23e07a | 2026-12-06T13:18:24.828Z | 2026-12-06T13:18:24.828Z -->

<a name="nem-158107bc"></a>

## NEM · P1 | WLD-07 · WLD-P07e · Nemisis World-Presentation auf gemeinsame Instance-/Material-/LOD-Verträge migrieren

**Offen** · Priorität `mid` · Stufe 36 · [01 · Nemisis · Development-Liste](../reference/Entwicklung.md)

**Voraussetzungen**  [ENG · WLD-P07c · World Geometry Variant Profile und LOD-/HLOD-Übergangsverträge liefern](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/WLD.md#eng-65f06e3e) · [ENG · WLD-P07b · World Instance Batch Compatibility und RND-Consumer-Gates definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/WLD.md#eng-99116f30) · [ENG · AST-P03 · Shared Geometry ohne Material-/Tiling-Kopien](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AST.md#eng-aff4cbc1) · [NEM · Nemisis-Render-Consumer schrittweise auf Engine-Verträge umstellen](RND.md#nem-c7c82d17)

**Direkte Folgeaufgaben**  [NEM · WLD-P08e · Nysa-Biome und Lore Environment Profiles datengetrieben migrieren](#nem-bb258076) · [NEM · WLD-P04g · Frontier Yard als modularen Prefab-/Material-Consumer pilotieren](#nem-5d5a8248)

**Bestand / Quellcode:** DevRangeRenderScene.cpp map-specific core/detail, props 16 m/model22 m, authored worldMeshDraw; AST variants share issue.

**Technische Umsetzung:**

- [ ] Bestehende WorldMeshDraw/TRS und visual flags erhalten; schrittweise auf persistent scene extraction portieren. <!-- 0fc4fee7-52fd-59bd-90a7-7b188e36d4c9 -->
- [ ] Material/Tiling-Varianten als AST/RND bindings statt erneuter CPU geometry import konsumieren. <!-- 221b1a2b-bc6e-56c9-be67-99d85bc773bd -->
- [ ] LOD Profile für Nysa Modelle und Near/Far props nutzen; Shadow- und visual fallback prüfen. <!-- 324a49b4-41f8-5ede-8974-5e1d6bc6b5b7 -->
- [ ] Gleiche Kamera/FOV/Resolution für tag/night, old/new rendering capture und draw/byte counts. <!-- 4124f531-1df5-5282-8b4e-d49430b2ad23 -->
- [ ] Kein implizites collision update durch LOD/culling/visual quality. <!-- 8d0f14ba-0360-505c-ace2-de41dc386a37 -->

**Abnahme:** WLD-T25–28/T35; historische visuelle Identität erhalten; Owner review offen.

**Abhängigkeiten:** ENG · P1 | WLD-07 · WLD-P07c · World Geometry Variant Profile und LOD-/HLOD-Übergangsverträge liefern; ENG · P1 | WLD-07 · WLD-P07b · World Instance Batch Compatibility und RND-Consumer-Gates definieren; ENG · P0 | AST-02 · AST-P03 · Shared Geometry ohne Material-/Tiling-Kopien; NEM · P1 | RND-08 · Nemisis-Render-Consumer schrittweise auf Engine-Verträge umstellen

**Quellen (gepinnt):** [`game/src/dev/DevRangeRenderScene.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/dev/DevRangeRenderScene.cpp) · [`game/src/world/AuthoredMeshes.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/world/AuthoredMeshes.cpp) · [`engine/include/novacore/render/WorldMeshDraw.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/render/WorldMeshDraw.hpp)

**Status:** geplant; keine Implementierung oder neue Abnahme. Audit 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game/UI-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Vor Umsetzung erneut abgleichen.

`158107bc-b0ab-59c5-b6f1-08be7b1f0b48` · `Nemisis` · `world-level` · `WLD-07` · `aaa-plan`
<!-- Nexus 4ad200bb-0399-5938-a930-2f76a9e39485 | 2026-12-06T13:18:24.828Z | 2026-12-06T13:18:24.828Z -->

<a name="nem-6391addc"></a>

## NEM · P1 | WLD-06 · WLD-P06e · Map Loading und Visual Cell Streaming in Nemisis pilotieren

**Offen** · Priorität `mid` · Stufe 36 · [01 · Nemisis · Development-Liste](../reference/Entwicklung.md)

**Voraussetzungen**  [ENG · WLD-P06d · Cell Residency und gemeinsame Asset-Leases über World-Lifecycle organisieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/WLD.md#eng-05094b47) · [NEM · AST-P06 · Game-Asset-Loading an gemeinsame Engine-Verträge migrieren](AST.md#nem-04d2ce63) · [NEM · CORE-P08d · Bestehenden Asset-jthread als gemeinsamen Job-/IO-Consumer pilotieren](CORE.md#nem-494bd76f)

**Direkte Folgeaufgaben**  [NEM · WLD-P06f · Nysa als komplexen World-Cell-/Terrain-/Render-Pilot migrieren](#nem-10b73d3e)

**Bestand / Quellcode:** GameApp updatePlayableResourceLoading jthread, cached abandoned imports, incremental main-thread GPU register; loadStudioMeshInstances synchronous.

**Technische Umsetzung:**

- [ ] Bestehenden asynchronen Import als CORE/AST Consumer behalten; Cell demand und scope in GameApp anbinden. <!-- 0f14a095-cc73-5184-8a3d-f6176a485dbe -->
- [ ] Nysa Preview und Match Load gleichen World manifest prüfen; assets ready/optional fallback explizit. <!-- fbbe7246-be8b-55da-9647-0f1fba79b852 -->
- [ ] Map switch/reload, stale completion und GPU registration pressure mit world revision testen. <!-- 97b27c23-4fa3-57cb-b72d-cd111d9a9b9b -->
- [ ] Vollständige gameplay closure vor Playing pinnen; Runtime visuals nicht als collision owner. <!-- 710a9ba5-556d-5e70-8abe-108fffc44203 -->
- [ ] Cold/warm load, first playable, frame stalls, bytes/residency und Cancel-Latency messen. <!-- 984649d9-3771-52f5-9e3d-c10761edcfae -->

**Abnahme:** WLD-T23/T24/T36; kein falscher World Publish oder ungeplanter sync IO während Playing.

**Abhängigkeiten:** ENG · P1 | WLD-06 · WLD-P06d · Cell Residency und gemeinsame Asset-Leases über World-Lifecycle organisieren; NEM · P0 | AST-09 · AST-P06 · Game-Asset-Loading an gemeinsame Engine-Verträge migrieren; NEM · P1 | CORE-05 · CORE-P08d · Bestehenden Asset-jthread als gemeinsamen Job-/IO-Consumer pilotieren

**Quellen (gepinnt):** [`game/src/GameApp.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp) · [`game/src/world/AuthoredMeshes.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/world/AuthoredMeshes.cpp) · [`engine/src/assets/AssetStreamer.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/assets/AssetStreamer.cpp)

**Status:** geplant; keine Implementierung oder neue Abnahme. Audit 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game/UI-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Vor Umsetzung erneut abgleichen.

`6391addc-f5ae-5d98-b4ab-9a0c7ea87f72` · `Nemisis` · `world-level` · `WLD-06` · `aaa-plan`
<!-- Nexus 08e126ce-c679-5ff4-a0d5-cf8fba8f1946 | 2026-12-06T13:18:24.828Z | 2026-12-06T13:18:24.828Z -->

<a name="nem-c69ebf52"></a>

## NEM · P1 | WLD-08 · WLD-P08d · Nysa-Terrain-Shelf gegen gemeinsamen Terrain-/Collision-Vertrag evaluieren

**Offen** · Priorität `mid` · Stufe 35 · [01 · Nemisis · Development-Liste](../reference/Entwicklung.md)

**Voraussetzungen**  [ENG · WLD-P08a · Terrain Tile Source, Material Layers und Seam-Verträge definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/WLD.md#eng-0794215b) · [ENG · Convex-, Compound-, Static-Mesh- und Heightfield-Shapes über Jolt anbinden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-a57e9fcc) · [ENG · Ground State, Slope-Transitions und Shape-Cast Ground Snap vereinheitlichen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-ec1ebfae) · [ENG · Up/Forward/Down-Step-Solver und Mesh-Internal-Edges prüfen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-f096be1b)

**Direkte Folgeaufgaben**  [NEM · WLD-P06f · Nysa als komplexen World-Cell-/Terrain-/Render-Pilot migrieren](#nem-10b73d3e)

**Bestand / Quellcode:** nysa_terrain.py dokumentiert 12,5 cm halbe tread rise; sichtbare crest zusätzliche Offsets, keine Runtime heightfield. Keine Reproduktion eines Fehlers.

**Technische Umsetzung:**

- [ ] Bestehende Treads und visible crest mit source IDs, sampled height discrepancy und aktuellem movement trace erfassen. <!-- 9d66a7d2-3bb8-5262-aa5f-292d9c4ca2fd -->
- [ ] Kleinen repräsentativen Shelf als heightfield/static-mesh Kandidat cooken, nicht sofort ganze Map ersetzen. <!-- 7f128b4b-bf51-5d13-ac0e-8fd4d0c7cb3e -->
- [ ] PHY Query/KCC Grounding, Step, Slope, seam und ANM foot contact prüfen; bekannte Legacy-Verträge erhalten. <!-- bef71e87-763d-512f-b0b9-7ca2c4b2dad0 -->
- [ ] Visual continuity, material layers und collision query parity im Stand/Movement messen. <!-- e7ab4e58-53c3-56a9-b285-7c58face988f -->
- [ ] Migration nur bei nachgewiesener Feel-/Gameplay-/Performance-Parität; Legacy fallback behalten. <!-- a12b3c71-9b97-5c53-935c-0e919ce47cd3 -->

**Abnahme:** WLD-T29/T35; dokumentierter Vergleich, keine ungeprüfte Collision-Änderung.

**Abhängigkeiten:** ENG · P1 | WLD-08 · WLD-P08a · Terrain Tile Source, Material Layers und Seam-Verträge definieren; ENG · P1 | PHY-06 · Convex-, Compound-, Static-Mesh- und Heightfield-Shapes über Jolt anbinden; ENG · P0 | PHY-05 · Ground State, Slope-Transitions und Shape-Cast Ground Snap vereinheitlichen; ENG · P0 | PHY-05 · Up/Forward/Down-Step-Solver und Mesh-Internal-Edges prüfen

**Quellen (gepinnt):** [`tools/assets/lore_maps/nysa_terrain.py`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/assets/lore_maps/nysa_terrain.py) · [`tests/greybox_collision_tests.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/greybox_collision_tests.cpp)

**Status:** geplant; keine Implementierung oder neue Abnahme. Audit 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game/UI-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Vor Umsetzung erneut abgleichen.

`c69ebf52-2455-57f6-9796-113b23ca13ff` · `Nemisis` · `world-level` · `WLD-08` · `aaa-plan`
<!-- Nexus 13d9a22d-67df-53c7-b102-4fd8615a13d3 | 2026-12-06T13:18:24.828Z | 2026-12-06T13:18:24.828Z -->

<a name="nem-bb258076"></a>

## NEM · P1 | WLD-08 · WLD-P08e · Nysa-Biome und Lore Environment Profiles datengetrieben migrieren

**Offen** · Priorität `mid` · Stufe 37 · [01 · Nemisis · Development-Liste](../reference/Entwicklung.md)

**Voraussetzungen**  [ENG · WLD-P08b · Deterministische Foliage Species, Placement Masks und Cell Records definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/WLD.md#eng-aa55528e) · [ENG · WLD-P08c · Typed Environment-, Light- und Surface-Regionen als World-Verträge entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/WLD.md#eng-f81f8311) · [NEM · WLD-P07e · Nemisis World-Presentation auf gemeinsame Instance-/Material-/LOD-Verträge migrieren](#nem-158107bc)

**Direkte Folgeaufgaben**  [NEM · WLD-P06f · Nysa als komplexen World-Cell-/Terrain-/Render-Pilot migrieren](#nem-10b73d3e) · [NEM · AUD-P09c · Datengetriebene Nemisis Map-Ambience-Profile pilotieren](AUD.md#nem-c7563f02)

**Bestand / Quellcode:** nysa_biome.py fixed seed vegetation, rubble, planar pools; prototype per-map environment constants und custom atmosphere paths.

**Technische Umsetzung:**

- [ ] Vorhandene sieben Map-Profile und Nysa seeds/placement/collider ids als Baseline erhalten. <!-- 924f81c7-0fc9-5aac-a15f-6604e07b8245 -->
- [ ] Repräsentative Vegetationsband-/Props-Region zu Species+Cell records überführen. <!-- ffb821d0-1463-5210-be01-8cab0584b21a -->
- [ ] Day/night sky/lighting/fog and local effect profiles aus hardcoded branches extrahieren ohne neue Gameplay-Features. <!-- 32582f04-ec1d-50ac-8141-8a6081cc01ad -->
- [ ] Visual-only pools/weather und echte surface response explizit unterscheiden. <!-- f5d61f1f-f856-5fb3-acc2-c855db46b440 -->
- [ ] Gleiche Kamera, seed, material/lighting/visibility comparison; blocking trunks und RND fair quality gates prüfen. <!-- 12edeb21-e417-5599-a957-434a23178917 -->

**Abnahme:** WLD-T30/T33/T35; reproduzierbare Profile, keine ungewollte Map-Identitätsänderung.

**Abhängigkeiten:** ENG · P1 | WLD-08 · WLD-P08b · Deterministische Foliage Species, Placement Masks und Cell Records definieren; ENG · P1 | WLD-08 · WLD-P08c · Typed Environment-, Light- und Surface-Regionen als World-Verträge entwickeln; NEM · P1 | WLD-07 · WLD-P07e · Nemisis World-Presentation auf gemeinsame Instance-/Material-/LOD-Verträge migrieren

**Quellen (gepinnt):** [`tools/assets/lore_maps/nysa_biome.py`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/assets/lore_maps/nysa_biome.py) · [`game/src/dev/DevRangeRenderScene.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/dev/DevRangeRenderScene.cpp) · [`game/include/nemisis/dev/GreyboxWorld.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/dev/GreyboxWorld.hpp)

**Status:** geplant; keine Implementierung oder neue Abnahme. Audit 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game/UI-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Vor Umsetzung erneut abgleichen.

**AUD-Integration (06.12.2026; offen):** Nysa-Environment als datengesteuerten Audio-Ambience-Consumer vorbereiten.
Kanonische Audio-Consumer: NEM · P1 | AUD-09 · AUD-P09c · Datengetriebene Nemisis Map-Ambience-Profile pilotieren (Task c7563f02-a932-5ec1-854d-934a03d0c546). Bestehende fachliche Ownership und Status unverändert; dies ist keine zusätzliche harte Voraussetzung für frühere Teilabnahmen.

**Weitere Teilschritte**

- [ ] AUD-Integration: Nysa-Environment als datengesteuerten Audio-Ambience-Consumer vorbereiten. <!-- d4e00abb-8e7f-556f-ac01-aa0a81f18b26 -->

`bb258076-aef1-5450-a4a3-7974cc1a97c4` · `Nemisis` · `world-level` · `WLD-08` · `aaa-plan`
<!-- Nexus 51b826ae-ff63-5757-9fd9-e1757056857c | 2026-12-06T13:18:24.828Z | 2026-12-06T16:09:41.713Z -->

<a name="nem-0304167f"></a>

## NEM · P1 | WLD-09 · WLD-P09e · Authored Gameplay Entities im Training und Match tatsächlich konsumieren

**Offen** · Priorität `mid` · Stufe 35 · [01 · Nemisis · Development-Liste](../reference/Entwicklung.md)

**Voraussetzungen**  [NEM · WLD-P09d · Nemisis World-Package-Adapter und Gameplay-Fingerprint-Parität integrieren](#nem-b645f5f8) · [ENG · WLD-P09b · Typed World Gameplay Markers und Archetype Mapping an GPL anbinden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/WLD.md#eng-f5a8d968) · [NEM · GPL-P07f · Training Station und konsumierbare Item-Pickup als gemeinsame Consumer pilotieren](GPL.md#nem-67068320) · [STU · MOV-P10b · Movement Laboratory, Replay Timeline und Profile A/B in Diagnostics](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/MOV.md#stu-cbbad4f3)

**Direkte Folgeaufgaben**  [NEM · WLD-P10b · Nemisis World- und 6v6-Consumer-Acceptance abnehmen](#nem-8903ddff)

**Bestand / Quellcode:** Standalone reader unterstützt nur spawn; GPL-07 Factory/Interaction und MOV-Lab geplant.

**Technische Umsetzung:**

- [ ] Kleine typed Spawn/Interaction/Trigger/Traversal-Archetypes aus gemeinsamer Registry laden. <!-- 90c5b174-b6d7-5b08-85a8-f5109fb1eaec -->
- [ ] Vorhandene Training Station und Movement Lab als Pilot verwenden, keine neue Gameplay policy in World. <!-- f0cbf7ae-1f32-52de-a6dd-6f9f11b4aef3 -->
- [ ] Runtime entity/shape mapping und life/authority/NET event semantics über GPL/CORE/PHY abgleichen. <!-- 0cbf61b6-99db-5601-bd9a-7b7255de6b56 -->
- [ ] Mode-incompatible marker mit konkretem Validation Result ablehnen. <!-- bc73b80d-9be3-584d-adf6-92e62705370d -->
- [ ] Studio authored object bis Game/Headless und Replay mit identischen Definitionen nachweisen. <!-- 9d82e107-2930-59e5-91f0-c27d31c843c6 -->

**Abnahme:** WLD-T32/T33/T34; keine unimplementierten Objective-Modi implizit aktivieren.

**Abhängigkeiten:** NEM · P0 | WLD-09 · WLD-P09d · Nemisis World-Package-Adapter und Gameplay-Fingerprint-Parität integrieren; ENG · P1 | WLD-09 · WLD-P09b · Typed World Gameplay Markers und Archetype Mapping an GPL anbinden; NEM · P1 | GPL-07 · GPL-P07f · Training Station und konsumierbare Item-Pickup als gemeinsame Consumer pilotieren; STU · P1 | MOV-10 · MOV-P10b · Movement Laboratory, Replay Timeline und Profile A/B in Diagnostics

**Quellen (gepinnt):** [`game/src/world/AuthoredWorld.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/world/AuthoredWorld.cpp) · [`game/src/GameApp.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp) · [`engine/include/novacore/world/WorldDocument.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/world/WorldDocument.hpp)

**Status:** geplant; keine Implementierung oder neue Abnahme. Audit 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game/UI-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Vor Umsetzung erneut abgleichen.

`0304167f-9b0e-5c61-80c8-0cb5b94dedf2` · `Nemisis` · `world-level` · `WLD-09` · `aaa-plan`
<!-- Nexus 30efb4ac-16a7-54fa-8147-efbe323004f9 | 2026-12-06T13:18:24.828Z | 2026-12-06T13:18:24.828Z -->

<a name="nem-5d5a8248"></a>

## NEM · P1 | WLD-11 · WLD-P04g · Frontier Yard als modularen Prefab-/Material-Consumer pilotieren

**Offen** · Priorität `mid` · Stufe 37 · [01 · Nemisis · Development-Liste](../reference/Entwicklung.md)

**Voraussetzungen**  [ENG · WLD-P04d · Persistente Prefab-Definitionen, lokale IDs und zulässige Overrides entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/WLD.md#eng-447f04cf) · [ENG · WLD-P04e · Parametrische Construction Definitions aus Room-/Wall-Tools ableiten](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/WLD.md#eng-0442e934) · [NEM · WLD-P07e · Nemisis World-Presentation auf gemeinsame Instance-/Material-/LOD-Verträge migrieren](#nem-158107bc) · [NEM · WLD-P02c · World-Schema-4-Consumer-Gate am tatsächlichen Game-/Studio-Pin durchführen](#nem-743e66c1) · [NEM · Nysa-3 Authoring-Roundtrip am Consumer prüfen](BASE.md#nem-49af50ae)

**Direkte Folgeaufgaben**  [NEM · WLD-P10b · Nemisis World- und 6v6-Consumer-Acceptance abnehmen](#nem-8903ddff) · [STU · STU-P05a · Gemeinsamen World-/Content-Authoring-Workflow als integrierten Slice abnehmen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/STU.md#stu-927c54c5)

**Bestand / Quellcode:** configs/maps/frontier-yard.world.json schema2: 68 meshes, 24 asset IDs, 12 blockers, 1 spawn; kleiner authored fixture.

**Technische Umsetzung:**

- [ ] Original JSON und asset closure unverändert archivieren; stable ID mapping und counts erfassen. <!-- d83fba52-2563-5f46-b9be-1fa9fd9b27da -->
- [ ] Einen Raum/Portal/Deck-Modul als Prefab mit expliziter collision und material override migrieren. <!-- 8a7aa957-2f8b-52d2-8d6f-4657e27d2472 -->
- [ ] Vorher/nachher World bounds, shared geometry, KCC door/clearance und rendering vergleichen. <!-- fb5d5220-c377-5cc2-9fe4-1cbd9cfdfc28 -->
- [ ] Studio authoring, Save/Reopen, cook und local playtest mit exaktem Candidate Pin ausführen. <!-- 371e0f7d-18e2-55ac-91bd-f1b4436f68a3 -->
- [ ] Nur geprüfte neue working copy veröffentlichen, Fehler/Owner-Abnahme dokumentieren. <!-- 091e0ba9-e83a-5fe3-b8d2-f32085780037 -->

**Abnahme:** WLD-T08/T10/T11/T25/T26/T34; bestehende 81 Objekt-Records als Referenz, kein Verlust.

**Abhängigkeiten:** ENG · P1 | WLD-03 · WLD-P04d · Persistente Prefab-Definitionen, lokale IDs und zulässige Overrides entwickeln; ENG · P1 | WLD-03 · WLD-P04e · Parametrische Construction Definitions aus Room-/Wall-Tools ableiten; NEM · P1 | WLD-07 · WLD-P07e · Nemisis World-Presentation auf gemeinsame Instance-/Material-/LOD-Verträge migrieren; NEM · P0 | WLD-01 · WLD-P02c · World-Schema-4-Consumer-Gate am tatsächlichen Game-/Studio-Pin durchführen; NEM · P1 | Nysa-3 Authoring-Roundtrip am Consumer prüfen

**Quellen (gepinnt):** [`configs/maps/frontier-yard.world.json`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/configs/maps/frontier-yard.world.json) · [`tools/assets/cook_frontier_kit.py`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/assets/cook_frontier_kit.py) · [`tests/world/authored_world_tests.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/world/authored_world_tests.cpp)

**Status:** geplant; keine Implementierung oder neue Abnahme. Audit 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game/UI-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Vor Umsetzung erneut abgleichen.

**STU-Integration · 07.12.2026:** Frontier Yard als echter Studio World/Content/Prefab/Material Vertical Slice mit gemeinsamen Documents und playtest identity.
Gemeinsame STU-Aufgabe: STU · P1 · STU-06 · STU-P05a · Gemeinsamen World-/Content-Authoring-Workflow als integrierten Slice abnehmen (native ID `927c54c5-1aa8-52dc-a8d8-b4da116d419f`). Bestehender Fach-Scope und Status bleiben erhalten.

**Weitere Teilschritte**

- [ ] Frontier Yard als echter Studio World/Content/Prefab/Material Vertical Slice mit gemeinsamen Documents und playtest identity. <!-- c37cb6ee-b6f5-5f30-8808-1bdc49c167f4 -->

`5d5a8248-3223-5e19-9b05-fc3c97ed52ed` · `Nemisis` · `world-level` · `WLD-11` · `aaa-plan`
<!-- Nexus 4ef35827-d29f-5b40-b554-44f126ce31b5 | 2026-12-06T13:18:24.828Z | 2026-12-07T09:36:04.950Z -->

<a name="nem-10b73d3e"></a>

## NEM · P1 | WLD-11 · WLD-P06f · Nysa als komplexen World-Cell-/Terrain-/Render-Pilot migrieren

**Offen** · Priorität `mid` · Stufe 38 · [01 · Nemisis · Development-Liste](../reference/Entwicklung.md)

**Voraussetzungen**  [NEM · WLD-P03c · Persistente Nysa-Record-IDs und Promotion-Referenzen absichern](#nem-d2ab168c) · [NEM · WLD-P06e · Map Loading und Visual Cell Streaming in Nemisis pilotieren](#nem-6391addc) · [NEM · WLD-P08d · Nysa-Terrain-Shelf gegen gemeinsamen Terrain-/Collision-Vertrag evaluieren](#nem-c69ebf52) · [NEM · WLD-P08e · Nysa-Biome und Lore Environment Profiles datengetrieben migrieren](#nem-bb258076) · [NEM · WLD-P09d · Nemisis World-Package-Adapter und Gameplay-Fingerprint-Parität integrieren](#nem-b645f5f8) · [NEM · Nysa-3 Authoring-Roundtrip am Consumer prüfen](BASE.md#nem-49af50ae) · [ENG · Nysa Benchmark-Baseline erfassen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/BASE.md#eng-e0ef80a2)

**Direkte Folgeaufgaben**  [NEM · WLD-P09f · Helion als zweiten World-Package- und Multiplayer-Consumer prüfen](#nem-d1565fe4) · [NEM · AUD-P08e · Nysa-/Helion-Raumabschnitt als Acoustic Consumer pilotieren](AUD.md#nem-8bade2f5) · [STU · STU-P05a · Gemeinsamen World-/Content-Authoring-Workflow als integrierten Slice abnehmen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/STU.md#stu-927c54c5)

**Bestand / Quellcode:** Nysa 363 boxes,17 models/props,24 lights; 414 projected objects including 4 match slots; core/detail metadata ~323886 estimated triangles.

**Technische Umsetzung:**

- [ ] Legacy .map/.match, source bytes, cooked metadata und exact gameplay fingerprint erfassen. <!-- 8d970ee8-f978-5144-8d94-1908cf8812ab -->
- [ ] Kontrollierte source migration mit stable IDs und getrennten authored overrides; existing roundtrip task verwenden. <!-- f9c21496-2d37-5819-b52c-e4ea170e203e -->
- [ ] 16/32/64 m Cell cook für repräsentativen Teilbereich; terrain/foliage/LOD contracts anbinden. <!-- 50d943cf-5a90-559d-bdb3-985c87fb7a74 -->
- [ ] Compare collision/spawns/visual day/night, loading traces und no unexpected sync IO; 2-player gate vor 6v6. <!-- 8dd45b9b-db5c-59ef-bed9-ab8100459ff1 -->
- [ ] Erst nach evidence weitere Nysa-Bereiche migrieren; Legacy Map weiterhin ladbar halten. <!-- 4d92b43d-1609-5982-b353-16c450b7b0bb -->

**Abnahme:** WLD-T16–19/T22–24/T29/T30/T35; kein gemessener FPS-Gewinn vor Abnahme.

**Abhängigkeiten:** NEM · P0 | WLD-02 · WLD-P03c · Persistente Nysa-Record-IDs und Promotion-Referenzen absichern; NEM · P1 | WLD-06 · WLD-P06e · Map Loading und Visual Cell Streaming in Nemisis pilotieren; NEM · P1 | WLD-08 · WLD-P08d · Nysa-Terrain-Shelf gegen gemeinsamen Terrain-/Collision-Vertrag evaluieren; NEM · P1 | WLD-08 · WLD-P08e · Nysa-Biome und Lore Environment Profiles datengetrieben migrieren; NEM · P0 | WLD-09 · WLD-P09d · Nemisis World-Package-Adapter und Gameplay-Fingerprint-Parität integrieren; NEM · P1 | Nysa-3 Authoring-Roundtrip am Consumer prüfen; ENG · P0 | Nysa Benchmark-Baseline erfassen

**Quellen (gepinnt):** [`assets/maps/prototypes/nysa.map`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/assets/maps/prototypes/nysa.map) · [`game/src/world/NysaEditorMap.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/world/NysaEditorMap.cpp) · [`assets/generated/lore_maps/map_nysa_core.metadata.json`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/assets/generated/lore_maps/map_nysa_core.metadata.json) · [`assets/generated/lore_maps/map_nysa_detail.metadata.json`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/assets/generated/lore_maps/map_nysa_detail.metadata.json)

**Status:** geplant; keine Implementierung oder neue Abnahme. Audit 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game/UI-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Vor Umsetzung erneut abgleichen.

**AUD-Integration (06.12.2026; offen):** Nysa-Pilot um Audio Emitter, akustischen Raum und relevante Cell Residency ergänzen.
Kanonische Audio-Consumer: NEM · P1 | AUD-08 · AUD-P08e · Nysa-/Helion-Raumabschnitt als Acoustic Consumer pilotieren (Task 8bade2f5-affc-5ef5-a933-c678138171ed). Bestehende fachliche Ownership und Status unverändert; dies ist keine zusätzliche harte Voraussetzung für frühere Teilabnahmen.

**STU-Integration · 07.12.2026:** Nysa als komplexer Working-Copy-Pilot, source protection, actual collision/terrain/cells; tatsächlicher Game-Consumer statt nur UI.
Gemeinsame STU-Aufgabe: STU · P1 · STU-06 · STU-P05a · Gemeinsamen World-/Content-Authoring-Workflow als integrierten Slice abnehmen (native ID `927c54c5-1aa8-52dc-a8d8-b4da116d419f`). Bestehender Fach-Scope und Status bleiben erhalten.

**Weitere Teilschritte**

- [ ] AUD-Integration: Nysa-Pilot um Audio Emitter, akustischen Raum und relevante Cell Residency ergänzen. <!-- 16e04673-a7da-5e1b-826c-d2a2dd33ce31 -->
- [ ] Nysa als komplexer Working-Copy-Pilot, source protection, actual collision/terrain/cells; tatsächlicher Game-Consumer statt nur UI. <!-- e1cf18a4-1146-5756-a886-6387290e137f -->

`10b73d3e-73c0-51c2-beba-bd8d11380763` · `Nemisis` · `world-level` · `WLD-11` · `aaa-plan`
<!-- Nexus 17c97f6b-426c-59e1-9404-875ff35e6e29 | 2026-12-06T13:18:24.828Z | 2026-12-07T09:36:04.950Z -->

<a name="nem-d1565fe4"></a>

## NEM · P1 | WLD-11 · WLD-P09f · Helion als zweiten World-Package- und Multiplayer-Consumer prüfen

**Offen** · Priorität `mid` · Stufe 39 · [01 · Nemisis · Development-Liste](../reference/Entwicklung.md)

**Voraussetzungen**  [NEM · WLD-P09d · Nemisis World-Package-Adapter und Gameplay-Fingerprint-Parität integrieren](#nem-b645f5f8) · [NEM · WLD-P06f · Nysa als komplexen World-Cell-/Terrain-/Render-Pilot migrieren](#nem-10b73d3e) · [NEM · Match-Gate auf Nysa / Helion übertragen](BASE.md#nem-78b178e8)

**Direkte Folgeaufgaben**  [NEM · WLD-P10b · Nemisis World- und 6v6-Consumer-Acceptance abnehmen](#nem-8903ddff) · [NEM · AUD-P08e · Nysa-/Helion-Raumabschnitt als Acoustic Consumer pilotieren](AUD.md#nem-8bade2f5)

**Bestand / Quellcode:** Helion .map 108 blocking boxes,10 models/props,10 lights; MatchMap supports Helion/Nysa; bestehendes Match-Gate Task 18.

**Technische Umsetzung:**

- [ ] Original Map-/Match-Layout und fingerprint für Helion inventarisieren. <!-- a69b4e7a-ba00-5098-9d93-5e2ef2b1f3ef -->
- [ ] Gemeinsamen Import/Cook ohne Nysa-spezifische Annahmen anwenden. <!-- 7bf22dd9-94d6-5d0f-a1a4-6161078d66ee -->
- [ ] Validierte Teamspawns, physics query closure und distinct visual profile prüfen. <!-- 46952a05-5217-52c3-a8e6-2bed59febed8 -->
- [ ] Vorhandenes Facility→Nysa/Helion-Match-Gate erweitern, 1v1 vor 6v6 und tatsächliche Roster-Grenzen beachten. <!-- 3ea7013a-52b4-5f27-a697-5e66ce990f1c -->
- [ ] Exakt gleiche Replay/CI/HW-Bedingungen und map-specific diagnostics protokollieren. <!-- 97540737-1b2b-53c5-864a-d3c985aedf33 -->

**Abnahme:** WLD-T33/T35/T36; zweiter Consumer, keine separate Match Runtime.

**Abhängigkeiten:** NEM · P0 | WLD-09 · WLD-P09d · Nemisis World-Package-Adapter und Gameplay-Fingerprint-Parität integrieren; NEM · P1 | WLD-11 · WLD-P06f · Nysa als komplexen World-Cell-/Terrain-/Render-Pilot migrieren; NEM · P2 | Match-Gate auf Nysa / Helion übertragen

**Quellen (gepinnt):** [`assets/maps/prototypes/helion.map`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/assets/maps/prototypes/helion.map) · [`game/src/net/MatchRules.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchRules.cpp) · [`game/src/net/LoreMatchLayout.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/LoreMatchLayout.cpp)

**Status:** geplant; keine Implementierung oder neue Abnahme. Audit 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game/UI-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Vor Umsetzung erneut abgleichen.

**AUD-Integration (06.12.2026; offen):** Helion als zweiten Acoustic-/Remote-Audio-Consumer prüfen.
Kanonische Audio-Consumer: NEM · P1 | AUD-08 · AUD-P08e · Nysa-/Helion-Raumabschnitt als Acoustic Consumer pilotieren (Task 8bade2f5-affc-5ef5-a933-c678138171ed). Bestehende fachliche Ownership und Status unverändert; dies ist keine zusätzliche harte Voraussetzung für frühere Teilabnahmen.

**Weitere Teilschritte**

- [ ] AUD-Integration: Helion als zweiten Acoustic-/Remote-Audio-Consumer prüfen. <!-- 3cfbf29b-2810-594c-b1a9-84e45a9f6024 -->

`d1565fe4-0104-5976-a8a3-8a5249312ee1` · `Nemisis` · `world-level` · `WLD-11` · `aaa-plan`
<!-- Nexus 854c64b0-bd76-527a-9684-677c56872e63 | 2026-12-06T13:18:24.828Z | 2026-12-06T16:09:41.713Z -->

<a name="nem-8903ddff"></a>

## NEM · P0 | WLD-12 · WLD-P10b · Nemisis World- und 6v6-Consumer-Acceptance abnehmen

**Offen** · Priorität `high` · Stufe 40 · [01 · Nemisis · Development-Liste](../reference/Entwicklung.md)

**Voraussetzungen**  [ENG · WLD-P01b · World-Contract-, Cook-, Spatial- und Resource-Acceptance durchführen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/WLD.md#eng-af3ecbf5) · [NEM · WLD-P04g · Frontier Yard als modularen Prefab-/Material-Consumer pilotieren](#nem-5d5a8248) · [NEM · WLD-P09f · Helion als zweiten World-Package- und Multiplayer-Consumer prüfen](#nem-d1565fe4) · [NEM · WLD-P09e · Authored Gameplay Entities im Training und Match tatsächlich konsumieren](#nem-0304167f) · [NEM · Match-Gate auf Nysa / Helion übertragen](BASE.md#nem-78b178e8) · [ENG · Nysa Benchmark-Baseline erfassen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/BASE.md#eng-e0ef80a2) · [NEM · Nysa-3 Authoring-Roundtrip am Consumer prüfen](BASE.md#nem-49af50ae) · [NEM · GPL-P01e · Nemisis Gameplay Production Acceptance mit 1v1 und 6v6 abnehmen](GPL.md#nem-a0306746)

**Direkte Folgeaufgaben**  [STU · WLD-P10c · World Studio-to-Game-to-Server Roundtrip und Owner-Abnahme durchführen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/WLD.md#stu-f389b34c) · [NEM · AUD-P10f · Nemisis 6v6 Spatial-/Movement-Audio und Consumer-Abnahme durchführen](AUD.md#nem-253bc594)

**Bestand / Quellcode:** 04.12.2026 Nemisis 59/59 Ubuntu/Windows einschließlich authored world, native Studio failure separat. Neue Performance-Budgets nur Ziel.

**Technische Umsetzung:**

- [ ] Frontier/Nysa/Helion exact manifest und current pin, CPU and real Vulkan smoke reproduzieren. <!-- 105f1227-6a46-5b70-9c67-1ced220f5f43 -->
- [ ] Identische authored collision/spawns, local/Match gameplay, visual-only edits und client/server mismatch testen. <!-- ea7b20bd-495e-51b6-900b-5b8daa7e3328 -->
- [ ] Vorhandene Facility/NET/SRV gates zuerst; 1/2/12 player workload, cold/warm map load, 6v6 trace mit P50/P95/P99 und GPU pass stats. <!-- 76a2c9d2-5674-59ad-8f34-6a858cb3a5ad -->
- [ ] 165-FPS-Ziel als budget, nicht als Messung; world update .20ms/extraction .25ms/visibility .30ms P99 prüfen ohne RND doppelt zu zählen. <!-- debce834-3adb-5fae-a379-ce9d350857a4 -->
- [ ] Soak, failures, screenshot/camera route und echte Owner/HW-Acceptance dokumentieren. <!-- 4d007305-7a98-5cb7-a09c-eeb302de1d41 -->

**Abnahme:** WLD-T24/T33–36; kein Freigabeversprechen bei fehlender Consumer-/Owner-Abnahme.

**Abhängigkeiten:** ENG · P0 | WLD-12 · WLD-P01b · World-Contract-, Cook-, Spatial- und Resource-Acceptance durchführen; NEM · P1 | WLD-11 · WLD-P04g · Frontier Yard als modularen Prefab-/Material-Consumer pilotieren; NEM · P1 | WLD-11 · WLD-P09f · Helion als zweiten World-Package- und Multiplayer-Consumer prüfen; NEM · P1 | WLD-09 · WLD-P09e · Authored Gameplay Entities im Training und Match tatsächlich konsumieren; NEM · P2 | Match-Gate auf Nysa / Helion übertragen; ENG · P0 | Nysa Benchmark-Baseline erfassen; NEM · P1 | Nysa-3 Authoring-Roundtrip am Consumer prüfen; NEM · P0 | GPL-12 · GPL-P01e · Nemisis Gameplay Production Acceptance mit 1v1 und 6v6 abnehmen

**Quellen (gepinnt):** [`game/src/GameApp.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp) · [`tests/world/authored_world_tests.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/world/authored_world_tests.cpp) · [`tests/nysa_editor_map_tests.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/nysa_editor_map_tests.cpp) · [`docs/recovery/PROGRESS.md`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/PROGRESS.md)

**Status:** geplant; keine Implementierung oder neue Abnahme. Audit 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game/UI-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Vor Umsetzung erneut abgleichen.

**AUD-Integration (06.12.2026; offen):** Map-/6v6-Acceptance um getrennte Audio-CPU-/Device-/Hörtest-Lane ergänzen.
Kanonische Audio-Consumer: NEM · P0 | AUD-12 · AUD-P10f · Nemisis 6v6 Spatial-/Movement-Audio und Consumer-Abnahme durchführen (Task 253bc594-2acc-51eb-b523-fce66f95b81a). Bestehende fachliche Ownership und Status unverändert; dies ist keine zusätzliche harte Voraussetzung für frühere Teilabnahmen.

**Weitere Teilschritte**

- [ ] AUD-Integration: Map-/6v6-Acceptance um getrennte Audio-CPU-/Device-/Hörtest-Lane ergänzen. <!-- 78ff16ef-2d25-50fc-a9b4-2980f20aaabb -->

`8903ddff-df07-5254-b1cc-0ddce0496a78` · `Nemisis` · `world-level` · `WLD-12` · `aaa-plan`
<!-- Nexus 54ffaa07-a820-5f25-acc5-b55f52b2d6fa | 2026-12-06T13:18:24.828Z | 2026-12-06T16:09:41.713Z -->
