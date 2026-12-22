# 🎮 Development Log · Nemisis

[Gemeinsame Integration](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/README.md) · [NovaCore Engine](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/README.md) · [Nemisis](../README.md) · [NovaCore Studio](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/README.md)

Nexus-Export vom 12. Dezember 2026 · [Aktueller Abgleich](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/README.md)

Datierte Messwerte und Fortschrittsanzeigen gelten für den jeweiligen Quellstand. Die verlinkten Aufgaben enthalten die Voraussetzungen und Abnahmekriterien.

<!-- Nexus note 17229298-0384-527d-a8a5-43e866eb039a · 2026-12-07T09:36:04.950Z -->

- [📌 Revisionsstand · 5. Dezember 2026](#kapitel-1)
- [🧪 2. Dezember · Nysa und Traversal](#kapitel-2)
- [🏃 4. Dezember · Movement & Kamera](#kapitel-3)
- [🗺️ 4. Dezember · Map und Consumer](#kapitel-4)
- [🔎 Offene Arbeiten](#kapitel-5)
- [📅 05.12.2026 · Asset Consumer Audit (Planung)](#kapitel-6)
- [✍️ Neuen Devlog-Eintrag erfassen](#kapitel-7)
- [📅 05.12.2026 · Physics-Consumer-Audit](#kapitel-8)
- [📅 05.12.2026 · Fachanalyse 04 / MOV Planning](#kapitel-9)
- [📚 Quellen & Belege](#kapitel-10)
- [📅 NET · Analyse- und Planungscheckpoint](#kapitel-11)
- [📅 06.12.2026 · Fachanalyse 06 — Dedicated Server Technology](#kapitel-12)
- [📅 06.12.2026 · Fachanalyse 07 — Advanced Animation & Rigging](#kapitel-13)
- [🎮 Bereich 08 · Advanced Gameplay Framework](#kapitel-14)
- [📅 06.12.2026 · GPL-Audit und Planungsübergabe](#kapitel-15)
- [📅 06.12.2026 · CORE-Audit und Planungsstand (Nemisis)](#kapitel-16)
- [📅 06.12.2026 · Fachanalyse 10 – World & Level Technology](#kapitel-17)
- [🎧 AUD · Devlog & Quellcode-/CI-Nachweise](#kapitel-18)
- [📅 07.12.2026 · Fachanalyse 12 · STU in Nexus dokumentiert](#kapitel-19)

> **🛠️ Fachanalyse 12 · STU ergänzt**
>
> 12/14 Fachbereiche analysiert und dokumentiert; kein Engine-Fertigstellungsgrad. Neuer STU-Abschnitt weiter unten. 45 neue native Tasks offen. Frühere Fachwidgets bleiben historische Momentaufnahmen.

> **🎧 Fachanalyse 11 · AUD ergänzt**
>
> 11/14 Fachbereiche analysiert und dokumentiert; kein Engine-Fertigstellungsgrad. Neuer AUD-Abschnitt weiter unten. 52 neue native Tasks offen; frühere Fachwidgets bleiben historische Momentaufnahmen.

> **🗺️ Fachanalyse 10 · WLD ergänzt**
>
> 10/14 Fachbereiche analysiert und dokumentiert; kein Engine-Fertigstellungsgrad. WLD-Abschnitt in dieser Note weiter unten. Alle neuen Tasks offen; frühere Fachwidgets bleiben historische Momentaufnahmen.

**Belegte Gameplay-Änderungen und nächste Prüfschritte** · Stand **5. Dezember 2026**

- **Dokumentierte Merge-Aufgaben** · 5
- **GitHub-Abgleich** · 05.12.2026
- **Freigaben** · separat prüfen

**Historie**  **Merge belegt**  **Abnahme separat**

- **02.12** · Nysa, Traversal, A1 und Studio-Consumer
- **04.12** · Movement/Replays/Kamera und Map-Integration
- **05.12 · Abgleich** · Draft #129/#130 offen; Pins dokumentiert

> **🌐 Fachanalyse 05 · NET jetzt dokumentiert**
>
> Neuer NET-Abschnitt weiter unten. 5 von 14 Bereichen analysiert und dokumentiert; kein Engine-Fertigstellungsgrad. Frühere RND-/AST-/PHY-/MOV-Statuswidgets sind historische Momentaufnahmen. Alle neuen NET-Aufgaben sind offen.

> **🎮 Fachanalyse 08 · GPL ergänzt**
>
> 8/14 Fachbereiche analysiert und dokumentiert. Kein Engine-Fertigstellungsgrad. Neuer GPL-Abschnitt weiter unten; alle neuen Aufgaben offen. Frühere Fachwidgets bleiben historische Momentaufnahmen.

---

<a name="kapitel-1"></a>

## 📌 Revisionsstand · 5. Dezember 2026

Main `2abcee7e51987c221c7bb60c9b6f2874d54ce116` (letzter Main-Merge #136 am 04.12). Beide Pins `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Offene Drafts #129 und #130, Issue #6.

---

<a name="kapitel-2"></a>

## 🧪 2. Dezember · Nysa und Traversal

- 02.12: Nysa-Referenz #98, Traversal #99, A1 Studio-Profil #100, native Shell-Consumer #106 integriert. FP26-Recovery: Nysa private 2v2-Route 960 Ticks, drei Remotes, 38 bestätigte Bot-Treffer, kein Ersatz für echtes 2-Client-Match.

### 📎 Belegte Merge-Aufgaben

↳ [NEM · Done · Nysa Studio-Referenz integrieren](../tasks/BASE.md#nem-5d7a98f3)
Beleg [#98](https://github.com/YoungJibbit95/Nemisis/pull/98) gemergt; 17 Objekte, 4 Mesh-Instanzen/3 GLBs, 12 Collider als historischer Referenzlauf. Nicht erneut implementieren.

↳ [NEM · Done · Mantle-Sweep & Slide→Sprint](../tasks/BASE.md#nem-fe2258f6)
[#99](https://github.com/YoungJibbit95/Nemisis/pull/99) ist gemergt. Replays am aktuellen Consumer separat nachprüfen.

---

<a name="kapitel-3"></a>

## 🏃 4. Dezember · Movement & Kamera

- 04.12: #118 Landebuffer; #121 sechs deterministische Motor-/Rig-Routen; #122 A1-Kamera; #123 gemeinsam gepinnter Replay-Fix; #127 spielbarer Ledge-Kurs; #131 Rampen-/Slide-Physik (alle gemergt).

### 📎 Belegte Merge-Aufgaben

↳ [NEM · Done · Landebuffer, Kamera, Replays & Ledge-Kurs](../tasks/BASE.md#nem-faece435)
[#118](https://github.com/YoungJibbit95/Nemisis/pull/118), [#121](https://github.com/YoungJibbit95/Nemisis/pull/121), [#122](https://github.com/YoungJibbit95/Nemisis/pull/122), [#123](https://github.com/YoungJibbit95/Nemisis/pull/123), [#127](https://github.com/YoungJibbit95/Nemisis/pull/127) gemergt; abgegrenzte Fixes und Replay-Basis, keine vollständige Movement-Abnahme.

↳ [NEM · Done · Slide-Momentum an Rampen](../tasks/BASE.md#nem-cfe5fff5)
[#131](https://github.com/YoungJibbit95/Nemisis/pull/131) gemergt; Support-Korrektur von Wandkontakt getrennt und Hanggravitation. Replay-Ergebnisse im Bugregister.

---

<a name="kapitel-4"></a>

## 🗺️ 4. Dezember · Map und Consumer

- 04.12: #134 Surface-Playtest, #135 Nysa-3 und 20 Katalogtexturen, #136 Skybox-/Highlight-Consumer gemergt.

### 📎 Belegte Merge-Aufgaben

↳ [NEM · Done · Nysa-3, Surface-Playtest & Skybox-Pin](../tasks/BASE.md#nem-aecc3b1c)
[#134](https://github.com/YoungJibbit95/Nemisis/pull/134), [#135](https://github.com/YoungJibbit95/Nemisis/pull/135), [#136](https://github.com/YoungJibbit95/Nemisis/pull/136) gemergt; Game-/Studio-Pins 4957f2de.

---

<a name="kapitel-5"></a>

## 🔎 Offene Arbeiten

- Offene Drafts: #129 native Landing-Transition, #130 native Wallrun-Footage. Details im Bugregister.

---

<a name="kapitel-6"></a>

## 📅 05.12.2026 · Asset Consumer Audit (Planung)

- **Game Main 2abcee7** · Erneut als veröffentlichter Auditstand abgefragt.
- **Loading Worker** · std::jthread/StopToken in updatePlayableResourceLoading bestätigt; vorhandenen Mechanismus erhalten.
- **Authored Map** · Variant-Key und feste Asset-Budgets identifiziert; Shared Geometry vorgesehen.
- **Packaging** · StageRuntimeData kopiert Ordner; gezielte Client-/Server-Closure geplant.

Keine neue Codeänderung, kein Build oder Pin-Wechsel. Game-Aufgabe AST-P06 und gemeinsame Engine-Tasks in Roadmap verlinkt; nächste Ausführung erst nach Scope-/Pin-Abgleich.

↳ [NEM · P0 · AST-09 · AST-P06 · Game-Asset-Loading an gemeinsame Engine-Verträge migrieren](../tasks/AST.md#nem-04d2ce63)
Geplanter Asset-Consumer-Slice, nicht in Development gesetzt.

---

<a name="kapitel-7"></a>

## ✍️ Neuen Devlog-Eintrag erfassen

**Datum / Paket:** …

**Vorher → Nachher:** …

**PR / Branch / SHA und Consumer-Pin:** …

**Test / Preset / Gerät / Ergebnis:** …

**Offene Abnahme / nächste Aktion:** …

> **📋 Felder für einen vollständigen Eintrag**
>
> Datum · Paket/Task-ID · Vorher → Nachher · Branch/PR/SHA · betroffene Tests und Ergebnis · offene Abnahme · nächste Aktion. Keine ausgedachten Testergebnisse. Nach jedem relevanten PR/Merge ergänzen.

- **Merge-Nachweise** · #98 #99 #100 #106 #118 #121 #122 #123 #127 #131 #134 #135 #136
- **Offene Arbeiten** · Issue #6 · Draft #129 · Draft #130

### ✅ Eintrag abschließen

- [ ] PR und exakte Revision verlinkt
- [ ] Vorher/Nachher mit echten Belegen dokumentiert
- [ ] Offene Tests und Abhängigkeiten benannt
- [ ] Nächsten konkreten Schritt festgelegt

---

<a name="kapitel-8"></a>

## 📅 05.12.2026 · Physics-Consumer-Audit

Game SHA `2abcee7e51987c221c7bb60c9b6f2874d54ce116`; Engine SHA `b1d639714f68d0d472e1cf8e9c56786522a390ef`. `FacilityMotor`, `GreyboxCollision`, `GameApp`, `DevRangeRigidBodies`, `MatchRules` und authored-world path geprüft. dt/Support-Lücke, separate Motor-Verträge, statische Query-Parität und authored collider integration als offene PHY-Slices dokumentiert. Keine Änderung an Runtime/Game Code, Pins, Match-Regeln oder Tests. Native Aufgaben sind offen.

↳ [NEM · P0 · PHY-01 · PHY-P02a · dt und Support-Informationen durch Facility/Greybox reichen](../tasks/PHY.md#nem-5cb2cd1d)
Neu geplant.

↳ [NEM · P0 · PHY-09 · PHY-P03 Consumer · Range/Match auf gemeinsame World Queries migrieren](../tasks/PHY.md#nem-f82fb27b)
Neu geplant.

↳ [NEM · P0 · PHY-10 · Authored Collision Proxy Roundtrip und gemeinsamen Facility-Motor integrieren](../tasks/PHY.md#nem-2383a676)
Neu geplant.

---

<a name="kapitel-9"></a>

## 📅 05.12.2026 · Fachanalyse 04 / MOV Planning

**Analyse dokumentiert**  **Implementierung und Abnahme offen**

**Quelle:** Quellcode-Audit an [Engine main b1d6397](https://github.com/YoungJibbit95/Novacore-Engine/commit/b1d639714f68d0d472e1cf8e9c56786522a390ef) und [Nemisis main 2abcee7](https://github.com/YoungJibbit95/Nemisis/commit/2abcee7e51987c221c7bb60c9b6f2874d54ce116) in vorangegangener Bereich-04-Analyse; SDL3 offizielle API-Referenzen. Hier dokumentiert: MovementSystem/FacilityMotor, 15 Hauptbefunde und weitere Prüfstellen, konkrete Abilities, Input-Bindings, Kamera, Match-Prediction. Keine neuen Builds/Benchmarks/Controller-Tests, keine GitHub-Änderungen oder Status-/Pin-Migration. Historische Devlogs bleiben unverändert.

- **05.12.2026** · veröffentlichte Revisionen und tatsächliche MOV-/Input-/Camera-/Match-Implementierungen analysiert
- **05.12.2026** · neue MOV-Roadmap, native Tasks, Befunde, QA-Gates und Integrationsverträge dokumentiert
- **Nächster Gate** · Baseline und Repro-Traces auf exakt kompatibler Engine/Game-Version; keine Produktionsabnahme bisher

**Native Arbeitspakete dieses Projektbereichs:** 22 neu (alle offen). Gemeinsame Tasks verknüpft statt dupliziert. Vorhandene RND-/AST-/PHY-Planungen und historische Merge-Belege erhalten.

↳ [NEM · P0 · MOV-00 · MOV-P01 · Movement-/Input-/Camera-Baseline mit echten Tick-Traces erfassen](../tasks/MOV.md#nem-82340e6a)
Auf unverändertem Build die vorhandenen Replays und Dev-Range-Routen erfassen. Tickweise Input-ID/Alter, gewünschte/Pre-Collision/Confirmed Velocity, Mode/Support, Ability-Timer, Collision-Korrektur, Kamera-Pose und Profile-Hash aufzeichnen. Separat Legacy Floor, authored und Match vergleichen. Baseline ohne Tuningänderung.

↳ [NEM · P0 · MOV-01 · MOV-P03a · Speed Cap vor Displacement und Dash-Facing absichern](../tasks/MOV.md#nem-9036edb2)
Pre-Integration-Hard-Cap für motor-eigene horizontale Bewegung festlegen, explizite externe Support-/Gameplay-Impulse im Vertrag unterscheiden. Dash-Richtung aus Input, aktuellem Momentum oder horizontaler Blickrichtung gemäß konfiguriertem Profil; Legacy-Fallback nur bewusst. Keine neue Fähigkeit oder höhere Cap ohne Owner.

↳ [NEM · P0 · MOV-02 · MOV-P04 · Support, Locomotion, Stance, Traversal und Ability State entkoppeln](../tasks/MOV.md#nem-386832c1)
Expliziten Support State führen; Dash als orthogonale Ability Phase mit Duration/Cooldown; MovementMode als kompatible abgeleitete Legacy-Ansicht. Definierte Transition Priorities und Reason Codes, Eingabe- und Charge-Verbrauch. Serializer-Kompatibilität mit MOV-09 koordinieren. Kein stiller Balance-Wechsel.

↳ [NEM · P0 · MOV-11 · Movement Production Acceptance mit Input-, Camera-, Match- und Owner-Gates abnehmen](../tasks/MOV.md#nem-9c8f3d71)
Vollständige Regression, Software Input Latency und physische Input-to-Photon-Messung, echte Keyboard/Maus/Gamepad, 30/60/144/165/240 render, 60 baseline und 120/128 candidates; 12-player Match mit PHY/NET Gates. Hardware/Build/Map/Profile exact, P50/P95/P99 und first divergence. Owner-Spielgefühl separat.

---

<a name="kapitel-10"></a>

## 📚 Quellen & Belege

- [docs/recovery/PROGRESS.md](https://github.com/YoungJibbit95/Nemisis/blob/main/docs/recovery/PROGRESS.md)
- [docs/recovery/movement/Movement-Faehigkeiten.md](https://github.com/YoungJibbit95/Nemisis/blob/main/docs/recovery/movement/Movement-Faehigkeiten.md)
- [docs/recovery/movement/Movement-Labor/README.md](https://github.com/YoungJibbit95/Nemisis/blob/main/docs/recovery/movement/Movement-Labor/README.md)
- [docs/recovery/ROADMAP.md](https://github.com/YoungJibbit95/Nemisis/blob/main/docs/recovery/ROADMAP.md)
- [docs/HOSTING.md](https://github.com/YoungJibbit95/Nemisis/blob/main/docs/HOSTING.md)
- [docs/04_PLAYER_MOVEMENT.md](https://github.com/YoungJibbit95/Nemisis/blob/main/docs/04_PLAYER_MOVEMENT.md)
- [docs/06_GUNPLAY_WEAPONS.md](https://github.com/YoungJibbit95/Nemisis/blob/main/docs/06_GUNPLAY_WEAPONS.md)
- [docs/05_PLAYER_CHARACTER_ANIMATION.md](https://github.com/YoungJibbit95/Nemisis/blob/main/docs/05_PLAYER_CHARACTER_ANIMATION.md)
- [docs/11_UI_MENUS_SETTINGS.md](https://github.com/YoungJibbit95/Nemisis/blob/main/docs/11_UI_MENUS_SETTINGS.md)
- [docs/16_ASSET_PRODUCTION_PLAN.md](https://github.com/YoungJibbit95/Nemisis/blob/main/docs/16_ASSET_PRODUCTION_PLAN.md)
- [docs/22_NEMISIS_LORE.md](https://github.com/YoungJibbit95/Nemisis/blob/main/docs/22_NEMISIS_LORE.md)
- [#98](https://github.com/YoungJibbit95/Nemisis/pull/98)
- [#99](https://github.com/YoungJibbit95/Nemisis/pull/99)
- [#118](https://github.com/YoungJibbit95/Nemisis/pull/118)
- [#121](https://github.com/YoungJibbit95/Nemisis/pull/121)
- [#122](https://github.com/YoungJibbit95/Nemisis/pull/122)
- [#123](https://github.com/YoungJibbit95/Nemisis/pull/123)
- [#127](https://github.com/YoungJibbit95/Nemisis/pull/127)
- [#131](https://github.com/YoungJibbit95/Nemisis/pull/131)
- [#134](https://github.com/YoungJibbit95/Nemisis/pull/134)
- [#135](https://github.com/YoungJibbit95/Nemisis/pull/135)
- [#136](https://github.com/YoungJibbit95/Nemisis/pull/136)

- [Nemisis Loading Worker](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp#L1915-L2021)
- [Game Asset Bindings](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/assets/DevAssetBindings.cpp)
- [Game Catalog](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/assets/GameAssetCatalog.cpp)
- [Authored Meshes](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/world/AuthoredMeshes.cpp)
- [Runtime Data Staging](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/cmake/StageRuntimeData.cmake)
- [Facility Motor](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/movement/FacilityMotor.cpp)
- [GreyboxCollision](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/dev/GreyboxCollision.cpp)
- [Greybox Query API](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/dev/GreyboxCollision.hpp)
- [Movement System](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/movement/MovementSystem.cpp)
- [GameApp fixed tick](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp#L456-L588)
- [DevRange Rigid Bodies](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/dev/DevRangeRigidBodies.cpp)
- [AuthoredWorld](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/world/AuthoredWorld.cpp)
- [MatchRules](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchRules.cpp)
- [Match History API](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/net/MatchRules.hpp)
- [MatchSimulation](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchSimulation.cpp)
- [Matchserver timing](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatch.cpp)
- [FacilityMatchClient](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatchClient.cpp)
- [Range Query Geometry](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/dev/DevTargetRange.cpp)
- [PrivateMatch](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/PrivateMatch.cpp)

**MOV · Quellcode-Audit (05.12.2026, feste Revisionen)**

- [MovementSystem.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/movement/MovementSystem.cpp)
- [MovementSystem.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/movement/MovementSystem.hpp)
- [MovementTuning.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/movement/MovementTuning.hpp)
- [MovementTech.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/movement/MovementTech.hpp)
- [MovementConfig.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/movement/MovementConfig.cpp)
- [player_movement.json](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/configs/movement/player_movement.json)
- [FacilityMotor.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/movement/FacilityMotor.cpp)
- [LandingImpact.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/movement/LandingImpact.hpp)

---

<a name="kapitel-11"></a>

## 📅 NET · Analyse- und Planungscheckpoint

**06.12.2026 · Bereich 05 dokumentiert (read-only Audit).** Engine main `b1d639714f68d0d472e1cf8e9c56786522a390ef`; Nemisis main `2abcee7e51987c221c7bb60c9b6f2874d54ce116`; Nemisis Engine-/UI-Pins separat gelesen: beide `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Keine Repins, keine Commits, keine neuen Builds/WAN-/Security-/Owner-Tests.

- **22.11.2026** · Historischer dokumentierter 12-Client lokaler Benchmark (nicht neu ausgeführt)
- **02.12.2026** · Recovery dokumentiert frühere 46 non-GPU Consumer Tests, nicht heutige Revision
- **05./06.12.2026** · veröffentlichte Codebasis gelesen; NET-F01–18, NET-00–12 und NET-T01–24 geplant
- **06.12.2026** · native Workspace-Dokumentation · 14 neue lokale NET-Tasks

> **🔍 Evidenz getrennt halten**
>
> Historischer Benchmark, tatsächlicher Quellcode und neue Engineering-Ziele sind drei verschiedene Ebenen. Alle neuen Tasks todo, keine neuen Termine/Statusfreigaben.

**Nächster Fokus:** Reproduzierbare 1v1-/6v6-Baseline, Gaps und Match-Consumer.

↳ [NEM · P0 · NET-00 · NET-P01 · Historische 6v6-Baseline mit heutiger Revision wiederholen](../tasks/NET.md#nem-801e51af)
NET-P01 · Historische 6v6-Baseline mit heutiger Revision wiederholen

↳ [NEM · P0 · NET-01 · NET-P02b · Match Command Gaps und Pending-Queue-Recovery korrigieren](../tasks/NET.md#nem-dbe38394)
NET-P02b · Match Command Gaps und Pending-Queue-Recovery korrigieren

**🔗 NET-Quellen · feste Audit-Revisionen**

- [cmake/FacilityMatch.cmake](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/cmake/FacilityMatch.cmake)
- [game/src/net/FacilityMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatch.cpp)
- [game/src/net/FacilityMatchClient.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatchClient.cpp)
- [game/src/net/FacilityMatchCodec.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatchCodec.cpp)
- [game/src/net/MatchSimulation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchSimulation.cpp)
- [game/src/net/MatchRules.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchRules.cpp)
- [game/include/nemisis/net/MatchRules.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/net/MatchRules.hpp)
- [game/src/net/GameAppMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp)
- [game/include/nemisis/net/RemoteMatchPlayback.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/net/RemoteMatchPlayback.hpp)
- [game/src/net/SnapshotInterpolation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/SnapshotInterpolation.cpp)
- [game/include/nemisis/net/PredictionHistory.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/net/PredictionHistory.hpp)
- [game/src/net/CommandMessages.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/CommandMessages.cpp)
- [game/src/net/SnapshotMessages.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/SnapshotMessages.cpp)
- [game/src/net/LoopbackCommandBridge.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/LoopbackCommandBridge.cpp)
- [game/src/net/PrivateMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/PrivateMatch.cpp)
- [game/include/nemisis/dev/DebugTarget.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/dev/DebugTarget.hpp)
- [game/src/dev/DebugTarget.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/dev/DebugTarget.cpp)
- [game/src/dev/DevTargetRange.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/dev/DevTargetRange.cpp)
- [game/src/dev/GreyboxCollision.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/dev/GreyboxCollision.cpp)
- [tools/match_test_network.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/match_test_network.py)
- [tests/match_rules_tests.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/match_rules_tests.cpp)
- [tests/match_codec_tests.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/match_codec_tests.cpp)
- [tests/match_lobby_timeout_tests.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/match_lobby_timeout_tests.cpp)
- [tests/hosted_match.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/hosted_match.py)
- [tests/local_facility_duel.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/local_facility_duel.py)
- [tests/prediction_history_tests.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/prediction_history_tests.cpp)
- [docs/recovery/PROGRESS.md#L1449-L1467](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/PROGRESS.md#L1449-L1467)
- [cmake/novacore-revision.txt](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/cmake/novacore-revision.txt)
- [cmake/novacore-ui-revision.txt](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/cmake/novacore-ui-revision.txt)

---

<a name="kapitel-12"></a>

## 📅 06.12.2026 · Fachanalyse 06 — Dedicated Server Technology

**Dokumentationsstand, keine Implementierung.**

- **22.11.2026** · Historischer 12-Client-Host-Test laut PROGRESS.md
- **04.12.2026** · Game Headless CI: 59/59 Ubuntu und Windows am gepinnten Consumer
- **05.12.2026** · Engine Headless CI: 22/22 Ubuntu + installed SDK Consumer 1/1; Windows grün
- **06.12.2026** · SRV-Audit und native Workspace-Roadmap ergänzt; neue Abnahmen offen

### 🧾 Verifizierter veröffentlichter CI-Stand · Audit 06.12.2026

- Engine main `b1d639714f68d0d472e1cf8e9c56786522a390ef` · [Headless CI 47498348281](https://github.com/YoungJibbit95/Novacore-Engine/actions/runs/47498348281) · 05.12.2026: Ubuntu Clang 22/22 + installierter SDK Consumer 1/1; Windows MSVC Run erfolgreich, Anzahl nicht separat aus Log entnommen. Optionale Jolt- und Ozz-CI-Läufe ebenfalls erfolgreich (Run IDs 47498348271 und 47498348277, jeweiliger Scope).
- Game main `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · [Headless CI 47352905805](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905805) · 04.12.2026: Ubuntu Clang 59/59, Windows MSVC 59/59. `nemisis_local_facility_duel` 3,83 s / 3,89 s; `nemisis_hosted_match` 29,98 s / 31,32 s. Native UI Jobs grün im jeweiligen Scope.
- Beide Game-Pins (`cmake/novacore-revision.txt`, `cmake/novacore-ui-revision.txt`) = `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Game-CI testet diesen Engine-Consumer, NICHT automatisch Engine main. Keine Repin-/Merge-Aktion.
- [Native authored world roundtrip 47352905858](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905858) fehlgeschlagen: Job 145109749214, `RuntimeError: Editor exited before construction`. Kein nachgewiesener Dedicated-Server-Fehler; Studio/GPU-/Owner-Gate bleibt separat.

- **Game Ubuntu Headless** · 59/59 · belegt
- **Game Windows Headless** · 59/59 · belegt
- **Engine Ubuntu Headless** · 22/22 · belegt
- **Engine Ubuntu Installed SDK** · 1/1 · belegt
- **Linux Production Release** · offen
- **WAN / Dauerlast / Capacity** · offen

Nur vorhandene CI-Logs aus dem vorangegangenen Audit. Kein neuer Build, keine neue Lastmessung, keine Linux-Installation, keine Security- oder Desktop-Abnahme durch dieses Dokument.

### 📊 Historischer Benchmark (22.11.2026) · keine neue Messung

Repository-Dokumentation `docs/recovery/PROGRESS.md#L1447-L1472`: Windows 11 / Ryzen 5 5500 / MSVC Release, Dev Range, 12 lokale geskriptete Clients, 1200 Ticks. Host-Work inklusive Network I/O, ohne geplantes Sleep; nicht unabhängiger WAN- oder Produktionsserver. Damaliger Transport-Pin `413f73997f6f498a6793fb999a104bd39f49c515` (Engine PR #33) laut Dokumentation. Keine heutige Hardware-Kapazitätsaussage.

- **Tick Work P50** · 0,6 ms
- **Tick Work P95** · 3,0 ms
- **Tick Work P99** · 7,4 ms
- **Max Work** · 36,406 ms
- **Über 16,67 ms** · 7 / 1200 (ca. 0,58 %)
- **Snapshot Payload pro Client** · 29.443 B/s
- **Max Datagram** · 982 B

P99 nutzt rund 44,4 % des 60-Hz-Budgets. Historische Work Time ist nicht CPU-Zeit, Startlatenz oder echte Deadline-Miss-Rate. 29.443 B/s pro Client sind ~235,5 kbit/s Payload; zwölf Clients ~2,83 Mbit/s ohne IP/UDP/Transport-Overhead. NET-P01 bleibt kanonischer Wiederholungs-Benchmark; SRV ergänzt Clock-/CPU-/Memory-Metriken.

**Erkenntnis:** Engine-Scaffold zählt Ticks, echter Nemisis-Host besitzt 60-Hz-Scheduler, Ready Barrier, Rotation und autoritative Simulation. SRV-F01–20 und T01–28 dokumentiert. Keine Source-Code-Änderung, kein neuer Test, kein Deployment und kein Repin.

- **Neue native Tasks Nemisis** · 20
- **SRV-Phasen gesamt** · 13
- **Aktuelle Abnahmen** · offen
- **Nächster Fokus** · Baseline, Scheduler, Headless Runtime und Match-Lifecycle

↳ [ENG · P0 · SRV-00 · SRV-P01a · Deadline-, Tick- und Clock-Telemetrie definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-5bb76e9b)
Gemeinsame kanonische Aufgabe; SRV ergänzt den Server-Consumer und dessen Abnahme, kein neues Konkurrenzsystem.

↳ [NEM · P0 · SRV-00 · SRV-P01b · Server-Ressourcenbaseline und System-Slices erfassen](../tasks/SRV.md#nem-9b86fe40)
Gemeinsame kanonische Aufgabe; SRV ergänzt den Server-Consumer und dessen Abnahme, kein neues Konkurrenzsystem.

↳ [ENG · P0 · SRV-01 · SRV-P02a · Novacore Server-Scaffold als tickbasierten Headless Smoke korrigieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-a91d1c42)
Gemeinsame kanonische Aufgabe; SRV ergänzt den Server-Consumer und dessen Abnahme, kein neues Konkurrenzsystem.

↳ [ENG · P0 · SRV-01 · SRV-P02b · Generische Dedicated Runtime mit Simulation Delegate entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-ecf5761f)
Gemeinsame kanonische Aufgabe; SRV ergänzt den Server-Consumer und dessen Abnahme, kein neues Konkurrenzsystem.

↳ [NEM · P0 · SRV-01 · SRV-P03a · HostedRound mechanisch in Runtime-, Match- und Transport-Verantwortungen schneiden](../tasks/SRV.md#nem-d028d569)
Gemeinsame kanonische Aufgabe; SRV ergänzt den Server-Consumer und dessen Abnahme, kein neues Konkurrenzsystem.

↳ [ENG · P0 · SRV-02 · SRV-P02c · Absoluten Fixed-Tick Scheduler mit bounded Catch-up entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-8755321e)
Gemeinsame kanonische Aufgabe; SRV ergänzt den Server-Consumer und dessen Abnahme, kein neues Konkurrenzsystem.

↳ [ENG · P0 · SRV-04 · SRV-P03b · Process-, Match- und Session-Lifecycle mit validierten Transitionen trennen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-446cbe16)
Gemeinsame kanonische Aufgabe; SRV ergänzt den Server-Consumer und dessen Abnahme, kein neues Konkurrenzsystem.

↳ [NEM · P0 · SRV-12 · SRV-P01c · Server Production Readiness, Capacity/Soak/Recovery und Owner-Gates abnehmen](../tasks/SRV.md#nem-c9fdbf0f)
Gemeinsame kanonische Aufgabe; SRV ergänzt den Server-Consumer und dessen Abnahme, kein neues Konkurrenzsystem.

**Quellen:**
- [server/src/main.cpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/server/src/main.cpp)
- [engine/src/net/Server.cpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/net/Server.cpp)
- [game/src/net/FacilityMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatch.cpp)
- [game/src/net/MatchSimulation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchSimulation.cpp)
- [cmake/FacilityMatch.cmake](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/cmake/FacilityMatch.cmake)
- [docs/HOSTING.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/HOSTING.md)
- [docs/recovery/PROGRESS.md#L1447-L1472](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/PROGRESS.md#L1447-L1472)
- [.github/workflows/ci.yml](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/.github/workflows/ci.yml)
- [.github/workflows/ci.yml](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/.github/workflows/ci.yml)
- [cmake/novacore-revision.txt](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/cmake/novacore-revision.txt)
- [cmake/novacore-ui-revision.txt](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/cmake/novacore-ui-revision.txt)
- [docs/recovery/ROADMAP.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/ROADMAP.md)

**SRV Keywords:** `dedicated-server` · `SRV` · `fixed-tick` · `headless` · `match-lifecycle` · `deployment` · `QA`

---

<a name="kapitel-13"></a>

## 📅 06.12.2026 · Fachanalyse 07 — Advanced Animation & Rigging

**Dokumentationsstand, keine Implementierung.**

- **18.10.2026** · Project FPS subset CPU benchmark und affine hand adapter · historisch
- **20.11.2026** · Catch-up visible-pose coalescing Debug · historisch
- **04.–05.12.2026** · Gepinnte headless CI und optionale Engine Ozz Jobs erfolgreich; Studio native Roundtrip separat fehlgeschlagen
- **06.12.2026** · ANM Audit und native Workspace-Roadmap ergänzt; neue Abnahmen offen

### ✅ Vorhandene veröffentlichte CI-Nachweise (keine neuen Tests)

- **Novacore Optional Ozz Windows** · success · Run 47498348277, Job 145606474060
- **Novacore Optional Ozz Ubuntu** · success · Run 47498348277, Job 145606474432
- **Nemisis Ubuntu / Windows Headless** · 59/59 je Plattform · Run 47352905805 (04.12.2026)
- **Novacore Ubuntu Headless** · 22/22 + installed SDK 1/1 · Run 47498348281 (05.12.2026)
- **Native Studio / software Vulkan Roundtrip** · separater fehlgeschlagener Run 47352905858; keine bewiesene ANM-Ursache

- [Optional Ozz CI](https://github.com/YoungJibbit95/Novacore-Engine/actions/runs/47498348277) · [Engine headless](https://github.com/YoungJibbit95/Novacore-Engine/actions/runs/47498348281)
- [Nemisis headless](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905805) · [Separater Studio-Roundtrip](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905858)

Engine main `b1d639714f68d0d472e1cf8e9c56786522a390ef`, Nemisis `2abcee7e51987c221c7bb60c9b6f2874d54ce116`; tatsächlicher Game-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Nicht automatisch auf Main repinnen. Ozz optional CI testet Contracts, nicht sämtliche reale Rigs/visual/GPU/Studio. Keine neuen Build-/Hardware-/Owner-Nachweise.

Vollständige historische Benchmarks stehen in Novacore QA und Devlog. Keine neue Messung.

- **Neue native Tasks Nemisis** · 15
- **Audit-IDs** · ANM-F01–18 + F19–22 (zusätzliche Prüfstellen)
- **Test-IDs** · ANM-T01–28 · offen
- **Nächster Fokus** · Correctness, Rig Profiles, Interruptions, Shared Assets

**Quellen:**
- [engine/src/animation/AnimationRuntime.cpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/animation/AnimationRuntime.cpp)
- [engine/src/assets/GltfAnimationBridge.cpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/assets/GltfAnimationBridge.cpp)
- [cmake/OzzAnimation.cmake](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/cmake/OzzAnimation.cmake)
- [game/src/player/PlayerSkeletalAnimator.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSkeletalAnimator.cpp)
- [game/src/player/ProjectHandConstraints.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/ProjectHandConstraints.cpp)
- [game/src/dev/DevRangeRenderScene.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/dev/DevRangeRenderScene.cpp)
- [tools/world_editor/workspaces/character/CharacterPreview.cpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/workspaces/character/CharacterPreview.cpp)
- [docs/recovery/FIRST_PERSON_RECOVERY.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/FIRST_PERSON_RECOVERY.md)
- [docs/recovery/PHASE5_M4_ARMED_IDLE.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/PHASE5_M4_ARMED_IDLE.md)
- [docs/recovery/PROGRESS.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/PROGRESS.md)
- [cmake/novacore-revision.txt](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/cmake/novacore-revision.txt)

**ANM Keywords:** `animation` · `rigging` · `ANM` · `ozz` · `skinning` · `pose` · `constraints` · `studio` · `QA`

---

---

<a name="kapitel-14"></a>

## 🎮 Bereich 08 · Advanced Gameplay Framework

**Stand: Analyse 06.12.2026, Planung offen.** Audit 06.12.2026 · Novacore `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Nemisis `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf` (aus bisherigen Pin-Prüfungen; Engine main ≠ Consumer).

- **Neue Tasks in Nemisis** · 22
- **GPL gesamt** · 47 Tasks · 20 Befunde · 30 Regressionen
- **Neue GPL-Tasks erledigt** · 0/47 · Status-Momentaufnahme

- **GPL · neue Tasks Nemisis (0/22)** · 0 %

**Keine neuen Builds, Gameplay-Replays, Performance-/WAN-/Owner-Abnahmen.** Bestehende Nachweise und Status bleiben erhalten.

<a name="kapitel-15"></a>

## 📅 06.12.2026 · GPL-Audit und Planungsübergabe

- **Analyse** · Tatsächliche Engine-/Game-Quellen, Configs, Gameplay Consumer und Tests untersucht
- **Dokumentation** · Native GPL-Tasks, Risk Register, Testmatrix und Canvas-Verknüpfungen ergänzt
- **Offen** · Implementierung, neue Builds/Replays, Performance/Owner- und Studio-Abnahme

**Nachweis:** Audit 06.12.2026 · Novacore `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Nemisis `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf` (aus bisherigen Pin-Prüfungen; Engine main ≠ Consumer).

Game: zwei Integrationspfade, lokale JSON-/Attachment-Definitions vs feste Match-Defaults, Health/Item/Movement/Mode-Policies und konkrete Prüfstellen inventarisiert.

**Keine Repository-Änderung, kein Merge, kein neuer Test, kein neuer Live-Status.**

↳ [NEM · P0 · GPL-00 · GPL-P01a · Gemeinsame Gameplay-Baseline für Training, Private Match und Host erfassen](../tasks/GPL.md#nem-50be4ffe)
GPL-T01/T30: reproduzierbare Ausgangsdaten, keine implizite Balanceänderung.

**Quellen (gepinnt):**
- [game/src/GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)
- [game/src/net/MatchRules.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchRules.cpp)
- [game/src/net/MatchSimulation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchSimulation.cpp)
- [cmake/FacilityMatch.cmake](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/cmake/FacilityMatch.cmake)
- [game/src/weapons/WeaponSystem.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/weapons/WeaponSystem.cpp)
- [configs/weapons/core_trio.json](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/configs/weapons/core_trio.json)
- [engine/src/core/ConfigDocument.cpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/core/ConfigDocument.cpp)
- [game/src/weapons/WeaponAttachments.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/weapons/WeaponAttachments.cpp)
- [game/include/nemisis/weapons/WeaponAttachments.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/weapons/WeaponAttachments.hpp)
- [game/src/settings/UserSettingsPersistence.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/settings/UserSettingsPersistence.cpp)
- [game/src/weapons/WeaponShot.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/weapons/WeaponShot.cpp)
- [game/src/weapons/WeaponSimulation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/weapons/WeaponSimulation.cpp)
- [tests/weapon_shot_tests.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/weapon_shot_tests.cpp)
- [game/src/player/PlayerHealth.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerHealth.cpp)
- [game/include/nemisis/player/PlayerHealth.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/player/PlayerHealth.hpp)
- [tests/player_health_tests.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/player_health_tests.cpp)
- [game/src/weapons/WeaponMetrics.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/weapons/WeaponMetrics.cpp)
- [tests/weapon_simulation_tests.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/weapon_simulation_tests.cpp)
- [game/src/player/PlayerSpawn.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSpawn.cpp)
- [game/src/net/GameAppMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp)
- [game/src/dev/DebugTarget.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/dev/DebugTarget.cpp)
- [game/src/dev/DevTargetRange.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/dev/DevTargetRange.cpp)
- [game/include/nemisis/movement/MovementSystem.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/movement/MovementSystem.hpp)
- [game/include/nemisis/movement/MovementTech.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/movement/MovementTech.hpp)
- [game/src/movement/MovementSystem.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/movement/MovementSystem.cpp)
- [game/src/movement/FacilityMotor.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/movement/FacilityMotor.cpp)
- [game/src/ui/GameMenu.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/ui/GameMenu.cpp)
- [game/src/world/AuthoredWorld.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/world/AuthoredWorld.cpp)
- [configs/game_modes/tdm_control.json](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/configs/game_modes/tdm_control.json)
- [game/include/nemisis/net/MatchRules.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/net/MatchRules.hpp)
- [game/src/net/FacilityMatchCodec.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatchCodec.cpp)
- [game/src/dev/DevRangeSession.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/dev/DevRangeSession.cpp)
- [game/include/nemisis/dev/DevRangeSession.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/dev/DevRangeSession.hpp)
- [docs/recovery/ROADMAP.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/ROADMAP.md)
- [game/src/net/FacilityMatchClient.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatchClient.cpp)
- [game/src/net/SnapshotMessages.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/SnapshotMessages.cpp)
- [tests/hosted_match.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/hosted_match.py)
- [tests/local_facility_duel.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/local_facility_duel.py)
- [tests/match_rules_tests.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/match_rules_tests.cpp)

**GPL Keywords:** `gameplay` · `GPL` · `character` · `abilities` · `attributes` · `effects` · `inventory` · `interaction` · `authority` · `studio` · `QA`

---

<a name="kapitel-16"></a>

## 📅 06.12.2026 · CORE-Audit und Planungsstand (Nemisis)

Audit 06.12.2026 · Engine Main `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game Main `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · beide Nemisis-Pins `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Codebasis der unmittelbar vorausgegangenen Fachanalyse; keine neue Implementierung oder Testausführung. Vor Arbeit erneut Revisionen/Consumer prüfen.

- **Analyse** · Tatsächliche Core/ECS/IO/Config/Threading- und Consumer-Implementierungen gelesen
- **Plan** · CORE-F01–24, CORE-00–12, CORE-P01–10, CORE-T01–34 dokumentiert
- **Umsetzung** · Alle neuen Aufgaben offen, bestehende Status unverändert
- **Abnahme** · Neue Benchmarks, Sanitizer, Worker-/SDK-/Game-/Studio-Gates noch offen

**Nachweis:** PlayerSpawn zehn Components, local Camera/Player ECS, predicted Match State Mirror, vorhandene CPU-only jthread-Importpipeline mit release/acquire + join und eigener RAII MatchPhaseTimer. Headless 59/59 Ubuntu/Windows am tatsächlichen Pin (frühere Prüfung), keine neuen Replays/Benchmarks.

- [`game/src/player/PlayerSpawn.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSpawn.cpp)
- [`game/src/GameApp.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)
- [`game/include/nemisis/GameApp.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/GameApp.hpp)
- [`game/src/net/GameAppMatch.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp)
- [`cmake/novacore-revision.txt`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/cmake/novacore-revision.txt)
- [`cmake/novacore-ui-revision.txt`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/cmake/novacore-ui-revision.txt)

**Vorhandene CI-Links:** [Engine Headless](https://github.com/YoungJibbit95/Novacore-Engine/actions/runs/47498348281) · [Game Headless](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905805) · [Studio Roundtrip](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905858).

↳ [NEM · P0 · CORE-12 · CORE-P10g · Nemisis Core-Consumer, Replay- und 6v6-Parität abnehmen](../tasks/CORE.md#nem-7f52d76a)
CORE-T14–T22/T28–T34; Game und Core-Consumer kompatibel; keine erfundene FPS- oder 6v6-Garantie.

**Nächster Review:** exakte Revisionen, Status und konkrete neue Test-/Messdateien ergänzen; keine GitHub- oder Pin-Schreibaktion ohne Freigabe.

**CORE Keywords:** `CORE` · `devlog` · `source audit` · `revision` · `open gates`

---

**🏷️ Keywords:** `Nemisis` · `devlog` · `docs`

---

<a name="kapitel-17"></a>

## 📅 06.12.2026 · Fachanalyse 10 – World & Level Technology

Audit 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game/UI-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Vor Umsetzung erneut abgleichen.

**Veröffentlichte CI-Evidenz, im vorangegangenen World-Audit anhand Job-Logs überprüft:**

| Lauf / Datum | Ergebnis | Beleg |
| --- | --- | --- |
| Novacore Ubuntu Headless · 05.12.2026 | 22/22; WorldDocument, WorldSurface, WorldJSON, Editor CPU/Input/Assets bestanden; Installed SDK Consumer 1/1 | [Job 145606474150](https://github.com/YoungJibbit95/Novacore-Engine/actions/runs/47498348281/job/145606474150) |
| Nemisis Ubuntu Headless · 04.12.2026 | 59/59 inkl. authored world | [Job 145109750763](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905805/job/145109750763) |
| Nemisis Windows Headless · 04.12.2026 | 59/59 inkl. authored world | [Job 145109750548](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905805/job/145109750548) |
| Nemisis Native Studio · 04.12.2026 | fehlgeschlagen: `Editor exited before construction`; Ursache offen | [Job 145109749214](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905858/job/145109749214) |

Kein neu ausgeführter Build oder Test. Native Software-Vulkan-/GPU-/Owner-Gates getrennt. Nysa Editor Map Test ist im CMake registriert, sein aktueller grüner nativer Lauf wurde nicht nachgewiesen. Headless Game verwendet Consumer-Pin; nicht automatisch mit Engine Main gleichsetzen.

**Neu dokumentiert:** 24 WLD-Befunde (einschließlich F23 Source Protection und F24 bewusst approximierte Terrain-Collision), 13 Phasen, 10 Agent-Packages, 36 geplante Regressionstests. 15 neue native Tasks in Nemisis; alle offen. Keine neuen Repo-Änderungen, Builds, Cooks, Benchmarks oder Editor-Starts.

- **Analyse** · Tatsächliche Source/Map/Metadata/CI-Logs ausgewertet
- **Planung** · WLD-Integration und native Abhängigkeiten dokumentiert
- **Nächster Schritt** · Baseline / Correctness und bestehende CI-Blocker reproduzieren

### Quellen
[`game/src/dev/GreyboxWorld.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/dev/GreyboxWorld.cpp) · [`game/src/net/LoreMatchLayout.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/LoreMatchLayout.cpp) · [`engine/include/novacore/world/WorldJson.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/world/WorldJson.hpp) · [`tools/assets/cook_lore_maps.py`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/assets/cook_lore_maps.py) · [`docs/NOVACORE_STUDIO_LAUNCHER.md`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/NOVACORE_STUDIO_LAUNCHER.md) · [`game/src/world/AuthoredWorld.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/world/AuthoredWorld.cpp) · [`game/src/world/AuthoredMeshes.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/world/AuthoredMeshes.cpp) · [`engine/include/novacore/physics/AuthoredCollision.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/physics/AuthoredCollision.hpp) · [`cmake/novacore-revision.txt`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/cmake/novacore-revision.txt) · [`tests/world/authored_world_tests.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/world/authored_world_tests.cpp) · [`game/src/net/MatchRules.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchRules.cpp) · [`game/src/world/NysaEditorMap.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/world/NysaEditorMap.cpp) · [`tests/nysa_editor_map_tests.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/nysa_editor_map_tests.cpp) · [`game/src/dev/DevRangeRenderScene.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/dev/DevRangeRenderScene.cpp) · [`engine/include/novacore/render/WorldMeshDraw.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/render/WorldMeshDraw.hpp) · [`game/src/GameApp.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp) · [`engine/src/assets/AssetStreamer.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/assets/AssetStreamer.cpp) · [`tools/assets/lore_maps/nysa_terrain.py`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/assets/lore_maps/nysa_terrain.py) · [`tests/greybox_collision_tests.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/greybox_collision_tests.cpp) · [`tools/assets/lore_maps/nysa_biome.py`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/assets/lore_maps/nysa_biome.py) · [`game/include/nemisis/dev/GreyboxWorld.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/dev/GreyboxWorld.hpp) · [`engine/include/novacore/world/WorldDocument.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/world/WorldDocument.hpp) · [`configs/maps/frontier-yard.world.json`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/configs/maps/frontier-yard.world.json) · [`tools/assets/cook_frontier_kit.py`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/assets/cook_frontier_kit.py) · [`assets/maps/prototypes/nysa.map`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/assets/maps/prototypes/nysa.map) · [`assets/generated/lore_maps/map_nysa_core.metadata.json`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/assets/generated/lore_maps/map_nysa_core.metadata.json) · [`assets/generated/lore_maps/map_nysa_detail.metadata.json`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/assets/generated/lore_maps/map_nysa_detail.metadata.json) · [`assets/maps/prototypes/helion.map`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/assets/maps/prototypes/helion.map) · [`docs/recovery/PROGRESS.md`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/PROGRESS.md)

Historische Logs unverändert. Nächste Fachanalyse: 11 – Advanced Audio Engine.

---

<a name="kapitel-18"></a>

## 🎧 AUD · Devlog & Quellcode-/CI-Nachweise

**Geplant** **Audit 06.12.2026**

- **04.12.2026** · Ubuntu/Windows Headless Audio Contracts bestanden; 59/59 je Suite
- **06.12.2026** · Quellcode-Audit 11 und Main-/Pin-Blobvergleich
- **06.12.2026** · AUD-Planung in bestehende Runtime ergänzt; alle neuen Aufgaben offen

### 🔬 Belegte Ausgangslage und Revisionskette

Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game/UI-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf` · Audit 06.12.2026. Nur Quellcode-/vorhandene CI-Evidenz, keine neue Implementierung, Geräte- oder Hörabnahme.

- Engine-Audio-Header und CPP sind auf Main und dem Game-Pin **bytegleich**: `AudioOutput.hpp` Blob `253e504ecf81dcf761dcdb0fb8534741096e1815`, `AudioOutput.cpp` Blob `0b5865fa7849234542309f0ed90511e84930484c`. Das bestätigt nur diese Dateien, nicht identische SDL-/Build-/Hardware-Konfigurationen.
- `nemisis_game_audio_tests` bestand in den veröffentlichten Headless-Job-Logs vom **04.12.2026** unter Ubuntu Clang (0,01 s) und Windows MSVC (0,04 s); beide Suites 59/59. Laufzeit des Tests ist keine Audiolatenz. Quellen: [CI Ubuntu Job 145109750763](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905805/job/145109750763) · [CI Windows Job 145109750548](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905805/job/145109750548).
- CMake registriert `nemisis_game_audio_tests` ohne `--device`. `deviceSmoke()` ist separater Testpfad: Open, vier Silence-Voices, gleichpriorisierte Ablehnung, höhere Priority, Play/Close/Reopen. Er wurde hier nicht neu ausgeführt; auch die CI-Nachweise bestätigen ihn nicht.
- Native Studio CI bleibt gesondert offen: [Run 47352905858](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905858), „Editor exited before construction“. Keine Audio-Ursache daraus ableiten.
- `vcpkg.json` deklariert miniaudio; Integrations-README beschreibt Paketverfügbarkeit, nicht laufenden Consumer. Kein produktiver miniaudio-, HRTF-, Acoustic- oder Voice-Chat-Consumer nachgewiesen. [`vcpkg.json`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/vcpkg.json) · [`docs/integrations/README.md`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/docs/integrations/README.md).

### 📌 Dokumentationsupdate 06.12.2026

17 neue native Nemisis-Tasks, jeweils fünf konkrete Subtasks. Die neue Planung enthält 24 AUD-Befunde, 36 geplante Regressionen und 13 Phasen. Kanonische fachübergreifende Aufgaben weiterverwendet. Kein Engine-Code, Repo, Nutzerkalender oder vorhandener Status verändert. Keine neue Build-/Device-/Hörmessung; alle neuen Gate-Tasks offen.

↳ [NEM · P0 · AUD-00 · AUD-P01b · Lokale und Match-Audio-Cues und Replay-Differenzen inventarisieren](../tasks/AUD.md#nem-d40a32e9)
AUD-T11–16, T21–25: konkrete Trace-Fixtures mit erwarteten Event-IDs und Status.

↳ [NEM · P0 · AUD-12 · AUD-P10f · Nemisis 6v6 Spatial-/Movement-Audio und Consumer-Abnahme durchführen](../tasks/AUD.md#nem-253bc594)
AUD-T21–28, T33–36: tatsächliche Spielabnahme; 165 FPS nicht aus Audiobudget ableiten.

### Quellen & Keywords (AUD)

[`game/src/GameApp.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp) · [`game/src/net/GameAppMatch.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp) · [`game/src/net/FacilityMatchClient.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatchClient.cpp) · [`game/src/net/FacilityMatchCodec.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatchCodec.cpp) · [`game/src/audio/GameAudio.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/audio/GameAudio.cpp) · [`game/src/player/PlayerAnimation.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerAnimation.cpp) · [`game/include/nemisis/player/PlayerAnimation.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/player/PlayerAnimation.hpp) · [`game/src/movement/FacilityMotor.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/movement/FacilityMotor.cpp) · [`game/include/nemisis/dev/GreyboxCollision.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/dev/GreyboxCollision.hpp) · [`game/include/nemisis/settings/GameSettings.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/settings/GameSettings.hpp) · [`game/src/settings/UserSettingsPersistence.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/settings/UserSettingsPersistence.cpp) · [`tests/game_audio_tests.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/game_audio_tests.cpp) · [CI Ubuntu Job 145109750763](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905805/job/145109750763) · [CI Windows Job 145109750548](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905805/job/145109750548)

Keywords: AUD, Audio Engine, Events, Sample Clock, Voice Lifetime, Surface Audio, Spatialization, HRTF, Acoustics, Mixer, Studio.

---

<a name="kapitel-19"></a>

## 📅 07.12.2026 · Fachanalyse 12 · STU in Nexus dokumentiert

Fachanalyse 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · beide Game/UI-Pins `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Dokumentation 07.12.2026.

**Dokumentationsstand:** 45 neue native Tasks offen, 24 Befunde, 13 Phasen, 10 Packages, 36 geplante Regressionen. Kein Engine-/Studio-Commit oder neuer Testlauf. Die bisherigen Tasks und historischen Devlogs werden nicht umgeschrieben.

- **04.12.2026 · Native CI** · Sechs erfolgreiche Schritte; Construction SDL x11 not available vor Readiness; Workspace nicht erreicht
- **06.12.2026 · Quellcode-Audit** · Main/Pin, Editor/Launcher/UI/Preview/Grip/Tests und vorhandene CI-Logs geprüft
- **07.12.2026 · Planungsstand** · STU in bestehenden Nexus Runtime/Notes/Canvases ergänzt; alle neuen Arbeitspakete offen

- **Engine Main** · b1d639714f68d0d472e1cf8e9c56786522a390ef
- **Game Main** · 2abcee7e51987c221c7bb60c9b6f2874d54ce116
- **Game und UI-Pin** · 4957f2de14a10a8a49c74bc18d77e3904e5375bf
- **ImGui** · 1.91.9b-docking · 4806a1924ff6181180bf5e4b8b79ab4394118875
- **RmlUi / FreeType** · 6.1 / 2.13.3, optionaler Game Consumer

**Nächste Handlung:** Native Startup isoliert reproduzieren (STU · P0 · STU-00 · STU-P01b · SDL-/X11-Startup-Abbruch des nativen Construction-Gates diagnostizieren); P0 Dirty/Source/Process/Input und Capability-Gates angehen. Keine neue visuelle oder Hardware-Abnahme.

↳ [STU · P0 · STU-00 · STU-P01b · SDL-/X11-Startup-Abbruch des nativen Construction-Gates diagnostizieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/STU.md#stu-a1b082a7)
STU-T01–03: reproduzierbarer grüner vollständiger Native-Lauf; kein Beweis eines Wall-/Room-Algorithmusfehlers aus dem bisherigen Abbruch.

↳ [STU · P0 · STU-00 · STU-P01c · Studio Capability- und Revisions-Preflight vor Authoring ergänzen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/STU.md#stu-1d0b022a)
STU-T04–05: inkompatibler Consumer sichtbar abgelehnt; kein automatischer Repin.

### 🔗 Quellen und Keywords · STU

Fachanalyse 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · beide Game/UI-Pins `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Dokumentation 07.12.2026.

[`tools/world_editor/CMakeLists.txt`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/CMakeLists.txt) · [`tools/world_editor/app/EditorApplication.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/app/EditorApplication.cpp) · [`tools/world_editor/document/EditorSession.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/document/EditorSession.hpp) · [`tools/world_editor/document/WorldFile.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/document/WorldFile.cpp) · [`tools/world_editor/ui/studio/StudioUi.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/ui/studio/StudioUi.cpp) · [`tools/world_editor/ui/studio/StudioDrawData.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/ui/studio/StudioDrawData.cpp) · [`tools/world_editor/ui/studio/ImGui.cmake`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/ui/studio/ImGui.cmake) · [`tools/world_editor/workspaces/StudioWorkspace.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/workspaces/StudioWorkspace.hpp) · [`tools/studio/Run-StudioValidation.py`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/studio/Run-StudioValidation.py) · [`docs/NOVACORE_STUDIO_LAUNCHER.md`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/NOVACORE_STUDIO_LAUNCHER.md) · [`docs/ui/UI_ROADMAP.md`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/ui/UI_ROADMAP.md) · [Native CI](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905858/job/145109749214)

Keywords: STU, Studio, Editor, Document, Transactions, ImGui, Preview, RmlUi, Runtime Roundtrip, Native QA.
