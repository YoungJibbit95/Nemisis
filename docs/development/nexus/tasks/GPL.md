# Nemisis · Gameplay-Framework

[Gemeinsame Integration](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/README.md) · [NovaCore Engine](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/README.md) · [Nemisis](../README.md) · [NovaCore Studio](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/README.md)

22 Aufgaben · [Reihenfolge](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/ORDER.md) · [NovaCore Engine](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md) · [NovaCore Studio](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/GPL.md)

| Aufgabe | Nexus | Stufe | Direkte Voraussetzungen |
| --- | --- | ---: | ---: |
| [GPL-00 · GPL-P01a · Gemeinsame Gameplay-Baseline für Training, Private Match und Host erfassen](#nem-50be4ffe) | P0 · Offen | 4 | 3 |
| [GPL-01 · GPL-P02a · Gameplay-Definitionen vor Registry-Mutation vollständig validieren](#nem-b942ecc2) | P0 · Offen | 5 | 1 |
| [GPL-01 · GPL-P02c · Attachment-Slots und Host-Kompatibilität lückenlos prüfen](#nem-c4cc6e7c) | P0 · Offen | 6 | 1 |
| [GPL-01 · GPL-P04a · Gültige Nullwerte im virtuellen Action-State ausdrücklich repräsentieren](#nem-8b6b3ff9) | P0 · Offen | 5 | 1 |
| [GPL-01 · GPL-P03a · Health-/Damage-Domäne und gültige Life-State-Übergänge absichern](#nem-2b805997) | P0 · Offen | 5 | 1 |
| [GPL-01 · GPL-P03b · Explizite Life-State-Action-Permissions im lokalen und Match-Pfad prüfen](#nem-89f38850) | P0 · Offen | 6 | 2 |
| [GPL-01 · GPL-P04b · Zeitabhängige virtuelle Equipment-Aktionen an gemeinsamen Tick-Vertrag anbinden](#nem-9f077ee5) | P0 · Offen | 19 | 2 |
| [GPL-03 · GPL-P03d · Lokale Reset- und Match-Respawn-Operationen zusammenführen](#nem-f18c2241) | P0 · Offen | 24 | 4 |
| [GPL-03 · GPL-P01c · Gemeinsame Gameplay-Systeme aus GameApp und MatchArena extrahieren](#nem-63d5e887) | P0 · Offen | 25 | 5 |
| [GPL-04 · GPL-P05d · Training- und Match-Health über gemeinsame Effect-Commit-Verträge führen](#nem-b0c0c598) | P1 · Offen | 26 | 4 |
| [GPL-05 · GPL-P06c · Bestehende Movement-Abilities schrittweise an gemeinsamen GPL-Lifecycle anbinden](#nem-87322bb4) | P1 · Offen | 24 | 7 |
| [GPL-06 · GPL-P04d · Bestehende Equipment States auf Item Instances migrieren](#nem-142b7552) | P0 · Offen | 26 | 4 |
| [GPL-06 · GPL-P07c · Mobility Modifier über vereinbarten MOV-Attributvertrag entscheiden](#nem-eef8667a) | P1 · Offen | 21 | 3 |
| [GPL-06 · GPL-P07d · Gemeinsame Equipment View Models für Menü, HUD und Presentation bereitstellen](#nem-a793ab41) | P1 · Offen | 27 | 4 |
| [GPL-07 · GPL-P07f · Training Station und konsumierbare Item-Pickup als gemeinsame Consumer pilotieren](#nem-67068320) | P1 · Offen | 27 | 2 |
| [GPL-08 · GPL-P08b · Gemeinsame GPL-Commit-Phasen in Nemisis Match/Training integrieren](#nem-0cdadc6a) | P1 · Offen | 28 | 7 |
| [GPL-08 · GPL-P08d · Tatsächliche Match-Mode-Config und unterstützte Regeln vereinheitlichen](#nem-cef3ed19) | P1 · Offen | 29 | 3 |
| [GPL-08 · GPL-P08e · Dev Range Session als eigenständigen Gameplay Scenario Consumer organisieren](#nem-04cbacf6) | P1 · Offen | 27 | 4 |
| [GPL-09 · GPL-P09a · GPL Definition Closure in vorhandenes Match Compatibility Manifest integrieren](#nem-ae86e681) | P0 · Offen | 22 | 5 |
| [GPL-09 · GPL-P09c · GPL-States und Events in vorhandene Prediction/Reconciliation integrieren](#nem-b1abe8d7) | P1 · Offen | 29 | 8 |
| [GPL-11 · GPL-P08f · Objective- und Control-Verträge als späteren Research-Pilot evaluieren](#nem-e0abd7ad) | P2 · Offen | 30 | 5 |
| [GPL-12 · GPL-P01e · Nemisis Gameplay Production Acceptance mit 1v1 und 6v6 abnehmen](#nem-a0306746) | P0 · Offen | 30 | 9 |

<a name="nem-50be4ffe"></a>

## NEM · P0 | GPL-00 · GPL-P01a · Gemeinsame Gameplay-Baseline für Training, Private Match und Host erfassen

**Offen** · Priorität `high` · Stufe 4 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [NEM · Reproduzierbaren vollständigen Match-Test erstellen/prüfen](BASE.md#nem-7893fa02) · [NEM · MOV-P01 · Movement-/Input-/Camera-Baseline mit echten Tick-Traces erfassen](MOV.md#nem-82340e6a) · [NEM · NET-P01 · Historische 6v6-Baseline mit heutiger Revision wiederholen](NET.md#nem-801e51af)

**Direkte Folgeaufgaben**  [NEM · GPL-P02a · Gameplay-Definitionen vor Registry-Mutation vollständig validieren](#nem-b942ecc2) · [NEM · GPL-P04a · Gültige Nullwerte im virtuellen Action-State ausdrücklich repräsentieren](#nem-8b6b3ff9) · [NEM · GPL-P03a · Health-/Damage-Domäne und gültige Life-State-Übergänge absichern](#nem-2b805997) · [NEM · GPL-P03b · Explizite Life-State-Action-Permissions im lokalen und Match-Pfad prüfen](#nem-89f38850) · [NEM · GPL-P04b · Zeitabhängige virtuelle Equipment-Aktionen an gemeinsamen Tick-Vertrag anbinden](#nem-9f077ee5) · [ENG · GPL-P01b · Schmalen GameplayTickContext und gemeinsame System-Ports definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-fa7adce2) · [NEM · AUD-P01b · Lokale und Match-Audio-Cues und Replay-Differenzen inventarisieren](AUD.md#nem-d40a32e9)

**Bestand / Quellcode:** GameApp::onFixedTick hat getrennte lokale und Match-Pfade; MatchArena/advanceMatch teilen bereits Motor, Equipment und Health.

**Technische Umsetzung:**

- [ ] Bestehende Spawn-, Health-, Equipment-, Attachment-, Range-, Match- und Codec-Tests am tatsächlichen Game-Pin ausführen. <!-- a978e636-13ce-5031-ba1e-39c0c43dac97 -->
- [ ] Unveränderte Training-, PrivateMatch- und Hosted-Command-Sequenzen als Fixtures aufnehmen. <!-- 80b5dede-d71f-5fb0-9844-2ba5efbb7a71 -->
- [ ] Definitionen, Timing, Life, Equipment, Health und Events je Tick protokollieren. <!-- 4fa3ad66-1b79-5aa3-96a6-5d5a8d2bec12 -->
- [ ] Bewusste Policy-Unterschiede separat von Divergenzen derselben Policy klassifizieren. <!-- a6fa3909-45e0-5f58-ac97-5b2803f6ab3e -->
- [ ] Engine-/Game-/Consumer-Pin und CI/Replay/Owner-Nachweis getrennt dokumentieren. <!-- acfb5d3e-2472-558b-b2df-072790cd3beb -->

**Abnahme:** GPL-T01/T30: reproduzierbare Ausgangsdaten, keine implizite Balanceänderung.

**Abhängigkeiten:** NEM · P0 | Reproduzierbaren vollständigen Match-Test erstellen/prüfen; NEM · P0 | MOV-00 · MOV-P01 · Movement-/Input-/Camera-Baseline mit echten Tick-Traces erfassen; NEM · P0 | NET-00 · NET-P01 · Historische 6v6-Baseline mit heutiger Revision wiederholen

**Quellen (gepinnt):**
- [game/src/GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)
- [game/src/net/MatchRules.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchRules.cpp)
- [game/src/net/MatchSimulation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchSimulation.cpp)
- [cmake/FacilityMatch.cmake](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/cmake/FacilityMatch.cmake)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-/Owner-Abnahme. Audit 06.12.2026 · Novacore `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Nemisis `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf` (aus bisherigen Pin-Prüfungen; Engine main ≠ Consumer).

**AUD-Integration (06.12.2026; offen):** Lokale und Match-Audio Event Inputs im gemeinsamen Gameplay Baseline Trace mit erfassen.
Kanonische Audio-Consumer: NEM · P0 | AUD-00 · AUD-P01b · Lokale und Match-Audio-Cues und Replay-Differenzen inventarisieren (Task d40a32e9-f2fa-5ca0-8362-3aa1c07de0cf). Bestehende fachliche Ownership und Status unverändert; dies ist keine zusätzliche harte Voraussetzung für frühere Teilabnahmen.

**Weitere Teilschritte**

- [ ] AUD-Integration: Lokale und Match-Audio Event Inputs im gemeinsamen Gameplay Baseline Trace mit erfassen. <!-- cd19bff6-45de-543c-a0d3-8635692dc09b -->

`50be4ffe-5792-52fe-9d00-a1538624aba3` · `Nemisis` · `gameplay-framework` · `GPL-00` · `aaa-plan`
<!-- Nexus a5edcd79-371e-5edd-9af5-e419ba88ea12 | 2026-12-06T10:18:02.646Z | 2026-12-06T16:09:41.713Z -->

<a name="nem-b942ecc2"></a>

## NEM · P0 | GPL-01 · GPL-P02a · Gameplay-Definitionen vor Registry-Mutation vollständig validieren

**Offen** · Priorität `high` · Stufe 5 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [NEM · GPL-P01a · Gemeinsame Gameplay-Baseline für Training, Private Match und Host erfassen](#nem-50be4ffe)

**Direkte Folgeaufgaben**  [ENG · GPL-P02b · Semantisch transaktionalen Gameplay-Reload an AST/Core anbinden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-916b29a5) · [NEM · GPL-P02c · Attachment-Slots und Host-Kompatibilität lückenlos prüfen](#nem-c4cc6e7c)

**Bestand / Quellcode:** WeaponSystem.cpp: intOrU16 castet direkt; unbekannte Class fällt auf AssaultRifle zurück; fehlende ID beendet Liste; insert_or_assign überschreibt doppelte IDs.

**Technische Umsetzung:**

- [ ] Schema und Feld-/Einheiten-/Typgrenzen inventarisieren; vorhandene gültige Definitions als Referenz behalten. <!-- f046e783-44e4-505c-a309-35d3603090e0 -->
- [ ] Alle Zahlen vor Konvertierung prüfen; fehlend, ungültig und legitimer Nullwert unterscheiden. <!-- 9d883e44-afdc-5aed-9b9b-c0b62bb63dce -->
- [ ] Eindeutige IDs, bekannte Enums, vollständige Listen, Referenzen und kumulative Ressourcenbudgets validieren. <!-- 03aff52e-b0b0-5228-a54a-b8ec4232537c -->
- [ ] Für semantisch ungültige Einträge strukturierte Fehler mit Pfad melden, nicht stillschweigend Defaults anwenden. <!-- a84ffa73-e3e0-5f2e-85ed-e60c291ef12f -->
- [ ] Negative, zu große, nichtendliche, doppelte, unvollständige und unbekannte Eingaben testen. <!-- b9e6f4d4-916f-5593-a005-cf3fec4a186e -->

**Abnahme:** GPL-T02/T04/T05; keine ungültige Definition veröffentlicht; bisherige gültige Assets weiterhin ladbar.

**Abhängigkeiten:** NEM · P0 | GPL-00 · GPL-P01a · Gemeinsame Gameplay-Baseline für Training, Private Match und Host erfassen

**Quellen (gepinnt):**
- [game/src/weapons/WeaponSystem.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/weapons/WeaponSystem.cpp)
- [configs/weapons/core_trio.json](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/configs/weapons/core_trio.json)
- [engine/src/core/ConfigDocument.cpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/core/ConfigDocument.cpp)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-/Owner-Abnahme. Audit 06.12.2026 · Novacore `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Nemisis `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf` (aus bisherigen Pin-Prüfungen; Engine main ≠ Consumer).

`b942ecc2-6929-586b-9bf5-f95d37109f7e` · `Nemisis` · `gameplay-framework` · `GPL-01` · `aaa-plan`
<!-- Nexus 42dcd7cc-70f6-5f31-a109-ef4ada815ff5 | 2026-12-06T10:18:02.646Z | 2026-12-06T10:18:02.646Z -->

<a name="nem-c4cc6e7c"></a>

## NEM · P0 | GPL-01 · GPL-P02c · Attachment-Slots und Host-Kompatibilität lückenlos prüfen

**Offen** · Priorität `high` · Stufe 6 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [NEM · GPL-P02a · Gameplay-Definitionen vor Registry-Mutation vollständig validieren](#nem-b942ecc2)

**Direkte Folgeaufgaben**  [ENG · GPL-P07b · Attachment Compatibility und revisionsbasierte Effective Definition kompilieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-194c07da)

**Bestand / Quellcode:** buildWeaponWithAttachments iteriert IDs ohne Slot-Abgleich oder Duplikatprüfung; setAttachment schreibt direkt; UserSettingsPersistence prüft nur Existenz.

**Technische Umsetzung:**

- [ ] Slot-Identität, Host-Tags, Referenzgültigkeit, Exklusivgruppen und erlaubte Kombinationen als explizite Policy definieren. <!-- 37080e2e-467d-5365-9e3e-9c3663c51448 -->
- [ ] Persistierte, UI- und Match-Kandidaten vor Commit über denselben Validator führen. <!-- 3fb8fe46-4875-5d84-b295-75238f94143a -->
- [ ] Unbekannte IDs und falsche Slots nicht still anwenden; Migrationsdiagnosen liefern. <!-- 27efc8fd-2c6d-5b34-b615-3954c2eebd55 -->
- [ ] Modifier-Werte und resultierende Definitionsgrenzen vollständig validieren. <!-- 5665362b-c34b-595a-9153-f4a16fc8b306 -->
- [ ] Bestehende erlaubte Loadouts und ungültige Mehrfach-/Falschslot-Fixtures testen. <!-- d201ae5c-9976-5f98-a656-fd4bb027d516 -->

**Abnahme:** GPL-T06/T07; valide bestehende Kombinationen bleiben erhalten, keine ungültige Modifier-Anwendung.

**Abhängigkeiten:** NEM · P0 | GPL-01 · GPL-P02a · Gameplay-Definitionen vor Registry-Mutation vollständig validieren

**Quellen (gepinnt):**
- [game/src/weapons/WeaponAttachments.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/weapons/WeaponAttachments.cpp)
- [game/include/nemisis/weapons/WeaponAttachments.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/weapons/WeaponAttachments.hpp)
- [game/src/settings/UserSettingsPersistence.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/settings/UserSettingsPersistence.cpp)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-/Owner-Abnahme. Audit 06.12.2026 · Novacore `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Nemisis `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf` (aus bisherigen Pin-Prüfungen; Engine main ≠ Consumer).

`c4cc6e7c-762f-572b-88d6-5d0562076f00` · `Nemisis` · `gameplay-framework` · `GPL-01` · `aaa-plan`
<!-- Nexus 87c8ef0e-5721-55e5-8673-b46924e1c131 | 2026-12-06T10:18:02.646Z | 2026-12-06T10:18:02.646Z -->

<a name="nem-8b6b3ff9"></a>

## NEM · P0 | GPL-01 · GPL-P04a · Gültige Nullwerte im virtuellen Action-State ausdrücklich repräsentieren

**Offen** · Priorität `high` · Stufe 5 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [NEM · GPL-P01a · Gemeinsame Gameplay-Baseline für Training, Private Match und Host erfassen](#nem-50be4ffe)

**Direkte Folgeaufgaben**  [NEM · GPL-P01c · Gemeinsame Gameplay-Systeme aus GameApp und MatchArena extrahieren](#nem-63d5e887)

**Bestand / Quellcode:** WeaponShot.cpp benutzt near-zero Runtime-Offset als fehlenden Wert; Legacy-Fallback ist eine andere Semantik. FireResult-Telemetrie und Query verwenden verschiedene ADS-Eingaben.

**Technische Umsetzung:**

- [ ] Presence/Origin eines bereits bestätigten numerischen Zustands explizit modellieren. <!-- fd119457-947e-55bf-a81f-a04b29c5866b -->
- [ ] Legacy-Adapter von produktivem Runtime-Pfad trennen, bestehende Fixtures nachvollziehbar migrieren. <!-- 9800e740-08f5-55a2-a199-00d9c7fc91cd -->
- [ ] Bestätigtes Action-Resultat als gemeinsame Quelle für Simulation und Presentation verwenden. <!-- 6055df3c-55be-5b09-b2a6-61333f1130f7 -->
- [ ] Null, Near-zero, Missing und invalid als unterschiedliche Fälle prüfen. <!-- 1569dcb4-02ad-5d8e-b508-0c8651544150 -->
- [ ] Replays mit unveränderter freigegebener Gameplay-Policy und UI-Daten abgleichen. <!-- ca9754ac-e9a4-5e3d-835f-94fe9f6c8375 -->

**Abnahme:** GPL-T13; kein unbeabsichtigter Legacy-Fallback bei gültigen Werten. Kein Balance-Tuning in diesem Fix.

**Abhängigkeiten:** NEM · P0 | GPL-00 · GPL-P01a · Gemeinsame Gameplay-Baseline für Training, Private Match und Host erfassen

**Quellen (gepinnt):**
- [game/src/weapons/WeaponShot.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/weapons/WeaponShot.cpp)
- [game/src/weapons/WeaponSimulation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/weapons/WeaponSimulation.cpp)
- [tests/weapon_shot_tests.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/weapon_shot_tests.cpp)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-/Owner-Abnahme. Audit 06.12.2026 · Novacore `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Nemisis `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf` (aus bisherigen Pin-Prüfungen; Engine main ≠ Consumer).

`8b6b3ff9-6655-50b8-aaee-43a5f27b42bf` · `Nemisis` · `gameplay-framework` · `GPL-01` · `aaa-plan`
<!-- Nexus 0005902d-78c7-59d9-a733-ed3cebaa33b8 | 2026-12-06T10:18:02.646Z | 2026-12-06T10:18:02.646Z -->

<a name="nem-2b805997"></a>

## NEM · P0 | GPL-01 · GPL-P03a · Health-/Damage-Domäne und gültige Life-State-Übergänge absichern

**Offen** · Priorität `high` · Stufe 5 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [NEM · GPL-P01a · Gemeinsame Gameplay-Baseline für Training, Private Match und Host erfassen](#nem-50be4ffe)

**Direkte Folgeaufgaben**  [NEM · GPL-P03b · Explizite Life-State-Action-Permissions im lokalen und Match-Pfad prüfen](#nem-89f38850) · [ENG · GPL-P05b · Attribute Set und deterministische Modifier-Aggregation entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-03908cbf)

**Bestand / Quellcode:** PlayerHealth.cpp nutzt min/max; sourcePlayerId und tick werden nicht für Events genutzt; DebugTarget hat eigene Health-Semantik.

**Technische Umsetzung:**

- [ ] Finite Max/Current, erlaubte Request-Domäne und Zone-Enum explizit validieren. <!-- 820a41a4-1615-5f04-b16f-a87a3d4b1402 -->
- [ ] Invalid, no-op und accepted Result voneinander unterscheiden. <!-- 19296674-3ecc-50aa-858e-a095788d7276 -->
- [ ] Negative Änderungen nicht implizit als Heal behandeln; separate Operation vorsehen. <!-- f316a3e3-c53e-5a84-a47d-81e6eae63bd4 -->
- [ ] Elimination genau einmal je Life festhalten; bestehende Health-Grenzen und Default-Profile bewahren. <!-- 4c1395a1-a498-5538-8bc7-13dbebf54489 -->
- [ ] NaN/Inf, Grenzwerte, bereits eliminierte und alte Life-Fixtures ergänzen. <!-- 8839c229-68d1-5d30-ab72-e820249af2b2 -->

**Abnahme:** GPL-T14/T16; gültige Zustände bleiben endlich und innerhalb ihrer Domäne.

**Abhängigkeiten:** NEM · P0 | GPL-00 · GPL-P01a · Gemeinsame Gameplay-Baseline für Training, Private Match und Host erfassen

**Quellen (gepinnt):**
- [game/src/player/PlayerHealth.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerHealth.cpp)
- [game/include/nemisis/player/PlayerHealth.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/player/PlayerHealth.hpp)
- [tests/player_health_tests.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/player_health_tests.cpp)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-/Owner-Abnahme. Audit 06.12.2026 · Novacore `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Nemisis `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf` (aus bisherigen Pin-Prüfungen; Engine main ≠ Consumer).

`2b805997-cc60-5abc-9730-334ca1acf7c4` · `Nemisis` · `gameplay-framework` · `GPL-01` · `aaa-plan`
<!-- Nexus 4c848b34-08ee-5922-9d0c-381d15b1fe86 | 2026-12-06T10:18:02.646Z | 2026-12-06T10:18:02.646Z -->

<a name="nem-89f38850"></a>

## NEM · P0 | GPL-01 · GPL-P03b · Explizite Life-State-Action-Permissions im lokalen und Match-Pfad prüfen

**Offen** · Priorität `high` · Stufe 6 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [NEM · GPL-P01a · Gemeinsame Gameplay-Baseline für Training, Private Match und Host erfassen](#nem-50be4ffe) · [NEM · GPL-P03a · Health-/Damage-Domäne und gültige Life-State-Übergänge absichern](#nem-2b805997)

**Direkte Folgeaufgaben**  [NEM · GPL-P03d · Lokale Reset- und Match-Respawn-Operationen zusammenführen](#nem-f18c2241)

**Bestand / Quellcode:** MatchArena::simulate kehrt bei eliminated zurück; GameApp verarbeitet Movement/Equipment vor Health/Respawn.

**Technische Umsetzung:**

- [ ] Eliminated-, Respawning-, Alive- und Spectator-Permissions für jeden Consumer inventarisieren. <!-- 78bcaaac-2231-5fd8-aad5-503b6d30a17f -->
- [ ] Owner-Entscheidung über absichtlich abweichende Training-Regeln festhalten. <!-- 04ddf4ed-ed30-5878-b16a-48b4eab9ee5d -->
- [ ] Gemeinsame Prüfung vor Gameplay-Mutation einsetzen; zulässigen View-/UI-Pfad getrennt halten. <!-- fa905791-8d1f-58b1-9a0f-e96c08a7d4e3 -->
- [ ] Bereits eliminierte Characters mit Inputs, Wechsel und Respawn in beiden Pfaden testen. <!-- 800f5529-e05c-5c33-ab7b-16567481beae -->
- [ ] Life-State-Transition und Feedback mit eindeutigem Grund protokollieren. <!-- 16640c58-789b-5ed5-9bc0-5455de706f0d -->

**Abnahme:** GPL-T14; kein unbeabsichtigtes Gameplay während nicht aktiver Life.

**Abhängigkeiten:** NEM · P0 | GPL-00 · GPL-P01a · Gemeinsame Gameplay-Baseline für Training, Private Match und Host erfassen; NEM · P0 | GPL-01 · GPL-P03a · Health-/Damage-Domäne und gültige Life-State-Übergänge absichern

**Quellen (gepinnt):**
- [game/src/GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)
- [game/src/net/MatchRules.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchRules.cpp)
- [game/src/player/PlayerHealth.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerHealth.cpp)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-/Owner-Abnahme. Audit 06.12.2026 · Novacore `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Nemisis `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf` (aus bisherigen Pin-Prüfungen; Engine main ≠ Consumer).

`89f38850-22ca-5a15-a751-5274411747e1` · `Nemisis` · `gameplay-framework` · `GPL-01` · `aaa-plan`
<!-- Nexus 72d32248-742a-5fa6-b6f0-923ca609cb70 | 2026-12-06T10:18:02.646Z | 2026-12-06T10:18:02.646Z -->

<a name="nem-9f077ee5"></a>

## NEM · P0 | GPL-01 · GPL-P04b · Zeitabhängige virtuelle Equipment-Aktionen an gemeinsamen Tick-Vertrag anbinden

**Offen** · Priorität `high` · Stufe 19 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [NEM · GPL-P01a · Gemeinsame Gameplay-Baseline für Training, Private Match und Host erfassen](#nem-50be4ffe) · [ENG · SRV-P07a · Gemeinsames Simulation Timing Profile mit Sekunden-zu-Ticks-Vertrag](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-6579f5ae)

**Direkte Folgeaufgaben**  [NEM · GPL-P01c · Gemeinsame Gameplay-Systeme aus GameApp und MatchArena extrahieren](#nem-63d5e887) · [NEM · GPL-P04d · Bestehende Equipment States auf Item Instances migrieren](#nem-142b7552)

**Bestand / Quellcode:** simulateWeaponTick reduziert Float-Timer auf null und setzt Dauer neu; Metrics sind Definitionsschätzungen. Holstered-Timer-Pause ist getestet.

**Technische Umsetzung:**

- [ ] Bestehende Action-Termine und Timer-Policies ohne Tuningänderung aufzeichnen. <!-- ed2f18fb-5953-526a-a72c-ccd58ca4292e -->
- [ ] Gemeinsame SRV Clock und explizite Rundungs-/Restzeitsemantik festlegen. <!-- 2ab278fd-ccd2-54bc-a2c4-03c2e6218816 -->
- [ ] Configured, effective und tatsächlich simulierte Kennzahlen trennen. <!-- 92ea13a5-7f21-5890-9ad3-410d4368a1c1 -->
- [ ] Holster Pause, Cancel/Continue als mögliche Profile unterscheiden; Default erhalten. <!-- a269329d-5b08-5a21-84ed-159335e37a4b -->
- [ ] 60-Hz-Replay und getrennte 120/128-Hz-Evaluation mit deterministischen Timing-Fixtures durchführen. <!-- a37d6fa9-02cf-5506-9d24-72ec828d0faa -->

**Abnahme:** GPL-T11/T12; dokumentierte Tick-Termine und unveränderte akzeptierte Regeln.

**Abhängigkeiten:** NEM · P0 | GPL-00 · GPL-P01a · Gemeinsame Gameplay-Baseline für Training, Private Match und Host erfassen; ENG · P0 | SRV-02 · SRV-P07a · Gemeinsames Simulation Timing Profile mit Sekunden-zu-Ticks-Vertrag

**Quellen (gepinnt):**
- [game/src/weapons/WeaponSimulation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/weapons/WeaponSimulation.cpp)
- [game/src/weapons/WeaponMetrics.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/weapons/WeaponMetrics.cpp)
- [tests/weapon_simulation_tests.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/weapon_simulation_tests.cpp)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-/Owner-Abnahme. Audit 06.12.2026 · Novacore `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Nemisis `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf` (aus bisherigen Pin-Prüfungen; Engine main ≠ Consumer).

`9f077ee5-e635-5d7f-841a-3c4f70388cd8` · `Nemisis` · `gameplay-framework` · `GPL-01` · `aaa-plan`
<!-- Nexus 25238813-ceb8-5b55-8069-0d7b51a519be | 2026-12-06T10:18:02.646Z | 2026-12-06T10:18:02.646Z -->

<a name="nem-f18c2241"></a>

## NEM · P0 | GPL-03 · GPL-P03d · Lokale Reset- und Match-Respawn-Operationen zusammenführen

**Offen** · Priorität `high` · Stufe 24 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · GPL-P03c · Character-Archetype, Possession und Life-Generation-Vertrag schneiden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-8652600d) · [NEM · GPL-P03b · Explizite Life-State-Action-Permissions im lokalen und Match-Pfad prüfen](#nem-89f38850) · [NEM · SRV-P06c · Autoritative Spawn- und Respawn-Validierung erweitern](SRV.md#nem-b346d109) · [NEM · NET-P07b · Match Prediction auf gemeinsame Replay-/ACK-Verträge migrieren](NET.md#nem-5043cff8)

**Direkte Folgeaufgaben**  [NEM · GPL-P01c · Gemeinsame Gameplay-Systeme aus GameApp und MatchArena extrahieren](#nem-63d5e887) · [NEM · AUD-P02d · Audio-World-/Life-Reset und alte Voice-Lifetimes kontrollieren](AUD.md#nem-7ed6d641)

**Bestand / Quellcode:** GameApp::resetDevRangeState setzt viele Systeme einzeln zurück; MatchArena::spawn plus Client-Resets separat.

**Technische Umsetzung:**

- [ ] Vorhandene Reset-Liste mit Character-/Match-/Presentation-Scopes erfassen. <!-- f7ae9dcb-438b-54e6-8b8a-2ec14e7f5ac2 -->
- [ ] Initialisierung für Movement, View, Health und Item-State aus gemeinsamer Policy aufbauen. <!-- 5112f38b-ff2c-5d94-bea8-d78446167ae1 -->
- [ ] Vorherige Life-/Action-/Input-Historien invalidieren; NET Reconciliation und ANM Reset konsumieren. <!-- c09f3a7d-b1e9-5d2d-96d3-a5e912e837d3 -->
- [ ] Training-spezifische Drill-/Props-Resets aus Character-Lifecycle entfernen. <!-- 6cc96f75-ae60-5ac8-b025-f485a61d97f2 -->
- [ ] Fehlgeschlagene Spawn-Validation, Respawn und Map-Wechsel mit gültigen Events testen. <!-- 33650136-5b8a-542e-a872-5eb2d870903e -->

**Abnahme:** GPL-T15/T25; vollständiger, konsistenter Lifecycle ohne Duplikate.

**Abhängigkeiten:** ENG · P0 | GPL-03 · GPL-P03c · Character-Archetype, Possession und Life-Generation-Vertrag schneiden; NEM · P0 | GPL-01 · GPL-P03b · Explizite Life-State-Action-Permissions im lokalen und Match-Pfad prüfen; NEM · P1 | SRV-04 · SRV-P06c · Autoritative Spawn- und Respawn-Validierung erweitern; NEM · P0 | NET-05 · NET-P07b · Match Prediction auf gemeinsame Replay-/ACK-Verträge migrieren

**Quellen (gepinnt):**
- [game/src/GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)
- [game/src/player/PlayerSpawn.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSpawn.cpp)
- [game/src/net/MatchRules.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchRules.cpp)
- [game/src/net/GameAppMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-/Owner-Abnahme. Audit 06.12.2026 · Novacore `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Nemisis `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf` (aus bisherigen Pin-Prüfungen; Engine main ≠ Consumer).

**AUD-Integration (06.12.2026; offen):** Reset/Respawn invalidiert alte World-/Life-Voice-Scopes; UI/Music getrennt behandeln.
Kanonische Audio-Consumer: NEM · P0 | AUD-01 · AUD-P02d · Audio-World-/Life-Reset und alte Voice-Lifetimes kontrollieren (Task 7ed6d641-5b82-550e-86a3-3dbaa6d6e257). Bestehende fachliche Ownership und Status unverändert; dies ist keine zusätzliche harte Voraussetzung für frühere Teilabnahmen.

**Weitere Teilschritte**

- [ ] AUD-Integration: Reset/Respawn invalidiert alte World-/Life-Voice-Scopes; UI/Music getrennt behandeln. <!-- b14e36f3-7079-58d1-aad8-76e5336977f2 -->

`f18c2241-fa3b-5eb1-923e-03302a69d9a4` · `Nemisis` · `gameplay-framework` · `GPL-03` · `aaa-plan`
<!-- Nexus dcdc2a29-0a03-5574-92c5-f067ff89bf67 | 2026-12-06T10:18:02.646Z | 2026-12-06T16:09:41.713Z -->

<a name="nem-63d5e887"></a>

## NEM · P0 | GPL-03 · GPL-P01c · Gemeinsame Gameplay-Systeme aus GameApp und MatchArena extrahieren

**Offen** · Priorität `high` · Stufe 25 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · GPL-P01b · Schmalen GameplayTickContext und gemeinsame System-Ports definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-fa7adce2) · [NEM · GPL-P03d · Lokale Reset- und Match-Respawn-Operationen zusammenführen](#nem-f18c2241) · [NEM · GPL-P04b · Zeitabhängige virtuelle Equipment-Aktionen an gemeinsamen Tick-Vertrag anbinden](#nem-9f077ee5) · [NEM · GPL-P04a · Gültige Nullwerte im virtuellen Action-State ausdrücklich repräsentieren](#nem-8b6b3ff9) · [NEM · MOV-P07b · Gemeinsame Training-/Match-Profile und Compatibility Gate anbinden](MOV.md#nem-7f40aa9a)

**Direkte Folgeaufgaben**  [NEM · GPL-P05d · Training- und Match-Health über gemeinsame Effect-Commit-Verträge führen](#nem-b0c0c598) · [NEM · GPL-P04d · Bestehende Equipment States auf Item Instances migrieren](#nem-142b7552) · [NEM · GPL-P08b · Gemeinsame GPL-Commit-Phasen in Nemisis Match/Training integrieren](#nem-0cdadc6a) · [NEM · GPL-P08e · Dev Range Session als eigenständigen Gameplay Scenario Consumer organisieren](#nem-04cbacf6)

**Bestand / Quellcode:** GameApp::onFixedTick verzweigt vor lokalem Equipment/Damage; MatchArena::simulate und nemisis_match sind funktionierende Baseline.

**Technische Umsetzung:**

- [ ] Pro PR genau eine gemeinsame Verantwortung extrahieren: Initialization, Intent, Action, Effect oder Event. <!-- 3452e049-c882-50af-bf82-266033d94952 -->
- [ ] Dev-Range-Scoring und Presentation nicht in autoritative Simulation übernehmen. <!-- 839f9bc7-6bb5-597d-ab1d-9c93bf3742e3 -->
- [ ] Bestehenden Facility Motor und MatchArena als Consumer behalten. <!-- 0fe69039-0c62-54f0-8521-fe32a27ae52d -->
- [ ] Identische Input-/Definition-/Rule-Profile durch beide State-Adapter laufen lassen. <!-- 38eaa06e-aed9-5ce4-968a-878caa5d0eab -->
- [ ] Abweichende Training-Policies ausdrücklich konfigurieren und Replay-Divergenz berichten. <!-- f985ebf1-5ad3-5292-843a-1f96fd2c8bc2 -->

**Abnahme:** GPL-T01/T30; 1v1-Slice erhalten; gemeinsame Game-Regeln nicht doppelt implementiert.

**Abhängigkeiten:** ENG · P0 | GPL-03 · GPL-P01b · Schmalen GameplayTickContext und gemeinsame System-Ports definieren; NEM · P0 | GPL-03 · GPL-P03d · Lokale Reset- und Match-Respawn-Operationen zusammenführen; NEM · P0 | GPL-01 · GPL-P04b · Zeitabhängige virtuelle Equipment-Aktionen an gemeinsamen Tick-Vertrag anbinden; NEM · P0 | GPL-01 · GPL-P04a · Gültige Nullwerte im virtuellen Action-State ausdrücklich repräsentieren; NEM · P0 | MOV-09 · MOV-P07b · Gemeinsame Training-/Match-Profile und Compatibility Gate anbinden

**Quellen (gepinnt):**
- [game/src/GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)
- [game/src/net/MatchRules.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchRules.cpp)
- [game/src/net/MatchSimulation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchSimulation.cpp)
- [cmake/FacilityMatch.cmake](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/cmake/FacilityMatch.cmake)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-/Owner-Abnahme. Audit 06.12.2026 · Novacore `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Nemisis `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf` (aus bisherigen Pin-Prüfungen; Engine main ≠ Consumer).

**CORE Consumer-Ergänzung · 06.12.2026:** Gemeinsame Gameplay-Systeme über Core Ports und validierte World-/Component Access nutzen, nicht Duelist allein wegen Storage-Wechsel komplett neu schreiben.

**Weitere Teilschritte**

- [ ] Gemeinsame Gameplay-Systeme über Core Ports und validierte World-/Component Access nutzen, nicht Duelist allein wegen Storage-Wechsel komplett neu schreiben. <!-- b0ee3186-5442-57f9-84ea-8166209201c9 -->

`63d5e887-f45f-5f75-837b-8d589d0df7bd` · `Nemisis` · `gameplay-framework` · `GPL-03` · `aaa-plan`
<!-- Nexus 887b89c1-938f-547d-943c-5e5167ac8769 | 2026-12-06T10:18:02.646Z | 2026-12-06T11:26:50.395Z -->

<a name="nem-b0c0c598"></a>

## NEM · P1 | GPL-04 · GPL-P05d · Training- und Match-Health über gemeinsame Effect-Commit-Verträge führen

**Offen** · Priorität `mid` · Stufe 26 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · GPL-P05c · Bounded Gameplay Effects, Lifetime und Stacking implementieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-b4d49799) · [NEM · GPL-P01c · Gemeinsame Gameplay-Systeme aus GameApp und MatchArena extrahieren](#nem-63d5e887) · [NEM · PHY-P03 Consumer · Range/Match auf gemeinsame World Queries migrieren](PHY.md#nem-f82fb27b) · [NEM · Simultaneous Gameplay Resolution als explizite Match-Regel definieren](NET.md#nem-3202f4a6)

**Direkte Folgeaufgaben**  [NEM · GPL-P08b · Gemeinsame GPL-Commit-Phasen in Nemisis Match/Training integrieren](#nem-0cdadc6a) · [NEM · GPL-P08e · Dev Range Session als eigenständigen Gameplay Scenario Consumer organisieren](#nem-04cbacf6)

**Bestand / Quellcode:** DebugTarget und PlayerHealth verwenden getrennte Mutation; Zone-Multiplikation liegt an unterschiedlichen Stellen.

**Technische Umsetzung:**

- [ ] Query Result, Gameplay Validation, Effect Calculation und Commit ausdrücklich trennen. <!-- 00762685-9142-5a2d-8434-d40dcfcebb43 -->
- [ ] Gemeinsame bestätigte Damage-/Health-Semantik unter Beibehaltung vorhandener virtueller Spielregeln anbinden. <!-- a9a86e71-8c90-5b25-beae-5d6188f94cb1 -->
- [ ] Zone-Multiplier genau einmal anwenden, Source/Life und Result ID führen. <!-- 13f8196e-5895-5dbf-b19b-6251d7bee272 -->
- [ ] Training-Regeneration und Target-/Character-Respawn als klar getrennte Mode-Policies erhalten. <!-- e7955993-c492-5064-ae8f-17fe1aacebbb -->
- [ ] Referenz- und Invalid-Request-Tests plus deterministischen Replay-Abgleich ergänzen. <!-- 59ce8332-0c2e-5c7a-a189-91f68c7da7f9 -->

**Abnahme:** GPL-T16/T17/T24; gleiche Regeln liefern gleiche Resultate; PHY/NET bleiben Query Owner.

**Abhängigkeiten:** ENG · P1 | GPL-04 · GPL-P05c · Bounded Gameplay Effects, Lifetime und Stacking implementieren; NEM · P0 | GPL-03 · GPL-P01c · Gemeinsame Gameplay-Systeme aus GameApp und MatchArena extrahieren; NEM · P0 | PHY-09 · PHY-P03 Consumer · Range/Match auf gemeinsame World Queries migrieren; NEM · P0 | NET-10 · Simultaneous Gameplay Resolution als explizite Match-Regel definieren

**Quellen (gepinnt):**
- [game/src/dev/DebugTarget.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/dev/DebugTarget.cpp)
- [game/src/dev/DevTargetRange.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/dev/DevTargetRange.cpp)
- [game/src/player/PlayerHealth.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerHealth.cpp)
- [game/src/net/MatchRules.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchRules.cpp)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-/Owner-Abnahme. Audit 06.12.2026 · Novacore `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Nemisis `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf` (aus bisherigen Pin-Prüfungen; Engine main ≠ Consumer).

`b0c0c598-f3c0-5264-974b-3b3a94472f32` · `Nemisis` · `gameplay-framework` · `GPL-04` · `aaa-plan`
<!-- Nexus 122cdf61-5cc0-5492-8574-ab18d055afdc | 2026-12-06T10:18:02.646Z | 2026-12-06T10:18:02.646Z -->

<a name="nem-87322bb4"></a>

## NEM · P1 | GPL-05 · GPL-P06c · Bestehende Movement-Abilities schrittweise an gemeinsamen GPL-Lifecycle anbinden

**Offen** · Priorität `mid` · Stufe 24 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · GPL-P06a · Allgemeinen Ability Lifecycle mit validierten Activation Results entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-d645a23c) · [ENG · GPL-P06b · Deterministische Action Arbitration und Channel-Policies definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-0f15489b) · [NEM · MOV-P08b · HoloStep als eigene bestätigte Movement Ability extrahieren](MOV.md#nem-e3422e53) · [NEM · MOV-P08c · Slide, Rampen-Gravity, Carving und Exit Policies modularisieren](MOV.md#nem-a85f25a0) · [NEM · Dash Ability Duration, Richtung, Impuls und Ground/Air-Policy finalisieren](MOV.md#nem-815664c6) · [NEM · MOV-P08d · Wallrun Contact Frame, Continuity und Wall Jump Policy](MOV.md#nem-d06cc21a) · [ENG · Typisierte Traversal Candidates, Motion Curves und sichere Entry/Exit Contracts entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/MOV.md#eng-4df24cd6)

**Direkte Folgeaufgaben**  [NEM · GPL-P08b · Gemeinsame GPL-Commit-Phasen in Nemisis Match/Training integrieren](#nem-0cdadc6a) · [STU · GPL-P10b · Ability Designer mit Conditions, Timing und Action Diagnostics integrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/GPL.md#stu-ca8f764d) · [NEM · AUD-P07c · Movement-Abilities und kontinuierliche Surface Loops konsumieren](AUD.md#nem-39d645e1)

**Bestand / Quellcode:** MOV-P08b/HoloStep, Dash, Slide, Wallrun und Traversal bleiben kanonische Implementierungen.

**Technische Umsetzung:**

- [ ] Eine bereits vorhandene Ability als vertikalen Integrationstest auswählen. <!-- c67948a9-2564-5293-ada8-96182605c343 -->
- [ ] GPL übernimmt ausschließlich Activation/Cost/Cancel/Event, MOV weiterhin tatsächliche Bewegungsoperation. <!-- 2a6c4a29-0943-5ee2-acae-25152481dd4b -->
- [ ] Bestehende Support-/Collision- und State-Transition-Policies nicht ändern. <!-- 8bc47be9-d8f8-5cc7-846c-67b450e14f02 -->
- [ ] Doppelte Timer und Cues schrittweise auf gemeinsamen Vertrag zurückführen. <!-- 8b5d7efc-4848-5a66-be1b-0e31b24a92d1 -->
- [ ] Movement Replays, Prediction und Ability Chains vor/nach Migration vergleichen. <!-- e79a1efa-acb1-5f0c-acd2-dcbc2cee212f -->

**Abnahme:** GPL-T18/T19/T20; MOV-Regression und Owner Feel-Gate erhalten.

**Abhängigkeiten:** ENG · P1 | GPL-05 · GPL-P06a · Allgemeinen Ability Lifecycle mit validierten Activation Results entwickeln; ENG · P1 | GPL-05 · GPL-P06b · Deterministische Action Arbitration und Channel-Policies definieren; NEM · P1 | MOV-04 · MOV-P08b · HoloStep als eigene bestätigte Movement Ability extrahieren; NEM · P1 | MOV-05 · MOV-P08c · Slide, Rampen-Gravity, Carving und Exit Policies modularisieren; NEM · P0 | MOV-05 · Dash Ability Duration, Richtung, Impuls und Ground/Air-Policy finalisieren; NEM · P1 | MOV-05 · MOV-P08d · Wallrun Contact Frame, Continuity und Wall Jump Policy; ENG · P1 | MOV-06 · Typisierte Traversal Candidates, Motion Curves und sichere Entry/Exit Contracts entwickeln

**Quellen (gepinnt):**
- [game/include/nemisis/movement/MovementSystem.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/movement/MovementSystem.hpp)
- [game/include/nemisis/movement/MovementTech.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/movement/MovementTech.hpp)
- [game/src/movement/MovementSystem.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/movement/MovementSystem.cpp)
- [game/src/movement/FacilityMotor.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/movement/FacilityMotor.cpp)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-/Owner-Abnahme. Audit 06.12.2026 · Novacore `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Nemisis `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf` (aus bisherigen Pin-Prüfungen; Engine main ≠ Consumer).

**AUD-Integration (06.12.2026; offen):** Vorhandene Movement-Ability Cues als AUD-Consumer des gemeinsamen Lifecycle erhalten.
Kanonische Audio-Consumer: NEM · P1 | AUD-07 · AUD-P07c · Movement-Abilities und kontinuierliche Surface Loops konsumieren (Task 39d645e1-f83b-5a1d-976b-17917267b75b). Bestehende fachliche Ownership und Status unverändert; dies ist keine zusätzliche harte Voraussetzung für frühere Teilabnahmen.

**Weitere Teilschritte**

- [ ] AUD-Integration: Vorhandene Movement-Ability Cues als AUD-Consumer des gemeinsamen Lifecycle erhalten. <!-- c48e8139-626b-5ffe-95e8-a08830fc0b8c -->

`87322bb4-c3c0-525a-bc16-aeb278a93e9a` · `Nemisis` · `gameplay-framework` · `GPL-05` · `aaa-plan`
<!-- Nexus 78418e80-0b25-5aa8-beb1-eb4247e41c7a | 2026-12-06T10:18:02.646Z | 2026-12-06T16:09:41.713Z -->

<a name="nem-142b7552"></a>

## NEM · P0 | GPL-06 · GPL-P04d · Bestehende Equipment States auf Item Instances migrieren

**Offen** · Priorität `high` · Stufe 26 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · GPL-P04c · Individuelle Item Instance IDs und Ownership-State definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-e84dfc0f) · [ENG · GPL-P07a · Slot-basiertes Inventory und atomare Transfers entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-742dcdfb) · [NEM · GPL-P04b · Zeitabhängige virtuelle Equipment-Aktionen an gemeinsamen Tick-Vertrag anbinden](#nem-9f077ee5) · [NEM · GPL-P01c · Gemeinsame Gameplay-Systeme aus GameApp und MatchArena extrahieren](#nem-63d5e887)

**Direkte Folgeaufgaben**  [NEM · GPL-P07d · Gemeinsame Equipment View Models für Menü, HUD und Presentation bereitstellen](#nem-a793ab41) · [NEM · GPL-P07f · Training Station und konsumierbare Item-Pickup als gemeinsame Consumer pilotieren](#nem-67068320) · [NEM · GPL-P09c · GPL-States und Events in vorhandene Prediction/Reconciliation integrieren](#nem-b1abe8d7)

**Bestand / Quellcode:** Training nutzt equipWeapon/Vector; MatchArena tauscht zwei feste states. Holster-Pause und per-item Ressourcen sind bestehende Testverträge.

**Technische Umsetzung:**

- [ ] Aktiven und abgelegten State in gültige Instance-/Slot-Referenzen überführen. <!-- e678aa46-78cd-50f6-822c-93b233751660 -->
- [ ] Bestehende Switching-, Reload- und Holster-Pause-Semantik als Default sichern. <!-- 6346dbe1-33df-548b-b19b-bd61d4879499 -->
- [ ] Ressourcen- und Action-Permissions pro Mode explizit halten; keine neue Reserve-Mechanik ohne Freigabe. <!-- 2fcab040-1f2f-59f6-b361-7a65bef7c66e -->
- [ ] Training und Match über gemeinsame Operationen, unterschiedliche erlaubte Loadouts konfigurieren. <!-- 4cddbe73-18fa-5cac-bb48-01d7f6b14f6f -->
- [ ] Identische Item Definitions, Switch/Respawn, unterbrochene Actions und Replay testen. <!-- 8ff8e53a-5439-596d-843c-0ce35488d226 -->

**Abnahme:** GPL-T09/T11/T12/T15; bestehende akzeptierte virtuelle Spielregeln bleiben erhalten.

**Abhängigkeiten:** ENG · P0 | GPL-06 · GPL-P04c · Individuelle Item Instance IDs und Ownership-State definieren; ENG · P1 | GPL-06 · GPL-P07a · Slot-basiertes Inventory und atomare Transfers entwickeln; NEM · P0 | GPL-01 · GPL-P04b · Zeitabhängige virtuelle Equipment-Aktionen an gemeinsamen Tick-Vertrag anbinden; NEM · P0 | GPL-03 · GPL-P01c · Gemeinsame Gameplay-Systeme aus GameApp und MatchArena extrahieren

**Quellen (gepinnt):**
- [game/src/weapons/WeaponSimulation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/weapons/WeaponSimulation.cpp)
- [game/src/net/MatchRules.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchRules.cpp)
- [tests/weapon_simulation_tests.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/weapon_simulation_tests.cpp)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-/Owner-Abnahme. Audit 06.12.2026 · Novacore `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Nemisis `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf` (aus bisherigen Pin-Prüfungen; Engine main ≠ Consumer).

`142b7552-6b60-545a-ac14-71998f61a441` · `Nemisis` · `gameplay-framework` · `GPL-06` · `aaa-plan`
<!-- Nexus b1fb22a4-f08e-537b-8ea8-eba93722a4bf | 2026-12-06T10:18:02.646Z | 2026-12-06T10:18:02.646Z -->

<a name="nem-eef8667a"></a>

## NEM · P1 | GPL-06 · GPL-P07c · Mobility Modifier über vereinbarten MOV-Attributvertrag entscheiden

**Offen** · Priorität `mid` · Stufe 21 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · GPL-P07b · Attachment Compatibility und revisionsbasierte Effective Definition kompilieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-194c07da) · [ENG · Generisches Movement Framework auf PHY Desired Motion / Resolved Collision aufbauen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/MOV.md#eng-d1d900a6) · [ENG · MOV-P07a · Versioniertes, validiertes Movement Profile Asset definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/MOV.md#eng-baf0d5d9)

**Bestand / Quellcode:** AttachmentBuildSummary berechnet mobilityModifier; produktiver Movement-Consumer wurde im Audit nicht gefunden.

**Technische Umsetzung:**

- [ ] Berechneten und tatsächlich konsumierten Modifier im Trace gegenüberstellen. <!-- d6fddd46-e1ee-500f-9ab2-30a3729ea441 -->
- [ ] Owner entscheidet, ob Mobility im aktuellen Mode wirksam sein soll. <!-- 9022bffd-ce3c-599d-92a3-ed5f4a7e9fd3 -->
- [ ] Falls freigegeben, nur validierten MOV Profile Modifier konsumieren. <!-- d5b8430c-f1e4-551f-a71d-1a593ecc2dd6 -->
- [ ] Nicht unterstützte Modifier in UI/Studio klar kennzeichnen statt still versprechen. <!-- 828831f2-c33b-530a-b652-194fb835b5ca -->
- [ ] Training/Match mit identischer Policy und festen Movement-Replays vergleichen. <!-- bebf9691-a0dd-530e-aa01-814e59372ba4 -->

**Abnahme:** GPL-T01/T08/T20; keine heimliche Änderung des Movement Feel.

**Abhängigkeiten:** ENG · P1 | GPL-06 · GPL-P07b · Attachment Compatibility und revisionsbasierte Effective Definition kompilieren; ENG · P0 | MOV-02 · Generisches Movement Framework auf PHY Desired Motion / Resolved Collision aufbauen; ENG · P0 | MOV-09 · MOV-P07a · Versioniertes, validiertes Movement Profile Asset definieren

**Quellen (gepinnt):**
- [game/src/weapons/WeaponAttachments.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/weapons/WeaponAttachments.cpp)
- [game/src/GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)
- [game/include/nemisis/movement/MovementSystem.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/movement/MovementSystem.hpp)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-/Owner-Abnahme. Audit 06.12.2026 · Novacore `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Nemisis `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf` (aus bisherigen Pin-Prüfungen; Engine main ≠ Consumer).

`eef8667a-ee49-5c6a-91c8-25fdc5bfa86e` · `Nemisis` · `gameplay-framework` · `GPL-06` · `aaa-plan`
<!-- Nexus 02e8af20-a3d7-5ddb-811f-4f0d11aeedd2 | 2026-12-06T10:18:02.646Z | 2026-12-06T10:18:02.646Z -->

<a name="nem-a793ab41"></a>

## NEM · P1 | GPL-06 · GPL-P07d · Gemeinsame Equipment View Models für Menü, HUD und Presentation bereitstellen

**Offen** · Priorität `mid` · Stufe 27 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · GPL-P07b · Attachment Compatibility und revisionsbasierte Effective Definition kompilieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-194c07da) · [NEM · GPL-P04d · Bestehende Equipment States auf Item Instances migrieren](#nem-142b7552) · [NEM · HUD & Match-Replikation vergleichen](BASE.md#nem-bf5967c0) · [NEM · ANM-P07c · Pose Library und gemeinsame Equipment Action Timeline integrieren](ANM.md#nem-ecea89c4)

**Direkte Folgeaufgaben**  [STU · GPL-P10c · Inventory- und Equipment-Kompatibilitäts-Inspector entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/GPL.md#stu-470800c5) · [NEM · GPL-P01e · Nemisis Gameplay Production Acceptance mit 1v1 und 6v6 abnehmen](#nem-a0306746) · [NEM · AUD-P07d · Equipment- und Action-Audio an gemeinsame ANM-/GPL-Timeline anbinden](AUD.md#nem-a1fe0df9)

**Bestand / Quellcode:** Match HUD liest lokale weapons_ Registry, während MatchArena feste Prototype-Definitions hält; Training hat Effective Build Summary.

**Technische Umsetzung:**

- [ ] Definition Revision, Item Instance, Action Progress und bestätigte/ vorhergesagte Werte explizit führen. <!-- d00bbf02-ad5a-542d-b53f-d6943c70180e -->
- [ ] Menu-Preview von autoritativem Match View Model trennen. <!-- 0c735828-9abb-5d33-9457-52647c7a6719 -->
- [ ] Configured/Effective/Simulated-Kennzahlen und nicht unterstützte Felder kennzeichnen. <!-- 059c3060-f354-5ef6-b1a0-aa2635175fb7 -->
- [ ] ANM Action Timeline und Audio aus gemeinsamen Event-Identitäten versorgen. <!-- 957a361c-6feb-54a0-84be-d25254f01357 -->
- [ ] Hot Reload, Prediction Correction, Wechsel und Match-HUD-Parität prüfen. <!-- 21170886-227b-5ac5-a124-6609ffd50540 -->

**Abnahme:** GPL-T08/T25/T26; UI zeigt State/Definition desselben gültigen Profils.

**Abhängigkeiten:** ENG · P1 | GPL-06 · GPL-P07b · Attachment Compatibility und revisionsbasierte Effective Definition kompilieren; NEM · P0 | GPL-06 · GPL-P04d · Bestehende Equipment States auf Item Instances migrieren; NEM · P1 | HUD & Match-Replikation vergleichen; NEM · P1 | ANM-07 · ANM-P07c · Pose Library und gemeinsame Equipment Action Timeline integrieren

**Quellen (gepinnt):**
- [game/src/net/GameAppMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp)
- [game/src/GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)
- [game/src/ui/GameMenu.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/ui/GameMenu.cpp)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-/Owner-Abnahme. Audit 06.12.2026 · Novacore `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Nemisis `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf` (aus bisherigen Pin-Prüfungen; Engine main ≠ Consumer).

**AUD-Integration (06.12.2026; offen):** Bestätigte Action-/Presentation-Infos für Audio und UI aus derselben Definition beziehen.
Kanonische Audio-Consumer: NEM · P1 | AUD-07 · AUD-P07d · Equipment- und Action-Audio an gemeinsame ANM-/GPL-Timeline anbinden (Task a1fe0df9-17f8-5bc6-9340-a1ef28034661). Bestehende fachliche Ownership und Status unverändert; dies ist keine zusätzliche harte Voraussetzung für frühere Teilabnahmen.

**Weitere Teilschritte**

- [ ] AUD-Integration: Bestätigte Action-/Presentation-Infos für Audio und UI aus derselben Definition beziehen. <!-- 690c024e-0ffe-555a-9ef1-afe27ba99cd1 -->

`a793ab41-f117-545f-a0c6-c1082c23ab68` · `Nemisis` · `gameplay-framework` · `GPL-06` · `aaa-plan`
<!-- Nexus 7ff6c7c0-faed-5e24-b9d0-9778ccbf478d | 2026-12-06T10:18:02.646Z | 2026-12-06T16:09:41.713Z -->

<a name="nem-67068320"></a>

## NEM · P1 | GPL-07 · GPL-P07f · Training Station und konsumierbare Item-Pickup als gemeinsame Consumer pilotieren

**Offen** · Priorität `mid` · Stufe 27 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · GPL-P07e · Generische Interaction Definitions, Candidate- und Commit-Vertrag entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-5f36529c) · [NEM · GPL-P04d · Bestehende Equipment States auf Item Instances migrieren](#nem-142b7552)

**Direkte Folgeaufgaben**  [NEM · GPL-P08b · Gemeinsame GPL-Commit-Phasen in Nemisis Match/Training integrieren](#nem-0cdadc6a) · [STU · GPL-P10d · Interaction- und Scenario-Authoring in World/Diagnostics integrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/GPL.md#stu-63211079) · [NEM · WLD-P09e · Authored Gameplay Entities im Training und Match tatsächlich konsumieren](WLD.md#nem-0304167f)

**Bestand / Quellcode:** Vier statische Pickup-Einträge; Auswahl horizontal; keine allgemeine Item-Übertragung. AuthoredWorld lehnt andere Marker als spawn ab.

**Technische Umsetzung:**

- [ ] Bestehende Auswahlstation explizit als nichtverbrauchenden Training-Consumer erhalten. <!-- b70cd7af-3272-5d5a-af08-077d1351f6be -->
- [ ] Eine generische konsumierbare Item-Instance mit getrenntem Lifecycle als Test-Fixture erstellen. <!-- e3c6c94a-e72b-5493-b577-c2aec5bb4166 -->
- [ ] Reichweite, Höhen-/Sichtvertrag und Ownership mit PHY/GPL validieren. <!-- 05ed385e-6224-576f-bdfe-483c57904a1e -->
- [ ] Konkurrenz um dieselbe Instance und Fehler/Reset behandeln. <!-- 3a76fbc6-8a72-5179-9e1c-1f69d86bda91 -->
- [ ] Authoring-Roundtrip und identische lokale/autoritative Interaction-Policy testen. <!-- 2b9c6758-8cc8-51fa-bbbb-550d061edaee -->

**Abnahme:** GPL-T21/T22/T28; Station und echter Transfer sind unterscheidbar.

**Abhängigkeiten:** ENG · P1 | GPL-07 · GPL-P07e · Generische Interaction Definitions, Candidate- und Commit-Vertrag entwickeln; NEM · P0 | GPL-06 · GPL-P04d · Bestehende Equipment States auf Item Instances migrieren

**Quellen (gepinnt):**
- [game/src/GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)
- [game/src/world/AuthoredWorld.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/world/AuthoredWorld.cpp)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-/Owner-Abnahme. Audit 06.12.2026 · Novacore `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Nemisis `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf` (aus bisherigen Pin-Prüfungen; Engine main ≠ Consumer).

`67068320-c58c-5274-a85c-9c8afb8d59e7` · `Nemisis` · `gameplay-framework` · `GPL-07` · `aaa-plan`
<!-- Nexus cb818431-01c2-5806-bf5d-fb99042dae97 | 2026-12-06T10:18:02.646Z | 2026-12-06T10:18:02.646Z -->

<a name="nem-0cdadc6a"></a>

## NEM · P1 | GPL-08 · GPL-P08b · Gemeinsame GPL-Commit-Phasen in Nemisis Match/Training integrieren

**Offen** · Priorität `mid` · Stufe 28 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · GPL-P08a · Typisierte Gameplay Result Events und immutable Commit Batches definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-d1c73144) · [NEM · GPL-P01c · Gemeinsame Gameplay-Systeme aus GameApp und MatchArena extrahieren](#nem-63d5e887) · [NEM · GPL-P05d · Training- und Match-Health über gemeinsame Effect-Commit-Verträge führen](#nem-b0c0c598) · [NEM · GPL-P07f · Training Station und konsumierbare Item-Pickup als gemeinsame Consumer pilotieren](#nem-67068320) · [NEM · GPL-P06c · Bestehende Movement-Abilities schrittweise an gemeinsamen GPL-Lifecycle anbinden](#nem-87322bb4) · [NEM · Simultaneous Gameplay Resolution als explizite Match-Regel definieren](NET.md#nem-3202f4a6) · [NEM · SRV-P06b · Nemisis advanceMatch an einen deterministischen Tick-Systemgraph anbinden](SRV.md#nem-b86f2ba5)

**Direkte Folgeaufgaben**  [NEM · GPL-P08d · Tatsächliche Match-Mode-Config und unterstützte Regeln vereinheitlichen](#nem-cef3ed19) · [NEM · GPL-P09c · GPL-States und Events in vorhandene Prediction/Reconciliation integrieren](#nem-b1abe8d7) · [NEM · GPL-P08f · Objective- und Control-Verträge als späteren Research-Pilot evaluieren](#nem-e0abd7ad)

**Bestand / Quellcode:** advanceMatch sammelt Queries, zeichnet History auf, löst Ergebnisse sequenziell auf; NET-P10 besitzt Simultaneous Policy.

**Technische Umsetzung:**

- [ ] SRV Tick-Systemgraph und NET Simultaneous Resolution konsumieren. <!-- bd0fd0ec-8189-5791-9a08-57c3883a1585 -->
- [ ] Evaluation Context, deterministische Konfliktauflösung und commit phase für Effects/Transfers/Score vereinbaren. <!-- e4b7eca6-f18b-5b71-9ff2-46da3d389cb4 -->
- [ ] Ergebnisreihenfolge, Tie-Breaks, Life/Owner und Match-Endzustand als Policy testen. <!-- 3545a857-f2dc-5657-95df-3e729b14ecbc -->
- [ ] Training-, PrivateMatch- und Hosted-Adapter an gemeinsame Operationen anbinden. <!-- 03d37017-f36d-59b2-a9c3-a46fe2ef8d94 -->
- [ ] Verarbeitete Events, Ablehnungsgründe und State Hashes reproduzierbar protokollieren. <!-- 144f1370-5b26-5aba-a49c-55d5df8290e7 -->

**Abnahme:** GPL-T01/T22/T24/T30; keine unbeabsichtigte Container-Iterationsabhängigkeit.

**Abhängigkeiten:** ENG · P1 | GPL-08 · GPL-P08a · Typisierte Gameplay Result Events und immutable Commit Batches definieren; NEM · P0 | GPL-03 · GPL-P01c · Gemeinsame Gameplay-Systeme aus GameApp und MatchArena extrahieren; NEM · P1 | GPL-04 · GPL-P05d · Training- und Match-Health über gemeinsame Effect-Commit-Verträge führen; NEM · P1 | GPL-07 · GPL-P07f · Training Station und konsumierbare Item-Pickup als gemeinsame Consumer pilotieren; NEM · P1 | GPL-05 · GPL-P06c · Bestehende Movement-Abilities schrittweise an gemeinsamen GPL-Lifecycle anbinden; NEM · P0 | NET-10 · Simultaneous Gameplay Resolution als explizite Match-Regel definieren; NEM · P0 | SRV-03 · SRV-P06b · Nemisis advanceMatch an einen deterministischen Tick-Systemgraph anbinden

**Quellen (gepinnt):**
- [game/src/net/MatchSimulation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchSimulation.cpp)
- [game/src/net/MatchRules.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchRules.cpp)
- [game/src/GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-/Owner-Abnahme. Audit 06.12.2026 · Novacore `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Nemisis `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf` (aus bisherigen Pin-Prüfungen; Engine main ≠ Consumer).

`0cdadc6a-547c-56c2-93d9-00efd4fcb35f` · `Nemisis` · `gameplay-framework` · `GPL-08` · `aaa-plan`
<!-- Nexus 68b12b9c-ad87-5805-aec9-5e4016c296ea | 2026-12-06T10:18:02.646Z | 2026-12-06T10:18:02.646Z -->

<a name="nem-cef3ed19"></a>

## NEM · P1 | GPL-08 · GPL-P08d · Tatsächliche Match-Mode-Config und unterstützte Regeln vereinheitlichen

**Offen** · Priorität `mid` · Stufe 29 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · GPL-P08c · Game Mode Interface und explizite Team Identity schneiden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-3b417de8) · [NEM · GPL-P08b · Gemeinsame GPL-Commit-Phasen in Nemisis Match/Training integrieren](#nem-0cdadc6a) · [NEM · Match Compatibility Manifest und Ready-/Lifecycle-Integration](NET.md#nem-5f802b07)

**Direkte Folgeaufgaben**  [NEM · GPL-P08f · Objective- und Control-Verträge als späteren Research-Pilot evaluieren](#nem-e0abd7ad) · [NEM · GPL-P01e · Nemisis Gameplay Production Acceptance mit 1v1 und 6v6 abnehmen](#nem-a0306746)

**Bestand / Quellcode:** tdm_control.json enthält TDM und Control; applyLoadedConfigs konsumiert modes nicht; MatchMode nur Duel/TDM.

**Technische Umsetzung:**

- [ ] Mode-Schema mit tatsächlicher Capability-Matrix verbinden. <!-- dcb34de1-48ed-524e-bc8f-dad8c348d38c -->
- [ ] Duel/TDM über validierte Definitionen laden und bisherige Default-/CLI-Policies erhalten. <!-- 6772bb3b-91ae-59de-8344-cc361fad2262 -->
- [ ] Nicht implementierten Control-Modus als geplant ausweisen, nicht zur Auswahl freigeben. <!-- de9e6d5b-5745-5db8-8b29-d29094446fb4 -->
- [ ] Team- und Result-Policy mit SRV/NET testen. <!-- c8f699cb-8db7-5262-83ca-57f0edde80c6 -->
- [ ] Config mismatch, unsupported mode, roster, timer und outcome regression prüfen. <!-- c59e4bae-3db9-5283-ad31-6e0e50f24431 -->

**Abnahme:** GPL-T23/T26; Config-Felder entsprechen tatsächlichem Runtime-Support.

**Abhängigkeiten:** ENG · P1 | GPL-08 · GPL-P08c · Game Mode Interface und explizite Team Identity schneiden; NEM · P1 | GPL-08 · GPL-P08b · Gemeinsame GPL-Commit-Phasen in Nemisis Match/Training integrieren; NEM · P0 | NET-03 · Match Compatibility Manifest und Ready-/Lifecycle-Integration

**Quellen (gepinnt):**
- [configs/game_modes/tdm_control.json](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/configs/game_modes/tdm_control.json)
- [game/src/GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)
- [game/include/nemisis/net/MatchRules.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/net/MatchRules.hpp)
- [game/src/net/FacilityMatchCodec.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatchCodec.cpp)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-/Owner-Abnahme. Audit 06.12.2026 · Novacore `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Nemisis `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf` (aus bisherigen Pin-Prüfungen; Engine main ≠ Consumer).

`cef3ed19-5315-5f6e-97fa-351aec946b8b` · `Nemisis` · `gameplay-framework` · `GPL-08` · `aaa-plan`
<!-- Nexus 032fa02f-e8f6-52a8-8683-54722e145d09 | 2026-12-06T10:18:02.646Z | 2026-12-06T10:18:02.646Z -->

<a name="nem-04cbacf6"></a>

## NEM · P1 | GPL-08 · GPL-P08e · Dev Range Session als eigenständigen Gameplay Scenario Consumer organisieren

**Offen** · Priorität `mid` · Stufe 27 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [NEM · GPL-P01c · Gemeinsame Gameplay-Systeme aus GameApp und MatchArena extrahieren](#nem-63d5e887) · [NEM · GPL-P05d · Training- und Match-Health über gemeinsame Effect-Commit-Verträge führen](#nem-b0c0c598) · [ENG · GPL-P08a · Typisierte Gameplay Result Events und immutable Commit Batches definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-d1c73144) · [STU · MOV-P10b · Movement Laboratory, Replay Timeline und Profile A/B in Diagnostics](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/MOV.md#stu-cbbad4f3)

**Direkte Folgeaufgaben**  [STU · GPL-P10d · Interaction- und Scenario-Authoring in World/Diagnostics integrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/GPL.md#stu-63211079) · [NEM · GPL-P01e · Nemisis Gameplay Production Acceptance mit 1v1 und 6v6 abnehmen](#nem-a0306746)

**Bestand / Quellcode:** DevRangeSession enthält Drill-/Lane-Scores, Regeneration, Target Pressure, Reset und MovementLab; Recovery fordert Match unabhängig von Dev Range.

**Technische Umsetzung:**

- [ ] Training Scenario Definition für Start, Participants, Rules, Events, Score und Reset schneiden. <!-- c4c28e85-770a-52f6-8ea2-fddb404ee2f6 -->
- [ ] Bestehende Drill-Varianten und Movement-Lab-Regression als Consumer erhalten. <!-- c281dfe5-e186-5274-8dd9-a1eca921a233 -->
- [ ] Health Effects und Query-Verträge wiederverwenden, Training Pressure/Score lokal halten. <!-- 960f6793-e4ca-5e20-a98d-562835fae7d9 -->
- [ ] Feedback Labels aus bestätigten Resultaten ableiten, etwa Health vs Armor ohne neue Ressource zu behaupten. <!-- b89d3496-5380-5197-ab82-d0f8489c5447 -->
- [ ] Mode-Wechsel, Drill Reset, Score/Best und Match ohne Training-Abhängigkeit testen. <!-- f6e2d7a8-7231-52a8-9082-f684d9d91a0e -->

**Abnahme:** GPL-T01/T15/T25/T30; kein Verlust bestehender Practice-Funktionen.

**Abhängigkeiten:** NEM · P0 | GPL-03 · GPL-P01c · Gemeinsame Gameplay-Systeme aus GameApp und MatchArena extrahieren; NEM · P1 | GPL-04 · GPL-P05d · Training- und Match-Health über gemeinsame Effect-Commit-Verträge führen; ENG · P1 | GPL-08 · GPL-P08a · Typisierte Gameplay Result Events und immutable Commit Batches definieren; STU · P1 | MOV-10 · MOV-P10b · Movement Laboratory, Replay Timeline und Profile A/B in Diagnostics

**Quellen (gepinnt):**
- [game/src/dev/DevRangeSession.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/dev/DevRangeSession.cpp)
- [game/include/nemisis/dev/DevRangeSession.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/dev/DevRangeSession.hpp)
- [game/src/dev/DevTargetRange.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/dev/DevTargetRange.cpp)
- [docs/recovery/ROADMAP.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/ROADMAP.md)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-/Owner-Abnahme. Audit 06.12.2026 · Novacore `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Nemisis `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf` (aus bisherigen Pin-Prüfungen; Engine main ≠ Consumer).

`04cbacf6-589c-5cca-ba28-c4bd07845635` · `Nemisis` · `gameplay-framework` · `GPL-08` · `aaa-plan`
<!-- Nexus b40c1cfd-aa17-5a0b-9891-eff3e80d5fff | 2026-12-06T10:18:02.646Z | 2026-12-06T10:18:02.646Z -->

<a name="nem-ae86e681"></a>

## NEM · P0 | GPL-09 · GPL-P09a · GPL Definition Closure in vorhandenes Match Compatibility Manifest integrieren

**Offen** · Priorität `high` · Stufe 22 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · GPL-P02d · Typisierte Gameplay Definition Schemas und AST-Handles definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-edcdf338) · [ENG · GPL-P07b · Attachment Compatibility und revisionsbasierte Effective Definition kompilieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-194c07da) · [NEM · Match Compatibility Manifest und Ready-/Lifecycle-Integration](NET.md#nem-5f802b07) · [NEM · SRV-P05c · Expliziten Server Package Root und Gameplay-Manifest-Consumer anbinden](SRV.md#nem-1efc27fe) · [NEM · MOV-P07b · Gemeinsame Training-/Match-Profile und Compatibility Gate anbinden](MOV.md#nem-7f40aa9a)

**Direkte Folgeaufgaben**  [NEM · GPL-P09c · GPL-States und Events in vorhandene Prediction/Reconciliation integrieren](#nem-b1abe8d7)

**Bestand / Quellcode:** MatchArena nutzt C++-Defaults, lokaler Pfad JSON und Attachments. AST/NET/SRV Manifest ist schon geplant.

**Technische Umsetzung:**

- [ ] Character, Item, Ability, Effect und Mode Definition Revisions kanonisch referenzieren. <!-- 22bdd94a-76ad-5311-8d04-a994a47dc21d -->
- [ ] Gemeinsame AST Package Closure und NET Compatibility Gate konsumieren. <!-- 3619638d-c4fc-53d5-b9f4-cdee7c1bd688 -->
- [ ] Gleiche Profile für Training/Match nur bei gleicher beabsichtigter Policy wählen. <!-- d9714cf4-91ce-5cf6-988f-eeb92eaa951e -->
- [ ] Competitive Match-Revision einfrieren; UI-/Input-Settings getrennt halten. <!-- c6e6689e-3d55-5e2f-b3d6-0f12e8c41e1f -->
- [ ] Mismatched config, missing asset, clean Headless Package und Pin-Wechsel prüfen. <!-- 131e1f54-d32b-585d-8830-7f2545e36459 -->

**Abnahme:** GPL-T26; Game-Pin und tatsächliche Gameplay Closure vor Ready kompatibel.

**Abhängigkeiten:** ENG · P0 | GPL-02 · GPL-P02d · Typisierte Gameplay Definition Schemas und AST-Handles definieren; ENG · P1 | GPL-06 · GPL-P07b · Attachment Compatibility und revisionsbasierte Effective Definition kompilieren; NEM · P0 | NET-03 · Match Compatibility Manifest und Ready-/Lifecycle-Integration; NEM · P0 | SRV-06 · SRV-P05c · Expliziten Server Package Root und Gameplay-Manifest-Consumer anbinden; NEM · P0 | MOV-09 · MOV-P07b · Gemeinsame Training-/Match-Profile und Compatibility Gate anbinden

**Quellen (gepinnt):**
- [game/src/net/MatchRules.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchRules.cpp)
- [game/src/weapons/WeaponSystem.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/weapons/WeaponSystem.cpp)
- [game/src/GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)
- [cmake/FacilityMatch.cmake](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/cmake/FacilityMatch.cmake)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-/Owner-Abnahme. Audit 06.12.2026 · Novacore `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Nemisis `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf` (aus bisherigen Pin-Prüfungen; Engine main ≠ Consumer).

`ae86e681-a1c0-519e-be82-b2d20ab79258` · `Nemisis` · `gameplay-framework` · `GPL-09` · `aaa-plan`
<!-- Nexus c577b163-6fe6-5e8f-bfb9-1accd2defc90 | 2026-12-06T10:18:02.646Z | 2026-12-06T10:18:02.646Z -->

<a name="nem-b1abe8d7"></a>

## NEM · P1 | GPL-09 · GPL-P09c · GPL-States und Events in vorhandene Prediction/Reconciliation integrieren

**Offen** · Priorität `mid` · Stufe 29 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · GPL-P09b · Gameplay Component Schemas auf gemeinsamer NET Registry definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-af20ce34) · [NEM · GPL-P09a · GPL Definition Closure in vorhandenes Match Compatibility Manifest integrieren](#nem-ae86e681) · [NEM · GPL-P04d · Bestehende Equipment States auf Item Instances migrieren](#nem-142b7552) · [NEM · GPL-P08b · Gemeinsame GPL-Commit-Phasen in Nemisis Match/Training integrieren](#nem-0cdadc6a) · [NEM · Kanonischen Movement State und vollständige Prediction Serialization migrieren](MOV.md#nem-9b0d04d7) · [NEM · NET-P07b · Match Prediction auf gemeinsame Replay-/ACK-Verträge migrieren](NET.md#nem-5043cff8) · [NEM · Autoritative Gameplay Event IDs und Prediction-/Feedback-Dedup integrieren](NET.md#nem-281b54ec) · [NEM · NET-P08c · Nemisis Match-Snapshots auf generische Replication migrieren](NET.md#nem-8c24caf5)

**Direkte Folgeaufgaben**  [NEM · GPL-P01e · Nemisis Gameplay Production Acceptance mit 1v1 und 6v6 abnehmen](#nem-a0306746) · [NEM · AUD-P02c · Match-Audio von Counter-Differenzen auf tatsächliche neue Presentation-Events umstellen](AUD.md#nem-3c13ef57) · [NEM · AUD-P07d · Equipment- und Action-Audio an gemeinsame ANM-/GPL-Timeline anbinden](AUD.md#nem-a1fe0df9) · [NEM · AUD-P09e · Remote Audio Events in vorhandene NET-/GPL-Presentation-Verträge integrieren](AUD.md#nem-435c104c)

**Bestand / Quellcode:** Matchclient verwendet aktives Replay; lokale Diagnose ist separat. WeaponRuntimeState/holstered werden bereits serialisiert.

**Technische Umsetzung:**

- [ ] Neue Gameplay-Felder in gemeinsame NET State Schema und State Hash aufnehmen. <!-- b7352d18-9917-522f-a278-038c6c740206 -->
- [ ] Accepted/Skipped Command ACK, Reconciliation und Event Dedup unverändert konsumieren. <!-- 8a27dc66-60c9-5408-a597-f18363d4f619 -->
- [ ] Predicted, confirmed, corrected und cancelled Action-Events korrekt zuordnen. <!-- 52bf0a2b-b522-51f5-80d4-52078f955343 -->
- [ ] Replay mit Life-/Item-Wechsel, Effects, Cooldowns und abgelehnter Interaction prüfen. <!-- a3652ade-f3cb-5144-85ac-a18cb422bebe -->
- [ ] Remote/Owner-Privacy, Bandbreite und Snapshot-Compatibility als NET Gates dokumentieren. <!-- a099f4f7-7b90-534d-9611-71f7764f9750 -->

**Abnahme:** GPL-T25/T26/T27/T30; keine doppelte Mutation/Feedback bei Replay.

**Abhängigkeiten:** ENG · P1 | GPL-09 · GPL-P09b · Gameplay Component Schemas auf gemeinsamer NET Registry definieren; NEM · P0 | GPL-09 · GPL-P09a · GPL Definition Closure in vorhandenes Match Compatibility Manifest integrieren; NEM · P0 | GPL-06 · GPL-P04d · Bestehende Equipment States auf Item Instances migrieren; NEM · P1 | GPL-08 · GPL-P08b · Gemeinsame GPL-Commit-Phasen in Nemisis Match/Training integrieren; NEM · P0 | MOV-09 · Kanonischen Movement State und vollständige Prediction Serialization migrieren; NEM · P0 | NET-05 · NET-P07b · Match Prediction auf gemeinsame Replay-/ACK-Verträge migrieren; NEM · P1 | NET-05 · Autoritative Gameplay Event IDs und Prediction-/Feedback-Dedup integrieren; NEM · P1 | NET-07 · NET-P08c · Nemisis Match-Snapshots auf generische Replication migrieren

**Quellen (gepinnt):**
- [game/src/net/FacilityMatchClient.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatchClient.cpp)
- [game/src/net/FacilityMatchCodec.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatchCodec.cpp)
- [game/src/net/SnapshotMessages.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/SnapshotMessages.cpp)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-/Owner-Abnahme. Audit 06.12.2026 · Novacore `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Nemisis `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf` (aus bisherigen Pin-Prüfungen; Engine main ≠ Consumer).

**AUD-Integration (06.12.2026; offen):** Prediction-/Confirmation-Event-Ablauf für Audio abnehmen; stummes Replay und stabile Event IDs.
Kanonische Audio-Consumer: NEM · P0 | AUD-01 · AUD-P02c · Match-Audio von Counter-Differenzen auf tatsächliche neue Presentation-Events umstellen (Task 3c13ef57-f2f6-59ce-8a98-fdda24510918), NEM · P1 | AUD-07 · AUD-P07d · Equipment- und Action-Audio an gemeinsame ANM-/GPL-Timeline anbinden (Task a1fe0df9-17f8-5bc6-9340-a1ef28034661), NEM · P1 | AUD-10 · AUD-P09e · Remote Audio Events in vorhandene NET-/GPL-Presentation-Verträge integrieren (Task 435c104c-b94a-5bf0-ad63-a0953f1af46d). Bestehende fachliche Ownership und Status unverändert; dies ist keine zusätzliche harte Voraussetzung für frühere Teilabnahmen.

**Weitere Teilschritte**

- [ ] AUD-Integration: Prediction-/Confirmation-Event-Ablauf für Audio abnehmen; stummes Replay und stabile Event IDs. <!-- b14e7796-39f8-5298-ba5b-b78552bdd511 -->

`b1abe8d7-5991-5ce3-97e2-d0623f866f12` · `Nemisis` · `gameplay-framework` · `GPL-09` · `aaa-plan`
<!-- Nexus c74160e6-5fcb-516f-ba4d-6bd51a3493d7 | 2026-12-06T10:18:02.646Z | 2026-12-06T16:09:41.713Z -->

<a name="nem-e0abd7ad"></a>

## NEM · P2 | GPL-11 · GPL-P08f · Objective- und Control-Verträge als späteren Research-Pilot evaluieren

**Offen** · Priorität `low` · Stufe 30 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [NEM · GPL-P08d · Tatsächliche Match-Mode-Config und unterstützte Regeln vereinheitlichen](#nem-cef3ed19) · [ENG · GPL-P07g · Gameplay Entity Factory und Prefab-Component-Vertrag vorbereiten](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-942bb6b5) · [NEM · GPL-P08b · Gemeinsame GPL-Commit-Phasen in Nemisis Match/Training integrieren](#nem-0cdadc6a) · [NEM · 6v6 und weitere Modi entscheiden](BASE.md#nem-41c6f3f3) · [NEM · Facility mit zwei echten Clients manuell abnehmen](BASE.md#nem-e09692a3)

**Bestand / Quellcode:** Control steht in tdm_control.json, nicht in MatchMode. Recovery Roadmap verschiebt weitere Modi bis Match-Abnahme.

**Technische Umsetzung:**

- [ ] Vor weiteren Modi Owner-Entscheidung und bestehende 1v1-/6v6-Gates prüfen. <!-- f65cd16d-5879-5043-98fa-22f78ff33ecb -->
- [ ] Generisches Objective State und PHY Occupancy als begrenzten Test-Pilot definieren. <!-- f4cb48ce-02a0-5fe0-b05e-0ca63eb635df -->
- [ ] Mode-spezifische Neutral/Progress/Contested/Owned-Übergänge erst nach Regelentscheidung entwickeln. <!-- 69baea86-4392-5d58-8ebc-84b76805cb40 -->
- [ ] NET Relevance, Score Events und Reset/End Conditions spezifizieren. <!-- 72bd3c0a-b382-5a51-a7f2-d9fdbde61868 -->
- [ ] Keine öffentliche Mode-Freigabe ohne eigene Match-/World-/Owner-Akzeptanz. <!-- d1194e01-288c-55a7-80ed-5e2af16b67d3 -->

**Abnahme:** GPL-T23/T24; Forschungsoption, keine beschlossene neue Spielmechanik.

**Abhängigkeiten:** NEM · P1 | GPL-08 · GPL-P08d · Tatsächliche Match-Mode-Config und unterstützte Regeln vereinheitlichen; ENG · P1 | GPL-07 · GPL-P07g · Gameplay Entity Factory und Prefab-Component-Vertrag vorbereiten; NEM · P1 | GPL-08 · GPL-P08b · Gemeinsame GPL-Commit-Phasen in Nemisis Match/Training integrieren; NEM · P2 | 6v6 und weitere Modi entscheiden; NEM · P0 | Facility mit zwei echten Clients manuell abnehmen

**Quellen (gepinnt):**
- [configs/game_modes/tdm_control.json](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/configs/game_modes/tdm_control.json)
- [docs/recovery/ROADMAP.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/ROADMAP.md)
- [game/include/nemisis/net/MatchRules.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/net/MatchRules.hpp)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-/Owner-Abnahme. Audit 06.12.2026 · Novacore `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Nemisis `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf` (aus bisherigen Pin-Prüfungen; Engine main ≠ Consumer).

`e0abd7ad-f91c-52b3-aeac-a24439e9349a` · `Nemisis` · `gameplay-framework` · `GPL-11` · `aaa-plan`
<!-- Nexus b871098f-dd02-5447-8988-f20769e1ee4c | 2026-12-06T10:18:02.646Z | 2026-12-06T10:18:02.646Z -->

<a name="nem-a0306746"></a>

## NEM · P0 | GPL-12 · GPL-P01e · Nemisis Gameplay Production Acceptance mit 1v1 und 6v6 abnehmen

**Offen** · Priorität `high` · Stufe 30 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [NEM · GPL-P09c · GPL-States und Events in vorhandene Prediction/Reconciliation integrieren](#nem-b1abe8d7) · [NEM · GPL-P08d · Tatsächliche Match-Mode-Config und unterstützte Regeln vereinheitlichen](#nem-cef3ed19) · [NEM · GPL-P08e · Dev Range Session als eigenständigen Gameplay Scenario Consumer organisieren](#nem-04cbacf6) · [NEM · GPL-P07d · Gemeinsame Equipment View Models für Menü, HUD und Presentation bereitstellen](#nem-a793ab41) · [ENG · GPL-P01d · Gameplay Framework Contract und Headless SDK Acceptance abnehmen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-16ac0c02) · [NEM · Reproduzierbaren vollständigen Match-Test erstellen/prüfen](BASE.md#nem-7893fa02) · [NEM · Facility mit zwei echten Clients manuell abnehmen](BASE.md#nem-e09692a3) · [NEM · NET-P10d · Match/WAN/Fairness- und Langzeit-Abnahme durchführen](NET.md#nem-ab36ad4a) · [NEM · SRV-P01c · Server Production Readiness, Capacity/Soak/Recovery und Owner-Gates abnehmen](SRV.md#nem-c9fdbf0f)

**Direkte Folgeaufgaben**  [NEM · WLD-P10b · Nemisis World- und 6v6-Consumer-Acceptance abnehmen](WLD.md#nem-8903ddff)

**Bestand / Quellcode:** Recovery Roadmap fordert vollständigen Match, manuelle Abnahme, konsistente Health/Ammo/Score/Timer; Headless CI allein reicht nicht.

**Technische Umsetzung:**

- [ ] Existierende 1v1-Akzeptanz zuerst durchführen; vollständige 6v6-Matches auf unterstützten Maps prüfen. <!-- 38969d21-9034-56a0-8c44-4df80264d2a4 -->
- [ ] Policy-gleiche Training/Match/Bot-Replays, Lifecycle und State Hashes vergleichen. <!-- 973eb47d-742f-5eb4-9d26-b84ebeb4fce6 -->
- [ ] NET WAN-/Loss-/Reconciliation und SRV Soak/Capacity Gates gemeinsam ausführen. <!-- 4f27a0b9-2c5e-5fb8-b4f3-04c000d6b969 -->
- [ ] Virtuelle Gameplay-Regeln, UI/Audio/ANM und Movement Feel manuell mit Owner abnehmen. <!-- bd3a7994-c463-5b48-a286-2bec95c3a458 -->
- [ ] Offene Abweichungen, unveränderte Defaults, Performance und exakte Revisionen dokumentieren. <!-- 6752ed2f-2719-5490-8f63-93c93830175a -->

**Abnahme:** GPL-T01/T14/T15/T24–30; keine neue Balance-/Mode-Freigabe aus grüner CI ableiten.

**Abhängigkeiten:** NEM · P1 | GPL-09 · GPL-P09c · GPL-States und Events in vorhandene Prediction/Reconciliation integrieren; NEM · P1 | GPL-08 · GPL-P08d · Tatsächliche Match-Mode-Config und unterstützte Regeln vereinheitlichen; NEM · P1 | GPL-08 · GPL-P08e · Dev Range Session als eigenständigen Gameplay Scenario Consumer organisieren; NEM · P1 | GPL-06 · GPL-P07d · Gemeinsame Equipment View Models für Menü, HUD und Presentation bereitstellen; ENG · P0 | GPL-12 · GPL-P01d · Gameplay Framework Contract und Headless SDK Acceptance abnehmen; NEM · P0 | Reproduzierbaren vollständigen Match-Test erstellen/prüfen; NEM · P0 | Facility mit zwei echten Clients manuell abnehmen; NEM · P0 | NET-12 · NET-P10d · Match/WAN/Fairness- und Langzeit-Abnahme durchführen; NEM · P0 | SRV-12 · SRV-P01c · Server Production Readiness, Capacity/Soak/Recovery und Owner-Gates abnehmen

**Quellen (gepinnt):**
- [docs/recovery/ROADMAP.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/ROADMAP.md)
- [tests/hosted_match.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/hosted_match.py)
- [tests/local_facility_duel.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/local_facility_duel.py)
- [tests/match_rules_tests.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/match_rules_tests.cpp)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-/Owner-Abnahme. Audit 06.12.2026 · Novacore `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Nemisis `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf` (aus bisherigen Pin-Prüfungen; Engine main ≠ Consumer).

`a0306746-176f-5c7f-964e-c0b2f1dd9c29` · `Nemisis` · `gameplay-framework` · `GPL-12` · `aaa-plan`
<!-- Nexus ac3f266e-61d8-5bd4-aa5b-cb09624d583e | 2026-12-06T10:18:02.646Z | 2026-12-06T10:18:02.646Z -->
