# 🎮 Roadmap · vom spielbaren Prototyp zum überprüften Match

[Gemeinsame Integration](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/README.md) · [NovaCore Engine](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/README.md) · [Nemisis](../README.md) · [NovaCore Studio](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/README.md)

Nexus-Export vom 12. Dezember 2026 · [Aktueller Abgleich](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/README.md)

Datierte Messwerte und Fortschrittsanzeigen gelten für den jeweiligen Quellstand. Die verlinkten Aufgaben enthalten die Voraussetzungen und Abnahmekriterien.

<!-- Nexus note e13859a6-42cc-5f66-925f-505e22f622d4 · 2026-12-07T09:36:04.950Z -->

**Teil 1** · [Teil 2](Roadmap-2.md)

- [🧭 Reihenfolge](#kapitel-1)
- [⚙️ M0–M2 · Stabilität und Präsentation](#kapitel-2)
- [🤝 M3 · Zwei-Spieler-Gate](#kapitel-3)
- [🗺️ M4–M5 · Karten und Produktentscheidung](#kapitel-4)
- [📦 AST · Content-Integration und Map-Loading](#kapitel-5)
- [✅ Meilenstein-Check](#kapitel-6)
- [🔀 Abhängigkeiten & Querverweise](#kapitel-7)
- [🧱 PHY · Consumer-Roadmap](#kapitel-8)
- [🧭 MOV · Roadmap & native Arbeitspakete](#kapitel-9)
- [📚 Quellen & Belege](#kapitel-10)
- [🧭 NET · Roadmap / native Arbeitspakete](#kapitel-11)
- [🧭 SRV · Roadmap / Development Packages (06.12.2026)](#kapitel-12)
- [🧭 ANM · Advanced Animation & Rigging Roadmap · 06.12.2026](#kapitel-13)
- [🎮 Bereich 08 · Advanced Gameplay Framework](#kapitel-14)
- [🧭 GPL-00–12 · Entwicklungsreihenfolge](#kapitel-15)
- [🔗 Bereits vorhandene Aufgaben (erweitert, nicht ersetzt)](#kapitel-16)
- [🧭 CORE-00 bis CORE-12 · Entwicklungsroadmap](Roadmap-2.md#kapitel-17)
- [🧭 WLD-00–12 · World & Level Roadmap](Roadmap-2.md#kapitel-18)
- [🎧 AUD · Roadmap & Agent-Packages](Roadmap-2.md#kapitel-19)
- [🧭 STU · Roadmap und Agent-Packages · Nemisis](Roadmap-2.md#kapitel-20)

> **🛠️ Fachanalyse 12 · STU ergänzt**
>
> 12/14 Fachbereiche analysiert und dokumentiert; kein Engine-Fertigstellungsgrad. Neuer STU-Abschnitt weiter unten. 45 neue native Tasks offen. Frühere Fachwidgets bleiben historische Momentaufnahmen.

> **🎧 Fachanalyse 11 · AUD ergänzt**
>
> 11/14 Fachbereiche analysiert und dokumentiert; kein Engine-Fertigstellungsgrad. Neuer AUD-Abschnitt weiter unten. 52 neue native Tasks offen; frühere Fachwidgets bleiben historische Momentaufnahmen.

> **🗺️ Fachanalyse 10 · WLD ergänzt**
>
> 10/14 Fachbereiche analysiert und dokumentiert; kein Engine-Fertigstellungsgrad. WLD-Abschnitt in dieser Note weiter unten. Alle neuen Tasks offen; frühere Fachwidgets bleiben historische Momentaufnahmen.

**Vom spielbaren Prototyp zum vollständigen autoritativen Match** · Stand **5. Dezember 2026**

- **Meilensteine** · 6
- **Nächster Produkt-Gate** · 2 Clients
- **Termine** · nicht festgelegt

**Roadmap**  **Keine festen Termine**

> **Scope-Gate**
>
> Keine 6v6-Erweiterung vor dem vollständig belegten Zwei-Spieler-Match.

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

## 🧭 Reihenfolge

- **M0** · Exakte Revisions-/Testbaseline
- **M1** · Movement regression & feel
- **M2** · FP/TP-Belege und Draft-Review
- **M3** · 2 echte Clients vollständig
- **M4** · Nysa / Helion Transfer
- **M5** · 6v6 Produktentscheidung

Die Reihenfolge folgt der aktiven Recovery-Roadmap. Meilensteine sind keine Termine.

---

<a name="kapitel-2"></a>

## ⚙️ M0–M2 · Stabilität und Präsentation

### 📌 M0 · Stabiler Pin

beide Engine-Pins und Build-Matrix verifizieren.

### 🏃 M1 · Movement

Mantle, Slide→Sprint, Landebuffer, Rampen und Kamera auf realer Facility-/Dev-Range-Geometrie gegen bekannte Traces prüfen. Bereits gemergte Änderungen nicht neu implementieren.

### 🎥 M2 · Präsentation

#129 Observer-Landung und #130 First-Person-Wandkontakt aus Draft herausführen, erst wenn echte Szenen das Verhalten belegen. Issue #6 nach aktuellen offenen Teilanforderungen aufteilen.

---

<a name="kapitel-3"></a>

## 🤝 M3 · Zwei-Spieler-Gate

**M3 · Vollständiges 2-Client-Match:** Host, zwei reale Clients, gleicher Zustand, Bewegung/Kollision, Primary/Sidearm, autoritative Treffer, Tod/Respawn, HUD, Timer und Match-Ende.

- [ ] Zwei echte Clients und autoritativer Host
- [ ] Primary/Sidearm, Treffer und Respawn prüfen
- [ ] HUD, Score, Timer und vollständiges Match-Ende vergleichen
- [ ] Wiederholbarer Test und manueller Nachweis gespeichert

---

<a name="kapitel-4"></a>

## 🗺️ M4–M5 · Karten und Produktentscheidung

### M4 · Map-Transfer

**M4 · Map-Transfer:** nach M3 Nysa-3 und später Helion prüfen; mapbezogene Fehler getrennt erfassen.

↳ [NEM · P2 · Match-Gate auf Nysa / Helion übertragen](../tasks/BASE.md#nem-78b178e8)
Nach Facility-Abnahme dasselbe Match in Nysa und Helion wiederholen, mapspezifische Bugs separat protokollieren. Helion Performance-Ziel 165 FPS/1080p ist keine Ist-Aussage.

### M5 · 6v6 und weitere Modi

**M5 · Produktentscheidung:** 6v6, weitere Modi, Accounts, Matchmaking, Progression erst nach validierter Vertikalscheibe priorisieren.

Architektur: Eine GameApp-Verantwortung je Slice extrahieren, ohne bestehende Spielmechanik zu verändern. Engine-Änderungen nur bei reproduziertem Consumer-Bedarf.

---

<a name="kapitel-5"></a>

## 📦 AST · Content-Integration und Map-Loading

- **1 · Engine Contracts** · AST-01/02/03 sichere Importdaten, IDs, Material-/Geometry- und Collision-Vertrag.
- **2 · Runtime** · AST-06/07 + RND-02 selektive Reads, Handles und Upload-Completion.
- **3 · Consumer** · AST-P06 GameApp/Bindings/Catalog/AuthoredMeshes schrittweise migrieren.
- **4 · Readiness** · T0 Match-critical, reproduzierbare Client-/Server-Content-Closure.
- **5 · QA** · Nysa-3 Roundtrip, Facility/Match, Cold/Warm, Cancel und Memory Pressure am exakten Pin.

↳ [NEM · P0 · AST-09 · AST-P06 · Game-Asset-Loading an gemeinsame Engine-Verträge migrieren](../tasks/AST.md#nem-04d2ce63)
AST-09 · Game Loading und Asset Resources an gemeinsamen Engine-Vertrag binden.

↳ [NEM · P1 · Nysa-3 Authoring-Roundtrip am Consumer prüfen](../tasks/BASE.md#nem-49af50ae)
Vorhandenes Nysa-3-Roundtrip-Gate, bleibt kanonisch.

↳ [ENG · P0 · AST-06 · Versionierte Asset-Packages und Client-/Server-Closure pilotieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AST.md#eng-adb82a30)
Engine-Package-Pilot; Nemisis liefert Runtime Roots und projektspezifische Content-Policy.

↳ [ENG · P0 · AST-10 · Content-Produktionsgates, Clean Checkout und Stress-Matrix abnehmen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AST.md#eng-6fbcbb19)
Gemeinsamer Content-Production-Review, getrennt vom bereits bestehenden Match-/Renderer-Gate.

---

<a name="kapitel-6"></a>

## ✅ Meilenstein-Check

- **Verknüpfte Roadmap-Aufgaben abgeschlossen (0/1)** · 0 %

*Momentaufnahme der verknüpften Tasks; kein Gesamtfortschritt. Bei Statusänderungen abgleichen.*

- [ ] M0 Revisionsregister abgeglichen
- [ ] M1 definierte Movement-Replays wiederholt
- [ ] M2 native Präsentationsbelege vollständig
- [ ] M3 manuelles Match und automatisierter Test bestanden
- [ ] M4 Kartenvergleich abgeschlossen

---

<a name="kapitel-7"></a>

## 🔀 Abhängigkeiten & Querverweise

- **Pin-Register abgleichen → #128 Consumer-Gate** · vor Validierung
- **#128 Consumer-Gate → Produktionspin nach Freigabe** · nach Abnahme
- **Vollständiger Match-Test → Facility · 2 reale Clients** · nach Test
- **Facility · 2 reale Clients → M3 · Vollständiges Match** · belegt
- **M3 · Vollständiges Match → 6v6 · Produktentscheidung** · erst danach
- **Facility · 2 reale Clients → Nysa / Helion Transfer** · erst Facility
- **Pin-Register abgleichen → Nysa-3 Runtime-Roundtrip** · exakter Pin
- **🛠️ NovaCore Studio → Nysa-3 Runtime-Roundtrip** · Roundtrip
- **⚙️ NovaCore Engine → Movement-Lab · 6 Routen** · KCC-Contract

---

<a name="kapitel-8"></a>

## 🧱 PHY · Consumer-Roadmap

- **PHY-00/01** · Bestehende Movement-/KCC-Replays, dt-/Stance-/Support-Prüfung
- **PHY-03/04/05** · Shared Queries und Backend-Pilot, anschließend bestätigte Motor-/Stance-/Support-Verträge
- **PHY-09** · Range/Bot/Match-Query-Consumer migrieren; State-/History-Schnittstelle zu NET
- **PHY-10/11** · Authored collision package + Nysa/Helion roundtrip, 6v6 und reale Clients

↳ [NEM · P0 · PHY-01 · PHY-P02a · dt und Support-Informationen durch Facility/Greybox reichen](../tasks/PHY.md#nem-5cb2cd1d)
Expliziten Tick/dt sowie Support-ID, Kontaktpunkt, Normalen und Oberflächengeschwindigkeit durch Query-/Result-Adapter führen. Start-/End-Pose-Semantik mit PHY-05 abstimmen. Statische Legacy-Pfade und Game-Policy erhalten. Kein doppeltes Advance; bei vorhergesagten und autoritativen States gleiche Semantik.
Abnahme: Engine und Nemisis mit festem dt an beweglicher Wand vergleichen; Gemeinsames FacilityMotor-Replay und MatchArena-Consumer am exakten Pin.

↳ [NEM · P0 · PHY-09 · PHY-P03 Consumer · Range/Match auf gemeinsame World Queries migrieren](../tasks/PHY.md#nem-f82fb27b)
Gemeinsamen statischen Query-Vertrag aus PHY-P03 konsumieren; zunächst dual trace in QA, keine stillen Änderungen von Hit-/Miss-Semantik. Range, Bot-Sichtprüfung und Match-Consumer konsistent auf kanonische Collision Revision. Historische dynamische Query später über PHY-09, Gameplay- und Zeit-/Netzwerkpolitik in NET separat.
Abnahme: Rampen-/OBB-/Öffnungs-Fixtures: Legacy vs kanonisches Query-Ergebnis dokumentieren; Keine Änderung der Match-Regeln oder Rewind-Fenster ohne NET-/Owner-Gate.

↳ [NEM · P0 · PHY-10 · Authored Collision Proxy Roundtrip und gemeinsamen Facility-Motor integrieren](../tasks/PHY.md#nem-2383a676)
Game konsumiert gekochte Collider/Query Assets aus Engine und authored world; keine automatische unsichtbare Kollision für Deko. Spawn Clearance über echte Query. Gemeinsame Engine Stance/Support/ResolvedMotion schrittweise in FacilityMotor, GameApp/MatchArena/Prediction. Stance-aware Proxy nur nach Vertrag; alte World JSON kompatibel halten.
Abnahme: Nysa/Helion authored map mit explizitem Proxy, Wand/Öffnung, Rotationen; Kein voreiliger Produktionspin-Wechsel; bestehender Nysa-Roundtrip bleibt Acceptance.

↳ [NEM · P0 · Reproduzierbaren vollständigen Match-Test erstellen/prüfen](../tasks/BASE.md#nem-7893fa02)
Gemeinsame kanonische Aufgabe · vorhandenen Status und zugehörige Abnahmekriterien erhalten.

↳ [NEM · P1 · Nysa-3 Authoring-Roundtrip am Consumer prüfen](../tasks/BASE.md#nem-49af50ae)
Gemeinsame kanonische Aufgabe · vorhandenen Status und zugehörige Abnahmekriterien erhalten.

Keine neue Movement-/Hit-Policy oder Tickrate ohne MOV-/NET-/Owner-Gate; Engine Roadmap ist kanonischer PHY-Arbeitsplan.

---

<a name="kapitel-9"></a>

## 🧭 MOV · Roadmap & native Arbeitspakete

**MOV-00 bis MOV-11** · Quellcode-Audit 05.12.2026 · **Geplant** · Alle neuen Tasks offen, keine Deadlines. Phasen sind Planungsstruktur, keine starren Kalenderfristen. PHY/AST/RND-Verträge bleiben bei ihren Eigentümern.

Die P01–P10-Einstiegspakete sind in den Phasen aufgeteilt; mehrere Slices desselben Pakets sind keine unabhängigen parallelen Systeme. Zuerst Baseline und abgegrenzte Fixes, dann modulare Migration, anschließend optionale Balance-/Backend-Piloten und Acceptance. Abhängigkeiten stehen nativ in `state.tasks` und sind in den Task-Details benannt.

- **MOV-00 · Baseline & Movement Diagnostics** · Replays, tatsächliche Tuning-Werte, Input Age und messbare Ausgangswerte
- **MOV-01 · Movement Correctness** · Speed Cap, Richtungsfehler, Timer und gemeinsame Collision Response
- **MOV-02 · Motor Architecture** · Mechanische Extraktion, orthogonale States, generische Engine-Verträge
- **MOV-03 · Ground & Air Movement** · Acceleration, Braking, Friction, Momentum und Surface Response
- **MOV-04 · Jump & Stance** · Coyote, Buffer, HoloStep, bestätigter Support und Clearance
- **MOV-05 · Advanced Abilities** · Slide, Dash, Wallrun, Walljump und Ability Chains
- **MOV-06 · Traversal Framework** · Candidate, sichere Motion Curves, Mantle und optionaler Vault
- **MOV-07 · Input System 2.0** · Event Queue, SDL Devices, Bindings, Triggers, Contexts, Deadzones
- **MOV-08 · Camera & Responsiveness** · Pre-Simulation Pump, Late Look, Camera Timeline und Motion Settings
- **MOV-09 · Prediction & State Contracts** · Profile Hash, vollständiger Sim-State und Event Dedup
- **MOV-10 · Studio Movement Designer** · Inspector, Input Editor, Replay/A-B und Roundtrip
- **MOV-11 · Production Acceptance** · Regression, Hardware, 6v6, SDK und Owner-Gates

- **MOV-Implementierungs- und Abnahme-Tasks abgeschlossen (0/37)** · 0 %

Momentaufnahme nur der neu geplanten Tasks, kein Engine-Fertigstellungsgrad.

---

### 📊 MOV-00 · Baseline & Movement Diagnostics

Replays, tatsächliche Tuning-Werte, Input Age und messbare Ausgangswerte

- **MOV-00 · MOV-P01 · Movement-/Input-/Camera-Baseline mit echten Tick-Traces erfassen** · offen

↳ [NEM · P0 · MOV-00 · MOV-P01 · Movement-/Input-/Camera-Baseline mit echten Tick-Traces erfassen](../tasks/MOV.md#nem-82340e6a)
Auf unverändertem Build die vorhandenen Replays und Dev-Range-Routen erfassen. Tickweise Input-ID/Alter, gewünschte/Pre-Collision/Confirmed Velocity, Mode/Support, Ability-Timer, Collision-Korrektur, Kamera-Pose und Profile-Hash aufzeichnen. Separat Legacy Floor, authored und Match vergleichen. Baseline ohne Tuningänderung.

Abnahme: CSV/Trace und offene Hardware-/Owner-Gates an bestehendes Movement-Lab verlinken

**Quellcode / Bestand:** tests/movement_replay_tests.cpp (921 physische Zeilen), input_command_tests.cpp, player_camera_rig_tests.cpp und greybox_collision_tests.cpp; bisherige Movement-Lab-Task bleibt kanonisch für die Route. Engine b1d6397 / Game 2abcee7. Tests wurden im Audit gelesen, nicht ausgeführt.

**Technische Schritte / Gate:**

- [ ] Exakte Engine-/Game-Revisionen, Consumer-Pins, Config, Compiler und Hardware festhalten
- [ ] Bestehende Replays und Input-/Camera-/Collision-Tests ausführen; ersten abweichenden Tick speichern
- [ ] Ground, Air, Sprint, Slide, Dash, Wallrun, Mantle und HoloStep auf gleicher Route aufzeichnen
- [ ] Legacy/authored/Match Profile und Software-Latenztrace vergleichen
- [ ] CSV/Trace und offene Hardware-/Owner-Gates an bestehendes Movement-Lab verlinken

**Native Abhängigkeiten:** Movement-Lab: Mantle, Slide, Rampen und Kamera; KCC/Jolt/Sandbox-Regression prüfen

Bestehendes Movement Lab und PHY-Replay-Gate weiterverwenden:

↳ [NEM · P1 · Movement-Lab: Mantle, Slide, Rampen und Kamera](../tasks/BASE.md#nem-f70610b7)
Bestehende native Aufgabe bleibt kanonisch; siehe ergänzten MOV-Integrationsvertrag im Task.

↳ [ENG · P1 · KCC/Jolt/Sandbox-Regression prüfen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/BASE.md#eng-bfb8e6c0)
Bestehende native Aufgabe bleibt kanonisch; siehe ergänzten MOV-Integrationsvertrag im Task.

---

### 🛡️ MOV-01 · Movement Correctness

Speed Cap, Richtungsfehler, Timer und gemeinsame Collision Response

- **MOV-01 · MOV-P03a · Speed Cap vor Displacement und Dash-Facing absichern** · offen
- **MOV-01 · MOV-P03b · Lokale Eingaben vor World-Rotation normalisieren** · offen
- **MOV-01 · MOV-P03c · Gemeinsame PHY Contact Response im Game konsumieren** · offen
- **MOV-01 · Ground-/Air-Timer und Landing-Buffer aus bestätigtem Support ableiten** · offen

↳ [NEM · P0 · MOV-01 · MOV-P03a · Speed Cap vor Displacement und Dash-Facing absichern](../tasks/MOV.md#nem-9036edb2)
Pre-Integration-Hard-Cap für motor-eigene horizontale Bewegung festlegen, explizite externe Support-/Gameplay-Impulse im Vertrag unterscheiden. Dash-Richtung aus Input, aktuellem Momentum oder horizontaler Blickrichtung gemäß konfiguriertem Profil; Legacy-Fallback nur bewusst. Keine neue Fähigkeit oder höhere Cap ohne Owner.

Abnahme: Änderung der Bewegungsdistanz als semantischen Fix dokumentieren, nicht mechanischen Refactor

**Quellcode / Bestand:** MovementSystem.cpp: Dash addiert impulse, position += velocity * dt geschieht vor clampHorizontalSpeed (L476–493, L548–621); stillstehender Dash verwendet +Z statt facing. MOV-F04/F12.

**Technische Schritte / Gate:**

- [ ] MOV-T02: Dash aus Stillstand bei 0/90/180/270° Yaw und geneigtem Blick
- [ ] MOV-T05: 8,6+9=17,6 m/s vor Clamp; bei 60 Hz maximal 13/60 m ohne externe Bewegung
- [ ] Pre-/Post-Integration und veröffentlichte Velocity im Trace prüfen
- [ ] Dash-Cooldown, Steering und bestehende Replays mit identischem Input erhalten
- [ ] Änderung der Bewegungsdistanz als semantischen Fix dokumentieren, nicht mechanischen Refactor

**Native Abhängigkeiten:** MOV-00 · MOV-P01 · Movement-/Input-/Camera-Baseline mit echten Tick-Traces erfassen

↳ [NEM · P0 · MOV-01 · MOV-P03b · Lokale Eingaben vor World-Rotation normalisieren](../tasks/MOV.md#nem-eecea75a)
Lokalen Input auf Unit Disk begrenzen, Analog Magnitude erhalten, dann orthonormale Basis anwenden; keine component-wise Sättigung nach Rotation. Gemeinsamer Vertrag mit InputAction-Adapter und Match sanitize. Heading-Konvention beibehalten: gameplay +Z, Kamera-right −X bei yaw 0.

Abnahme: NaN/Inf und Nullvektor kontrolliert behandeln

**Quellcode / Bestand:** PlayerView.cpp::commandRelativeToView rotiert und clampt X/Z einzeln; bei lokal (1,1), Yaw 20° entsteht vor Clamp etwa (-0,598, 1,282), danach (-0,598,1). MOV-F05.

**Technische Schritte / Gate:**

- [ ] MOV-T06: alle Yaw-Winkel mit W+D/W+A und Gegenrichtungen prüfen
- [ ] Analoge Magnitude 0..1 und radiale Normalisierung erhalten
- [ ] Rotation von diagonaler Richtung ohne winkelabhängigen Bias nachweisen
- [ ] Local/Match/Prediction identische Transformation
- [ ] NaN/Inf und Nullvektor kontrolliert behandeln

**Native Abhängigkeiten:** MOV-00 · MOV-P01 · Movement-/Input-/Camera-Baseline mit echten Tick-Traces erfassen

↳ [NEM · P0 · MOV-01 · MOV-P03c · Gemeinsame PHY Contact Response im Game konsumieren](../tasks/MOV.md#nem-dbaaf5be)
Kanonische bestätigte Velocity/Manifold aus PHY-04 konsumieren; Game-Clip nur bis zur kompatiblen Migration. Tangentiales Momentum bei obliquen Kontakten erhalten, relative Oberflächengeschwindigkeit berücksichtigen. Keine zweite Engine-Collision-Implementierung, kein blindes Ignorieren aller Kontakte während Wallrun.

Abnahme: Engine besitzt Geometrie/Response; Nemisis besitzt Balance und Ability-Inheritance

**Quellcode / Bestand:** GreyboxCollision.cpp::clipGreyboxVelocity L270–292 nullt X/Z teilweise; RampWallResponse.hpp projiziert bereits auf Kontakt-Normalen. MOV-F11. PHY-04 besitzt bereits die Implementierungsaufgabe für Multi-Plane Response.

**Technische Schritte / Gate:**

- [ ] MOV-T07: oblique Wall, corner, opposite planes und ramp-wall fixture
- [ ] Prüfen, dass weder zulässige Tangentialkomponente verloren geht noch Velocity in blockierende Fläche zeigt
- [ ] Wallrun darf nur eigenen erlaubten Kontakt anders behandeln; zweite Wand bleibt blockierend
- [ ] Slide Jump und Ramp-Slide Replays gegen bisherige Akzeptanz
- [ ] Engine besitzt Geometrie/Response; Nemisis besitzt Balance und Ability-Inheritance

**Native Abhängigkeiten:** MOV-00 · MOV-P01 · Movement-/Input-/Camera-Baseline mit echten Tick-Traces erfassen; PHY-04 · Desired Motion / Resolved Collision als generischen Character-Vertrag schneiden; PHY-04 · Multi-Plane Sweep-and-Slide und bounded Contact Recovery stabilisieren

↳ [NEM · P0 · MOV-01 · Ground-/Air-Timer und Landing-Buffer aus bestätigtem Support ableiten](../tasks/MOV.md#nem-33838504)
Timer erst nach bestätigtem Support fortschreiben; Coyote startet beim Support Loss, Buffer konsumiert exakt einmal beim zulässigen Landing/Jump. Analytischer Boden als Fixture, nicht zweite Gameplay-Policy. GroundedTime/AirborneTime und Hard Landing anhand bestätigtem Zustand, Deckenkontakt und normal-relativer Impact Velocity.

Abnahme: Timer und Snapshot-Parität im Local/Match-Replay nachweisen

**Quellcode / Bestand:** MovementSystem.cpp::simulate L310–326, L551–621: isGroundedLike(Dashing), legacyFloor und analytische Landung; FacilityMotor.cpp L151–207 korrigiert Support getrennt. MOV-F03/F13/F23.

**Technische Schritte / Gate:**

- [ ] MOV-T08: gleiche Landungs-/Jump-Buffer-Regeln bei Legacy Floor und erhöhter authored Plattform
- [ ] Coyote-Grenze 100 ms / Jump Buffer 120 ms und Double-Jump-Buffer 160 ms tickgenau testen
- [ ] Dashing in der Luft erzeugt weder Ground Support noch Jump Refresh
- [ ] Landung, Deckenkontakt, Support Loss und buffered Slide ohne doppelte Events
- [ ] Timer und Snapshot-Parität im Local/Match-Replay nachweisen

**Native Abhängigkeiten:** MOV-00 · MOV-P01 · Movement-/Input-/Camera-Baseline mit echten Tick-Traces erfassen; PHY-01 · PHY-P02a · dt und Support-Informationen durch Facility/Greybox reichen; PHY-05 · Ground State, Slope-Transitions und Shape-Cast Ground Snap vereinheitlichen

---

### 🧱 MOV-02 · Motor Architecture

Mechanische Extraktion, orthogonale States, generische Engine-Verträge

- **MOV-02 · MOV-P08a · MovementSystem mechanisch in Locomotion-/Ability-Module teilen** · offen
- **MOV-02 · MOV-P04 · Support, Locomotion, Stance, Traversal und Ability State entkoppeln** · offen

↳ [NEM · P0 · MOV-02 · MOV-P08a · MovementSystem mechanisch in Locomotion-/Ability-Module teilen](../tasks/MOV.md#nem-16558050)
Erst rein mechanisch extrahieren: Ground/Air math, velocity/friction, slide, wallrun, HoloStep, mantle, timer helpers. API und Verhalten erhalten; Game-spezifische HoloStep-/Gravity-Boots-Policy in Nemisis. Keine gleichzeitigen Balance-Fixes; nach jedem Slice Replays und Consumer-Build.

Abnahme: Semantische Änderungen getrennt versionieren und reviewen

**Quellcode / Bestand:** MovementSystem.cpp ~724 Zeilen, MovementSystem.hpp, MovementTech.hpp, LandingImpact.hpp, surfaces/SlideDynamics.cpp; zahlreiche Moduswechsel und Helfer in einer Funktion.

**Technische Schritte / Gate:**

- [ ] Verantwortlichkeiten und öffentliche Header vor Extraktion dokumentieren
- [ ] Ground/Air/Impulse-Math und Cues separat testen
- [ ] Bestehende 60-Hz-Replays vor/nach mechanischem Slice identisch vergleichen
- [ ] Keine leeren Wrapper oder zweite Motor-Implementierung
- [ ] Semantische Änderungen getrennt versionieren und reviewen

**Native Abhängigkeiten:** MOV-00 · MOV-P01 · Movement-/Input-/Camera-Baseline mit echten Tick-Traces erfassen

↳ [NEM · P0 · MOV-02 · MOV-P04 · Support, Locomotion, Stance, Traversal und Ability State entkoppeln](../tasks/MOV.md#nem-386832c1)
Expliziten Support State führen; Dash als orthogonale Ability Phase mit Duration/Cooldown; MovementMode als kompatible abgeleitete Legacy-Ansicht. Definierte Transition Priorities und Reason Codes, Eingabe- und Charge-Verbrauch. Serializer-Kompatibilität mit MOV-09 koordinieren. Kein stiller Balance-Wechsel.

Abnahme: State Roundtrip und Replay nach jedem Migrationsslice

**Quellcode / Bestand:** MovementSystem.hpp::MovementMode (Grounded/Airborne/Sliding/Dashing/WallRunning/Mantling); simulate und FacilityMotor setzen Modi in separaten if-Blöcken. MOV-F03.

**Technische Schritte / Gate:**

- [ ] MOV-T03/T04: Ground Dash und Air Dash über ganze freigegebene Dauer, Landing während Dash
- [ ] Slide Exit, Wallrun Detach und Mantle Cancel bei getrenntem Support
- [ ] Explizite Transition-Matrix inkl. Jump+Slide+Dash+Mantle gleichzeitig
- [ ] Coyote, Jump-Verfügbarkeit und Ability-Charges nur bei gültigem Support aktualisieren
- [ ] State Roundtrip und Replay nach jedem Migrationsslice

**Native Abhängigkeiten:** MOV-02 · MOV-P08a · MovementSystem mechanisch in Locomotion-/Ability-Module teilen; MOV-01 · Ground-/Air-Timer und Landing-Buffer aus bestätigtem Support ableiten; MOV-01 · MOV-P03a · Speed Cap vor Displacement und Dash-Facing absichern

---

### 🦘 MOV-04 · Jump & Stance

Coyote, Buffer, HoloStep, bestätigter Support und Clearance

- **MOV-04 · Jump Intent, Coyote, Landing Jump und Vertical Profile vereinheitlichen** · offen
- **MOV-04 · MOV-P08b · HoloStep als eigene bestätigte Movement Ability extrahieren** · offen
- **MOV-04 · Bestätigte Stance Height und Landing Events in Nemisis übernehmen** · offen

↳ [NEM · P0 · MOV-04 · Jump Intent, Coyote, Landing Jump und Vertical Profile vereinheitlichen](../tasks/MOV.md#nem-88ef53ca)
Jump aus bestätigtem Support und Intent Ticket. Terminal Fall Speed/Support aus PHY. Analytisches h=v²/(2g), t=v/g als Designhilfe; diskreten semi-impliziten Integrator testen. Variable Height/Falling Gravity/Apex erst evaluieren, nicht still ändern.

Abnahme: Jump/land events exactly-once; Kamera/Animation folgen bestätigtem State

**Quellcode / Bestand:** MovementSystem.cpp::simulate: Jump 7,35 m/s, gravity −22, coyote 0,10 s, buffer 0,12 s, double-jump buffer 0,16 s. Legacy-floor konsumiert Landebuffer direkt; Facility nutzt tatsächlichen Kontakt.

**Technische Schritte / Gate:**

- [ ] Launch, Apex, Flight Time, Landing und Ceiling Hit im Trace
- [ ] Buffer-/Coyote-Grenzen, gehaltene Taste und zwei getrennte Presses
- [ ] Buffered Landing Jump auf tatsächlichem Collider und Legacy-Parität
- [ ] Support Point Velocity / Jump Inheritance mit PHY-05
- [ ] Jump/land events exactly-once; Kamera/Animation folgen bestätigtem State

**Native Abhängigkeiten:** MOV-01 · Ground-/Air-Timer und Landing-Buffer aus bestätigtem Support ableiten; MOV-02 · Deterministischen Movement Intent-/Transition-Resolver entwickeln; PHY-05 · Moving-/Rotating-Support mit Start-/Target-Pose und lokalen Anchors

↳ [NEM · P1 · MOV-04 · MOV-P08b · HoloStep als eigene bestätigte Movement Ability extrahieren](../tasks/MOV.md#nem-e3422e53)
Release, Charge, Flugbahn, Kontakt, Cancel und Launch als eigene Ability. Relative crossing auf bestätigtem swept feet path auswerten, bei Kollision/Traversal invalidieren. Subtick-Restintegration als separaten Kandidaten testen, nicht als Refactor; erhaltene Lore-/Animation-Cues über Event IDs.

Abnahme: Headless ohne Animations-/Render-Assets dieselbe Ability-Simulation

**Quellcode / Bestand:** MovementSystem.cpp L192–251: HoloStep-Release 0,90 m forward +0,18 m right +1,47 m Höhe; velocity player −8,5 forward −2,5 right −23 y; Support Radius 0,50 m, max flight age 0,20 s. Kontakt vor Facility-Collision. MOV-F08.

**Technische Schritte / Gate:**

- [ ] MOV-T10: Wand-, Decken-, Boden- und Mantle-Kollision während HoloStep
- [ ] Crossing-Interpolation, Radius und Age-Grenzen reproduzieren
- [ ] Verbrauch und Refresh von Double Jump einmalig, Cancel-Policy explizit
- [ ] Optionaler Rest-Tick-Launch gegen akzeptierte Replays und Owner prüfen
- [ ] Headless ohne Animations-/Render-Assets dieselbe Ability-Simulation

**Native Abhängigkeiten:** MOV-02 · MOV-P08a · MovementSystem mechanisch in Locomotion-/Ability-Module teilen; MOV-02 · Deterministischen Movement Intent-/Transition-Resolver entwickeln; MOV-04 · Jump Intent, Coyote, Landing Jump und Vertical Profile vereinheitlichen; PHY-04 · Desired Motion / Resolved Collision als generischen Character-Vertrag schneiden

↳ [NEM · P0 · MOV-04 · Bestätigte Stance Height und Landing Events in Nemisis übernehmen](../tasks/MOV.md#nem-9a71f2a1)
Vorhandene PHY-01 Stance Clearance konsumieren. Desired Stance, confirmed height/fraction, blocker reason und feet origin; Camera, Hitbox und Animation erhalten bestätigte Daten. Landing Severity aus relativer Aufprallgeschwindigkeit, separate Präsentation; keine doppelte Physik.

Abnahme: Keine unzulässige Clearance, keine zusätzliche Engine-Shape-API

**Quellcode / Bestand:** FacilityMotor.cpp prüft canStandFromCrouch außer Sliding; GreyboxCollision.hpp 1,80/1,33 m, radius 0,42; Engine crouchedHeight 1,20. LandingImpact.hpp 8,5 m/s, max recovery 0,16 s, control scale 0,68.

**Technische Schritte / Gate:**

- [ ] Slide-Ende unter niedrigem Dach und schräge Decke
- [ ] Stand-Up während Landing, Crouch Release und Respawn
- [ ] Kamera-/Hitbox-Höhe entspricht bestätigter Capsule; visuelle Offsets getrennt
- [ ] Landing-to-Slide bei verschiedenen Supports; Hard Landing Recovery prüfen
- [ ] Keine unzulässige Clearance, keine zusätzliche Engine-Shape-API

**Native Abhängigkeiten:** MOV-02 · MOV-P04 · Support, Locomotion, Stance, Traversal und Ability State entkoppeln; MOV-04 · Jump Intent, Coyote, Landing Jump und Vertical Profile vereinheitlichen; PHY-01 · PHY-P02b · Gemeinsame Stance- und Stand-up-Clearance implementieren

Gemeinsame PHY Stance und Moving Support:

↳ [ENG · P0 · PHY-01 · PHY-P02b · Gemeinsame Stance- und Stand-up-Clearance implementieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-75b2a527)
Bestehende native Aufgabe bleibt kanonisch; siehe ergänzten MOV-Integrationsvertrag im Task.

↳ [ENG · P0 · PHY-05 · Moving-/Rotating-Support mit Start-/Target-Pose und lokalen Anchors](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-e4f9a8ba)
Bestehende native Aufgabe bleibt kanonisch; siehe ergänzten MOV-Integrationsvertrag im Task.

---

### 🛝 MOV-05 · Advanced Abilities

Slide, Dash, Wallrun, Walljump und Ability Chains

- **MOV-05 · MOV-P08c · Slide, Rampen-Gravity, Carving und Exit Policies modularisieren** · offen
- **MOV-05 · Dash Ability Duration, Richtung, Impuls und Ground/Air-Policy finalisieren** · offen
- **MOV-05 · MOV-P08d · Wallrun Contact Frame, Continuity und Wall Jump Policy** · offen

↳ [NEM · P1 · MOV-05 · MOV-P08c · Slide, Rampen-Gravity, Carving und Exit Policies modularisieren](../tasks/MOV.md#nem-a85f25a0)
Slide Ability mit Entry aus realem Momentum, Steering/Braking, Surface response, slope acceleration und bestätigtem Exit. Keine eigenständige Surface Registry. Slide-to-Jump und buffered Landing erhalten; bei Exit Stance nicht automatisch auf Standing setzen.

Abnahme: Exit bei Support Loss, niedriger Decke und Cooldown-Grenze

**Quellcode / Bestand:** tryBeginBufferedSlide + simulate; SlideDynamics.cpp projiziert Gravity horizontal auf Support. Entry 4,2, Impulse 2,6, cap 11,5, friction 7, steering 8, end 4, duration 0,9 s, jump boost 2,5, cooldown 0,25 s.

**Technische Schritte / Gate:**

- [ ] Entry-Speed/Impulse/Cap, Slide Distance und Dauer analytisch + diskret vergleichen
- [ ] Flach, bergauf/bergab und Low-Traction mit Surface-Type aus PHY
- [ ] Steering, Backwards Braking und tangentiale Wandkontakte
- [ ] Slide Jump/Slide-to-Sprint und Landebuffer ohne ungewollte Tempoeinbuße
- [ ] Exit bei Support Loss, niedriger Decke und Cooldown-Grenze

**Native Abhängigkeiten:** MOV-02 · MOV-P04 · Support, Locomotion, Stance, Traversal und Ability State entkoppeln; MOV-04 · Bestätigte Stance Height und Landing Events in Nemisis übernehmen; MOV-01 · MOV-P03c · Gemeinsame PHY Contact Response im Game konsumieren; MOV-03 · Air Acceleration, Counter Control und Momentum-Retention-Profile evaluieren; PHY-07 · Physics Material Registry und Surface Response aus AST anbinden

↳ [NEM · P0 · MOV-05 · Dash Ability Duration, Richtung, Impuls und Ground/Air-Policy finalisieren](../tasks/MOV.md#nem-815664c6)
Nach Cap-/State-Fix getrennte Dash Active Phase; konfigurierbare Direction/Momentum/Collision/Cancel Policy. Ground-/Air-Dash, jump/slide interaction und Cooldown klar festlegen. Existierende Mechanik nicht pauschal schneller machen.

Abnahme: Online replay und Präsentations-Start/Ende stimmen überein

**Quellcode / Bestand:** MovementSystem.cpp: Dash impulse 9, duration 0,18 s, cooldown 0,8 s, steering 3; Dashing wird bei Legacy Floor oder Facility Support/kein Support vorzeitig verlassen. MOV-F03/F04/F12.

**Technische Schritte / Gate:**

- [ ] MOV-T02/T03/T04/T05 gegen neue State-Matrix wiederholen
- [ ] Dash Duration über Boden, Luft und Landing; Cooldown genau einmal
- [ ] Wall impact und mehrfacher Input während Cooldown
- [ ] Steering und Momentum-Cap vor Integration; kein falscher Ground Jump
- [ ] Online replay und Präsentations-Start/Ende stimmen überein

**Native Abhängigkeiten:** MOV-02 · MOV-P04 · Support, Locomotion, Stance, Traversal und Ability State entkoppeln; MOV-01 · MOV-P03a · Speed Cap vor Displacement und Dash-Facing absichern; MOV-02 · Deterministischen Movement Intent-/Transition-Resolver entwickeln

↳ [NEM · P1 · MOV-05 · MOV-P08d · Wallrun Contact Frame, Continuity und Wall Jump Policy](../tasks/MOV.md#nem-d06cc21a)
Contact Frame (stable collider/subshape, normal, tangent, support anchor/velocity, distance, traversal flags); relative Ground Clearance statt World-Y, Hysteresis bei Segmentübergängen, eindeutige detach/re-entry reason. Wall Jump übernimmt definierte Tangentialgeschwindigkeit; Refresh- und Momentum-Regel Owner-reviewen.

Abnahme: Animation/Cues nur aus bestätigtem Wallrun Entry/Exit

**Quellcode / Bestand:** applyWallRunContact L625–689: Welt-Y ≥0,35, target 8,2, cap 10,6, entry 4, outward 1,35, vertical −0,35, duration 1,35 s, grace 0,12, detach 0,16. Wallrun/Walljump setzt hasDoubleJump=true. MOV-F09.

**Technische Schritte / Gate:**

- [ ] MOV-T09: identische Wände bei y=0, höherer Etage und negativem Welt-Y
- [ ] Mirrored panels, Winkelübergang, Grace, Detach und zweite blockierende Wand
- [ ] Wall Jump Velocity und Charge-Refresh-Regel messen
- [ ] Contact discontinuity, support velocity und ground clearance validieren
- [ ] Animation/Cues nur aus bestätigtem Wallrun Entry/Exit

**Native Abhängigkeiten:** MOV-02 · MOV-P04 · Support, Locomotion, Stance, Traversal und Ability State entkoppeln; MOV-02 · Deterministischen Movement Intent-/Transition-Resolver entwickeln; MOV-01 · MOV-P03c · Gemeinsame PHY Contact Response im Game konsumieren; PHY-05 · Ground State, Slope-Transitions und Shape-Cast Ground Snap vereinheitlichen; PHY-05 · Moving-/Rotating-Support mit Start-/Target-Pose und lokalen Anchors

---

### 🧗 MOV-06 · Traversal Framework

Candidate, sichere Motion Curves, Mantle und optionaler Vault

- **MOV-06 · Mantle- und Vault-Profile mit Momentum-preserving Exit evaluieren** · offen

↳ [NEM · P1 · MOV-06 · Mantle- und Vault-Profile mit Momentum-preserving Exit evaluieren](../tasks/MOV.md#nem-7e765a3f)
Vorhandenen Mantle auf generischen Traversal-Vertrag migrieren. Optionalen Vault-Pilot für niedrige Hindernisse mit kontrolliertem Exit Momentum und eigener Entry Policy bauen. Abbruchzustand, Support und Ability-Charge sauber finalisieren. Keine neue Animation als Voraussetzung für gültige Bewegung.

Abnahme: Owner-Freigabe für Vault, Exit Momentum und konkurrierende Jump-Intents

**Quellcode / Bestand:** Mantle: range 1,25 m, height 1,4 m, duration 0,22 s, 2-phase smoothstep; Abschluss setzt velocity zunächst 0. FacilityMotor prüft zweigeteilte Sweeps. Vault ist nicht als eigener Modus nachgewiesen.

**Technische Schritte / Gate:**

- [ ] Legacy-Mantle und geblockter Ausstieg an realer Dev-Range-Kante
- [ ] Vault nur bei validiertem Candidate, ausreichender Landefläche und Clearance
- [ ] Approach/Reach/Lift/Transfer/Exit und Momentum-Verlauf aufzeichnen
- [ ] Animation/IK greifen auf bestätigte Traversal Events zu
- [ ] Owner-Freigabe für Vault, Exit Momentum und konkurrierende Jump-Intents

**Native Abhängigkeiten:** MOV-06 · Typisierte Traversal Candidates, Motion Curves und sichere Entry/Exit Contracts entwickeln; MOV-02 · Deterministischen Movement Intent-/Transition-Resolver entwickeln; MOV-02 · MOV-P04 · Support, Locomotion, Stance, Traversal und Ability State entkoppeln; MOV-04 · Bestätigte Stance Height und Landing Events in Nemisis übernehmen

---

### 🎮 MOV-07 · Input System 2.0

Event Queue, SDL Devices, Bindings, Triggers, Contexts, Deadzones

- **MOV-07 · MOV-P05 · Nemisis Sprint/Tactical Sprint, Slide/Dash und Settings wirksam anbinden** · offen
- **MOV-07 · MOV-P02b · Game Command Timeline auf Event-Sequenzen migrieren** · offen

↳ [NEM · P0 · MOV-07 · MOV-P05 · Nemisis Sprint/Tactical Sprint, Slide/Dash und Settings wirksam anbinden](../tasks/MOV.md#nem-03135b37)
Defaults/Benutzer-Overrides in Action Assets migrieren. Sprint vs. Tactical Sprint mit definierter Double-Tap/Toggle-Policy; kontextabhängige Jump/Dash/Slide Intents statt mehrere unabhängige physische Presses. HoldToSprint/ToggleAds wirklich konsumieren, Settings-UI benennt nicht implementierte Aim-Assist-Optionen korrekt; keine Aim-Assist-Implementierung ohne separate Fairnessentscheidung.

Abnahme: Aim-Assist-Verfügbarkeit getrennt von bloß gespeicherten Settings prüfen

**Quellcode / Bestand:** InputBindings.cpp bindet beide sprint actions an LeftShift bzw. LeftStick; JSON tactical_sprint LeftShiftDoubleTap, Space=Jump/DoubleJump/Mantle, B=Dash+Slide. GameApp::applyConfig("input") lädt nur GameSettings. MOV-F02/F18.

**Technische Schritte / Gate:**

- [ ] MOV-T01: single shift vs double tap ergibt 7,4 bzw. 8,6 m/s bei Legacy-Tuning
- [ ] Keyboard und Gamepad B/Space/A mit eindeutigem Intent Resolver
- [ ] Rebind, Reset Default und persistierte Settings Roundtrip
- [ ] Menu Confirm / Fire Release guard und Context-Switch Regression
- [ ] Aim-Assist-Verfügbarkeit getrennt von bloß gespeicherten Settings prüfen

**Native Abhängigkeiten:** MOV-07 · Versionierte Input Action Assets, Modifier, Trigger und Context Stack entwickeln; MOV-02 · Deterministischen Movement Intent-/Transition-Resolver entwickeln

↳ [NEM · P0 · MOV-07 · MOV-P02b · Game Command Timeline auf Event-Sequenzen migrieren](../tasks/MOV.md#nem-649efa77)
Event-Zeitfenster pro Tick und eindeutige Cursors; kurze Eingaben auch ohne Render-Tick erhalten, mehrere physische Presses explizit serialisierbar oder begrenzt als definierte Intents. Keine Wiederverwendung des neuesten held state rückwirkend für alle Catch-up-Ticks. Lastest-slot-wins nur bewusst erhalten.

Abnahme: Command timestamps/sequence und bounded overflow für späteres NET dokumentieren

**Quellcode / Bestand:** GameplayInputBuffer.cpp erfasst bool-OR, MouseDelta sum, stickPerTick; consumeTick konsumiert alle pending mouse deltas und edges beim ersten Tick, held aus latest actions.

**Technische Schritte / Gate:**

- [ ] MOV-T11: geordnete zwei Presses und Press/Release im selben Renderframe
- [ ] Mouse counts exact-once bei 30–240 FPS und hitches
- [ ] Held/edge/fire-tap/slot semantics getrennt testen
- [ ] Input Epoch bei menu, spawn, pause, disconnect; keine alten events
- [ ] Command timestamps/sequence und bounded overflow für späteres NET dokumentieren

**Native Abhängigkeiten:** MOV-07 · MOV-P02a · Timestamped Input Event Queue, Device IDs und Clock Mapping entwickeln; MOV-07 · Versionierte Input Action Assets, Modifier, Trigger und Context Stack entwickeln; MOV-07 · MOV-P05 · Nemisis Sprint/Tactical Sprint, Slide/Dash und Settings wirksam anbinden; MOV-07 · Radiale Deadzones, Response Curves und tickrate-unabhängigen Stick Look einführen

---

### 🎥 MOV-08 · Camera & Responsiveness

Pre-Simulation Pump, Late Look, Camera Timeline und Motion Settings

- **MOV-08 · MOV-P09a · Predicted Aim und High-frequency Presentation Look trennen** · offen
- **MOV-08 · MOV-P09b · Collision-aware Camera Travel und visuelle Reconciliation verbessern** · offen
- **MOV-08 · Camera Feel, FOV/ADS und Reduced-Motion Profile ausbauen** · offen

↳ [NEM · P0 · MOV-08 · MOV-P09a · Predicted Aim und High-frequency Presentation Look trennen](../tasks/MOV.md#nem-62b6d493)
Authoritative/predicted AimView, pending unconsumed local Look, cosmetic layer mit sequence cursors. Präsentation aus aktueller predicted view + tatsächlich noch nicht konsumierten Look-Deltas bilden (Pitch Clamp mit ordered events, kein doppeltes Addieren). Late update vor Render Extraction; Gameplay aim und Reticle/optische Kohärenz prüfen.

Abnahme: Keine zusätzliche Mouse Smoothing der eigentlichen Aim Rotation

**Quellcode / Bestand:** GameApp::onFixedTick wendet applyLook an; PlayerCameraRig::updateCameraRig folgt authoredView sofort, glättet nur kosmetische offsets; onFrame pollt neues Look, aber kein genereller late-look path. MOV-F10.

**Technische Schritte / Gate:**

- [ ] MOV-T16: pending delta erscheint in Presentation, nächster Tick konsumiert exakt einmal
- [ ] Pitch clamp, wrap ±180°, schnelle Richtungswechsel und ADS timing
- [ ] Reconciliation/respawn/focus epoch ohne doppelte Rotation
- [ ] 165/240-FPS Look Trace vs 60-Hz tick, Software- und reale Latenzmessung
- [ ] Keine zusätzliche Mouse Smoothing der eigentlichen Aim Rotation

**Native Abhängigkeiten:** MOV-08 · MOV-P02c · Pre-Simulation-Input-Phase und Catch-up-Timing-Vertrag integrieren; MOV-07 · MOV-P02b · Game Command Timeline auf Event-Sequenzen migrieren

↳ [NEM · P1 · MOV-08 · MOV-P09b · Collision-aware Camera Travel und visuelle Reconciliation verbessern](../tasks/MOV.md#nem-6c46614c)
Sichere lokale Presentation Timeline; bestätigte Segmentpfade, keine Extrapolation durch Hindernisse. Kleine Correction Offsets nur visuell, große/invalid/teleport reset. Remote Snapshot Interpolation bleibt NET. RND Camera extraction und motion vectors an dieselbe Pose koppeln.

Abnahme: FP arms/world camera/reticle und RND frame extraction gleicher presentation state

**Quellcode / Bestand:** PlayerCameraRig.cpp L202–225 confirmedCameraTravel nur gerades ground/slide segment ohne hit/step/ramp/stance change, travel ≤0,5 m; offset=(alpha−1)*travel. GameApp nutzt dies nur unter bestimmten Rig/Match-Conditions.

**Technische Schritte / Gate:**

- [ ] 165/240 Render samples pro 60-Hz movement; pose age und smoothness messen
- [ ] Stairs/ramp/air/traversal, low roof, wall stop und stance transition
- [ ] Reconciliation correction darf Physics State nie zurückschreiben
- [ ] Respawn/teleport/map switch Camera reset
- [ ] FP arms/world camera/reticle und RND frame extraction gleicher presentation state

**Native Abhängigkeiten:** MOV-08 · MOV-P09a · Predicted Aim und High-frequency Presentation Look trennen; PHY-04 · Desired Motion / Resolved Collision als generischen Character-Vertrag schneiden; PHY-04 · Multi-Plane Sweep-and-Slide und bounded Contact Recovery stabilisieren; RND-06 · First-/Third-Person Rendering und Skinning-Presentation optimieren

↳ [NEM · P1 · MOV-08 · Camera Feel, FOV/ADS und Reduced-Motion Profile ausbauen](../tasks/MOV.md#nem-92a725c2)
Authored Aim unverzögert, kosmetische Bob/Roll/Recoil/Sway/Landing/FOV je eigener Slider/Profile. Horizontal/vertical FOV und aspect ratio eindeutig, optics contract und reticle parity; bestätigtes Landing Event statt eigener unzuverlässiger Mode-Erkennung. Reduced Motion ohne Simulationseffekt.

Abnahme: Alle Effekte aus/aktiv => gleiche Gameplay States und Query Origins

**Quellcode / Bestand:** CameraRigTuning: eye 1,65/1,18; base vFOV 74°, sprint +5/tactical +7, slide +3,5, dash +4, wallrun +3, air +1,25; ADS 0,82 Winkelziel. VisualMotionScale beeinflusst mehrere, aber nicht alle Effekte.

**Technische Schritte / Gate:**

- [ ] FOV conversion und ADS profile bei 4:3/16:9/21:9 prüfen
- [ ] Alle camera effects separat 0..allowed und reduced motion
- [ ] Eye height aus confirmed stance; landing kick nur einmal
- [ ] Recoil/reticle aim presentation in FP, Owner/Accessibility review
- [ ] Alle Effekte aus/aktiv => gleiche Gameplay States und Query Origins

**Native Abhängigkeiten:** MOV-08 · MOV-P09b · Collision-aware Camera Travel und visuelle Reconciliation verbessern; MOV-04 · Bestätigte Stance Height und Landing Events in Nemisis übernehmen

RND übernimmt Present/Pacing und tatsächliche Renderextraktion:

↳ [ENG · P1 · RND-05 · Frame Pacing, Dynamic Resolution und Postprocessing härten](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/RND.md#eng-055604f3)
Bestehende native Aufgabe bleibt kanonisch; siehe ergänzten MOV-Integrationsvertrag im Task.

↳ [ENG · P1 · RND-06 · First-/Third-Person Rendering und Skinning-Presentation optimieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/RND.md#eng-f7ba1998)
Bestehende native Aufgabe bleibt kanonisch; siehe ergänzten MOV-Integrationsvertrag im Task.

---

### 🌐 MOV-09 · Prediction & State Contracts

Profile Hash, vollständiger Sim-State und Event Dedup

- **MOV-09 · MOV-P07b · Gemeinsame Training-/Match-Profile und Compatibility Gate anbinden** · offen
- **MOV-09 · Kanonischen Movement State und vollständige Prediction Serialization migrieren** · offen

↳ [NEM · P0 · MOV-09 · MOV-P07b · Gemeinsame Training-/Match-Profile und Compatibility Gate anbinden](../tasks/MOV.md#nem-7f40aa9a)
Explizite gemeinsame, validierte Profile-Quelle in GameApp, MatchArena, PrivateMatch und server. Fingerprint aus profile/schema/tickrate/capsule/collision revision/ability params; Client mismatch ablehnen, live Match frozen. Development hot reload nur kontrolliert. Keine Änderung des bestehenden network protocol ohne koordinierte Migration.

Abnahme: Alte Protokollversion kontrolliert ablehnen/migrieren, NET-Gate dokumentieren

**Quellcode / Bestand:** GameApp lädt player_movement.json per ConfigRegistry; MatchArena konstruiert motor_ default, stepSeconds=1/60. LayoutFingerprint enthält Map-Geometrie/Spawn, nicht Movement Profile. MOV-F16.

**Technische Schritte / Gate:**

- [ ] MOV-T18: inkompatiblen Profile Hash vor Matchbeginn erkennen
- [ ] C++ 26 vs JSON 25 air counter bewusst auflösen und belegen
- [ ] Training/Private/Online gleicher Input => gleicher State bei gleicher World/Profile
- [ ] User Sensitivity/Camera effects nicht in autoritativen Hash
- [ ] Alte Protokollversion kontrolliert ablehnen/migrieren, NET-Gate dokumentieren

**Native Abhängigkeiten:** MOV-09 · MOV-P07a · Versioniertes, validiertes Movement Profile Asset definieren

↳ [NEM · P0 · MOV-09 · Kanonischen Movement State und vollständige Prediction Serialization migrieren](../tasks/MOV.md#nem-9b0d04d7)
Ein versioniertes Schema für alle Sim-relevanten Felder, support anchor/revision, consumed intent IDs, timers/ability, tick/profile hash. Remote Präsentationsdaten separat. Roundtrip-/new-field completeness tests. Pending queue full/input gap semantics mit NET definieren; keine zweite Replay-Engine und keine dekorativen Daten als Authority.

Abnahme: 1200-byte packet contract und NET migration gemeinsam budgetieren

**Quellcode / Bestand:** SnapshotMessages.cpp speichert Basisteil, FacilityMatchCodec.cpp::visitTraversal ergänzt Timer/HoloStep/tech; FacilityMatchClient stellt Serverstate wieder her und replayt pending commands; PredictionHistory::reconcile ist Diagnose+Prune. MOV-F24.

**Technische Schritte / Gate:**

- [ ] MOV-T17/T18: full state encode/decode + replay gleiche Entscheidungen
- [ ] Jedes neu hinzugefügte Sim-Feld im canonical serializer und hash abdecken
- [ ] Local diagnostics vs tatsächlichen Match replay separat testen
- [ ] 120 pending queue, delayed/gapped commands, ack/prune und respawn prüfen
- [ ] 1200-byte packet contract und NET migration gemeinsam budgetieren

**Native Abhängigkeiten:** MOV-02 · MOV-P04 · Support, Locomotion, Stance, Traversal und Ability State entkoppeln; MOV-02 · Deterministischen Movement Intent-/Transition-Resolver entwickeln; MOV-09 · MOV-P07b · Gemeinsame Training-/Match-Profile und Compatibility Gate anbinden; PHY-09 · Canonical Physics State, deterministische Hashes und historische Query-Snapshots

AST und PHY besitzen die entsprechenden Registry-/State-Verträge:

↳ [ENG · P0 · AST-03 · GUID, Revision und atomare Registry-Mounts einführen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AST.md#eng-73a3d481)
Bestehende native Aufgabe bleibt kanonisch; siehe ergänzten MOV-Integrationsvertrag im Task.

↳ [ENG · P1 · AST-07 · Transaktionalen Reimport und Hot Reload mit Revision Swap entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AST.md#eng-b3510e93)
Bestehende native Aufgabe bleibt kanonisch; siehe ergänzten MOV-Integrationsvertrag im Task.

↳ [ENG · P0 · PHY-09 · Canonical Physics State, deterministische Hashes und historische Query-Snapshots](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-146543f4)
Bestehende native Aufgabe bleibt kanonisch; siehe ergänzten MOV-Integrationsvertrag im Task.

---

### 🏁 MOV-11 · Production Acceptance

Regression, Hardware, 6v6, SDK und Owner-Gates

- **MOV-11 · Movement Production Acceptance mit Input-, Camera-, Match- und Owner-Gates abnehmen** · offen

↳ [NEM · P0 · MOV-11 · Movement Production Acceptance mit Input-, Camera-, Match- und Owner-Gates abnehmen](../tasks/MOV.md#nem-9c8f3d71)
Vollständige Regression, Software Input Latency und physische Input-to-Photon-Messung, echte Keyboard/Maus/Gamepad, 30/60/144/165/240 render, 60 baseline und 120/128 candidates; 12-player Match mit PHY/NET Gates. Hardware/Build/Map/Profile exact, P50/P95/P99 und first divergence. Owner-Spielgefühl separat.

Abnahme: Native Studio/SDK/Consumer, reale Hardware und Owner-Akzeptanz separat dokumentieren

**Quellcode / Bestand:** Bestehende Movement-/Input-/Camera-/Greybox- und Prediction-Tests sind Ausgangspunkt, nicht frisch ausgeführt. MOV-T01–18 plus Config/Device/queue cases. Keine automatische Freigabe höherer Tickrate.

**Technische Schritte / Gate:**

- [ ] Alle MOV-T01–18 und zusätzliche Regressionen mit reproduzierbaren Traces
- [ ] P99-Ziele (Vorschlag) Input 0,10 ms/pump, policy 0,10 ms/tick, PHY 0,20 ms, camera 0,10 ms; keine Messung ohne Hardware
- [ ] Mouse counts/edges/ability dedup und same-build critical state parity
- [ ] Frame hitch, focus/disconnect, packet loss und 6v6; 60/120/128 getrennt bewerten
- [ ] Native Studio/SDK/Consumer, reale Hardware und Owner-Akzeptanz separat dokumentieren

**Native Abhängigkeiten:** MOV-05 · MOV-P08c · Slide, Rampen-Gravity, Carving und Exit Policies modularisieren; MOV-05 · Dash Ability Duration, Richtung, Impuls und Ground/Air-Policy finalisieren; MOV-05 · MOV-P08d · Wallrun Contact Frame, Continuity und Wall Jump Policy; MOV-06 · Mantle- und Vault-Profile mit Momentum-preserving Exit evaluieren; MOV-08 · Camera Feel, FOV/ADS und Reduced-Motion Profile ausbauen; MOV-09 · Kanonischen Movement State und vollständige Prediction Serialization migrieren; MOV-09 · Movement Events, Presentation Dedup und Animation-/Audio-Vertrag definieren; MOV-10 · MOV-P10b · Movement Laboratory, Replay Timeline und Profile A/B in Diagnostics; MOV-10 · Input Mapping Editor, Deadzone-/Sensitivity-Preview und Context Diagnostics ergänzen; PHY-11 · Physics Production Acceptance und Server-/Movement-/SDK-Gates abnehmen; Reproduzierbaren vollständigen Match-Test erstellen/prüfen

Gemeinsame Production-Gates:

↳ [ENG · P0 · PHY-11 · Physics Production Acceptance und Server-/Movement-/SDK-Gates abnehmen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-4082939a)
Bestehende native Aufgabe bleibt kanonisch; siehe ergänzten MOV-Integrationsvertrag im Task.

↳ [NEM · P0 · Reproduzierbaren vollständigen Match-Test erstellen/prüfen](../tasks/BASE.md#nem-7893fa02)
Bestehende native Aufgabe bleibt kanonisch; siehe ergänzten MOV-Integrationsvertrag im Task.

↳ [NEM · P1 · Movement-Lab: Mantle, Slide, Rampen und Kamera](../tasks/BASE.md#nem-f70610b7)
Bestehende native Aufgabe bleibt kanonisch; siehe ergänzten MOV-Integrationsvertrag im Task.

---

### 🔗 Einstiegspakete MOV-P01 bis P10

- **MOV-P01** · Baseline / Movement Lab
- **MOV-P02a/b/c** · InputEvent Queue, Command Timeline und Pre-Sim Pump
- **MOV-P03a/b/c** · Speed Cap, Diagonal Input und PHY Response Consumer
- **MOV-P04** · Support-/Ability-State und Transition
- **MOV-P05** · Sprint-/Tactical-Sprint-Bindings
- **MOV-P06** · Gamepad Mapping und Lifecycle
- **MOV-P07a/b** · Movement Profile Asset und Match Compatibility
- **MOV-P08a/b/c/d** · mechanische Extraktion, HoloStep, Slide, Wallrun
- **MOV-P09a/b** · High-frequency Look und sichere Camera Presentation
- **MOV-P10a/b** · Studio Inspector / Movement Laboratory

---

<a name="kapitel-10"></a>

## 📚 Quellen & Belege

- [docs/recovery/ROADMAP.md](https://github.com/YoungJibbit95/Nemisis/blob/main/docs/recovery/ROADMAP.md)
- [docs/recovery/movement/Movement-Roadmap.md](https://github.com/YoungJibbit95/Nemisis/blob/main/docs/recovery/movement/Movement-Roadmap.md)
- [docs/HOSTING.md](https://github.com/YoungJibbit95/Nemisis/blob/main/docs/HOSTING.md)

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
- [SlideDynamics.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/movement/surfaces/SlideDynamics.cpp)
- [GreyboxCollision.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/dev/GreyboxCollision.cpp)

---

<a name="kapitel-11"></a>

## 🧭 NET · Roadmap / native Arbeitspakete

**NET-00 bis NET-12 · Entwicklungsreihenfolge und Abnahme.** Reihenfolge ist eine fachliche Gliederung, keine Deadline. Unabhängige ready Slices können parallel arbeiten; native Abhängigkeiten sind verbindlich, offene spätere Core/Animation/Server-Verträge nicht fiktiv als Tasks anlegen.

- **NET-00 · Baseline & Diagnostics** · Reproduzierbare Network- und Match-Messungen
- **NET-01 · Command Correctness** · Input Scheduling, Gaps und Recovery
- **NET-02 · Transport Foundation** · UDP-Verträge und Backend-Evaluation
- **NET-03 · Protocol & Security** · Message Channels, Session Lifecycle und Validation
- **NET-04 · Network Timing** · Clock Sync, Input Time und Presentation Timeline
- **NET-05 · Prediction & Reconciliation** · State Schema, Replay und Correction
- **NET-06 · Remote Presentation** · Snapshot History, Interpolation und Animation
- **NET-07 · Snapshot Replication** · Baselines, Deltas und Lifecycle
- **NET-08 · Bandwidth & Relevance** · Quantization, Interest und Pacing
- **NET-09 · Lag Compensation** · Validated Time und Fractional History
- **NET-10 · Hitbox & Query Technology** · Gameplay Pose und gemeinsame Collision
- **NET-11 · Network Laboratory** · Impairment, Studio und Trace Tools
- **NET-12 · Production Acceptance** · 6v6, WAN, Performance und Fairness

- **NET-00 · Baseline & Diagnostics · 0/1 neue lokale Tasks** · 0 %
- **NET-01 · Command Correctness · 0/1 neue lokale Tasks** · 0 %
- **NET-03 · Protocol & Security · 0/1 neue lokale Tasks** · 0 %
- **NET-05 · Prediction & Reconciliation · 0/2 neue lokale Tasks** · 0 %
- **NET-06 · Remote Presentation · 0/1 neue lokale Tasks** · 0 %
- **NET-07 · Snapshot Replication · 0/1 neue lokale Tasks** · 0 %
- **NET-08 · Bandwidth & Relevance · 0/1 neue lokale Tasks** · 0 %
- **NET-09 · Lag Compensation · 0/1 neue lokale Tasks** · 0 %
- **NET-10 · Hitbox & Query Technology · 0/3 neue lokale Tasks** · 0 %
- **NET-11 · Network Laboratory · 0/1 neue lokale Tasks** · 0 %
- **NET-12 · Production Acceptance · 0/1 neue lokale Tasks** · 0 %

### NET-00 · Baseline & Diagnostics

**Ziel:** Reproduzierbare Network- und Match-Messungen. **Geplant**

**P0** **NET-P01 · Historische 6v6-Baseline mit heutiger Revision wiederholen**

**Ist:** docs/recovery/PROGRESS.md 22.11.2026: Ryzen 5 5500, Win11 MSVC Release, Dev Range 12 lokale Clients / 1200 Ticks. P50 0,6 / P95 3,0 / P99 7,4 ms; 7 >16,67 ms; max 36,406 ms; 29.443 B/s je Client; max Datagramm 982 B. Keine neue Messung.

**Umsetzung:** Bestehende Match-Gates und hosted_match.py wiederverwenden. Heutige exakte Pins sowie Engine-Kandidat getrennt protokollieren; lokale, LAN- und WAN-Tests nicht vermischen.

**Abhängigkeiten:** ENG · P0 | NET-00 · NET-P01 · Packet-/Command-/Snapshot-Trace und Network-Metriken etablieren; NEM · P0 | Reproduzierbaren vollständigen Match-Test erstellen/prüfen

↳ [NEM · P0 · NET-00 · NET-P01 · Historische 6v6-Baseline mit heutiger Revision wiederholen](../tasks/NET.md#nem-801e51af)
Technischer Task mit nativen Subtasks; vollständige Abnahme im Task-Detail.

- [ ] Alte Messung reproduzieren oder Unterschiede erklären
- [ ] Engine/Game/Pins, Build/Hardware/Map/Seed festhalten
- [ ] ACK-Gaps und Pending Queue Age aufzeichnen
- [ ] Komponentengrößen und Sendeerfolg erfassen
- [ ] Remote Playback Age und Correction Traces erfassen

**Gemeinsame Aufgaben (keine neuen IDs):**

↳ [NEM · P0 · Reproduzierbaren vollständigen Match-Test erstellen/prüfen](../tasks/BASE.md#nem-7893fa02)
Gemeinsamer kanonischer Task; NET nutzt dieselbe ID und ergänzt die Consumer-Abnahme.

### NET-01 · Command Correctness

**Ziel:** Input Scheduling, Gaps und Recovery. **Geplant**

**P0** **NET-P02b · Match Command Gaps und Pending-Queue-Recovery korrigieren**

**Ist:** FacilityMatch.cpp: inputWindow=120, nur ack+1. FacilityMatchClient.cpp: 120 pending, oldest + sieben recent, neue Commands bei voller Queue nicht übernommen.

**Umsetzung:** Host/Client auf generischen Scheduler migrieren; bounded Hold/Neutral-Policy für kontinuierliche Eingaben, keine Wiederholung von Look/Edges, keine willkürliche Extra-Simulation. Bei Rückstau Deadline/Skip/Resync explizit; MOV Event IDs konsumieren.

**Abhängigkeiten:** ENG · P0 | NET-01 · NET-P02a · Command Sequence, Target Tick und Deadline-Vertrag; NEM · P0 | NET-00 · NET-P01 · Historische 6v6-Baseline mit heutiger Revision wiederholen; NEM · P0 | MOV-07 · MOV-P02b · Game Command Timeline auf Event-Sequenzen migrieren

↳ [NEM · P0 · NET-01 · NET-P02b · Match Command Gaps und Pending-Queue-Recovery korrigieren](../tasks/NET.md#nem-dbe38394)
Technischer Task mit nativen Subtasks; vollständige Abnahme im Task-Detail.

- [ ] Einzel-/Burst-Loss mit normalisierendem Backlog
- [ ] Kein doppeltes Event oder Look Delta
- [ ] Full Queue sichtbar und kontrollierte Recovery
- [ ] Gehaltene Eingabe nur begrenzt, dann neutral
- [ ] ACK/Replay State konsistent

### NET-03 · Protocol & Security

**Ziel:** Message Channels, Session Lifecycle und Validation. **Geplant**

**P0** **Match Compatibility Manifest und Ready-/Lifecycle-Integration**

**Ist:** MatchRules.cpp: Lore Layout Fingerprint umfasst ausgewählte Primitives/Spawns, Legacy-Maps Fingerprint 0. MOV Profile Gate und AST Server Closure existieren als Tasks.

**Umsetzung:** Kanonisches Manifest aus Protocol-, Movement-/Physics-, Collision-, Gameplay Pose-/Equipment-/Ability-/Rules-Revisionsdaten. Bestehende Ready-Prüfung erweitern; visuelle Assets nicht unnötig einbeziehen; Fehler verständlich melden.

**Abhängigkeiten:** ENG · P0 | NET-03 · Versionierte Codec-/Parser-Validierung und Paketgrenzen vereinheitlichen; NEM · P0 | MOV-09 · MOV-P07b · Gemeinsame Training-/Match-Profile und Compatibility Gate anbinden; ENG · P0 | AST-06 · Versionierte Asset-Packages und Client-/Server-Closure pilotieren; ENG · P1 | PHY-09 · Historischen Hitbox-Asset-/Physics-Pose-Vertrag vorbereiten

↳ [NEM · P0 · NET-03 · Match Compatibility Manifest und Ready-/Lifecycle-Integration](../tasks/NET.md#nem-5f802b07)
Technischer Task mit nativen Subtasks; vollständige Abnahme im Task-Detail.

- [ ] Beide Engine-Pins getrennt erfassen
- [ ] Mismatch vor Playing erkennen
- [ ] Legacy/Helion/Nysa kontrolliert migrieren
- [ ] Keine Asset-/Profile-Kopien oder automatische Repins
- [ ] NET-T09/T18

**Gemeinsame Aufgaben (keine neuen IDs):**

↳ [NEM · P0 · MOV-09 · MOV-P07b · Gemeinsame Training-/Match-Profile und Compatibility Gate anbinden](../tasks/MOV.md#nem-7f40aa9a)
Gemeinsamer kanonischer Task; NET nutzt dieselbe ID und ergänzt die Consumer-Abnahme.

### NET-05 · Prediction & Reconciliation

**Ziel:** State Schema, Replay und Correction. **Geplant**

**P0** **NET-P07b · Match Prediction auf gemeinsame Replay-/ACK-Verträge migrieren**

**Ist:** FacilityMatchClient.cpp: setzt predicted auf newest, prune ACK, replays all pending. GameAppMatch kopiert Ergebnis in ECS.

**Umsetzung:** Vorhandenen aktiven Matchpfad mit Engine-Reconcile und MOV State Schema verbinden. Auf Apply/Skip ACK und tatsächliche Input-Queue Recovery reagieren; sichere Simulation Correction, visuelle Offsets bei MOV belassen.

**Abhängigkeiten:** ENG · P0 | NET-05 · NET-P07a · Generisches Reconciliation-/Replay-Framework begrenzen; NEM · P0 | NET-01 · NET-P02b · Match Command Gaps und Pending-Queue-Recovery korrigieren; NEM · P0 | NET-03 · Match Compatibility Manifest und Ready-/Lifecycle-Integration; NEM · P1 | MOV-08 · MOV-P09b · Collision-aware Camera Travel und visuelle Reconciliation verbessern

↳ [NEM · P0 · NET-05 · NET-P07b · Match Prediction auf gemeinsame Replay-/ACK-Verträge migrieren](../tasks/NET.md#nem-5043cff8)
Technischer Task mit nativen Subtasks; vollständige Abnahme im Task-Detail.

- [ ] Kein Replay bereits bestätigter/übersprungener Inputs
- [ ] Full-state Roundtrip mit Traversal/Equipment
- [ ] State Error first divergence
- [ ] bounded replay und Hard Resync
- [ ] NET-T05/T17/T24

**P1** **Autoritative Gameplay Event IDs und Prediction-/Feedback-Dedup integrieren**

**Ist:** GameAppMatch.cpp: shotIndex/hits/score-Differenzen, mehrere Ereignisse können zusammenfallen; MOV hat gemeinsamen Event-Vertrag geplant.

**Umsetzung:** EventId aus Epoch, Entity/Life, Sequence und expliziter Zeit; Predicted/Confirmed/Corrected/Cancelled. Zuverlässige bzw. deduplizierte Delivery; lokale Präsentation getrennt von bestätigtem Gameplay.

**Abhängigkeiten:** ENG · P0 | NET-03 · Message Delivery Classes und getrennte ACK-Ebenen schneiden; ENG · P1 | MOV-09 · Movement Events, Presentation Dedup und Animation-/Audio-Vertrag definieren; NEM · P0 | NET-05 · NET-P07b · Match Prediction auf gemeinsame Replay-/ACK-Verträge migrieren

↳ [NEM · P1 · NET-05 · Autoritative Gameplay Event IDs und Prediction-/Feedback-Dedup integrieren](../tasks/NET.md#nem-281b54ec)
Technischer Task mit nativen Subtasks; vollständige Abnahme im Task-Detail.

- [ ] Kein doppelter Feedback-Event bei Replay
- [ ] mehrere Events in einem Snapshot erhalten
- [ ] Respawn/Equipment-Wechsel/Lifecycle korrekt
- [ ] bestätigte HUD-/Audio-Rückmeldung
- [ ] NET-T11/T17

**Gemeinsame Aufgaben (keine neuen IDs):**

↳ [NEM · P0 · MOV-09 · Kanonischen Movement State und vollständige Prediction Serialization migrieren](../tasks/MOV.md#nem-9b0d04d7)
Gemeinsamer kanonischer Task; NET nutzt dieselbe ID und ergänzt die Consumer-Abnahme.

### NET-06 · Remote Presentation

**Ziel:** Snapshot History, Interpolation und Animation. **Geplant**

**P1** **NET-P06b · Remote Root, Animation und Equipment auf eine Timeline bringen**

**Ist:** GameAppMatch.cpp: interpolierter Root via RemoteMatchPlayback; Motion/ADS/Pitch/Equipment aus neuestem Duelist.

**Umsetzung:** RemotePresentationSample mit fractional time, life, root/velocity/stance/locomotion/traversal/phase/equipment/events. Neueste Authority nur für bewusst abweichende Lifecycle-Regeln. Render Animation LOD unabhängig von Gameplay Pose.

**Abhängigkeiten:** ENG · P1 | NET-06 · NET-P06a · Mehrsample-Playback, Jitter Buffer und bounded Extrapolation; NEM · P1 | NET-05 · Autoritative Gameplay Event IDs und Prediction-/Feedback-Dedup integrieren; ENG · P1 | RND-06 · First-/Third-Person Rendering und Skinning-Presentation optimieren

↳ [NEM · P1 · NET-06 · NET-P06b · Remote Root, Animation und Equipment auf eine Timeline bringen](../tasks/NET.md#nem-1a21371b)
Technischer Task mit nativen Subtasks; vollständige Abnahme im Task-Detail.

- [ ] Root und Pose-Tick gemeinsam protokollieren
- [ ] Slide/Wallrun/Mantle/Respawn bei Jitter
- [ ] keine unzulässigen Zwischenzustände
- [ ] begrenzte Delay-/Underrun-Werte
- [ ] near/far pose cadence ohne Gameplay-Effekt

### NET-07 · Snapshot Replication

**Ziel:** Baselines, Deltas und Lifecycle. **Geplant**

**P1** **NET-P08c · Nemisis Match-Snapshots auf generische Replication migrieren**

**Ist:** FacilityMatchCodec.cpp encodeMatch: per-client Vollzustand, komprimierte Remote Pose; Decode begrenzt auf 1200 B.

**Umsetzung:** Kleiner Consumer-Slice mit Full/Delta-Parität, Baseline ACK und keyframe recovery; Legacy-Codec kompatibel als Vergleich erhalten bis Abnahme. Owner state vollständig, Remote bewusst reduziert.

**Abhängigkeiten:** ENG · P1 | NET-07 · NET-P08b · Field-level Deltas, Packetization und bounded Snapshot Buffers; NEM · P0 | NET-05 · NET-P07b · Match Prediction auf gemeinsame Replay-/ACK-Verträge migrieren; NEM · P0 | NET-00 · NET-P01 · Historische 6v6-Baseline mit heutiger Revision wiederholen

↳ [NEM · P1 · NET-07 · NET-P08c · Nemisis Match-Snapshots auf generische Replication migrieren](../tasks/NET.md#nem-8c24caf5)
Technischer Task mit nativen Subtasks; vollständige Abnahme im Task-Detail.

- [ ] 1v1 und 6v6 gleiche Endzustände
- [ ] Worst-Case 216000 counters und packet budget
- [ ] Loss/reorder und generation tests
- [ ] Replay-/HUD-Parität
- [ ] Bytes/CPU gegenüber Baseline dokumentieren

### NET-08 · Bandwidth & Relevance

**Ziel:** Quantization, Interest und Pacing. **Geplant**

**P1** **Remote Position/Velocity/Rotation und Input Encoding evaluieren**

**Ist:** 44 B Command + 4 B observedTick; 27+48n application bytes; velocityByte 0,25 m/s, −32..31,75, pitch 1°; Position 3×float32.

**Umsetzung:** Pro Profile definierte Präzision, cell-relative Position optional, bounded Velocity mit Escape/Overflow, View und Stance; Input bits ohne Look-Drift. Keine aggressive Owner-Kompression ohne Replays.

**Abhängigkeiten:** ENG · P1 | NET-08 · Bit Reader/Writer, Varints und kanonische Quantisierungs-API; NEM · P1 | NET-07 · NET-P08c · Nemisis Match-Snapshots auf generische Replication migrieren; NEM · P1 | NET-06 · NET-P06b · Remote Root, Animation und Equipment auf eine Timeline bringen

↳ [NEM · P1 · NET-08 · Remote Position/Velocity/Rotation und Input Encoding evaluieren](../tasks/NET.md#nem-4bfc8142)
Technischer Task mit nativen Subtasks; vollständige Abnahme im Task-Detail.

- [ ] Quantisierungsfehler-Budget und saturation counter
- [ ] alle repräsentativen Movement-Profile
- [ ] Worst-case und 1–8 Commands
- [ ] Owner replay parity
- [ ] Savings und visual acceptance

### NET-09 · Lag Compensation

**Ziel:** Validated Time und Fractional History. **Geplant**

**P0** **NET-P04b · Serverseitig validierte Rewind-Time- und Fairness-Policy**

**Ist:** MatchArena::resolveShot: maxRewindTicks=12, old/future/life mismatch fällt auf aktuellen Tick; viewedTick client reported.

**Umsetzung:** Zeitreferenz über serverseitig validiertes Clock-/Command-/Snapshot-Modell und begrenzte Playback-Policy. 200 ms Baseline zunächst behalten; ältere/future/fehlende History differenziert begründen. Fairness-Entscheidung Owner, kein automatisches größeres Fenster.

**Abhängigkeiten:** ENG · P0 | NET-04 · Fractional Simulation Time und gemeinsame Presentation-/Command-Zeitreferenzen; NEM · P0 | NET-01 · NET-P02b · Match Command Gaps und Pending-Queue-Recovery korrigieren; ENG · P0 | PHY-09 · Canonical Physics State, deterministische Hashes und historische Query-Snapshots

↳ [NEM · P0 · NET-09 · NET-P04b · Serverseitig validierte Rewind-Time- und Fairness-Policy](../tasks/NET.md#nem-240b4e32)
Technischer Task mit nativen Subtasks; vollständige Abnahme im Task-Detail.

- [ ] Zeitkontext und Ablehnungs-/Fallbackgrund nachvollziehbar
- [ ] old/future/missing/life/epoch
- [ ] RTT/asymmetric/jitter und delayed commands
- [ ] 200-ms Baseline vs Kandidaten dokumentieren
- [ ] NET-T10/T11

### NET-10 · Hitbox & Query Technology

**Ziel:** Gameplay Pose und gemeinsame Collision. **Geplant**

**P1** **NET-P09 · Gameplay-Hitbox-Rig/Gameplay-Pose als Match-Consumer integrieren**

**Ist:** DebugTarget.hpp vier floor-relative boxes; MatchRules::record feet/yaw/crouch scale; Render-Pose folgt anderen Quellen. PHY-09 definiert Shape/Pose-Vertrag, AST Skeleton/Cook.

**Umsetzung:** Kanonische reduzierte Gameplay Pose aus Animation State, stabile Joint/Shape IDs; virtuelle Shapes in Headless auswerten. Vorhandene Legacy-Zones als Vergleich; Render IK/LOD nicht Authority.

**Abhängigkeiten:** ENG · P1 | NET-09 · Fractional History Sampling und read-only Query Context integrieren; NEM · P0 | NET-09 · NET-P04b · Serverseitig validierte Rewind-Time- und Fairness-Policy; ENG · P1 | PHY-09 · Historischen Hitbox-Asset-/Physics-Pose-Vertrag vorbereiten; ENG · P1 | AST-05 · Skeleton-/Animation-Assets separat cooken und Kompression prüfen; NEM · P0 | PHY-09 · PHY-P03 Consumer · Range/Match auf gemeinsame World Queries migrieren

↳ [NEM · P1 · NET-10 · NET-P09 · Gameplay-Hitbox-Rig/Gameplay-Pose als Match-Consumer integrieren](../tasks/NET.md#nem-62c563a0)
Technischer Task mit nativen Subtasks; vollständige Abnahme im Task-Detail.

- [ ] Standing/crouch/slide/wallrun/mantle pose fixtures
- [ ] Pose-Overlay und temporale Konsistenz
- [ ] Life/epoch/revision
- [ ] Speicher und Querykosten messen
- [ ] Keine neue generische Physics Shape Library

**P1** **Historische kinematische und kritische World-Collider im Match nutzen**

**Ist:** MatchRules::resolveShot prüft statische Map im aktuellen Zustand. PHY-09 und PHY-05 planen query snapshots und moving supports.

**Umsetzung:** Nur autoritative relevante Shape/transform/filter/lifecycle records aus PHY-History verwenden; statische Collision shared immutable. Dynamic World Rewind nicht mit kosmetischen Props vermischen.

**Abhängigkeiten:** ENG · P1 | NET-09 · Fractional History Sampling und read-only Query Context integrieren; ENG · P0 | PHY-05 · Moving-/Rotating-Support mit Start-/Target-Pose und lokalen Anchors; NEM · P0 | PHY-09 · PHY-P03 Consumer · Range/Match auf gemeinsame World Queries migrieren

↳ [NEM · P1 · NET-10 · Historische kinematische und kritische World-Collider im Match nutzen](../tasks/NET.md#nem-cfe5a12a)
Technischer Task mit nativen Subtasks; vollständige Abnahme im Task-Detail.

- [ ] Historische Türen/Plattformen Fixtures
- [ ] gemeinsame Query Geometry
- [ ] keine Mutation Live-World
- [ ] Shape lease bis History expiry
- [ ] NET-T15

**P0** **Simultaneous Gameplay Resolution als explizite Match-Regel definieren**

**Ist:** MatchSimulation.cpp sammelt traces, wertet anschließend Slot-Reihenfolge aus; resolveShot prüft aktuellen Life/Elimination und historische Geometrie.

**Umsetzung:** Zweiphasig: immutable validierte Ergebnisrecords, explizite Konflikt-/Life-/Score-Regel, dann Commit. Owner entscheidet Gleichzeitigkeit; bestehende Tests erhalten und keine stillschweigende Balance-Änderung.

**Abhängigkeiten:** ENG · P0 | NET-00 · NET-P01 · Packet-/Command-/Snapshot-Trace und Network-Metriken etablieren; NEM · P0 | PHY-09 · PHY-P03 Consumer · Range/Match auf gemeinsame World Queries migrieren

↳ [NEM · P0 · NET-10 · Simultaneous Gameplay Resolution als explizite Match-Regel definieren](../tasks/NET.md#nem-3202f4a6)
Technischer Task mit nativen Subtasks; vollständige Abnahme im Task-Detail.

- [ ] Slot permutation und gleichzeitige Events
- [ ] Life generation und score consistency
- [ ] deterministic ordering
- [ ] Feedback Event IDs
- [ ] NET-T16

**Gemeinsame Aufgaben (keine neuen IDs):**

↳ [NEM · P0 · PHY-09 · PHY-P03 Consumer · Range/Match auf gemeinsame World Queries migrieren](../tasks/PHY.md#nem-f82fb27b)
Gemeinsamer kanonischer Task; NET nutzt dieselbe ID und ergänzt die Consumer-Abnahme.

### NET-11 · Network Laboratory

**Ziel:** Impairment, Studio und Trace Tools. **Geplant**

**P0** **NET-P10a · Bestehenden UDP-Impairment-Relay für reproduzierbare Profile ausbauen**

**Ist:** tools/match_test_network.py: jeder 11./13. Drop, 30–36 ms pro Richtung, seeded 20–46 ms; hosted_match.py mixed rotation, ready gates.

**Umsetzung:** Erweitere vorhandenes Werkzeug um seed, burst, asymmetry, reorder, duplication, congestion, outage, time metrics; kein paralleles Testframework. Deterministische Trace-Replays und echte Prozess-Tests getrennt.

**Abhängigkeiten:** ENG · P0 | NET-00 · NET-P01 · Packet-/Command-/Snapshot-Trace und Network-Metriken etablieren; NEM · P0 | NET-00 · NET-P01 · Historische 6v6-Baseline mit heutiger Revision wiederholen

↳ [NEM · P0 · NET-11 · NET-P10a · Bestehenden UDP-Impairment-Relay für reproduzierbare Profile ausbauen](../tasks/NET.md#nem-ef396702)
Technischer Task mit nativen Subtasks; vollständige Abnahme im Task-Detail.

- [ ] Profile/seed/real applied conditions loggen
- [ ] Gap recovery und baseline loss
- [ ] Timeout und reconnect
- [ ] Regression der bestehenden hosted tests
- [ ] Fixtures für 1v1/6v6

### NET-12 · Production Acceptance

**Ziel:** 6v6, WAN, Performance und Fairness. **Geplant**

**P0** **NET-P10d · Match/WAN/Fairness- und Langzeit-Abnahme durchführen**

**Ist:** Historischer 22.11. Benchmark und hosted_match.py; reale WAN-/Owner-Abnahme offen. Bestehender Zwei-Client-Gate und 6v6-Entscheidung nicht ersetzen.

**Umsetzung:** 1v1 zuerst, danach Helion/Dev Range 6v6 gemäß unterstützten Map-Regeln, mehrstündige Sessions, physische WAN-Geräte, Owner-Fairness. 60/120/128 getrennt, kein unbelegter Produktionsstatus.

**Abhängigkeiten:** ENG · P0 | NET-12 · NET-P10c · Transport-/Replication-/History-Contract Acceptance; NEM · P1 | NET-07 · NET-P08c · Nemisis Match-Snapshots auf generische Replication migrieren; NEM · P1 | NET-08 · Remote Position/Velocity/Rotation und Input Encoding evaluieren; NEM · P1 | NET-06 · NET-P06b · Remote Root, Animation und Equipment auf eine Timeline bringen; NEM · P1 | NET-05 · Autoritative Gameplay Event IDs und Prediction-/Feedback-Dedup integrieren; NEM · P0 | NET-09 · NET-P04b · Serverseitig validierte Rewind-Time- und Fairness-Policy; NEM · P1 | NET-10 · NET-P09 · Gameplay-Hitbox-Rig/Gameplay-Pose als Match-Consumer integrieren; NEM · P1 | NET-10 · Historische kinematische und kritische World-Collider im Match nutzen; NEM · P0 | NET-10 · Simultaneous Gameplay Resolution als explizite Match-Regel definieren; NEM · P0 | NET-11 · NET-P10a · Bestehenden UDP-Impairment-Relay für reproduzierbare Profile ausbauen; STU · P1 | NET-11 · Historical Gameplay-Pose-/Collision-Overlay im Character/Diagnostics Workspace; NEM · P0 | Facility mit zwei echten Clients manuell abnehmen; NEM · P0 | MOV-11 · Movement Production Acceptance mit Input-, Camera-, Match- und Owner-Gates abnehmen

↳ [NEM · P0 · NET-12 · NET-P10d · Match/WAN/Fairness- und Langzeit-Abnahme durchführen](../tasks/NET.md#nem-ab36ad4a)
Technischer Task mit nativen Subtasks; vollständige Abnahme im Task-Detail.

- [ ] Alle NET-T01–24
- [ ] exakte Revision/Pins/Hardware/Map/Seed
- [ ] P99 8 ms initiales 60-Hz-Ziel und tatsächliche Budgets
- [ ] Verlust/Recovery und terminaler Konsens
- [ ] Hitbox-Pose-/Physics-/MOV-/RND-Gates und Owner-Abnahme

**Gemeinsame Aufgaben (keine neuen IDs):**

↳ [NEM · P0 · Facility mit zwei echten Clients manuell abnehmen](../tasks/BASE.md#nem-e09692a3)
Gemeinsamer kanonischer Task; NET nutzt dieselbe ID und ergänzt die Consumer-Abnahme.

↳ [NEM · P0 · MOV-11 · Movement Production Acceptance mit Input-, Camera-, Match- und Owner-Gates abnehmen](../tasks/MOV.md#nem-9c8f3d71)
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

<a name="kapitel-12"></a>

## 🧭 SRV · Roadmap / Development Packages (06.12.2026)

**13 Phasen, 10 übergeordnete Packages.** Neue Tasks sind offen; keine neuen Deadlines. Abhängigkeiten sind native Task-IDs. Phase ist eine fachliche Gruppierung, kein künstlicher Terminplan. Fleet/Online bleibt hinter Single-Host/Release/Owner-Gates.

- **SRV-00 · Baseline & Server Diagnostics** · Messbare Ausgangsdaten statt historische Zahlen als aktuelle Leistung zu verwenden
- **SRV-01 · Dedicated Runtime Foundation** · Funktionsfähigen Nemisis-Host als Consumer erhalten; generisches Engine-Scaffold ausbauen
- **SRV-02 · Fixed-Tick Scheduling** · Deadline, Wake-up, Catch-up und Timing Profile getrennt vom Netzwerktakt definieren
- **SRV-03 · Authoritative Simulation** · World Ownership und Tick-Phasen aus bestehenden Physics/MOV/NET-Verträgen aufbauen
- **SRV-04 · Match Lifecycle & Sessions** · Prozess, Allocation, Roster, Spieler-Session, Match und Result trennen
- **SRV-05 · Headless Build Architecture** · Server-only Target-Grenzen schaffen, gemeinsame Simulationsbibliothek erhalten
- **SRV-06 · Gameplay Packages & Resources** · AST/PHY Server Closure tatsächlich im Host verwenden
- **SRV-07 · Server Performance & Scaling** · Single-Match-Kosten messen, erst danach Worker und Multi-Process-Last erhöhen
- **SRV-08 · Operational Reliability** · Health, Stop/Drain, Logging und Failure Recovery kontrolliert ausführen
- **SRV-09 · Linux Deployment** · Eigenständiges versioniertes Server Release ohne IDE/Checkout
- **SRV-10 · Fleet & Online Infrastructure** · Spätere Allocation und Regionen als getrennte Control Plane evaluieren
- **SRV-11 · Server Laboratory** · Vorhandene Headless Probes und Studio Diagnostics als gemeinsame Tests nutzen
- **SRV-12 · Production Acceptance** · Echte Release-, WAN-, Capacity-, Recovery- und Soak-Nachweise zusammenführen

- **SRV-Tasks gesamt** · 39
- **Neue Tasks Nemisis** · 20
- **Neue Gate-Nachweise** · offen

### 🎯 Die 10 Agent-Packages

**SRV-P01 — Baseline und Deadline Telemetry**

Gemeinsam mit NET-P01, vorhandene Benchmark- und Trace-Tasks nicht duplizieren.

- **SRV-00 · Deadline-, Tick- und Clock-Telemetrie definieren** · ENG · P0
- **SRV-00 · Server-Ressourcenbaseline und System-Slices erfassen** · NEM · P0
- **SRV-12 · Server Production Readiness, Capacity/Soak/Recovery und Owner-Gates abnehmen** · NEM · P0

**SRV-P02 — Generische Headless Runtime und Fixed-Tick Scheduler**

Fake Clock, kein variabler Gameplay-dt, 60-Hz-Legacy erhalten.

- **SRV-01 · Novacore Server-Scaffold als tickbasierten Headless Smoke korrigieren** · ENG · P0
- **SRV-01 · Generische Dedicated Runtime mit Simulation Delegate entwickeln** · ENG · P0
- **SRV-02 · Absoluten Fixed-Tick Scheduler mit bounded Catch-up entwickeln** · ENG · P0
- **SRV-02 · Host-Überlastungs- und Deadline-Recovery-Policy anbinden** · NEM · P0

**SRV-P03 — HostedRound-Lifecycle und Shutdown**

Mechanische Extraktion, eindeutige Prozess-/Match-/Result-Verträge.

- **SRV-01 · HostedRound mechanisch in Runtime-, Match- und Transport-Verantwortungen schneiden** · NEM · P0
- **SRV-04 · Process-, Match- und Session-Lifecycle mit validierten Transitionen trennen** · ENG · P0
- **SRV-04 · Immutable Match Result und terminale Zustandszustellung definieren** · NEM · P0
- **SRV-08 · Server Health, Readiness und Simulation Liveness definieren** · ENG · P0
- **SRV-08 · Stop-Token, Drain und RAII-Shutdown-Vertrag implementieren** · ENG · P0

**SRV-P04 — Server-/Match-/Session-Recovery**

NET-Session/Transport nutzen; Reconnect und Persistenz separat.

- **SRV-04 · Allocation-, Lobby- und Ready-Deadlines ergänzen** · NEM · P0
- **SRV-04 · Match Roster, Slot Reservation und Team-Zuordnung validieren** · NEM · P1
- **SRV-04 · Playing Disconnect und Reconnect als Match-Policy integrieren** · NEM · P0
- **SRV-04 · Bounded Result Outbox und idempotente Übergabe vorbereiten** · ENG · P1
- **SRV-08 · Runtime-Failure-Klassifikation und begrenzte Management-Hooks integrieren** · NEM · P1

**SRV-P05 — Headless Linux Release Package**

AST Closure; clean install, kein Checkout, minimale Dependencies.

- **SRV-05 · Engine Target-Abhängigkeiten und Server-only Build-Grenzen schneiden** · ENG · P1
- **SRV-05 · Gameplay Eye Geometry von Camera Presentation isolieren** · NEM · P1
- **SRV-06 · Expliziten Server Package Root und Gameplay-Manifest-Consumer anbinden** · NEM · P0
- **SRV-09 · Eigenständiges Linux-x86-64 Release Package und Clean-Install-Test herstellen** · NEM · P1
- **SRV-09 · systemd Host Supervisor, Berechtigungs- und Shutdown-Profil pilotieren** · NEM · P1
- **SRV-09 · OCI Container und versionierte Release-/Rollback-Runbooks evaluieren** · NEM · P2
- **SRV-12 · Server Runtime-, Scheduler- und unabhängige SDK-/Package-Gates abnehmen** · ENG · P0

**SRV-P06 — Immutable Map Assets und Match Isolation**

Shared immutable Ressourcen; mutable Scope pro Match.

- **SRV-03 · Isolierte MatchInstance und immutable Simulation Snapshots definieren** · ENG · P0
- **SRV-03 · Nemisis advanceMatch an einen deterministischen Tick-Systemgraph anbinden** · NEM · P0
- **SRV-04 · Autoritative Spawn- und Respawn-Validierung erweitern** · NEM · P1
- **SRV-06 · Immutable Map Resource Cache und Warm-Load-Lifetime integrieren** · ENG · P1

**SRV-P07 — Server Profile und Gameplay Manifest**

MOV-09/NET-03 als kanonische Profile/Manifest Tasks nutzen.

- **SRV-02 · Gemeinsames Simulation Timing Profile mit Sekunden-zu-Ticks-Vertrag** · ENG · P0
- **SRV-06 · Expliziten Server Package Root und Gameplay-Manifest-Consumer anbinden** · NEM · P0

**SRV-P08 — Performance, Job- und Memory-Verträge**

Erst messen, dann parallelisieren; keine Hostdichte aus historischem P99.

- **SRV-06 · Server Memory Scope, Allocator-Budgets und High-Water Telemetrie definieren** · ENG · P1
- **SRV-07 · Single-writer Server Job- und Snapshot-Publish-Vertrag evaluieren** · ENG · P1
- **SRV-07 · CPU Scheduling und Multi-Process Capacity Benchmark durchführen** · NEM · P1
- **SRV-08 · Structured Server Logs, bounded Exporter und aggregierbare Metriken anbinden** · ENG · P1

**SRV-P09 — Server Laboratory und Diagnostics**

Bestehende Probes, NET Relay und Diagnostics Views weiterverwenden.

- **SRV-11 · Bestehende Headless Probes zu Server Load Harness erweitern** · NEM · P1
- **SRV-11 · Autoritativen Headless Replay Runner und Checkpoint-Contract entwickeln** · ENG · P1
- **SRV-11 · Server Inspector und Local Host Launcher in Diagnostics integrieren** · STU · P1

**SRV-P10 — Fleet-/Allocation-Technologie**

Research und Pilot nach Single-Host/1v1/6v6- und Owner-Gates, keine Vorwegnahme von Matchmaking.

- **SRV-10 · Server Instance Inventory und Allocation Lifecycle entwerfen** · ENG · P2
- **SRV-10 · Fleet Controller, Ready Reserve und Rolling Update als Pilot evaluieren** · NEM · P2
- **SRV-10 · Regionale QoS- und Matchmaking-/Online-Service-Verträge spezifizieren** · NEM · P2

---

### SRV-00 · Baseline & Server Diagnostics

**Ziel:** Messbare Ausgangsdaten statt historische Zahlen als aktuelle Leistung zu verwenden.

**Gate:** Revisions-, Hardware-, Clock- und Ressourcenprotokoll für denselben 6v6-Workload.

- **SRV-00 · neue Aufgaben im angezeigten Scope (0/1, Momentaufnahme)** · 0 %

**NEM · P0 · SRV-00 · SRV-P01b · Server-Ressourcenbaseline und System-Slices erfassen** · **Offen**

Der kanonische 6v6-Replay/Benchmark ist NET-P01 (bereits vorhanden). SRV ergänzt Prozess-CPU, RSS/PSS soweit verfügbar, Map Load Peaks, Tick-Phasen und Scheduler-Kosten auf exakt gepinntem Consumer. Keine neue behauptete Messung.

- **1** · Historischen Dev-Range-Workload in NET-P01 wiederverwenden, Builds/CPU/OS/Pins/Map/Seed erfassen.
- **2** · Receive, command selection, Movement/Physics, Gameplay, History, Encode und Send separat instrumentieren.
- **3** · Prozess-CPU-Sekunden, RSS/Peak, Workerzahl, Allocation/Queue High-Water und Startup Time erfassen.
- **4** · Messung auf isolierter Release-Referenz und getrennten Clients mit dokumentierter Fremdlast wiederholen.
- **5** · Raw Trace und MATCH_STATS samt tatsächlicher Deadline-Miss-Rate exportieren; keine P99-Addition.

**Abnahme:** SRV-T21/T23: nachvollziehbarer Vergleich zum 22.11.2026-Beleg; gemeinsame Messbasis mit NET/PHY ohne doppelte Benchmark-Infrastruktur.

**Abhängigkeiten:** NEM · P0 · NET-00 · NET-P01 · Historische 6v6-Baseline mit heutiger Revision wiederholen; ENG · P0 · SRV-00 · Deadline-, Tick- und Clock-Telemetrie definieren; ENG · P0 · PHY-00 · Query- und Tick-Kosten im echten KCC/6v6 messen

**Quelle:** [game/src/net/FacilityMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatch.cpp) · [game/src/net/MatchSimulation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchSimulation.cpp) · [tests/hosted_match.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/hosted_match.py) · [docs/recovery/PROGRESS.md#L1447-L1472](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/PROGRESS.md#L1447-L1472) · [.github/workflows/ci.yml](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/.github/workflows/ci.yml)

↳ [NEM · P0 · SRV-00 · SRV-P01b · Server-Ressourcenbaseline und System-Slices erfassen](../tasks/SRV.md#nem-9b86fe40)
SRV-T21/T23: nachvollziehbarer Vergleich zum 22.11.2026-Beleg; gemeinsame Messbasis mit NET/PHY ohne doppelte Benchmark-Infrastruktur.

---

### SRV-01 · Dedicated Runtime Foundation

**Ziel:** Funktionsfähigen Nemisis-Host als Consumer erhalten; generisches Engine-Scaffold ausbauen.

**Gate:** Kompatible Headless Runtime, echte Tick-Smokes und unveränderte Legacy-Integration.

- **SRV-01 · neue Aufgaben im angezeigten Scope (0/1, Momentaufnahme)** · 0 %

**NEM · P0 · SRV-01 · SRV-P03a · HostedRound mechanisch in Runtime-, Match- und Transport-Verantwortungen schneiden** · **Offen**

HostedRound enthält Peer-/Challenge-Verwaltung, Simulation, Rotation, Snapshots, Timing und Statistiken in einer privaten Klasse. Erst mechanisch extrahieren, ohne die akzeptierte 60-Hz-Semantik oder Match-Policy gleichzeitig zu ändern.

- **1** · Bestehende HostedRound-Input-/Ready-/Playing-/Finished-Verträge durch Replays charakterisieren.
- **2** · Host Adapter, Match Controller und Diagnostics-Sinks schrittweise aus FacilityMatch.cpp lösen.
- **3** · advanceMatch und gemeinsame nemisis_match Library weiterhin für Host/Private/Prediction verwenden.
- **4** · CLI-Rollen, Port 0, Map Rotation und vorhandene MATCH_* Ausgaben kompatibel erhalten.
- **5** · local_facility_duel und hosted_match auf altem und neuem Pfad mit gleichem Fixture vergleichen.

**Abnahme:** SRV-T01/T17/T21: gleiche akzeptierte Match-Ergebnisse und Tests; keine zweite Simulationsimplementierung.

**Abhängigkeiten:** ENG · P0 · SRV-01 · Generische Dedicated Runtime mit Simulation Delegate entwickeln; NEM · P0 · Reproduzierbaren vollständigen Match-Test erstellen/prüfen

**Quelle:** [game/src/net/FacilityMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatch.cpp) · [game/src/net/MatchSimulation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchSimulation.cpp) · [game/src/net/MatchServerMain.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchServerMain.cpp) · [game/src/net/MatchCommandLine.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchCommandLine.cpp) · [cmake/FacilityMatch.cmake](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/cmake/FacilityMatch.cmake)

↳ [NEM · P0 · SRV-01 · SRV-P03a · HostedRound mechanisch in Runtime-, Match- und Transport-Verantwortungen schneiden](../tasks/SRV.md#nem-d028d569)
SRV-T01/T17/T21: gleiche akzeptierte Match-Ergebnisse und Tests; keine zweite Simulationsimplementierung.

---

### SRV-02 · Fixed-Tick Scheduling

**Ziel:** Deadline, Wake-up, Catch-up und Timing Profile getrennt vom Netzwerktakt definieren.

**Gate:** Injizierbare Clock, bounded Catch-up, keine heimlich veränderte Gameplay-Zeit.

- **SRV-02 · neue Aufgaben im angezeigten Scope (0/1, Momentaufnahme)** · 0 %

**NEM · P0 · SRV-02 · SRV-P02d · Host-Überlastungs- und Deadline-Recovery-Policy anbinden** · **Offen**

Der vorhandene Rebase schützt vor unbegrenztem Rückstand, aber keine ausdrückliche Betriebs-Health-Reaktion. NET besitzt Command Recovery/Pacing; SRV bestimmt den Runtime-Zustand und welche nichtkritische Arbeit ausgesetzt werden darf.

- **1** · On Schedule, Slightly Late, Transient Overload, Persistent Overload und Severe Stall definieren.
- **2** · Nichtkritische Diagnostics/Replication-Qualität begrenzen, erforderliche autoritative Queries erhalten.
- **3** · Keine zusätzliche Gameplay-Zeit oder mehrere alte Commands als zusätzliche Ticks einschieben.
- **4** · Degraded/Drain und kontrollierten Abbruch bei persistenter Budgetverletzung an Health koppeln.
- **5** · CPU-Stalls injizieren und Simulation Clock, Match Clock, Command-Age sowie Recovery protokollieren.

**Abnahme:** SRV-T04/T05/T23: reproduzierbare Recovery ohne unzulässigen Zeitsprung; Schwellwerte aus Benchmark ableiten.

**Abhängigkeiten:** ENG · P0 · SRV-02 · Absoluten Fixed-Tick Scheduler mit bounded Catch-up entwickeln; NEM · P0 · SRV-01 · HostedRound mechanisch in Runtime-, Match- und Transport-Verantwortungen schneiden; NEM · P0 · NET-01 · NET-P02b · Match Command Gaps und Pending-Queue-Recovery korrigieren; ENG · P1 · NET-08 · Connection Quality, Send Pacing und adaptive Snapshot Budgets

**Quelle:** [game/src/net/FacilityMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatch.cpp) · [game/src/net/MatchSimulation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchSimulation.cpp) · [game/src/net/GameAppMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp)

↳ [NEM · P0 · SRV-02 · SRV-P02d · Host-Überlastungs- und Deadline-Recovery-Policy anbinden](../tasks/SRV.md#nem-7ac8578b)
SRV-T04/T05/T23: reproduzierbare Recovery ohne unzulässigen Zeitsprung; Schwellwerte aus Benchmark ableiten.

---

### SRV-03 · Authoritative Simulation

**Ziel:** World Ownership und Tick-Phasen aus bestehenden Physics/MOV/NET-Verträgen aufbauen.

**Gate:** Ein eindeutiger Mutation Owner; immutable veröffentlichter State; kein zweiter Motor.

- **SRV-03 · neue Aufgaben im angezeigten Scope (0/1, Momentaufnahme)** · 0 %

**NEM · P0 · SRV-03 · SRV-P06b · Nemisis advanceMatch an einen deterministischen Tick-Systemgraph anbinden** · **Offen**

advanceMatch simuliert alle Spieler, erfasst History und wendet anschließend Gameplay-Ergebnisse in Slot-Reihenfolge an. NET-10 entscheidet Gleichzeitigkeit; PHY/MOV liefern bestätigte Motion. SRV integriert die Systemphasen, nicht erneut deren Policies.

- **1** · Begin/Commands, Kinematic Preparation, Desired Motion, Collision, Gameplay, Pose/History und Publish als Phasen dokumentieren.
- **2** · Bestehende Bewegung und Matchregeln zuerst mechanisch in den Phasen erhalten.
- **3** · NET-10 Event-Konfliktentscheidung über eindeutige Commit-Phase konsumieren.
- **4** · Read-only Replication Snapshot nach bestätigtem Tick veröffentlichen; keine IO/DB in der Simulation.
- **5** · Private Host und Dedicated Host per identischem Command Replay auf gleiche State-Hashes prüfen.

**Abnahme:** SRV-T02/T17/T20/T22: deterministische Phasen und gemeinsame Simulation; Gameplay-Änderungen separat abnehmen.

**Abhängigkeiten:** ENG · P0 · SRV-03 · Isolierte MatchInstance und immutable Simulation Snapshots definieren; ENG · P0 · SRV-02 · Gemeinsames Simulation Timing Profile mit Sekunden-zu-Ticks-Vertrag; ENG · P0 · PHY-04 · Desired Motion / Resolved Collision als generischen Character-Vertrag schneiden; ENG · P0 · PHY-09 · Canonical Physics State, deterministische Hashes und historische Query-Snapshots; NEM · P0 · MOV-09 · Kanonischen Movement State und vollständige Prediction Serialization migrieren; NEM · P0 · NET-10 · Simultaneous Gameplay Resolution als explizite Match-Regel definieren

**Quelle:** [game/src/net/MatchSimulation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchSimulation.cpp) · [game/src/net/MatchRules.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchRules.cpp) · [game/src/net/FacilityMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatch.cpp) · [game/src/net/PrivateMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/PrivateMatch.cpp) · [engine/include/novacore/ecs/World.hpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/ecs/World.hpp)

↳ [NEM · P0 · SRV-03 · SRV-P06b · Nemisis advanceMatch an einen deterministischen Tick-Systemgraph anbinden](../tasks/SRV.md#nem-b86f2ba5)
SRV-T02/T17/T20/T22: deterministische Phasen und gemeinsame Simulation; Gameplay-Änderungen separat abnehmen.

---

### SRV-04 · Match Lifecycle & Sessions

**Ziel:** Prozess, Allocation, Roster, Spieler-Session, Match und Result trennen.

**Gate:** Ready Gate bleibt erhalten; Wiederverbindung, eindeutige Result Identity und definierte Abbruchgründe.

- **SRV-04 · neue Aufgaben im angezeigten Scope (0/5, Momentaufnahme)** · 0 %

**NEM · P0 · SRV-04 · SRV-P04a · Allocation-, Lobby- und Ready-Deadlines ergänzen** · **Offen**

Alle Slots müssen Token und Ready besitzen, bevor der Timer läuft; grafischer Client wartet auf eingereichten Map-Frame und gestaffelte Remote-Ressourcen. Peer Timeout 8 s, aber keine gesamte Lobby Deadline. NET-03 bleibt Owner des Compatibility/Ready-Wire-Vertrags.

- **1** · Bestehende Ready Barrier und Lobby-Heartbeat-Regressions erhalten.
- **2** · Explizite Allocation/Connect/Content Ready/Start Deadlines als validiertes Server Profile definieren.
- **3** · Privaten Community-Waiting-Modus von reserviertem Competitive Match unterscheiden.
- **4** · Roster unvollständig, Ready spät, Peer ersetzt, Map-Mismatch und Timeout eindeutig behandeln.
- **5** · Ready-State und Grund an Client/Monitoring veröffentlichen, keine Render-Bereitschaft serverseitig vortäuschen.

**Abnahme:** SRV-T08/T09: Timer bleibt bis bestätigtem Start stehen; unvollständige reservierte Lobby endet definiert; keine erfundenen Standardfristen.

**Abhängigkeiten:** ENG · P0 · SRV-04 · Process-, Match- und Session-Lifecycle mit validierten Transitionen trennen; NEM · P0 · SRV-01 · HostedRound mechanisch in Runtime-, Match- und Transport-Verantwortungen schneiden; NEM · P0 · NET-03 · Match Compatibility Manifest und Ready-/Lifecycle-Integration

**Quelle:** [game/src/net/FacilityMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatch.cpp) · [game/src/net/FacilityMatchClient.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatchClient.cpp) · [game/src/GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp) · [game/src/net/GameAppMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp) · [tests/hosted_match.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/hosted_match.py) · [tests/match_lobby_timeout_tests.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/match_lobby_timeout_tests.cpp)

↳ [NEM · P0 · SRV-04 · SRV-P04a · Allocation-, Lobby- und Ready-Deadlines ergänzen](../tasks/SRV.md#nem-a6cd608d)
SRV-T08/T09: Timer bleibt bis bestätigtem Start stehen; unvollständige reservierte Lobby endet definiert; keine erfundenen Standardfristen.

**NEM · P1 · SRV-04 · SRV-P04b · Match Roster, Slot Reservation und Team-Zuordnung validieren** · **Offen**

Join-Reihenfolge vergibt Slots und Teams alternieren per slot % 2. Langfristig braucht ein zugeteilter Match stabile Reservation, Identität, Team und Slot unabhängig vom Endpoint. Kein eigenständiger Account-Service in diesem Slice.

- **1** · Roster-Datenvertrag mit MatchInstanceId, Player Identity, Team, Slot und Reservation definieren.
- **2** · Map-Kapazität und eindeutige Slots vor Admission validieren; Direct-Connect-Fallback erhalten.
- **3** · Session Tickets über NET-Vertrag konsumieren, keine IP-Adresse als Identität.
- **4** · Doppelte Reservation, falsche Epoch, Teamwechsel und konkurrierende Admission ablehnen.
- **5** · Party-/Team-Balance als spätere Game-/Backend-Policy dokumentieren.

**Abnahme:** SRV-T08/T11/T12/T26: keine doppelt belegten Slots, konsistente reservierte Teams und gültige Direct-Connect-Legacy-Pfade.

**Abhängigkeiten:** ENG · P0 · SRV-04 · Process-, Match- und Session-Lifecycle mit validierten Transitionen trennen; NEM · P0 · SRV-04 · Allocation-, Lobby- und Ready-Deadlines ergänzen; ENG · P1 · NET-03 · Geschützte Session-, Connection- und Epoch-Verträge integrieren

**Quelle:** [game/src/net/FacilityMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatch.cpp) · [game/src/net/MatchRules.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchRules.cpp) · [game/src/net/LoreMatchLayout.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/LoreMatchLayout.cpp) · [assets/maps/multiplayer/helion.match](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/assets/maps/multiplayer/helion.match) · [assets/maps/multiplayer/nysa.match](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/assets/maps/multiplayer/nysa.match)

↳ [NEM · P1 · SRV-04 · SRV-P04b · Match Roster, Slot Reservation und Team-Zuordnung validieren](../tasks/SRV.md#nem-7fc66a8b)
SRV-T08/T11/T12/T26: keine doppelt belegten Slots, konsistente reservierte Teams und gültige Direct-Connect-Legacy-Pfade.

**NEM · P0 · SRV-04 · SRV-P04c · Playing Disconnect und Reconnect als Match-Policy integrieren** · **Offen**

Waiting Peer nach 8 s freigeben, Playing Peer unterbricht heute die gesamte Runde. Playing lastSeen folgt akzeptierten Commands; ohne neue/pending Commands fehlt separater Heartbeat in diesem Pfad. NET liefert geschützte Session/Transport und Command Recovery.

- **1** · Transport, Player Session und Match Policy trennen; Connection Heartbeat unabhängig von Gameplay Input konsumieren.
- **2** · Slot während definierter Reconnect-Frist reservieren, fehlende Eingaben über NET-Policy neutralisieren.
- **3** · Reconnect über gültige Identität/Epoch/Life prüfen und aktuellen Full State samt neuem Prediction Window liefern.
- **4** · Timeout-, Abandon- und Infrastrukturabbruch-Policy mit Owner abstimmen; keine Balance-Änderung ohne Gate.
- **5** · Unterbrechung, Reconnect nach Lebenswechsel, alte Nachrichten und Timeout in 1v1/6v6 testen.

**Abnahme:** SRV-T10–12: kein versehentlicher Match-Abbruch bei erlaubter Recovery; keine Übernahme alten Clientzustands.

**Abhängigkeiten:** ENG · P0 · SRV-04 · Process-, Match- und Session-Lifecycle mit validierten Transitionen trennen; NEM · P1 · SRV-04 · Match Roster, Slot Reservation und Team-Zuordnung validieren; ENG · P1 · NET-03 · Geschützte Session-, Connection- und Epoch-Verträge integrieren; NEM · P0 · NET-01 · NET-P02b · Match Command Gaps und Pending-Queue-Recovery korrigieren; ENG · P0 · NET-03 · Message Delivery Classes und getrennte ACK-Ebenen schneiden

**Quelle:** [game/src/net/FacilityMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatch.cpp) · [game/src/net/FacilityMatchClient.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatchClient.cpp) · [game/src/net/MatchSimulation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchSimulation.cpp) · [game/include/nemisis/net/FacilityMatch.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/net/FacilityMatch.hpp) · [tests/match_lobby_timeout_tests.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/match_lobby_timeout_tests.cpp)

↳ [NEM · P0 · SRV-04 · SRV-P04c · Playing Disconnect und Reconnect als Match-Policy integrieren](../tasks/SRV.md#nem-8c137f18)
SRV-T10–12: kein versehentlicher Match-Abbruch bei erlaubter Recovery; keine Übernahme alten Clientzustands.

**NEM · P1 · SRV-04 · SRV-P06c · Autoritative Spawn- und Respawn-Validierung erweitern** · **Offen**

Lore-Layouts validieren Slots, endliche Position/Yaw, Capsule-Overlap und beim Arena-Bau Boden/Collision. spawn() weist feste Positionen zu; aktuelle Dynamic Occupancy wird dort nicht allgemein neu bewertet. Gameplay-Balance bleibt Game-Policy.

- **1** · Spawn Candidates über gekochte Map-/Layout-Revision und stabile IDs laden.
- **2** · Clearance, Support, Bounds und relevante dynamische Bodies zum bestätigten Tick prüfen.
- **3** · Occupancy/Player Interaction aus PHY-Policy und Spawn-Schutz aus Gameplay übernehmen.
- **4** · Deterministisch alternative gültige Candidates beziehungsweise kontrollierten Fail-State auswählen.
- **5** · Helion/Nysa-Roster, belegte/ungültige Spawns, Rotation und Lebensgeneration testen.

**Abnahme:** SRV-T18: kein ungültiger Spawn im definierten aktuellen World State; bestehende Spawn- und Movement-Tests erhalten.

**Abhängigkeiten:** ENG · P0 · SRV-03 · Isolierte MatchInstance und immutable Simulation Snapshots definieren; ENG · P0 · PHY-03 · Gemeinsame Ray-/Shape-/Overlap-Query-API mit Filter und Fehlerstatus schneiden; ENG · P1 · PHY-06 · Character-/Dynamic-Body- und Character-Pair-Policies definieren; ENG · P1 · PHY-10 · PHY-P10a · Cooked Collision Shapes laden und World/Server anbinden

**Quelle:** [game/src/net/MatchRules.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchRules.cpp) · [game/src/net/LoreMatchLayout.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/LoreMatchLayout.cpp) · [game/src/net/MatchSimulation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchSimulation.cpp) · [assets/maps/multiplayer/helion.match](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/assets/maps/multiplayer/helion.match) · [assets/maps/multiplayer/nysa.match](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/assets/maps/multiplayer/nysa.match)

↳ [NEM · P1 · SRV-04 · SRV-P06c · Autoritative Spawn- und Respawn-Validierung erweitern](../tasks/SRV.md#nem-b346d109)
SRV-T18: kein ungültiger Spawn im definierten aktuellen World State; bestehende Spawn- und Movement-Tests erhalten.

**NEM · P0 · SRV-04 · SRV-P03c · Immutable Match Result und terminale Zustandszustellung definieren** · **Offen**

Finished sendet ungefähr alle vier Pulses, endet nach 40 terminalen Pulses (~0,667 s bei 60 Hz), ohne explizite Result-Bestätigung oder Persistenz. Match End bei Timer oder Score. Result-Gründe und Fairness-Regeln gemeinsam mit Game und NET festlegen.

- **1** · MatchResult mit MatchInstanceId, Epoch, Build/Manifest, End Tick, Result Reason und bestätigtem Team-/Player-State definieren.
- **2** · Score/Timer/Tie/Interrupt/Infrastructure Failure als eindeutige Endgründe modellieren.
- **3** · Logisch genau einmal finalisieren, danach keine Gameplay-Mutation erlauben.
- **4** · Zuverlässigen Delivery-/Receipt-Vertrag aus NET verwenden; bei Verlust Ergebnis abrufbar halten.
- **5** · Terminal Packet Loss, erneute Abfrage, Round Rotation und doppelte Events prüfen.

**Abnahme:** SRV-T13/T14/T17: finaler State bleibt unveränderlich und nachvollziehbar auch nach verlorenem Endpaket.

**Abhängigkeiten:** ENG · P0 · SRV-04 · Process-, Match- und Session-Lifecycle mit validierten Transitionen trennen; ENG · P0 · NET-03 · Message Delivery Classes und getrennte ACK-Ebenen schneiden; NEM · P1 · NET-05 · Autoritative Gameplay Event IDs und Prediction-/Feedback-Dedup integrieren; NEM · P0 · NET-10 · Simultaneous Gameplay Resolution als explizite Match-Regel definieren

**Quelle:** [game/src/net/FacilityMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatch.cpp) · [game/src/net/FacilityMatchClient.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatchClient.cpp) · [game/src/net/MatchSimulation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchSimulation.cpp) · [game/include/nemisis/net/FacilityMatch.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/net/FacilityMatch.hpp) · [game/src/net/FacilityMatchCodec.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatchCodec.cpp)

↳ [NEM · P0 · SRV-04 · SRV-P03c · Immutable Match Result und terminale Zustandszustellung definieren](../tasks/SRV.md#nem-fc773f4e)
SRV-T13/T14/T17: finaler State bleibt unveränderlich und nachvollziehbar auch nach verlorenem Endpaket.

---

### SRV-05 · Headless Build Architecture

**Ziel:** Server-only Target-Grenzen schaffen, gemeinsame Simulationsbibliothek erhalten.

**Gate:** Release-Consumer ohne unnötige Vulkan-, Window-, Audio- und UI-Abhängigkeiten.

- **SRV-05 · neue Aufgaben im angezeigten Scope (0/1, Momentaufnahme)** · 0 %

**NEM · P1 · SRV-05 · SRV-P05b · Gameplay Eye Geometry von Camera Presentation isolieren** · **Offen**

nemisis_match kompiliert PlayerCameraRig.cpp; der Host braucht gameplayEyePosition, nicht Head Bob/FOV/Roll/visuelle Reconciliation. MOV besitzt Camera-/Stance-Verträge, NET besitzt Gameplay-Pose.

- **1** · Gameplay Eye Position und autoritative View Basis als presentation-unabhängige API extrahieren.
- **2** · Aufrufer MatchRules, PrivateMatch und lokale Presentation kompatibel migrieren.
- **3** · Bestätigte Capsule Height/Stance aus PHY/MOV verwenden, keine Render-/IK-Pose als Autorität.
- **4** · Reduzierte CPU Gameplay-Pose über NET-/Animation-Vertrag einbinden; kein GPU Skinning im Host.
- **5** · Identische Eye-/View- und Gameplay-Query-Fixtures in Headless und Client prüfen.

**Abnahme:** SRV-T19/T20: keine unbeabsichtigte Änderung an Eye Geometry und Prediction; keine Render-Abhängigkeit im Gameplay-Vertrag.

**Abhängigkeiten:** ENG · P1 · SRV-05 · Engine Target-Abhängigkeiten und Server-only Build-Grenzen schneiden; NEM · P0 · MOV-04 · Bestätigte Stance Height und Landing Events in Nemisis übernehmen; NEM · P1 · MOV-08 · MOV-P09b · Collision-aware Camera Travel und visuelle Reconciliation verbessern; NEM · P1 · NET-10 · NET-P09 · Gameplay-Hitbox-Rig/Gameplay-Pose als Match-Consumer integrieren

**Quelle:** [cmake/FacilityMatch.cmake](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/cmake/FacilityMatch.cmake) · [game/src/net/MatchRules.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchRules.cpp) · [game/src/net/PrivateMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/PrivateMatch.cpp) · [game/src/net/GameAppMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp)

↳ [NEM · P1 · SRV-05 · SRV-P05b · Gameplay Eye Geometry von Camera Presentation isolieren](../tasks/SRV.md#nem-666daea3)
SRV-T19/T20: keine unbeabsichtigte Änderung an Eye Geometry und Prediction; keine Render-Abhängigkeit im Gameplay-Vertrag.

---

### SRV-06 · Gameplay Packages & Resources

**Ziel:** AST/PHY Server Closure tatsächlich im Host verwenden.

**Gate:** Expliziter Package Root, validierte Gameplay-Daten, getrennte immutable und mutable Lebensdauer.

- **SRV-06 · neue Aufgaben im angezeigten Scope (0/1, Momentaufnahme)** · 0 %

**NEM · P0 · SRV-06 · SRV-P05c · Expliziten Server Package Root und Gameplay-Manifest-Consumer anbinden** · **Offen**

Helion/Nysa nutzen relative assets/maps/prototypes/*.map und multiplayer/*.match. CMake kopiert vier Gameplay-Dateien. Alle Rotation Maps werden vor Socket-Bind geladen; fehlendes Nysa-Asset muss vor MATCH_LISTEN scheitern. AST besitzt bereits Cooking/Closure, NET das Compatibility Manifest.

- **1** · Expliziten Package Root und versionierten Gameplay Closure aus AST lesen, CWD nicht als implizite Autorität.
- **2** · Map, Spawns, Surface Types, Collision, Hitbox Rig, Movement, Abilities und Rules validieren und Hash prüfen.
- **3** · Aktuelle Legacy-Map-Pfade als kontrollierten Development-Modus erhalten; keine Render-Assets als Serverpflicht.
- **4** · File-/Shape-/Collider-/Grid-/Memory-Limits vor Loading/Allocation prüfen; transaktionale Ablehnung.
- **5** · Clean-CWD, missing/corrupt/mismatch package und unsupported Rotation ohne falsches Ready testen.

**Abnahme:** SRV-T06/T07/T19: Host startet unabhängig vom Checkout mit passender Closure; alle Negativfälle scheitern eindeutig.

**Abhängigkeiten:** ENG · P0 · AST-06 · Versionierte Asset-Packages und Client-/Server-Closure pilotieren; ENG · P1 · PHY-10 · PHY-P10a · Cooked Collision Shapes laden und World/Server anbinden; NEM · P0 · NET-03 · Match Compatibility Manifest und Ready-/Lifecycle-Integration; NEM · P0 · MOV-09 · MOV-P07b · Gemeinsame Training-/Match-Profile und Compatibility Gate anbinden

**Quelle:** [cmake/FacilityMatch.cmake](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/cmake/FacilityMatch.cmake) · [game/src/net/LoreMatchLayout.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/LoreMatchLayout.cpp) · [game/src/dev/GreyboxWorld.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/dev/GreyboxWorld.cpp) · [game/src/net/MatchRules.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchRules.cpp) · [game/src/net/MatchCommandLine.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchCommandLine.cpp) · [cmake/StageRuntimeData.cmake](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/cmake/StageRuntimeData.cmake) · [tests/hosted_match.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/hosted_match.py)

↳ [NEM · P0 · SRV-06 · SRV-P05c · Expliziten Server Package Root und Gameplay-Manifest-Consumer anbinden](../tasks/SRV.md#nem-1efc27fe)
SRV-T06/T07/T19: Host startet unabhängig vom Checkout mit passender Closure; alle Negativfälle scheitern eindeutig.

---

### SRV-07 · Server Performance & Scaling

**Ziel:** Single-Match-Kosten messen, erst danach Worker und Multi-Process-Last erhöhen.

**Gate:** Nachgewiesene P99/Deadline- und Ressourcenbudgets auf Referenzhardware.

- **SRV-07 · neue Aufgaben im angezeigten Scope (0/1, Momentaufnahme)** · 0 %

**NEM · P1 · SRV-07 · SRV-P08c · CPU Scheduling und Multi-Process Capacity Benchmark durchführen** · **Offen**

Ein Match pro Prozess/Port ist aktueller Host-Vertrag und erste Production-Empfehlung. Historischer P99 7,4 ms ist keine mittlere CPU-Zeit und keine belastbare Dichte-Angabe. Kapazität aus tatsächlich bestandenen Laststufen ableiten.

- **1** · 1/2/4/8 parallele Server-Prozesse auf dokumentierter Hardware mit getrennten Clients messen.
- **2** · CPU-Zeit, Start Lateness, Deadline Miss, RSS/PSS, Netzwerk und Ressourcenreserve erfassen.
- **3** · OS Default versus Affinity, SMT, Worker Placement und cgroup CPU Quotas A/B vergleichen.
- **4** · 60 Hz zunächst, 90/120/128 nur mit gleichen Profiles und erneuter Parität; Deadline- und CPU-Telemetrie getrennt.
- **5** · Sichere Laststufe aus wiederholt bestandenen Gates minus dokumentierter Reserve bestimmen, keine erfundenen Hostzahlen.

**Abnahme:** SRV-T21/T22/T23/T24: Referenzkapazität samt Hardware/Map/Rate/Net/Seed/Reserve; keine Zahl aus P99 allein.

**Abhängigkeiten:** NEM · P0 · SRV-00 · Server-Ressourcenbaseline und System-Slices erfassen; ENG · P1 · SRV-06 · Server Memory Scope, Allocator-Budgets und High-Water Telemetrie definieren; ENG · P0 · SRV-02 · Gemeinsames Simulation Timing Profile mit Sekunden-zu-Ticks-Vertrag; NEM · P0 · NET-11 · NET-P10a · Bestehenden UDP-Impairment-Relay für reproduzierbare Profile ausbauen

**Quelle:** [game/src/net/FacilityMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatch.cpp) · [tests/hosted_match.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/hosted_match.py) · [game/src/net/LoreProfile.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/LoreProfile.cpp) · [docs/recovery/PROGRESS.md#L1447-L1472](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/PROGRESS.md#L1447-L1472)

↳ [NEM · P1 · SRV-07 · SRV-P08c · CPU Scheduling und Multi-Process Capacity Benchmark durchführen](../tasks/SRV.md#nem-923f7317)
SRV-T21/T22/T23/T24: Referenzkapazität samt Hardware/Map/Rate/Net/Seed/Reserve; keine Zahl aus P99 allein.

---

### SRV-08 · Operational Reliability

**Ziel:** Health, Stop/Drain, Logging und Failure Recovery kontrolliert ausführen.

**Gate:** Fehler sichtbar, keine neue Allocation bei Degraded/Draining, keine blockierende externe I/O im Tick.

- **SRV-08 · neue Aufgaben im angezeigten Scope (0/1, Momentaufnahme)** · 0 %

**NEM · P1 · SRV-08 · SRV-P04e · Runtime-Failure-Klassifikation und begrenzte Management-Hooks integrieren** · **Offen**

Startup-Exceptions werden in CLI klassifiziert; aktiver Match-Fehler, Supervisor Replacement und administrative Drain-Regeln sind noch keine vollständige Production Policy. Kein ungeschütztes öffentliches RCON.

- **1** · Asset/Bind/Config/Simulation/Service/Process Failure als unterschiedliche Gründe behandeln.
- **2** · Management read-only Status und authentifizierte Drain/Stop/Profile-next-match Hooks über getrennten Kanal.
- **3** · Development/QA/Community/Competitive Profiles und erlaubte Debug-Funktionen einschränken.
- **4** · Crash Artifacts und Match Infrastructure Abort mit Result Identity speichern; kein sofortiger nahtloser Live-Failover versprechen.
- **5** · Fault Injection für Hang, Dienstfehler, invalid state und unerwarteten Exit mit Supervisor-Integration prüfen.

**Abnahme:** SRV-T16/T25/T27/T28: Fehlerklassifikation, kontrollierte Recovery und keine unautorisierten Zustandsänderungen.

**Abhängigkeiten:** ENG · P0 · SRV-08 · Server Health, Readiness und Simulation Liveness definieren; ENG · P0 · SRV-08 · Stop-Token, Drain und RAII-Shutdown-Vertrag implementieren; ENG · P1 · SRV-04 · Bounded Result Outbox und idempotente Übergabe vorbereiten; NEM · P0 · SRV-02 · Host-Überlastungs- und Deadline-Recovery-Policy anbinden; ENG · P1 · NET-03 · Geschützte Session-, Connection- und Epoch-Verträge integrieren

**Quelle:** [game/src/net/FacilityMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatch.cpp) · [game/src/net/MatchCommandLine.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchCommandLine.cpp) · [game/src/net/MatchSimulation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchSimulation.cpp) · [docs/HOSTING.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/HOSTING.md)

↳ [NEM · P1 · SRV-08 · SRV-P04e · Runtime-Failure-Klassifikation und begrenzte Management-Hooks integrieren](../tasks/SRV.md#nem-9edfc2fb)
SRV-T16/T25/T27/T28: Fehlerklassifikation, kontrollierte Recovery und keine unautorisierten Zustandsänderungen.

---

### SRV-09 · Linux Deployment

**Ziel:** Eigenständiges versioniertes Server Release ohne IDE/Checkout.

**Gate:** Clean-install Test, Supervisor, Ressourcen- und Berechtigungsprofil sowie Rollback.

- **SRV-09 · neue Aufgaben im angezeigten Scope (0/3, Momentaufnahme)** · 0 %

**NEM · P1 · SRV-09 · SRV-P05d · Eigenständiges Linux-x86-64 Release Package und Clean-Install-Test herstellen** · **Offen**

Linux-Clang Headless Debug CI besteht, aber kein eigenständiges server-linux-release Preset/Release-Installationsgate nachgewiesen. Headless Release enthält nur erforderliche CPU-Libraries, Gameplay-Daten und Lizenzen. AST Closure verwenden.

- **1** · Server-only Release Preset auf vorhandenen CMake-Optionen aufbauen; exakte Engine-/Game- und Third-Party Pins prüfen.
- **2** · Binary, Manifest, server config, Gameplay Closure, Lizenzen und separat archivierte Debug Symbols paketieren.
- **3** · Tatsächliche Linker-/Laufzeitabhängigkeiten und Binary Size dokumentieren; keine Vulkan/SDL/UI-Pflicht.
- **4** · Paket in sauberer Linux-Umgebung ohne Checkout/IDE installieren und alle unterstützten Maps starten.
- **5** · Hosted 1v1/6v6, fehlendes Asset, unzulässiges Profil, Versionsmismatch und Windows Consumer prüfen.

**Abnahme:** SRV-T19/T20/T21: installierbares Package startet und spielt vollständigen Match außerhalb des Build Trees; keine ungeprüfte Repin-/Release-Freigabe.

**Abhängigkeiten:** ENG · P1 · SRV-05 · Engine Target-Abhängigkeiten und Server-only Build-Grenzen schneiden; NEM · P0 · SRV-06 · Expliziten Server Package Root und Gameplay-Manifest-Consumer anbinden; NEM · P1 · SRV-05 · Gameplay Eye Geometry von Camera Presentation isolieren

**Quelle:** [CMakeLists.txt](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/CMakeLists.txt) · [CMakePresets.json](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/CMakePresets.json) · [cmake/FacilityMatch.cmake](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/cmake/FacilityMatch.cmake) · [cmake/StageRuntimeData.cmake](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/cmake/StageRuntimeData.cmake) · [.github/workflows/ci.yml](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/.github/workflows/ci.yml) · [docs/HOSTING.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/HOSTING.md)

↳ [NEM · P1 · SRV-09 · SRV-P05d · Eigenständiges Linux-x86-64 Release Package und Clean-Install-Test herstellen](../tasks/SRV.md#nem-5668f6c4)
SRV-T19/T20/T21: installierbares Package startet und spielt vollständigen Match außerhalb des Build Trees; keine ungeprüfte Repin-/Release-Freigabe.

**NEM · P1 · SRV-09 · SRV-P05e · systemd Host Supervisor, Berechtigungs- und Shutdown-Profil pilotieren** · **Offen**

Heute manuelle Prozesse pro Port; kein nachgewiesener Supervisor. Erst lokalen/privaten Linux-Testdienst betreiben, keine öffentliche Freigabe ohne geschützten NET-Transport und Management-Vertrag.

- **1** · Nicht privilegierten Service User und expliziten Package Root/WorkingDirectory konfigurieren.
- **2** · Readiness und Simulation Watchdog an tatsächlichen Runtime Progress koppeln, Restart-Policy und Stop Deadline definieren.
- **3** · CPU/Memory/IO-Ressourcenprofil, getrennte Logs und persistente Result Outbox berücksichtigen.
- **4** · Start, Bind Failure, Drain, SIGTERM, unerwarteten Exit und kontrollierten Ersatz testen.
- **5** · Runbook mit Installation/Status/Stop/Rollback, keine Secrets in Repository oder Logs.

**Abnahme:** SRV-T15/T16/T19/T25: wiederholbares privates Testdeployment mit kontrolliertem Exit; kein öffentlicher Host ohne zusätzliche Gates.

**Abhängigkeiten:** NEM · P1 · SRV-09 · Eigenständiges Linux-x86-64 Release Package und Clean-Install-Test herstellen; ENG · P0 · SRV-08 · Server Health, Readiness und Simulation Liveness definieren; ENG · P0 · SRV-08 · Stop-Token, Drain und RAII-Shutdown-Vertrag implementieren; NEM · P1 · SRV-08 · Runtime-Failure-Klassifikation und begrenzte Management-Hooks integrieren

**Quelle:** [docs/HOSTING.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/HOSTING.md) · [game/src/net/FacilityMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatch.cpp) · [game/src/net/MatchCommandLine.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchCommandLine.cpp)

↳ [NEM · P1 · SRV-09 · SRV-P05e · systemd Host Supervisor, Berechtigungs- und Shutdown-Profil pilotieren](../tasks/SRV.md#nem-1ee53831)
SRV-T15/T16/T19/T25: wiederholbares privates Testdeployment mit kontrolliertem Exit; kein öffentlicher Host ohne zusätzliche Gates.

**NEM · P2 · SRV-09 · SRV-P05f · OCI Container und versionierte Release-/Rollback-Runbooks evaluieren** · **Offen**

Container ist eine Deployment-Option nach funktionierendem eigenständigem Release, kein Ersatz für Headless-/Simulation-Gates. Keine vorhandene Container-Installation behaupten.

- **1** · Immutable minimal runtime image aus validiertem Server Package erstellen; Build Tools/Authoring Assets ausschließen.
- **2** · Non-root, externe Config, Ressourcenlimits und persistente Result Outbox definieren.
- **3** · Readiness, Health, Stop/Drain und graceful termination mit realem Host testen.
- **4** · Canary und Rollback auf vorher validierten Build/Manifest durchführen; aktive Matches nicht live austauschen.
- **5** · Image digest, Dependencies, Lizenz-/SBOM-Inventar, Startzeit und Ressourcenvergleich dokumentieren.

**Abnahme:** SRV-T19/T25/T28: reproduzierbarer Container-Kandidat und unabhängiger Paketpfad; nur nach gemessenem Nutzen freigeben.

**Abhängigkeiten:** NEM · P1 · SRV-09 · Eigenständiges Linux-x86-64 Release Package und Clean-Install-Test herstellen; NEM · P1 · SRV-09 · systemd Host Supervisor, Berechtigungs- und Shutdown-Profil pilotieren; NEM · P1 · SRV-07 · CPU Scheduling und Multi-Process Capacity Benchmark durchführen

**Quelle:** [CMakePresets.json](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/CMakePresets.json) · [cmake/FacilityMatch.cmake](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/cmake/FacilityMatch.cmake) · [docs/HOSTING.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/HOSTING.md)

↳ [NEM · P2 · SRV-09 · SRV-P05f · OCI Container und versionierte Release-/Rollback-Runbooks evaluieren](../tasks/SRV.md#nem-ded0b173)
SRV-T19/T25/T28: reproduzierbarer Container-Kandidat und unabhängiger Paketpfad; nur nach gemessenem Nutzen freigeben.

---

### SRV-10 · Fleet & Online Infrastructure

**Ziel:** Spätere Allocation und Regionen als getrennte Control Plane evaluieren.

**Gate:** Einzelhost- und 1v1/6v6-Gates zuerst; keine vorzeitigen Online-Service-Zusagen.

- **SRV-10 · neue Aufgaben im angezeigten Scope (0/2, Momentaufnahme)** · 0 %

**NEM · P2 · SRV-10 · SRV-P10b · Fleet Controller, Ready Reserve und Rolling Update als Pilot evaluieren** · **Offen**

Manuelle Prozesse/systemd zuerst. Agones/Kubernetes als späterer Kandidat, erst nach gemessener Lastgrenze und verifiziertem Lifecycle; keine Clusterinstallation im Audit.

- **1** · Host Controller über vorhandene Health/Drain/Allocation-Schnittstellen anbinden.
- **2** · Cold Start und Ready Reserve aus realen Allocation-/Startup-Zeiten ableiten.
- **3** · Neue Version auf Canary, neue Allocations umleiten, alte aktive Matches drainen.
- **4** · Agones Fleet/Allocation/Autoscaling als Research vergleichen; keine eigenen konkurrierenden Orchestratoren entwickeln.
- **5** · Versioned Rollout, Rollback, Node-/Process-Failure und fehlende Kapazität im Testpool prüfen.

**Abnahme:** SRV-T25/T26: Pilot erhält laufende Matches bei normalen Updates und vermeidet Überbuchung; Entscheidung über größere Fleet offen.

**Abhängigkeiten:** ENG · P2 · SRV-10 · Server Instance Inventory und Allocation Lifecycle entwerfen; NEM · P1 · SRV-09 · systemd Host Supervisor, Berechtigungs- und Shutdown-Profil pilotieren; NEM · P2 · SRV-09 · OCI Container und versionierte Release-/Rollback-Runbooks evaluieren; NEM · P1 · SRV-08 · Runtime-Failure-Klassifikation und begrenzte Management-Hooks integrieren

**Quelle:** [docs/HOSTING.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/HOSTING.md) · [docs/recovery/ROADMAP.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/ROADMAP.md) · [game/src/net/FacilityMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatch.cpp)

↳ [NEM · P2 · SRV-10 · SRV-P10b · Fleet Controller, Ready Reserve und Rolling Update als Pilot evaluieren](../tasks/SRV.md#nem-adf68b53)
SRV-T25/T26: Pilot erhält laufende Matches bei normalen Updates und vermeidet Überbuchung; Entscheidung über größere Fleet offen.

**NEM · P2 · SRV-10 · SRV-P10c · Regionale QoS- und Matchmaking-/Online-Service-Verträge spezifizieren** · **Offen**

Recovery Roadmap verschiebt Matchmaking, Accounts und Progression ausdrücklich hinter verifizierten Zweispieler-Match. Daher Research/Entscheidung, keine Feature-Zusage. Single-region Playtest vor mehreren Regionen.

- **1** · Identity/Party/Queue/Allocation/Session Ticket/Result Service als getrennte spätere Control-Plane-Verträge dokumentieren.
- **2** · QoS Messplan mit RTT, Jitter, Loss, Gruppenausreißern und verfügbarer Region-Kapazität erstellen.
- **3** · Skill/Party/Queue Age/Mode/Build Kriterien als Owner-Entscheidungen, keine Ranked-Policy erfinden.
- **4** · Messbare Cold Start-, Ready Reserve- und Betriebs-/Kostenparameter aus Capacity Tests verwenden.
- **5** · Minimalen Single-region Allocation Pilot gegen Multi-region-Kandidaten vergleichen und Freigabe dokumentieren.

**Abnahme:** Entscheidungsnachweis nach SRV-12/NET-Gates; kein vorgezogener Account-/Progression-/Matchmaking-Build.

**Abhängigkeiten:** ENG · P2 · SRV-10 · Server Instance Inventory und Allocation Lifecycle entwerfen; NEM · P0 · Facility mit zwei echten Clients manuell abnehmen; NEM · P2 · 6v6 und weitere Modi entscheiden; NEM · P0 · SRV-12 · Server Production Readiness, Capacity/Soak/Recovery und Owner-Gates abnehmen

**Quelle:** [docs/recovery/ROADMAP.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/ROADMAP.md) · [docs/HOSTING.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/HOSTING.md) · [game/include/nemisis/net/MatchRules.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/net/MatchRules.hpp)

↳ [NEM · P2 · SRV-10 · SRV-P10c · Regionale QoS- und Matchmaking-/Online-Service-Verträge spezifizieren](../tasks/SRV.md#nem-740361ba)
Entscheidungsnachweis nach SRV-12/NET-Gates; kein vorgezogener Account-/Progression-/Matchmaking-Build.

---

### SRV-11 · Server Laboratory

**Ziel:** Vorhandene Headless Probes und Studio Diagnostics als gemeinsame Tests nutzen.

**Gate:** Reproduzierbare Workloads, Replay und korrelierte Trace-Exporte.

- **SRV-11 · neue Aufgaben im angezeigten Scope (0/1, Momentaufnahme)** · 0 %

**NEM · P1 · SRV-11 · SRV-P09a · Bestehende Headless Probes zu Server Load Harness erweitern** · **Offen**

PrivateMatch nutzt gemeinsame advanceMatch; Navigation 1,25 m Grid und vier Distance Fields. Externe Probes nutzen echte UDP und Prediction; Profile-/Combat-Bots existieren. Nicht die KI selbst neu bauen. Grid-Dimensionen/Multiplikation bei großen Maps begrenzen.

- **1** · In-process, externe Headless, grafische und getrennte WAN-Workloads explizit unterscheiden.
- **2** · Idle/Locomotion/Advanced Movement/Dense Collision/Active Match/Dynamic World/Churn/Soak Profile definieren.
- **3** · Vorhandene Probes und NET Impairment Relay mit Seed/Duration/Map/Rate wiederverwenden.
- **4** · Private Navigation bounds/checked width*height und gesamtes Grid-/Distance-Field-Budget vor Allokation testen.
- **5** · Process Launcher, Result Consensus, CPU/RSS/Deadline-Export und bounded cleanup implementieren.

**Abnahme:** SRV-T21–24: reproduzierbare echte Workload-Klassen, Negativtests für Grid/Process Failure, keine Vermischung von Client-/Server-CPU.

**Abhängigkeiten:** NEM · P0 · SRV-00 · Server-Ressourcenbaseline und System-Slices erfassen; NEM · P0 · NET-11 · NET-P10a · Bestehenden UDP-Impairment-Relay für reproduzierbare Profile ausbauen; ENG · P1 · PHY-10 · PHY-P10a · Cooked Collision Shapes laden und World/Server anbinden

**Quelle:** [game/src/net/FacilityMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatch.cpp) · [game/src/net/PrivateMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/PrivateMatch.cpp) · [game/src/net/LoreProfile.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/LoreProfile.cpp) · [tests/hosted_match.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/hosted_match.py) · [tools/match_test_network.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/match_test_network.py)

↳ [NEM · P1 · SRV-11 · SRV-P09a · Bestehende Headless Probes zu Server Load Harness erweitern](../tasks/SRV.md#nem-8627b62d)
SRV-T21–24: reproduzierbare echte Workload-Klassen, Negativtests für Grid/Process Failure, keine Vermischung von Client-/Server-CPU.

---

### SRV-12 · Production Acceptance

**Ziel:** Echte Release-, WAN-, Capacity-, Recovery- und Soak-Nachweise zusammenführen.

**Gate:** Gates mit exakten Revisionen, Lastprofilen, gemessenen Grenzen und Owner-Abnahme.

- **SRV-12 · neue Aufgaben im angezeigten Scope (0/1, Momentaufnahme)** · 0 %

**NEM · P0 · SRV-12 · SRV-P01c · Server Production Readiness, Capacity/Soak/Recovery und Owner-Gates abnehmen** · **Offen**

NET-P10d bleibt kanonische Match/WAN/Fairness-Abnahme; SRV ergänzt betriebliche Kapazität, Release, Shutdown, Result Outbox, Supervisor und mehrstündige Last. Erste Zielwerte sind Planung, nicht heutige SLO-Messung.

- **1** · G1–G8 inklusive bestehendem 1v1-Gate, danach autorisiertem 6v6 auf unterstützten Maps; NET WAN/Security/Fairness verlinken.
- **2** · Referenzhardware, getrennte Clients, 10min/1h/4h/24h Soak und 1/2/4/8 Match-Prozesse stufenweise prüfen.
- **3** · SRV-T01–28 mit realen Logs, Budget/Queue/Memory/Results, CPU Stall, Dienstfehler, Stop/Crash, Rollback und Reconnect.
- **4** · 60 Hz zunächst P99 ≤8 ms, Start Lateness P99 ≤1 ms, Deadline Miss <0,1% als vorgeschlagene Engineering Gates evaluieren.
- **5** · Sichere Kapazität und Betriebsreserve, Rollback Runbook, bekannte Risiken und separate Owner-Freigabe dokumentieren.

**Abnahme:** G6–G8: gemessene Betriebsstabilität und bestätigte Result Integrity; keine ungeplanten Abbrüche oder unbounded Leaks im definierten Soak; Fleet erst danach.

**Abhängigkeiten:** ENG · P0 · SRV-12 · Server Runtime-, Scheduler- und unabhängige SDK-/Package-Gates abnehmen; NEM · P1 · SRV-07 · CPU Scheduling und Multi-Process Capacity Benchmark durchführen; NEM · P1 · SRV-09 · systemd Host Supervisor, Berechtigungs- und Shutdown-Profil pilotieren; NEM · P1 · SRV-08 · Runtime-Failure-Klassifikation und begrenzte Management-Hooks integrieren; NEM · P0 · SRV-04 · Playing Disconnect und Reconnect als Match-Policy integrieren; ENG · P1 · SRV-04 · Bounded Result Outbox und idempotente Übergabe vorbereiten; NEM · P1 · SRV-11 · Bestehende Headless Probes zu Server Load Harness erweitern; STU · P1 · SRV-11 · Server Inspector und Local Host Launcher in Diagnostics integrieren; NEM · P0 · NET-12 · NET-P10d · Match/WAN/Fairness- und Langzeit-Abnahme durchführen; NEM · P0 · Reproduzierbaren vollständigen Match-Test erstellen/prüfen; NEM · P0 · Facility mit zwei echten Clients manuell abnehmen; NEM · P2 · 6v6 und weitere Modi entscheiden

**Quelle:** [game/src/net/FacilityMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatch.cpp) · [tests/hosted_match.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/hosted_match.py) · [docs/recovery/PROGRESS.md#L1447-L1472](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/PROGRESS.md#L1447-L1472) · [docs/recovery/ROADMAP.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/ROADMAP.md) · [.github/workflows/ci.yml](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/.github/workflows/ci.yml)

↳ [NEM · P0 · SRV-12 · SRV-P01c · Server Production Readiness, Capacity/Soak/Recovery und Owner-Gates abnehmen](../tasks/SRV.md#nem-c9fdbf0f)
G6–G8: gemessene Betriebsstabilität und bestätigte Result Integrity; keine ungeplanten Abbrüche oder unbounded Leaks im definierten Soak; Fleet erst danach.

---

### 🏁 Release Gates (vorgeschlagen, neue Abnahme offen)

- [ ] G1 · Exact Revision: Engine/Game/Consumer-Pin, Build/Dependencies und Gameplay Manifest
- [ ] G2 · Simulation Contracts: PHY/MOV/NET/AST, gemeinsame Replay-Parität
- [ ] G3 · Hosted Match: externe Clients, vollständiger 1v1/6v6 Result Consensus
- [ ] G4 · Independent Package: clean Linux Release, echte Link-/Runtime-Abhängigkeiten
- [ ] G5 · Failure Recovery: Lobby/Disconnect/Shutdown/Result/Restart
- [ ] G6 · Performance: isolierte Referenzhardware, CPU/RSS/Tick/Scheduler und Capacity
- [ ] G7 · WAN Acceptance: unabhängige Maschinen, reale und reproduzierbare Bedingungen
- [ ] G8 · Production Review: Security, Betrieb, Gameplay-Fairness und Owner-Freigabe

**Benchmark-Matrix:** 2/4/12 Spieler (unterstützter Roster), 60/90/120/128 Hz (getrennt, 60 Baseline), 1/2/4/8 parallele Prozesse, Dev Range/Outer Facility/Helion/Nysa, Greybox bis komplexe gekochte Collision, NET Condition Matrix, 10min/1h/4h/24h, lokale Entwicklung/Dedicated VM/Bare Metal, Linux/Windows Release, CPU Stall/Dienst-/Prozessfehler. Nicht jede Kombination in PR-CI: Unit/Determinism/Process Integration schnell; Hardware-/WAN-/Soak-/Deployment-Gates separat. `hosted_match.py` prüft sechs Runden inklusive 12 Spieler, Ready withholding, kontrollierte Loss/Delay, negative CLI, fehlende Map und Layout Mismatch. `over_budget` wird dort auf gültige Zählergrenzen geprüft, nicht auf Production-SLO. Bestehende Tests erhalten; keine erfolgreichen funktionalen Checks in Performance- oder Owner-Nachweise umdeuten.

| Metrik | Vorgeschlagener 60-Hz-Gate-Kandidat |
| --- | --- |
| Gesamt-Tick-Work P99 | ≤8 ms |
| Start Lateness P99 | ≤1 ms |
| Deadline-Miss-Rate | <0,1 % |
| Unbehandelte Rebases | 0 |
| Ungeplante Abbrüche im definierten Soak | 0 |
| Verlorene finalisierte Results | 0 |
| Unbounded Queue-/Memory-Wachstum | 0 |

Diese Ziele sind nicht gemessen; konkrete Hardware, Map, Workload, Failure Conditions, Measurement Window und zulässige Betriebsreserve festlegen. 120/128 Hz erst nach neu gemessenen Gates. Keine ungeprüfte öffentliche Deployment-Freigabe. Vorhandenes NET-P10d Match/WAN/Fairness Gate und manuelle 1v1-Abnahme bleiben kanonisch; SRV fügt betriebliche Nachweise hinzu.

### 🔗 Gemeinsame Arbeitspakete (bereits vorhanden)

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

**SRV Keywords:** `dedicated-server` · `SRV` · `fixed-tick` · `headless` · `match-lifecycle` · `deployment` · `QA`

---

<a name="kapitel-13"></a>

## 🧭 ANM · Advanced Animation & Rigging Roadmap · 06.12.2026

> **🦴 Bereich 07 · Advanced Animation & Rigging**
>
> Stand 06.12.2026 · Native Skeleton/Clip Runtime, Ozz optional, gemeinsame Project FPS Pose, Hand-IK, Compute Skinning und Studio Preview sind vorhanden. Ziel: allgemeine datengetriebene Rig-/Graph-/Pose-Verträge. Alle neuen ANM-Aufgaben offen. Keine visuelle oder Hardware-Produktionsfreigabe.

- **ANM-00 · Baseline & Diagnostics** · Aktuelle Pose-, Asset- und Performance-Nachweise
- **ANM-01 · Correctness Foundation** · Transformräume, Curves und transaktionale Pose-Auswertung
- **ANM-02 · Skeleton & Rig Assets** · Stable IDs, Mapping, Joint Roles und Constraint-Profile
- **ANM-03 · Sampling & Shared Resources** · Shared immutable Assets und Native/Ozz-Adoption
- **ANM-04 · Animation Graph** · States, Layers, Interruptions, Sync Groups und Events
- **ANM-05 · Advanced Locomotion** · Directional Blend Spaces und vollständige Traversal-Coverage
- **ANM-06 · First-Person Rigging** · Gemeinsame Body-/Arms-Pose, Camera, Hand-IK
- **ANM-07 · Equipment Animation** · Attachments, Grip Profiles, Finger und Action Timeline
- **ANM-08 · Skinning & Performance** · LOD, Pose Scheduling, GPU-Consumer und Scratch
- **ANM-09 · Gameplay & Network Pose** · Headless Pose und gemeinsame NET-Zeitbasis
- **ANM-10 · Studio Animation Tools** · Rig Designer, Timeline, Retargeting, Graph
- **ANM-11 · Advanced Technology R&D** · Warping, Inertialization, Motion Matching
- **ANM-12 · Production Acceptance** · Technische, visuelle, Hardware- und Consumer-Gates

- **ANM neue eigene Tasks (0/15, Status-Momentaufnahme)** · 0 %

### 🧩 Zehn übergeordnete Agent-Packages

**ANM-P01 — Pose Correctness & Failure Recovery**

Transform, curves, transactional runtime und Game sample abort zuerst.

- **ANM-00 · First-/Third-Person Asset- und Contact-Baseline sichern** · NEM · P0
- **ANM-01 · Skinning Transformräume und Normal-/Tangent-Vertrag absichern** · ENG · P0
- **ANM-01 · Cubic-Spline-Treue und segmentbezogene Clip Validation herstellen** · ENG · P0
- **ANM-01 · Native Pose-Auswertung transaktional und revisionssicher machen** · ENG · P0
- **ANM-01 · SamplePending-Lifecycle und Remote Failure Recovery korrigieren** · NEM · P0
- **ANM-12 · Animation-/Rigging-Contract und SDK-/GPU-Acceptance abnehmen** · ENG · P0

**ANM-P02 — Interruptible Transitions**

Aktive Fades sauber unterbrechen und Zeit/Events vereinheitlichen.

- **ANM-04 · Interruptible Crossfade vom aktuellen Pose-Zustand entwickeln** · ENG · P0
- **ANM-04 · Logische Character Animation und tatsächliche Clip-Zeit zusammenführen** · NEM · P0

**ANM-P03 — Rig Profile Foundation**

Semantische Mapping-/Palette-/Asset-Definitionen, zwei reale Rig-Varianten.

- **ANM-02 · Versioniertes Skeleton-/RigDefinition-Schema und semantische IDs definieren** · ENG · P0
- **ANM-02 · Pose Hierarchy von Deformation Palette und Skin Mapping trennen** · ENG · P1
- **ANM-02 · A1- und Project-Rig-spezifische Daten in Rig Profiles migrieren** · NEM · P0

**ANM-P04 — Shared Clip Assets & Ozz Adoption**

Messbare Native/Ozz-Parität, shared leases, AST Cooker.

- **ANM-00 · Animation Asset-, Pose- und Backend-Baseline erfassen** · ENG · P0
- **ANM-03 · Immutable AnimationAsset und per-Actor Sampling/Pose State implementieren** · ENG · P1
- **ANM-03 · Native/Ozz-Sampling-Fassade und Qualitätsbenchmark integrieren** · ENG · P1
- **ANM-03 · Bestehende Character-Cooker an AST Animation-Cook-Vertrag anbinden** · NEM · P1

**ANM-P05 — Locomotion Blend Spaces & Sync**

Typisierte Graphs/Layers/Sync und echte authored Movement Coverage.

- **ANM-04 · Typisierten Animation Graph mit State Machine und Pose Cache entwickeln** · ENG · P1
- **ANM-04 · Override/Additive Layers, Sync Groups und Joint Masks kompilieren** · ENG · P1
- **ANM-05 · Explizite Animation Clip Semantics und fehlende Traversal Assets inventarisieren** · NEM · P1
- **ANM-05 · 1D/2D Locomotion Blend Spaces und Phase-Sync entwickeln** · ENG · P1
- **ANM-05 · Nemisis Locomotion-/Traversal-Pose-Policy an Movement States anbinden** · NEM · P1

**ANM-P06 — First-Person Constraints**

General Limb/IK, shared FPS pose, feet/contacts, tatsächliche Visual Acceptance.

- **ANM-06 · Generischen Limb-/Aim-Constraint-Vertrag auf bestehender IK aufbauen** · ENG · P0
- **ANM-06 · Project-/A1-Hand-Constraints auf gemeinsamen Rig-Vertrag migrieren** · NEM · P0
- **ANM-06 · Gemeinsame Body-/Arms-/Eye-/Equipment Pose Publication konsolidieren** · NEM · P0
- **ANM-06 · Foot Contact, Pelvis Compensation und Support-relative IK entwickeln** · ENG · P1
- **ANM-12 · Nemisis First-/Third-Person und 6v6 Animation Production Acceptance** · NEM · P0

**ANM-P07 — Grip-/Equipment-Asset-Integration**

Gemeinsame mount/contact profiles, action/pose library.

- **ANM-07 · GripProfile zu versioniertem Attachment-/Constraint-Asset erweitern** · ENG · P1
- **ANM-07 · Nemisis Equipment-Presentation auf gemeinsame Grip-/Socket-Verträge umstellen** · NEM · P1
- **ANM-07 · Pose Library und gemeinsame Equipment Action Timeline integrieren** · NEM · P1

**ANM-P08 — GPU Skinning & Animation LOD**

RND-Consumer, scratch, budget scheduler und Jobs.

- **ANM-08 · Skinned PoseRevision, Palette Mapping und GPU-Fallback-Consumer härten** · ENG · P1
- **ANM-08 · Pose Scratch, vorbereitete Indices und Dirty Subtree Evaluation benchmarken** · ENG · P1
- **ANM-08 · Animation LOD und budgetierten Actor-Scheduler definieren** · ENG · P1
- **ANM-08 · Actor-basierte Animation Jobs an gemeinsamen Core-Scheduler anbinden** · ENG · P1
- **ANM-08 · Local/Remote Animation Budgets und GPU-/CPU-Fallbacks im Game messen** · NEM · P1

**ANM-P09 — Gameplay Pose & Network Timeline**

Canonical headless sampler und bestehende NET-197/208 Consumer.

- **ANM-09 · Reduzierten Headless Gameplay-Pose-Compiler und Sampler bereitstellen** · ENG · P1
- **ANM-09 · ANM Consumer der gemeinsamen NET Presentation Timeline implementieren** · NEM · P1
- **ANM-09 · Gameplay Pose in NET Hitbox-/SRV-Consumer anbinden** · NEM · P1

**ANM-P10 — Studio Authoring & Advanced R&D**

Bestehende Workspaces erweitern; Retarget/Graph; Warping/Motion Matching nur Pilot.

- **ANM-10 · Character Rig Designer mit semantischen Joints und Constraints erweitern** · STU · P1
- **ANM-10 · Persistente Pose Library, Clip Timeline und Sync-/Event-Marker authoren** · STU · P1
- **ANM-10 · Offline Retargeting Map und Reference-Pose-Transfer entwickeln** · ENG · P1
- **ANM-10 · Animation Graph, Blend Space und Retarget Preview in bestehenden Views integrieren** · STU · P1
- **ANM-10 · Gemeinsame Pose-, Skinning- und IK-Diagnostics im Character Workspace** · STU · P1
- **ANM-11 · Stride-/Orientation-/Motion-Warping und Inertialization als bounded Pilot prüfen** · ENG · P2
- **ANM-11 · Motion Matching und weitere Rig-Technologien als getrennte Research-Kandidaten evaluieren** · ENG · P2
- **ANM-12 · Studio-to-Game Rig-/Animation-Authoring-Acceptance durchführen** · STU · P1

---

### ANM-00 · Baseline & Diagnostics

**Ziel:** Aktuelle Pose-, Asset- und Performance-Nachweise.

**Gate:** Exakte Pins, reale Rigs, reproduzierbare Native/Ozz/GPU-Traces.

- **Neue eigene ANM-00 Tasks (0/1, Momentaufnahme)** · 0 %

**NEM · P0 · ANM-00 · ANM-P01a · First-/Third-Person Asset- und Contact-Baseline sichern** · **Offen**

Historische FPS-Subsets, Hand-IK und Pose-Cadence existieren. Nicht jede aktuelle Waffe/Ability oder Renderpose ist visuell abgenommen; vorhandene FP26-/Draft-Gates behalten.

- **1** · Tatsächliche A1-/Project-Rigs und cooked Varianten mit Source-/Cook-Hash inventarisieren.
- **2** · State→Clip→Fallback Coverage für lokale und Observer-Pfade erfassen; fehlende authored Clips explizit markieren.
- **3** · Residual mm/deg, Iterationen, Invalid/Unreachable, Pose-/Skin-/Upload-Counts und stale pose age erfassen.
- **4** · Bestehende native Wallrun-/Observer-Landing-Szenarien und Grip-Evidenz wiederverwenden; keine neue Freigabe erfinden.
- **5** · 1v1/6v6 Release-Replay mit fixierter Map, Timing, Hardware und Candidate-Pin vorbereiten.

**Abnahme:** ANM-T16/T18/T24; konkrete Ausgangstraces und visuelle Review-Matrix, historische Messungen getrennt.

**Abhängigkeiten:** NEM · P0 · MOV-00 · MOV-P01 · Movement-/Input-/Camera-Baseline mit echten Tick-Traces erfassen; ENG · P0 · ANM-00 · Animation Asset-, Pose- und Backend-Baseline erfassen

**Quellen:** [game/src/player/PlayerSkeletalAnimator.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSkeletalAnimator.cpp) · [game/src/player/PlayerAnimation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerAnimation.cpp) · [game/src/GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp) · [game/src/net/GameAppMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp) · [docs/recovery/PHASE5_M4_ARMED_IDLE.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/PHASE5_M4_ARMED_IDLE.md) · [docs/recovery/FIRST_PERSON_RECOVERY.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/FIRST_PERSON_RECOVERY.md) · [docs/recovery/PROGRESS.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/PROGRESS.md)

↳ [NEM · P0 · ANM-00 · ANM-P01a · First-/Third-Person Asset- und Contact-Baseline sichern](../tasks/ANM.md#nem-3facc224)
ANM-T16/T18/T24; konkrete Ausgangstraces und visuelle Review-Matrix, historische Messungen getrennt.

---

### ANM-01 · Correctness Foundation

**Ziel:** Transformräume, Curves und transaktionale Pose-Auswertung.

**Gate:** Analytische Fixtures und kontrollierte Recovery.

- **Neue eigene ANM-01 Tasks (0/1, Momentaufnahme)** · 0 %

**NEM · P0 · ANM-01 · ANM-P01e · SamplePending-Lifecycle und Remote Failure Recovery korrigieren** · **Offen**

samplePose setzt samplePending_; Remote kann nach erfolgreichem Sample vor skinPose wegen fehlender Sockets/Grips zurückkehren. Folge-Sampling kann blockieren. Body/Arms/Equipment benötigen gemeinsame Revision.

- **1** · Repro: erfolgreiches Sample, fehlender Socket/Contact, nächster gültiger Sample-Aufruf.
- **2** · RAII-Scope oder expliziten abortSample-Vertrag einführen; jeden Return-/Exception-Pfad abdecken.
- **3** · Letzte gültige Pose und Equipment-Revision getrennt von Candidate halten; kein gemischter Commit.
- **4** · Companion- oder GPU-Fallback-Fehler sowie Local/Remote/Respawn/Map-Wechsel testen.
- **5** · Fehler mit Actor, Asset, Pose Revision und Phase protokollieren; begrenzte Diagnostics statt unbeschränkter Fehlerliste.

**Abnahme:** ANM-T18/T20; keine dauerhaft blockierten Samples, konsistente Publication und Wiederaufnahme.

**Abhängigkeiten:** ENG · P0 · ANM-01 · Native Pose-Auswertung transaktional und revisionssicher machen

**Quellen:** [game/src/player/PlayerSkeletalAnimator.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSkeletalAnimator.cpp) · [game/include/nemisis/player/PlayerSkeletalAnimator.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/player/PlayerSkeletalAnimator.hpp) · [game/src/GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp) · [game/src/net/GameAppMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp)

↳ [NEM · P0 · ANM-01 · ANM-P01e · SamplePending-Lifecycle und Remote Failure Recovery korrigieren](../tasks/ANM.md#nem-6711b053)
ANM-T18/T20; keine dauerhaft blockierten Samples, konsistente Publication und Wiederaufnahme.

**Projektübergreifende Consumer / Foundation:**

↳ [ENG · P0 · ANM-01 · ANM-P01b · Skinning Transformräume und Normal-/Tangent-Vertrag absichern](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-6e9c8ae3)
Gemeinsamer nativer ANM Task; Umsetzung beim ausgewiesenen Owner.

↳ [ENG · P0 · ANM-01 · ANM-P01d · Native Pose-Auswertung transaktional und revisionssicher machen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-dcb03efd)
Gemeinsamer nativer ANM Task; Umsetzung beim ausgewiesenen Owner.

---

### ANM-02 · Skeleton & Rig Assets

**Ziel:** Stable IDs, Mapping, Joint Roles und Constraint-Profile.

**Gate:** Zwei reale Rig-Varianten ohne neue Solver-Sondernamen.

- **Neue eigene ANM-02 Tasks (0/1, Momentaufnahme)** · 0 %

**NEM · P0 · ANM-02 · ANM-P03c · A1- und Project-Rig-spezifische Daten in Rig Profiles migrieren** · **Offen**

Hardcoded Rigify-Chest-, DEF-finger-, hand- und Vesper-Clip-Namen sowie spezielle Deform Chains; vorhandene authored Korrekturen nicht verwerfen.

- **1** · Alle Namens-/Asset-/Clip-Verzweigungen inventarisieren und nach Semantik/Artistic Policy klassifizieren.
- **2** · A1 und Project Chain-/Socket-/Mask-/Finger-/Chest-Profile aus realen cooked Daten erzeugen.
- **3** · Source-Axes, Anatomie .L/.R, helper TRS und palm orientation beibehalten; keine globalen Axis Hacks.
- **4** · Mechanische Migration mit exakt denselben Posen, Kontaktresiduals und Mesh-Vertices durchführen.
- **5** · Unvollständige RigDefinition als sichtbaren Import-/Runtime-Fehler behandeln; erlaubte Fallbacks dokumentieren.

**Abnahme:** ANM-T15/T16/T17; zwei tatsächliche kompatible Rigs ohne neue spezielle Solver-Namen.

**Abhängigkeiten:** ENG · P0 · ANM-02 · Versioniertes Skeleton-/RigDefinition-Schema und semantische IDs definieren

**Quellen:** [game/src/player/PlayerSkeletalAnimator.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSkeletalAnimator.cpp) · [game/src/player/ProjectHandConstraints.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/ProjectHandConstraints.cpp) · [game/src/player/PlayerHandConstraints.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerHandConstraints.cpp) · [tools/assets/cook_project_rifle_ready.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/assets/cook_project_rifle_ready.py) · [tools/assets/author_project_rifle_ready.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/assets/author_project_rifle_ready.py) · [docs/recovery/PHASE5_M4_ARMED_IDLE.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/PHASE5_M4_ARMED_IDLE.md)

↳ [NEM · P0 · ANM-02 · ANM-P03c · A1- und Project-Rig-spezifische Daten in Rig Profiles migrieren](../tasks/ANM.md#nem-d7abcfcd)
ANM-T15/T16/T17; zwei tatsächliche kompatible Rigs ohne neue spezielle Solver-Namen.

**Projektübergreifende Consumer / Foundation:**

↳ [ENG · P0 · ANM-02 · ANM-P03a · Versioniertes Skeleton-/RigDefinition-Schema und semantische IDs definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-baeefb6c)
Gemeinsamer nativer ANM Task; Umsetzung beim ausgewiesenen Owner.

---

### ANM-03 · Sampling & Shared Resources

**Ziel:** Shared immutable Assets und Native/Ozz-Adoption.

**Gate:** Gleiche Semantik, messbare Kosten und sichere Revisionen.

- **Neue eigene ANM-03 Tasks (0/1, Momentaufnahme)** · 0 %

**NEM · P1 · ANM-03 · ANM-P04d · Bestehende Character-Cooker an AST Animation-Cook-Vertrag anbinden** · **Offen**

AST-05 Task 96 besitzt bereits Offline-Skeleton/Clip-Cooking. ANM ergänzt tatsächliche FPS-Subset- und authored Ready-Consumer, keine zweite Cooker-Pipeline.

- **1** · Bestehende Source-Hash-, Topologie-, Palette-Closure- und Oracle-Tests erhalten.
- **2** · Versionierte Clip-/Rig-/Pose-Library-Rezepte und deterministische Output-Hashes in AST Build Graph aufnehmen.
- **3** · Source Clips, authored Contact Frames, FPS Body/Arms und Observer aus gemeinsamem Skeleton-Fingerprint ableiten.
- **4** · Native/Ozz cooked Payload und retained native channels nach 96 validieren; kein Runtime-Cook je Actor.
- **5** · Clean recook und source hash drift sowie alte und neue Subsets gegen Original-Geometrie prüfen.

**Abnahme:** ANM-T01/T05/T07/T13/T21; kanonischer AST-Cook liefert validierte Nemisis-Consumer.

**Abhängigkeiten:** ENG · P1 · AST-05 · Skeleton-/Animation-Assets separat cooken und Kompression prüfen; ENG · P0 · AST-04 · Bestehende Cooker in versionierte Rezepte und Build Graph integrieren; ENG · P1 · ANM-02 · Pose Hierarchy von Deformation Palette und Skin Mapping trennen; NEM · P0 · ANM-02 · A1- und Project-Rig-spezifische Daten in Rig Profiles migrieren

**Quellen:** [tools/assets/cook_project_fps_candidate.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/assets/cook_project_fps_candidate.py) · [tools/assets/cook_project_rifle_ready.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/assets/cook_project_rifle_ready.py) · [tools/assets/author_project_rifle_ready.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/assets/author_project_rifle_ready.py) · [docs/recovery/FIRST_PERSON_RECOVERY.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/FIRST_PERSON_RECOVERY.md) · [docs/recovery/PHASE5_M4_ARMED_IDLE.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/PHASE5_M4_ARMED_IDLE.md)

↳ [NEM · P1 · ANM-03 · ANM-P04d · Bestehende Character-Cooker an AST Animation-Cook-Vertrag anbinden](../tasks/ANM.md#nem-2a4882e0)
ANM-T01/T05/T07/T13/T21; kanonischer AST-Cook liefert validierte Nemisis-Consumer.

**Projektübergreifende Consumer / Foundation:**

↳ [ENG · P1 · ANM-03 · ANM-P04b · Immutable AnimationAsset und per-Actor Sampling/Pose State implementieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-298a29e9)
Gemeinsamer nativer ANM Task; Umsetzung beim ausgewiesenen Owner.

↳ [ENG · P1 · ANM-03 · ANM-P04c · Native/Ozz-Sampling-Fassade und Qualitätsbenchmark integrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-339c1330)
Gemeinsamer nativer ANM Task; Umsetzung beim ausgewiesenen Owner.

---

### ANM-04 · Animation Graph

**Ziel:** States, Layers, Interruptions, Sync Groups und Events.

**Gate:** Responsive, kontinuierliche Übergänge und gemeinsame Zeitbasis.

- **Neue eigene ANM-04 Tasks (0/1, Momentaufnahme)** · 0 %

**NEM · P0 · ANM-04 · ANM-P02b · Logische Character Animation und tatsächliche Clip-Zeit zusammenführen** · **Offen**

PlayerAnimation eigene Phase, durations und Events; Animator getrennte Clip Time, speed scaling und wait-on-fade. Mantle Completion derzeit auch bei Mode Exit.

- **1** · Gameplay-Tick, absolute presentation sample time, action progress und authored clip phase explizit zuordnen.
- **2** · Footstep/landing/mantle Events aus MOV-/NET-Identität plus authored markers ableiten; Cancel != Complete.
- **3** · Loop-Marker-Range bei großen dt erfassen, keine verlorenen/doppelten Events im Replay-Test.
- **4** · Transition-Request und aktuelle tatsächlich dargestellte Clip/Phase getrennt diagnostizieren.
- **5** · Catch-up und render-only sampling mit 30–240 FPS und Netzwerk-Replay vergleichen.

**Abnahme:** ANM-T08/T11/T12/T25; gleiche Action-/Pose-Zeit und eindeutige Event-Identität.

**Abhängigkeiten:** ENG · P0 · ANM-04 · Interruptible Crossfade vom aktuellen Pose-Zustand entwickeln; ENG · P1 · ANM-04 · Override/Additive Layers, Sync Groups und Joint Masks kompilieren; ENG · P1 · MOV-09 · Movement Events, Presentation Dedup und Animation-/Audio-Vertrag definieren; NEM · P1 · NET-05 · Autoritative Gameplay Event IDs und Prediction-/Feedback-Dedup integrieren

**Quellen:** [game/src/player/PlayerAnimation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerAnimation.cpp) · [game/src/player/PlayerSkeletalAnimator.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSkeletalAnimator.cpp) · [game/src/GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp) · [game/src/net/GameAppMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp)

↳ [NEM · P0 · ANM-04 · ANM-P02b · Logische Character Animation und tatsächliche Clip-Zeit zusammenführen](../tasks/ANM.md#nem-df47d112)
ANM-T08/T11/T12/T25; gleiche Action-/Pose-Zeit und eindeutige Event-Identität.

**Projektübergreifende Consumer / Foundation:**

↳ [ENG · P0 · ANM-04 · ANM-P02a · Interruptible Crossfade vom aktuellen Pose-Zustand entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-23d9f9cf)
Gemeinsamer nativer ANM Task; Umsetzung beim ausgewiesenen Owner.

↳ [ENG · P1 · ANM-04 · ANM-P05a · Typisierten Animation Graph mit State Machine und Pose Cache entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-7a8e7934)
Gemeinsamer nativer ANM Task; Umsetzung beim ausgewiesenen Owner.

↳ [ENG · P1 · ANM-04 · ANM-P05b · Override/Additive Layers, Sync Groups und Joint Masks kompilieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-432dd483)
Gemeinsamer nativer ANM Task; Umsetzung beim ausgewiesenen Owner.

---

### ANM-05 · Advanced Locomotion

**Ziel:** Directional Blend Spaces und vollständige Traversal-Coverage.

**Gate:** Authoring-Nachweise, Foot Contacts und Movement-Parität.

- **Neue eigene ANM-05 Tasks (0/2, Momentaufnahme)** · 0 %

**NEM · P1 · ANM-05 · ANM-P05c · Explizite Animation Clip Semantics und fehlende Traversal Assets inventarisieren** · **Offen**

selectClip gruppiert Sprint, Slide, Jump, Fall, Wallrun, Mantle auf Ready Run/Run; Crouch auf Stand/Idle. Name-Hints bleiben nur kontrollierte Legacy-Fallbacks.

- **1** · Erforderliche Semantics und Fallback-Policy als Asset Mapping erfassen; Studio zeigt Missing Coverage.
- **2** · Idle/Walk/Run/Sprint/Crouch vorwärts, rückwärts, strafe/diagonal sowie Start/Stop/Turn authoren oder lizenzierte Clips auswählen.
- **3** · Jump Takeoff/Apex/Fall/Land, Slide Enter/Loop/Exit, Wallrun L/R/Detach, Dash, HoloStep, Mantle/Vault abdecken.
- **4** · Bestehende Ready Compositions als Developer-Fallback kennzeichnen; nicht als vollständige authored Coverage ausgeben.
- **5** · Jede Clipgruppe mit Gameplay-State, Contact Markers und visual review akzeptieren.

**Abnahme:** ANM-T10/T11/T12; alle required states explizit gemappt oder bewusst akzeptierter Fallback.

**Abhängigkeiten:** NEM · P0 · ANM-02 · A1- und Project-Rig-spezifische Daten in Rig Profiles migrieren; NEM · P0 · ANM-00 · First-/Third-Person Asset- und Contact-Baseline sichern; ENG · P1 · ANM-04 · Typisierten Animation Graph mit State Machine und Pose Cache entwickeln

**Quellen:** [game/src/player/PlayerSkeletalAnimator.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSkeletalAnimator.cpp) · [game/src/player/PlayerAnimation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerAnimation.cpp) · [docs/recovery/PHASE5_M4_ARMED_IDLE.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/PHASE5_M4_ARMED_IDLE.md) · [docs/recovery/FIRST_PERSON_RECOVERY.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/FIRST_PERSON_RECOVERY.md)

↳ [NEM · P1 · ANM-05 · ANM-P05c · Explizite Animation Clip Semantics und fehlende Traversal Assets inventarisieren](../tasks/ANM.md#nem-06fb8072)
ANM-T10/T11/T12; alle required states explizit gemappt oder bewusst akzeptierter Fallback.

**NEM · P1 · ANM-05 · ANM-P05e · Nemisis Locomotion-/Traversal-Pose-Policy an Movement States anbinden** · **Offen**

Motor besitzt erweiterte Mechaniken; Pose darf nicht Movement/Collision oder Cooldowns bestimmen. MOV-06 besitzt Traversal Curves.

- **1** · Graph Parameters aus bestätigtem support, velocity, stance, ability, wall side und mantle progress ableiten.
- **2** · Locomotion mit Stride/Directional Blending und typisierten Traversal States verbinden.
- **3** · Entry/Loop/Exit und Cancellation von Jump/Slide/Wallrun/Dash/HoloStep/Mantle auf Gameplay-Events abbilden.
- **4** · In-place Locomotion als Baseline, gewünschte Root Motion nur über MOV/PHY und definierte extraction/pose-removal policy.
- **5** · Sprint→Slide→Jump, Wallrun→Jump, Mantle abort und Landing auf realen Lab-Fixtures visuell und numerisch prüfen.

**Abnahme:** ANM-T10–12/T25; schnelle bestätigte Movement-Transitions ohne animierte Gameplay-Verzögerung.

**Abhängigkeiten:** NEM · P1 · ANM-05 · Explizite Animation Clip Semantics und fehlende Traversal Assets inventarisieren; ENG · P1 · ANM-05 · 1D/2D Locomotion Blend Spaces und Phase-Sync entwickeln; NEM · P0 · ANM-04 · Logische Character Animation und tatsächliche Clip-Zeit zusammenführen; NEM · P0 · MOV-02 · MOV-P04 · Support, Locomotion, Stance, Traversal und Ability State entkoppeln; ENG · P1 · MOV-06 · Typisierte Traversal Candidates, Motion Curves und sichere Entry/Exit Contracts entwickeln; NEM · P1 · MOV-06 · Mantle- und Vault-Profile mit Momentum-preserving Exit evaluieren

**Quellen:** [game/src/player/PlayerAnimation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerAnimation.cpp) · [game/src/player/PlayerSkeletalAnimator.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSkeletalAnimator.cpp) · [game/src/GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp) · [game/src/net/GameAppMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp)

↳ [NEM · P1 · ANM-05 · ANM-P05e · Nemisis Locomotion-/Traversal-Pose-Policy an Movement States anbinden](../tasks/ANM.md#nem-94bc8fab)
ANM-T10–12/T25; schnelle bestätigte Movement-Transitions ohne animierte Gameplay-Verzögerung.

**Projektübergreifende Consumer / Foundation:**

↳ [ENG · P1 · ANM-05 · ANM-P05d · 1D/2D Locomotion Blend Spaces und Phase-Sync entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-fc48d878)
Gemeinsamer nativer ANM Task; Umsetzung beim ausgewiesenen Owner.

---

### ANM-06 · First-Person Rigging

**Ziel:** Gemeinsame Body-/Arms-Pose, Camera, Hand-IK.

**Gate:** Gültige Kontakte und visuell abgenommene schnelle Zustandswechsel.

- **Neue eigene ANM-06 Tasks (0/2, Momentaufnahme)** · 0 %

**NEM · P0 · ANM-06 · ANM-P06b · Project-/A1-Hand-Constraints auf gemeinsamen Rig-Vertrag migrieren** · **Offen**

Project Hand Adapter: max 4 passes pro Seite, position 1 mm, orientation 0,5°, best finite pose und invalid rollback. Mehrfachkopien/Hierarchy-Updates sind Profiling-Kandidaten.

- **1** · Bestehende World/Model/Socket Frames, authored elbow plane und fünf Segment-TRS erhalten.
- **2** · Forearm-/cuff-twist, wrist orientation und Palm-Residuals als profilgebundene Constraints migrieren.
- **3** · Gültige A1/Project-Referenzen vor/nach Änderung vergleichen; keine Knochenverlängerung oder weight edits als Fix.
- **4** · Prepared Indices, Scratch und dirty subtrees nur mit identischen Resultaten optimieren.
- **5** · Reachability, pole degeneracy, ADS/Sprint/Slide/Reload/Wallrun-Transitions und beide Handorientierungen testen.

**Abnahme:** ANM-T14–16/T19; numerische Contact Gates und separate visuelle Anatomie-Abnahme.

**Abhängigkeiten:** ENG · P0 · ANM-06 · Generischen Limb-/Aim-Constraint-Vertrag auf bestehender IK aufbauen; NEM · P0 · ANM-02 · A1- und Project-Rig-spezifische Daten in Rig Profiles migrieren; NEM · P0 · ANM-01 · SamplePending-Lifecycle und Remote Failure Recovery korrigieren

**Quellen:** [game/src/player/PlayerHandConstraints.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerHandConstraints.cpp) · [game/src/player/ProjectHandConstraints.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/ProjectHandConstraints.cpp) · [game/src/player/PlayerSkeletalAnimator.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSkeletalAnimator.cpp) · [game/src/GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp) · [game/src/net/GameAppMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp)

↳ [NEM · P0 · ANM-06 · ANM-P06b · Project-/A1-Hand-Constraints auf gemeinsamen Rig-Vertrag migrieren](../tasks/ANM.md#nem-749096b0)
ANM-T14–16/T19; numerische Contact Gates und separate visuelle Anatomie-Abnahme.

**NEM · P0 · ANM-06 · ANM-P06c · Gemeinsame Body-/Arms-/Eye-/Equipment Pose Publication konsolidieren** · **Offen**

Project Body/Arms nutzen gemeinsame Source-Hierarchie und eigene Paletten. Eye Socket und Stance Offset sind vorhanden; andere A1-Pfade besitzen abweichende Presentation. MOV/SRV führen Aim-/Eye-Authority.

- **1** · Eine gültige PoseRevision für Body, Arms, Eye, Equipment, Sockets und Render-Submission definieren.
- **2** · Companion-Mesh Source-/Clip-/IBM-Parität erhalten; keinen zweiten Arm-/Body-Clock einführen.
- **3** · Gameplay Eye/Aim vom kosmetischen socket_fps_eye, Camera Roll und FOV-Effekten trennen.
- **4** · True-FP/isolierte Viewmodel-/Hybrid-Projektion über RND-74 bewerten; shared Root und Clearance sichern.
- **5** · Camera Hitch, Low Ceiling, Crouch, rapid Look und Respawn/Teleport mit bewegter Pose testen.

**Abnahme:** ANM-T18/T20/T24; gemeinsame Revision, keine inkonsistente Eye/Mount/Body Publication.

**Abhängigkeiten:** NEM · P0 · ANM-01 · SamplePending-Lifecycle und Remote Failure Recovery korrigieren; NEM · P0 · ANM-02 · A1- und Project-Rig-spezifische Daten in Rig Profiles migrieren; NEM · P0 · MOV-08 · MOV-P09a · Predicted Aim und High-frequency Presentation Look trennen; NEM · P1 · MOV-08 · MOV-P09b · Collision-aware Camera Travel und visuelle Reconciliation verbessern; NEM · P1 · SRV-05 · SRV-P05b · Gameplay Eye Geometry von Camera Presentation isolieren

**Quellen:** [game/src/player/PlayerSkeletalAnimator.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSkeletalAnimator.cpp) · [game/src/GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp) · [game/src/player/PlayerFirstPersonRig.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerFirstPersonRig.cpp) · [game/src/dev/DevRangeRenderScene.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/dev/DevRangeRenderScene.cpp) · [docs/recovery/PHASE5_M4_ARMED_IDLE.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/PHASE5_M4_ARMED_IDLE.md) · [tools/assets/cook_project_fps_candidate.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/assets/cook_project_fps_candidate.py)

↳ [NEM · P0 · ANM-06 · ANM-P06c · Gemeinsame Body-/Arms-/Eye-/Equipment Pose Publication konsolidieren](../tasks/ANM.md#nem-99a2caad)
ANM-T18/T20/T24; gemeinsame Revision, keine inkonsistente Eye/Mount/Body Publication.

**Projektübergreifende Consumer / Foundation:**

↳ [ENG · P0 · ANM-06 · ANM-P06a · Generischen Limb-/Aim-Constraint-Vertrag auf bestehender IK aufbauen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-78637942)
Gemeinsamer nativer ANM Task; Umsetzung beim ausgewiesenen Owner.

---

### ANM-07 · Equipment Animation

**Ziel:** Attachments, Grip Profiles, Finger und Action Timeline.

**Gate:** Wiederverwendbare Datenverträge und keine unabhängigen Action Clocks.

- **Neue eigene ANM-07 Tasks (0/2, Momentaufnahme)** · 0 %

**NEM · P1 · ANM-07 · ANM-P07b · Nemisis Equipment-Presentation auf gemeinsame Grip-/Socket-Verträge umstellen** · **Offen**

DevRangeRenderScene besitzt eigene Mounts, marker alignment, asset-specific offsets und A1/Project Action Branches. Existing FP-Reviews bleiben kanonisch.

- **1** · Tatsächliche M4/A1/Project und weitere unterstützte virtuelle Items als geprüfte Profile abbilden.
- **2** · Bestehende cooked Marker, handedness, authored carry und visuelle Referenzen erhalten.
- **3** · Ein primary mount und final grip/world frames für render/IK/effects pro PoseRevision verwenden.
- **4** · Matrix-lerp Prüfrisiko mit großen Rotationswinkeln testen und passende rigid interpolation anbinden.
- **5** · Studio save→game load→reopen, fehlende Marker und Switch/ADS/Action-Abbruch als Consumer-Test.

**Abnahme:** ANM-T17/T18/T19; neue kompatible Item-Presentation datengetrieben statt zusätzlicher C++-Sonderzweige.

**Abhängigkeiten:** ENG · P1 · ANM-07 · GripProfile zu versioniertem Attachment-/Constraint-Asset erweitern; NEM · P0 · ANM-06 · Project-/A1-Hand-Constraints auf gemeinsamen Rig-Vertrag migrieren; NEM · P0 · ANM-06 · Gemeinsame Body-/Arms-/Eye-/Equipment Pose Publication konsolidieren; NEM · P1 · FP26 und Weapon-Sockets im Spiel reviewen; STU · P0 · #128 Grip-Offsets am Kandidaten prüfen

**Quellen:** [game/src/dev/DevRangeRenderScene.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/dev/DevRangeRenderScene.cpp) · [game/src/player/PlayerFirstPersonRig.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerFirstPersonRig.cpp) · [game/src/player/PlayerSkeletalAnimator.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSkeletalAnimator.cpp) · [game/src/GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp) · [game/src/net/GameAppMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp) · [tools/assets/cook_project_rifle_ready.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/assets/cook_project_rifle_ready.py)

↳ [NEM · P1 · ANM-07 · ANM-P07b · Nemisis Equipment-Presentation auf gemeinsame Grip-/Socket-Verträge umstellen](../tasks/ANM.md#nem-001124b9)
ANM-T17/T18/T19; neue kompatible Item-Presentation datengetrieben statt zusätzlicher C++-Sonderzweige.

**NEM · P1 · ANM-07 · ANM-P07c · Pose Library und gemeinsame Equipment Action Timeline integrieren** · **Offen**

Game besitzt authored Grip Clips, finger overrides, Vesper/Project-Sonderpfade und mehrere Action-Alphas. Gameplay-Dauer bleibt autoritativ; visuelle Pose folgt Action State.

- **1** · Neutral/hold/support/release/reach/recovery poses mit Joint Roles und authored Fingerachsen speichern.
- **2** · Eine versionierte Action Sequence/Phase/normalized time für Character, Item Parts, Contact Weights und kosmetische Events nutzen.
- **3** · Movement-/Equipment-Interruption-Policy mit Gameplay-Team definieren; Cancel, switch und respawn explizit.
- **4** · Joint Limits, twist, Kontaktresidual und sichtbare Anatomie messen; keine versteckte Asset-Korrektur.
- **5** · Authoring- und Runtime-Trace über dieselbe Action Time, Event-ID und PoseRevision verifizieren.

**Abnahme:** ANM-T16/T19/T25; konsistente visuelle Actions, autoritative Gameplay-Dauer unverändert.

**Abhängigkeiten:** NEM · P1 · ANM-07 · Nemisis Equipment-Presentation auf gemeinsame Grip-/Socket-Verträge umstellen; NEM · P0 · ANM-04 · Logische Character Animation und tatsächliche Clip-Zeit zusammenführen; NEM · P1 · NET-05 · Autoritative Gameplay Event IDs und Prediction-/Feedback-Dedup integrieren

**Quellen:** [game/src/player/PlayerAnimation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerAnimation.cpp) · [game/src/player/PlayerSkeletalAnimator.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSkeletalAnimator.cpp) · [game/src/dev/DevRangeRenderScene.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/dev/DevRangeRenderScene.cpp) · [tools/assets/cook_project_rifle_ready.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/assets/cook_project_rifle_ready.py) · [tools/assets/author_project_rifle_ready.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/assets/author_project_rifle_ready.py)

↳ [NEM · P1 · ANM-07 · ANM-P07c · Pose Library und gemeinsame Equipment Action Timeline integrieren](../tasks/ANM.md#nem-ecea89c4)
ANM-T16/T19/T25; konsistente visuelle Actions, autoritative Gameplay-Dauer unverändert.

**Projektübergreifende Consumer / Foundation:**

↳ [ENG · P1 · ANM-07 · ANM-P07a · GripProfile zu versioniertem Attachment-/Constraint-Asset erweitern](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-7f64a097)
Gemeinsamer nativer ANM Task; Umsetzung beim ausgewiesenen Owner.

---

### ANM-08 · Skinning & Performance

**Ziel:** LOD, Pose Scheduling, GPU-Consumer und Scratch.

**Gate:** 6v6-Budget, korrekte GPU-/CPU-Fallbacks.

- **Neue eigene ANM-08 Tasks (0/1, Momentaufnahme)** · 0 %

**NEM · P1 · ANM-08 · ANM-P08e · Local/Remote Animation Budgets und GPU-/CPU-Fallbacks im Game messen** · **Offen**

20.11. historisch coalesced sichtbare Pose pro Frame statt 15 catch-up-deforms; current pendingAnimationSeconds und remote cadence erhalten. Lokale A1-Ausgabe CPU, geeignete Project-Pfade GPU.

- **1** · A1/Project und Observer je Backend messen; CPU sampling/IK/skin/upload und GPU dispatch getrennt erfassen.
- **2** · Frame-Hitch, 30–240 FPS, 1v1/6v6, near/far und offscreen resume mit konkreter Pose Age protokollieren.
- **3** · Keine doppelte sichtbare Deformation je benötigter Revision; lokale Aim Presentation bleibt high frequency via MOV.
- **4** · Budget/Fallback-Warnungen und LOD-Quality A/B auf Referenzhardware prüfen.
- **5** · Ambitionierte CPU/GPU Planungsbudgets gegen RND-Gesamtframe validieren, keine historische Messung als heutige Garantie.

**Abnahme:** ANM-T22–24/T27; reproducible matched 6v6 frame captures und kontrollierte Fallbacks.

**Abhängigkeiten:** NEM · P0 · ANM-00 · First-/Third-Person Asset- und Contact-Baseline sichern; ENG · P1 · ANM-08 · Skinned PoseRevision, Palette Mapping und GPU-Fallback-Consumer härten; ENG · P1 · ANM-08 · Animation LOD und budgetierten Actor-Scheduler definieren; ENG · P1 · ANM-08 · Pose Scratch, vorbereitete Indices und Dirty Subtree Evaluation benchmarken; NEM · P1 · RND-08 · Nemisis-Render-Consumer schrittweise auf Engine-Verträge umstellen

**Quellen:** [game/src/GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp) · [game/src/net/GameAppMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp) · [game/include/nemisis/net/RemotePoseCadence.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/net/RemotePoseCadence.hpp) · [game/src/player/PlayerSkeletalAnimator.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSkeletalAnimator.cpp) · [docs/recovery/PROGRESS.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/PROGRESS.md) · [docs/recovery/FIRST_PERSON_RECOVERY.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/FIRST_PERSON_RECOVERY.md)

↳ [NEM · P1 · ANM-08 · ANM-P08e · Local/Remote Animation Budgets und GPU-/CPU-Fallbacks im Game messen](../tasks/ANM.md#nem-5fe179fa)
ANM-T22–24/T27; reproducible matched 6v6 frame captures und kontrollierte Fallbacks.

**Projektübergreifende Consumer / Foundation:**

↳ [ENG · P1 · ANM-08 · ANM-P08a · Skinned PoseRevision, Palette Mapping und GPU-Fallback-Consumer härten](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-40870f5e)
Gemeinsamer nativer ANM Task; Umsetzung beim ausgewiesenen Owner.

↳ [ENG · P1 · ANM-08 · ANM-P08c · Animation LOD und budgetierten Actor-Scheduler definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-7a32ba31)
Gemeinsamer nativer ANM Task; Umsetzung beim ausgewiesenen Owner.

---

### ANM-09 · Gameplay & Network Pose

**Ziel:** Headless Pose und gemeinsame NET-Zeitbasis.

**Gate:** Gameplay unabhängig von Render-LOD, Framerate und kosmetischen Layers.

- **Neue eigene ANM-09 Tasks (0/2, Momentaufnahme)** · 0 %

**NEM · P1 · ANM-09 · ANM-P09b · ANM Consumer der gemeinsamen NET Presentation Timeline implementieren** · **Offen**

NET-197 besitzt gemeinsame Root/Animation/Equipment-Timeline. ANM ergänzt Clip/Graph Phase, Sync und absolute reconstruction, kein separater Playback Buffer.

- **1** · Gemeinsames CharacterPresentationSample mit sampleTime/life, root, stance, motion, action und graph phase konsumieren.
- **2** · Remote Root/Animation/Equipment aus zusammengehörigen Samples; keine latest-state-vs-old-root-Mischung.
- **3** · Absolute phase reconstruction bei cadence skip, offscreen, jitter, late snapshot und reappear.
- **4** · Respawn/Teleport/asset revision als Discontinuity und Event-IDs deduplizieren.
- **5** · 30–240 FPS, 15/30-Hz cadence, packet impairment und rychche stance/ability changes mit Pose Age/Drift vergleichen.

**Abnahme:** ANM-T24/T25/T26; NET-P06b bleibt kanonischer Integrationsvertrag, visuelle Pose konsistent.

**Abhängigkeiten:** NEM · P1 · NET-06 · NET-P06b · Remote Root, Animation und Equipment auf eine Timeline bringen; ENG · P0 · NET-04 · Fractional Simulation Time und gemeinsame Presentation-/Command-Zeitreferenzen; ENG · P1 · NET-06 · NET-P06a · Mehrsample-Playback, Jitter Buffer und bounded Extrapolation; NEM · P0 · ANM-04 · Logische Character Animation und tatsächliche Clip-Zeit zusammenführen; ENG · P1 · ANM-08 · Animation LOD und budgetierten Actor-Scheduler definieren; NEM · P0 · ANM-01 · SamplePending-Lifecycle und Remote Failure Recovery korrigieren

**Quellen:** [game/src/net/GameAppMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp) · [game/include/nemisis/net/RemotePoseCadence.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/net/RemotePoseCadence.hpp) · [game/src/player/PlayerSkeletalAnimator.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSkeletalAnimator.cpp) · [game/src/player/PlayerAnimation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerAnimation.cpp)

↳ [NEM · P1 · ANM-09 · ANM-P09b · ANM Consumer der gemeinsamen NET Presentation Timeline implementieren](../tasks/ANM.md#nem-64f89cf9)
ANM-T24/T25/T26; NET-P06b bleibt kanonischer Integrationsvertrag, visuelle Pose konsistent.

**NEM · P1 · ANM-09 · ANM-P09c · Gameplay Pose in NET Hitbox-/SRV-Consumer anbinden** · **Offen**

NET-208 besitzt Match-Hitbox-Rig; SRV übernimmt Fixed Tick und World Ownership. ANM liefert canonical sample; keine zweite History oder Query-Implementierung.

- **1** · Gameplay Pose mit Match Tick, Manifest, stance, traversal phase und life generation verbinden.
- **2** · NET Historical Query erhält nur validierte Shape Transforms, nicht vollständige Render-Meshes.
- **3** · Render-/Gameplay-Pose-Differenzen in standing/crouch/slide/wallrun/mantle separat vergleichen.
- **4** · Legacy vereinfachte Zonen als Referenz erhalten; Fairness-/Query-Policy bei NET/PHY lassen.
- **5** · Headless CI, parity replay und historische sample/life discontinuity Tests durchführen.

**Abnahme:** ANM-T26; gemeinsame kanonische Hitbox-History und getrennte visuelle Abnahme.

**Abhängigkeiten:** ENG · P1 · ANM-09 · Reduzierten Headless Gameplay-Pose-Compiler und Sampler bereitstellen; NEM · P1 · NET-10 · NET-P09 · Gameplay-Hitbox-Rig/Gameplay-Pose als Match-Consumer integrieren; ENG · P1 · NET-09 · Fractional History Sampling und read-only Query Context integrieren; NEM · P0 · SRV-03 · SRV-P06b · Nemisis advanceMatch an einen deterministischen Tick-Systemgraph anbinden

**Quellen:** [game/src/player/PlayerAnimation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerAnimation.cpp) · [game/src/player/PlayerSkeletalAnimator.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSkeletalAnimator.cpp) · [game/src/net/GameAppMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp) · [game/src/net/MatchRules.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchRules.cpp)

↳ [NEM · P1 · ANM-09 · ANM-P09c · Gameplay Pose in NET Hitbox-/SRV-Consumer anbinden](../tasks/ANM.md#nem-807e4596)
ANM-T26; gemeinsame kanonische Hitbox-History und getrennte visuelle Abnahme.

**Projektübergreifende Consumer / Foundation:**

↳ [ENG · P1 · ANM-09 · ANM-P09a · Reduzierten Headless Gameplay-Pose-Compiler und Sampler bereitstellen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-082833bf)
Gemeinsamer nativer ANM Task; Umsetzung beim ausgewiesenen Owner.

---

### ANM-10 · Studio Animation Tools

**Ziel:** Rig Designer, Timeline, Retargeting, Graph.

**Gate:** Validierter nondestruktiver Studio-to-Game-Roundtrip.

**Projektübergreifende Consumer / Foundation:**

↳ [ENG · P1 · ANM-10 · ANM-P10c · Offline Retargeting Map und Reference-Pose-Transfer entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-b52d4ecf)
Gemeinsamer nativer ANM Task; Umsetzung beim ausgewiesenen Owner.

---

### ANM-12 · Production Acceptance

**Ziel:** Technische, visuelle, Hardware- und Consumer-Gates.

**Gate:** Keine behauptete AAA-Freigabe ohne alle erforderlichen Nachweise.

- **Neue eigene ANM-12 Tasks (0/1, Momentaufnahme)** · 0 %

**NEM · P0 · ANM-12 · ANM-P06e · Nemisis First-/Third-Person und 6v6 Animation Production Acceptance** · **Offen**

Vorhandene Draft/FP26/2-client-Abnahmen und historische Tests behalten; grüne CPU CI ≠ visuelle Qualität. 165 FPS ist Ziel.

- **1** · A1/Project und unterstützte Item-Kombinationen auf echten Maps und Movement-Lab-Transitions aufnehmen.
- **2** · Local/observer, hip/ADS, sprint/slide/wallrun/mantle, crouch/low ceiling, spawn/switch/abort visuell und numerisch prüfen.
- **3** · 6v6 Render/CPU/GPU/pose age/IK residual/queue/memory mit echten Release-Builds und NET-conditions messen.
- **4** · Headless gameplay pose/history und visual LOD independence im gemeinsamen NET/PHY/SRV gate bestätigen.
- **5** · Owner-/Art-/Hardware-Gates mit konkreten Capture-/Trace-Links und bekannten Abweichungen abnehmen.

**Abnahme:** ANM-T08–28 je Consumer; kein Anspruch auf 165 FPS oder vollständige visuelle AAA-Abnahme ohne Messung.

**Abhängigkeiten:** ENG · P0 · ANM-12 · Animation-/Rigging-Contract und SDK-/GPU-Acceptance abnehmen; NEM · P1 · ANM-08 · Local/Remote Animation Budgets und GPU-/CPU-Fallbacks im Game messen; NEM · P1 · ANM-07 · Pose Library und gemeinsame Equipment Action Timeline integrieren; NEM · P0 · ANM-06 · Project-/A1-Hand-Constraints auf gemeinsamen Rig-Vertrag migrieren; NEM · P0 · ANM-06 · Gemeinsame Body-/Arms-/Eye-/Equipment Pose Publication konsolidieren; NEM · P1 · ANM-09 · Gameplay Pose in NET Hitbox-/SRV-Consumer anbinden; NEM · P1 · ANM-09 · ANM Consumer der gemeinsamen NET Presentation Timeline implementieren; NEM · P1 · ANM-05 · Nemisis Locomotion-/Traversal-Pose-Policy an Movement States anbinden; NEM · P0 · Reproduzierbaren vollständigen Match-Test erstellen/prüfen; NEM · P0 · Facility mit zwei echten Clients manuell abnehmen; NEM · P0 · MOV-11 · Movement Production Acceptance mit Input-, Camera-, Match- und Owner-Gates abnehmen; NEM · P0 · NET-12 · NET-P10d · Match/WAN/Fairness- und Langzeit-Abnahme durchführen; NEM · P0 · SRV-12 · SRV-P01c · Server Production Readiness, Capacity/Soak/Recovery und Owner-Gates abnehmen

**Quellen:** [game/src/GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp) · [game/src/net/GameAppMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp) · [game/src/player/PlayerSkeletalAnimator.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSkeletalAnimator.cpp) · [tests/player_hand_constraints_tests.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/player_hand_constraints_tests.cpp) · [docs/recovery/FIRST_PERSON_RECOVERY.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/FIRST_PERSON_RECOVERY.md) · [docs/recovery/PHASE5_M4_ARMED_IDLE.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/PHASE5_M4_ARMED_IDLE.md) · [docs/recovery/PROGRESS.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/PROGRESS.md)

↳ [NEM · P0 · ANM-12 · ANM-P06e · Nemisis First-/Third-Person und 6v6 Animation Production Acceptance](../tasks/ANM.md#nem-a0e561eb)
ANM-T08–28 je Consumer; kein Anspruch auf 165 FPS oder vollständige visuelle AAA-Abnahme ohne Messung.

**Projektübergreifende Consumer / Foundation:**

↳ [ENG · P0 · ANM-12 · ANM-P01f · Animation-/Rigging-Contract und SDK-/GPU-Acceptance abnehmen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-d251e29a)
Gemeinsamer nativer ANM Task; Umsetzung beim ausgewiesenen Owner.

---

### 🏁 Technische Abnahme und Performance · offene Planung

> **Keine bereits erreichten Budgets**
>
> Ziel 165 FPS = 6,06 ms/frame. Folgende Werte sind ambitionierte Planungskandidaten für definierte 6v6-Release-Hardware, echte Asset/Map-Revision, CPU/GPU- und NET-Workload. Keine P99-Summen als gemessene Frame Time. Historische Belege getrennt; die tatsächliche aktuelle Baseline muss noch erfasst werden.

- **Local Presentation Pose + wichtige IK CPU P99** · ≤ 0,40 ms (Ziel)
- **Remote Animation Jobs critical path CPU P99** · ≤ 0,70 ms (Ziel)
- **Palette prep/submission CPU P99** · ≤ 0,15 ms (Ziel)
- **GPU skinning 6v6** · ≤ 0,35 ms (Ziel)
- **Unbeabsichtigte doppelte Evaluations / ungültige published revisions** · 0 im definierten Test
- **Fehlende required sockets / dauerhaft pending samples** · 0 im definierten Test

- [ ] G1 · Exact revision & Asset Manifest: Engine/Game/Studio-Pin, rig/skeleton/clip/cook/source hashes, hardware/build/seed
- [ ] G2 · Transform/Curve/Transaction Contracts: native, glTF, analytic CPU/GPU, invalid and reimport
- [ ] G3 · Native/Ozz & Constraint Parity: joint/socket/vertex/contact errors, runtimeBytes, P99
- [ ] G4 · Movement and First-/Third-Person: authored coverage, rapid transitions, real A1/Project contact and visual owner gate
- [ ] G5 · 6v6 GPU/CPU & LOD: measured current/previous pose, pressure/fallback, near/far/offscreen, frame hitches
- [ ] G6 · Headless/NET Gameplay Pose: shared tick/life/revision, LOD-independent history, common PHY queries
- [ ] G7 · Studio-to-Game: persistent rig/clip/graph/retarget/grip, clean cook/reopen/native UI acceptance
- [ ] G8 · Production Review: actual matched hardware/visual/runtime/SDK gates and documented limitations

Matrix: local FPS, 1v1, 6v6, dense synthetic actors; 30/60/144/165/240 render FPS, normal/hitch/catch-up; same fixed tick (60 Hz baseline), local/remote 30/15 Hz cadence, near/far/offscreen, A1/Project/source/target/observer, in-place/traversal, native/Ozz optional OFF/ON, CPU/GPU and pressure, Windows/Linux Release, clean SDK, NET impairment profiles. Benchmarks: sampling, blending, hierarchy, IK (residual/iterations), palette, CPU skin, upload, GPU dispatch, vertex count/allocated bytes, update/age/duplicate calls, P50/P95/P99/max and actual hardware; matched content and quality, no unbounded memory. Separate technical, artist/owner, physical GPU and headless tests.

### 🔗 Kanonische gemeinsame Arbeitspakete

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

## 🧭 GPL-00–12 · Entwicklungsreihenfolge

- **GPL-00** · Baseline & Gameplay Diagnostics
- **GPL-01** · Correctness Foundation
- **GPL-02** · Gameplay Definitions
- **GPL-03** · Character Framework
- **GPL-04** · Attributes & Effects
- **GPL-05** · Ability Framework
- **GPL-06** · Inventory & Equipment
- **GPL-07** · World Interaction
- **GPL-08** · Gameplay Rules & Events
- **GPL-09** · Prediction & Replication
- **GPL-10** · Studio Gameplay Tools
- **GPL-11** · Advanced Gameplay R&D
- **GPL-12** · Production Acceptance

- **GPL-P01 · P0** · Baseline und Local-/Match-Parität
- **GPL-P02 · P0** · Definition Validation und transaktionale Registry
- **GPL-P03 · P0** · Character Lifecycle und Action Permissions
- **GPL-P04 · P0** · Equipment Correctness und Instance Identity
- **GPL-P05 · P1** · Gameplay Tags, Attributes und Effects
- **GPL-P06 · P1** · Generalisierte Ability Runtime
- **GPL-P07 · P1** · Inventory, Attachments und Interaktionen
- **GPL-P08 · P1** · Gameplay Events und Match Rules
- **GPL-P09 · P1** · Prediction- und Replication-Integration
- **GPL-P10 · P2** · Studio Authoring und Production Acceptance

Die Packages sind in kleine native Slices zerlegt; P2 Research nicht vor bestandenem Baseline-/Competitive-Gate. Fachfremde Abhängigkeiten über bestehende IDs.

---

### GPL-00 · Baseline & Gameplay Diagnostics

**Gate:** Identische Regeln und Inputs, getrennte Policy-Unterschiede; Replays mit exakten Pins.

**Eigene Slices:**

↳ [NEM · P0 · GPL-00 · GPL-P01a · Gemeinsame Gameplay-Baseline für Training, Private Match und Host erfassen](../tasks/GPL.md#nem-50be4ffe)
GPL-T01/T30: reproduzierbare Ausgangsdaten, keine implizite Balanceänderung.

- [ ] Vorbedingungen und Revision prüfen
- [ ] Vertrag implementieren und Regression ausführen
- [ ] Consumer-Gate und offene Owner-Fragen dokumentieren

---

### GPL-01 · Correctness Foundation

**Gate:** Config-/Health-Domäne, transaktionaler Reload, Attachment-Slots, Life-Permissions und Timing.

**Eigene Slices:**

↳ [NEM · P0 · GPL-01 · GPL-P02a · Gameplay-Definitionen vor Registry-Mutation vollständig validieren](../tasks/GPL.md#nem-b942ecc2)
GPL-T02/T04/T05; keine ungültige Definition veröffentlicht; bisherige gültige Assets weiterhin ladbar.

↳ [NEM · P0 · GPL-01 · GPL-P02c · Attachment-Slots und Host-Kompatibilität lückenlos prüfen](../tasks/GPL.md#nem-c4cc6e7c)
GPL-T06/T07; valide bestehende Kombinationen bleiben erhalten, keine ungültige Modifier-Anwendung.

↳ [NEM · P0 · GPL-01 · GPL-P04a · Gültige Nullwerte im virtuellen Action-State ausdrücklich repräsentieren](../tasks/GPL.md#nem-8b6b3ff9)
GPL-T13; kein unbeabsichtigter Legacy-Fallback bei gültigen Werten. Kein Balance-Tuning in diesem Fix.

↳ [NEM · P0 · GPL-01 · GPL-P03a · Health-/Damage-Domäne und gültige Life-State-Übergänge absichern](../tasks/GPL.md#nem-2b805997)
GPL-T14/T16; gültige Zustände bleiben endlich und innerhalb ihrer Domäne.

↳ [NEM · P0 · GPL-01 · GPL-P03b · Explizite Life-State-Action-Permissions im lokalen und Match-Pfad prüfen](../tasks/GPL.md#nem-89f38850)
GPL-T14; kein unbeabsichtigtes Gameplay während nicht aktiver Life.

↳ [NEM · P0 · GPL-01 · GPL-P04b · Zeitabhängige virtuelle Equipment-Aktionen an gemeinsamen Tick-Vertrag anbinden](../tasks/GPL.md#nem-9f077ee5)
GPL-T11/T12; dokumentierte Tick-Termine und unveränderte akzeptierte Regeln.

**Gemeinsame Consumer / Abhängigkeiten:** ENG GPL-P02b Semantisch transaktionalen Gameplay-Reload an AST/Core anbinden

↳ [ENG · P0 · GPL-01 · GPL-P02b · Semantisch transaktionalen Gameplay-Reload an AST/Core anbinden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-916b29a5)
Kanonische Cross-Project-Aufgabe; keine Duplikatanlage.

- [ ] Vorbedingungen und Revision prüfen
- [ ] Vertrag implementieren und Regression ausführen
- [ ] Consumer-Gate und offene Owner-Fragen dokumentieren

---

### GPL-02 · Gameplay Definitions

**Gate:** Versionierte Schemas, kompakte IDs, Tags und AST-Revisionen.

**Gemeinsame Consumer / Abhängigkeiten:** ENG GPL-P02d Typisierte Gameplay Definition Schemas und AST-Handles definieren, ENG GPL-P05a Gameplay Tags und Conditions mit eindeutiger Source-Ownership entwickeln

↳ [ENG · P0 · GPL-02 · GPL-P02d · Typisierte Gameplay Definition Schemas und AST-Handles definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-edcdf338)
Kanonische Cross-Project-Aufgabe; keine Duplikatanlage.

- [ ] Vorbedingungen und Revision prüfen
- [ ] Vertrag implementieren und Regression ausführen
- [ ] Consumer-Gate und offene Owner-Fragen dokumentieren

---

### GPL-03 · Character Framework

**Gate:** Session/Controller/Life trennen; gemeinsame Gameplay-Systeme in ECS und Match.

**Eigene Slices:**

↳ [NEM · P0 · GPL-03 · GPL-P03d · Lokale Reset- und Match-Respawn-Operationen zusammenführen](../tasks/GPL.md#nem-f18c2241)
GPL-T15/T25; vollständiger, konsistenter Lifecycle ohne Duplikate.

↳ [NEM · P0 · GPL-03 · GPL-P01c · Gemeinsame Gameplay-Systeme aus GameApp und MatchArena extrahieren](../tasks/GPL.md#nem-63d5e887)
GPL-T01/T30; 1v1-Slice erhalten; gemeinsame Game-Regeln nicht doppelt implementiert.

**Gemeinsame Consumer / Abhängigkeiten:** ENG GPL-P01b Schmalen GameplayTickContext und gemeinsame System-Ports definieren, ENG GPL-P03c Character-Archetype, Possession und Life-Generation-Vertrag schneiden

↳ [ENG · P0 · GPL-03 · GPL-P01b · Schmalen GameplayTickContext und gemeinsame System-Ports definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-fa7adce2)
Kanonische Cross-Project-Aufgabe; keine Duplikatanlage.

- [ ] Vorbedingungen und Revision prüfen
- [ ] Vertrag implementieren und Regression ausführen
- [ ] Consumer-Gate und offene Owner-Fragen dokumentieren

---

### GPL-04 · Attributes & Effects

**Gate:** Base/Current/Effective, Modifier, Lifetime und Stacking.

**Eigene Slices:**

↳ [NEM · P1 · GPL-04 · GPL-P05d · Training- und Match-Health über gemeinsame Effect-Commit-Verträge führen](../tasks/GPL.md#nem-b0c0c598)
GPL-T16/T17/T24; gleiche Regeln liefern gleiche Resultate; PHY/NET bleiben Query Owner.

**Gemeinsame Consumer / Abhängigkeiten:** ENG GPL-P05b Attribute Set und deterministische Modifier-Aggregation entwickeln, ENG GPL-P05c Bounded Gameplay Effects, Lifetime und Stacking implementieren

↳ [ENG · P1 · GPL-04 · GPL-P05b · Attribute Set und deterministische Modifier-Aggregation entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-03908cbf)
Kanonische Cross-Project-Aufgabe; keine Duplikatanlage.

- [ ] Vorbedingungen und Revision prüfen
- [ ] Vertrag implementieren und Regression ausführen
- [ ] Consumer-Gate und offene Owner-Fragen dokumentieren

---

### GPL-05 · Ability Framework

**Gate:** Activation, Cancellation, Cooldowns und Action Arbitration über MOV.

**Eigene Slices:**

↳ [NEM · P1 · GPL-05 · GPL-P06c · Bestehende Movement-Abilities schrittweise an gemeinsamen GPL-Lifecycle anbinden](../tasks/GPL.md#nem-87322bb4)
GPL-T18/T19/T20; MOV-Regression und Owner Feel-Gate erhalten.

**Gemeinsame Consumer / Abhängigkeiten:** ENG GPL-P06a Allgemeinen Ability Lifecycle mit validierten Activation Results entwickeln, ENG GPL-P06b Deterministische Action Arbitration und Channel-Policies definieren

↳ [ENG · P1 · GPL-05 · GPL-P06a · Allgemeinen Ability Lifecycle mit validierten Activation Results entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-d645a23c)
Kanonische Cross-Project-Aufgabe; keine Duplikatanlage.

- [ ] Vorbedingungen und Revision prüfen
- [ ] Vertrag implementieren und Regression ausführen
- [ ] Consumer-Gate und offene Owner-Fragen dokumentieren

---

### GPL-06 · Inventory & Equipment

**Gate:** Instance IDs, Ownership, Slots, Effective Definition und UI-Vertrag.

**Eigene Slices:**

↳ [NEM · P0 · GPL-06 · GPL-P04d · Bestehende Equipment States auf Item Instances migrieren](../tasks/GPL.md#nem-142b7552)
GPL-T09/T11/T12/T15; bestehende akzeptierte virtuelle Spielregeln bleiben erhalten.

↳ [NEM · P1 · GPL-06 · GPL-P07c · Mobility Modifier über vereinbarten MOV-Attributvertrag entscheiden](../tasks/GPL.md#nem-eef8667a)
GPL-T01/T08/T20; keine heimliche Änderung des Movement Feel.

↳ [NEM · P1 · GPL-06 · GPL-P07d · Gemeinsame Equipment View Models für Menü, HUD und Presentation bereitstellen](../tasks/GPL.md#nem-a793ab41)
GPL-T08/T25/T26; UI zeigt State/Definition desselben gültigen Profils.

**Gemeinsame Consumer / Abhängigkeiten:** ENG GPL-P04c Individuelle Item Instance IDs und Ownership-State definieren, ENG GPL-P07a Slot-basiertes Inventory und atomare Transfers entwickeln, ENG GPL-P07b Attachment Compatibility und revisionsbasierte Effective Definition kompilieren

↳ [ENG · P0 · GPL-06 · GPL-P04c · Individuelle Item Instance IDs und Ownership-State definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-e84dfc0f)
Kanonische Cross-Project-Aufgabe; keine Duplikatanlage.

- [ ] Vorbedingungen und Revision prüfen
- [ ] Vertrag implementieren und Regression ausführen
- [ ] Consumer-Gate und offene Owner-Fragen dokumentieren

---

### GPL-07 · World Interaction

**Gate:** Query, Prompt, validierter Transfer und Gameplay Entity Factory.

**Eigene Slices:**

↳ [NEM · P1 · GPL-07 · GPL-P07f · Training Station und konsumierbare Item-Pickup als gemeinsame Consumer pilotieren](../tasks/GPL.md#nem-67068320)
GPL-T21/T22/T28; Station und echter Transfer sind unterscheidbar.

**Gemeinsame Consumer / Abhängigkeiten:** ENG GPL-P07e Generische Interaction Definitions, Candidate- und Commit-Vertrag entwickeln, ENG GPL-P07g Gameplay Entity Factory und Prefab-Component-Vertrag vorbereiten

↳ [ENG · P1 · GPL-07 · GPL-P07e · Generische Interaction Definitions, Candidate- und Commit-Vertrag entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-5f36529c)
Kanonische Cross-Project-Aufgabe; keine Duplikatanlage.

- [ ] Vorbedingungen und Revision prüfen
- [ ] Vertrag implementieren und Regression ausführen
- [ ] Consumer-Gate und offene Owner-Fragen dokumentieren

---

### GPL-08 · Gameplay Rules & Events

**Gate:** Event Batches, deterministische Commits, Teams, Modes und Training Scenarios.

**Eigene Slices:**

↳ [NEM · P1 · GPL-08 · GPL-P08b · Gemeinsame GPL-Commit-Phasen in Nemisis Match/Training integrieren](../tasks/GPL.md#nem-0cdadc6a)
GPL-T01/T22/T24/T30; keine unbeabsichtigte Container-Iterationsabhängigkeit.

↳ [NEM · P1 · GPL-08 · GPL-P08d · Tatsächliche Match-Mode-Config und unterstützte Regeln vereinheitlichen](../tasks/GPL.md#nem-cef3ed19)
GPL-T23/T26; Config-Felder entsprechen tatsächlichem Runtime-Support.

↳ [NEM · P1 · GPL-08 · GPL-P08e · Dev Range Session als eigenständigen Gameplay Scenario Consumer organisieren](../tasks/GPL.md#nem-04cbacf6)
GPL-T01/T15/T25/T30; kein Verlust bestehender Practice-Funktionen.

**Gemeinsame Consumer / Abhängigkeiten:** ENG GPL-P08a Typisierte Gameplay Result Events und immutable Commit Batches definieren, ENG GPL-P08c Game Mode Interface und explizite Team Identity schneiden

↳ [ENG · P1 · GPL-08 · GPL-P08a · Typisierte Gameplay Result Events und immutable Commit Batches definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-d1c73144)
Kanonische Cross-Project-Aufgabe; keine Duplikatanlage.

- [ ] Vorbedingungen und Revision prüfen
- [ ] Vertrag implementieren und Regression ausführen
- [ ] Consumer-Gate und offene Owner-Fragen dokumentieren

---

### GPL-09 · Prediction & Replication

**Gate:** GPL-State-Schema, gemeinsames Manifest, NET Replay und Ressourcenbudgets.

**Eigene Slices:**

↳ [NEM · P0 · GPL-09 · GPL-P09a · GPL Definition Closure in vorhandenes Match Compatibility Manifest integrieren](../tasks/GPL.md#nem-ae86e681)
GPL-T26; Game-Pin und tatsächliche Gameplay Closure vor Ready kompatibel.

↳ [NEM · P1 · GPL-09 · GPL-P09c · GPL-States und Events in vorhandene Prediction/Reconciliation integrieren](../tasks/GPL.md#nem-b1abe8d7)
GPL-T25/T26/T27/T30; keine doppelte Mutation/Feedback bei Replay.

**Gemeinsame Consumer / Abhängigkeiten:** ENG GPL-P09b Gameplay Component Schemas auf gemeinsamer NET Registry definieren, ENG GPL-P09d Gameplay Runtime Hot Paths und bounded Ressourcenbudgets messen

↳ [ENG · P1 · GPL-09 · GPL-P09b · Gameplay Component Schemas auf gemeinsamer NET Registry definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-af20ce34)
Kanonische Cross-Project-Aufgabe; keine Duplikatanlage.

- [ ] Vorbedingungen und Revision prüfen
- [ ] Vertrag implementieren und Regression ausführen
- [ ] Consumer-Gate und offene Owner-Fragen dokumentieren

---

### GPL-10 · Studio Gameplay Tools

**Gate:** Character/Content/World/Diagnostics: validierte Assets und echte Runtime Preview.

**Gemeinsame Consumer / Abhängigkeiten:** STU GPL-P10a Character Archetype und Attribute/Effect Inspector integrieren, STU GPL-P10b Ability Designer mit Conditions, Timing und Action Diagnostics integrieren, STU GPL-P10c Inventory- und Equipment-Kompatibilitäts-Inspector entwickeln, STU GPL-P10d Interaction- und Scenario-Authoring in World/Diagnostics integrieren

↳ [STU · P1 · GPL-10 · GPL-P10a · Character Archetype und Attribute/Effect Inspector integrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/GPL.md#stu-a0a94a52)
Kanonische Cross-Project-Aufgabe; keine Duplikatanlage.

- [ ] Vorbedingungen und Revision prüfen
- [ ] Vertrag implementieren und Regression ausführen
- [ ] Consumer-Gate und offene Owner-Fragen dokumentieren

---

### GPL-11 · Advanced Gameplay R&D

**Gate:** Objective-/Graph-Pilot erst hinter vorhandenen Match- und Owner-Gates.

**Eigene Slices:**

↳ [NEM · P2 · GPL-11 · GPL-P08f · Objective- und Control-Verträge als späteren Research-Pilot evaluieren](../tasks/GPL.md#nem-e0abd7ad)
GPL-T23/T24; Forschungsoption, keine beschlossene neue Spielmechanik.

**Gemeinsame Consumer / Abhängigkeiten:** ENG GPL-P10e Begrenzten typisierten Gameplay Graph Compiler als Pilot evaluieren

↳ [ENG · P2 · GPL-11 · GPL-P10e · Begrenzten typisierten Gameplay Graph Compiler als Pilot evaluieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-1350beb2)
Kanonische Cross-Project-Aufgabe; keine Duplikatanlage.

- [ ] Vorbedingungen und Revision prüfen
- [ ] Vertrag implementieren und Regression ausführen
- [ ] Consumer-Gate und offene Owner-Fragen dokumentieren

---

### GPL-12 · Production Acceptance

**Gate:** Contract, 1v1 vor 6v6, WAN/Soak, Headless und Studio-to-Game-to-Server.

**Eigene Slices:**

↳ [NEM · P0 · GPL-12 · GPL-P01e · Nemisis Gameplay Production Acceptance mit 1v1 und 6v6 abnehmen](../tasks/GPL.md#nem-a0306746)
GPL-T01/T14/T15/T24–30; keine neue Balance-/Mode-Freigabe aus grüner CI ableiten.

**Gemeinsame Consumer / Abhängigkeiten:** ENG GPL-P01d Gameplay Framework Contract und Headless SDK Acceptance abnehmen, STU GPL-P10f Studio-to-Game-to-Server Gameplay Roundtrip abnehmen

↳ [ENG · P0 · GPL-12 · GPL-P01d · Gameplay Framework Contract und Headless SDK Acceptance abnehmen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-16ac0c02)
Kanonische Cross-Project-Aufgabe; keine Duplikatanlage.

- [ ] Vorbedingungen und Revision prüfen
- [ ] Vertrag implementieren und Regression ausführen
- [ ] Consumer-Gate und offene Owner-Fragen dokumentieren

<a name="kapitel-16"></a>

## 🔗 Bereits vorhandene Aufgaben (erweitert, nicht ersetzt)

↳ [NEM · P0 · Reproduzierbaren vollständigen Match-Test erstellen/prüfen](../tasks/BASE.md#nem-7893fa02)
GPL-T01/T30: bestehende Match-Tests um gleiche Definition-/Policy-Profile, Item-/Effect-/Life-Invariants und eindeutige Result Events erweitern.

↳ [NEM · P0 · Facility mit zwei echten Clients manuell abnehmen](../tasks/BASE.md#nem-e09692a3)
Manuelle 1v1-Abnahme bleibt Voraussetzung vor zusätzlichem Mode/Arsenal; Gameplay- und Presentation-Revisions belegen.

↳ [NEM · P1 · HUD & Match-Replikation vergleichen](../tasks/BASE.md#nem-bf5967c0)
HUD-/Match-Compare um autoritative Effective Definition, configured/effective/simulated Werte und Predicted/Confirmed View Model ergänzen.

↳ [NEM · P2 · 6v6 und weitere Modi entscheiden](../tasks/BASE.md#nem-41c6f3f3)
Control, zusätzliche Ressourcen und Modes nur nach bestehendem Match-Gate und Owner-Entscheidung evaluieren.

↳ [NEM · P0 · PHY-09 · PHY-P03 Consumer · Range/Match auf gemeinsame World Queries migrieren](../tasks/PHY.md#nem-f82fb27b)
Range/Match gemeinsame Query-Geometrie für GPL Effect Context nutzen; keine zweite Damage Query Library.

↳ [NEM · P0 · MOV-02 · MOV-P04 · Support, Locomotion, Stance, Traversal und Ability State entkoppeln](../tasks/MOV.md#nem-386832c1)
Support/Traversal bleibt MOV-Authority; GPL Derived Tags und Action Channels daraus ableiten.

↳ [NEM · P1 · MOV-04 · MOV-P08b · HoloStep als eigene bestätigte Movement Ability extrahieren](../tasks/MOV.md#nem-e3422e53)
HoloStep bleibt MOV-Consumer; Activation/Cancel/Identity mit GPL-Vertrag koppeln, vorhandenes Feel-Gate erhalten.

↳ [NEM · P0 · MOV-09 · MOV-P07b · Gemeinsame Training-/Match-Profile und Compatibility Gate anbinden](../tasks/MOV.md#nem-7f40aa9a)
Training-/Match-Compatibility um GPL Definitions und identische beabsichtigte Policies ergänzen.

↳ [NEM · P0 · NET-03 · Match Compatibility Manifest und Ready-/Lifecycle-Integration](../tasks/NET.md#nem-5f802b07)
Match Compatibility Manifest um Character, Item, Ability, Effect und Mode Definition Closure ergänzen.

↳ [NEM · P1 · NET-05 · Autoritative Gameplay Event IDs und Prediction-/Feedback-Dedup integrieren](../tasks/NET.md#nem-281b54ec)
Gameplay ItemInstance/Life/Action/Effect-Kontext in bestehende Event IDs und Feedback-Dedup aufnehmen.

↳ [NEM · P1 · NET-07 · NET-P08c · Nemisis Match-Snapshots auf generische Replication migrieren](../tasks/NET.md#nem-8c24caf5)
GPL State über vorhandene Snapshot-Replication konsumieren; keine parallele GPL Codec-Runtime.

↳ [NEM · P0 · NET-10 · Simultaneous Gameplay Resolution als explizite Match-Regel definieren](../tasks/NET.md#nem-3202f4a6)
Gleichzeitige Item-/Effect-/Score-Konflikte als explizite Gameplay-Policy am bestehenden Evaluation/Commit-Gate prüfen.

↳ [NEM · P0 · SRV-03 · SRV-P06b · Nemisis advanceMatch an einen deterministischen Tick-Systemgraph anbinden](../tasks/SRV.md#nem-b86f2ba5)
GPL Intent/Action/Effect/Rules Commit in vorhandene Tick-Systemphasen integrieren, keine zweite Clock.

↳ [NEM · P1 · SRV-04 · SRV-P04b · Match Roster, Slot Reservation und Team-Zuordnung validieren](../tasks/SRV.md#nem-7fc66a8b)
Explizite Participant-/Team-Identity in Game Mode Rules konsumieren; bestehendes Roster bleibt kanonisch.

↳ [NEM · P1 · SRV-04 · SRV-P06c · Autoritative Spawn- und Respawn-Validierung erweitern](../tasks/SRV.md#nem-b346d109)
Spawn Candidate bleibt SRV/PHY; GPL Character-Life/Inventory-Init wird erst nach gültigem Candidate committed.

↳ [NEM · P0 · SRV-06 · SRV-P05c · Expliziten Server Package Root und Gameplay-Manifest-Consumer anbinden](../tasks/SRV.md#nem-1efc27fe)
GPL Gameplay Closure im Package Root und Manifest-Consumer prüfen; kein Content-Schema duplizieren.

↳ [NEM · P1 · SRV-11 · SRV-P09a · Bestehende Headless Probes zu Server Load Harness erweitern](../tasks/SRV.md#nem-8627b62d)
Headless Load Harness um definierte Gameplay-Scenarios, Effect-/Inventory-/Action-Traces ergänzen.

↳ [NEM · P1 · ANM-07 · ANM-P07c · Pose Library und gemeinsame Equipment Action Timeline integrieren](../tasks/ANM.md#nem-ecea89c4)
Gemeinsame Action Identity, Phase, Fortschritt und Cancellation Reason aus GPL an ANM Action Timeline anbinden.

**GPL Keywords:** `gameplay` · `GPL` · `character` · `abilities` · `attributes` · `effects` · `inventory` · `interaction` · `authority` · `studio` · `QA`

---

[Weiter zu Teil 2](Roadmap-2.md)
