# 🎮 Nemisis · Development

[Gemeinsame Integration](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/README.md) · [NovaCore Engine](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/README.md) · [Nemisis](../README.md) · [NovaCore Studio](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/README.md)

Nexus-Export vom 12. Dezember 2026 · [Aktueller Abgleich](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/README.md)

Datierte Messwerte und Fortschrittsanzeigen gelten für den jeweiligen Quellstand. Die verlinkten Aufgaben enthalten die Voraussetzungen und Abnahmekriterien.

<!-- Nexus note f39c38fc-f7a5-55fb-8938-e203ed0cdcf9 · 2026-12-07T09:36:04.950Z -->

- [📊 Development · Fortschritt](#kapitel-1)
- [🏃 Movement & Gameplay](#kapitel-2)
- [🎥 First- und Third-Person](#kapitel-3)
- [🤝 Multiplayer & Match](#kapitel-4)
- [🗺️ Maps & Integration](#kapitel-5)
- [🎨 Renderer-Integration · RND-Plan](#kapitel-6)
- [📦 Asset-Consumer · AST-Plan](#kapitel-7)
- [🗂️ Arbeitsstand & Review](#kapitel-8)
- [📌 Projektkontext & Navigation](#kapitel-9)
- [🧱 PHY · Game-Integration & Collision-Verträge](#kapitel-10)
- [🏃 Fachanalyse 04 · Nemisis Movement & Input](#kapitel-11)
- [📚 Quellen & Belege](#kapitel-12)
- [🌐 NET · Networking & Hit Registration — Deep Dive 05](#kapitel-13)
- [🖥️ Bereich 06 · SRV — Dedicated Server Technology](#kapitel-14)
- [🦴 Bereich 07 · ANM — Advanced Animation & Rigging Technology](#kapitel-15)
- [🎮 Bereich 08 · Advanced Gameplay Framework](#kapitel-16)
- [🎮 GPL · Nemisis Gameplay — tatsächliche Consumer und Migration](#kapitel-17)
- [🧩 Native GPL-Arbeitspakete](#kapitel-18)
- [🧩 Fachanalyse 09 · Core Engine & ECS Technology](#kapitel-19)
- [🗺️ WLD · World & Level Technology – Development](#kapitel-20)
- [🎧 AUD · Development · Advanced Audio Engine](#kapitel-21)
- [🛠️ Fachanalyse 12 · STU · Nemisis-Integration](#kapitel-22)

> **🛠️ Fachanalyse 12 · STU ergänzt**
>
> 12/14 Fachbereiche analysiert und dokumentiert; kein Engine-Fertigstellungsgrad. Neuer STU-Abschnitt weiter unten. 45 neue native Tasks offen. Frühere Fachwidgets bleiben historische Momentaufnahmen.

> **🎧 Fachanalyse 11 · AUD ergänzt**
>
> 11/14 Fachbereiche analysiert und dokumentiert; kein Engine-Fertigstellungsgrad. Neuer AUD-Abschnitt weiter unten. 52 neue native Tasks offen; frühere Fachwidgets bleiben historische Momentaufnahmen.

> **🗺️ Fachanalyse 10 · WLD ergänzt**
>
> 10/14 Fachbereiche analysiert und dokumentiert; kein Engine-Fertigstellungsgrad. WLD-Abschnitt in dieser Note weiter unten. Alle neuen Tasks offen; frühere Fachwidgets bleiben historische Momentaufnahmen.

**Competitive Arena FPS · Movement, Gunplay, Teamplay und Präsentation** · Stand **5. Dezember 2026**

- **Offene GitHub-Issues** · 1
- **Offene Draft-PRs** · 2
- **Match-Gate** · 2 echte Clients

**Idee**  **Geplant**  **In Development**  **In Prüfung**  **Merge belegt**

> **🎯 Nächster Meilenstein**
>
> Ein vollständiges autoritatives Match mit zwei echten Clients. Windows und Linux sind die ersten Zielplattformen.

> **🏃 Fachanalyse 04 · MOV jetzt dokumentiert**
>
> Der neue MOV-Abschnitt steht weiter unten in dieser Note. Frühere RND-/AST-/PHY-Metriken und Fortschrittsbalken bleiben dokumentierte Momentaufnahmen; der aktuelle Analysefortschritt ist 4/14. Umsetzung und technische/Owner-Abnahme offen.

> **🌐 Fachanalyse 05 · NET jetzt dokumentiert**
>
> Neuer NET-Abschnitt weiter unten. 5 von 14 Bereichen analysiert und dokumentiert; kein Engine-Fertigstellungsgrad. Frühere RND-/AST-/PHY-/MOV-Statuswidgets sind historische Momentaufnahmen. Alle neuen NET-Aufgaben sind offen.

> **🖥️ Fachanalyse 06 · SRV ergänzt**
>
> Neuer SRV-Abschnitt weiter unten. 6/14 Fachbereiche dokumentiert. Alle neuen Tasks offen; ältere RND/AST/PHY/MOV/NET-Widgets sind historische Momentaufnahmen.

> **🦴 Fachanalyse 07 · ANM ergänzt**
>
> Neuer ANM-Abschnitt weiter unten. 7/14 Fachbereiche dokumentiert; neue Aufgaben offen. Frühere RND/AST/PHY/MOV/NET/SRV-Widgets sind historische Momentaufnahmen.

> **🎮 Fachanalyse 08 · GPL ergänzt**
>
> 8/14 Fachbereiche analysiert und dokumentiert. Kein Engine-Fertigstellungsgrad. Neuer GPL-Abschnitt weiter unten; alle neuen Aufgaben offen. Frühere Fachwidgets bleiben historische Momentaufnahmen.

> **🧩 Fachanalyse 09 · CORE ergänzt**
>
> 9/14 Fachbereiche analysiert und dokumentiert; kein Engine-Fertigstellungsgrad. Neuer CORE-Abschnitt in dieser Note weiter unten. Alle neuen Tasks offen, bisherige Fachwidgets bleiben historische Momentaufnahmen. CORE ist gemeinsamer ECS-/Job-/Memory-/Lifecycle-Unterbau.

---

<a name="kapitel-1"></a>

## 📊 Development · Fortschritt

- **🧪 Nysa Referenz-Roundtrip (#98, Merge)** · 100 %
- **🧗 Traversal-Paket (#99, Merge)** · 100 %
- **🏃 Ledge-Kurs (#127, Merge)** · 100 %
- **🤝 Vollständige manuelle Zwei-Client-Abnahme (Nachweis offen)** · 0 %

> **📏 So liest du die Prozentbalken**
>
> 100 % · Der hier benannte Merge ist dokumentiert.
> 0 % · Der benannte Abnahmenachweis liegt noch nicht vor.
> Die Werte sind Momentaufnahmen, keine Schätzung des Gesamtfortschritts. Native Task-Karten zeigen den tatsächlichen Aufgabenstatus; Checklisten sind separate, editierbare Prüfprotokolle.

---

<a name="kapitel-2"></a>

## 🏃 Movement & Gameplay

- **🧗 Mantle-Sweep und Slide → Sprint · #99** · Merge belegt
- **🏃 Landebuffer, Kamera, Ledge-Kurs und Rampen-Slide** · Merge belegt
- **🎮 Spielgefühl in realen Routen** · Weiter prüfen

Mantle, Slide→Sprint, gepufferte Landung, Kamerafix, Ledge-Kurs und Rampen-Slide sind als abgegrenzte Merges dokumentiert.

---

<a name="kapitel-3"></a>

## 🎥 First- und Third-Person

- **🎥 FP26 · dokumentierte Baseline** · Vorhanden
- **🦴 Observer-Landung · #129** · Draft / in Prüfung
- **🖐️ First-Person Wallrun-Kontakt · #130** · Draft / in Prüfung
- **🧩 Asset-, Pose- und Socket-Review · Issue #6** · Offen

Die beiden Drafts brauchen native Gameplay-Belege. Issue #6 wird nach dem noch offenen Pose-/Socket-Umfang triagiert.

### ✅ Nächste konkrete Aufgaben

↳ [NEM · Draft #129 · Native Observer-Landung belegen](../tasks/BASE.md#nem-0e21a7a3)
[#129](https://github.com/YoungJibbit95/Nemisis/pull/129) ist offen/draft. Offline Pose-Messwerte vorhanden, bisheriger echter 2-Client-Run zeigte keine Landing-Transition. Remote A1 gezielt airborne→grounded bringen, Pose, Waffe und Telemetrie aufnehmen, dann Review.

↳ [NEM · Draft #130 · First-Person Wallrun-Kontakt prüfen](../tasks/BASE.md#nem-d018da23)
[#130](https://github.com/YoungJibbit95/Nemisis/pull/130) ist offen/draft. Native Aufnahme Ein-/Austritt und Unterbrechung an erreichbarer linker Wand; rechte Hand hält Weapon-Grip, keine ungewollte Kameraänderung. Erst nach echter Gameplay-Evidenz reviewen.

---

<a name="kapitel-4"></a>

## 🤝 Multiplayer & Match

- **🤝 Facility mit zwei echten Clients** · Manuelle Abnahme offen
- **🖥️ HUD, Timer, Score und Match-Replikation** · Konsistenz prüfen
- **👥 Langfristiges 6v6** · Nach Match-Gate entscheiden

Das nächste Produkt-Gate ist eine vollständige manuelle Runde mit zwei echten Clients. Ein lokaler Bot-Run ersetzt das nicht.

### ✅ Nächste konkrete Aufgaben

↳ [NEM · P0 · Reproduzierbaren vollständigen Match-Test erstellen/prüfen](../tasks/BASE.md#nem-7893fa02)
Facility: zwei reale Clients, autoritativer Server; primary/sidearm, Schaden, Tod/Respawn, Match-Ende, HP/Ammo/Score/Timer konsistent. Vorhandene Tests inventarisieren, fehlende Lücken gezielt ergänzen.

↳ [NEM · P0 · Facility mit zwei echten Clients manuell abnehmen](../tasks/BASE.md#nem-e09692a3)
Kompletter realer Durchlauf, nicht lokale Bots. Matchzustand auf beiden Clients vergleichen, Hit-/Audiofeedback, Respawn und Endscreen dokumentieren.

---

<a name="kapitel-5"></a>

## 🗺️ Maps & Integration

- **🧪 Nysa-Referenz und Nysa-3-Roundtrip** · Integriert
- **🗺️ Facility vor Nysa und Helion** · Match-Gate
- **🔗 Beide Pins 4957f2de; #128 noch nicht im Consumer** · Abnahme offen

Nysa ist der gemeinsame Editor-/Spiel-Prüfpfad. Weitere Karten erst nach der Facility-Abnahme bewerten.

---

<a name="kapitel-6"></a>

## 🎨 Renderer-Integration · RND-Plan

**Engine-Technologie**  **Consumer-Arbeit offen**

NovaCore owns die Render Scene, GPU-Ressourcen, Streaming, Material-/Licht-/VFX-Mechanismen. Nemisis owns Game Policy und Content. Der Quellcode-Audit am Game-main `2abcee7` zeigt `GameApp.cpp` (~2.877 Zeilen), `DevRangeRenderScene.cpp` (~2.432 Zeilen), `RenderTuning.cpp` und `DevAssetBindings.cpp` als wichtige Integrationspunkte. Keine neue Vulkan-Implementierung im Spiel.

- **WorldPresentation** · Statische Map Instances, Dirty Updates und Asset Handles
- **CharacterPresentation** · Remote Poses, Skinning/LOD, stabile Gegner-Silhouetten
- **FirstPersonPresentation** · Eigene FOV/Depth, Hände, Waffen, Motion Vectors, hohe Residency-Priorität
- **GameplayEffects** · Events an generische Particle-/Decal-/Light-Systeme
- **CameraPresentation / SettingsBridge** · Render Tuning, Quality Tiers, Input-Latenz und native HUD-Auflösung

Vorgeschlagene Struktur `game/src/render/{GameRenderScene,WorldPresentation,CharacterPresentation,FirstPersonPresentation,GameplayEffects,RenderSettingsBridge,CameraPresentation}.cpp` erst im kleinen Consumer-Slice ausbauen. Assets und Map-Gameplay nicht ungefragt verändern.

↳ [NEM · P1 · RND-08 · Nemisis-Render-Consumer schrittweise auf Engine-Verträge umstellen](../tasks/RND.md#nem-c7c82d17)
GameApp.cpp und DevRangeRenderScene.cpp entflechten: World/Character/FirstPerson Presentation, Camera, Effects, SettingsBridge. RenderTuning und AssetBindings an stabile Engine-Handles/Scene-Updates anbinden. Gameplay/Map/Visual Style bleibt Game; keine Vulkan-Duplikate. Test am exakten Kandidaten, Produktionspin nur separat freigeben.

---

<a name="kapitel-7"></a>

## 📦 Asset-Consumer · AST-Plan

- **GameApp::updatePlayableResourceLoading** · CPU-Import per jthread/StopToken, Publish und GPU-Registration im Main Thread vorhanden.
- **DevAssetBindings::bindAssets** · Metadaten und vollständige GLB-Daten; separate Spiel-spezifische Filter für col_/hitbox_/FP.
- **GameAssetCatalog** · Manifest und Registry; zusätzliche Mounts lehnen Duplikate ab.
- **AuthoredMeshes** · 256 Variant-Ressourcen, 2M Vertices/6M Indizes, 256 MiB encoded Images; Geometry-/Tiling-Keys können duplizieren.
- **StageRuntimeData.cmake** · Kopiert große Asset-Verzeichnisanteile, keine präzise Shipping-Closure.

**Ziel:** Native Engine LoadPlans und typed handles statt zweitem Game-Asset-Manager. Bestehenden Loading-Screen, StopToken und CPU/GPU-Trennung erhalten; `DevAssetBindings` behält nur game-spezifische Regeln. Charakter-/Item-/Map-IDs und Pflichtassets bleiben Nemisis. Generische Source-Validation aus Readiness/Candidate-Cooks in Engine überführen, ohne Spielinhalte zu verlagern.

### 🏃 Match-Critical Content

Vor Matchbeginn Kollision, Hitbox/Query-Daten, essentielle Items und Gegner-Basis verfügbar (T0). Visuelle Detailstufen dürfen dynamisch streamen, aber Physics oder faire Sichtbarkeit nicht verändern. Separate Client-/Server-Content-Closure; reine visuelle Texturänderung verändert nicht den Gameplay-Kompatibilitäts-Hash. Kein unkontrolliertes Gameplay-/Collision-Hot-Reload im Match.

↳ [NEM · P0 · AST-09 · AST-P06 · Game-Asset-Loading an gemeinsame Engine-Verträge migrieren](../tasks/AST.md#nem-04d2ce63)
AST-P06 · Gemeinsamer Engine-Loader, Map-Wechsel/Cancel, Match readiness und Nysa/Facility-Roundtrip.

↳ [ENG · P0 · RND-02 · Asset-Streamer mit I/O, Decode und Residency verbinden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/RND.md#eng-94def849)
RND-02/AST-07 · Shared Scheduler, kein Game-spezifischer zweiter Worker-Pool.

↳ [ENG · P0 · RND-02 · Mip- und Geometry-Residency unter VRAM-Druck steuern](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/RND.md#eng-c963a833)
RND-02/AST-08 · Match-critical Pinning und schnelle Kamerabewegungen.

↳ [ENG · P0 · AST-02 · AST-P03 · Shared Geometry ohne Material-/Tiling-Kopien](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AST.md#eng-aff4cbc1)
Engine Shared Geometry · Material-/Tiling-Variante erzeugt keine zweite Geometry-Ressource.

---

<a name="kapitel-8"></a>

## 🗂️ Arbeitsstand & Review

- **Backlog** · Facility 2-Client-Abnahme
- **Backlog** · UI/Match-Sync
- **Backlog** · Asset-Pose-Review
- **Doing** · GitHub-Drafts #129 / #130 (PR-Status)
- **Review** · Nysa-3 Consumer-Regression
- **Review** · physischer Playtest
- **Done** · #98 Nysa
- **Done** · #99 Traversal
- **Done** · #118/#122/#127/#131 Movement
- **Done** · #135 Nysa-3

*Momentaufnahme. Die nativen Task-Karten in den Fachbereichen sind das operative Statusregister.*

### ✅ Board pflegen

- [ ] Offene Abnahmen mit aktuellen Pins abgleichen
- [ ] Nächste begrenzte Aufgabe priorisieren
- [ ] Devlog und Status nach Review aktualisieren

---

<a name="kapitel-9"></a>

## 📌 Projektkontext & Navigation

**Competitive Arena FPS · Pre-release · langfristig 6v6 · Windows/Linux.**
Die kurzfristige Freigabe ist ein vollständiges autoritatives Match mit zwei echten Clients; nicht mit den bestehenden lokalen/botgestützten Routen verwechseln.

**Main:** `2abcee7e` · Engine-Pins siehe Integrationsregister.

**Aktuelle offene GitHub-Arbeit:** Issue [#6](https://github.com/YoungJibbit95/Nemisis/issues/6) (First-person, Sockets, playable polish), Drafts [#129](https://github.com/YoungJibbit95/Nemisis/pull/129) (Observer-Landung), [#130](https://github.com/YoungJibbit95/Nemisis/pull/130) (Support-Hand/Wandkontakt). Keine anderen offenen PRs im abgerufenen Stand.

**Navigation:** Im Canvas zu „01 · Roadmap“, „01 · Bugs & Regressionen“, „01 · Ideenparkplatz“, „01 · QA & Playtest“, „01 · Devlog & Quellen“ springen. Statuspflege über echte Aufgaben. Kanban hier ist eine lesbare Startansicht, keine Live-Ansicht.

- 🎮 Movement & Combat
- 🎥 First/Third Person
- 🌐 Match & Replication
- 🗺️ Maps & Content
- 🧪 QA / Playtest
- 💡 Ideen

---

<a name="kapitel-10"></a>

## 🧱 PHY · Game-Integration & Collision-Verträge

**Quellcode-Audit 05.12.2026** **Consumer-Abnahme offen**

**Game-Pfad:** `GameApp::onFixedTick` → `movement::stepFacilityMotor` → `MovementSystem::simulate` → `resolveGreyboxPlayerCollision` → `PhysicsWorld::sweepCharacter/resolveCharacter`. Im Match `MatchArena::simulate` benutzt denselben Facility Motor; `FacilityMatchClient` verwendet ihn auch für Prediction/Reconciliation. Rigid-Body-Fixture ist optional (`DevRangeRigidBodies`), nicht allgemeiner Multiplayer-Prop-Solver.

- **PHY-F03 · Motor** · Engine stepCharacterMotor und Game MovementSystem getrennt; gemeinsamer Desired/ResolvedMotion-Vertrag, Game behält Tuning
- **PHY-F04 · Moving support** · GreyboxCollision setzt Sweep deltaSeconds nicht; dt=0 im Adapter. Support velocity/anchor und start/target pose weiterreichen
- **PHY-F13 · Stance** · Standing 1,80 m, radius 0,42 m, crouch 1,33 m (Engine-Default 1,20 m); canStandFromCrouch, Sliding-Ausnahme prüfen
- **PHY-F09 · Query Geometry** · DevTargetRange/MatchRules AABB Occlusion vs geneigte KCC-Rampen; kanonische statische Query-API konsumieren
- **PHY-F16 · Authored World** · MeshInstances im geprüften Game-Pfad dekorativ, kein automatischer Collider; explizite gekochte Proxy-Rollen nutzen

**Moving/kinematic:** Jolt Player Proxy ist aktuell stehende Capsule mit kinematischer Zielposition nach resolved movement, schiebt sechs Testkisten ohne Feedback; feste Höhe und Stance-aware Proxy als Prüfpunkt. Support Carry/Jump Inheritance sind Engine-Mechanismen, gewünschte Inheritance/Tuning sind Game-Policy. Bei moving walls/rotating supports Start-/Target-Pose und Tickreihenfolge beachten, nicht doppelt fortschreiben. Keine Player-Pair-Collision in Match ohne Owner-/Game-Entscheidung.

**Match:** 60 Hz, `maxRewindTicks=12` (200 ms), `maxMatchPlayers=12`. History speichert feet, yaw, heightScale, spawnTick, alive. `advanceMatch` simulates all, records, then resolves virtual hit queries. Geometrie und bestätigter Zustand aus PHY; konkrete Fairness-/Zeit-/Damage-/Netcode-Policy später in NET. Range, private bots und Match verwenden denselben kanonischen static query contract. Render LOD/cosmetic animation darf keine autoritative Query-Geometrie implizit verändern.

**Map/Asset:** `AuthoredWorld.cpp` prüft 4096 Objektlimit, genau einen Spawn und Box clearance; WorldMeshInstance nur Deko. Engine `AuthoredCollision.cpp` besitzt Box-Proxies (orthogonal/yaw, 1..256), aber nicht automatisch im untersuchten Game-Pfad integriert. AST-05/06 liefert Cooked Collision/Server closure; PHY-10 lädt und validiert, Nemisis migriert tatsächliche authored consumer. Keine alte Map durch sichtbare Geometrie automatisch blockieren. Nysa-/Helion-Roundtrip, Spawn/Wand/Öffnung, sichere rotations und explicit no-collision Deko.

↳ [NEM · P0 · PHY-01 · PHY-P02a · dt und Support-Informationen durch Facility/Greybox reichen](../tasks/PHY.md#nem-5cb2cd1d)
Expliziten Tick/dt sowie Support-ID, Kontaktpunkt, Normalen und Oberflächengeschwindigkeit durch Query-/Result-Adapter führen. Start-/End-Pose-Semantik mit PHY-05 abstimmen. Statische Legacy-Pfade und Game-Policy erhalten. Kein doppeltes Advance; bei vorhergesagten und autoritativen States gleiche Semantik.
Abnahme: Engine und Nemisis mit festem dt an beweglicher Wand vergleichen; Gemeinsames FacilityMotor-Replay und MatchArena-Consumer am exakten Pin.

↳ [NEM · P0 · PHY-09 · PHY-P03 Consumer · Range/Match auf gemeinsame World Queries migrieren](../tasks/PHY.md#nem-f82fb27b)
Gemeinsamen statischen Query-Vertrag aus PHY-P03 konsumieren; zunächst dual trace in QA, keine stillen Änderungen von Hit-/Miss-Semantik. Range, Bot-Sichtprüfung und Match-Consumer konsistent auf kanonische Collision Revision. Historische dynamische Query später über PHY-09, Gameplay- und Zeit-/Netzwerkpolitik in NET separat.
Abnahme: Rampen-/OBB-/Öffnungs-Fixtures: Legacy vs kanonisches Query-Ergebnis dokumentieren; Keine Änderung der Match-Regeln oder Rewind-Fenster ohne NET-/Owner-Gate.

↳ [NEM · P0 · PHY-10 · Authored Collision Proxy Roundtrip und gemeinsamen Facility-Motor integrieren](../tasks/PHY.md#nem-2383a676)
Game konsumiert gekochte Collider/Query Assets aus Engine und authored world; keine automatische unsichtbare Kollision für Deko. Spawn Clearance über echte Query. Gemeinsame Engine Stance/Support/ResolvedMotion schrittweise in FacilityMotor, GameApp/MatchArena/Prediction. Stance-aware Proxy nur nach Vertrag; alte World JSON kompatibel halten.
Abnahme: Nysa/Helion authored map mit explizitem Proxy, Wand/Öffnung, Rotationen; Kein voreiliger Produktionspin-Wechsel; bestehender Nysa-Roundtrip bleibt Acceptance.

↳ [NEM · P1 · Movement-Lab: Mantle, Slide, Rampen und Kamera](../tasks/BASE.md#nem-f70610b7)
Bestehende Movement-Lab-Regression, nicht duplizieren.

---

<a name="kapitel-11"></a>

## 🏃 Fachanalyse 04 · Nemisis Movement & Input

**Game-Policy und Spielgefühl.** Der vorhandene fortgeschrittene Motor ist wertvoll: Ground/Air Acceleration, Coyote, Jump-/Slide-/Double-Jump-Buffer, HoloStep, Sliding, Dash, Wallrun/Walljump, Mantle, Crouch, Hard Landing und MovementTechCues sind implementiert. Die Aufgabe ist nicht, alles neu zu bauen, sondern die Mechaniken zuverlässig zu kombinieren und ihre Zustands-/Collision-Verträge zu vereinheitlichen. Generische Input- und Motor-Technologie wird in NovaCore entwickelt; kein zweiter KCC neben PHY.

**Geplant**  **Audit der Main-Revision**  **Playtest offen**

- **Motor** · ~724 Zeilen | MovementSystem.cpp, physische Zeilen
- **Modes** · 6 | Grounded/Airborne/Sliding/Dashing/WallRunning/Mantling
- **Render-Ziel** · 165 FPS | Simulation heute 60 Hz

### 🎯 Originalwerte als Baseline, nicht automatisch verändern

| Locomotion | C++-Default |
| --- | ---: |
| Walk / Sprint / Tactical Sprint / Crouch | 5,2 / 7,4 / 8,6 / 3,1 m/s |
| Ground Acceleration / Turn / Deceleration | 46 / 68 / 38 m/s² |
| Ground Friction / Stop Speed | 9,5 s⁻¹ / 1,25 m/s |
| Jump Velocity / Gravity | 7,35 m/s / −22 m/s² |
| Air Accel / Counter / Control | 17 / 26 / 0,42 (Counter JSON 25) |
| Air Wish Speed / Drag / Global Cap | 8,2 m/s / 0,08 / 13 m/s |
| Coyote / Jump Buffer / Double Jump Buffer / Slide Buffer | 100 / 120 / 160 / 160 ms |
| Crouch enter / exit | 80 / 110 ms |
| Hard Landing / Recovery / Control | 8,5 m/s / max. 160 ms / 0,68 |

`MovementTuning.hpp` und `configs/movement/player_movement.json` sind nicht ganz identisch: Air Counter Acceleration C++=26, JSON=25. `GameApp::applyConfig("movement")` lädt JSON, `MatchArena` benutzt im geprüften Konstruktor seinen default-constructed `motor_`. Profile-Parität und validierter Profile Hash sind daher MOV-09-Pflicht. `maxPositionError=0,35` ist ein Config-Wert, keine belegte vollständige Servervalidierung.

### 🔀 State-, Intent- und Transition-Verträge

`MovementSystem::simulate` berechnet Tuning, Timer, Abilities und Position; `FacilityMotor::stepFacilityMotor` löst Collision und weitere State-Wechsel danach auf. Das gemeinsame Ziel ist Support separat von locomotion/stance/traversal/ability. Dashing gilt heute als grounded-like; Boden-/Luft-Transition kann Dash vor Ende der Duration abbrechen. Grounded Time und Airborne Time werden bei deaktiviertem `legacyFloor` anders aktualisiert. Timer erst nach bestätigtem Support/Ability-State finalisieren.

| Transition | Zielvertrag (Owner-Balance offen) |
| --- | --- |
| Sprint → Slide | Entry-Momentum erhalten, nicht auf Inputrichtung springen |
| Slide → Jump | Slide Jump Boost und validierte Stance |
| Slide → Locomotion | tatsächlicher Support und Clearance bestimmen Exit |
| Ground/Air → Dash | Ability aktiv, Support bleibt unabhängig |
| Wallrun → Jump | Wall Jump und eindeutiger Detach |
| Air → Mantle | gültiger Candidate und sichere Pfade |
| Mantle → blocked | kontrolliert abbrechen, keine Teleportation |
| Land → buffered Jump/Slide | einmalige Intent-Consumption auf bestätigtem Kontakt |

Ein Space-Press wird derzeit als Jump/DoubleJump/Mantle gemappt. B auf Gamepad kann Dash und Slide gleichzeitig anfordern. Das sind kontextabhängige Aktionen, keine drei separaten physischen Eingaben. Stable Intent ID, Verbrauch, Zeitfenster und explizite Priority; gewünschte Kombinationen nach Owner-Freigabe. Die Engine stellt generischen Resolver bereit. Kein Animationsclip erzwingt künstliche zusätzliche Eingabelatenz.

↳ [NEM · P0 · MOV-02 · MOV-P04 · Support, Locomotion, Stance, Traversal und Ability State entkoppeln](../tasks/MOV.md#nem-386832c1)
Expliziten Support State führen; Dash als orthogonale Ability Phase mit Duration/Cooldown; MovementMode als kompatible abgeleitete Legacy-Ansicht. Definierte Transition Priorities und Reason Codes, Eingabe- und Charge-Verbrauch. Serializer-Kompatibilität mit MOV-09 koordinieren. Kein stiller Balance-Wechsel.

↳ [ENG · P0 · MOV-02 · Deterministischen Movement Intent-/Transition-Resolver entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/MOV.md#eng-3abe4eb1)
Eindeutige Intent Tickets mit sequence, createdTick, expiresTick, consumed; priorisierte Transition Requests mit reason/priority/charge semantics. Engine kennt generische Operationen; Game legt exklusive oder ausdrücklich kombinierbare Aktionen fest. Snapshot und Replays speichern konsumierte IDs. Input-Epoch berücksichtigt Reset.

↳ [NEM · P0 · MOV-01 · Ground-/Air-Timer und Landing-Buffer aus bestätigtem Support ableiten](../tasks/MOV.md#nem-33838504)
Timer erst nach bestätigtem Support fortschreiben; Coyote startet beim Support Loss, Buffer konsumiert exakt einmal beim zulässigen Landing/Jump. Analytischer Boden als Fixture, nicht zweite Gameplay-Policy. GroundedTime/AirborneTime und Hard Landing anhand bestätigtem Zustand, Deckenkontakt und normal-relativer Impact Velocity.

---

### 🏁 MOV-01/03 · Konkrete Momentum- und Richtungsprobleme

- Ground Deceleration 38 hat gegenüber Acceleration 46/Turn 68 durch max() keine eigenständige Wirkung. Separate Braking/Turning/Longitudinal-Parameter. Reibung ohne Input wie gehabt zunächst als Legacy.
- Global horizontal cap 13 wird **nach** position integration angewandt. Beispiel 8,6 + 9 = 17,6 m/s; pro 60-Hz-Tick 29,3 cm statt 21,7 cm, Differenz ~7,7 cm ohne Collision. Hard Cap vor Displacement prüfen; externe Support-Bewegung gesondert.
- `clipGreyboxVelocity` setzt X/Z bei bestimmten Kontakten auf null, auch wenn tangentiale Komponente zulässig ist. `RampWallResponse.hpp` besitzt bereits Projektion. PHY-04 liefert gemeinsame normal-/manifoldbasierte Response, Game konsumiert sie. Keine zweite axis-zero correction.
- `commandRelativeToView` rotiert und clampt danach je Achse. Bei lokal (1,1) und yaw 20°: (-0,598, 1,282) → (-0,598,1), Richtungsfehler. Vor Rotation auf unit disk normalisieren, magnitude erhalten. Keine ungeprüfte Änderung der +Z-Forward/-X-Right-Konvention.
- Air Acceleration entlang Wish Direction, Air Control erhält Betrag bei positiver Alignment; Gegenrichtung kann zusätzliche Counter Accel erhalten. Wish Speed 8,2 ≠ absolute Geschwindigkeit. Retained Momentum nach Slide/Dash/Wallrun nicht automatisch hart auf Ground Target zurücksetzen; Soft Cap und Retention als profilabhängige, gemessene Designentscheidung.

- [ ] Glancing Wall und oblique corner erhalten zulässige Tangentialkomponente
- [ ] Speed Cap vor Movement Integration in Local und Match
- [ ] Yaw-sweep diagonaler Inputs und analoger Betrag
- [ ] Ground/Air-Accel und Braking Kurven getrennt messbar

↳ [NEM · P0 · MOV-01 · MOV-P03a · Speed Cap vor Displacement und Dash-Facing absichern](../tasks/MOV.md#nem-9036edb2)
Pre-Integration-Hard-Cap für motor-eigene horizontale Bewegung festlegen, explizite externe Support-/Gameplay-Impulse im Vertrag unterscheiden. Dash-Richtung aus Input, aktuellem Momentum oder horizontaler Blickrichtung gemäß konfiguriertem Profil; Legacy-Fallback nur bewusst. Keine neue Fähigkeit oder höhere Cap ohne Owner.

↳ [NEM · P0 · MOV-01 · MOV-P03b · Lokale Eingaben vor World-Rotation normalisieren](../tasks/MOV.md#nem-eecea75a)
Lokalen Input auf Unit Disk begrenzen, Analog Magnitude erhalten, dann orthonormale Basis anwenden; keine component-wise Sättigung nach Rotation. Gemeinsamer Vertrag mit InputAction-Adapter und Match sanitize. Heading-Konvention beibehalten: gameplay +Z, Kamera-right −X bei yaw 0.

↳ [NEM · P0 · MOV-01 · MOV-P03c · Gemeinsame PHY Contact Response im Game konsumieren](../tasks/MOV.md#nem-dbaaf5be)
Kanonische bestätigte Velocity/Manifold aus PHY-04 konsumieren; Game-Clip nur bis zur kompatiblen Migration. Tangentiales Momentum bei obliquen Kontakten erhalten, relative Oberflächengeschwindigkeit berücksichtigen. Keine zweite Engine-Collision-Implementierung, kein blindes Ignorieren aller Kontakte während Wallrun.

### 🦘 MOV-04 · Jump, HoloStep, Stance & Landing

**Jump:** erster Launch 7,35 m/s, gravity −22 bereits im selben Tick. Kontinuierlich etwa 1,23 m Apex / 0,334 s bis Apex / 0,668 s Flugzeit; diskrete semi-implizite Simulation explizit messen. Coyote 100 ms, Jump Buffer 120 ms, Double Jump Buffer 160 ms. Legacy Floor konsumiert gebufferten Landing Jump direkt; authored collision muss denselben Intent-Vertrag benutzen. Keine künstliche Jump-Freigabe durch Dashing in der Luft. Terminal Fall Speed/Moving Support gemäß PHY. Jump Height/Apex-Designer und variable Gravity nur nach Tests.

**HoloStep ist eine echte eigene Mechanik:** `throwHoloStep` startet Energieplattform relativ zur Position (forward 0,90 m, right 0,18 m, y 1,47 m); initial velocity = player velocity −8,5 forward −2,5 right −23 y. `advanceHoloStep` integriert Gravity, prüft interpolierten Höhen-Crossing relativ zu den Füßen und Offset ≤0,50 m, max flight age 0,20 s; bei gültigem Kontakt vertikale Velocity=7,15 m/s, sonst Cancel. `hasDoubleJump` wird bei Throw verbraucht. Motor prüft aktuell geplante statt nach Physics bestätigte Fußbewegung. Eigene HoloStepAbility mit release, charge, trajectory, contact, launch, cancellation, events; ausgewertete relative Bewegung aus confirmed path. Optionale Rest-Tick-Integration verändert Verhalten und benötigt eigene Replays und Freigabe. Mantle/Wallrun/Collision während Flugphase und Cooldown prüfen.

- **Release** · autoritative Pose und validierter Jump Intent
- **Flight** · fixed tick, Plattformzustand und relative Bewegung
- **Contact** · bestätigte Fußtrajektorie und Support-Radius
- **Launch/Cancel** · einmaliger Impuls oder definierter Abbruch
- **Feedback** · EnergyPlatform / Animation Cue über Event-ID

**Stance:** Game radius=0,42 m, standing=1,80 m, crouch=1,33 m (Engine default 1,20 m). Aufstehprüfung im Facility Motor unter bestimmten Modi; Sliding ist ausgenommen. PHY-01/05 liefert bestätigte Capsule Height und Clearance; Game liefert Stance Target. Kamera/Hitbox/Animation benutzen bestätigte Werte, Feet bleiben fest. Tests Slide Exit unter niedriger Decke, Landing Stand-Up und schräge Decken. Hard Landing mit 8,5 m/s Schwelle, max 0,16 s Recovery und control scale 0,68. Confirmed Landing Event mit relativer Impact Severity, Camera Landing Kick getrennt; buffered Landing-to-Slide erhalten.

↳ [NEM · P0 · MOV-04 · Jump Intent, Coyote, Landing Jump und Vertical Profile vereinheitlichen](../tasks/MOV.md#nem-88ef53ca)
Jump aus bestätigtem Support und Intent Ticket. Terminal Fall Speed/Support aus PHY. Analytisches h=v²/(2g), t=v/g als Designhilfe; diskreten semi-impliziten Integrator testen. Variable Height/Falling Gravity/Apex erst evaluieren, nicht still ändern.

↳ [NEM · P1 · MOV-04 · MOV-P08b · HoloStep als eigene bestätigte Movement Ability extrahieren](../tasks/MOV.md#nem-e3422e53)
Release, Charge, Flugbahn, Kontakt, Cancel und Launch als eigene Ability. Relative crossing auf bestätigtem swept feet path auswerten, bei Kollision/Traversal invalidieren. Subtick-Restintegration als separaten Kandidaten testen, nicht als Refactor; erhaltene Lore-/Animation-Cues über Event IDs.

↳ [NEM · P0 · MOV-04 · Bestätigte Stance Height und Landing Events in Nemisis übernehmen](../tasks/MOV.md#nem-9a71f2a1)
Vorhandene PHY-01 Stance Clearance konsumieren. Desired Stance, confirmed height/fraction, blocker reason und feet origin; Camera, Hitbox und Animation erhalten bestätigte Daten. Landing Severity aus relativer Aufprallgeschwindigkeit, separate Präsentation; keine doppelte Physik.

---

### 🛝 MOV-05 · Advanced Slide, Dash und Wallrun

| Slide | Default |
| --- | ---: |
| Entry / Impulse / Max / End | 4,2 / 2,6 / 11,5 / 4,0 m/s |
| Friction / Steering | 7 / 8 m/s² |
| Duration / Cooldown / Buffer | 0,90 / 0,25 / 0,16 s |
| Slide Jump Boost | 2,5 m/s |

`tryBeginBufferedSlide` übernimmt aktuelle Velocity-Richtung, begrenzt Speed, setzt crouchFraction=1. Friction startet im nächsten Tick. Slope-aware `applySlideGravity` projiziert Gravity horizontal auf Support Plane und begrenzt Slide Speed. Erhalten; Surface-Type/Traction aus PHY/AST einbinden. Ideales flaches Modell bei 8,6 Entry → 11,2 m/s, Dauer min(0,9,(11,2−4)/7)=0,9 s, Distanz 11,2×0,9−0,5×7×0,9²≈7,25 m. Diskrete und tatsächliche Collision-Abweichungen messen. Carving, Gegenlenken/Braking, Momentum retention, Slide Jump/Slide Exit und niedrige Hindernisse prüfen.

**Dash:** impulse 9 m/s, duration 180 ms, cooldown 800 ms, steering 3 m/s². Der aktuelle Dashing-Mode wird bei Boden-/Luftwechsel früh beendet. Inaktiv ohne input oder velocity wird Richtung +Z statt facing verwendet. Ziel eigene Dash Active Phase, Support getrennt, Direction (Input/Momentum/Facing), Momentum/Caps/CollisionResponse/Cancel Policy. Ground-/Air-Dash, Slide Cancel und Ability Chains bewusst entscheiden, keine neue Balance ohne Owner-Gate.

| Wallrun | Default |
| --- | ---: |
| Target / Max / Entry / max outward | 8,2 / 10,6 / 4,0 / 1,35 m/s |
| Acceleration | 24 m/s² |
| Vertical Target / Acceleration | −0,35 m/s / 11 m/s² |
| Duration / Grace / Detach cooldown | 1,35 / 0,12 / 0,16 s |
| Probe Distance / Min Height | 0,12 / 0,35 m |
| Wall Jump Impulse | 6,2 m/s |

`applyWallRunContact` prüft tangent speed, outward speed, grace, detach, mode; min height derzeit absolute world Y. Wallrun auf mehreren Etagen braucht reale Bodenfreiheit. Contact Frame aus Collider-ID, subshape, normal, tangent, local anchor, surface velocity, distance, traversal flag und history. Hysteresis für kleine Normaländerung, deterministischer Wechsel bei segmentierten Wänden; andere blockierende Kontakte dürfen nicht ignoriert werden. Walljump ersetzt tangentiale Geschwindigkeit aktuell durch 0,74×wallRunSpeed plus normalen Impuls und doubleJumpImpulse. Wallrun und Walljump setzen hasDoubleJump=true; Refresh-Regel/Impulse erhalten oder bewusst freigeben. Keine neue Fähigkeit versehentlich durch Contact Re-entry. Cues: GravityArmTrigger, GravityBootsActive, WallJumpDetach.

↳ [NEM · P1 · MOV-05 · MOV-P08c · Slide, Rampen-Gravity, Carving und Exit Policies modularisieren](../tasks/MOV.md#nem-a85f25a0)
Slide Ability mit Entry aus realem Momentum, Steering/Braking, Surface response, slope acceleration und bestätigtem Exit. Keine eigenständige Surface Registry. Slide-to-Jump und buffered Landing erhalten; bei Exit Stance nicht automatisch auf Standing setzen.

↳ [NEM · P0 · MOV-05 · Dash Ability Duration, Richtung, Impuls und Ground/Air-Policy finalisieren](../tasks/MOV.md#nem-815664c6)
Nach Cap-/State-Fix getrennte Dash Active Phase; konfigurierbare Direction/Momentum/Collision/Cancel Policy. Ground-/Air-Dash, jump/slide interaction und Cooldown klar festlegen. Existierende Mechanik nicht pauschal schneller machen.

↳ [NEM · P1 · MOV-05 · MOV-P08d · Wallrun Contact Frame, Continuity und Wall Jump Policy](../tasks/MOV.md#nem-d06cc21a)
Contact Frame (stable collider/subshape, normal, tangent, support anchor/velocity, distance, traversal flags); relative Ground Clearance statt World-Y, Hysteresis bei Segmentübergängen, eindeutige detach/re-entry reason. Wall Jump übernimmt definierte Tangentialgeschwindigkeit; Refresh- und Momentum-Regel Owner-reviewen.

---

### 🧗 MOV-06 · Mantle, Vault & Traversal

Mantle bereits mit Physics Candidate, Clearance (`mantlePathClear`), vertikalem Lift, horizontalem Transfer, zweiphasigem Smoothstep, erneuten Sweeps (`sweepMantleTick`) und Cancel bei blockiertem Pfad. Max Range 1,25 m, Height 1,4 m, duration 220 ms; Exit setzt Geschwindigkeit zunächst auf 0. Das ist gute Grundlage und kein Teleport. Generalisiere die Engine-Candidate-/Motion-API, migriere Nemisis ohne doppelte Collision Math. Vault (nicht als eigener Modus nachgewiesen) ist optionaler Pilot für niedrige Hindernisse mit kontrolliertem Momentum Exit. Step, Vault, Mantle, Ledge Traverse getrennte Profile. Approach/Reach/Lift/Transfer/Exit und sichere Landing Clearance; Animation/IK folgt bestätigtem Pfad. Bewegliche Zielplattformen an Support Anchor und Revision binden. Keine Implementation als gegeben markieren.

↳ [NEM · P1 · MOV-06 · Mantle- und Vault-Profile mit Momentum-preserving Exit evaluieren](../tasks/MOV.md#nem-7e765a3f)
Vorhandenen Mantle auf generischen Traversal-Vertrag migrieren. Optionalen Vault-Pilot für niedrige Hindernisse mit kontrolliertem Exit Momentum und eigener Entry Policy bauen. Abbruchzustand, Support und Ability-Charge sauber finalisieren. Keine neue Animation als Voraussetzung für gültige Bewegung.

↳ [ENG · P1 · MOV-06 · Typisierte Traversal Candidates, Motion Curves und sichere Entry/Exit Contracts entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/MOV.md#eng-4df24cd6)
Candidate mit Collider-ID, obstacle/ledge point, normal, landing position, height/depth, approach angle, type, collision revision. Path per PHY Sweeps validieren (Lift/Transfer), bei neuem Hindernis abbrechen. Typisierte Step/Vault/Mantle/Ledge Traverse Profiles; Animation/IK nur Darstellung bestätigter Motion.

---

### 🖱️ MOV-07/08 · Nemisis Input, View und Responsiveness

**Ist:** `GameplayInputBuffer::captureFrame` summiert Mouse Delta und ORt bool edges; `consumeTick` gibt pending mouse+stickPerTick aus, setzt mouse/edges zurück, held aus latest action map. Gute Conservation für einzelne kurze Presses und Mouse Counts, aber Mehrfachpresses und Ereignisreihenfolge gehen verloren. `InputCommandBuilder` liest `GameSettings`; Config Actions sind noch kein Parser-Input für createDefaultActionMap. Shift/Tactical Shift identisch, Space Jump/DoubleJump/Mantle, Gamepad B Dash+Slide. Game Settings holdToSprint/toggleAds, configured deadzones/response curve sind im geprüften Builder noch nicht vollständig wirksam. Aim Assist nur gespeicherte Einstellungen sind keine nachgewiesene Implementation.

**Ziel:** engine InputEvent Queue und Action Contexts konsumieren. Eindeutige Intent-Zuordnung, Press/Release/Tap/DoubleTap/Hold/Toggle, remappable bindings, physische vs logische Keys. Cursors für Simulation und Presentation, Input-Epoch bei menu/focus/spawn, no repeated edges. Native Gamepad-ID-Mapping und lifecycle (Engine), Game-Bindings symbolisch. Radial deadzones vor scaling; Stick Look in Grad/s, Mouse in Grad/count. Device UI nach meaningful activity. Alte Guard-Tests gegen Menü-/Fire-/Confirm-Leak erhalten.

**Mouse-Sensitivity:** heutiger X binding scale 0,1 × sensitivity; bei 800 DPI und sensitivity 1 idealisiert cm/360 = 360/(0,1×800)×2,54 = 11,43 cm (ohne OS/backend transformation oder ADS). X/Y getrennt, ADS scale, cm/360 optional anzeigen. Gamepad 2,4/2,0° pro Tick = 144/120°/s bei 60 Hz, nicht verdoppeln bei 120 Hz. Physische Hardwaretests erforderlich.

**Timing:** Application fixed ticks vor onFrame poll → kann Input einen Tick später konsumieren. Pre-simulation poll + event chronology, optional late Presentation Look. Authored Aim View im CameraRig bleibt direkt, nur kosmetische offsets glätten. Presentation aus predicted aim + unconsumed look, jede sequence exakt einmal. Reconciliation/respawn/map switch reset. Mouse-Pitch-Clamp und yaw wrap geordnet, keine Summierung, die Grenzfälle verschluckt.

↳ [NEM · P0 · MOV-07 · MOV-P05 · Nemisis Sprint/Tactical Sprint, Slide/Dash und Settings wirksam anbinden](../tasks/MOV.md#nem-03135b37)
Defaults/Benutzer-Overrides in Action Assets migrieren. Sprint vs. Tactical Sprint mit definierter Double-Tap/Toggle-Policy; kontextabhängige Jump/Dash/Slide Intents statt mehrere unabhängige physische Presses. HoldToSprint/ToggleAds wirklich konsumieren, Settings-UI benennt nicht implementierte Aim-Assist-Optionen korrekt; keine Aim-Assist-Implementierung ohne separate Fairnessentscheidung.

↳ [NEM · P0 · MOV-07 · MOV-P02b · Game Command Timeline auf Event-Sequenzen migrieren](../tasks/MOV.md#nem-649efa77)
Event-Zeitfenster pro Tick und eindeutige Cursors; kurze Eingaben auch ohne Render-Tick erhalten, mehrere physische Presses explizit serialisierbar oder begrenzt als definierte Intents. Keine Wiederverwendung des neuesten held state rückwirkend für alle Catch-up-Ticks. Lastest-slot-wins nur bewusst erhalten.

↳ [NEM · P0 · MOV-08 · MOV-P09a · Predicted Aim und High-frequency Presentation Look trennen](../tasks/MOV.md#nem-62b6d493)
Authoritative/predicted AimView, pending unconsumed local Look, cosmetic layer mit sequence cursors. Präsentation aus aktueller predicted view + tatsächlich noch nicht konsumierten Look-Deltas bilden (Pitch Clamp mit ordered events, kein doppeltes Addieren). Late update vor Render Extraction; Gameplay aim und Reticle/optische Kohärenz prüfen.

### 🎥 MOV-08 · Camera Rig und First-Person Presentation

| Parameter | Aktueller Default |
| --- | ---: |
| Standing / Crouch Eye | 1,65 / 1,18 m |
| Vertical FOV | 74° |
| Sprint / Tactical FOV | +5° / +7° |
| Slide / Dash / Wallrun / Air FOV | +3,5° / +4° / +3° / +1,25° |
| Slide / Dash / Wallrun Roll | −4,5° / 2,5° / 8° |
| Bob Walk / Sprint | 0,035 / 0,060 m |
| ADS | lerp zum 0,82-fachen Winkelwert |

`confirmedCameraTravel` replayt nur bereits gesweeptes, gerades, grounded/slide Segment ohne hit, step, ramp, ceiling, stance change und ≤0,5 m. Offset=(tickAlpha−1)×travel, keine Extrapolation; unter bestimmten Rig/Match-Conditions im `GameApp`. Lokale Rotation unabhängig vom 60-Hz-Tick aktualisieren, Translation sicher interpolieren/gegebenenfalls bounded vorhersagen; Remote interpolation bleibt NET. Physik niemals aus geglätteter Kamera ableiten. Visual correction klein/moderat begrenzt; Teleport/invalid/respawn sofort reset. Camera/FP arms/reticle und world pose aus gleicher Presentation; FPS-Ziel 165/240 Evaluation.

**FOV:** horizontal=2 atan(tan(vFov/2)×aspect); bei 74° vertikal und 16:9 etwa 106,5° horizontal. User Settings eindeutig beschriften. Dynamische Movement-Kicks/Optics und ADS scaling konsistent. Head Bob, Roll, FOV effect, landing kick, weapon sway und screen shake getrennt konfigurierbar; reduced motion muss auch FOV und weitere Effekte abdecken, nicht nur visualMotionScale. Aim und cosmetic recoil getrennt, Reticle-/Gameplay-Query-Kohärenz im Gunplay/NET-Gate prüfen. Keine zusätzliche Smoothing-Latenz der eigentlichen Rotation.

↳ [NEM · P1 · MOV-08 · MOV-P09b · Collision-aware Camera Travel und visuelle Reconciliation verbessern](../tasks/MOV.md#nem-6c46614c)
Sichere lokale Presentation Timeline; bestätigte Segmentpfade, keine Extrapolation durch Hindernisse. Kleine Correction Offsets nur visuell, große/invalid/teleport reset. Remote Snapshot Interpolation bleibt NET. RND Camera extraction und motion vectors an dieselbe Pose koppeln.

↳ [NEM · P1 · MOV-08 · Camera Feel, FOV/ADS und Reduced-Motion Profile ausbauen](../tasks/MOV.md#nem-92a725c2)
Authored Aim unverzögert, kosmetische Bob/Roll/Recoil/Sway/Landing/FOV je eigener Slider/Profile. Horizontal/vertical FOV und aspect ratio eindeutig, optics contract und reticle parity; bestätigtes Landing Event statt eigener unzuverlässiger Mode-Erkennung. Reduced Motion ohne Simulationseffekt.

---

### 🌐 MOV-09 · Prediction, Match und Events

`PlayerPredictionHistory` speichert 256 Samples und reconcile vergleicht/pruned; es ist Diagnose, kein vollständiger aktiver Rollback. `FacilityMatchClient` dagegen setzt predicted actor auf Serverstate zurück, entfernt bestätigte Commands und replayt pending über `MatchArena::simulate`. Gemeinsamer Facility Motor ist wichtige Basis. `SnapshotMessages` Basisschema plus `FacilityMatchCodec::visitTraversal` decken viele Timer und HoloStep/tech ab; schema version + full-state completeness testen. `MatchArena` stepSeconds=1/60. `layoutFingerprint` bei Lore-Maps umfasst Collider und Spawn, kein Movement Profile Hash. Match profile frozen, Client/Server kompatibel, keine lokalen Tuningänderungen während Match. NET übernimmt Loss/Timing, Packet Budget; MOV liefert vollständigen Sim-State und Event IDs. Pending queue max 120, server nutzt neutral command wenn nächster sequenzieller fehlt. Loss/ack/gap/saturation konkret benchmarken; keine neue Loss-Policy ohne Netzcode-Audit.

**Presentation Events:** JumpStarted, Landed, SlideStarted/Ended, DashStarted, WallrunEntered/Exited, MantleStarted/Completed, HoloStepLaunched, StanceChanged. GameApp übergibt bereits MovementTech, Velocity, Mode, Facing, Crouch, Sprint, Mantle Progress an Animation und AnimationEventMarkers an Audio. Stabiler Event ID (character, epoch, tick, sequence), predicted/confirmed/corrected/cancelled; Audio/FX nur einmal bei replay, keine Delay der lokalen Reaktion. Confirmed Landing mit Surface/Impact; keine kosmetischen Animationen als Gameplay-Authority. Animation und Rigging werden in Bereich 07 vertieft.

↳ [NEM · P0 · MOV-09 · MOV-P07b · Gemeinsame Training-/Match-Profile und Compatibility Gate anbinden](../tasks/MOV.md#nem-7f40aa9a)
Explizite gemeinsame, validierte Profile-Quelle in GameApp, MatchArena, PrivateMatch und server. Fingerprint aus profile/schema/tickrate/capsule/collision revision/ability params; Client mismatch ablehnen, live Match frozen. Development hot reload nur kontrolliert. Keine Änderung des bestehenden network protocol ohne koordinierte Migration.

↳ [NEM · P0 · MOV-09 · Kanonischen Movement State und vollständige Prediction Serialization migrieren](../tasks/MOV.md#nem-9b0d04d7)
Ein versioniertes Schema für alle Sim-relevanten Felder, support anchor/revision, consumed intent IDs, timers/ability, tick/profile hash. Remote Präsentationsdaten separat. Roundtrip-/new-field completeness tests. Pending queue full/input gap semantics mit NET definieren; keine zweite Replay-Engine und keine dekorativen Daten als Authority.

↳ [ENG · P1 · MOV-09 · Movement Events, Presentation Dedup und Animation-/Audio-Vertrag definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/MOV.md#eng-fc60e4e4)
Immutable MovementEvent(character,tick,seq,type,magnitude,surface,position), stable predicted/confirmed/corrected/cancelled IDs. Präsentation konsumiert getrennte History; Simulation ohne Assets. Game liefert HoloStep/Gravity Boots cues. Kein VFX/Audio aus Replay doppelt, keine Animation blockiert autoritative Steuerung.

---

<a name="kapitel-12"></a>

## 📚 Quellen & Belege

- [#6](https://github.com/YoungJibbit95/Nemisis/issues/6)
- [#129](https://github.com/YoungJibbit95/Nemisis/pull/129)
- [#130](https://github.com/YoungJibbit95/Nemisis/pull/130)
- [Repo](https://github.com/YoungJibbit95/Nemisis)
- [docs/recovery/ROADMAP.md](https://github.com/YoungJibbit95/Nemisis/blob/main/docs/recovery/ROADMAP.md)
- [docs/recovery/PROGRESS.md](https://github.com/YoungJibbit95/Nemisis/blob/main/docs/recovery/PROGRESS.md)

- [GameApp · Audit-SHA](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)
- [DevRangeRenderScene · Audit-SHA](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/dev/DevRangeRenderScene.cpp)
- [RenderTuning · Audit-SHA](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/render/RenderTuning.cpp)
- [DevAssetBindings · Audit-SHA](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/assets/DevAssetBindings.cpp)

- [Nemisis Loading Worker](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp#L1915-L2021)
- [Game Asset Bindings](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/assets/DevAssetBindings.cpp)
- [Game Catalog](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/assets/GameAssetCatalog.cpp)
- [Authored Meshes](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/world/AuthoredMeshes.cpp)
- [Runtime Data Staging](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/cmake/StageRuntimeData.cmake)
- [Asset Readiness Check](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/assets/asset_readiness_check.py)
- [Operator LOD Cooker](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/assets/cook_operator_lods.py)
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
- [SlideDynamics.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/movement/surfaces/SlideDynamics.cpp)
- [GreyboxCollision.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/dev/GreyboxCollision.cpp)
- [RampWallResponse.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/dev/collision/RampWallResponse.hpp)
- [InputBindings.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/input/InputBindings.cpp)
- [InputBindings.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/input/InputBindings.hpp)
- [InputCommandBuilder.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/input/InputCommandBuilder.cpp)
- [GameplayInputBuffer.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/input/GameplayInputBuffer.cpp)
- [PlayerInputCommand.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/player/PlayerInputCommand.hpp)
- [default_input.json](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/configs/input/default_input.json)
- [GameSettings.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/settings/GameSettings.cpp)
- [UserSettingsPersistence.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/settings/UserSettingsPersistence.cpp)
- [PlayerView.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerView.cpp)
- [PlayerCameraRig.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerCameraRig.cpp)
- [PlayerCameraRig.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/player/PlayerCameraRig.hpp)
- [GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)
- [MatchRules.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchRules.cpp)
- [FacilityMatchClient.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatchClient.cpp)
- [FacilityMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatch.cpp)
- [SnapshotMessages.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/SnapshotMessages.cpp)
- [FacilityMatchCodec.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatchCodec.cpp)
- [PredictionHistory.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/PredictionHistory.cpp)
- [CommandMessages.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/CommandMessages.cpp)

---

<a name="kapitel-13"></a>

## 🌐 NET · Networking & Hit Registration — Deep Dive 05

**Bereich 05/14 · 06.12.2026 · Technische Zielplanung, keine Implementierungsfreigabe.**

- **Neue native NET-Tasks · Nemisis** · 14
- **Analysebereiche dokumentiert** · 5 / 14
- **NET-Phasen gesamt** · 13
- **Neu ausgeführte Engine-/WAN-Tests** · keine

- **NET-Implementierung · Nemisis · 0 von 14 neu angelegten Tasks erledigt** · 0 %

### 🎮 Bestand und konkrete Consumer-Verträge

`cmake/FacilityMatch.cmake` baut `nemisis_match` als statische Library und `nemisis_match_server` als echtes separates Executable. FacilityMatch/PrivateMatch teilen `advanceMatch`, MatchArena und FacilityMotor. `GameAppMatch.cpp` verwendet vorhergesagte Owner-State für ECS/Kamera sowie autoritative Snapshot-Daten für Rückmeldungen. Stand 60 Hz Simulation, 30 Hz reguläre Playing Snapshots, 12 max roster; Waiting alle 15, Finished alle 4 Pulses. Helion kann 6v6, Nysa-Lore-Vertrag ist im geprüften Stand enger; nicht pauschal jede Map 6v6-fähig behaupten. Headless/Probe/Private Bots ersetzen keine zwei echten Clients und keine WAN-Abnahme.

- **Simulation** · 60 Hz
- **Playing snapshots** · 30 Hz
- **Roster max** · 12
- **Rewind window** · 12 ticks / 200 ms

### 🎛️ Command Recovery und Owner State

HostedRound nimmt genau `acknowledged+1` aus `std::map`, sonst neutraler Command. Receive Window 120, Client pending 120, oldest+7 newest. Fehlende Commands können neue aufhalten, neutraler Input verursacht andere Movement-/Ability-Zustände, Rückstau bei gleicher Rate bleibt möglich. Full Pending verwirft neu übergebene Eingabe. Trenne Sequenz/Target Tick und tatsächlichen Execution Tick; bounded Hold/Neutral für kontinuierliche Inputs, niemals Look/Edges wiederholen, Apply/Skip ACK und Hard Resync. MOV Command Timeline, Event IDs, confirmed Physics Support konsumieren. Kein Mehrfachsimulieren verspäteter Gameplay-Ticks.

`FacilityMatchClient` übernimmt newest Authority, pruned ack, replay pending; `PlayerPredictionHistory` getrennte Diagnose. SnapshotMessages serialisiert Basisstate; FacilityMatchCodec `visitTraversal` ergänzt Mantle, Dash/Slide, Wallrun Grace, Crouch, Landing Recovery, HoloStep/Tech. MOV canonical schema weiterverwenden. Fehlerklassifizierung und replay work budget, Position sofort korrekt, nur begrenzte geometrisch sichere Presentation Correction. Neue Animation/Audio-/Feedback-Events eindeutig deduplizieren.

### 🕰️ Remote Playback und Pose

`RemoteMatchPlayback.hpp`: oldest/newest Roots, cursor += elapsed*60, clamp, Position/Yaw/Crouch lerp, round observedTick. Respawn/Elimination und lange Gaps behandeln; pro Client-Poll wird nur neuester gültiger Match-Snapshot veröffentlicht. `GameAppMatch.cpp::updateRemoteMatchPoses` nimmt interpolierten Root; `updateRemoteMatchOperator` nutzt neuesten Duelist für velocity/mode/ADS/pitch/equipment. Diese Zeitquellen bei Slide, Wallrun, Mantle und Stance gegeneinander messen. Engine fractional InterpolationBuffer mit mehr Samples, bounded extrapolation und adaptivem Playback Delay verwenden. `RemotePresentationSample {entity, life, fractionalServerTick, root, velocity, stance, locomotion, traversal, phase, equipment, events}`. Lebenswechsel als explizite Diskontinuität. Rendering-Cadence/LOD beeinflusst Gameplay Pose nicht. Keine neue visuelle Korrektur parallel zu MOV-08 entwickeln.

### 🎯 Lag Compensation und historische virtuelle Trefferabfrage

MatchArena::record speichert 13 Ring-Slots mit feet/yaw/heightScale/spawnTick/alive. Rewind max 12 Ticks bei 60 Hz = 200 ms. Future/zu alt/vor Shooter Spawn fällt auf aktuellen Tick; fehlender Eintrag fallback, Life-Schutz und Round History Reset existieren. `testRewindAndLife()` prüft exaktes Limit, alte/neue Life und abgelaufenen Slot. `RemoteMatchPlayback::observedTick()` rundet fractional Cursor. Kein umfassendes Clock-/Presentation-/Arrival-Modell im Code. Server validiert Zeitkontext; Client meldet keine autoritative Position oder Trefferfolge. Rewind Policy als Owner-Gate (Baseline 200 ms, Kandidaten erst messen). RTT + extra playback delay + scheduling ist nur vereinfachtes Planungsmodell: 60 + 50 + 10 = 120 ms; keine echte exakte Zeitbestimmung. Bei 13 m/s: 60 Hz 21,7 cm/Tick und max. Rundungsdifferenz ~10,8 cm; 120 Hz 10,8/5,4 cm; 128 Hz 10,2/5,1 cm. Fractional History interpoliert keine Respawns/Teleports/Revisionen. Faire Grenzen und Rückfallgründe protokollieren; mehr Rewind nicht automatisch besser.

`DebugTarget.hpp` beschreibt vier vereinfachte floor-relative virtuelle Boxen, Yaw/Crouch Scale; keine historische Skeleton-Pose. Pose-aware Gameplay Rig getrennt von Movement Capsule und Render Mesh. AST/PHY definieren Cooked Asset/Skeleton IDs und Shape-Vertrag, Nemisis integriert reduzierte autoritative Gameplay Pose. `HitboxRigDefinition {guid, skeletonFingerprint, shapes[]}`; Shape mit StableShapeId, Joint, local transform, type, dimensions, GameplayZone/flags. Keine per-triangle visuelle Treffergeometrie, keine Cosmetic IK/Animation LOD als Authority. Server evaluiert reduzierte Pose headless; Overlay und Standing/Sliding/Wallrun/Mantle gegen gemeinsame Timeline prüfen. Beispiel Memory (keine Messung): 12 Spieler × 16 Shapes × 16 Samples (250 ms bei 60 Hz) × 32 B = 98.304 B = 96 KiB reine Shape-Transforms. Zusatzdaten/Index/Container separat. Fenstergröße Speicherung ≠ erlaubtes Rewind-Limit.

PHY-F09 / NET-F07: `traceDevRangeShot` static AABB vs KCC Ramp-/Yaw-Geometrie. Bestehende PHY-P03 und Consumer-Task verantworten Fix, kein zweiter Query-Algorithmus. Der vorhandene Ray wird invers in yaw-/height-scaled actor space transformiert; der Ray-Parameter bleibt bei direkter Abfrage erhalten, keine unbedachte Normalisierung nach Skalierung. Gemeinsamer `HistoricalQueryContext {epoch,sampleTime,worldRevision,filter}`; Result Hit/Miss/HistoryUnavailable/InvalidContext/RevisionMismatch/CapacityExceeded unterscheiden. Dynamic World Rewind: historisch relevante Kinematic/Dynamic Collider, Shape-IDs, Transform, Filter, Life; static immutable, AST lease bis History expiry, keine Mutation der laufenden Jolt-Welt. Rein kosmetische Props nicht autoritativ.

### ⚖️ Authoritative Events und Gleichzeitigkeit

`advanceMatch`: tick/respawns → alle Player simulieren → gültige Gameplay Traces sammeln → record(frame) → in Slot-Reihenfolge resolve/apply → Round-Ende. `resolveShot` prüft current eliminated und Life; erzeugte Events können noch ausgewertet werden. Keine bestätigte reproduzierte Unfairness; Policy für simultane virtuelle Treffer, Konflikte, Score und Life festlegen. Zweiphasiges evaluate immutable result / deterministic commit, Slot-Permutation testen. Stable GameplayEventId (epoch, entity, life, sequence), tatsächliche Event Time und predicted/confirmed/corrected/cancelled. Heute GameAppMatch Counter-Differenzen (`shotIndex`, `hits`, `score`) für Feedback; mehrere Events können zusammenfallen. Bestätigtes HUD/Audio ausschließlich aus Authority, lokale kosmetische Präsentation unmittelbar aber deduplizierbar.

### 📦 Replication und Compatibility

Heute pro Peer vollständiger MatchFrame mit detailliertem Owner- und kompaktem Remote State. Codec 1200 B decode, 8 max commands; vollständige Tests inklusive maximaler Counter 216000 für einstündige Runde. Snapshot payload vor Send prüfen, Generic Full/Delta-Parität und Keyframe Recovery. Remote Velocity Schritt 0,25 m/s, −32..31,75; Pitch 1°; Position float32; neue Profile quantisieren nur mit tatsächlichen Fehlergrenzen. Match-Ready-Fingerprint enthält ausgewählte Map-Collision/Spawns bei Lore-Maps, Legacy = 0. Manifest um Protocol/Movement/Physics/Collision/Gameplay-Pose/Equipment/Ability/Rules erweitern; keine Änderung kosmetischer Asset-Version als automatische Gameplay-Inkompatibilität. MOV Profile Gate, AST Server Closure, PHY Query Revision erhalten. No automatic repin. Alte Session/Epoch und Life getrennt. Connection Timeout beendet heutiges Match interrupted; Reconnect und Hosting-Policy folgen Bereich 06.

### 📊 Historischer Benchmark (22.11.2026) und offene Messungen

Windows 11 / Ryzen 5 5500 / MSVC Release, Dev Range, 12 lokale IPv4-Clients, 1200 Ticks. Alle Clients und Host stimmten im terminalen Ergebnis überein. P50 0,6 ms; P95 3,0 ms; P99 7,4 ms; 7 über 16,67 ms, Maximum 36,406 ms. Snapshot payload 29.443 B/s je Client; max Datagramm 982 B. Rechenwert ~235,5 kbit/s je Client / 2,83 Mbit/s bei zwölf / 282,65 Mbit/s bei 100 identischen vollen Matches (nur Payload, keine Hostingprognose). 982 B ist max, nicht gemessener Durchschnitt; Modell 982+28 B ×30×8 = 242,4 kbit/s je Client, ~2,91 Mbit/s je Match. 60-Hz-Baseline vor 120/128; keine direkte Hochrechnung einer höheren Rate als gemessene Leistung. Keine neue Testausführung. Quelle im Devlog und QA.

### 🧭 Nächste konkrete Tasks

- **NET-00 · Baseline & Diagnostics** · 1 neue Tasks · offen
- **NET-01 · Command Correctness** · 1 neue Tasks · offen
- **NET-03 · Protocol & Security** · 1 neue Tasks · offen
- **NET-05 · Prediction & Reconciliation** · 2 neue Tasks · offen
- **NET-06 · Remote Presentation** · 1 neue Tasks · offen
- **NET-07 · Snapshot Replication** · 1 neue Tasks · offen
- **NET-08 · Bandwidth & Relevance** · 1 neue Tasks · offen
- **NET-09 · Lag Compensation** · 1 neue Tasks · offen
- **NET-10 · Hitbox & Query Technology** · 3 neue Tasks · offen
- **NET-11 · Network Laboratory** · 1 neue Tasks · offen
- **NET-12 · Production Acceptance** · 1 neue Tasks · offen

### NET-00 · Baseline & Diagnostics

↳ [NEM · P0 · NET-00 · NET-P01 · Historische 6v6-Baseline mit heutiger Revision wiederholen](../tasks/NET.md#nem-801e51af)
NET-P01 · Historische 6v6-Baseline mit heutiger Revision wiederholen

### NET-01 · Command Correctness

↳ [NEM · P0 · NET-01 · NET-P02b · Match Command Gaps und Pending-Queue-Recovery korrigieren](../tasks/NET.md#nem-dbe38394)
NET-P02b · Match Command Gaps und Pending-Queue-Recovery korrigieren

### NET-03 · Protocol & Security

↳ [NEM · P0 · NET-03 · Match Compatibility Manifest und Ready-/Lifecycle-Integration](../tasks/NET.md#nem-5f802b07)
Match Compatibility Manifest und Ready-/Lifecycle-Integration

### NET-05 · Prediction & Reconciliation

↳ [NEM · P0 · NET-05 · NET-P07b · Match Prediction auf gemeinsame Replay-/ACK-Verträge migrieren](../tasks/NET.md#nem-5043cff8)
NET-P07b · Match Prediction auf gemeinsame Replay-/ACK-Verträge migrieren

↳ [NEM · P1 · NET-05 · Autoritative Gameplay Event IDs und Prediction-/Feedback-Dedup integrieren](../tasks/NET.md#nem-281b54ec)
Autoritative Gameplay Event IDs und Prediction-/Feedback-Dedup integrieren

### NET-06 · Remote Presentation

↳ [NEM · P1 · NET-06 · NET-P06b · Remote Root, Animation und Equipment auf eine Timeline bringen](../tasks/NET.md#nem-1a21371b)
NET-P06b · Remote Root, Animation und Equipment auf eine Timeline bringen

### NET-07 · Snapshot Replication

↳ [NEM · P1 · NET-07 · NET-P08c · Nemisis Match-Snapshots auf generische Replication migrieren](../tasks/NET.md#nem-8c24caf5)
NET-P08c · Nemisis Match-Snapshots auf generische Replication migrieren

### NET-08 · Bandwidth & Relevance

↳ [NEM · P1 · NET-08 · Remote Position/Velocity/Rotation und Input Encoding evaluieren](../tasks/NET.md#nem-4bfc8142)
Remote Position/Velocity/Rotation und Input Encoding evaluieren

### NET-09 · Lag Compensation

↳ [NEM · P0 · NET-09 · NET-P04b · Serverseitig validierte Rewind-Time- und Fairness-Policy](../tasks/NET.md#nem-240b4e32)
NET-P04b · Serverseitig validierte Rewind-Time- und Fairness-Policy

### NET-10 · Hitbox & Query Technology

↳ [NEM · P1 · NET-10 · NET-P09 · Gameplay-Hitbox-Rig/Gameplay-Pose als Match-Consumer integrieren](../tasks/NET.md#nem-62c563a0)
NET-P09 · Gameplay-Hitbox-Rig/Gameplay-Pose als Match-Consumer integrieren

↳ [NEM · P1 · NET-10 · Historische kinematische und kritische World-Collider im Match nutzen](../tasks/NET.md#nem-cfe5a12a)
Historische kinematische und kritische World-Collider im Match nutzen

↳ [NEM · P0 · NET-10 · Simultaneous Gameplay Resolution als explizite Match-Regel definieren](../tasks/NET.md#nem-3202f4a6)
Simultaneous Gameplay Resolution als explizite Match-Regel definieren

### NET-11 · Network Laboratory

↳ [NEM · P0 · NET-11 · NET-P10a · Bestehenden UDP-Impairment-Relay für reproduzierbare Profile ausbauen](../tasks/NET.md#nem-ef396702)
NET-P10a · Bestehenden UDP-Impairment-Relay für reproduzierbare Profile ausbauen

### NET-12 · Production Acceptance

↳ [NEM · P0 · NET-12 · NET-P10d · Match/WAN/Fairness- und Langzeit-Abnahme durchführen](../tasks/NET.md#nem-ab36ad4a)
NET-P10d · Match/WAN/Fairness- und Langzeit-Abnahme durchführen

### 🔗 Bestehende Match-Gates

↳ [NEM · P0 · Reproduzierbaren vollständigen Match-Test erstellen/prüfen](../tasks/BASE.md#nem-7893fa02)
Gemeinsamer kanonischer Task; NET nutzt dieselbe ID und ergänzt die Consumer-Abnahme.

↳ [NEM · P0 · Facility mit zwei echten Clients manuell abnehmen](../tasks/BASE.md#nem-e09692a3)
Gemeinsamer kanonischer Task; NET nutzt dieselbe ID und ergänzt die Consumer-Abnahme.

↳ [NEM · P0 · PHY-09 · PHY-P03 Consumer · Range/Match auf gemeinsame World Queries migrieren](../tasks/PHY.md#nem-f82fb27b)
Gemeinsamer kanonischer Task; NET nutzt dieselbe ID und ergänzt die Consumer-Abnahme.

↳ [NEM · P1 · HUD & Match-Replikation vergleichen](../tasks/BASE.md#nem-bf5967c0)
Gemeinsamer kanonischer Task; NET nutzt dieselbe ID und ergänzt die Consumer-Abnahme.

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

<a name="kapitel-14"></a>

## 🖥️ Bereich 06 · SRV — Dedicated Server Technology

**Technische Bestandsanalyse und Zielarchitektur · 06.12.2026.**

> **🖥️ Bereich 06 · Dedicated Server Technology**
>
> Stand 06.12.2026 · Novacore-Scaffold ≠ Nemisis echter Host. 60 Hz und ein Match pro Prozess bleiben Baseline; Linux Release, Shutdown/Recovery, sichere Kapazität und Fleet sind neue offene Abnahmen. Keine Umdeutung von Headless CI in Production-Reife.

- **SRV-Arbeitspakete (eigener Bereich)** · 20
- **Entwicklungsphasen gesamt** · 13
- **Prüfrisiken gesamt** · 20
- **Neue Regressionen** · 28
- **Neue Abnahmen** · offen

- **Neue Nemisis SRV Tasks (0/20, Status-Snapshot)** · 0 %

### 🎮 Tatsächlicher Host und Match-Regeln

`nemisis_match_server` (8-Zeilen Entry) delegiert an `runMatchCommandLine`; `nemisis_match` STATIC enthält gemeinsame Movement-/Physics-/Player-/Gameplay-/Match-Regeln. Der tatsächliche Host führt in `HostedRound::run` 60-Hz-Pulses aus. Playing Snapshots alle 2 Pulses (30 Hz), Waiting alle 15 (4 Hz), Finished alle 4 (15 Hz), mit initialen/terminalen Zusatzsendungen. Server empfängt maximal 128 Datagramme/Pulse; NET-01/02 owns Command/Receive Recovery. Lobby vollständig besetzt und ready → Playing. `advanceMatch` zählt Matchtick/remaining, verarbeitet Respawns, Inputs, History und Events; End bei Zeit- oder Scorelimit. Kein zweiter Gameplay Motor. `--match-test-server` ist Single-Round-Testpfad; normale Rotation auf demselben Port läuft unbegrenzt. CLI akzeptiert IPv4, Port 0..65535 (Join 1..65535), 1..64 Round Entries, Score Limit 1..10000, 1..3600 Sekunden, gültige Map-/Team-Kombination. Defaults Loopback 27015, Outer Facility Duel. CLI Fehlercodes 2 für ungültige Argumente, 1 für allgemeine Runtimefehler.

| Map | Duel | TDM |
| --- | --- | --- |
| Outer Facility | 1v1 | 1–6 pro Team |
| Dev Range | 1v1 | 1–6 pro Team |
| Helion | 1v1 | 2v2 oder 6v6 |
| Nysa | 1v1 | 2v2 |

Helion `.match`: 12 Slots, TDM declared capacity 6; Nysa: 4, TDM 2. Bestehende Recovery Roadmap priorisiert vollständigen manuellen Zwei-Client-Match, erst dann weitergehende 6v6/Modi, Accounts/Matchmaking/Progression. Aktuelle 6v6-Funktionstests sind noch keine Owner-/Competitive-Freigabe. Statuswidgets bleiben redaktionell.

### ⏳ Lifecycle und Readiness

`Waiting → Playing → Finished` ist aktueller Match State. Process State separat von Match, Connection und Allocation. Ziel: Booting → Loading → Ready → Reserved → Admission → Warmup/Countdown (optional) → Playing → Finishing → Reporting → Drain/Reset. Waiting darf remaining nicht reduzieren. Playing Manifest unveränderlich. Finished kein erneuter Gameplay Commit. Epoch/Life IDs aus NET. Jede Transition mit Reason, Tick und Zeitstempel erfassen. Warmup, Countdown, Tie/Overtime sind Vorschläge zur Freigabe, nicht bestehende Features.

> **Bestehendes Ready Gate erhalten**
>
> Host startet erst bei belegten und ready Slots. GameApp prüft echte eingereichte Frames der verhandelten Map und vorbereiteten Remote Roster. GameAppMatch::prepareMatchRoster verteilt Registrierung/Deformation über Lobby-Frames. Server kann nicht jede gerenderte Pose beweisen; er prüft Compatibility und behandelt Client Ready als Bereitschaftsmeldung. Headless Probes bestätigen ohne Renderer für ihren Test-Scope.

Der 8-s Peer Timeout ist kein globaler Lobby-Timeout. Reservierte Competitive Allocations brauchen ausdrücklich konfigurierbare Connect/Ready/Start-Deadlines; private Community-Lobby kann bewusst warten. Keine erfundenen Standardfristen. Join-Reihenfolge mit slot %2 heute; künftig Reservation: Player Identity, Team, Slot, MatchInstanceId, Session Reservation. Eindeutige Roster, keine Doppelzuordnung, Map Capacity und Manifest prüfen. Keine IP-Adresse als Identität; NET authentifiziert Session.

- **Transport Connected** · NET-Verbindung
- **Session Authorized** · gültige Identität/Epoch/Reservation
- **Compatibility** · Protocol und eingefrorenes Gameplay Manifest
- **Gameplay Ready** · Collision, Spawn, Profile validiert
- **Presentation Ready** · Client meldet erforderliche Darstellung geladen
- **Start Barrier** · vollständiger bestätigter Roster

### 🔄 Disconnect und Reconnect

Heute Waiting Peer nach 8 s freigegeben, Playing Timeout setzt interrupted/Finished. `lastSeen` wird in Playing bei akzeptierten Commands aktualisiert; bei null Command und leerer pending Queue ist kein unabhängiger Heartbeat erkennbar. Normales Gameplay erzeugt kontinuierlich Commands, daher kein Beweis eines Idle-Disconnect-Bugs. NET-Session/Command Recovery und separater Heartbeat; Player Session reserviert Slot während definierter Frist. Reconnect mit gültiger Identität/Epoch und aktuellem Full State/Life, neuer Prediction-/Snapshot-History; keine alte Clientposition übernehmen. Ablauf der Frist, Abandon-/Bot-/Forfeit-Policy und Serverabbruch gemeinsam mit Owner entscheiden. Keine nahtlose Crash-Migration versprechen.

### 🧍 Spawn & Match Profiles

LoreMatchLayout prüft gültige Modi, endliche Position/Yaw, eindeutige Slots, vollständigen Roster und Capsule-Overlap. MatchArena prüft Support/Collision der Spawns beim Konstruktor. `spawn()` verwendet festgelegte Positionen, keine allgemeine aktuelle Occupancy-Prüfung. Bei dynamischer World: Clearance, Support, Bounds, Dynamic Bodies, Character-Pair Policy, Occupancy und Revision zum aktuellen bestätigten Tick; deterministische Alternative oder klarer Fail-State. Konkrete Balance bleibt Game-Policy. `MatchArena` initialisiert `MovementSystem` Defaults und `registerPrototypeLoadout()`; Training kann JSON abweichend laden. MOV-09 und NET-03 bleiben die kanonischen Profile/Compatibility Tasks. Simulation Manifest für die Matchdauer einfrieren, kein Hot Reload laufender Competitive Matches.

```json
{
  "schemaVersion": 1,
  "simulation": {"tickRate": 60, "snapshotRate": 30},
  "match": {"map": "helion", "mode": "tdm", "teamSize": 6,
            "durationSeconds": 300, "scoreLimit": 30},
  "runtime": {"maximumPlayers": 12, "allowReconnect": true,
              "enableDiagnostics": false}
}
```

Vorgeschlagenes Server Profile, keine unterstützte aktuelle JSON-Datei. Transport Secrets und Credentials nicht in Gameplay Profiles. Kompatible CLI erhalten; Validierung transaktional. Manifest: Engine/Game Build, Protocol, Movement Profile, Physics Config, Collision/Surface, Gameplay Hitbox Rig, Equipment, Ability Definitions, Match Rules und Rate. Texturen, Grafikqualität, persönliche Mouse Sensitivity nicht autoritativ. Generic IMatchRules: onMatchStart, onTick, onGameplayEvent, evaluateEnd; keine Game-Balance in Engine übernehmen.

### 🧾 Endzustand und Result Integrity

Finished-Phase wiederholt alle vier Pulses und verlässt Runde nach 40 terminalen Pulses (~0,667 s bei normalem 60 Hz). Client beendet normalen Tick nach Finished. Kein explizites Receipt oder persistenter Result Store im Host. `MatchResult` soll MatchInstanceId/Epoch, Build/Manifest, End Tick, Result Reason, Team-/Player-State enthalten. Endgründe Timer/Score/Tie/Interrupt/Infrastructure Failure; Policy entscheidet Game/Owner. Genau einmal logisch finalisieren, kein weiterer Gameplay Commit. NET zuverlässiger Delivery-/Receipt-Vertrag, getrennte bounded persistente Outbox, idempotency key, Retry/ACK, Dienstfehler/Restart/Full Disk. Externe Requests niemals im Tick. Wenn Outbox voll, neue Allocation stoppen oder Recovery; keine stille Löschung. Spätere Rewards/Ranking-Service muss idempotent arbeiten, bleibt nach Single-host Gate.

### 📦 Gameplay Package, Map Loading und Linux Release

Outer Facility und Dev Range sind C++-World-Konstruktoren; Helion/Nysa benötigen tatsächlich vier externe Gameplay-Dateien. `cmake/FacilityMatch.cmake` kopiert `assets/maps/prototypes/{helion,nysa}.map` und `assets/maps/multiplayer/{helion,nysa}.match` in Build-/Config-Verzeichnisse. Relative CWD-Pfade; eigener Package Root fehlt. Vor Socket Bind werden alle Maps der Rotation geladen und Rules/Spawns validiert. `hosted_match.py::check_invalid_cli` startet aus leerem CWD, erwartet missing nysa.map und kein MATCH_LISTEN. `GreyboxWorld` prüft Syntax/finite/bounds/IDs und embedded World JSON byte limit, aber allgemeine Production-Datei-/Collider-/Grid-/Memory-Limits noch definieren. AST Server Closure nutzen und vor Ready validieren. Keine Render-Geometrie als stillschweigende Serverpflicht. Legacy Development Mode getrennt.

```text
nemisis-server/
  bin/nemisis_match_server
  manifests/{build,gameplay,content}.json
  configs/server.json, match_profiles/
  gameplay/maps/, collision/, hitboxes/, movement/, abilities/, rules/
  licenses/
```

Geplante Struktur; AST definiert tatsächliche Formate. Build: exakte Pins, C++23 Release x86-64, CPU-only, getrennte Debug Symbols, Compiler/FP-/ABI-Vertrag. Neuer vorgeschlagener Preset `server-linux-release`: Ninja, Release, NOVACORE_ENABLE_SDL3=OFF, NOVACORE_FETCH_SDL3=OFF, NOVACORE_ENABLE_VULKAN=OFF, NOVACORE_BUILD_SANDBOX=OFF, NOVACORE_BUILD_WORLD_EDITOR=OFF, NEMISIS_COPY_RUNTIME_DATA=OFF. Dedicated Target und Gameplay-Closure separat installieren; tatsächliche Runtime Dependencies prüfen. ARM64 erst nach Cross-Architecture-Parity/Performance. Clean-install außerhalb Source Tree; No-Asset-/Mismatch-Negativkontrollen; complete 1v1 und unterstützte 6v6.

**Supervisor-Pilot (nicht ausgeführt):** systemd mit nicht privilegiertem User, explizitem Package Root/WorkingDirectory, zunächst Loopback/privat, Restart=on-failure, NoNewPrivileges, PrivateTmp, Stop Deadline und Simulation-gebundenem Watchdog. Keine öffentliche Freigabe ohne NET Security, Firewall und Admission. Dienst nicht allein über Prozess-Liveness healthy melden. OCI später: kleines immutable Runtime Image, Non-root, externe Config, Ressourcenlimits, Readiness, graceful termination, persistente Outbox, Lizenzen/SBOM, Debug Symbols separat. Build Tools und Render/Authoring Assets nicht in Runtime Image.

### 🖥️ Capacity, Fleet und Betrieb

Erster Production-Kandidat: ein Match pro Prozess/Port wie Hosting Guide. Serielle Rotation bleibt Legacy; später kontrollierte Allocation und Drain. Mehrere Matches im selben Prozess nur nach immutable/mutable-Trennung und A/B-Messung, höherer Blast Radius bei Prozessfehler. Capacity = höchste wiederholt bestandene Laststufe minus Reserve, nicht aus historischem P99 oder vCPU-Zahl ableiten. CPU, RAM, Network, Ready Reserve, Region, Logs/Replays/Result Storage und Backend bestimmen Kosten; keine Hosting-Kaufempfehlung oder Preisangabe ohne Messung.

| Gleichzeitig aktive Matchspieler (volle 6v6) | Matches |
| --- | ---: |
| 120 | 10 |
| 1.200 | 100 |
| 12.000 | 1.000 |
| 60.000 | 5.000 |

Reine Modellrechnung; Menüs, teilweise belegte Roster, Regionen und Reserve nicht enthalten. Erst private Testserver → systemd/kleiner Host Controller → optionale Container → bei nachgewiesenem Bedarf Agones/Kubernetes. Kein vorzeitiger Clusterbau. Server Inventory mit Instance ID, Region, Build/Manifest, Endpoint, Health, Allocation State, Capacity. Atomic Reservation/Lease, Ready Reserve aus Cold Start, kein doppeltes Match; Tickets über NET/Auth, Roster über Game. Single-region Playtest zuerst. Regionale Auswahl anhand gemessener RTT/Jitter/Loss, Gruppenausreißern und Kapazität statt Geografie allein. Skill, Party, Queue Age, Mode und Build Compatibility sind spätere Owner-Entscheidungen; keine Ranked-Policy erfinden.

- **Build & Validate** · Release Identity und Gate Evidence
- **Canary** · neue Allocations auf kleine neue Gruppe
- **Measure** · Tick/Health/Result/Player Acceptance
- **Promote** · zusätzliche kompatible Hosts
- **Drain** · alte Hosts keine neuen Matches, aktive regulär beenden
- **Rollback** · vorher validiertes Package wieder für neue Allocations verwenden

### 🤖 Load Harness und Replay

PrivateMatch nutzt `MatchArena`/`advanceMatch`, Navigation mit 1,25-m Grid, vier Distance Fields; checked Dimensionen und width*height vor Allokation, Bounds und Grid Bytes limitieren. Externe `runFacilityMatchProbe` nutzt echte UDP-/Prediction-Pipeline und beobachtet ACKs, Respawn, Result; `LoreProfile.cpp` enthält Headless Profile/Combat-Bots. In-process vs externe Headless vs grafische vs getrennte WAN Workloads strikt unterscheiden. Reproduzierbare Seeds und Profile: Idle, Basic Locomotion, Advanced Movement, Dense Collision, Active Match, Dynamic World, Churn, Soak. NET Relay weiterverwenden. Host-/Client-/Systemkosten getrennt messen. Replay: initialer State, exakte Build/Map/Profile, tatsächlich Applied/Skipped Commands, Tick-/Deadline-Entscheidungen, Random State, Events, State Hashes/Checkpoints und Endresult; bounded Retention, keine ungefragte Telemetry persönlicher Daten. Headless Runner benutzt dieselbe Simulation.

### 📁 Vorgeschlagene Game-Module

```text
game/src/server/
  NemisisServer.cpp, NemisisSimulation.cpp, NemisisMatchRules.cpp
  MatchRoster.cpp, MatchProfile.cpp, SpawnPolicy.cpp
  SessionRecovery.cpp, NemisisMatchResult.cpp
game/src/net/ MatchClient.cpp, MatchReplicationSchema.cpp, …
```

Mechanische Extraktion aus FacilityMatch/MatchRules/MatchSimulation; Public Consumer und Legacy Tests erhalten. Hosting, Matchmaking und Persistenz außerhalb Gameplay-Tick. Keine tatsächliche Repository-Änderung in diesem Audit.

---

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

---

### 🧭 Eigene native SRV-Aufgaben

- **SRV-00 · Server-Ressourcenbaseline und System-Slices erfassen** · geplant
- **SRV-01 · HostedRound mechanisch in Runtime-, Match- und Transport-Verantwortungen schneiden** · geplant
- **SRV-02 · Host-Überlastungs- und Deadline-Recovery-Policy anbinden** · geplant
- **SRV-03 · Nemisis advanceMatch an einen deterministischen Tick-Systemgraph anbinden** · geplant
- **SRV-04 · Allocation-, Lobby- und Ready-Deadlines ergänzen** · geplant
- **SRV-04 · Match Roster, Slot Reservation und Team-Zuordnung validieren** · geplant
- **SRV-04 · Playing Disconnect und Reconnect als Match-Policy integrieren** · geplant
- **SRV-04 · Autoritative Spawn- und Respawn-Validierung erweitern** · geplant
- **SRV-04 · Immutable Match Result und terminale Zustandszustellung definieren** · geplant
- **SRV-05 · Gameplay Eye Geometry von Camera Presentation isolieren** · geplant
- **SRV-06 · Expliziten Server Package Root und Gameplay-Manifest-Consumer anbinden** · geplant
- **SRV-07 · CPU Scheduling und Multi-Process Capacity Benchmark durchführen** · geplant
- **SRV-08 · Runtime-Failure-Klassifikation und begrenzte Management-Hooks integrieren** · geplant
- **SRV-09 · Eigenständiges Linux-x86-64 Release Package und Clean-Install-Test herstellen** · geplant
- **SRV-09 · systemd Host Supervisor, Berechtigungs- und Shutdown-Profil pilotieren** · geplant
- **SRV-09 · OCI Container und versionierte Release-/Rollback-Runbooks evaluieren** · geplant
- **SRV-10 · Fleet Controller, Ready Reserve und Rolling Update als Pilot evaluieren** · geplant
- **SRV-10 · Regionale QoS- und Matchmaking-/Online-Service-Verträge spezifizieren** · geplant
- **SRV-11 · Bestehende Headless Probes zu Server Load Harness erweitern** · geplant
- **SRV-12 · Server Production Readiness, Capacity/Soak/Recovery und Owner-Gates abnehmen** · geplant

↳ [NEM · P0 · SRV-00 · SRV-P01b · Server-Ressourcenbaseline und System-Slices erfassen](../tasks/SRV.md#nem-9b86fe40)
SRV-T21/T23: nachvollziehbarer Vergleich zum 22.11.2026-Beleg; gemeinsame Messbasis mit NET/PHY ohne doppelte Benchmark-Infrastruktur.

↳ [NEM · P0 · SRV-01 · SRV-P03a · HostedRound mechanisch in Runtime-, Match- und Transport-Verantwortungen schneiden](../tasks/SRV.md#nem-d028d569)
SRV-T01/T17/T21: gleiche akzeptierte Match-Ergebnisse und Tests; keine zweite Simulationsimplementierung.

↳ [NEM · P0 · SRV-02 · SRV-P02d · Host-Überlastungs- und Deadline-Recovery-Policy anbinden](../tasks/SRV.md#nem-7ac8578b)
SRV-T04/T05/T23: reproduzierbare Recovery ohne unzulässigen Zeitsprung; Schwellwerte aus Benchmark ableiten.

↳ [NEM · P0 · SRV-03 · SRV-P06b · Nemisis advanceMatch an einen deterministischen Tick-Systemgraph anbinden](../tasks/SRV.md#nem-b86f2ba5)
SRV-T02/T17/T20/T22: deterministische Phasen und gemeinsame Simulation; Gameplay-Änderungen separat abnehmen.

↳ [NEM · P0 · SRV-04 · SRV-P04a · Allocation-, Lobby- und Ready-Deadlines ergänzen](../tasks/SRV.md#nem-a6cd608d)
SRV-T08/T09: Timer bleibt bis bestätigtem Start stehen; unvollständige reservierte Lobby endet definiert; keine erfundenen Standardfristen.

↳ [NEM · P1 · SRV-04 · SRV-P04b · Match Roster, Slot Reservation und Team-Zuordnung validieren](../tasks/SRV.md#nem-7fc66a8b)
SRV-T08/T11/T12/T26: keine doppelt belegten Slots, konsistente reservierte Teams und gültige Direct-Connect-Legacy-Pfade.

↳ [NEM · P0 · SRV-04 · SRV-P04c · Playing Disconnect und Reconnect als Match-Policy integrieren](../tasks/SRV.md#nem-8c137f18)
SRV-T10–12: kein versehentlicher Match-Abbruch bei erlaubter Recovery; keine Übernahme alten Clientzustands.

↳ [NEM · P1 · SRV-04 · SRV-P06c · Autoritative Spawn- und Respawn-Validierung erweitern](../tasks/SRV.md#nem-b346d109)
SRV-T18: kein ungültiger Spawn im definierten aktuellen World State; bestehende Spawn- und Movement-Tests erhalten.

↳ [NEM · P0 · SRV-04 · SRV-P03c · Immutable Match Result und terminale Zustandszustellung definieren](../tasks/SRV.md#nem-fc773f4e)
SRV-T13/T14/T17: finaler State bleibt unveränderlich und nachvollziehbar auch nach verlorenem Endpaket.

↳ [NEM · P1 · SRV-05 · SRV-P05b · Gameplay Eye Geometry von Camera Presentation isolieren](../tasks/SRV.md#nem-666daea3)
SRV-T19/T20: keine unbeabsichtigte Änderung an Eye Geometry und Prediction; keine Render-Abhängigkeit im Gameplay-Vertrag.

↳ [NEM · P0 · SRV-06 · SRV-P05c · Expliziten Server Package Root und Gameplay-Manifest-Consumer anbinden](../tasks/SRV.md#nem-1efc27fe)
SRV-T06/T07/T19: Host startet unabhängig vom Checkout mit passender Closure; alle Negativfälle scheitern eindeutig.

↳ [NEM · P1 · SRV-07 · SRV-P08c · CPU Scheduling und Multi-Process Capacity Benchmark durchführen](../tasks/SRV.md#nem-923f7317)
SRV-T21/T22/T23/T24: Referenzkapazität samt Hardware/Map/Rate/Net/Seed/Reserve; keine Zahl aus P99 allein.

↳ [NEM · P1 · SRV-08 · SRV-P04e · Runtime-Failure-Klassifikation und begrenzte Management-Hooks integrieren](../tasks/SRV.md#nem-9edfc2fb)
SRV-T16/T25/T27/T28: Fehlerklassifikation, kontrollierte Recovery und keine unautorisierten Zustandsänderungen.

↳ [NEM · P1 · SRV-09 · SRV-P05d · Eigenständiges Linux-x86-64 Release Package und Clean-Install-Test herstellen](../tasks/SRV.md#nem-5668f6c4)
SRV-T19/T20/T21: installierbares Package startet und spielt vollständigen Match außerhalb des Build Trees; keine ungeprüfte Repin-/Release-Freigabe.

↳ [NEM · P1 · SRV-09 · SRV-P05e · systemd Host Supervisor, Berechtigungs- und Shutdown-Profil pilotieren](../tasks/SRV.md#nem-1ee53831)
SRV-T15/T16/T19/T25: wiederholbares privates Testdeployment mit kontrolliertem Exit; kein öffentlicher Host ohne zusätzliche Gates.

↳ [NEM · P2 · SRV-09 · SRV-P05f · OCI Container und versionierte Release-/Rollback-Runbooks evaluieren](../tasks/SRV.md#nem-ded0b173)
SRV-T19/T25/T28: reproduzierbarer Container-Kandidat und unabhängiger Paketpfad; nur nach gemessenem Nutzen freigeben.

↳ [NEM · P2 · SRV-10 · SRV-P10b · Fleet Controller, Ready Reserve und Rolling Update als Pilot evaluieren](../tasks/SRV.md#nem-adf68b53)
SRV-T25/T26: Pilot erhält laufende Matches bei normalen Updates und vermeidet Überbuchung; Entscheidung über größere Fleet offen.

↳ [NEM · P2 · SRV-10 · SRV-P10c · Regionale QoS- und Matchmaking-/Online-Service-Verträge spezifizieren](../tasks/SRV.md#nem-740361ba)
Entscheidungsnachweis nach SRV-12/NET-Gates; kein vorgezogener Account-/Progression-/Matchmaking-Build.

↳ [NEM · P1 · SRV-11 · SRV-P09a · Bestehende Headless Probes zu Server Load Harness erweitern](../tasks/SRV.md#nem-8627b62d)
SRV-T21–24: reproduzierbare echte Workload-Klassen, Negativtests für Grid/Process Failure, keine Vermischung von Client-/Server-CPU.

↳ [NEM · P0 · SRV-12 · SRV-P01c · Server Production Readiness, Capacity/Soak/Recovery und Owner-Gates abnehmen](../tasks/SRV.md#nem-c9fdbf0f)
G6–G8: gemessene Betriebsstabilität und bestätigte Result Integrity; keine ungeplanten Abbrüche oder unbounded Leaks im definierten Soak; Fleet erst danach.

---

### 🔗 Kanonische Consumer-Abhängigkeiten

↳ [NEM · P0 · Reproduzierbaren vollständigen Match-Test erstellen/prüfen](../tasks/BASE.md#nem-7893fa02)
Gemeinsame kanonische Aufgabe; SRV ergänzt den Server-Consumer und dessen Abnahme, kein neues Konkurrenzsystem.

↳ [NEM · P0 · Facility mit zwei echten Clients manuell abnehmen](../tasks/BASE.md#nem-e09692a3)
Gemeinsame kanonische Aufgabe; SRV ergänzt den Server-Consumer und dessen Abnahme, kein neues Konkurrenzsystem.

↳ [NEM · P2 · 6v6 und weitere Modi entscheiden](../tasks/BASE.md#nem-41c6f3f3)
Gemeinsame kanonische Aufgabe; SRV ergänzt den Server-Consumer und dessen Abnahme, kein neues Konkurrenzsystem.

↳ [ENG · P0 · AST-06 · Versionierte Asset-Packages und Client-/Server-Closure pilotieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AST.md#eng-adb82a30)
Gemeinsame kanonische Aufgabe; SRV ergänzt den Server-Consumer und dessen Abnahme, kein neues Konkurrenzsystem.

↳ [ENG · P1 · PHY-08 · Fixed-Tick-, Substep- und Physics-Snapshot-Scheduler evaluieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-1986e358)
Gemeinsame kanonische Aufgabe; SRV ergänzt den Server-Consumer und dessen Abnahme, kein neues Konkurrenzsystem.

↳ [NEM · P0 · MOV-09 · MOV-P07b · Gemeinsame Training-/Match-Profile und Compatibility Gate anbinden](../tasks/MOV.md#nem-7f40aa9a)
Gemeinsame kanonische Aufgabe; SRV ergänzt den Server-Consumer und dessen Abnahme, kein neues Konkurrenzsystem.

↳ [NEM · P0 · MOV-09 · Kanonischen Movement State und vollständige Prediction Serialization migrieren](../tasks/MOV.md#nem-9b0d04d7)
Gemeinsame kanonische Aufgabe; SRV ergänzt den Server-Consumer und dessen Abnahme, kein neues Konkurrenzsystem.

↳ [ENG · P0 · NET-00 · NET-P01 · Packet-/Command-/Snapshot-Trace und Network-Metriken etablieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/NET.md#eng-74e479b8)
Gemeinsame kanonische Aufgabe; SRV ergänzt den Server-Consumer und dessen Abnahme, kein neues Konkurrenzsystem.

↳ [NEM · P0 · NET-00 · NET-P01 · Historische 6v6-Baseline mit heutiger Revision wiederholen](../tasks/NET.md#nem-801e51af)
Gemeinsame kanonische Aufgabe; SRV ergänzt den Server-Consumer und dessen Abnahme, kein neues Konkurrenzsystem.

↳ [NEM · P0 · NET-01 · NET-P02b · Match Command Gaps und Pending-Queue-Recovery korrigieren](../tasks/NET.md#nem-dbe38394)
Gemeinsame kanonische Aufgabe; SRV ergänzt den Server-Consumer und dessen Abnahme, kein neues Konkurrenzsystem.

↳ [ENG · P0 · NET-02 · Datagram-Socket Status, Payload Budget und begrenzte Receive-Batches härten](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/NET.md#eng-6ee955f2)
Gemeinsame kanonische Aufgabe; SRV ergänzt den Server-Consumer und dessen Abnahme, kein neues Konkurrenzsystem.

↳ [ENG · P1 · NET-03 · Geschützte Session-, Connection- und Epoch-Verträge integrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/NET.md#eng-19ca9db9)
Gemeinsame kanonische Aufgabe; SRV ergänzt den Server-Consumer und dessen Abnahme, kein neues Konkurrenzsystem.

↳ [NEM · P0 · NET-03 · Match Compatibility Manifest und Ready-/Lifecycle-Integration](../tasks/NET.md#nem-5f802b07)
Gemeinsame kanonische Aufgabe; SRV ergänzt den Server-Consumer und dessen Abnahme, kein neues Konkurrenzsystem.

↳ [NEM · P1 · NET-05 · Autoritative Gameplay Event IDs und Prediction-/Feedback-Dedup integrieren](../tasks/NET.md#nem-281b54ec)
Gemeinsame kanonische Aufgabe; SRV ergänzt den Server-Consumer und dessen Abnahme, kein neues Konkurrenzsystem.

↳ [NEM · P1 · NET-10 · NET-P09 · Gameplay-Hitbox-Rig/Gameplay-Pose als Match-Consumer integrieren](../tasks/NET.md#nem-62c563a0)
Gemeinsame kanonische Aufgabe; SRV ergänzt den Server-Consumer und dessen Abnahme, kein neues Konkurrenzsystem.

↳ [NEM · P0 · NET-10 · Simultaneous Gameplay Resolution als explizite Match-Regel definieren](../tasks/NET.md#nem-3202f4a6)
Gemeinsame kanonische Aufgabe; SRV ergänzt den Server-Consumer und dessen Abnahme, kein neues Konkurrenzsystem.

↳ [NEM · P0 · NET-11 · NET-P10a · Bestehenden UDP-Impairment-Relay für reproduzierbare Profile ausbauen](../tasks/NET.md#nem-ef396702)
Gemeinsame kanonische Aufgabe; SRV ergänzt den Server-Consumer und dessen Abnahme, kein neues Konkurrenzsystem.

↳ [NEM · P0 · NET-12 · NET-P10d · Match/WAN/Fairness- und Langzeit-Abnahme durchführen](../tasks/NET.md#nem-ab36ad4a)
Gemeinsame kanonische Aufgabe; SRV ergänzt den Server-Consumer und dessen Abnahme, kein neues Konkurrenzsystem.

**Quellen:**
- [game/src/net/MatchServerMain.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchServerMain.cpp)
- [game/src/net/MatchCommandLine.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchCommandLine.cpp)
- [game/src/net/FacilityMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatch.cpp)
- [game/src/net/MatchSimulation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchSimulation.cpp)
- [game/src/net/MatchRules.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchRules.cpp)
- [game/include/nemisis/net/MatchRules.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/net/MatchRules.hpp)
- [game/include/nemisis/net/FacilityMatch.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/net/FacilityMatch.hpp)
- [game/src/net/FacilityMatchClient.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatchClient.cpp)
- [game/src/net/FacilityMatchCodec.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatchCodec.cpp)
- [game/include/nemisis/net/RemoteMatchPlayback.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/net/RemoteMatchPlayback.hpp)
- [game/src/net/GameAppMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp)
- [game/src/GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)
- [game/src/net/LoreMatchLayout.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/LoreMatchLayout.cpp)
- [game/src/dev/GreyboxWorld.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/dev/GreyboxWorld.cpp)
- [assets/maps/multiplayer/helion.match](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/assets/maps/multiplayer/helion.match)
- [assets/maps/multiplayer/nysa.match](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/assets/maps/multiplayer/nysa.match)
- [game/src/net/PrivateMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/PrivateMatch.cpp)
- [game/src/net/LoreProfile.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/LoreProfile.cpp)
- [cmake/FacilityMatch.cmake](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/cmake/FacilityMatch.cmake)
- [CMakeLists.txt](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/CMakeLists.txt)
- [CMakePresets.json](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/CMakePresets.json)
- [cmake/StageRuntimeData.cmake](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/cmake/StageRuntimeData.cmake)
- [.github/workflows/ci.yml](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/.github/workflows/ci.yml)
- [docs/HOSTING.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/HOSTING.md)
- [docs/recovery/ROADMAP.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/ROADMAP.md)
- [docs/recovery/PROGRESS.md#L1447-L1472](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/PROGRESS.md#L1447-L1472)
- [tests/hosted_match.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/hosted_match.py)
- [tests/match_lobby_timeout_tests.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/match_lobby_timeout_tests.cpp)
- [tools/match_test_network.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/match_test_network.py)
- [tests/local_facility_duel.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/local_facility_duel.py)
- [tests/match_rules_tests.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/match_rules_tests.cpp)
- [tests/match_codec_tests.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/match_codec_tests.cpp)
- [cmake/novacore-revision.txt](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/cmake/novacore-revision.txt)
- [cmake/novacore-ui-revision.txt](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/cmake/novacore-ui-revision.txt)

**SRV Keywords:** `dedicated-server` · `SRV` · `fixed-tick` · `headless` · `match-lifecycle` · `deployment` · `QA`

---

<a name="kapitel-15"></a>

## 🦴 Bereich 07 · ANM — Advanced Animation & Rigging Technology

**Technische Bestandsanalyse und Zielarchitektur · 06.12.2026.**

> **🦴 Bereich 07 · Advanced Animation & Rigging**
>
> Stand 06.12.2026 · Native Skeleton/Clip Runtime, Ozz optional, gemeinsame Project FPS Pose, Hand-IK, Compute Skinning und Studio Preview sind vorhanden. Ziel: allgemeine datengetriebene Rig-/Graph-/Pose-Verträge. Alle neuen ANM-Aufgaben offen. Keine visuelle oder Hardware-Produktionsfreigabe.

- **Neue eigene ANM Tasks** · 15
- **Phasen gesamt** · 13
- **Audit-Befunde** · 18 + 4 zusätzliche Prüfstellen
- **Neue Tests** · 28 · offen

### 🎮 Tatsächliche Nemisis-Pipeline und offene Integrationslücken

`PlayerSkeletalAnimator.cpp` (~842 Zeilen) enthält Clip-Auswahl, gemeinsame Companion-Hierarchie, spezifische Grip-/Finger-/Chest-Korrekturen, CPU- und Palette-Ausgabe. `PlayerAnimation.cpp` (~1077 Zeilen) steuert logische states, procedural gait/events, action weights. `PlayerFirstPersonRig.cpp` (~745 Zeilen) berechnet prozedurale joint/attachment frames. `DevRangeRenderScene.cpp` (~2432 Zeilen) enthält die tatsächliche FirstPersonPresentation, cooked marker lookup, mount/action policies und alternative A1-/Project-Pfade. `GameApp.cpp` sample→equipment→constraints→skin→submit; `GameAppMatch.cpp` Remote-Cadence und Presentation. Nicht alle logischen Pose-Layers werden automatisch auf importierte Skeletons übertragen. Native `PlayerAnimationFrame.pose` ≠ universelles Retargeting.

- **Idle** · Project M4 Armed Idle oder idle/stand/aim hint
- **Walk** · Developer Ready Walk Composition oder Walk
- **Sprint / Slide / Jump / Airborne / Fall / Wallrun / Mantle** · Ready Run Composition, run/sprint, dann walk/idle fallback
- **Crouch** · idle/stand fallback
- **Land** · eigener Clip falls vorhanden, sonst Idle
- **Reload / ADS / Fire** · reload/aim/idle fallback, separate action curves

`transitionDuration`: 80 ms Jump/Fall/Land/Slide/WallRun/Mantle; Sprint 120 ms; Idle/Walk/Airborne/Crouch 160 ms; Reload/ADS/Fire 100 ms. Runtime blockiert überlappende Fades; Game wartet. Playback delta wird per stride für Sprint 0,85–1,40, andere 0,75–1,20 skaliert (Land unskaliert); effektive Wall-Clock-Fade-Dauer daher nicht zwingend nominal. `PlayerAnimation` berechnet Gait und normalized clip phase separat; footsteps 0/0,5, mode-exit events, action progress; actual Skeletal Clip Time nicht identisch. Übergang Run→Idle→Slide reproduzieren; Current Pose als Start, keine Gameplay-Verzögerung. Historischer Ready/Run override seam wurde durch explizite Idle-/Walk-/Run-Kompositionen adressiert; nicht zurückbauen und nicht als volle authored movement coverage werten.

### 🏃 Advanced Movement · authored Motion Library

Erforderliche Semantics in Rig/Clip Mapping statt Teilstring-Suche. Idle armed; Walk/Run/Sprint nach forward/back/strafe/diagonal, Crouch idle/directional, start/stop/turn. Traversal: Jump takeoff/apex/fall/land, HoloStep deploy/contact/launch/recovery, Slide enter/loop/jump/stand exit, Wallrun left/right enter/loop/detach + walljump, Mantle reach/pull/transfer/exit, Vault, Dash enter/sustain/recovery, Hard Landing. Keine Pflicht je Phase eine Datei: markers/layers/graph. Actual coverage in Studio zeigen; missing required clip als Lücke, ausdrücklich genehmigte fallback als solche. Root Motion/warping nur desired motion an MOV/PHY, verified anchor und cancellation. Locomotion direction bereits in Frame (forward/right, movementAngleDegrees); bind an BlendSpace und sync groups. Footsteps mit actual contact marker + surface/support, visual pose muss bei schnellen chains nachziehen ohne die Autorität zu übernehmen. Event-IDs aus MOV/NET, action time/life und replay dedup; Mantle Mode Exit alleine reicht nicht als Completion.

### 👁️ First-Person / True Body / Viewmodel

Project-FPS Body und Arms teilen einen Pose Owner; Companion Merge prüft originale node IDs, parent/TRS/matrix, inverse binds, clip keys/tangents. Skin palette pro Mesh aus derselben global pose; kein zweiter Animationsclock. `socket_fps_eye` als anatomische Presentation-Referenz, `socket_rifle_ready` authored mount; stance eye ceiling clamp und projectStanceOffsetY vorhanden. Gameplay Eye und Aim bleiben unabhängig (SRV-234/MOV-169). Hybrid-Ansatz (shared character state/root und gezielte Viewmodel presentation) als Vorschlag; Projection/Depth/FOV/clearance mit RND-74 und MOV abnehmen, keine versteckten camera-relative bone/axis hacks. Visual near-wall lowering/clearance nutzt gemeinsame PHY queries, ändert keine capsule/hitreg. Lokale Blickrotation high frequency unabhängig von vollständigem Body sampling.

Aktueller Game-Ablauf: logical state pro fixed tick; pendingAnimationSeconds sammelt Zeit; `updateVisiblePlayerPose` verarbeitet bei Renderbedarf, samplePose → sampled sockets/eye → evaluateFirstPersonPresentation → targets → skinPose/constraints → submitActorMesh. Project nutzt bei Support joint palettes, lokale A1 meist CPU vertices; CPU fallback aus bereits gelöster Pose. Hidden vollständiges world body wird im FPS-Pfad nicht unnötig geskinnt. Bei erfolgreichem samplePose wird samplePending_ gesetzt; remote early return vor skinPose (missing eye/mount/grip) kann blockieren. ANM-F06 gezielt injizieren, abort/RAII + last valid publication, body/arms/equipment/palette/eye gemeinsam committen. Fehlerlogs begrenzen und klare required/optional resource policy.

### 🖐️ Bestehende Hand-IK erhalten und generalisieren

- **A1** · upper_arm.R/L → lower_arm → hand, socket_hand_r/l; direkte chain und uniform-positive frame
- **Project** · DEF-upper_arm → .001 → DEF-forearm → .001 → DEF-hand; echte weighted segments, nonuniform TRS
- **Ozz** · Gepinnter TwoBoneJob korrigiert local rotations; allgemeine solver API in Engine optional
- **Project solver** · affine inverse, polar orientation, authored pole, wrist orientation, twist/forearm/cuff/finger profiles

Project aktueller `kMaximumPasses=4` je Seite, position tolerance 0,001 m, orientation 0,5°; final residual entscheidet. Invalid rollt beide Arme zurück; unreachable behält best finite bounded pose. Mehrfachkopien/evaluateHandPose und joint lookup messen; prepared IDs, reusable scratch und dirty subtree nur bei gleichwertigem Ergebnis. Pole singularities/near reach, orientation, twist und positive/nonuniform scale testen; keine bone stretch, Gewichts- oder Achsenänderung als versteckter Fix. `fitElbowPolesToHands` enthält spezifische palm/knuckle plane und bias; Profile mit authored Achsen/limits und helper chain statt harte Namen. Bestehende A1/Project-Visual-/FP26-/Draft-Gates behalten; 1 mm residual allein ist keine Artist-Abnahme von Anatomie, Clipping oder contact quality.

### 🧩 Equipment, Sockets, Action Timeline

Cooked marker und joint socket: `socket_fps_eye`, `socket_rifle_ready`, `socket_palm_contact_r/l`, `socket_ads_sight`, `socket_reload_l`, `socket_muzzle`, `socket_eject`; letzteres als virtuelle FX/Presentation-Referenz, keine neue Gameplay-Berechnung. Engine GripProfile v1 + Studio Save/Load vorhanden, im Game kein allgemeiner loadGripProfile consumer nachgewiesen. Gemeinsames rig/attachment profile mit IDs, primary mount, contact roles, optional/required targets, pose library, action profile und version/hash. Mount owner → item frame → grips → IK → final pose/mesh/sockets. Bereits authored A1/Project/M4/Vesper-Pose und cooked markers erhalten; keine neuen per-item C++-Sonderzweige als langfristige Architektur. `blendWeaponMount` matrix lerp + orthonormalization; große rotation differences gegen rigid slerp prüfen. Joint limits und relative pose (neutral/hold/support/release/reach/recovery) mit anatomischen finger axes. Character clip, item part presentation, grip weights, Action state, notify/audio/FX dieselbe normalisierte Action-Time; authoritative gameplay duration aus Gameplay. Switch/Cancel/Respawn und replay dedup. Keine Konkurrenz zu späterem Gameplay Framework.

### 🌐 Remote Animation / 6v6

`RemotePoseCadence`: closeHz=30, far lane 15, phases staggered by slot, coalesces missed ticks. `GameAppMatch` nutzt camera cone, near threshold 30m, latest authoritative Duelist für velocity/action/pitch, interpolierten remotePlayback root; offscreen skip kann pose clock stehen lassen. NET-197 ist kanonische gemeinsame Timeline. ANM Consumer: absolute sample time, graph phase/life/asset rev, interpolate compatible states, no old root/new pose mix; on reappear reconstruct aktuelle Phase, spawn/teleport reset, events dedup. Screen/IK/mesh/skeleton/clip LOD getrennt, measured cost scheduler. Gameplay pose server fixed-tick unabhängig von Render LOD, cosmetic IK und GPU; ANM liefert Mapping/Sampler, NET-208 besitzt Hitbox Consumer, PHY-137/NET-207 History Query. CPU Pose/Renderer work/skin/submit getrennt messen; keine naive Addition von P99s oder gemessene 165-FPS-Zusage.

### 📦 Vorhandene Character Cooker

`cook_project_fps_candidate.py` verifiziert Source Hash und Topologie, explizite regions/ordinals statt runtime weight classifier, remappt positive influences und inverse-bind rows, erhält nötige ancestors/sockets/keys, disjoint Body/Arm-Subsets. `author_project_rifle_ready.py` Blender/Rigify physical palm frames, authored joint rotations, helper/weighted branches; `cook_project_rifle_ready.py` cookt Ready/ArmedIdle/Walk/Run-Kompositionen und Observer aus Source/Candidate, Marker und Source Hash. Rigify control rig bleibt authoring; Bake notwendige transforms/constraints, runtime helper erhalten. Asset cooker über AST-96/91, revisioned rig semantics/palette/clip output, no per-actor recook. Historical source oracle und actual deformed surface review erhalten. Retargeting (offline zuerst) semantic mapping, rest orientations/axis transform, relative motion, proportions, twist/helper chains und contacts; zwei echte kompatible Rigs gegen target joint/socket/vertex error. Runtime retarget optional nach Bedarf.

**Proposed Game module boundaries:** player/animation (NemisisAnimationParameters, Movement/AbilityAnimationPolicy, CharacterPresentation), player/equipment (EquipmentActionPresentation, FirstPersonPresentation, RigBinding), player/network (RemoteCharacterPresentation). Mechanical extraction, bestehende API/visual baseline erhalten; Novacore liefert generic runtime, Nemisis entscheidet Spielstil/Action Policy. Keine Big-Bang-Rewrites.

---

### 🔗 Arbeitspakete (native Links; Details in Roadmap)

↳ [NEM · P0 · ANM-00 · ANM-P01a · First-/Third-Person Asset- und Contact-Baseline sichern](../tasks/ANM.md#nem-3facc224)
Neuer ANM-Arbeitsauftrag; Status geplant, technische Details und Abnahme im nativen Task.

↳ [NEM · P0 · ANM-01 · ANM-P01e · SamplePending-Lifecycle und Remote Failure Recovery korrigieren](../tasks/ANM.md#nem-6711b053)
Neuer ANM-Arbeitsauftrag; Status geplant, technische Details und Abnahme im nativen Task.

↳ [NEM · P0 · ANM-02 · ANM-P03c · A1- und Project-Rig-spezifische Daten in Rig Profiles migrieren](../tasks/ANM.md#nem-d7abcfcd)
Neuer ANM-Arbeitsauftrag; Status geplant, technische Details und Abnahme im nativen Task.

↳ [NEM · P1 · ANM-03 · ANM-P04d · Bestehende Character-Cooker an AST Animation-Cook-Vertrag anbinden](../tasks/ANM.md#nem-2a4882e0)
Neuer ANM-Arbeitsauftrag; Status geplant, technische Details und Abnahme im nativen Task.

↳ [NEM · P0 · ANM-04 · ANM-P02b · Logische Character Animation und tatsächliche Clip-Zeit zusammenführen](../tasks/ANM.md#nem-df47d112)
Neuer ANM-Arbeitsauftrag; Status geplant, technische Details und Abnahme im nativen Task.

↳ [NEM · P1 · ANM-05 · ANM-P05c · Explizite Animation Clip Semantics und fehlende Traversal Assets inventarisieren](../tasks/ANM.md#nem-06fb8072)
Neuer ANM-Arbeitsauftrag; Status geplant, technische Details und Abnahme im nativen Task.

↳ [NEM · P1 · ANM-05 · ANM-P05e · Nemisis Locomotion-/Traversal-Pose-Policy an Movement States anbinden](../tasks/ANM.md#nem-94bc8fab)
Neuer ANM-Arbeitsauftrag; Status geplant, technische Details und Abnahme im nativen Task.

↳ [NEM · P0 · ANM-06 · ANM-P06b · Project-/A1-Hand-Constraints auf gemeinsamen Rig-Vertrag migrieren](../tasks/ANM.md#nem-749096b0)
Neuer ANM-Arbeitsauftrag; Status geplant, technische Details und Abnahme im nativen Task.

↳ [NEM · P0 · ANM-06 · ANM-P06c · Gemeinsame Body-/Arms-/Eye-/Equipment Pose Publication konsolidieren](../tasks/ANM.md#nem-99a2caad)
Neuer ANM-Arbeitsauftrag; Status geplant, technische Details und Abnahme im nativen Task.

↳ [NEM · P1 · ANM-07 · ANM-P07b · Nemisis Equipment-Presentation auf gemeinsame Grip-/Socket-Verträge umstellen](../tasks/ANM.md#nem-001124b9)
Neuer ANM-Arbeitsauftrag; Status geplant, technische Details und Abnahme im nativen Task.

↳ [NEM · P1 · ANM-07 · ANM-P07c · Pose Library und gemeinsame Equipment Action Timeline integrieren](../tasks/ANM.md#nem-ecea89c4)
Neuer ANM-Arbeitsauftrag; Status geplant, technische Details und Abnahme im nativen Task.

↳ [NEM · P1 · ANM-08 · ANM-P08e · Local/Remote Animation Budgets und GPU-/CPU-Fallbacks im Game messen](../tasks/ANM.md#nem-5fe179fa)
Neuer ANM-Arbeitsauftrag; Status geplant, technische Details und Abnahme im nativen Task.

↳ [NEM · P1 · ANM-09 · ANM-P09b · ANM Consumer der gemeinsamen NET Presentation Timeline implementieren](../tasks/ANM.md#nem-64f89cf9)
Neuer ANM-Arbeitsauftrag; Status geplant, technische Details und Abnahme im nativen Task.

↳ [NEM · P1 · ANM-09 · ANM-P09c · Gameplay Pose in NET Hitbox-/SRV-Consumer anbinden](../tasks/ANM.md#nem-807e4596)
Neuer ANM-Arbeitsauftrag; Status geplant, technische Details und Abnahme im nativen Task.

↳ [NEM · P0 · ANM-12 · ANM-P06e · Nemisis First-/Third-Person und 6v6 Animation Production Acceptance](../tasks/ANM.md#nem-a0e561eb)
Neuer ANM-Arbeitsauftrag; Status geplant, technische Details und Abnahme im nativen Task.

↳ [NEM · Draft #129 · Native Observer-Landung belegen](../tasks/BASE.md#nem-0e21a7a3)
Gemeinsame kanonische Aufgabe; ANM ergänzt ausschließlich seinen Consumer-Vertrag.

↳ [NEM · Draft #130 · First-Person Wallrun-Kontakt prüfen](../tasks/BASE.md#nem-d018da23)
Gemeinsame kanonische Aufgabe; ANM ergänzt ausschließlich seinen Consumer-Vertrag.

↳ [NEM · P1 · Issue #6 auf verbleibende FP-Anforderungen triagieren](../tasks/BASE.md#nem-d4a591ad)
Gemeinsame kanonische Aufgabe; ANM ergänzt ausschließlich seinen Consumer-Vertrag.

↳ [NEM · P1 · FP26 und Weapon-Sockets im Spiel reviewen](../tasks/BASE.md#nem-c9666f3f)
Gemeinsame kanonische Aufgabe; ANM ergänzt ausschließlich seinen Consumer-Vertrag.

↳ [ENG · P1 · RND-06 · First-/Third-Person Rendering und Skinning-Presentation optimieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/RND.md#eng-f7ba1998)
Gemeinsame kanonische Aufgabe; ANM ergänzt ausschließlich seinen Consumer-Vertrag.

↳ [ENG · P1 · AST-05 · Skeleton-/Animation-Assets separat cooken und Kompression prüfen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AST.md#eng-5060b20d)
Gemeinsame kanonische Aufgabe; ANM ergänzt ausschließlich seinen Consumer-Vertrag.

↳ [ENG · P0 · PHY-03 · Gemeinsame Ray-/Shape-/Overlap-Query-API mit Filter und Fehlerstatus schneiden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-d7a18692)
Gemeinsame kanonische Aufgabe; ANM ergänzt ausschließlich seinen Consumer-Vertrag.

↳ [ENG · P0 · PHY-05 · Moving-/Rotating-Support mit Start-/Target-Pose und lokalen Anchors](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-e4f9a8ba)
Gemeinsame kanonische Aufgabe; ANM ergänzt ausschließlich seinen Consumer-Vertrag.

↳ [ENG · P1 · PHY-09 · Historischen Hitbox-Asset-/Physics-Pose-Vertrag vorbereiten](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-87e1a6ed)
Gemeinsame kanonische Aufgabe; ANM ergänzt ausschließlich seinen Consumer-Vertrag.

↳ [ENG · P1 · MOV-06 · Typisierte Traversal Candidates, Motion Curves und sichere Entry/Exit Contracts entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/MOV.md#eng-4df24cd6)
Gemeinsame kanonische Aufgabe; ANM ergänzt ausschließlich seinen Consumer-Vertrag.

↳ [NEM · P0 · MOV-08 · MOV-P09a · Predicted Aim und High-frequency Presentation Look trennen](../tasks/MOV.md#nem-62b6d493)
Gemeinsame kanonische Aufgabe; ANM ergänzt ausschließlich seinen Consumer-Vertrag.

↳ [ENG · P1 · MOV-09 · Movement Events, Presentation Dedup und Animation-/Audio-Vertrag definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/MOV.md#eng-fc60e4e4)
Gemeinsame kanonische Aufgabe; ANM ergänzt ausschließlich seinen Consumer-Vertrag.

↳ [NEM · P1 · NET-05 · Autoritative Gameplay Event IDs und Prediction-/Feedback-Dedup integrieren](../tasks/NET.md#nem-281b54ec)
Gemeinsame kanonische Aufgabe; ANM ergänzt ausschließlich seinen Consumer-Vertrag.

↳ [NEM · P1 · NET-06 · NET-P06b · Remote Root, Animation und Equipment auf eine Timeline bringen](../tasks/NET.md#nem-1a21371b)
Gemeinsame kanonische Aufgabe; ANM ergänzt ausschließlich seinen Consumer-Vertrag.

↳ [NEM · P1 · NET-10 · NET-P09 · Gameplay-Hitbox-Rig/Gameplay-Pose als Match-Consumer integrieren](../tasks/NET.md#nem-62c563a0)
Gemeinsame kanonische Aufgabe; ANM ergänzt ausschließlich seinen Consumer-Vertrag.

↳ [NEM · P1 · SRV-05 · SRV-P05b · Gameplay Eye Geometry von Camera Presentation isolieren](../tasks/SRV.md#nem-666daea3)
Gemeinsame kanonische Aufgabe; ANM ergänzt ausschließlich seinen Consumer-Vertrag.

**Quellen:**
- [game/src/player/PlayerSkeletalAnimator.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSkeletalAnimator.cpp)
- [game/src/player/PlayerAnimation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerAnimation.cpp)
- [game/src/GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)
- [game/src/net/GameAppMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp)
- [docs/recovery/PHASE5_M4_ARMED_IDLE.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/PHASE5_M4_ARMED_IDLE.md)
- [docs/recovery/FIRST_PERSON_RECOVERY.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/FIRST_PERSON_RECOVERY.md)
- [docs/recovery/PROGRESS.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/PROGRESS.md)
- [game/include/nemisis/player/PlayerSkeletalAnimator.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/player/PlayerSkeletalAnimator.hpp)
- [game/src/player/ProjectHandConstraints.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/ProjectHandConstraints.cpp)
- [game/src/player/PlayerHandConstraints.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerHandConstraints.cpp)
- [tools/assets/cook_project_rifle_ready.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/assets/cook_project_rifle_ready.py)
- [tools/assets/author_project_rifle_ready.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/assets/author_project_rifle_ready.py)
- [tools/assets/cook_project_fps_candidate.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/assets/cook_project_fps_candidate.py)
- [game/src/player/PlayerFirstPersonRig.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerFirstPersonRig.cpp)
- [game/src/dev/DevRangeRenderScene.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/dev/DevRangeRenderScene.cpp)
- [game/include/nemisis/net/RemotePoseCadence.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/net/RemotePoseCadence.hpp)
- [game/src/net/MatchRules.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchRules.cpp)
- [tests/player_hand_constraints_tests.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/player_hand_constraints_tests.cpp)
- [docs/recovery/ASSET_COORDINATE_CONTRACT.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/ASSET_COORDINATE_CONTRACT.md)
- [CMakeLists.txt](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/CMakeLists.txt)
- [engine/src/animation/CMakeLists.txt](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/animation/CMakeLists.txt)
- [cmake/OzzAnimation.cmake](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/cmake/OzzAnimation.cmake)

**ANM Keywords:** `animation` · `rigging` · `ANM` · `ozz` · `skinning` · `pose` · `constraints` · `studio` · `QA`

---

---

<a name="kapitel-16"></a>

## 🎮 Bereich 08 · Advanced Gameplay Framework

**Stand: Analyse 06.12.2026, Planung offen.** Audit 06.12.2026 · Novacore `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Nemisis `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf` (aus bisherigen Pin-Prüfungen; Engine main ≠ Consumer).

- **Neue Tasks in Nemisis** · 22
- **GPL gesamt** · 47 Tasks · 20 Befunde · 30 Regressionen
- **Neue GPL-Tasks erledigt** · 0/47 · Status-Momentaufnahme

- **GPL · neue Tasks Nemisis (0/22)** · 0 %

**Keine neuen Builds, Gameplay-Replays, Performance-/WAN-/Owner-Abnahmen.** Bestehende Nachweise und Status bleiben erhalten.

<a name="kapitel-17"></a>

## 🎮 GPL · Nemisis Gameplay — tatsächliche Consumer und Migration

**Quellcode belegt** **Neue Tests offen**

`nemisis_match` (cmake/FacilityMatch.cmake) ist gemeinsamer statischer Simulation-Consumer von Game und Dedicated Host. Movement, Equipment, Health und Match Rules sind bereits renderfrei wiederverwendbar. Das muss erhalten bleiben. `GameApp::onFixedTick` (L456 ff.) delegiert Match früh; lokal folgen ECS-Input/Movement/Interaction/Equipment/Range/Health/Respawn/Feedback. `MatchArena::simulate` verarbeitet kompakte Duelist-Strukturen. `PrivateMatch::tick` erzeugt Human-/Bot-Inputs und nutzt advanceMatch. Keine vollständige Neuentwicklung oder ungeprüfte Balanceänderung.

### Aktuelle Player- und Item-Verträge

- **Local ECS** · Name, Transform, PlayerIdentity, LocalPlayer, Loadout, Health, View, Network, MovementState, WeaponRuntimeState.
- **Duelist** · Movement, View, active/holstered Equipment, Health, ACK, Score, Respawn, Hits, SpawnTick.
- **MatchFrame** · Rules, LayoutFingerprint, 12 Players, zwei Team Scores, Tick, Remaining, Phase, Interrupted.
- **Health** · 150 Max/Current als bestehender Default; eliminated. Keine separate Armor-/Shield-Ressource in PlayerHealthComponent.

GameApp::resetDevRangeState (L2463–2524) setzt Props, Movement/Transform/View, Health, aktives/holstered Equipment, Input/Prediction, Animation/Camera und Audio zurück. MatchArena::spawn (L121–143) initialisiert Movement, View, festes Loadout, Health/Respawn, separat Life Tick und Präsentationsreset. Bei Elimination kehrt MatchArena::simulate früh zurück; lokaler Pfad verarbeitet Movement/Equipment vor Health/Respawn. Teste ausdrücklich die gewünschte Training-Ausnahme, kein Fehler als reproduziert ausgeben. Match-/Player-/Life- und Scenario-Scopes getrennt halten.

### Definitions und Loadouts

Lokaler Startup registriert configs/input/default_input.json, movement/player_movement.json, render/dev_range_render.json, weapons/core_trio.json und game_modes/tdm_control.json. applyLoadedConfigs konsumiert Input, Movement, Render und Weapons; modes nicht. WeaponSystem lädt JSON, bei fehlgeschlagenem LoadFromConfig wird Prototype Loadout registriert. MatchArena baut seine festen zwei Definitionen über registerPrototypeLoadout auf. Lokale Loadout-/Attachment-Daten sind damit keine autoritative Match-Policy. Match HUD fragt lokale weapons_ Registry neben predicted/confirmed State ab; UI-Werte können bei unterschiedlichen Definitionen divergieren. Manifest/Pins vereinheitlichen, bestehende Competitive Profile bis Abnahme erhalten.

Equipment Definition und Runtime State sind schon getrennt. Runtime hält Definition ID, aktuelle Ressourcen, Action-/Shot-Counter, Cooldown, Reload, ADS Alpha, Offsets und Progress. equipWeapon findet holstered State per Definition ID; eigene ItemInstanceId erforderlich für mehrere Items gleicher Definition. Match nutzt zwei feste Slots. Tests sichern die bestehende Holster-Pause ausdrücklich; Timer werden im abgelegten State nicht fortgeschrieben. Unbegrenzte Reserve im aktuellen Reload-Modell ist Prototypvertrag; begrenzte Ressourcen und zusätzliche Items nur als optionale Policy. Zeitwerte sind Float-Timer; Scheduling, Rundung und Replay-Semantik explizit an SRV Clock anbinden. Metriken aus Definition sind Schätzungen, nicht tatsächliche Simulationsmessungen.

### Attachment Validation / Gameplay-Presentation

Sechs Slots sind tatsächlich definiert (Optic, Barrel, Muzzle, Underbarrel, Magazine, Stock). Builder kombiniert Modifier und erzeugt AttachmentBuildSummary. Falschslot/duplicate ID/Host-Compatibility werden in Builder nicht vollständig geprüft; setAttachment schreibt direkt, UserSettingsPersistence prüft primär Existenz. `syncRuntimeLoadout` baut Summary auch bei unverändertem Loadout auf. `mobilityModifier` wird berechnet; produktiver MOV-Consumer nicht nachgewiesen. Owner entscheidet Wirkung; keine heimliche Movement-Änderung. GPL-/ANM-Asset-Vertrag: Gameplay Compatibility und Item/Action Identity in GPL, Grip/Socket/Pose/Presentation in ANM. Cache auf Revisionen, UI zeigt definierte aktuelle Effective Revision, HUD erhält Owner predicted und confirmed States getrennt.

### Virtuelle Action-State-Correctness

WeaponShot.cpp benutzt Legacy-Fallback bei near-zero Runtime-Offset: gültiger Nullwert muss von fehlend unterschieden werden. FireResult-Telemetrie und Query verwenden unterschiedliche ADS-Eingaben; aus bestätigtem Action Result und Herkunft abgeleitete Werte getrennt kennzeichnen. Config-Felder für aggregierten virtuellen Damage beschreiben keinen nachgewiesenen Multi-Query-Vertrag; im untersuchten Pfad wird eine einzelne Query erstellt. Keine neue Gameplay-Balance oder reale Waffenoptimierung; nur State-, Typ-, Validierungs- und Consumer-Korrektheit. Eindeutige Action ID enthält MatchEpoch/Entity/Life/Item/Sequence; NET/MOV Event Identity wiederverwenden.

### Health und Training Scenario

PlayerHealth::applyDamage prüft Alive, wendet Zone Modifier an, begrenzt auf verbleibende Health und aktualisiert Elimination. SourcePlayerId/tick sind im Request, aber noch keine Event History. DebugTarget hat eigene Mutation; Training berechnet den Zone Modifier vor dem Target-Commit, Match in applyDamage. Gemeinsamen Effect Context nutzen, Zone genau einmal anwenden. Query Geometry kommt aus PHY/NET; GPL entscheidet validierte virtuelle Attribute-/Score-Veränderung. Training-Regeneration: 3 s Delay, 12 Health/s laut DevRangeSessionTuning; Match hat diese Logik nicht im geprüften Pfad. Target/Character Respawn, Drill Pressure, Lane Scores, Accuracy, Streaks, Multipliers, Best Scores und MovementLab sind echte vorhandene Trainingsfunktionen. Nicht durch eine allgemeine Framework-Migration löschen. „Armor hit“ ist heute ein Presentation-Label ohne separate Armor Resource im Health Component; typisierte Result Events sollen diesen Unterschied sichtbar machen.

### Ability Consumer

Vorhandene Dash, Slide, HoloStep, Wallrun/Gravity Boots und Mantle haben eigene MOV-State/Timer/Cues. GPL definiert Aktivierungs-/Kosten-/Cancellation-Vertrag, MOV bestätigt die Bewegung. Sprint wird im Equipment Request aus Held Inputs, Airborne aus Movement Mode abgeleitet; gemeinsame bestätigte Action Conditions statt impliziter gemischter Quelle. Bestehende Movement Replays und Owner Feel erhalten. Keine ungefragte Verbotsmatrix für kombinierte Actions. ANM erhält ActionIdentity, Phase, Progress, CancelReason, ItemInstance, Life; Audio/UI nur Result-Consumer.

### Interaction und Game Modes

Vier statische Dev Range Pickups: XZ-Distanz, keine allgemeine Ownership-Transaktion oder Entity-Lifecycle; Training-Auswahlstation klar benennen. Eine echte konsumierbare Item Instance als begrenzter Test-Pilot, PHY Range/Visibility und Lifecycle prüfen. AuthoredWorld akzeptiert aktuell nur genau einen spawn marker, andere Typen abgelehnt; keine vorhandene allgemeine Interaction-Authoring-Funktion behaupten. WORLD/AST liefern Archetype/Prefab/Map-Daten; GPL Factory setzt Gameplay Components.

MatchMode kennt Duel und TeamDeathmatch, Config tdm_control.json zusätzlich Control ohne Runtime-Consumer. Explizite TeamId/ParticipantRole an bestehenden SRV-Roster anbinden statt dauerhaft slot%2. Game Mode Rules besitzen Validate/Start/OnEvent/Update/EvaluateOutcome; Host/Lifecycle bleibt SRV. Objective State (Neutral, Progress, Contested, Owned) ist spätere Forschungsoption: PHY Occupancy, GPL Rule/Score, NET Relevance. Recovery Roadmap priorisiert 1v1 plus manuelle Abnahme, weitere Modi/Arsenal/Accounts/Progression bleiben zurückgestellt.

### Simulation-/UI-Verträge und Acceptance

advanceMatch simuliert alle Actors, zeichnet History auf, löst Ergebnisse sequenziell auf. NET-10 definiert bereits Simultaneous Resolution; GPL erweitert Evaluation/Commit für Effects, Item-Transfers, Objective/Score und Life. Keine unkontrollierte Container-Iterationsabhängigkeit. Replays umfassen Manifest, Initialstate, accepted commands, Entity/Life/Item IDs, Action Decisions, Random State, Effect Results und State Hash. Remote-/Owner-Schemas aus NET; derzeit Codec auf ar_01/sidearm_01 und feste Health/Respawn-Felder zugeschnitten. Neue Schemas nicht parallel zum NET Codec bauen. CharacterGameplayView enthält Life, Attributes, Equipment, AbilityAvailability, InteractionPrompt und MatchPresentation. Bestätigte Health/Score/Objective, vorhergesagte lokale Feedback-/Resource-Zustände mit Reconciliation, Prompt read-only. Menu Preview nie mit autoritativer Match Definition vermischen.

**Ziel:** `game/src/gameplay/` kann schrittweise NemisisCharacter, AttributeProfiles, AbilitySet, ActionPolicy, Equipment, DamageRules, Interactions, MatchRules, TrainingScenario aufnehmen. Jede Extraktion mit tatsächlichem Consumer, Tests und exaktem Pin. 1v1 vor 6v6, WAN/Soak mit NET/SRV, visuelle Owner-Abnahme separat. Keine neuen Build-/Gameplay-Ergebnisse aus diesem Audit.

---

<a name="kapitel-18"></a>

## 🧩 Native GPL-Arbeitspakete

Die kanonischen Tasks enthalten vollständige fünf Umsetzungsschritte, Quellen, Dependencies und Abnahmen. Die kurzen Anzeigen verweisen auf dieselben IDs.

### GPL-00 · Baseline & Gameplay Diagnostics

↳ [NEM · P0 · GPL-00 · GPL-P01a · Gemeinsame Gameplay-Baseline für Training, Private Match und Host erfassen](../tasks/GPL.md#nem-50be4ffe)
GameApp::onFixedTick hat getrennte lokale und Match-Pfade; MatchArena/advanceMatch teilen bereits Motor, Equipment und Health. **Abnahme:** GPL-T01/T30: reproduzierbare Ausgangsdaten, keine implizite Balanceänderung.

### GPL-01 · Correctness Foundation

↳ [NEM · P0 · GPL-01 · GPL-P02a · Gameplay-Definitionen vor Registry-Mutation vollständig validieren](../tasks/GPL.md#nem-b942ecc2)
WeaponSystem.cpp: intOrU16 castet direkt; unbekannte Class fällt auf AssaultRifle zurück; fehlende ID beendet Liste; insert_or_assign überschreibt doppelte IDs. **Abnahme:** GPL-T02/T04/T05; keine ungültige Definition veröffentlicht; bisherige gültige Assets weiterhin ladbar.

↳ [NEM · P0 · GPL-01 · GPL-P02c · Attachment-Slots und Host-Kompatibilität lückenlos prüfen](../tasks/GPL.md#nem-c4cc6e7c)
buildWeaponWithAttachments iteriert IDs ohne Slot-Abgleich oder Duplikatprüfung; setAttachment schreibt direkt; UserSettingsPersistence prüft nur Existenz. **Abnahme:** GPL-T06/T07; valide bestehende Kombinationen bleiben erhalten, keine ungültige Modifier-Anwendung.

↳ [NEM · P0 · GPL-01 · GPL-P04a · Gültige Nullwerte im virtuellen Action-State ausdrücklich repräsentieren](../tasks/GPL.md#nem-8b6b3ff9)
WeaponShot.cpp benutzt near-zero Runtime-Offset als fehlenden Wert; Legacy-Fallback ist eine andere Semantik. FireResult-Telemetrie und Query verwenden verschiedene ADS-Eingaben. **Abnahme:** GPL-T13; kein unbeabsichtigter Legacy-Fallback bei gültigen Werten. Kein Balance-Tuning in diesem Fix.

↳ [NEM · P0 · GPL-01 · GPL-P03a · Health-/Damage-Domäne und gültige Life-State-Übergänge absichern](../tasks/GPL.md#nem-2b805997)
PlayerHealth.cpp nutzt min/max; sourcePlayerId und tick werden nicht für Events genutzt; DebugTarget hat eigene Health-Semantik. **Abnahme:** GPL-T14/T16; gültige Zustände bleiben endlich und innerhalb ihrer Domäne.

↳ [NEM · P0 · GPL-01 · GPL-P03b · Explizite Life-State-Action-Permissions im lokalen und Match-Pfad prüfen](../tasks/GPL.md#nem-89f38850)
MatchArena::simulate kehrt bei eliminated zurück; GameApp verarbeitet Movement/Equipment vor Health/Respawn. **Abnahme:** GPL-T14; kein unbeabsichtigtes Gameplay während nicht aktiver Life.

↳ [NEM · P0 · GPL-01 · GPL-P04b · Zeitabhängige virtuelle Equipment-Aktionen an gemeinsamen Tick-Vertrag anbinden](../tasks/GPL.md#nem-9f077ee5)
simulateWeaponTick reduziert Float-Timer auf null und setzt Dauer neu; Metrics sind Definitionsschätzungen. Holstered-Timer-Pause ist getestet. **Abnahme:** GPL-T11/T12; dokumentierte Tick-Termine und unveränderte akzeptierte Regeln.

### GPL-03 · Character Framework

↳ [NEM · P0 · GPL-03 · GPL-P03d · Lokale Reset- und Match-Respawn-Operationen zusammenführen](../tasks/GPL.md#nem-f18c2241)
GameApp::resetDevRangeState setzt viele Systeme einzeln zurück; MatchArena::spawn plus Client-Resets separat. **Abnahme:** GPL-T15/T25; vollständiger, konsistenter Lifecycle ohne Duplikate.

↳ [NEM · P0 · GPL-03 · GPL-P01c · Gemeinsame Gameplay-Systeme aus GameApp und MatchArena extrahieren](../tasks/GPL.md#nem-63d5e887)
GameApp::onFixedTick verzweigt vor lokalem Equipment/Damage; MatchArena::simulate und nemisis_match sind funktionierende Baseline. **Abnahme:** GPL-T01/T30; 1v1-Slice erhalten; gemeinsame Game-Regeln nicht doppelt implementiert.

### GPL-04 · Attributes & Effects

↳ [NEM · P1 · GPL-04 · GPL-P05d · Training- und Match-Health über gemeinsame Effect-Commit-Verträge führen](../tasks/GPL.md#nem-b0c0c598)
DebugTarget und PlayerHealth verwenden getrennte Mutation; Zone-Multiplikation liegt an unterschiedlichen Stellen. **Abnahme:** GPL-T16/T17/T24; gleiche Regeln liefern gleiche Resultate; PHY/NET bleiben Query Owner.

### GPL-05 · Ability Framework

↳ [NEM · P1 · GPL-05 · GPL-P06c · Bestehende Movement-Abilities schrittweise an gemeinsamen GPL-Lifecycle anbinden](../tasks/GPL.md#nem-87322bb4)
MOV-P08b/HoloStep, Dash, Slide, Wallrun und Traversal bleiben kanonische Implementierungen. **Abnahme:** GPL-T18/T19/T20; MOV-Regression und Owner Feel-Gate erhalten.

### GPL-06 · Inventory & Equipment

↳ [NEM · P0 · GPL-06 · GPL-P04d · Bestehende Equipment States auf Item Instances migrieren](../tasks/GPL.md#nem-142b7552)
Training nutzt equipWeapon/Vector; MatchArena tauscht zwei feste states. Holster-Pause und per-item Ressourcen sind bestehende Testverträge. **Abnahme:** GPL-T09/T11/T12/T15; bestehende akzeptierte virtuelle Spielregeln bleiben erhalten.

↳ [NEM · P1 · GPL-06 · GPL-P07c · Mobility Modifier über vereinbarten MOV-Attributvertrag entscheiden](../tasks/GPL.md#nem-eef8667a)
AttachmentBuildSummary berechnet mobilityModifier; produktiver Movement-Consumer wurde im Audit nicht gefunden. **Abnahme:** GPL-T01/T08/T20; keine heimliche Änderung des Movement Feel.

↳ [NEM · P1 · GPL-06 · GPL-P07d · Gemeinsame Equipment View Models für Menü, HUD und Presentation bereitstellen](../tasks/GPL.md#nem-a793ab41)
Match HUD liest lokale weapons_ Registry, während MatchArena feste Prototype-Definitions hält; Training hat Effective Build Summary. **Abnahme:** GPL-T08/T25/T26; UI zeigt State/Definition desselben gültigen Profils.

### GPL-07 · World Interaction

↳ [NEM · P1 · GPL-07 · GPL-P07f · Training Station und konsumierbare Item-Pickup als gemeinsame Consumer pilotieren](../tasks/GPL.md#nem-67068320)
Vier statische Pickup-Einträge; Auswahl horizontal; keine allgemeine Item-Übertragung. AuthoredWorld lehnt andere Marker als spawn ab. **Abnahme:** GPL-T21/T22/T28; Station und echter Transfer sind unterscheidbar.

### GPL-08 · Gameplay Rules & Events

↳ [NEM · P1 · GPL-08 · GPL-P08b · Gemeinsame GPL-Commit-Phasen in Nemisis Match/Training integrieren](../tasks/GPL.md#nem-0cdadc6a)
advanceMatch sammelt Queries, zeichnet History auf, löst Ergebnisse sequenziell auf; NET-P10 besitzt Simultaneous Policy. **Abnahme:** GPL-T01/T22/T24/T30; keine unbeabsichtigte Container-Iterationsabhängigkeit.

↳ [NEM · P1 · GPL-08 · GPL-P08d · Tatsächliche Match-Mode-Config und unterstützte Regeln vereinheitlichen](../tasks/GPL.md#nem-cef3ed19)
tdm_control.json enthält TDM und Control; applyLoadedConfigs konsumiert modes nicht; MatchMode nur Duel/TDM. **Abnahme:** GPL-T23/T26; Config-Felder entsprechen tatsächlichem Runtime-Support.

↳ [NEM · P1 · GPL-08 · GPL-P08e · Dev Range Session als eigenständigen Gameplay Scenario Consumer organisieren](../tasks/GPL.md#nem-04cbacf6)
DevRangeSession enthält Drill-/Lane-Scores, Regeneration, Target Pressure, Reset und MovementLab; Recovery fordert Match unabhängig von Dev Range. **Abnahme:** GPL-T01/T15/T25/T30; kein Verlust bestehender Practice-Funktionen.

### GPL-09 · Prediction & Replication

↳ [NEM · P0 · GPL-09 · GPL-P09a · GPL Definition Closure in vorhandenes Match Compatibility Manifest integrieren](../tasks/GPL.md#nem-ae86e681)
MatchArena nutzt C++-Defaults, lokaler Pfad JSON und Attachments. AST/NET/SRV Manifest ist schon geplant. **Abnahme:** GPL-T26; Game-Pin und tatsächliche Gameplay Closure vor Ready kompatibel.

↳ [NEM · P1 · GPL-09 · GPL-P09c · GPL-States und Events in vorhandene Prediction/Reconciliation integrieren](../tasks/GPL.md#nem-b1abe8d7)
Matchclient verwendet aktives Replay; lokale Diagnose ist separat. WeaponRuntimeState/holstered werden bereits serialisiert. **Abnahme:** GPL-T25/T26/T27/T30; keine doppelte Mutation/Feedback bei Replay.

### GPL-11 · Advanced Gameplay R&D

↳ [NEM · P2 · GPL-11 · GPL-P08f · Objective- und Control-Verträge als späteren Research-Pilot evaluieren](../tasks/GPL.md#nem-e0abd7ad)
Control steht in tdm_control.json, nicht in MatchMode. Recovery Roadmap verschiebt weitere Modi bis Match-Abnahme. **Abnahme:** GPL-T23/T24; Forschungsoption, keine beschlossene neue Spielmechanik.

### GPL-12 · Production Acceptance

↳ [NEM · P0 · GPL-12 · GPL-P01e · Nemisis Gameplay Production Acceptance mit 1v1 und 6v6 abnehmen](../tasks/GPL.md#nem-a0306746)
Recovery Roadmap fordert vollständigen Match, manuelle Abnahme, konsistente Health/Ammo/Score/Timer; Headless CI allein reicht nicht. **Abnahme:** GPL-T01/T14/T15/T24–30; keine neue Balance-/Mode-Freigabe aus grüner CI ableiten.

**Quellen:**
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

<a name="kapitel-19"></a>

## 🧩 Fachanalyse 09 · Core Engine & ECS Technology

**Nemisis · Entwicklungsvertrag** · Stand **6. Dezember 2026**

**Geplant** · **Quellcode-Audit** · **Abnahme offen**

Audit 06.12.2026 · Engine Main `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game Main `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · beide Nemisis-Pins `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Codebasis der unmittelbar vorausgegangenen Fachanalyse; keine neue Implementierung oder Testausführung. Vor Arbeit erneut Revisionen/Consumer prüfen.

- **Native CORE Tasks dieses Projekts** · 6
- **Neue CORE Tasks insgesamt** · 47
- **Dokumentierte Fachbereiche** · 9/14
- **Neue Abnahmen** · offen

- **CORE-Tasks dieses Projekts abgeschlossen (0/6, Snapshot)** · 0 %

**Nächste Schritte:** [01 · Nemisis | Roadmap & Milestones](Roadmap.md) · [00 · Gemeinsame Integration & Revisionsregister](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/reference/Revisionsregister.md); alle technischen Arbeitsschritte und Abhängigkeiten stehen in den verknüpften nativen Tasks.

↳ [NEM · P0 · CORE-00 · CORE-P01b · Tatsächliche ECS-/Application-Consumer und Pointer-Lifetimes inventarisieren](../tasks/CORE.md#nem-b4288c36)
CORE-T06/T08/T17/T33; tatsächliche Consumer- und Lifetime-Inventarliste sowie Replay vor Migration.

↳ [NEM · P0 · CORE-07 · CORE-P04e · Nemisis Application-Consumer auf gemeinsame Phasen und sichere Stop-Verträge migrieren](../tasks/CORE.md#nem-a854eb3a)
CORE-T14–T17/T20/T34; MOV-08 und SRV-02 bleiben canonical, Game-Pin erst nach Abnahme.

↳ [NEM · P0 · CORE-11 · CORE-P02e · Lokalen Player-/Camera-ECS-Consumer und Match-Spiegel auf sichere Core-Verträge migrieren](../tasks/CORE.md#nem-d25ee22c)
CORE-T02/T06/T08/T10/T33/T34; Local Player und Camera erhalten alle erforderlichen Components, gemeinsames GPL-State-Gate bleibt.

↳ [NEM · P0 · CORE-11 · CORE-P03f · Nemisis Config-/glTF-Consumer-Parität und Fehler-Recovery abnehmen](../tasks/CORE.md#nem-bbf1b9c3)
CORE-T23–T30/T31; AST und GPL-Consumer-Verträge bestehen; kein stiller Content- oder Gameplaywechsel.

↳ [NEM · P0 · CORE-12 · CORE-P10g · Nemisis Core-Consumer, Replay- und 6v6-Parität abnehmen](../tasks/CORE.md#nem-7f52d76a)
CORE-T14–T22/T28–T34; Game und Core-Consumer kompatibel; keine erfundene FPS- oder 6v6-Garantie.

### 🎮 Tatsächlicher Nemisis-Consumer und sichere Migration

`game/src/player/PlayerSpawn.cpp::spawnLocalPlayer()` legt zehn Komponenten nacheinander an: Name, Transform, PlayerIdentity, LocalPlayer, PlayerLoadout, PlayerHealth, PlayerView, PlayerNetwork, PlayerMovementState, WeaponRuntimeState. Bei einer scheiternden späteren Konstruktion existiert kein eigener Rollback in dieser Funktion. `GameApp` hält `localPlayerEntity_`, `cameraEntity_` und `world_`; `ensureLocalPlayer()` prüft den bestehenden Entity-Handle, erzeugt bei Bedarf Player und resettet Command/Prediction/Animation/Camera-Zustände. `GameAppMatch.cpp` übernimmt predicted Duelist-Movement, View, Equipment und Health in lokale Components und schreibt Transform-Position aus Movement. Der autoritative Dedicated Match verwendet kompakten Match-State, kein nachgewiesener massiver ECS-Workload. Diesen State nicht allein wegen ECS-Modernisierung vollständig ersetzen.

- **Local Player / Camera** · World-lokale IDs intern; EntityRef an World-/Job-/Preview-Grenzen; Builder und sichere Borrow-Lifetime
- **Match** · Predicted und bestätigte Revisionen explizit spiegeln; kein zweiter autoritativer ECS-Transform
- **Training / Private Match** · Gemeinsame GPL-State-Ports und MOV/PHY-Contracts erhalten
- **Character Respawn** · GPL/SRV LifeGeneration und Spawn-Policy; Core EntityBuilder und Structural Commit
- **World Reset** · Epoch invalidiert alte EntityRefs, Jobs und Preview-Edits; AST leases bleiben bis Completion

**Konkrete Consumer-Migration:** Zuerst tatsächliche getComponent/add/remove/create/destroy und gespeicherte Pointer/Referenzen inventarisieren. Dense-Storage-Reallocation und Swap-and-Pop haben andere Lifetimes als die heutige Hash Map. Access nur im gültigen Borrow-/Query-Scope; keine unmarkierte Write-Mutation bei Change Tracking. Transactional Spawn und fault injection an den zehn Component-Inserts; nach fehlgeschlagenem Spawn keine gültige Teil-Entity. Actor-State und Bewegungsposition bleiben unter GPL/MOV/PHY Authority. Cross-World-/Generation-, stale prediction- und Reset-Tests. Kein eigener Game-ECS-Backend-Typ.

---

### ⏱️ Timing und Lifecycle im tatsächlichen Spiel

Heute verarbeitet `Application::run` die Fixed Ticks vor `GameApp::onFrame`. Das Input Polling befindet sich im Framepfad; bereits MOV-F01 / MOV-P02c. CORE ergänzt finite Tick-/Accumulator-Werte, getrennte Tick/PresentationContext und explizite Lifecycle-Phasen, nicht eine zweite Input- oder Server-Clock. Bei 400-ms Hitch akzeptiert heutiger Clamp maximal 250 ms, nominal 15/32 Ticks bei 60/128 Hz und leerem Accumulator. Restzeit und Float-Rundung können tatsächliche Zahl beeinflussen. Dropped time, steps/debt und tatsächliche Tickkosten messen. Client catch-up/resync über MOV/NET, Server deadline/overload über SRV; keine heimliche dt-Vergrößerung. Camera und high-frequency look bleiben Presentation.

GameApp-Destructor ruft `stopAssetImport()`: request_stop und join. jthread ist bewusst letztes Member, damit er vor den benutzten Membern zerstört wird. Das schützt lokal auch bei Application-Exception, die den normalen onShutdown-Pfad umgeht; kein pauschaler Leak-Claim. CORE Lifecycle muss safe stop, teilinitialisierte Services und exceptions abfangen, bestehende Schutzmechanismen nicht entfernen.

---

### 📦 IO-/Job-/Config-Consumer

`updatePlayableResourceLoading` besitzt bereits CPU-only std::jthread Import, stop_token, exception_ptr und atomaren release/acquire Abschluss plus join. Abgebrochene CPU-Arbeit kann im Cache bleiben; GPU registration im Hauptpfad und nur für benötigte Destination. Core Scheduler Pilot bindet diese vorhandene Arbeit an Scope/Lease und bounded Background-/IO-Lanes, AST-09 bleibt Owner der Lade-/Residency-Policy. Cancellation an sicheren Importgrenzen, stale world/asset revisions zurückweisen, Join/Drain vor Freigabe. Kein zweiter Importer, keine GPU-Aufrufe auf beliebigen Workern. RND Frame Capture bleibt spezialisierter lossless IO-Consumer.

`GameApp` nutzt ConfigRegistry und pollReloadsIfDue im Framepfad. Movement, Input, Render und Equipment sind vorhandene Consumer; glTF verwendet ConfigDocument-Flattening und values()/array indices. Strikte JSON-/Typ-/Pfad-/finite Validation, Last Known Good und safe publication brauchen Consumer-Fixtures; keine unbemerkten Werteänderungen durch neuen Parser. GPL/AST/MOV validieren fachliche Domains. Competitive Profile und Manifest vor Matchbeginn einfrieren. Native Game-Pin und neuere Engine Main getrennt halten.

---

### 📈 Core-Performance und Abnahme im Spiel

Vorhandener MatchPhaseTimer und RenderCpuTimings/RenderGpuTimings sind reale Instrumentierung; kein neuer Core-Benchmark ausgeführt. Core trace korreliert Frame, Tick, Match, World, Job, Revision; Queue Wait und Arbeit getrennt. CPU Critical Path statt Summe paralleler Zeiten. 165 FPS = 6,06 ms Framebudget; vorgeschlagenes P99 Framework-/Scheduling-Overhead-Ziel ≤0,15 ms in einem erst zu definierenden Client-Workload (keine Messung). Echte Player-/Camera-ECS-Workloads von 10k/50k/100k synthetischen Entities trennen. 1v1/6v6, Mapwechsel, Config Failure, Player Reset, Worker Count A/B, Shutdown mit laufendem Import und First Divergence. Vorhandene CI 59/59 Ubuntu/Windows am tatsächlichen Consumer-Pin bleiben historische Nachweise; neue Tests, GPU/Owner und WAN offen. Der Game-Pin wird nicht automatisch geändert.

### 🔗 Quellen und Arbeitsverweise

- [`game/src/GameApp.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)
- [`game/include/nemisis/GameApp.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/GameApp.hpp)
- [`game/src/player/PlayerSpawn.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSpawn.cpp)
- [`game/src/net/GameAppMatch.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp)
- [`engine/include/novacore/ecs/World.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/ecs/World.hpp)

**CORE Keywords:** `CORE` · `ECS` · `WorldId` · `JobScope` · `Memory` · `Reflection` · `Runtime` · `consumer`

---

**🏷️ Keywords:** `Nemisis` · `board` · `development`

---

<a name="kapitel-20"></a>

## 🗺️ WLD · World & Level Technology – Development

**Planung offen** · Audit 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game/UI-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Vor Umsetzung erneut abgleichen.

- **Native WLD-Aufgaben in diesem Projekt** · 15
- **Abnahme neue WLD-Aufgaben** · offen

- **Neue WLD-Tasks 🎮 Nemisis · 0 von 15 abgeschlossen** · 0 %

Fortschritt = native Task-Momentaufnahme beim Export, keine Engine-Fertigstellung.

### 🗺️ Tatsächliches Nemisis Map-Inventar

Aus den sieben `.map`-Dateien am Game-SHA gezählt (Blocking Box Records, nicht aus laufendem PhysicsWorld). `bounds` sind Half Extents; horizontale Rechteckmaße keine begehbare Fläche. Keine `.map` enthält im geprüften Stand einen `studio-world`-Abschnitt.

| Map | bounds X/Z (m) | deklarierte Breite × Tiefe (m) | Boxen (blocking) | Models + Props | Point Lights |
| --- | --- | --- | ---: | ---: | ---: |
| Helion Station | 35 / 35 | 70 × 70 | 108 | 10 | 10 |
| Kairon-9 | 40 / 38 | 80 × 76 | 128 | 9 | 10 |
| Orison Prime | 40 / 40 | 80 × 80 | 140 | 7 | 10 |
| Nysa-3 | 78 / 62 | 156 × 124 | 363 | 17 | 24 |
| Khepra | 70 / 48 | 140 × 96 | 168 | 11 | 10 |
| Boreas-17 | 52 / 36 | 104 × 72 | 156 | 10 | 10 |
| Umbra Null | 54 / 44 | 108 × 88 | 119 | 7 | 10 |

- **Lore-Profile** · 7
- **Nysa Blocking Box Records** · 363
- **Frontier Mesh Instances** · 68
- **Frontier unterschiedliche Mesh IDs** · 24

Nysa core metadata: estimated triangles 236.131, 25 material batches, 46 embedded images; detail 87.755, 13 batches, 13 images. Summe 323.886 geschätzte Triangles nur dieser Layer; kein live submitted triangle count. Core visual bounds X −137,7786 bis +142,8210, Z −119 bis +119 (ca.281×238m), gameplay rectangle 156×124m. Background bewusst außerhalb gameplay. Frontier Yard schema2: 81 records (68 mesh, 12 blocking boxes, 1 spawn), 24 unique asset IDs; der historische Progress-Eintrag vom 02.12.2026 nennt acht tileable material sets. Map-Profil vorhanden ≠ competitive release accepted. MatchMap derzeit nur OuterFacility/DevRange/Helion/Nysa. Helion und Nysa besitzen gesonderte .match layout, andere Lore-Maps nicht als autoritativer Match-Consumer nachgewiesen.

### 🔀 Aktuelle Load-/Render-/Collision-Pfade und Migration

`readPrototypeWorld` liest bounds/spawn/sky/model/prop/light/box und Nysa-only studio-world; explicit layout identity check Nysa. Finite positions, unique native box IDs und positive extents; bounded JSON overlay, aber kein kumuliertes native line/record/coordinate budget. `buildAuthoredWorld` nimmt v1–3 aus tatsächlichem Game-Pin, limit4096; candidate transaction. Exactly one spawn, box coverage und controller resolve, support/floating/overlap checks, separate no implicit floor. Meshes dekorativ, textured box erzeugt RenderMesh plus Box collider nur nach flag. WorldAssetReference selbst bei bekanntem catalog unsupported. `addAuthoredMesh` imports per surface resource key, shared asset/texture pointer, <=256 keys, <=2M unique imported vertices/6M indices, encoded surface image budget256 MiB. Diese budgets sind nicht live VRAM oder submitted triangles. Engine Main v4 hat optional collision flag, helper bereits am Pin; vorhandene PHY-10/Nemisis/#128 Gate statt neuer collision engine. Current Game path purposely no hidden mesh collider. Preserve v3 legacy decorative behavior until exact consumer migration. Distinguish inherit vs explicit true/false and require valid authored shape metadata. Box fallback must never silently fill door opening. Source bounds for decorative meshes uses origins+2; explicit playable/recovery policy and transformed visual bounds.

`GameApp` async import jthread, stop between safe imports, cached abandoned CPU results, GPU register staged main thread; `loadStudioMeshInstances`/authored path separate sync load. `DevRangeRenderSceneBuilder::appendWorldGeometry` coreReady gates detail/props; if core ready and no studio objects returns, otherwise primitive fallback/overlay. Near/Far props16m, models22m; geometry LOD further by renderer thresholds. Preserve art/visibility and error reporting. Actual Vulkan smoke in GameApp compares submitted boxes/collider flags/center/extents, mesh resource/trs and logs indices_saved_by_lod; no new Vulkan run here. New adapter uses shared WorldResource and gameplay package, visual extraction & cell residency; no second RenderScene/IO worker. Complete critical collision pinned before Playing.

### 🛡️ Map Source Protection

`cook_lore_maps.py::cook` builds records and directly writes assets/maps/prototypes/<slug>.map before layer filtering. Partial layer/kit can overwrite studio-world changes. Existing launcher tells user save copies outside canonical path. Reproduce in isolated copy with sentinel, not on live map. Separate source recipe, authoring edits and staged output, transaction publish manifest only when all referenced files available. Nysa native projection preserves original text lines and token replacements, model/prop promotion to studio.<id> when texture, scale, unsupported rotation or asset differs. Fixed baked layer/sky/match markers read-only, associated collision proxy currently independently edited. Native model/light/prop ordinal IDs shift when earlier records removed; persistent mapping needed. Validate before Save/Play against actual spawn/physics/asset/multiplayer profiles, not just reader. No-op roundtrip exact bytes remains regression. .map/.match source migration must explicitly preserve authored changes and current match roster. No automatic recook/overwrite/repin.

### 🚦 Gameplay Manifest & Piloten

Current `MatchRules::fingerprint` serializes world id/bounds, duel/tdm capacity, spawn pos/yaw and blocking records id/kind/center/halfExtents/rampDirection/stepOverride; ordered LE values FNV-1a, nonzero for lore, legacy format zero. Presentation changes separated. Ordering can affect digest; normalize only after proving query/behavior parity; compatibility hash not authentication. NET Compatibility Manifest remains canonical, SRV gameplay closure and map cache remain canonical. World source/gameplay/visual revision separated; collision/surface/spawn changes affect gameplay revision, visual-only materials/LODs not. Ready gates fail before Playing, no implicit arbitrary CWD path. Server loads complete gameplay closure without GLB/textures. Legacy gameplay preserve as baseline.

- Frontier Yard first modular fixture: original JSON, room/door prefab, shared geometry/material binding, authored compound and exact KCC doorway, save/reopen/play working copy.
- Nysa representative region: exact 414-object projection, 363 native blockers, full .match roster, source/visual/collision baseline, 16/32/64m grid, terrain seam and seeded vegetation, day/night and loading route. Current metadata not benchmark. Keep old cooked layers and old map until actual acceptance.
- Helion second consumer: 108 box records, verify no Nysa-specific assumption, actual roster/manifest and repeat existing Facility→Lore Match Gate. 2-player first, 6v6 only once established prerequisites pass.

### 🌧️ Environment, Gameplay Entities und Movement Lab

Nysa `nysa_terrain.py` builds smooth visible shelves above discrete support treads; doc 12.5cm half-rise plus small surface offsets, deliberate approximation. Evaluate representative shelf via PHY Heightfield/static mesh before replacing. `nysa_biome.py` uses seed for bands, ferns/rubble/puddles, pools above traversable ground. Preserve original seed and collision IDs; move repeatable species to compact instances and cell masks. Atmospheric map-specific logic moved to typed profiles (day/night azimuth/elevation, ambient, fog, sky etc.) while keeping art intent; visual puddles ≠ water physics. GPL owns interaction/objective and MOV owns traversal. Typed markers (spawn, traversal, trigger, equipment station etc.) must be consumed by actual Game/Server; no unsupported Control mode. Movement fixture + initial state + commands + expected invariants, not screenshot-only reproduction. Audio region/surface metadata prepared for area11. Test 1/2/12 players, exact consumer pin and manifest, no hidden collider/asset changes due to visual LOD.

### 🚦 Native Arbeitsaufträge nach Phase

### WLD-01 · Correctness Foundation

Schema-/Pin-Parität, Collision, bounds, spawn, bounded reader und source protection.

- [ ] Prototype- und Match-Textreader mit kumulierten Budgets härten
- [ ] Lore-Cooker von authored Working Copies und Publish-Pfaden entkoppeln
- [ ] World-Schema-4-Consumer-Gate am tatsächlichen Game-/Studio-Pin durchführen
- [ ] Lokalen Playtest als abgestufte World-Validation organisieren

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

- [ ] Persistente Nysa-Record-IDs und Promotion-Referenzen absichern

↳ [NEM · P0 · WLD-02 · WLD-P03c · Persistente Nysa-Record-IDs und Promotion-Referenzen absichern](../tasks/WLD.md#nem-d2ab168c)
WLD-T05/T16/T17; bestehender 414-Objekte-Fixture und No-op-Roundtrip erhalten.

### WLD-06 · Partition & Streaming

Cells, owner/overlap, prefetch, cancellation, leases und visual residency.

- [ ] Map Loading und Visual Cell Streaming in Nemisis pilotieren

↳ [NEM · P1 · WLD-06 · WLD-P06e · Map Loading und Visual Cell Streaming in Nemisis pilotieren](../tasks/WLD.md#nem-6391addc)
WLD-T23/T24/T36; kein falscher World Publish oder ungeplanter sync IO während Playing.

### WLD-07 · Render World Integration

Persistent RND scene, batch compatibility, material sharing, LOD/HLOD und optional room visibility.

- [ ] Nemisis World-Presentation auf gemeinsame Instance-/Material-/LOD-Verträge migrieren

↳ [NEM · P1 · WLD-07 · WLD-P07e · Nemisis World-Presentation auf gemeinsame Instance-/Material-/LOD-Verträge migrieren](../tasks/WLD.md#nem-158107bc)
WLD-T25–28/T35; historische visuelle Identität erhalten; Owner review offen.

### WLD-08 · Terrain & Environment

Tiles, seam, heightfield/mesh, species/seed, environment and surface regions.

- [ ] Nysa-Terrain-Shelf gegen gemeinsamen Terrain-/Collision-Vertrag evaluieren
- [ ] Nysa-Biome und Lore Environment Profiles datengetrieben migrieren

↳ [NEM · P1 · WLD-08 · WLD-P08d · Nysa-Terrain-Shelf gegen gemeinsamen Terrain-/Collision-Vertrag evaluieren](../tasks/WLD.md#nem-c69ebf52)
WLD-T29/T35; dokumentierter Vergleich, keine ungeprüfte Collision-Änderung.

↳ [NEM · P1 · WLD-08 · WLD-P08e · Nysa-Biome und Lore Environment Profiles datengetrieben migrieren](../tasks/WLD.md#nem-bb258076)
WLD-T30/T33/T35; reproduzierbare Profile, keine ungewollte Map-Identitätsänderung.

### WLD-09 · Gameplay World

Typed markers, spawn/traversal profiles, manifest und actual headless consumer.

- [ ] Nemisis World-Package-Adapter und Gameplay-Fingerprint-Parität integrieren
- [ ] Authored Gameplay Entities im Training und Match tatsächlich konsumieren

↳ [NEM · P0 · WLD-09 · WLD-P09d · Nemisis World-Package-Adapter und Gameplay-Fingerprint-Parität integrieren](../tasks/WLD.md#nem-b645f5f8)
WLD-T24/T32/T33; client/server identische gameplay-relevante Inputs, ohne Render-Pflicht.

↳ [NEM · P1 · WLD-09 · WLD-P09e · Authored Gameplay Entities im Training und Match tatsächlich konsumieren](../tasks/WLD.md#nem-0304167f)
WLD-T32/T33/T34; keine unimplementierten Objective-Modi implizit aktivieren.

### WLD-11 · Map Migration & Pilots

Frontier, Nysa, Helion mit source/consumer parity und working copies.

- [ ] Frontier Yard als modularen Prefab-/Material-Consumer pilotieren
- [ ] Nysa als komplexen World-Cell-/Terrain-/Render-Pilot migrieren
- [ ] Helion als zweiten World-Package- und Multiplayer-Consumer prüfen

↳ [NEM · P1 · WLD-11 · WLD-P04g · Frontier Yard als modularen Prefab-/Material-Consumer pilotieren](../tasks/WLD.md#nem-5d5a8248)
WLD-T08/T10/T11/T25/T26/T34; bestehende 81 Objekt-Records als Referenz, kein Verlust.

↳ [NEM · P1 · WLD-11 · WLD-P06f · Nysa als komplexen World-Cell-/Terrain-/Render-Pilot migrieren](../tasks/WLD.md#nem-10b73d3e)
WLD-T16–19/T22–24/T29/T30/T35; kein gemessener FPS-Gewinn vor Abnahme.

↳ [NEM · P1 · WLD-11 · WLD-P09f · Helion als zweiten World-Package- und Multiplayer-Consumer prüfen](../tasks/WLD.md#nem-d1565fe4)
WLD-T33/T35/T36; zweiter Consumer, keine separate Match Runtime.

### WLD-12 · Production Acceptance

World contract, native roundtrip, 6v6 performance, lifecycle soak und owner gates.

- [ ] Nemisis World- und 6v6-Consumer-Acceptance abnehmen

↳ [NEM · P0 · WLD-12 · WLD-P10b · Nemisis World- und 6v6-Consumer-Acceptance abnehmen](../tasks/WLD.md#nem-8903ddff)
WLD-T24/T33–36; kein Freigabeversprechen bei fehlender Consumer-/Owner-Abnahme.

### 🔗 Kanonische vorhandene Arbeit

Die folgenden bestehenden Tasks bleiben erhalten und wurden um WLD-Consumer-Verträge ergänzt. Vollständige Beschreibungen in Runtime; keine zweite Implementierung.

↳ [NEM · P1 · Nysa-3 Authoring-Roundtrip am Consumer prüfen](../tasks/BASE.md#nem-49af50ae)
Nysa no-edit bytes, 414 projected objects, stable Record-ID/Promotion und tatsächlichen local/multiplayer Validation Report im selben Roundtrip prüfen; WLD-T05/T16/T17/T34.

↳ [NEM · P2 · Match-Gate auf Nysa / Helion übertragen](../tasks/BASE.md#nem-78b178e8)
WLD Gameplay-/Visual-Package und canonical spawn/collision manifest für Nysa/Helion prüfen, 2-player Gate vor 6v6; WLD-T33/T35.

↳ [NEM · P1 · RND-08 · Nemisis-Render-Consumer schrittweise auf Engine-Verträge umstellen](../tasks/RND.md#nem-c7c82d17)
World Presentation migrations auf gemeinsame RenderWorld/geometry/material/LOD contracts, legacy TRS/lighting/near-far parity erhalten.

↳ [NEM · P0 · AST-09 · AST-P06 · Game-Asset-Loading an gemeinsame Engine-Verträge migrieren](../tasks/AST.md#nem-04d2ce63)
Existing Game import/cancel/cache and upload consumer an world epoch und cell requests anbinden; complete gameplay closure before Playing.

↳ [NEM · P0 · PHY-10 · Authored Collision Proxy Roundtrip und gemeinsamen Facility-Motor integrieren](../tasks/PHY.md#nem-2383a676)
World schema v4 adoption, standalone and Nysa overlay, collision tags vs explicit proxies, actual KCC door/clearance, exact candidate pin.

↳ [NEM · P0 · NET-03 · Match Compatibility Manifest und Ready-/Lifecycle-Integration](../tasks/NET.md#nem-5f802b07)
WLD gameplay revision aus collision/spawn/typed marker/surface and relevant profiles; visual-only edits independent, semantic ordering nicht blind sortieren.

↳ [NEM · P1 · NET-10 · Historische kinematische und kritische World-Collider im Match nutzen](../tasks/NET.md#nem-cfe5a12a)
World dynamic/kinematic gameplay collider revisions und history pins unabhängig von visual cell eviction, no stale rewind resource.

↳ [NEM · P1 · SRV-04 · SRV-P06c · Autoritative Spawn- und Respawn-Validierung erweitern](../tasks/SRV.md#nem-b346d109)
WLD SpawnDefinition/team/group/clearance profile und actual seam/overlap/respawn validation aus canonical gameplay package konsumieren.

↳ [NEM · P0 · SRV-06 · SRV-P05c · Expliziten Server Package Root und Gameplay-Manifest-Consumer anbinden](../tasks/SRV.md#nem-1efc27fe)
Gameplay closure aus WLD/AST, no render assets, exact package root and map revision; missing critical file fails before readiness.

↳ [NEM · P1 · CORE-05 · CORE-P08d · Bestehenden Asset-jthread als gemeinsamen Job-/IO-Consumer pilotieren](../tasks/CORE.md#nem-494bd76f)
Existing Nemisis jthread migration include cell scope/cancel and shared cache; do not publish stale world completion.

### 🔎 Quellen / Keywords
[`game/src/dev/GreyboxWorld.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/dev/GreyboxWorld.cpp) · [`game/src/net/LoreMatchLayout.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/LoreMatchLayout.cpp) · [`engine/include/novacore/world/WorldJson.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/world/WorldJson.hpp) · [`tools/assets/cook_lore_maps.py`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/assets/cook_lore_maps.py) · [`docs/NOVACORE_STUDIO_LAUNCHER.md`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/NOVACORE_STUDIO_LAUNCHER.md) · [`game/src/world/AuthoredWorld.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/world/AuthoredWorld.cpp) · [`game/src/world/AuthoredMeshes.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/world/AuthoredMeshes.cpp) · [`engine/include/novacore/physics/AuthoredCollision.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/physics/AuthoredCollision.hpp) · [`cmake/novacore-revision.txt`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/cmake/novacore-revision.txt) · [`tests/world/authored_world_tests.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/world/authored_world_tests.cpp) · [`game/src/net/MatchRules.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchRules.cpp) · [`game/src/world/NysaEditorMap.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/world/NysaEditorMap.cpp) · [`tests/nysa_editor_map_tests.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/nysa_editor_map_tests.cpp) · [`game/src/dev/DevRangeRenderScene.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/dev/DevRangeRenderScene.cpp) · [`engine/include/novacore/render/WorldMeshDraw.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/render/WorldMeshDraw.hpp) · [`game/src/GameApp.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp) · [`engine/src/assets/AssetStreamer.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/assets/AssetStreamer.cpp) · [`tools/assets/lore_maps/nysa_terrain.py`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/assets/lore_maps/nysa_terrain.py) · [`tests/greybox_collision_tests.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/greybox_collision_tests.cpp) · [`tools/assets/lore_maps/nysa_biome.py`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/assets/lore_maps/nysa_biome.py) · [`game/include/nemisis/dev/GreyboxWorld.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/dev/GreyboxWorld.hpp) · [`engine/include/novacore/world/WorldDocument.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/world/WorldDocument.hpp) · [`configs/maps/frontier-yard.world.json`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/configs/maps/frontier-yard.world.json) · [`tools/assets/cook_frontier_kit.py`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/assets/cook_frontier_kit.py) · [`assets/maps/prototypes/nysa.map`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/assets/maps/prototypes/nysa.map) · [`assets/generated/lore_maps/map_nysa_core.metadata.json`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/assets/generated/lore_maps/map_nysa_core.metadata.json) · [`assets/generated/lore_maps/map_nysa_detail.metadata.json`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/assets/generated/lore_maps/map_nysa_detail.metadata.json) · [`assets/maps/prototypes/helion.map`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/assets/maps/prototypes/helion.map) · [`docs/recovery/PROGRESS.md`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/PROGRESS.md)

Keywords: WLD, WorldDocument, Prefab, World Cells, Scene Hierarchy, Mesh Collision, Source Protection, Nysa, Frontier, Helion, Terrain, Foliage, Studio.

---

<a name="kapitel-21"></a>

## 🎧 AUD · Development · Advanced Audio Engine

**Geplant** **Audit 06.12.2026**

> **📌 Arbeitsstand**
>
> 17 neue kanonische Nemisis-Tasks · 0/17 abgeschlossen. Sämtliche Implementierungs-/Abnahmeaufgaben offen; die bereits vorhandenen Audio Contracts sind separate Evidenz.

- **Neue Tasks** · 17
- **Neue Subtasks** · 85
- **Offene neue Tasks** · 17

- **AUD Aufgaben dieses Projekts · 0/17** · 0 %

### 🎮 Tatsächlicher Game-Consumer und Migration

`TickAudio` enthält tick, FireResult, WeaponClass, triggerHeld, hit/eliminated, PlayerMovementState*, span<CharacterAnimationEventMarker>. `collectCues()` setzt `lastTick`, lehnt tick<=lastTick ab, verwendet Dry Latch bis Trigger Release, Reload Start oder fired. Ein 12-Bit-Cue-Set reduziert Events; Land aus `landedThisTick` und ANM Land wird bewusst zusammengefasst. Footstep links/rechts werden zu Step, nur weight>0,02. `onTick()` iteriert Cue-Typ-Reihenfolge, `play()` gibt bool zurück; erfolgreiche Submission heißt nicht vollständige Wiedergabe (spätere Preemption möglich). `GameApp.cpp` 232 Open wenn nicht headless, 439 Close, 825–826 echtes lokales FireResult + TargetHit + Marker, 2464 Reset History. `GameAppMatch.cpp` 110/199 Reset History, 257–284 rekonstruiert `fire.fired` via shotIndex, reload via Transition, Hit/Elimination via `confirmed.hits/score`; kein dryFire gesetzt. `FacilityMatchClient` 113–166 rekonstruiert aus Snapshot und pending Commands, nur neuer Input gehört zur Presentation; Counter-Differenz kann Korrektur mit neuer Action verwechseln. Repro offen, keine Behauptung hörbaren Bugs. Local prediction, confirmed result, remote presentation getrennt mit gemeinsamem Event ID/epoch/entity/life, keine Rückwirkung auf Gameplay Authority. Alte Cues und getestete Dry Latch erhalten; Match-Abweichung explizit entscheiden.

Remote: `FacilityMatchCodec.cpp` 92–124 überträgt kompakte velocity/pitch/mode/crouch/ADS/wall-contact/shotIndex, kein vollständiger Audio Stream. `GameAppMatch.cpp` 289–370 erkennt Counter/Switch/Spawn, interpoliert Root, prüft Camera Cone und 30/15-Hz Pose Cadence, keine Audio Submission für Remote Actor. Audio Emitter aus derselben NET Presentation Time/Root; Audio-Relevanz nicht von Sichtbarkeit oder Skinning abhängig. Semantische Events (Source, Life, Time, EventId, SoundId, validierte Parameter, WorldRevision) statt PCM über vorhandene NET Delivery/Relevance; kein zweites Replication-System. Keine unnötigen Positionsdaten oder unvereinbarte Vorteile durch Quality Profile. Local predicted Sound sofort, confirmed nicht erneut abspielen; korrigierter Loop kontrolliert beenden, bereits gespielter One-shot nicht rückgängig machbar. Late Event Policy und bounded history testen.

### 👣 Contact-, Surface- und Movement-Audio

`PlayerAnimation.hpp` enthält FootstepLeft/Right, Weight, normalizedTime, simulationTick; `gaitRadiansPerSecond` = 2,2 + 8,8×clamp(speed/9,0,1) plus bestimmte Mode-Offsets. `PlayerAnimation.cpp` 651–676 erzeugt Gait Marker bei 0/0,5 für Walk/Sprint/Crouch mit TransitionAlpha>0,35, Weight speed01×0,75 bei Crouch. Nicht exakt dieselbe Zeit wie tatsächlicher Skeletal Clip (ANM-F03/F15). `GreyboxCollisionResult` hat groundPrimitiveId/kind/normal/height/contacts; Engine CharacterResolveResult hat groundColliderId/kind/velocity. `SurfaceKind` ist geometrisch/traversal, nicht Metall/Beton. `FacilityMotor.cpp` 157–163 zeichnet bestätigten Landing Impact vor Velocity-Korrektur auf. Gemeinsamer `SurfaceAudioEvent`: EventId, Actor, ContactKind, SurfaceTypeId, Position/Normal, Seite, normalizedIntensity, time; WLD/AST/PHY Surface identity weiterverwenden. Audio nutzt bestätigten Support, ANM Kontaktmarker für Timing; keine neue Movement-Simulation. Support-relative Anchor berücksichtigen. Geplante Surface-Sound-Kategorien Metall/Metallgitter, Beton, Stein, Kies, trockene/nasse Erde, Gras, Holz, Wasser, Schnee, Eis; Assets und Authoring noch offen.

`MovementTech.hpp` liefert WallRun ArmTrigger, GravityBootsActive, DoubleJumpEnergyPlatform, WallJumpDetach, MantleReach/Climb, Timer/Positionsdaten. Mapper konsumiert WallLatch/Arc, Land und Step; keine allgemeinen Boots-/Slide-Loops, Detach/Mantle-Cues. Ziel: Slide Entry/Loop/Exit, Wallrun Activation/Contact/Loop/Detach, Dash Entry/Active/Recovery, HoloStep Activation/Platform, Mantle Reach/Pull/Completion, Jump/Land. Bestehende MOV/GPL Ability-State-Regeln erhalten, Sound Lifecycle über bestätigte Action ID, Cancel/Respawn/Prediction Stop/Fade. Kein zusätzlicher Loop pro Tick. ANM Action Markers (ReloadStart/Insert/Complete etc.) auf SoundEvent Profile; Equipment-Definition/Rig-Socket und gemeinsame Action Identity, lokale/World Perspektive sind alternative Darstellung desselben Events. Keine neue autoritative Aktionszeit aus Soundlänge ableiten.

### 🔊 Settings, Map Ambience und spätere Medien

`GameSettings.hpp` enthält Mouse/Controller/Gameplay/Video; `UserSettingsPersistence.cpp` kein Audio. Ergänzung in bestehender Settings Pipeline mit Master/Gameplay/Environment/UI/Music/Voice, Output Device/Mode, Mono Accessibility, Dynamic Range, Mute bei Fokusverlust optional. Gültige Finite Ranges, Save/Reopen, sichere alte Defaults/Last Known Good, Gain-Ramps über Audio Command. Persönliche Settings nicht in autoritative Simulation aufnehmen. Nysa/Helion zunächst Room-/Environment-Pilot, anschließend alle sieben Map-Profile als offene Design-Ideen. Music Bus, Loop Regions, Crossfades und Streaming nach Basis-Gameplay Audio, Matchphase nur lesen.

Voice Chat ausdrücklich optionale R&D-Unterphase: Capture nur nach Einwilligung/Berechtigung, sichtbarer Aktivitätsindikator, Push-to-Talk, Noise Suppression/Level optional, Opus, geschützter separater Media Transport, Jitter Buffer/PLC/FEC, Decode auf Voice Bus. Nicht dieselbe zuverlässige Delivery-Klasse wie Match Results. Team Voice als erster Kandidat, Proximity nicht beschlossen. Individuelles Mute, Block/Report, Team-Session-ACL, Datenschutz/Aufbewahrung/Moderation als Freigabegates, keine unbemerkte Aufnahme/Speicherung. Nicht Voraussetzung für reguläre Audio-Production Acceptance.

### 🔬 Belegte Ausgangslage und Revisionskette

Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game/UI-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf` · Audit 06.12.2026. Nur Quellcode-/vorhandene CI-Evidenz, keine neue Implementierung, Geräte- oder Hörabnahme.

- Engine-Audio-Header und CPP sind auf Main und dem Game-Pin **bytegleich**: `AudioOutput.hpp` Blob `253e504ecf81dcf761dcdb0fb8534741096e1815`, `AudioOutput.cpp` Blob `0b5865fa7849234542309f0ed90511e84930484c`. Das bestätigt nur diese Dateien, nicht identische SDL-/Build-/Hardware-Konfigurationen.
- `nemisis_game_audio_tests` bestand in den veröffentlichten Headless-Job-Logs vom **04.12.2026** unter Ubuntu Clang (0,01 s) und Windows MSVC (0,04 s); beide Suites 59/59. Laufzeit des Tests ist keine Audiolatenz. Quellen: [CI Ubuntu Job 145109750763](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905805/job/145109750763) · [CI Windows Job 145109750548](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905805/job/145109750548).
- CMake registriert `nemisis_game_audio_tests` ohne `--device`. `deviceSmoke()` ist separater Testpfad: Open, vier Silence-Voices, gleichpriorisierte Ablehnung, höhere Priority, Play/Close/Reopen. Er wurde hier nicht neu ausgeführt; auch die CI-Nachweise bestätigen ihn nicht.
- Native Studio CI bleibt gesondert offen: [Run 47352905858](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905858), „Editor exited before construction“. Keine Audio-Ursache daraus ableiten.
- `vcpkg.json` deklariert miniaudio; Integrations-README beschreibt Paketverfügbarkeit, nicht laufenden Consumer. Kein produktiver miniaudio-, HRTF-, Acoustic- oder Voice-Chat-Consumer nachgewiesen. [`vcpkg.json`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/vcpkg.json) · [`docs/integrations/README.md`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/docs/integrations/README.md).

---

### AUD-00 · Baseline & Diagnostics

Reproduzierbare aktuelle Code-/Device-/Cue-Baseline, Trace und offene Hardware-Gates.

- **Neue Aufgaben · 0/1** · 0 %

↳ [NEM · P0 · AUD-00 · AUD-P01b · Lokale und Match-Audio-Cues und Replay-Differenzen inventarisieren](../tasks/AUD.md#nem-d40a32e9)
Lokal echtes FireResult, im Match rekonstruierte Flags und Zählerdifferenzen. Kein dryFire im rekonstruierten Match-Result.
Abnahme: AUD-T11–16, T21–25: konkrete Trace-Fixtures mit erwarteten Event-IDs und Status.

**Konkrete Schritte:**
- Identische Inputs im Training und Match protokollieren und Eventquelle markieren
- Vorhandene Cue-, Dry-Latch- und Hit/Elimination-Regeln als Referenz sichern
- Replay, Counter-Sprung, Wechsel der Equipment-Definition und Respawn als Fixtures erfassen
- Accepted/queued/rendered/physical playback in getrennten Feldern ausgeben
- Remote Coverage und fehlende Events als Prüflücken, nicht als gemessene Hörfehler, dokumentieren

---

### AUD-01 · Correctness Foundation

Event-Identity, Legacy Voice Selection, Preemption, Reset und Device Failure absichern.

- **Neue Aufgaben · 0/3** · 0 %

↳ [NEM · P0 · AUD-01 · AUD-P02b · Lokalen Cue Mapper auf echte Event-Identitäten migrieren](../tasks/AUD.md#nem-f58ae0fd)
GameAudio::collectCues verarbeitet alle Events in einem Bitset; Marker Weight nur als Gate.
Abnahme: AUD-T01, T11–12, T22–24: Referenzverhalten erhalten, Datenverlust entfernt.

**Konkrete Schritte:**
- Vorhandene synthetische Cues und Dry-Latch-Semantik als kompatibles Mapping erhalten
- Land aus PHY und ANM über dieselbe Kontaktidentität deduplizieren
- Footstep-Seite, Markerzeit und Weight im Event Context erhalten
- Mehrere gültige Ereignisse in einem Tick separat weitergeben
- Training-Trace gegen bisherigen Cue-Vertrag und neue Identitäten vergleichen

↳ [NEM · P0 · AUD-01 · AUD-P02c · Match-Audio von Counter-Differenzen auf tatsächliche neue Presentation-Events umstellen](../tasks/AUD.md#nem-3c13ef57)
Reconciliation kann State und Counter ändern; GameAppMatch rekonstruiert FireResult und setzt dryFire nicht.
Abnahme: AUD-T12–15: keine doppelten oder aus Reconciliation erfundenen Cues.

**Konkrete Schritte:**
- Nur neue Input-Simulation und bestätigte neue Result Events konsumieren, Replay als silent reconstruction markieren
- Equipment-Wechsel, alte Life IDs und Counter-Korrektur explizit testen
- Local predicted und confirmed IDs gemeinsam mit NET zusammenführen
- Hit/Elimination-Feedback an bestätigte Resultate und gewünschte UI-Policy koppeln
- Training-/Match-Dry-Cue-Abweichung explizit entscheiden und Test dokumentieren

↳ [NEM · P0 · AUD-01 · AUD-P02d · Audio-World-/Life-Reset und alte Voice-Lifetimes kontrollieren](../tasks/AUD.md#nem-7ed6d641)
resetEvents leert nur CueHistory; laufende SDL-Sounds werden nicht einer neuen World/Life zugeordnet.
Abnahme: AUD-T15: kein unbeabsichtigter alter World-/Life-Sound nach Wechsel.

**Konkrete Schritte:**
- Reset-Aufrufstellen bei Range, Lobby, Round Start und Respawn inventarisieren
- Audio Event Scope aus World/Match/Life übernehmen
- World-gebundene Voices und Loops bei Scope-Ende kontrolliert stoppen
- Globale UI- und Music-Busse ausdrücklich von World-Reset trennen
- Verspätete Events und vorherige Voice Handles nach Reset als negative Fixtures prüfen

---

### AUD-04 · Audio Asset Pipeline

Decoder, SoundEvent, Provenance, AST Cooking und gemeinsame Resident Clips.

- **Neue Aufgaben · 0/1** · 0 %

↳ [NEM · P1 · AUD-04 · AUD-P05d · Synthetische Referenz-Cues und authored Sound Library über AST konsumieren](../tasks/AUD.md#nem-665d458e)
12 synthetische Cues sind funktionierende Referenz; hochwertige authored Audio-Daten nicht nachgewiesen.
Abnahme: AUD-T01, T29–30, T35: funktionierende Bank mit klarer Provenance; keine erfundene Art-Abnahme.

**Konkrete Schritte:**
- Bestehende Cues unverändert als Test-/Fallback-Bank führen
- Benötigte Gameplay, UI und Environment Sound-Kategorien und fehlende Assets erfassen
- Nur lizenzierte oder eigene Source Assets mit Provenance importieren
- SoundEvent Definitions statt C++-Cue-Erweiterungen nutzen
- Asset-Fehler, fehlende Referenzen und Cook-/Game-Consumer-Parität dokumentieren

---

### AUD-05 · Voice Management & Mixing

Voice Handles, Concurrency, Virtualisierung, Buses, DSP und Settings.

- **Neue Aufgaben · 0/1** · 0 %

↳ [NEM · P1 · AUD-05 · AUD-P05j · Audio Settings in GameSettings und bestehende Persistenz integrieren](../tasks/AUD.md#nem-2632c508)
GameSettings enthält Mouse, Controller, Gameplay und Video; keine Audio-Felder.
Abnahme: AUD-T33: gespeicherte Einstellungen wirken tatsächlich im Mixer; keine Audio-Settings im autoritativen Gameplay-Manifest.

**Konkrete Schritte:**
- Versionierte AudioSettings mit Master/Gameplay/Environment/Music/UI/Voice und Device-Modus ergänzen
- Finite Range, sichere Defaults und Last Known Good aus CORE verwenden
- Output Mode, Mono Accessibility und Dynamic Range über vorhandene Settings UI konsumieren
- Gain-Änderungen an Audio Command Queue übergeben, keine direkte Callback-Mutation
- Save/Reopen, Device-Wechsel und alte Settings-Dateien testen

---

### AUD-06 · Spatial Audio

Listener/Emitters, Coordinate Adapter, Attenuation, Stereo und optional HRTF.

- **Neue Aufgaben · 0/1** · 0 %

↳ [NEM · P1 · AUD-06 · AUD-P06d · Lokale Audio-Perspektive aus Camera-/Character-Vertrag publizieren](../tasks/AUD.md#nem-58442889)
gameplayEyePosition ist von visuellen Camera Offsets getrennt.
Abnahme: AUD-T15, T17: gleiche gültige Listener-Perspektive unabhängig vom Render-Hitch.

**Konkrete Schritte:**
- Stabile Eye Position und aktuelle Blickorientierung aus MOV/ANM übernehmen
- Kosmetische Bob/Shake-Policy ausdrücklich abgrenzen
- Listener Update bei Local/Match, Spectator und World-Wechsel testen
- Teleport/Respawn als Discontinuity behandeln
- Keine separate Gameplay Camera oder Input Clock erzeugen

---

### AUD-07 · Gameplay & Movement Audio

Surface, bestätigte Kontakte, Movement Loops und Action Timeline.

- **Neue Aufgaben · 0/3** · 0 %

↳ [NEM · P1 · AUD-07 · AUD-P07b · Footstep- und Landing-Cues mit Surface und bestätigter Intensität verbinden](../tasks/AUD.md#nem-cff70c1c)
Footstep left/right kollabieren zu Step; Gewicht >0,02 ist nur Gate. Landing Impact vor Velocity Clip vorhanden.
Abnahme: AUD-T22–24: bestätigte Kontakte stimmen mit Audio-Event und Surface überein.

**Konkrete Schritte:**
- Gait-/Clip-Sync aus ANM verwenden und pro Kontakt stabile Seite/Phase erhalten
- GroundPrimitive/SurfaceType aus tatsächlichem Sweep übernehmen
- Landing Impact und Marker Weight als validierten normalisierten Parameter verwenden
- Variantenwahl per stabiler Event Identity und bewusste Missing-Surface-Fallbacks definieren
- Crouch, Stairs, Terrain-Seam, Landing, Moving Support und Replay prüfen

↳ [NEM · P1 · AUD-07 · AUD-P07c · Movement-Abilities und kontinuierliche Surface Loops konsumieren](../tasks/AUD.md#nem-39d645e1)
WallLatch und Arc existieren, aktive Boots, Plattformflug, Detach, Mantle und Slide-Loops nicht im aktuellen Mapper.
Abnahme: AUD-T25, T12–16: genau eine gültige Loop-Instance je Scope, keine Änderung von Movement-Regeln.

**Konkrete Schritte:**
- Bestehende WallLatch/Arc-Cues erhalten und fehlende Event-Coverage inventarisieren
- Slide/Wallrun/Dash/HoloStep/Mantle/Jump als authored SoundEvent-Profile abbilden
- Start/Sustain/Stop an bestätigte Ability-/Movement-Lifecycle-ID binden
- Speed/Contact-Parameter kontrolliert aktualisieren und Abbruch/Respawn/Reconciliation ausblenden
- High-speed Transition- und Loop-Leak-Tests für Training und Match durchführen

↳ [NEM · P1 · AUD-07 · AUD-P07d · Equipment- und Action-Audio an gemeinsame ANM-/GPL-Timeline anbinden](../tasks/AUD.md#nem-a1fe0df9)
Aktuell festes WeaponClass-Cue und Reload Start. ANM enthält weitere Action Marker.
Abnahme: AUD-T12–15, T25, T35: konsistente Action Timeline und keine doppelte Wiedergabe.

**Konkrete Schritte:**
- Action Identity/Phase aus GPL/ANM statt unabhängiger Audio-Timer verwenden
- SoundEvent Profile über Definitionen und vorhandene Rig/Sockets referenzieren
- Lokale und entfernte Perspektive als alternative Darstellung desselben Events behandeln
- Action Cancel, Equip Switch, Reconciliation und Marker-Dedupe prüfen
- Bestehende virtuelle Equipment- und UI-Rückmeldungen erhalten und Art-Freigabe separat führen

---

### AUD-08 · Acoustic World

Acoustic Materials, Queries, Rooms, Reverb und optionale Probe Bakes.

- **Neue Aufgaben · 0/1** · 0 %

↳ [NEM · P1 · AUD-08 · AUD-P08e · Nysa-/Helion-Raumabschnitt als Acoustic Consumer pilotieren](../tasks/AUD.md#nem-8bade2f5)
Nysa und Helion sind bestehende WLD-Piloten; kein nachgewiesenes Audio Room System.
Abnahme: AUD-T26–28, T36: tatsächlicher Map-Consumer; keine vollständige Map-Hörabnahme aus Fixture ableiten.

**Konkrete Schritte:**
- Kleinen realen Raumabschnitt mit offenen/geschlossenen Verbindungen auswählen
- Akustische Geometry und vorhandene Collision separat prüfen
- Room Material/Direct Sound/Reverb Profile als authored Daten laden
- Gameplay-relevante Verständlichkeit bei unterschiedlichen Mixprofilen mit Hörprobanden prüfen
- Akustische Änderungen getrennt vom Gameplay-World-Fingerprint dokumentieren

---

### AUD-09 · Environment & Streaming

Ambient Regions, Decoder Streaming, Cell Residency, optionale Music.

- **Neue Aufgaben · 0/2** · 0 %

↳ [NEM · P1 · AUD-09 · AUD-P09c · Datengetriebene Nemisis Map-Ambience-Profile pilotieren](../tasks/AUD.md#nem-c7563f02)
Sieben Lore-Maps haben Environment-Profile, aber kein allgemeiner Audio Environment Consumer.
Abnahme: AUD-T27, T30–31, T36: tatsächlicher Consumer, keine erfundenen fertigen Map-Soundtracks.

**Konkrete Schritte:**
- Nysa und Helion mit bewusst gewählten Ambient Regions pilotieren
- Vorhandene Day/Night-/Environment-Werte als gemeinsame Parameter verwenden
- Industrielle, natürliche und wetterbezogene Sounds mit Provenance kuratieren
- Ambient Gain und Gameplay Cue-Verständlichkeit in Stereo/HRTF getrennt hören
- Weitere fünf Lore-Map-Profile als offene Sound-Design-Kandidaten inventarisieren

↳ [NEM · P2 · AUD-09 · AUD-P09d · Optionalen Music-/Menu-Audio-Consumer entwickeln und validieren](../tasks/AUD.md#nem-f3e8315b)
Keine Music Runtime nachgewiesen; erst nach Basis-Mixer und Gameplay Audio.
Abnahme: AUD-T31–33: Music getrennt vom Gameplay, Produkt-/Sound-Design-Freigabe offen.

**Konkrete Schritte:**
- Music Bus und Loop/Crossfade-Profile aus gemeinsamen Sound Assets beziehen
- Menü/Lobby/Match/Result Presentation States konsumieren
- Streaming und Übergänge samplezeitlich kontrollieren
- Keine Änderung autoritativer Matchphase durch Audio
- Rechte, Mute, Device Reopen und lange Streaming-Laufzeit prüfen

---

### AUD-10 · Network Audio

Gemeinsame NET Events/Timeline, Remote Emitters, später separater Voice Chat.

- **Neue Aufgaben · 0/3** · 0 %

↳ [NEM · P1 · AUD-10 · AUD-P09e · Remote Audio Events in vorhandene NET-/GPL-Presentation-Verträge integrieren](../tasks/AUD.md#nem-435c104c)
Remote Pose Codec hat Velocity, Stance, Mode und Counter, aber keinen vollständigen Audio Event Stream.
Abnahme: AUD-T12–16, T21: gemeinsame Timeline und keine doppelte Replication.

**Konkrete Schritte:**
- Gemeinsame Event-ID, Source Life, occurredAt, Sound Definition und relevante Parameter aus NET/GPL verwenden
- Keine PCM-Daten für normale Gameplay-Sounds übertragen
- Delivery, Relevance und bounded Late-Policy mit NET definieren, keine zusätzliche unnötige Positionsinformation veröffentlichen
- Snapshot-Loss, Reorder, Counter-Correction und Respawn über bestehenden Relay testen
- Event-Time und Remote Root-Presentation konsistent halten

↳ [NEM · P1 · AUD-10 · AUD-P09f · Entfernte Character Emitter unabhängig von Render Visibility betreiben](../tasks/AUD.md#nem-bb737a4c)
updateRemoteMatchPoses verarbeitet Camera Cone und Pose Cadence, keine Audio Submission pro Remote Entity.
Abnahme: AUD-T21–25, T36: Audio unabhängig von Render LOD, kein unzulässiger Informationsgewinn gegenüber vereinbarter Spielregel.

**Konkrete Schritte:**
- Remote Emitter Owner und Life aus gültiger NET Presentation Identity binden
- Position aus gemeinsamem interpoliertem Root und geeigneten bestätigten Kontaktparametern beziehen
- Logische Audio Events unabhängig von Skinning/Camera Cone fortschreiben
- Audio-Relevance und lokale/entfernte Perspective-Policy mit Gameplay/NET abstimmen
- Hidden/visible, 15/30-Hz Pose Cadence und zwölf Actors in Offline/Device-Fixtures prüfen

↳ [NEM · P2 · AUD-10 · AUD-P09g · Separaten optionalen Voice-Chat-Medienpfad evaluieren](../tasks/AUD.md#nem-0a70d43d)
Voice Chat nicht nachgewiesen; eigener späterer Medienpfad, kein verpflichtendes Match-Feature.
Abnahme: Optionale R&D-Abnahme, keine Voice-Chat-Freigabe als Bedingung für reguläre Audio-Production Acceptance.

**Konkrete Schritte:**
- Scope und Produktfreigabe für Team Voice, Push-to-Talk, sichtbare Capture-Anzeige und individuelle Mutes klären
- Opus-Pin, Codec-Budget, Jitter Buffer, PLC/FEC und getrennte Delivery-Policy evaluieren
- Nur erlaubte Capture und geschützte Session/Team-Routing-Verträge verwenden
- Block/Report, Datenschutz, Aufbewahrung und Moderation als Freigabegates dokumentieren
- Offline/Loopback- und Netzwerk-Impairment-Pilot ohne unbemerkte Aufnahme durchführen

---

### AUD-12 · Production Acceptance

Offline/Device/Hörtests, 6v6, Soak, Performance, Studio-to-Game.

- **Neue Aufgaben · 0/1** · 0 %

↳ [NEM · P0 · AUD-12 · AUD-P10f · Nemisis 6v6 Spatial-/Movement-Audio und Consumer-Abnahme durchführen](../tasks/AUD.md#nem-253bc594)
Aktuell keine allgemeine Remote Spatial Audio oder tatsächliche Hörabnahme nachgewiesen.
Abnahme: AUD-T21–28, T33–36: tatsächliche Spielabnahme; 165 FPS nicht aus Audiobudget ableiten.

**Konkrete Schritte:**
- Training/1v1/6v6 und Hidden/Visible Actors mit gleicher Event History vergleichen
- 60/120/128-Hz Evaluationsprofile und Frame-Hitches mit NET Relay prüfen
- Local predicted/confirmed, Respawn, Map Change und Surface/Ability Loops testen
- P99 CPU-Budgets, DSP Block-Zeit, Drop/Underrun und physische Latenz auf definierter Referenzhardware erfassen
- Stereo/HRTF-Hörtests und Owner-/Accessibility-/Fairness-Abnahme separat dokumentieren

### Pflegecheck

- [ ] Exakte Engine-/Game-/Backend-Revision vor Implementierung aktualisieren
- [ ] Keine allgemeine Zweitregistry / Worker-/Event-Runtime erzeugen
- [ ] Neue Tests ausführen und tatsächliche Evidenz im Devlog erfassen
- [ ] Device-/Hör-/Owner-Abnahme ausdrücklich getrennt halten

### Quellen & Keywords (AUD)

[`game/src/GameApp.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp) · [`game/src/net/GameAppMatch.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp) · [`game/src/net/FacilityMatchClient.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatchClient.cpp) · [`game/src/net/FacilityMatchCodec.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatchCodec.cpp) · [`game/src/audio/GameAudio.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/audio/GameAudio.cpp) · [`game/src/player/PlayerAnimation.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerAnimation.cpp) · [`game/include/nemisis/player/PlayerAnimation.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/player/PlayerAnimation.hpp) · [`game/src/movement/FacilityMotor.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/movement/FacilityMotor.cpp) · [`game/include/nemisis/dev/GreyboxCollision.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/dev/GreyboxCollision.hpp) · [`game/include/nemisis/settings/GameSettings.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/settings/GameSettings.hpp) · [`game/src/settings/UserSettingsPersistence.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/settings/UserSettingsPersistence.cpp) · [`tests/game_audio_tests.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/game_audio_tests.cpp) · [CI Ubuntu Job 145109750763](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905805/job/145109750763) · [CI Windows Job 145109750548](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905805/job/145109750548)

Keywords: AUD, Audio Engine, Events, Sample Clock, Voice Lifetime, Surface Audio, Spatialization, HRTF, Acoustics, Mixer, Studio.

---

<a name="kapitel-22"></a>

## 🛠️ Fachanalyse 12 · STU · Nemisis-Integration

**Nemisis-Ownership:** tatsächlicher Game Consumer, Game UI, Playtest Admission und Prozess-/Match-Identitäten. Beide Engine/UI-Pins bleiben unverändert. Drei neue Nemisis-Arbeitspakete: echter RmlUi-Screen, validierter Build/World/Manifest-Handshake, isolierter Multiplayer-Playtest. Vorhandene Gameplay-/World-/Animation-/Audio-Tasks bleiben kanonisch.

Fachanalyse 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · beide Game/UI-Pins `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Dokumentation 07.12.2026.

- **Neue native Aufgaben · Nemisis** · 3
- **Neue STU-Aufgaben gesamt** · 45
- **Neue STU-Aufgaben abgeschlossen** · 0

### 🎮 Tatsächliche Game-Consumer

`Launch-NovaCoreStudio.ps1`/`Launch-WorldEditor.ps1` und `Run-StudioValidation.py` behalten exact pin/reachability, clean worktrees, Build-Stamps, Executable hashes und offline labels. Nemisis CMake injiziert NysaEditorMap und NOVACORE_EDITOR_PROJECT_MAP in Editor. Projektadapter schrittweise statisch registrieren; Nysa no-edit byte roundtrip behalten. Nysa Sample Bay schema2 mit 17 Objekten, Asset Catalog 171 (148 Mesh/20 Texture/2 Material/1 Scene). Native CI 04.12.: sechs Schritte erfolgreich, Construction x11 not available vor Readiness, Workspace nicht erreicht. Kein Construction-Algorithmusfehler bewiesen.

`preparePlaytest` prüft heute saved/dirty/path. Game muss tatsächlich geladene Build/World/GameplayManifest/Asset-Revision melden. Saved Map und validierte Working-Copy Snapshot, lokaler Host/2 Clients mit isolierten paths/ports/user profiles, Stop/Detach/Exit und Logs. WLD-/NET-/SRV-Owner behalten Rules/Authority. Keine externen Deployments.

RmlUi 6.1 + FreeType 2.13.3 optional (`NEMISIS_ENABLE_RMLUI=OFF`). Gallery ist kein regulärer GameMenu/HUD. Bestehende GameSettings, loadout, Action/Input Ownership erhalten. Ein freigegebener echter Screen über native RmlUi ViewModel/Actions/RCSS; gemeinsame UiDrawData, validierte controls, focus/keyboard/controller/reduced motion, persistierter Wert wird tatsächlich konsumiert. Historischer 1080p Gallery CPU P99 idle 0,1111 ms, tab cycling 0,5518 ms; GPU overlay separat 0,047104/0,054272 ms laut UI_ROADMAP 04.12.2026. Keine Studio-/Spiel-Gesamtmessung.

---

### STU-09 · Materials, Gameplay, Audio & UI

Parameterbasierte Material- und fachliche Authoring-Tools, gemeinsame Graph UI, RmlUi Preview.

- **Neue Nemisis-Aufgaben in dieser Phase · 0/1** · 0 %

↳ [NEM · P1 · STU-09 · STU-P08d · Einen realen Nemisis-Screen über vorhandenen RmlUi-Consumer migrieren](../tasks/STU.md#nem-e9266f5d)
RmlUi 6.1 (58c7515), FreeType 2.13.3 (42608f7), NEMISIS_ENABLE_RMLUI OFF. Reguläres GameMenu/GameApp/UiCanvas bleiben Ausgangspunkt; Gallery ist separater echter Showcase.
Abnahme: STU-T32: tatsächlicher Game-Screen konsumiert gültige UI-Daten; historische Gallery-Werte kein Produktionsnachweis.

**Konkrete Schritte:**
- Bestehendes UI Design System, theme.rcss und Runtime Action-/Settings-Owner erhalten
- Einen vom Owner bestätigten regulären Screen statt Gallery-Mock auf echte ViewModel-/Action-Bindings migrieren
- Focus restore, keyboard/controller, reduced motion und tatsächliche Settings-Persistenz prüfen
- Native RmlUi draw packet und vorhandene fallback path an gemeinsame Renderer UI Ressourcen anbinden
- Gallery- und realen Screen-Benchmark getrennt messen, bisherige GameMenu/UI-Contracts nicht entfernen

**Quellen:** [`cmake/RmlUi.cmake`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/cmake/RmlUi.cmake) · [`docs/ui/UI_DESIGN_SYSTEM.md`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/ui/UI_DESIGN_SYSTEM.md) · [`game/src/ui/GameMenu.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/ui/GameMenu.cpp) · [`game/src/ui/UiShowcase.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/ui/UiShowcase.cpp) · [`game/src/ui/RmlRenderBridge.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/ui/RmlRenderBridge.cpp)

---

### STU-11 · Project & Playtest Technology

Project Manifest, statische Extensions, Prozess-Sessions, sichere CLI und Agent-Tools.

- **Neue Nemisis-Aufgaben in dieser Phase · 0/2** · 0 %

↳ [NEM · P0 · STU-11 · STU-P02g · Game Playtest Admission mit Build-/World-/Manifest-Handshake absichern](../tasks/STU.md#nem-9704e6a4)
preparePlaytest prüft existierende Dateien und dirty state, Game --check-map vorhanden. WLD abgestufte World Validation bleibt Owner; neues Gate bindet tatsächlich gestarteten Prozess an validiertes Package.
Abnahme: STU-T04–05, T34–35: Start einer gültigen Datei allein reicht nicht; echte geladene Revision wird belegt.

**Konkrete Schritte:**
- Game CLI/SDK Consumer publiziert Build Identity, World/Gameplay/Asset Manifest und unterstützte schemas
- Vor Start validierte gespeicherte oder temporäre Working-Copy Revision prüfen
- Tatsächlich geladene Revision und readiness als machine-readable handshake zurückmelden
- Mismatch, missing/corrupt asset, failed startup, stale build und unsupported schema ablehnen
- Local Saved Map, Preview Snapshot und Headless/Match admission gegen gleiche Revisionsdaten prüfen

**Quellen:** [`tools/world_editor/project/PlaytestLaunch.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/project/PlaytestLaunch.cpp) · [`tools/studio/Run-StudioValidation.py`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/studio/Run-StudioValidation.py) · [`game/src/main.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/main.cpp) · [`game/src/world/AuthoredWorld.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/world/AuthoredWorld.cpp)

↳ [NEM · P1 · STU-11 · STU-P09c · Mehrprozess-Playtest mit isolierten Profiles und echten Match-Identitäten bereitstellen](../tasks/STU.md#nem-9e4fa61b)
SRV-11 Local Host Launcher, NET diagnostics und hosted match harness existieren/planen. Studio benötigt wiederverwendbaren tatsächlichen Start-/Readiness- und Prozessgruppenvertrag.
Abnahme: STU-T34–35: echte Prozessgruppen und gemeinsame Manifest-Identitäten, keine zweite Netzwerkruntime.

**Konkrete Schritte:**
- Bestehenden Host/Client Test Harness über Session-spezifische Ports/Paths/Profile und Build/Manifest IDs aufrufen
- Server readiness, client join, cancel, exit und cleanup als strukturierte Events publizieren
- Gameplay-Revisionsprüfung und kontrollierte lokale Impairment-Profile aus NET/SRV übernehmen
- Keine impliziten Internet-Deployments; nur autorisierte lokale Prozesse, begrenzte Logs
- Zwei echte Clients, getrennte Logs, disconnect/reconnect, failed startup und teardown prüfen

**Quellen:** [`tools/studio/Run-StudioValidation.py`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/studio/Run-StudioValidation.py) · [`tests/hosted_match.py`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/hosted_match.py) · [`tools/world_editor/platform/EditorPlatform.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/platform/EditorPlatform.cpp)

### ♻️ Kanonische fachliche Consumer-Tasks (keine Dubletten)

Die folgenden vorhandenen Tasks behalten ihre IDs, Status und bisherigen Inhalte. Neue STU-Verträge sind zusätzliche Prüfschritte, keine abgeschlossene Implementierung.

↳ [HQ · P0 · Revisionsregister vor Consumer-Test aktualisieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/INTEGRATION.md#hq-3d61414d)
Studio Main vs. tatsächliche Game/UI-Pins, Schema 4 / 3, ImGui-Pin und sechs erfolgreiche native Schritte plus X11-Abbruch und nicht erreichten Workspace-Test getrennt dokumentieren.

↳ [HQ · P0 · #128-Kandidat gegen Game und Studio validieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/INTEGRATION.md#hq-d697e9b8)
#128-Kandidat auf exakt gepinntem Game/Editor prüfen; Save Grip und Mesh-Collision-Inspector sind kein tatsächlicher Runtime-Nachweis.

↳ [HQ · P0 · Produktionspin nach Freigabe migrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/INTEGRATION.md#hq-b7530974)
Vor Repin STU-T04–05, WLD Schema-4 und vollständige native Consumer-Gates belegen; kein automatischer Pinwechsel.

↳ [NEM · P0 · Reproduzierbaren vollständigen Match-Test erstellen/prüfen](../tasks/BASE.md#nem-7893fa02)
Bestehenden Match-Test als gemeinsamen Studio PlaytestSession-Consumer nutzen: Build-/World-/Manifest-Handshake und isolierte Prozesse/Profiles.

↳ [NEM · P0 · Facility mit zwei echten Clients manuell abnehmen](../tasks/BASE.md#nem-e09692a3)
Zwei echte Clients mit Studio Session-ID, getrennten Logs, tatsächlicher Server Readiness und kontrolliertem Exit/Detach belegen.

↳ [NEM · P1 · Movement-Lab: Mantle, Slide, Rampen und Kamera](../tasks/BASE.md#nem-f70610b7)
Reproduzierbare Input/World/Profile-Fixtures über gemeinsamen Laboratory Runner statt Editor-spezifischem Motor verwenden.

↳ [NEM · P1 · FP26 und Weapon-Sockets im Spiel reviewen](../tasks/BASE.md#nem-c9666f3f)
FP/Rig- und Grip-Profile mit tatsächlicher Studio Preview PoseRevision, Camera/Eye Frame und Nemisis Consumer vergleichen.

↳ [NEM · P1 · HUD & Match-Replikation vergleichen](../tasks/BASE.md#nem-bf5967c0)
RmlUi Gallery ist nicht reguläres HUD; eine reale UI-Action/Settings- und Match-Binding-Regression mit gemeinsamer UI Geometry API belegen.

↳ [NEM · P1 · Nysa-3 Authoring-Roundtrip am Consumer prüfen](../tasks/BASE.md#nem-49af50ae)
Nysa Working Copy über gemeinsame Document Transaction und versionierten Playtest öffnen; kanonische .map und Cook Sources erhalten.

↳ [NEM · P1 · ANM-07 · ANM-P07b · Nemisis Equipment-Presentation auf gemeinsame Grip-/Socket-Verträge umstellen](../tasks/ANM.md#nem-001124b9)
Echte Nemisis Equipment-Presentation mit gespeichertem Studio-Grip/Rig und shared pose/camera/clip identity abgleichen.

↳ [NEM · P0 · WLD-01 · WLD-P02c · World-Schema-4-Consumer-Gate am tatsächlichen Game-/Studio-Pin durchführen](../tasks/WLD.md#nem-743e66c1)
Schema-4 Gate auch als geladene World/GameplayManifest Identity im tatsächlichen Playtest melden, kein stiller Pinwechsel.

↳ [NEM · P0 · WLD-01 · WLD-P02d · Lokalen Playtest als abgestufte World-Validation organisieren](../tasks/WLD.md#nem-5194d91a)
Abgestufte World Validation mit actual Game readiness/loaded revision verbinden; save/existence nicht allein playable.

↳ [NEM · P0 · WLD-02 · WLD-P03c · Persistente Nysa-Record-IDs und Promotion-Referenzen absichern](../tasks/WLD.md#nem-d2ab168c)
Nysa Record identity und byte-preserving no-edit roundtrip beim statischen ProjectMapFormat-Adapter erhalten.

↳ [NEM · P1 · WLD-11 · WLD-P04g · Frontier Yard als modularen Prefab-/Material-Consumer pilotieren](../tasks/WLD.md#nem-5d5a8248)
Frontier Yard als echter Studio World/Content/Prefab/Material Vertical Slice mit gemeinsamen Documents und playtest identity.

↳ [NEM · P1 · WLD-11 · WLD-P06f · Nysa als komplexen World-Cell-/Terrain-/Render-Pilot migrieren](../tasks/WLD.md#nem-10b73d3e)
Nysa als komplexer Working-Copy-Pilot, source protection, actual collision/terrain/cells; tatsächlicher Game-Consumer statt nur UI.

### 🔗 Quellen und Keywords · STU

Fachanalyse 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · beide Game/UI-Pins `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Dokumentation 07.12.2026.

[`tools/world_editor/CMakeLists.txt`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/CMakeLists.txt) · [`tools/world_editor/app/EditorApplication.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/app/EditorApplication.cpp) · [`tools/world_editor/document/EditorSession.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/document/EditorSession.hpp) · [`tools/world_editor/document/WorldFile.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/document/WorldFile.cpp) · [`tools/world_editor/ui/studio/StudioUi.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/ui/studio/StudioUi.cpp) · [`tools/world_editor/ui/studio/StudioDrawData.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/ui/studio/StudioDrawData.cpp) · [`tools/world_editor/ui/studio/ImGui.cmake`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/ui/studio/ImGui.cmake) · [`tools/world_editor/workspaces/StudioWorkspace.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/workspaces/StudioWorkspace.hpp) · [`tools/studio/Run-StudioValidation.py`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/studio/Run-StudioValidation.py) · [`docs/NOVACORE_STUDIO_LAUNCHER.md`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/NOVACORE_STUDIO_LAUNCHER.md) · [`docs/ui/UI_ROADMAP.md`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/ui/UI_ROADMAP.md) · [Native CI](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905858/job/145109749214)

Keywords: STU, Studio, Editor, Document, Transactions, ImGui, Preview, RmlUi, Runtime Roundtrip, Native QA.
