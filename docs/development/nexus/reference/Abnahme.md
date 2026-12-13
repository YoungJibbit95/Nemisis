# 🎮 Playtest-Labor

[Gemeinsame Integration](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/README.md) · [NovaCore Engine](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/README.md) · [Nemisis](../README.md) · [NovaCore Studio](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/README.md)

Nexus-Export vom 12. Dezember 2026 · [Aktueller Abgleich](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/README.md)

Datierte Messwerte und Fortschrittsanzeigen gelten für den jeweiligen Quellstand. Die verlinkten Aufgaben enthalten die Voraussetzungen und Abnahmekriterien.

<!-- Nexus note cea8be7a-8033-54e1-83e7-bf1791d12755 · 2026-12-07T09:36:04.950Z -->

**Teil 1** · [Teil 2](Abnahme-2.md)

- [🤝 Gate A · Vollständiges Facility-Match](#kapitel-1)
- [🏃 Gate B · Movement](#kapitel-2)
- [🎥 Gate C · First-/Third-Person](#kapitel-3)
- [🗺️ Gate D · Maps & UI](#kapitel-4)
- [🖥️ Gate E · Renderer-Consumer und Competitive Readability](#kapitel-5)
- [📦 Gate F · Asset-Loading und Content Compatibility](#kapitel-6)
- [🧪 Testablauf und Protokoll](#kapitel-7)
- [🧪 PHY · Movement/Match-Consumer-Akzeptanz](#kapitel-8)
- [🧪 MOV · Regression, Movement Lab & Acceptance](#kapitel-9)
- [📚 Quellen & Belege](#kapitel-10)
- [🧪 NET · QA, Network Laboratory und Regression Gates](#kapitel-11)
- [🧪 SRV · Dedicated Server QA & Acceptance · 06.12.2026](#kapitel-12)
- [🧪 ANM · Animation QA, Benchmarks & Acceptance · 06.12.2026](#kapitel-13)
- [🎮 Bereich 08 · Advanced Gameplay Framework](#kapitel-14)
- [🧪 GPL · Regression und Production Gates](#kapitel-15)
- [🧪 CORE-T01–T34 · Regressionen, Benchmarks und Production Gates](#kapitel-16)
- [🧪 WLD · QA, Regressionen und Production Gates](#kapitel-17)
- [🎧 AUD · QA, Regression & Production Gates](#kapitel-18)
- [🧪 STU · QA, Regressionen und Production Gates · Nemisis](Abnahme-2.md#kapitel-19)

> **🛠️ Fachanalyse 12 · STU ergänzt**
>
> 12/14 Fachbereiche analysiert und dokumentiert; kein Engine-Fertigstellungsgrad. Neuer STU-Abschnitt weiter unten. 45 neue native Tasks offen. Frühere Fachwidgets bleiben historische Momentaufnahmen.

> **🎧 Fachanalyse 11 · AUD ergänzt**
>
> 11/14 Fachbereiche analysiert und dokumentiert; kein Engine-Fertigstellungsgrad. Neuer AUD-Abschnitt weiter unten. 52 neue native Tasks offen; frühere Fachwidgets bleiben historische Momentaufnahmen.

> **🗺️ Fachanalyse 10 · WLD ergänzt**
>
> 10/14 Fachbereiche analysiert und dokumentiert; kein Engine-Fertigstellungsgrad. WLD-Abschnitt in dieser Note weiter unten. Alle neuen Tasks offen; frühere Fachwidgets bleiben historische Momentaufnahmen.

**Gameplay, Match, Movement und Präsentation reproduzierbar prüfen** · Stand **5. Dezember 2026**

- **Prüfbereiche** · 4
- **Verknüpfte QA-Aufgaben** · 6
- **Match-Gate** · 2 echte Clients

**Headless ≠ GPU**  **Abnahme offen**

> **Hinweis**
>
> Headless ist nicht GPU-Akzeptanz. Draft #129 belegt bislang keine remote Landung; #130 benötigt native Gameplay-Aufnahmen.

> **🌐 Fachanalyse 05 · NET jetzt dokumentiert**
>
> Neuer NET-Abschnitt weiter unten. 5 von 14 Bereichen analysiert und dokumentiert; kein Engine-Fertigstellungsgrad. Frühere RND-/AST-/PHY-/MOV-Statuswidgets sind historische Momentaufnahmen. Alle neuen NET-Aufgaben sind offen.

> **🎮 Fachanalyse 08 · GPL ergänzt**
>
> 8/14 Fachbereiche analysiert und dokumentiert. Kein Engine-Fertigstellungsgrad. Neuer GPL-Abschnitt weiter unten; alle neuen Aufgaben offen. Frühere Fachwidgets bleiben historische Momentaufnahmen.

---

<a name="kapitel-1"></a>

## 🤝 Gate A · Vollständiges Facility-Match

Zwei **reale** Clients an einem autoritativen Server.

**Prüfumfang**

- Gleiches Level, Bewegung und Kollision.
- Primary und Sidearm, servervalidierter Schaden, Tod/Respawn und Match-Ende.
- Beide Clients vergleichen HP, Ammo, Score, Timer, Ergebnis und brauchbares Hit-/Audiofeedback.

Wiederholbarer vollständiger Match-Test plus manueller Run. Lokale Bots oder ein unvollständiger 600-Tick-Lauf ersetzen dies nicht.

- [ ] Beide realen Clients verbinden und spawnen
- [ ] Primary/Sidearm, Treffer, Schaden und Respawn
- [ ] HUD-Zustände, Timer, Score und Match-Ende konsistent
- [ ] Vollständigen Test samt Log + manuellem Beleg sichern

### ✅ Match-Test und manueller Run

↳ [NEM · P0 · Reproduzierbaren vollständigen Match-Test erstellen/prüfen](../tasks/BASE.md#nem-7893fa02)
Facility: zwei reale Clients, autoritativer Server; primary/sidearm, Schaden, Tod/Respawn, Match-Ende, HP/Ammo/Score/Timer konsistent. Vorhandene Tests inventarisieren, fehlende Lücken gezielt ergänzen.

↳ [NEM · P0 · Facility mit zwei echten Clients manuell abnehmen](../tasks/BASE.md#nem-e09692a3)
Kompletter realer Durchlauf, nicht lokale Bots. Matchzustand auf beiden Clients vergleichen, Hit-/Audiofeedback, Respawn und Endscreen dokumentieren.

↳ [NEM · P1 · HUD & Match-Replikation vergleichen](../tasks/BASE.md#nem-bf5967c0)
Im echten Match Gesundheit, Munition, Score, Timer, Ergebnis, Hit-/Audiofeedback mit Serverzustand auf beiden Clients vergleichen. Neue Abweichung im Bugregister dokumentieren.

---

<a name="kapitel-2"></a>

## 🏃 Gate B · Movement

Replays auf 60 Hz festhalten (Stop/Reverse, Jump, Slide, Ledge, Wall), bei 30/60/144 Render-Hz vergleichen. Blockierter Ausstieg, schneller Slide→Sprint, Landebuffer/Expiry, Rampen und akute Ecke getrennt. Produktionstuning bleibt unverändert, bis Messungen/Owner-Entscheidung etwas anderes rechtfertigen.

- [ ] Movement: blockierter Mantle / Slide→Sprint / Landebuffer / Rampen
- [ ] 30/60/144 Render-Hz bei festen Simulationsticks vergleichen
- [ ] Blockierten Ausstieg, Landebuffer und Rampen mit Trace belegen

↳ [NEM · P1 · Movement-Lab: Mantle, Slide, Rampen und Kamera](../tasks/BASE.md#nem-f70610b7)
Sechs 60-Hz-Replays und echte Dev-Range-Kante wiederholen: blockierter Ausstieg, Slide→Sprint, Landebuffer-Grenze, Rampen und Camera-Stop. 30/60/144 Render-Hz vergleichen; keine spekulative Tuningänderung.

---

<a name="kapitel-3"></a>

## 🎥 Gate C · First-/Third-Person

Hip/ADS/Sprint/Reload für A1, Project/M4; Handkontakt, Kamerarahmen, Muzzle/Sockets und HUD-Lesbarkeit bei realem Vulkan-Gameplay. Weitere Waffensockets separat prüfen. Draft #129: tatsächliche remote Landetransition aufnehmen. Draft #130: Wandkontakt beim Ein-/Austritt und Unterbrechen, rechte Hand hält Grip. Originale Recovery-Baseline FP26: 270 Frames/1080p je Rig, max. 0,968 mm M4-Kontaktlücke; nicht auf alle Waffen/Routen übertragen.

- [ ] FP: Hip / ADS / Sprint / Reload / Kontakt
- [ ] TP: echte remote Landetransition und Pose

↳ [NEM · P1 · FP26 und Weapon-Sockets im Spiel reviewen](../tasks/BASE.md#nem-c9666f3f)
A1/Project-M4 sowie jeweils relevante weitere Waffen: Hip/ADS/Sprint/Reload, tatsächlicher Handkontakt und HUD. FP26-Belege als Baseline, nicht alle Waffen als abgenommen markieren.

---

<a name="kapitel-4"></a>

## 🗺️ Gate D · Maps & UI

Nysa-3 Save/Reopen/Play Map am gültigen Pin, Collider/Materialien und HUD vergleichen; Facility zuerst, danach Nysa/Helion. Native Screenshots getrennt vom Headless-Lauf.

- [ ] Nysa-3: gespeicherte Map + Collider + Materialien

↳ [NEM · P1 · Nysa-3 Authoring-Roundtrip am Consumer prüfen](../tasks/BASE.md#nem-49af50ae)
Gespeicherte Map aus Studio im Spiel laden: Instanzen, Collider, Materialien, Texturen, Startverhalten und mapbezogene Fehler. Aktuelle Objektzahlen messen statt alte Nysa-Zahlen übernehmen.

---

<a name="kapitel-5"></a>

## 🖥️ Gate E · Renderer-Consumer und Competitive Readability

- [ ] Nysa/Nysa-3 Route, identische Camera/FOV/Resolution und Game/Engine-Pins
- [ ] Cold/Warm Map Load, schnelle Bewegungen und Kamera-Cuts; keine fehlenden kritischen Assets
- [ ] FP Viewmodel, Remote Character, Shadow/LOD und zeitliche Stabilität im Match
- [ ] Rauch, Gegner, Büsche und Sichtblocker über Performance/Balanced/Ultra vergleichbar
- [ ] Echte CPU/GPU Frame Time, P99 und Input-to-present separat erfassen

Die Renderer-Roadmap der Engine enthält die kanonischen technischen Aufgaben. Kein veränderter Produktionspin und keine 165-FPS-Garantie. Der vorhandene Zwei-Client-Match-Gate bleibt eigenständig; späterer 6v6-Lasttest ist ein Entwicklungsziel.

↳ [NEM · P1 · RND-08 · Nemisis-Render-Consumer schrittweise auf Engine-Verträge umstellen](../tasks/RND.md#nem-c7c82d17)
Derselbe native Consumer-Task aus der Development-Liste; keine zweite Aufgabe.

---

<a name="kapitel-6"></a>

## 📦 Gate F · Asset-Loading und Content Compatibility

- [ ] Exakte Engine/Game-SHAs und beide Pins, Content-/Package-/Recipe-Hashes, Gerät und Storage protokollieren.
- [ ] Nysa/Facility cold und warm laden, Loading Screen bleibt bedienbar; Request→Ready, Peak RAM/VRAM messen.
- [ ] Map A abbrechen und B laden, danach A; kein stale publish, kein unbounded cache.
- [ ] Shared geometry bei verschiedenen Material-/Tiling-Overrides, Collider und Surface-IDs bleiben korrekt.
- [ ] T0 Match-Critical: Kollision/Hitbox-/Query-Daten, Gegner und essentielle Items vollständig bereit, bevor Match startet.
- [ ] Schnelle Traversal-Route/180° Drehungen und Memory Pressure, keine gameplayrelevanten fehlenden Objekte.
- [ ] Server-only Package und Client-Gameplay-Content-Hash abgleichen; Texture-LOD ändert keine Autorität.
- [ ] Nysa-3 Save/Open/Play und vollständigen Match-Gate mit RND-08 Frame-Time-Bericht vergleichen.

↳ [NEM · P0 · AST-09 · AST-P06 · Game-Asset-Loading an gemeinsame Engine-Verträge migrieren](../tasks/AST.md#nem-04d2ce63)
AST-P06 · Game Asset Loading Consumer-Gate.

↳ [NEM · P1 · Nysa-3 Authoring-Roundtrip am Consumer prüfen](../tasks/BASE.md#nem-49af50ae)
Bestehender Nysa-3 Authoring-Roundtrip.

↳ [ENG · P0 · AST-10 · Content-Produktionsgates, Clean Checkout und Stress-Matrix abnehmen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AST.md#eng-6fbcbb19)
Gemeinsame Content-Production-Acceptance; kein bestandener Test durch diese Planung.

---

<a name="kapitel-7"></a>

## 🧪 Testablauf und Protokoll

- **Verknüpfte QA-Aufgaben abgeschlossen (0/6)** · 0 %

*Momentaufnahme der verknüpften Tasks; kein Gesamtfortschritt. Bei Statusänderungen abgleichen.*

`cmake --preset ci-headless-linux` → `cmake --build --preset ci-headless-linux` → `ctest --preset ci-headless-linux` (Windows entsprechend dokumentierter Preset). Graphischer Playtest: `playtest-vulkan`, `nemisis_game --game`. GPU-Test benötigt echtes Vulkan-Backend.

**Runlog:** Datum · Game-SHA · Engine-SHA · OS/GPU/Backend · Preset · Map · Route · Erwartet/Ist · Artifacts · Testergebnis · nächste Aktion.

> **Performance-Referenz**
>
> Helion-Ziel: 165 FPS bei 1080p (6,06 ms Framebudget). Kein aktueller Messwert. Messungen mit Hardware, Auflösung, identischer Route, Median und P95.

### ✅ Lauf abschließen

- [ ] Game- und Engine-SHA festgehalten
- [ ] Backend, Gerät und Preset dokumentiert
- [ ] Log oder Screenshot dem Ergebnis zugeordnet

---

<a name="kapitel-8"></a>

## 🧪 PHY · Movement/Match-Consumer-Akzeptanz

- [ ] Legacy 60-Hz Movement-Replays inklusive Corner, Slide, Mantle, Rampen und Camera-Stop
- [ ] Stand/Crouch/Slide-Ende unter Decke, Feet-Origin und confirmed camera travel
- [ ] Moving wall, linear/rotating support, dt und start/target pose parity
- [ ] Range/Match: kanonische statische Query-Geometry, errors vs valid misses
- [ ] 12-player state/contacts, Collision Revision, Prediction numerics und Tick budget
- [ ] Zwei reale Clients / 6v6, headless und visual/Owner-Gates getrennt
- [ ] Authored Map/Spawn/Proxies + server-only collision package, no-render dependency

Gemeinsame PHY-QA-Matrix in Novacore. Current match server 60 Hz; 120/128 Hz benchmark only. P99 Zielvorschläge 0,20 ms local character und 1,50 ms für zwölf server characters; keine Messwerte. Gleiche Engine/Game-Pin-, Asset-Hash-, OS/Compiler- und Trace-Kette; keine Gameplay-/Network-Akzeptanz aus einem grünen Headless-Test ableiten.

↳ [NEM · P1 · Movement-Lab: Mantle, Slide, Rampen und Kamera](../tasks/BASE.md#nem-f70610b7)
Gemeinsame kanonische Aufgabe · vorhandenen Status und zugehörige Abnahmekriterien erhalten.

↳ [NEM · P0 · Reproduzierbaren vollständigen Match-Test erstellen/prüfen](../tasks/BASE.md#nem-7893fa02)
Gemeinsame kanonische Aufgabe · vorhandenen Status und zugehörige Abnahmekriterien erhalten.

↳ [NEM · P0 · Facility mit zwei echten Clients manuell abnehmen](../tasks/BASE.md#nem-e09692a3)
Gemeinsame kanonische Aufgabe · vorhandenen Status und zugehörige Abnahmekriterien erhalten.

↳ [NEM · P0 · PHY-10 · Authored Collision Proxy Roundtrip und gemeinsamen Facility-Motor integrieren](../tasks/PHY.md#nem-2383a676)
Game konsumiert gekochte Collider/Query Assets aus Engine und authored world; keine automatische unsichtbare Kollision für Deko. Spawn Clearance über echte Query. Gemeinsame Engine Stance/Support/ResolvedMotion schrittweise in FacilityMotor, GameApp/MatchArena/Prediction. Stance-aware Proxy nur nach Vertrag; alte World JSON kompatibel halten.
Abnahme: Nysa/Helion authored map mit explizitem Proxy, Wand/Öffnung, Rotationen; Kein voreiliger Produktionspin-Wechsel; bestehender Nysa-Roundtrip bleibt Acceptance.

↳ [ENG · P0 · PHY-11 · Physics Production Acceptance und Server-/Movement-/SDK-Gates abnehmen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-4082939a)
Gemeinsames Engine-Produktionsgate, tatsächliche Match- und Owner-Nachweise erforderlich.

---

<a name="kapitel-9"></a>

## 🧪 MOV · Regression, Movement Lab & Acceptance

**Baseline und Zielbudgets getrennt.** Die folgenden Tests sind geplant. Vorhandene Tests sind im Audit gelesen, nicht frisch ausgeführt. Historische Testnachweise bleiben unberührt.

- **Vorhandene Movement-Replay-Datei** · ~921 Zeilen
- **Simulations-Baseline** · 60 Hz
- **Renderer-Ziel** · 165 FPS
- **Neue Repros ausgeführt** · 0

### 🔎 Bestehende Tests erhalten und erneut ausführen

`movement_replay_tests.cpp` deckt Sprint, Ground Acceleration, Friction, Jump/DoubleJump/HoloStep, Coyote, Jump Buffer, Landing Jump, Dash Cooldown, Slide Duration/Steering/Boost, Wallrun/Grace/mirrored panels, Mantle, Crouch, Air Control, buffered Landing Slide, Replay Stability und Config ab. `input_command_tests.cpp` enthält Mouse Counts über 30/60/144/240 FPS, edge carry, mixed look, short trigger taps und slot policy. `player_camera_rig_tests.cpp` prüft confirmed camera travel, eye height, immediate view, FOV/ADS, bounded sway, landing/roll/reduced motion. `greybox_collision_tests.cpp` testet low passage, wall, ramp, fast sweeps und support. Prediction History und Match Tests gesondert. Bestehende Sprint-Slide-Jump Replay 30/60/144 nutzt nextTick-basierte synthetische Eingaben; kein realer zeitgestempelter Hardwaretest.

↳ [NEM · P1 · Movement-Lab: Mantle, Slide, Rampen und Kamera](../tasks/BASE.md#nem-f70610b7)
Bestehende native Aufgabe bleibt kanonisch; siehe ergänzten MOV-Integrationsvertrag im Task.

↳ [ENG · P1 · KCC/Jolt/Sandbox-Regression prüfen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/BASE.md#eng-bfb8e6c0)
Bestehende native Aufgabe bleibt kanonisch; siehe ergänzten MOV-Integrationsvertrag im Task.

↳ [NEM · P0 · MOV-00 · MOV-P01 · Movement-/Input-/Camera-Baseline mit echten Tick-Traces erfassen](../tasks/MOV.md#nem-82340e6a)
Auf unverändertem Build die vorhandenen Replays und Dev-Range-Routen erfassen. Tickweise Input-ID/Alter, gewünschte/Pre-Collision/Confirmed Velocity, Mode/Support, Ability-Timer, Collision-Korrektur, Kamera-Pose und Profile-Hash aufzeichnen. Separat Legacy Floor, authored und Match vergleichen. Baseline ohne Tuningänderung.

---

### 🧬 Konkrete Testmatrix MOV-T01 bis MOV-T25

**MOV-T01 · Sprint / Tactical Sprint**

Single Shift vs. Double Tap, Keyboard und Controller, config/UI roundtrip; getrennte Zielgeschwindigkeiten.

- [ ] Baseline/Repro
- [ ] Kandidat/Regression
- [ ] Ergebnis und Trace dokumentiert

↳ [NEM · P0 · MOV-07 · MOV-P05 · Nemisis Sprint/Tactical Sprint, Slide/Dash und Settings wirksam anbinden](../tasks/MOV.md#nem-03135b37)
Zu prüfender Fall: Single Shift vs. Double Tap, Keyboard und Controller, config/UI roundtrip; getrennte Zielgeschwindigkeiten.

**MOV-T02 · Dash Facing**

Idle Dash bei yaw 0/90/180/270°, geneigtem Blick, Null-Input; gewählte Richtung korrekt.

- [ ] Baseline/Repro
- [ ] Kandidat/Regression
- [ ] Ergebnis und Trace dokumentiert

↳ [NEM · P0 · MOV-01 · MOV-P03a · Speed Cap vor Displacement und Dash-Facing absichern](../tasks/MOV.md#nem-9036edb2)
Zu prüfender Fall: Idle Dash bei yaw 0/90/180/270°, geneigtem Blick, Null-Input; gewählte Richtung korrekt.

**MOV-T03 · Ground Dash Duration**

Grounded, Landung und Step-up; Active Ability Timer bis vorgesehenes Ende/ausdrücklichen Cancel.

- [ ] Baseline/Repro
- [ ] Kandidat/Regression
- [ ] Ergebnis und Trace dokumentiert

↳ [NEM · P0 · MOV-05 · Dash Ability Duration, Richtung, Impuls und Ground/Air-Policy finalisieren](../tasks/MOV.md#nem-815664c6)
Zu prüfender Fall: Grounded, Landung und Step-up; Active Ability Timer bis vorgesehenes Ende/ausdrücklichen Cancel.

**MOV-T04 · Air Dash Support**

Dash in Luft und über Kante; kein falscher Coyote/Jump Refresh.

- [ ] Baseline/Repro
- [ ] Kandidat/Regression
- [ ] Ergebnis und Trace dokumentiert

↳ [NEM · P0 · MOV-02 · MOV-P04 · Support, Locomotion, Stance, Traversal und Ability State entkoppeln](../tasks/MOV.md#nem-386832c1)
Zu prüfender Fall: Dash in Luft und über Kante; kein falscher Coyote/Jump Refresh.

**MOV-T05 · Pre-Integration Velocity Cap**

Gleichgerichteter Dash aus 8,6 m/s; requested displacement ≤13/60 m ohne externe Bewegung, pre/post velocity trace.

- [ ] Baseline/Repro
- [ ] Kandidat/Regression
- [ ] Ergebnis und Trace dokumentiert

↳ [NEM · P0 · MOV-01 · MOV-P03a · Speed Cap vor Displacement und Dash-Facing absichern](../tasks/MOV.md#nem-9036edb2)
Zu prüfender Fall: Gleichgerichteter Dash aus 8,6 m/s; requested displacement ≤13/60 m ohne externe Bewegung, pre/post velocity trace.

**MOV-T06 · Diagonal Input Rotation**

360° yaw sweep; unit-disk magnitude, richtungstreu und finite.

- [ ] Baseline/Repro
- [ ] Kandidat/Regression
- [ ] Ergebnis und Trace dokumentiert

↳ [NEM · P0 · MOV-01 · MOV-P03b · Lokale Eingaben vor World-Rotation normalisieren](../tasks/MOV.md#nem-eecea75a)
Zu prüfender Fall: 360° yaw sweep; unit-disk magnitude, richtungstreu und finite.

**MOV-T07 · Oblique Wall / Corner**

Tangentiales Momentum und blockierende Normalen, RampWall, zweite Wand beim Wallrun.

- [ ] Baseline/Repro
- [ ] Kandidat/Regression
- [ ] Ergebnis und Trace dokumentiert

↳ [NEM · P0 · MOV-01 · MOV-P03c · Gemeinsame PHY Contact Response im Game konsumieren](../tasks/MOV.md#nem-dbaaf5be)
Zu prüfender Fall: Tangentiales Momentum und blockierende Normalen, RampWall, zweite Wand beim Wallrun.

**MOV-T08 · Authored Landing / Grounding**

Legacy vs. erhöhte authored Plattform; gleiche Coyote/Buffer-/Timer-Regeln, Landing-to-Slide.

- [ ] Baseline/Repro
- [ ] Kandidat/Regression
- [ ] Ergebnis und Trace dokumentiert

↳ [NEM · P0 · MOV-01 · Ground-/Air-Timer und Landing-Buffer aus bestätigtem Support ableiten](../tasks/MOV.md#nem-33838504)
Zu prüfender Fall: Legacy vs. erhöhte authored Plattform; gleiche Coyote/Buffer-/Timer-Regeln, Landing-to-Slide.

**MOV-T09 · Wallrun auf unterschiedlichen Ebenen**

Welt-Y-unabhängige Ground Clearance, mirrored panels, segmentation/grace/detach.

- [ ] Baseline/Repro
- [ ] Kandidat/Regression
- [ ] Ergebnis und Trace dokumentiert

↳ [NEM · P1 · MOV-05 · MOV-P08d · Wallrun Contact Frame, Continuity und Wall Jump Policy](../tasks/MOV.md#nem-d06cc21a)
Zu prüfender Fall: Welt-Y-unabhängige Ground Clearance, mirrored panels, segmentation/grace/detach.

**MOV-T10 · HoloStep mit Collision Correction**

Release/flight/crossing/radius/age/charge, blockierter oder korrigierter Fußpfad.

- [ ] Baseline/Repro
- [ ] Kandidat/Regression
- [ ] Ergebnis und Trace dokumentiert

↳ [NEM · P1 · MOV-04 · MOV-P08b · HoloStep als eigene bestätigte Movement Ability extrahieren](../tasks/MOV.md#nem-e3422e53)
Zu prüfender Fall: Release/flight/crossing/radius/age/charge, blockierter oder korrigierter Fußpfad.

**MOV-T11 · Mehrere Input Edges**

Zwei Press/Release-Paare, ordered event IDs, mouse+actions in demselben Frame, no lost/duplicated events im definierten Profil.

- [ ] Baseline/Repro
- [ ] Kandidat/Regression
- [ ] Ergebnis und Trace dokumentiert

↳ [NEM · P0 · MOV-07 · MOV-P02b · Game Command Timeline auf Event-Sequenzen migrieren](../tasks/MOV.md#nem-649efa77)
Zu prüfender Fall: Zwei Press/Release-Paare, ordered event IDs, mouse+actions in demselben Frame, no lost/duplicated events im definierten Profil.

**MOV-T16 · Late Look**

Pending local view, tick consume, pitch clamp/yaw wrap, focus/respawn/reconcile; exakt einmal.

- [ ] Baseline/Repro
- [ ] Kandidat/Regression
- [ ] Ergebnis und Trace dokumentiert

↳ [NEM · P0 · MOV-08 · MOV-P09a · Predicted Aim und High-frequency Presentation Look trennen](../tasks/MOV.md#nem-62b6d493)
Zu prüfender Fall: Pending local view, tick consume, pitch clamp/yaw wrap, focus/respawn/reconcile; exakt einmal.

**MOV-T18 · Profile Mismatch**

Training/Match profile parity, fingerprint mismatch vor Matchbeginn, no local sensitivity in authority.

- [ ] Baseline/Repro
- [ ] Kandidat/Regression
- [ ] Ergebnis und Trace dokumentiert

↳ [NEM · P0 · MOV-09 · MOV-P07b · Gemeinsame Training-/Match-Profile und Compatibility Gate anbinden](../tasks/MOV.md#nem-7f40aa9a)
Zu prüfender Fall: Training/Match profile parity, fingerprint mismatch vor Matchbeginn, no local sensitivity in authority.

**MOV-T20 · Stance / Slide Exit**

Niedrige Decke, stand-up, landing, capsule/eye/hitbox parity.

- [ ] Baseline/Repro
- [ ] Kandidat/Regression
- [ ] Ergebnis und Trace dokumentiert

↳ [NEM · P0 · MOV-04 · Bestätigte Stance Height und Landing Events in Nemisis übernehmen](../tasks/MOV.md#nem-9a71f2a1)
Zu prüfender Fall: Niedrige Decke, stand-up, landing, capsule/eye/hitbox parity.

**MOV-T22 · Presentation / Reduced Motion**

Confirmed travel, camera correction, pose age, FOV/aspect, individual effects, simulation state unverändert.

- [ ] Baseline/Repro
- [ ] Kandidat/Regression
- [ ] Ergebnis und Trace dokumentiert

↳ [NEM · P1 · MOV-08 · Camera Feel, FOV/ADS und Reduced-Motion Profile ausbauen](../tasks/MOV.md#nem-92a725c2)
Zu prüfender Fall: Confirmed travel, camera correction, pose age, FOV/aspect, individual effects, simulation state unverändert.

**MOV-T25 · Pending Commands / Loss**

120 Pending limit, ack/gap/late/reorder, bounded queues, server/client trace; Netzcode-Gate ausstehend.

- [ ] Baseline/Repro
- [ ] Kandidat/Regression
- [ ] Ergebnis und Trace dokumentiert

↳ [NEM · P0 · MOV-09 · Kanonischen Movement State und vollständige Prediction Serialization migrieren](../tasks/MOV.md#nem-9b0d04d7)
Zu prüfender Fall: 120 Pending limit, ack/gap/late/reorder, bounded queues, server/client trace; Netzcode-Gate ausstehend.

---

### 📊 Hardware- und Workload-Matrix

| Dimension | Stufen |
| --- | --- |
| Render | 30, 60, 144, 165, 240 FPS |
| Simulation | 60 Baseline, 120/128 Hz Kandidaten |
| Frame Hitches | 0, 100, 250 ms definierte Injektion |
| Devices | Maus, Keyboard, mehrere Gamepads, Focus/Disconnect |
| World | Legacy, Greybox, authored, gekochte Collision |
| Surface | Flat, Ramp, Low Traction, Moving Support |
| Network | Local, loss/jitter/latency (NET-Gates) |
| Build | MSVC, Clang, GCC soweit unterstützt; headless/native |
| Presentation | Full / Reduced / Disabled FX |

Movement Lab: Acceleration Track, Direction Change Course, Jump Lab, Slide/Ramp, Wallrun, Traversal Course und Input Laboratory. Dieselben Fixtures in Headless und Studio, realer Dev Range/Facility/Nysa/Helion-Consumer zusätzlich. Keine zweite Test-World ohne gemeinsamen Collision/Profile Hash.

- **Input Processing** · ≤0,10 ms | P99/pump, Ziel
- **Local Motor Policy** · ≤0,10 ms | P99/tick, ohne collision
- **PHY Local Character** · ≤0,20 ms | vorhandenes PHY-Ziel
- **Camera Update** · ≤0,10 ms | P99, Ziel
- **Lost valid Input Edges / duplicate counts** · 0 | definierte Trace-Fälle
- **Duplicate Ability Events** · 0 | definierte Replay-Fälle

Budgets sind Vorschläge; referenzhardware und Workload festlegen, Median/P95/P99/max und CPU/GPU getrennt messen. 165 FPS ≈6,06 ms pro dargestelltem Frame, 60 Hz≈16,67 ms pro Tick. 120/128 Hz separat messen, nicht aus FPS ableiten. Software Trace: SDL timestamp → pump → consume → Movement/Physics → Camera → submit/present. Physisches Input-to-Photon mit Hochgeschwindigkeitskamera oder Messhardware, kein Ersatz durch GPU-Timestamp.

- [ ] Exakte Revision, Compiler, Profile, Map, Hardware, Render-/Tickrate sichern
- [ ] Synthetische und echte Input-Ereignisse getrennt prüfen
- [ ] 6v6 / Netzfehler / Snapshot- und Queue-Gates mit NET abstimmen
- [ ] Native Studio/SDK/Headless und Hardware getrennt belegen
- [ ] Owner-Spielgefühl und visuelle FP-Akzeptanz

↳ [NEM · P0 · MOV-11 · Movement Production Acceptance mit Input-, Camera-, Match- und Owner-Gates abnehmen](../tasks/MOV.md#nem-9c8f3d71)
Vollständige Regression, Software Input Latency und physische Input-to-Photon-Messung, echte Keyboard/Maus/Gamepad, 30/60/144/165/240 render, 60 baseline und 120/128 candidates; 12-player Match mit PHY/NET Gates. Hardware/Build/Map/Profile exact, P50/P95/P99 und first divergence. Owner-Spielgefühl separat.

↳ [ENG · P0 · PHY-11 · Physics Production Acceptance und Server-/Movement-/SDK-Gates abnehmen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-4082939a)
Bestehende native Aufgabe bleibt kanonisch; siehe ergänzten MOV-Integrationsvertrag im Task.

↳ [NEM · P0 · Reproduzierbaren vollständigen Match-Test erstellen/prüfen](../tasks/BASE.md#nem-7893fa02)
Bestehende native Aufgabe bleibt kanonisch; siehe ergänzten MOV-Integrationsvertrag im Task.

---

<a name="kapitel-10"></a>

## 📚 Quellen & Belege

- [#118](https://github.com/YoungJibbit95/Nemisis/pull/118)
- [#121](https://github.com/YoungJibbit95/Nemisis/pull/121)
- [#122](https://github.com/YoungJibbit95/Nemisis/pull/122)
- [#127](https://github.com/YoungJibbit95/Nemisis/pull/127)
- [#131](https://github.com/YoungJibbit95/Nemisis/pull/131)
- [README.md](https://github.com/YoungJibbit95/Nemisis/blob/main/README.md)
- [docs/recovery/ROADMAP.md](https://github.com/YoungJibbit95/Nemisis/blob/main/docs/recovery/ROADMAP.md)
- [docs/recovery/PROGRESS.md](https://github.com/YoungJibbit95/Nemisis/blob/main/docs/recovery/PROGRESS.md)
- [#129](https://github.com/YoungJibbit95/Nemisis/pull/129)
- [#130](https://github.com/YoungJibbit95/Nemisis/pull/130)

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

- [movement_replay_tests.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/movement_replay_tests.cpp)
- [input_command_tests.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/input_command_tests.cpp)
- [player_camera_rig_tests.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/player_camera_rig_tests.cpp)
- [greybox_collision_tests.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/greybox_collision_tests.cpp)
- [prediction_history_tests.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/prediction_history_tests.cpp)
- [CharacterMotorReplay.cpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/physics/replay/CharacterMotorReplay.cpp)
- [physics_kcc_tests.cpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tests/physics_kcc_tests.cpp)

---

<a name="kapitel-11"></a>

## 🧪 NET · QA, Network Laboratory und Regression Gates

**Testplan · kein neuer ausgeführter Lauf.** Alle nachfolgenden Checkboxen sind neue offene Prüfschritte, nicht bestehender GitHub-Status.

- **Neue NET-Regressionen gesamt** · 24
- **Neue Testausführungen** · 0
- **Historische Match-Baseline** · 22.11.2026

### 🧪 Vorhandene Consumer-Suites

`match_codec_tests.cpp`, `match_rules_tests.cpp`, `match_lobby_timeout_tests.cpp`, `prediction_history_tests.cpp`, `hosted_match.py`, `local_facility_duel.py`. Max 216000 Counters und <=1200 B, Rewind/Life, Lobby Ready/Rotation, real UDP Probes. `tools/match_test_network.py` verwirft jedes 11./13. Datagramm (ca. 9,1/7,7 %), hält standardmäßig 30–36 ms je Richtung, seeded 20–46 ms. Seed/Relay Hold/Reorder/Drops erfassen.

### 🧪 NET-T01–24 · Acceptance Matrix

| ID | Test | Soll |
| --- | --- | --- |
| NET-T01 | Einzelner fehlender Command | Gap kontrolliert; Server Tick bleibt autoritativ; späterer Zustand erreicht normales Backlog-Level. |
| NET-T02 | Mehrere fehlende Commands / Burst | Kein dauerhaft wachsender Rückstau bei wiederhergestellter Verbindung. |
| NET-T03 | Doppelte Commands | Eine erlaubte Aktion exakt einmal, kein Look-/Edge-Repeat. |
| NET-T04 | Umgeordnete Commands | Definierte Ausführungsreihenfolge und ACKs; veraltete Eingaben behandelt. |
| NET-T05 | Pending Queue Overflow | Expliziter Recovery State, bounded replay und kontrollierter Resync. |
| NET-T06 | Sequence Wrap | Stabile Ordnung innerhalb gültiger Session; kein übergreifender Epoch-Fehler. |
| NET-T07 | Verlorene Baseline | Keyframe/ACK Recovery; spätere States rekonstruierbar. |
| NET-T08 | Delta mit falscher Baseline | Keine fehlerhafte Veröffentlichung. |
| NET-T09 | Verspätetes Datagramm alter Session | Epoch/Lifecycle-Trennung, kein alter State Commit. |
| NET-T10 | Fractional Rewind | Korrekte historische Zeit, bounded policy und Discontinuities. |
| NET-T11 | Abweichende Player Life | Keine alte Gameplay-Auswirkung auf neue Life ID. |
| NET-T12 | Playback Underrun | Bounded Recovery, age/underrun stats. |
| NET-T13 | Schnelle Stance-/Traversal-Änderung | Gameplay Pose und sichtbare Pose zeitlich konsistent. |
| NET-T14 | Rampen-Occlusion | Gemeinsame kanonische Collision Query, bewusst abweichende Proxies klassifiziert. |
| NET-T15 | Beweglicher Collider | Historische Query ohne Mutation der aktuellen World. |
| NET-T16 | Simultane Gameplay-Ereignisse | Definierte Konflikt- und Score-Auflösung auch bei Slot-Permutation. |
| NET-T17 | Reconciliation Replay | Keine doppelten Gameplay-/Presentation-Events. |
| NET-T18 | Profile Mismatch | Inkompatiblen Matchzustand vor Ready/Playing erkennen. |
| NET-T19 | Malformed Packets | Kontrollierte Ablehnung, kein unbounded Allocation/State Commit. |
| NET-T20 | Reduziertes Payload Budget | Gültige Paketgrößen und Recovery. |
| NET-T21 | Congestion | Begrenzte Queues und Send Rates, aktuelle essentielle Daten. |
| NET-T22 | Verbindungsunterbrechung | Expliziter Lifecycle und Recovery-/Reconnect-Gate. |
| NET-T23 | Zwölf Spieler, mehrstündig | Ressourcen und Tickzeiten innerhalb nachgewiesener Budgets. |
| NET-T24 | Cross-platform Replay | Konsistente autoritative Simulationsverträge. |

### NET-T01 · Einzelner fehlender Command

**Soll:** Gap kontrolliert; Server Tick bleibt autoritativ; späterer Zustand erreicht normales Backlog-Level.

- [ ] Exakte Revision/Map/Build/Seed festgehalten
- [ ] Tatsächliche Trace-Ergebnisse dokumentiert
- [ ] Regression und Consumer-Gate bestanden

↳ [NEM · P0 · NET-01 · NET-P02b · Match Command Gaps und Pending-Queue-Recovery korrigieren](../tasks/NET.md#nem-dbe38394)
Zugehörige kanonische Aufgabe.

### NET-T02 · Mehrere fehlende Commands / Burst

**Soll:** Kein dauerhaft wachsender Rückstau bei wiederhergestellter Verbindung.

- [ ] Exakte Revision/Map/Build/Seed festgehalten
- [ ] Tatsächliche Trace-Ergebnisse dokumentiert
- [ ] Regression und Consumer-Gate bestanden

↳ [NEM · P0 · NET-01 · NET-P02b · Match Command Gaps und Pending-Queue-Recovery korrigieren](../tasks/NET.md#nem-dbe38394)
Zugehörige kanonische Aufgabe.

### NET-T05 · Pending Queue Overflow

**Soll:** Expliziter Recovery State, bounded replay und kontrollierter Resync.

- [ ] Exakte Revision/Map/Build/Seed festgehalten
- [ ] Tatsächliche Trace-Ergebnisse dokumentiert
- [ ] Regression und Consumer-Gate bestanden

↳ [NEM · P0 · NET-05 · NET-P07b · Match Prediction auf gemeinsame Replay-/ACK-Verträge migrieren](../tasks/NET.md#nem-5043cff8)
Zugehörige kanonische Aufgabe.

### NET-T10 · Fractional Rewind

**Soll:** Korrekte historische Zeit, bounded policy und Discontinuities.

- [ ] Exakte Revision/Map/Build/Seed festgehalten
- [ ] Tatsächliche Trace-Ergebnisse dokumentiert
- [ ] Regression und Consumer-Gate bestanden

↳ [NEM · P0 · NET-09 · NET-P04b · Serverseitig validierte Rewind-Time- und Fairness-Policy](../tasks/NET.md#nem-240b4e32)
Zugehörige kanonische Aufgabe.

### NET-T13 · Schnelle Stance-/Traversal-Änderung

**Soll:** Gameplay Pose und sichtbare Pose zeitlich konsistent.

- [ ] Exakte Revision/Map/Build/Seed festgehalten
- [ ] Tatsächliche Trace-Ergebnisse dokumentiert
- [ ] Regression und Consumer-Gate bestanden

↳ [NEM · P1 · NET-10 · NET-P09 · Gameplay-Hitbox-Rig/Gameplay-Pose als Match-Consumer integrieren](../tasks/NET.md#nem-62c563a0)
Zugehörige kanonische Aufgabe.

### NET-T14 · Rampen-Occlusion

**Soll:** Gemeinsame kanonische Collision Query, bewusst abweichende Proxies klassifiziert.

- [ ] Exakte Revision/Map/Build/Seed festgehalten
- [ ] Tatsächliche Trace-Ergebnisse dokumentiert
- [ ] Regression und Consumer-Gate bestanden

↳ [NEM · P0 · PHY-09 · PHY-P03 Consumer · Range/Match auf gemeinsame World Queries migrieren](../tasks/PHY.md#nem-f82fb27b)
Zugehörige kanonische Aufgabe.

### NET-T15 · Beweglicher Collider

**Soll:** Historische Query ohne Mutation der aktuellen World.

- [ ] Exakte Revision/Map/Build/Seed festgehalten
- [ ] Tatsächliche Trace-Ergebnisse dokumentiert
- [ ] Regression und Consumer-Gate bestanden

↳ [NEM · P1 · NET-10 · Historische kinematische und kritische World-Collider im Match nutzen](../tasks/NET.md#nem-cfe5a12a)
Zugehörige kanonische Aufgabe.

### NET-T16 · Simultane Gameplay-Ereignisse

**Soll:** Definierte Konflikt- und Score-Auflösung auch bei Slot-Permutation.

- [ ] Exakte Revision/Map/Build/Seed festgehalten
- [ ] Tatsächliche Trace-Ergebnisse dokumentiert
- [ ] Regression und Consumer-Gate bestanden

↳ [NEM · P0 · NET-10 · Simultaneous Gameplay Resolution als explizite Match-Regel definieren](../tasks/NET.md#nem-3202f4a6)
Zugehörige kanonische Aufgabe.

### NET-T17 · Reconciliation Replay

**Soll:** Keine doppelten Gameplay-/Presentation-Events.

- [ ] Exakte Revision/Map/Build/Seed festgehalten
- [ ] Tatsächliche Trace-Ergebnisse dokumentiert
- [ ] Regression und Consumer-Gate bestanden

↳ [NEM · P1 · NET-05 · Autoritative Gameplay Event IDs und Prediction-/Feedback-Dedup integrieren](../tasks/NET.md#nem-281b54ec)
Zugehörige kanonische Aufgabe.

### NET-T18 · Profile Mismatch

**Soll:** Inkompatiblen Matchzustand vor Ready/Playing erkennen.

- [ ] Exakte Revision/Map/Build/Seed festgehalten
- [ ] Tatsächliche Trace-Ergebnisse dokumentiert
- [ ] Regression und Consumer-Gate bestanden

↳ [NEM · P0 · NET-03 · Match Compatibility Manifest und Ready-/Lifecycle-Integration](../tasks/NET.md#nem-5f802b07)
Zugehörige kanonische Aufgabe.

### NET-T23 · Zwölf Spieler, mehrstündig

**Soll:** Ressourcen und Tickzeiten innerhalb nachgewiesener Budgets.

- [ ] Exakte Revision/Map/Build/Seed festgehalten
- [ ] Tatsächliche Trace-Ergebnisse dokumentiert
- [ ] Regression und Consumer-Gate bestanden

↳ [NEM · P0 · NET-12 · NET-P10d · Match/WAN/Fairness- und Langzeit-Abnahme durchführen](../tasks/NET.md#nem-ab36ad4a)
Zugehörige kanonische Aufgabe.

### 🌐 Network Condition Matrix · Vorschlag

| Profil | RTT | Jitter | Loss |
| --- | ---: | ---: | ---: |
| Local | lokal | minimal | 0 % |
| LAN | 5 ms | 1 ms | 0 % |
| Good | 30 ms | 5 ms | 0,1 % |
| Typical candidate | 60 ms | 10 ms | 1 % |
| High | 120 ms | 20 ms | 2 % |
| Congested | 150 ms | 40 ms | 5 % |
| Burst / asymmetric / outage | variabel | variabel | kontrolliert |

Diese Werte sind synthetische Testprofile, keine Aussage über reale Nutzerverbindungen.

### 📈 Historischer Benchmark (kein neuer Run)

- **P50 (22.11.2026)** · 0,6 ms
- **P95** · 3,0 ms
- **P99** · 7,4 ms
- **Maximum** · 36,406 ms
- **Über 16,67 ms** · 7 / 1200 Ticks
- **Snapshot payload je Client** · 29.443 B/s
- **Max datagram** · 982 B

Windows 11 / Ryzen 5 5500 / MSVC Release / 12 lokale Clients / Dev Range. 22.11.2026, [PROGRESS.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/PROGRESS.md#L1449-L1467). Nicht erneut ausgeführt. Neue Ziele P99 decode 0,5 ms, encode 1 ms/12 Clients, history query 0,5 ms, normal replay ~1 ms, 60-Hz full tick ≤8 ms (Vorschläge). Kein Beleg für 120/128 Hz.

↳ [NEM · P0 · NET-00 · NET-P01 · Historische 6v6-Baseline mit heutiger Revision wiederholen](../tasks/NET.md#nem-801e51af)
NET-P01 · Historische 6v6-Baseline mit heutiger Revision wiederholen

↳ [ENG · P0 · NET-12 · NET-P10c · Transport-/Replication-/History-Contract Acceptance](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/NET.md#eng-4214c5aa)
NET-P10c · Transport-/Replication-/History-Contract Acceptance

↳ [NEM · P0 · NET-12 · NET-P10d · Match/WAN/Fairness- und Langzeit-Abnahme durchführen](../tasks/NET.md#nem-ab36ad4a)
NET-P10d · Match/WAN/Fairness- und Langzeit-Abnahme durchführen

- [ ] Headless und lokale UDP-Tests getrennt von physischem LAN/WAN
- [ ] Exakte Engine/Game-/Consumer-Pin und Build-Konfiguration
- [ ] Mehrstündige Sessions, Memory Pressure, Cross-platform, Security Review
- [ ] Echte zwei Clients, Map/6v6-Scope und Owner-Fairness separat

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

## 🧪 SRV · Dedicated Server QA & Acceptance · 06.12.2026

**Vorhandene Nachweise und geplante Tests strikt trennen.**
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

### 📋 SRV-T01–28 · Reproduktionsmatrix (neue Tests offen)

---

### SRV-T01 · Engine Headless Runtime

**Fixture:** Scaffold N Ticks, Fake Clock und echter Consumer ohne Renderframe; prüfen onStartup/onShutdown exakt einmal.

**Oracle / Soll:** Exakte Tickzahl, kontrollierter Exit, kein Window/GPU; Legacy-Consumer weiterhin gültig.

- [ ] Fixture und exakte Revision/Hardware/Seed festhalten
- [ ] Positiv- und Negativkontrolle ausführen
- [ ] Log/State/Deadline/Resource Evidence speichern und reviewen

↳ [ENG · P0 · SRV-01 · SRV-P02a · Novacore Server-Scaffold als tickbasierten Headless Smoke korrigieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-a91d1c42)
SRV-T01 · Exakte Tickzahl, kontrollierter Exit, kein Window/GPU; Legacy-Consumer weiterhin gültig.

↳ [ENG · P0 · SRV-01 · SRV-P02b · Generische Dedicated Runtime mit Simulation Delegate entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-ecf5761f)
SRV-T01 · Exakte Tickzahl, kontrollierter Exit, kein Window/GPU; Legacy-Consumer weiterhin gültig.

↳ [NEM · P0 · SRV-01 · SRV-P03a · HostedRound mechanisch in Runtime-, Match- und Transport-Verantwortungen schneiden](../tasks/SRV.md#nem-d028d569)
SRV-T01 · Exakte Tickzahl, kontrollierter Exit, kein Window/GPU; Legacy-Consumer weiterhin gültig.

---

### SRV-T02 · Fixed Tick Rate

**Fixture:** 60-Hz-Baseline plus 90/120/128 als getrennte Profile, non-divisible durations und Rundungsgrenzen.

**Oracle / Soll:** Beabsichtigte Match/Respawn/Rewind-Zeit bleibt gleich; dt konstant; inkompatibles Profil abgelehnt.

- [ ] Fixture und exakte Revision/Hardware/Seed festhalten
- [ ] Positiv- und Negativkontrolle ausführen
- [ ] Log/State/Deadline/Resource Evidence speichern und reviewen

↳ [ENG · P0 · SRV-02 · SRV-P02c · Absoluten Fixed-Tick Scheduler mit bounded Catch-up entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-8755321e)
SRV-T02 · Beabsichtigte Match/Respawn/Rewind-Zeit bleibt gleich; dt konstant; inkompatibles Profil abgelehnt.

↳ [ENG · P0 · SRV-02 · SRV-P07a · Gemeinsames Simulation Timing Profile mit Sekunden-zu-Ticks-Vertrag](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-6579f5ae)
SRV-T02 · Beabsichtigte Match/Respawn/Rewind-Zeit bleibt gleich; dt konstant; inkompatibles Profil abgelehnt.

↳ [NEM · P0 · SRV-03 · SRV-P06b · Nemisis advanceMatch an einen deterministischen Tick-Systemgraph anbinden](../tasks/SRV.md#nem-b86f2ba5)
SRV-T02 · Beabsichtigte Match/Respawn/Rewind-Zeit bleibt gleich; dt konstant; inkompatibles Profil abgelehnt.

---

### SRV-T03 · Scheduler Wake-up Delay

**Fixture:** Fake Clock verschiebt Wake-up bei unveränderter Work Duration.

**Oracle / Soll:** Start Lateness separat von Work gemessen; tatsächlicher Deadline Miss korrekt.

- [ ] Fixture und exakte Revision/Hardware/Seed festhalten
- [ ] Positiv- und Negativkontrolle ausführen
- [ ] Log/State/Deadline/Resource Evidence speichern und reviewen

↳ [ENG · P0 · SRV-00 · SRV-P01a · Deadline-, Tick- und Clock-Telemetrie definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-5bb76e9b)
SRV-T03 · Start Lateness separat von Work gemessen; tatsächlicher Deadline Miss korrekt.

↳ [ENG · P0 · SRV-02 · SRV-P02c · Absoluten Fixed-Tick Scheduler mit bounded Catch-up entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-8755321e)
SRV-T03 · Start Lateness separat von Work gemessen; tatsächlicher Deadline Miss korrekt.

---

### SRV-T04 · Transient Overload

**Fixture:** Kurze künstliche CPU-/Scheduler-Stalls im Playing-Pfad.

**Oracle / Soll:** Bounded Catch-up; keine extra Gameplay-Ticks/variable dt; Rebase mit Grund und Zeit sichtbar.

- [ ] Fixture und exakte Revision/Hardware/Seed festhalten
- [ ] Positiv- und Negativkontrolle ausführen
- [ ] Log/State/Deadline/Resource Evidence speichern und reviewen

↳ [ENG · P0 · SRV-02 · SRV-P02c · Absoluten Fixed-Tick Scheduler mit bounded Catch-up entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-8755321e)
SRV-T04 · Bounded Catch-up; keine extra Gameplay-Ticks/variable dt; Rebase mit Grund und Zeit sichtbar.

↳ [NEM · P0 · SRV-02 · SRV-P02d · Host-Überlastungs- und Deadline-Recovery-Policy anbinden](../tasks/SRV.md#nem-7ac8578b)
SRV-T04 · Bounded Catch-up; keine extra Gameplay-Ticks/variable dt; Rebase mit Grund und Zeit sichtbar.

---

### SRV-T05 · Persistent Overload

**Fixture:** Wiederholte Work/Deadline-Überschreitung mit gültigen Clients.

**Oracle / Soll:** Degraded/Drain oder kontrollierter Abort gemäß Policy; kritische Simulation nicht still ausgelassen.

- [ ] Fixture und exakte Revision/Hardware/Seed festhalten
- [ ] Positiv- und Negativkontrolle ausführen
- [ ] Log/State/Deadline/Resource Evidence speichern und reviewen

↳ [NEM · P0 · SRV-02 · SRV-P02d · Host-Überlastungs- und Deadline-Recovery-Policy anbinden](../tasks/SRV.md#nem-7ac8578b)
SRV-T05 · Degraded/Drain oder kontrollierter Abort gemäß Policy; kritische Simulation nicht still ausgelassen.

↳ [ENG · P0 · SRV-08 · SRV-P03d · Server Health, Readiness und Simulation Liveness definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-a324c1a7)
SRV-T05 · Degraded/Drain oder kontrollierter Abort gemäß Policy; kritische Simulation nicht still ausgelassen.

---

### SRV-T06 · Ungültiges Server Profile

**Fixture:** Ungültige Tick-/Snapshotrate, Duration, Maps, Revision oder widersprüchliche CLI/Config.

**Oracle / Soll:** Validierung vor Publish/Ready; alte gültige Profile erhalten.

- [ ] Fixture und exakte Revision/Hardware/Seed festhalten
- [ ] Positiv- und Negativkontrolle ausführen
- [ ] Log/State/Deadline/Resource Evidence speichern und reviewen

↳ [ENG · P0 · SRV-01 · SRV-P02b · Generische Dedicated Runtime mit Simulation Delegate entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-ecf5761f)
SRV-T06 · Validierung vor Publish/Ready; alte gültige Profile erhalten.

↳ [ENG · P0 · SRV-02 · SRV-P07a · Gemeinsames Simulation Timing Profile mit Sekunden-zu-Ticks-Vertrag](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-6579f5ae)
SRV-T06 · Validierung vor Publish/Ready; alte gültige Profile erhalten.

↳ [NEM · P0 · SRV-06 · SRV-P05c · Expliziten Server Package Root und Gameplay-Manifest-Consumer anbinden](../tasks/SRV.md#nem-1efc27fe)
SRV-T06 · Validierung vor Publish/Ready; alte gültige Profile erhalten.

---

### SRV-T07 · Fehlendes Gameplay Package

**Fixture:** Fehlende oder beschädigte Helion/Nysa .map/.match, Cooked Collision/Hash/Manifest in clean CWD.

**Oracle / Soll:** Kein MATCH_LISTEN/Ready für ungültige Daten; klare Diagnose; alte Lease gültig.

- [ ] Fixture und exakte Revision/Hardware/Seed festhalten
- [ ] Positiv- und Negativkontrolle ausführen
- [ ] Log/State/Deadline/Resource Evidence speichern und reviewen

↳ [NEM · P0 · SRV-06 · SRV-P05c · Expliziten Server Package Root und Gameplay-Manifest-Consumer anbinden](../tasks/SRV.md#nem-1efc27fe)
SRV-T07 · Kein MATCH_LISTEN/Ready für ungültige Daten; klare Diagnose; alte Lease gültig.

↳ [ENG · P1 · SRV-06 · SRV-P06d · Immutable Map Resource Cache und Warm-Load-Lifetime integrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-1a12182e)
SRV-T07 · Kein MATCH_LISTEN/Ready für ungültige Daten; klare Diagnose; alte Lease gültig.

↳ [ENG · P0 · SRV-08 · SRV-P03d · Server Health, Readiness und Simulation Liveness definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-a324c1a7)
SRV-T07 · Kein MATCH_LISTEN/Ready für ungültige Daten; klare Diagnose; alte Lease gültig.

---

### SRV-T08 · Teilweise gefüllte Lobby

**Fixture:** Unvollständiger Roster mit Heartbeats; freie/ersetzte Peer Slots und Allocation Deadline.

**Oracle / Soll:** Timer bleibt 0; definierte reservierte Lobby endet oder wird freigegeben; Community-Regel separat.

- [ ] Fixture und exakte Revision/Hardware/Seed festhalten
- [ ] Positiv- und Negativkontrolle ausführen
- [ ] Log/State/Deadline/Resource Evidence speichern und reviewen

↳ [ENG · P0 · SRV-04 · SRV-P03b · Process-, Match- und Session-Lifecycle mit validierten Transitionen trennen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-446cbe16)
SRV-T08 · Timer bleibt 0; definierte reservierte Lobby endet oder wird freigegeben; Community-Regel separat.

↳ [NEM · P0 · SRV-04 · SRV-P04a · Allocation-, Lobby- und Ready-Deadlines ergänzen](../tasks/SRV.md#nem-a6cd608d)
SRV-T08 · Timer bleibt 0; definierte reservierte Lobby endet oder wird freigegeben; Community-Regel separat.

↳ [NEM · P1 · SRV-04 · SRV-P04b · Match Roster, Slot Reservation und Team-Zuordnung validieren](../tasks/SRV.md#nem-7fc66a8b)
SRV-T08 · Timer bleibt 0; definierte reservierte Lobby endet oder wird freigegeben; Community-Regel separat.

---

### SRV-T09 · Verspätetes Ready

**Fixture:** Vorhandenes hosted_match Ready withholding und langsamer graphical roster prep.

**Oracle / Soll:** Keine frühe Simulation; vollständiger kompatibler Roster und Ready vor Countdown/Playing.

- [ ] Fixture und exakte Revision/Hardware/Seed festhalten
- [ ] Positiv- und Negativkontrolle ausführen
- [ ] Log/State/Deadline/Resource Evidence speichern und reviewen

↳ [NEM · P0 · SRV-04 · SRV-P04a · Allocation-, Lobby- und Ready-Deadlines ergänzen](../tasks/SRV.md#nem-a6cd608d)
SRV-T09 · Keine frühe Simulation; vollständiger kompatibler Roster und Ready vor Countdown/Playing.

↳ [ENG · P0 · SRV-04 · SRV-P03b · Process-, Match- und Session-Lifecycle mit validierten Transitionen trennen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-446cbe16)
SRV-T09 · Keine frühe Simulation; vollständiger kompatibler Roster und Ready vor Countdown/Playing.

↳ [NEM · P0 · NET-03 · Match Compatibility Manifest und Ready-/Lifecycle-Integration](../tasks/NET.md#nem-5f802b07)
SRV-T09 · Keine frühe Simulation; vollständiger kompatibler Roster und Ready vor Countdown/Playing.

---

### SRV-T10 · Playing Disconnect

**Fixture:** Ein Peer hat kontrollierte kurze/lange Unterbrechung, übrige 11 Clients bleiben verbunden.

**Oracle / Soll:** Transport-/Player-/Match-Policy getrennt; erlaubte Recovery unterbricht Match nicht; Timeout-Grund eindeutig.

- [ ] Fixture und exakte Revision/Hardware/Seed festhalten
- [ ] Positiv- und Negativkontrolle ausführen
- [ ] Log/State/Deadline/Resource Evidence speichern und reviewen

↳ [NEM · P0 · SRV-04 · SRV-P04c · Playing Disconnect und Reconnect als Match-Policy integrieren](../tasks/SRV.md#nem-8c137f18)
SRV-T10 · Transport-/Player-/Match-Policy getrennt; erlaubte Recovery unterbricht Match nicht; Timeout-Grund eindeutig.

---

### SRV-T11 · Reconnect

**Fixture:** Reconnect gültiger Reservation nach State-/Life-Wechsel und neue Endpoint-Identität.

**Oracle / Soll:** Aktueller autoritativer State, eindeutige Slot/Life/Epoch; keine alte Clientposition übernommen.

- [ ] Fixture und exakte Revision/Hardware/Seed festhalten
- [ ] Positiv- und Negativkontrolle ausführen
- [ ] Log/State/Deadline/Resource Evidence speichern und reviewen

↳ [NEM · P1 · SRV-04 · SRV-P04b · Match Roster, Slot Reservation und Team-Zuordnung validieren](../tasks/SRV.md#nem-7fc66a8b)
SRV-T11 · Aktueller autoritativer State, eindeutige Slot/Life/Epoch; keine alte Clientposition übernommen.

↳ [NEM · P0 · SRV-04 · SRV-P04c · Playing Disconnect und Reconnect als Match-Policy integrieren](../tasks/SRV.md#nem-8c137f18)
SRV-T11 · Aktueller autoritativer State, eindeutige Slot/Life/Epoch; keine alte Clientposition übernommen.

---

### SRV-T12 · Alte Match Session

**Fixture:** Verzögerte Nachrichten/History über Runde, Respawn und neue Match Instance.

**Oracle / Soll:** Keine alte Epoch/Life oder Result auf neue Runde anwenden; alte Leases korrekt freigeben.

- [ ] Fixture und exakte Revision/Hardware/Seed festhalten
- [ ] Positiv- und Negativkontrolle ausführen
- [ ] Log/State/Deadline/Resource Evidence speichern und reviewen

↳ [ENG · P0 · SRV-03 · SRV-P06a · Isolierte MatchInstance und immutable Simulation Snapshots definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-eaff4db6)
SRV-T12 · Keine alte Epoch/Life oder Result auf neue Runde anwenden; alte Leases korrekt freigeben.

↳ [ENG · P0 · SRV-04 · SRV-P03b · Process-, Match- und Session-Lifecycle mit validierten Transitionen trennen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-446cbe16)
SRV-T12 · Keine alte Epoch/Life oder Result auf neue Runde anwenden; alte Leases korrekt freigeben.

↳ [NEM · P0 · SRV-04 · SRV-P04c · Playing Disconnect und Reconnect als Match-Policy integrieren](../tasks/SRV.md#nem-8c137f18)
SRV-T12 · Keine alte Epoch/Life oder Result auf neue Runde anwenden; alte Leases korrekt freigeben.

---

### SRV-T13 · Result Packet Loss

**Fixture:** Terminale Snapshots/Result Messages kontrolliert verwerfen; erneute Abfrage nach Rotation.

**Oracle / Soll:** Immutable Result bleibt verfügbar und eindeutig zugeordnet; nicht nur Konsolenausgabe.

- [ ] Fixture und exakte Revision/Hardware/Seed festhalten
- [ ] Positiv- und Negativkontrolle ausführen
- [ ] Log/State/Deadline/Resource Evidence speichern und reviewen

↳ [NEM · P0 · SRV-04 · SRV-P03c · Immutable Match Result und terminale Zustandszustellung definieren](../tasks/SRV.md#nem-fc773f4e)
SRV-T13 · Immutable Result bleibt verfügbar und eindeutig zugeordnet; nicht nur Konsolenausgabe.

↳ [ENG · P1 · SRV-04 · SRV-P04d · Bounded Result Outbox und idempotente Übergabe vorbereiten](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-2ccbe5de)
SRV-T13 · Immutable Result bleibt verfügbar und eindeutig zugeordnet; nicht nur Konsolenausgabe.

---

### SRV-T14 · Wiederholte Result Submission

**Fixture:** Duplicate Submit, Timeout nach Commit und Neustart zwischen Persist/Ack.

**Oracle / Soll:** Idempotency Key verhindert doppelte logische Verarbeitung; Result wieder abrufbar.

- [ ] Fixture und exakte Revision/Hardware/Seed festhalten
- [ ] Positiv- und Negativkontrolle ausführen
- [ ] Log/State/Deadline/Resource Evidence speichern und reviewen

↳ [NEM · P0 · SRV-04 · SRV-P03c · Immutable Match Result und terminale Zustandszustellung definieren](../tasks/SRV.md#nem-fc773f4e)
SRV-T14 · Idempotency Key verhindert doppelte logische Verarbeitung; Result wieder abrufbar.

↳ [ENG · P1 · SRV-04 · SRV-P04d · Bounded Result Outbox und idempotente Übergabe vorbereiten](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-2ccbe5de)
SRV-T14 · Idempotency Key verhindert doppelte logische Verarbeitung; Result wieder abrufbar.

---

### SRV-T15 · Graceful Shutdown

**Fixture:** Stop in Boot/Loading/Waiting/Playing/Finished, mehrfacher Stop und Ablauf Stop Deadline.

**Oracle / Soll:** Keine neue Allocation; definierte Result/Worker/Sockets/Leases-Cleanup-Reihenfolge; Exit-Grund.

- [ ] Fixture und exakte Revision/Hardware/Seed festhalten
- [ ] Positiv- und Negativkontrolle ausführen
- [ ] Log/State/Deadline/Resource Evidence speichern und reviewen

↳ [ENG · P0 · SRV-08 · SRV-P03e · Stop-Token, Drain und RAII-Shutdown-Vertrag implementieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-cbdaae7b)
SRV-T15 · Keine neue Allocation; definierte Result/Worker/Sockets/Leases-Cleanup-Reihenfolge; Exit-Grund.

↳ [NEM · P1 · SRV-09 · SRV-P05e · systemd Host Supervisor, Berechtigungs- und Shutdown-Profil pilotieren](../tasks/SRV.md#nem-1ee53831)
SRV-T15 · Keine neue Allocation; definierte Result/Worker/Sockets/Leases-Cleanup-Reihenfolge; Exit-Grund.

↳ [STU · P1 · SRV-11 · SRV-P09c · Server Inspector und Local Host Launcher in Diagnostics integrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/SRV.md#stu-56530bf8)
SRV-T15 · Keine neue Allocation; definierte Result/Worker/Sockets/Leases-Cleanup-Reihenfolge; Exit-Grund.

---

### SRV-T16 · Server Crash

**Fixture:** Unerwarteter Exit oder blockierter Simulationsfortschritt; kontrollierter Supervisor-Test.

**Oracle / Soll:** Health/Watchdog erkennen Fehler; neue Instanz, infrastruktureller Abbruch und erhaltene finalisierte Results.

- [ ] Fixture und exakte Revision/Hardware/Seed festhalten
- [ ] Positiv- und Negativkontrolle ausführen
- [ ] Log/State/Deadline/Resource Evidence speichern und reviewen

↳ [ENG · P0 · SRV-08 · SRV-P03d · Server Health, Readiness und Simulation Liveness definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-a324c1a7)
SRV-T16 · Health/Watchdog erkennen Fehler; neue Instanz, infrastruktureller Abbruch und erhaltene finalisierte Results.

↳ [NEM · P1 · SRV-08 · SRV-P04e · Runtime-Failure-Klassifikation und begrenzte Management-Hooks integrieren](../tasks/SRV.md#nem-9edfc2fb)
SRV-T16 · Health/Watchdog erkennen Fehler; neue Instanz, infrastruktureller Abbruch und erhaltene finalisierte Results.

↳ [NEM · P1 · SRV-09 · SRV-P05e · systemd Host Supervisor, Berechtigungs- und Shutdown-Profil pilotieren](../tasks/SRV.md#nem-1ee53831)
SRV-T16 · Health/Watchdog erkennen Fehler; neue Instanz, infrastruktureller Abbruch und erhaltene finalisierte Results.

---

### SRV-T17 · Wiederholte Map Rotation

**Fixture:** Alle sechs vorhandenen hosted_match Runden und wiederholte Rotation, gleiche Map mehrfach.

**Oracle / Soll:** Keine alte History/Epoch/Handles/Score; bounded Memory; gleicher Konsens wie Legacy.

- [ ] Fixture und exakte Revision/Hardware/Seed festhalten
- [ ] Positiv- und Negativkontrolle ausführen
- [ ] Log/State/Deadline/Resource Evidence speichern und reviewen

↳ [NEM · P0 · SRV-01 · SRV-P03a · HostedRound mechanisch in Runtime-, Match- und Transport-Verantwortungen schneiden](../tasks/SRV.md#nem-d028d569)
SRV-T17 · Keine alte History/Epoch/Handles/Score; bounded Memory; gleicher Konsens wie Legacy.

↳ [ENG · P0 · SRV-03 · SRV-P06a · Isolierte MatchInstance und immutable Simulation Snapshots definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-eaff4db6)
SRV-T17 · Keine alte History/Epoch/Handles/Score; bounded Memory; gleicher Konsens wie Legacy.

↳ [ENG · P1 · SRV-06 · SRV-P06d · Immutable Map Resource Cache und Warm-Load-Lifetime integrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-1a12182e)
SRV-T17 · Keine alte History/Epoch/Handles/Score; bounded Memory; gleicher Konsens wie Legacy.

---

### SRV-T18 · Spawn unter dynamischer Last

**Fixture:** Lore Spawn, belegter Bereich, kinematischer Collider und verschiedene Supportflächen.

**Oracle / Soll:** Clearance/Bounds/Support/Occupancy autoritativ; definierte Alternative oder Fail-State; keine visuelle Autorität.

- [ ] Fixture und exakte Revision/Hardware/Seed festhalten
- [ ] Positiv- und Negativkontrolle ausführen
- [ ] Log/State/Deadline/Resource Evidence speichern und reviewen

↳ [NEM · P1 · SRV-04 · SRV-P06c · Autoritative Spawn- und Respawn-Validierung erweitern](../tasks/SRV.md#nem-b346d109)
SRV-T18 · Clearance/Bounds/Support/Occupancy autoritativ; definierte Alternative oder Fail-State; keine visuelle Autorität.

---

### SRV-T19 · Headless Package Installation

**Fixture:** Linux Release aus isoliertem Paket, ohne Checkout, SDL/Vulkan/IDE und grafische Assets; tatsächliche Dependencies prüfen.

**Oracle / Soll:** Start, validierte Gameplay Closure, complete Match; missing asset/schema als Negativkontrolle.

- [ ] Fixture und exakte Revision/Hardware/Seed festhalten
- [ ] Positiv- und Negativkontrolle ausführen
- [ ] Log/State/Deadline/Resource Evidence speichern und reviewen

↳ [ENG · P1 · SRV-05 · SRV-P05a · Engine Target-Abhängigkeiten und Server-only Build-Grenzen schneiden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-3e317ec3)
SRV-T19 · Start, validierte Gameplay Closure, complete Match; missing asset/schema als Negativkontrolle.

↳ [NEM · P1 · SRV-05 · SRV-P05b · Gameplay Eye Geometry von Camera Presentation isolieren](../tasks/SRV.md#nem-666daea3)
SRV-T19 · Start, validierte Gameplay Closure, complete Match; missing asset/schema als Negativkontrolle.

↳ [NEM · P0 · SRV-06 · SRV-P05c · Expliziten Server Package Root und Gameplay-Manifest-Consumer anbinden](../tasks/SRV.md#nem-1efc27fe)
SRV-T19 · Start, validierte Gameplay Closure, complete Match; missing asset/schema als Negativkontrolle.

---

### SRV-T20 · Linux-/Windows-Parität

**Fixture:** Gepinnte SDK/Consumer, exakte Profiles, gleicher Replay auf Release Builds.

**Oracle / Soll:** Deterministische akzeptierte State-/Result-Hashes/Toleranzen; getrennte FP/ABI- und Hardware-Nachweise.

- [ ] Fixture und exakte Revision/Hardware/Seed festhalten
- [ ] Positiv- und Negativkontrolle ausführen
- [ ] Log/State/Deadline/Resource Evidence speichern und reviewen

↳ [ENG · P0 · SRV-02 · SRV-P07a · Gemeinsames Simulation Timing Profile mit Sekunden-zu-Ticks-Vertrag](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-6579f5ae)
SRV-T20 · Deterministische akzeptierte State-/Result-Hashes/Toleranzen; getrennte FP/ABI- und Hardware-Nachweise.

↳ [NEM · P0 · SRV-03 · SRV-P06b · Nemisis advanceMatch an einen deterministischen Tick-Systemgraph anbinden](../tasks/SRV.md#nem-b86f2ba5)
SRV-T20 · Deterministische akzeptierte State-/Result-Hashes/Toleranzen; getrennte FP/ABI- und Hardware-Nachweise.

↳ [ENG · P1 · SRV-05 · SRV-P05a · Engine Target-Abhängigkeiten und Server-only Build-Grenzen schneiden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-3e317ec3)
SRV-T20 · Deterministische akzeptierte State-/Result-Hashes/Toleranzen; getrennte FP/ABI- und Hardware-Nachweise.

---

### SRV-T21 · Zwölf externe Clients

**Fixture:** Dev Range/Helion 6v6 (unterstützter Roster), separate Probeprozesse, identischer Seed/Map/Duration.

**Oracle / Soll:** Vollständiges Result Consensus, positive ACKs, Telemetry und konkrete P99/CPU/RSS/Bandwidth.

- [ ] Fixture und exakte Revision/Hardware/Seed festhalten
- [ ] Positiv- und Negativkontrolle ausführen
- [ ] Log/State/Deadline/Resource Evidence speichern und reviewen

↳ [NEM · P0 · SRV-00 · SRV-P01b · Server-Ressourcenbaseline und System-Slices erfassen](../tasks/SRV.md#nem-9b86fe40)
SRV-T21 · Vollständiges Result Consensus, positive ACKs, Telemetry und konkrete P99/CPU/RSS/Bandwidth.

↳ [NEM · P1 · SRV-11 · SRV-P09a · Bestehende Headless Probes zu Server Load Harness erweitern](../tasks/SRV.md#nem-8627b62d)
SRV-T21 · Vollständiges Result Consensus, positive ACKs, Telemetry und konkrete P99/CPU/RSS/Bandwidth.

↳ [NEM · P1 · SRV-07 · SRV-P08c · CPU Scheduling und Multi-Process Capacity Benchmark durchführen](../tasks/SRV.md#nem-923f7317)
SRV-T21 · Vollständiges Result Consensus, positive ACKs, Telemetry und konkrete P99/CPU/RSS/Bandwidth.

---

### SRV-T22 · Mehrere parallele Hosts

**Fixture:** 1/2/4/8 getrennte Prozesse, gleiche/verschiedene Maps, getrennte Ports, später optionale isolierte MatchInstances.

**Oracle / Soll:** Keine Cross-Match-Mutation, keine doppelte Allocation; gemessene Kapazität und Deadline-Reserve.

- [ ] Fixture und exakte Revision/Hardware/Seed festhalten
- [ ] Positiv- und Negativkontrolle ausführen
- [ ] Log/State/Deadline/Resource Evidence speichern und reviewen

↳ [ENG · P0 · SRV-03 · SRV-P06a · Isolierte MatchInstance und immutable Simulation Snapshots definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-eaff4db6)
SRV-T22 · Keine Cross-Match-Mutation, keine doppelte Allocation; gemessene Kapazität und Deadline-Reserve.

↳ [ENG · P1 · SRV-06 · SRV-P06d · Immutable Map Resource Cache und Warm-Load-Lifetime integrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-1a12182e)
SRV-T22 · Keine Cross-Match-Mutation, keine doppelte Allocation; gemessene Kapazität und Deadline-Reserve.

↳ [ENG · P1 · SRV-07 · SRV-P08b · Single-writer Server Job- und Snapshot-Publish-Vertrag evaluieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-fede2200)
SRV-T22 · Keine Cross-Match-Mutation, keine doppelte Allocation; gemessene Kapazität und Deadline-Reserve.

---

### SRV-T23 · Network/CPU Pressure

**Fixture:** NET seeded Loss/Jitter/Reorder, CPU Stall, Queue Pressure, CPU Quota/SMT, Log Sink.

**Oracle / Soll:** Bounded Queues, definierte overload/recovery und keine stillen critical result/query Verluste.

- [ ] Fixture und exakte Revision/Hardware/Seed festhalten
- [ ] Positiv- und Negativkontrolle ausführen
- [ ] Log/State/Deadline/Resource Evidence speichern und reviewen

↳ [NEM · P0 · SRV-02 · SRV-P02d · Host-Überlastungs- und Deadline-Recovery-Policy anbinden](../tasks/SRV.md#nem-7ac8578b)
SRV-T23 · Bounded Queues, definierte overload/recovery und keine stillen critical result/query Verluste.

↳ [NEM · P1 · SRV-07 · SRV-P08c · CPU Scheduling und Multi-Process Capacity Benchmark durchführen](../tasks/SRV.md#nem-923f7317)
SRV-T23 · Bounded Queues, definierte overload/recovery und keine stillen critical result/query Verluste.

↳ [ENG · P1 · SRV-06 · SRV-P08a · Server Memory Scope, Allocator-Budgets und High-Water Telemetrie definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-612691ea)
SRV-T23 · Bounded Queues, definierte overload/recovery und keine stillen critical result/query Verluste.

---

### SRV-T24 · Mehrstündiger Soak

**Fixture:** 10 min, 1 h, 4 h, 24 h stufenweise; Rotation und Churn.

**Oracle / Soll:** Stabile RSS/PSS/Threads/Handles/History/Cache; Result Konsens und gemessene Abbruch-/Deadline-Rate.

- [ ] Fixture und exakte Revision/Hardware/Seed festhalten
- [ ] Positiv- und Negativkontrolle ausführen
- [ ] Log/State/Deadline/Resource Evidence speichern und reviewen

↳ [ENG · P1 · SRV-06 · SRV-P06d · Immutable Map Resource Cache und Warm-Load-Lifetime integrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-1a12182e)
SRV-T24 · Stabile RSS/PSS/Threads/Handles/History/Cache; Result Konsens und gemessene Abbruch-/Deadline-Rate.

↳ [ENG · P1 · SRV-06 · SRV-P08a · Server Memory Scope, Allocator-Budgets und High-Water Telemetrie definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-612691ea)
SRV-T24 · Stabile RSS/PSS/Threads/Handles/History/Cache; Result Konsens und gemessene Abbruch-/Deadline-Rate.

↳ [NEM · P1 · SRV-07 · SRV-P08c · CPU Scheduling und Multi-Process Capacity Benchmark durchführen](../tasks/SRV.md#nem-923f7317)
SRV-T24 · Stabile RSS/PSS/Threads/Handles/History/Cache; Result Konsens und gemessene Abbruch-/Deadline-Rate.

---

### SRV-T25 · Versioned Rolling Update

**Fixture:** Alte laufende Runde, Canary der neuen validierten Version, Drain und Rollback.

**Oracle / Soll:** Aktive Matches nicht unnötig unterbrechen, neue Allocations nur zu kompatiblem Build.

- [ ] Fixture und exakte Revision/Hardware/Seed festhalten
- [ ] Positiv- und Negativkontrolle ausführen
- [ ] Log/State/Deadline/Resource Evidence speichern und reviewen

↳ [NEM · P1 · SRV-09 · SRV-P05e · systemd Host Supervisor, Berechtigungs- und Shutdown-Profil pilotieren](../tasks/SRV.md#nem-1ee53831)
SRV-T25 · Aktive Matches nicht unnötig unterbrechen, neue Allocations nur zu kompatiblem Build.

↳ [NEM · P2 · SRV-09 · SRV-P05f · OCI Container und versionierte Release-/Rollback-Runbooks evaluieren](../tasks/SRV.md#nem-ded0b173)
SRV-T25 · Aktive Matches nicht unnötig unterbrechen, neue Allocations nur zu kompatiblem Build.

↳ [NEM · P2 · SRV-10 · SRV-P10b · Fleet Controller, Ready Reserve und Rolling Update als Pilot evaluieren](../tasks/SRV.md#nem-adf68b53)
SRV-T25 · Aktive Matches nicht unnötig unterbrechen, neue Allocations nur zu kompatiblem Build.

---

### SRV-T26 · Allocation Race

**Fixture:** Zwei parallele Reservation Requests, veraltetes Inventory, Lease Timeout/Crash im Fake Allocator.

**Oracle / Soll:** Atomare Zuteilung genau eines Hosts, korrekte Roster/Build/Region/Health; Recovery.

- [ ] Fixture und exakte Revision/Hardware/Seed festhalten
- [ ] Positiv- und Negativkontrolle ausführen
- [ ] Log/State/Deadline/Resource Evidence speichern und reviewen

↳ [NEM · P1 · SRV-04 · SRV-P04b · Match Roster, Slot Reservation und Team-Zuordnung validieren](../tasks/SRV.md#nem-7fc66a8b)
SRV-T26 · Atomare Zuteilung genau eines Hosts, korrekte Roster/Build/Region/Health; Recovery.

↳ [ENG · P2 · SRV-10 · SRV-P10a · Server Instance Inventory und Allocation Lifecycle entwerfen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-ac601b83)
SRV-T26 · Atomare Zuteilung genau eines Hosts, korrekte Roster/Build/Region/Health; Recovery.

↳ [NEM · P2 · SRV-10 · SRV-P10b · Fleet Controller, Ready Reserve und Rolling Update als Pilot evaluieren](../tasks/SRV.md#nem-adf68b53)
SRV-T26 · Atomare Zuteilung genau eines Hosts, korrekte Roster/Build/Region/Health; Recovery.

---

### SRV-T27 · Telemetry Failure

**Fixture:** Langsamer/ausgefallener Exporter, blockierter Simulation Thread und separate Health API.

**Oracle / Soll:** Keine falsche Readiness, kontrollierte Queue und Drop-Policy, Simulation nicht unbounded blockiert.

- [ ] Fixture und exakte Revision/Hardware/Seed festhalten
- [ ] Positiv- und Negativkontrolle ausführen
- [ ] Log/State/Deadline/Resource Evidence speichern und reviewen

↳ [ENG · P0 · SRV-08 · SRV-P03d · Server Health, Readiness und Simulation Liveness definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-a324c1a7)
SRV-T27 · Keine falsche Readiness, kontrollierte Queue und Drop-Policy, Simulation nicht unbounded blockiert.

↳ [ENG · P1 · SRV-08 · SRV-P08d · Structured Server Logs, bounded Exporter und aggregierbare Metriken anbinden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-41304189)
SRV-T27 · Keine falsche Readiness, kontrollierte Queue und Drop-Policy, Simulation nicht unbounded blockiert.

↳ [NEM · P1 · SRV-08 · SRV-P04e · Runtime-Failure-Klassifikation und begrenzte Management-Hooks integrieren](../tasks/SRV.md#nem-9edfc2fb)
SRV-T27 · Keine falsche Readiness, kontrollierte Queue und Drop-Policy, Simulation nicht unbounded blockiert.

---

### SRV-T28 · Backend vorübergehend offline

**Fixture:** Result Service nicht erreichbar; Outbox Retry, voller Speicher, Restart und Duplicate Ack.

**Oracle / Soll:** Finalisierte Results erhalten; bounded Persistenz, kontrollierter Allocation-Stopp, idempotente Übergabe.

- [ ] Fixture und exakte Revision/Hardware/Seed festhalten
- [ ] Positiv- und Negativkontrolle ausführen
- [ ] Log/State/Deadline/Resource Evidence speichern und reviewen

↳ [ENG · P1 · SRV-04 · SRV-P04d · Bounded Result Outbox und idempotente Übergabe vorbereiten](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-2ccbe5de)
SRV-T28 · Finalisierte Results erhalten; bounded Persistenz, kontrollierter Allocation-Stopp, idempotente Übergabe.

↳ [NEM · P1 · SRV-08 · SRV-P04e · Runtime-Failure-Klassifikation und begrenzte Management-Hooks integrieren](../tasks/SRV.md#nem-9edfc2fb)
SRV-T28 · Finalisierte Results erhalten; bounded Persistenz, kontrollierter Allocation-Stopp, idempotente Übergabe.

↳ [NEM · P2 · SRV-09 · SRV-P05f · OCI Container und versionierte Release-/Rollback-Runbooks evaluieren](../tasks/SRV.md#nem-ded0b173)
SRV-T28 · Finalisierte Results erhalten; bounded Persistenz, kontrollierter Allocation-Stopp, idempotente Übergabe.

### 🧪 Vorhandene Tests weiterverwenden
- [tests/hosted_match.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/hosted_match.py)
- [tests/local_facility_duel.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/local_facility_duel.py)
- [tests/match_rules_tests.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/match_rules_tests.cpp)
- [tests/match_codec_tests.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/match_codec_tests.cpp)
- [tests/match_lobby_timeout_tests.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/match_lobby_timeout_tests.cpp)
- [tools/match_test_network.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/match_test_network.py)
- [game/src/net/PrivateMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/PrivateMatch.cpp)
- [game/src/net/LoreProfile.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/LoreProfile.cpp)
- [.github/workflows/ci.yml](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/.github/workflows/ci.yml)
- [.github/workflows/ci.yml](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/.github/workflows/ci.yml)

**SRV Keywords:** `dedicated-server` · `SRV` · `fixed-tick` · `headless` · `match-lifecycle` · `deployment` · `QA`

---

<a name="kapitel-13"></a>

## 🧪 ANM · Animation QA, Benchmarks & Acceptance · 06.12.2026

### ✅ Vorhandene veröffentlichte CI-Nachweise (keine neuen Tests)

- **Novacore Optional Ozz Windows** · success · Run 47498348277, Job 145606474060
- **Novacore Optional Ozz Ubuntu** · success · Run 47498348277, Job 145606474432
- **Nemisis Ubuntu / Windows Headless** · 59/59 je Plattform · Run 47352905805 (04.12.2026)
- **Novacore Ubuntu Headless** · 22/22 + installed SDK 1/1 · Run 47498348281 (05.12.2026)
- **Native Studio / software Vulkan Roundtrip** · separater fehlgeschlagener Run 47352905858; keine bewiesene ANM-Ursache

- [Optional Ozz CI](https://github.com/YoungJibbit95/Novacore-Engine/actions/runs/47498348277) · [Engine headless](https://github.com/YoungJibbit95/Novacore-Engine/actions/runs/47498348281)
- [Nemisis headless](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905805) · [Separater Studio-Roundtrip](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905858)

Engine main `b1d639714f68d0d472e1cf8e9c56786522a390ef`, Nemisis `2abcee7e51987c221c7bb60c9b6f2874d54ce116`; tatsächlicher Game-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Nicht automatisch auf Main repinnen. Ozz optional CI testet Contracts, nicht sämtliche reale Rigs/visual/GPU/Studio. Keine neuen Build-/Hardware-/Owner-Nachweise.

### 📈 Historische Messungen · nicht aktueller Release-Benchmark

**18.10.2026 — Project FPS Candidate**, Ryzen 5 5500 GCC13.2/Ninja Release, Engine `a687c8816fbcc8a7f4d313cf092c6dc17a59f8f7`, Walk(1_24), 20 warmup + 120 samples, ohne laufendes Game. CPU sampling/global/skin inklusive allocations/validation, ohne import/IO/GPU. Pinned alter Vulkan payload 8 floats pro vertex, heute 10 floats; nicht vermischen.

| Asset | Vertices | Triangles | Prims | Skin slots / pose nodes | CPU Median / P95 ms | historische pos+normal / GPU payload B |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Original | 78.456 | 108.582 | 7 | 706 / 709 | 9,428 / 11,919 | 1.882.944 / 2.510.592 |
| Arms | 9.536 | 15.942 | 2 | 81 / 84 | 0,968 / 1,563 | 228.864 / 305.152 |
| Body | 40.532 | 53.682 | 5 | 57 / 60 | 2,289 / 3,350 | 972.768 / 1.297.024 |

Arms+Body 50.068 vertices, ca. 36,2% weniger als Original. Berichteter 0-m-Subset-Drift gilt nur geprüften Samples (bind, clip 0/37/83%). Keine allgemeine Qualitäts-/Hardware-Garantie. Quelle: [First Person Recovery L149–194](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/FIRST_PERSON_RECOVERY.md#L149-L194).

**20.11.2026 — Fixed-step catch-up Debug** auf Ryzen 5 5500 + RTX 3070 Ti, 1280×720, Engine `50eb844`, Project rifle/materials/Jolt props, andere Builds gleichzeitig aktiv, 12 warmup + 60 samples.

| Debug workload | FPS Mean | Median Frame | P95 Frame |
| --- | ---: | ---: | ---: |
| vorher, mehrfach je catch-up | 1,65 | 596,86 ms | 630,96 ms |
| sichtbare Pose einmal je Bedarf | 13,34 | 63,41 ms | 82,17 ms |

Bericht: 315 physics ticks, 71 poses in 72 frames, beide meshes 71 updates, 71 hand solves erreichbar. Keine isolierte Runtime-Zeit und kein heutiger Release-FPS-Nachweis. Current pendingAnimationSeconds/coalescing erhalten. Quelle: [Progress L191–208](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/PROGRESS.md#L191-L208).

**18.10.2026 — Project affine hand adapter** (Review base `78bf2b7`, Engine `a687c8816fbcc8a7f4d313cf092c6dc17a59f8f7`): historisch 42/42 CPU CTests, 24 real bind/clip-phase/world-transform cases. 1-mm/0,5° target tolerances, vier Pässe im heutigen Code, invalid rollback und bounded unreachable. Historischer Review-Stand, keine neue visuelle Abnahme. [Progress L1260–1285](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/PROGRESS.md#L1260-L1285).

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

### 📋 ANM-T01–28 · Reproduktionsmatrix (neue Tests offen)

---

### ANM-T01 · glTF Joint Hierarchy

**Fixture:** Nicht-parent-ordered Skin, gewichtete .001 helper, animierte nicht-deformierende Ancestors, Socket Node, Companion-Split.

**Oracle / Soll:** Analytische globals und original Source Node IDs/Palette closure; keine verlorenen weighted helper.

- [ ] Exakte Revision, Asset-Hash, Seed und Backend erfassen
- [ ] Positiv-/Negativkontrolle ausführen
- [ ] Trace/Contact/Geometry/Performance-Nachweis speichern; visuelle Abnahme getrennt

↳ [ENG · P0 · ANM-02 · ANM-P03a · Versioniertes Skeleton-/RigDefinition-Schema und semantische IDs definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-baeefb6c)
ANM-T01 · Analytische globals und original Source Node IDs/Palette closure; keine verlorenen weighted helper.

↳ [ENG · P1 · ANM-02 · ANM-P03b · Pose Hierarchy von Deformation Palette und Skin Mapping trennen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-80253252)
ANM-T01 · Analytische globals und original Source Node IDs/Palette closure; keine verlorenen weighted helper.

---

### ANM-T02 · Inverse Bind Matrix

**Fixture:** Bind pose und Mesh Node/Scene transform; mehrere Skins, unterschiedliche Source/Model-Space-Konventionen.

**Oracle / Soll:** G_j × IBM_j im definierten Raum; independent vertex oracle, kein doppelter root transform.

- [ ] Exakte Revision, Asset-Hash, Seed und Backend erfassen
- [ ] Positiv-/Negativkontrolle ausführen
- [ ] Trace/Contact/Geometry/Performance-Nachweis speichern; visuelle Abnahme getrennt

↳ [ENG · P0 · ANM-01 · ANM-P01b · Skinning Transformräume und Normal-/Tangent-Vertrag absichern](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-6e9c8ae3)
ANM-T02 · G_j × IBM_j im definierten Raum; independent vertex oracle, kein doppelter root transform.

↳ [ENG · P1 · ANM-02 · ANM-P03b · Pose Hierarchy von Deformation Palette und Skin Mapping trennen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-80253252)
ANM-T02 · G_j × IBM_j im definierten Raum; independent vertex oracle, kein doppelter root transform.

---

### ANM-T03 · Nonuniform Scale

**Fixture:** Schräge Oberfläche, rotation/scale/shear, mehrere gewichtete joints; CPU und GPU.

**Oracle / Soll:** Geometrisch korrekte Normalen und Tangents im unterstützten affine-Vertrag; finite und normalisiert.

- [ ] Exakte Revision, Asset-Hash, Seed und Backend erfassen
- [ ] Positiv-/Negativkontrolle ausführen
- [ ] Trace/Contact/Geometry/Performance-Nachweis speichern; visuelle Abnahme getrennt

↳ [ENG · P0 · ANM-01 · ANM-P01b · Skinning Transformräume und Normal-/Tangent-Vertrag absichern](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-6e9c8ae3)
ANM-T03 · Geometrisch korrekte Normalen und Tangents im unterstützten affine-Vertrag; finite und normalisiert.

↳ [ENG · P1 · ANM-08 · ANM-P08a · Skinned PoseRevision, Palette Mapping und GPU-Fallback-Consumer härten](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-40870f5e)
ANM-T03 · Geometrisch korrekte Normalen und Tangents im unterstützten affine-Vertrag; finite und normalisiert.

---

### ANM-T04 · Invalid Scale Segment

**Fixture:** NaN/Inf, zero key, +1→−1 über lineares Segment, near singular parent.

**Oracle / Soll:** Abgelehnt oder ausdrücklich definierter gültiger Fallback; keine teilweise neue Publication.

- [ ] Exakte Revision, Asset-Hash, Seed und Backend erfassen
- [ ] Positiv-/Negativkontrolle ausführen
- [ ] Trace/Contact/Geometry/Performance-Nachweis speichern; visuelle Abnahme getrennt

↳ [ENG · P0 · ANM-01 · ANM-P01c · Cubic-Spline-Treue und segmentbezogene Clip Validation herstellen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-34915099)
ANM-T04 · Abgelehnt oder ausdrücklich definierter gültiger Fallback; keine teilweise neue Publication.

↳ [ENG · P0 · ANM-01 · ANM-P01d · Native Pose-Auswertung transaktional und revisionssicher machen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-dcb03efd)
ANM-T04 · Abgelehnt oder ausdrücklich definierter gültiger Fallback; keine teilweise neue Publication.

---

### ANM-T05 · Cubic Spline

**Fixture:** Synthetische Hermite Curves und Quaternion-Cubic mit unterschiedlichen Segmentdauern, reale glTF clips.

**Oracle / Soll:** Native reference vs adaptive resample innerhalb vereinbarter global/socket/vertex Fehlergrenzen; step exact.

- [ ] Exakte Revision, Asset-Hash, Seed und Backend erfassen
- [ ] Positiv-/Negativkontrolle ausführen
- [ ] Trace/Contact/Geometry/Performance-Nachweis speichern; visuelle Abnahme getrennt

↳ [ENG · P0 · ANM-01 · ANM-P01c · Cubic-Spline-Treue und segmentbezogene Clip Validation herstellen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-34915099)
ANM-T05 · Native reference vs adaptive resample innerhalb vereinbarter global/socket/vertex Fehlergrenzen; step exact.

↳ [NEM · P1 · ANM-03 · ANM-P04d · Bestehende Character-Cooker an AST Animation-Cook-Vertrag anbinden](../tasks/ANM.md#nem-2a4882e0)
ANM-T05 · Native reference vs adaptive resample innerhalb vereinbarter global/socket/vertex Fehlergrenzen; step exact.

---

### ANM-T06 · Shared Animation Asset

**Fixture:** 1/2/12 identische Actor Instances, cold/warm init und mixed clip phase.

**Oracle / Soll:** Nur ein immutable asset je Revision, unabhängige Contexts; measured bytes/allocations/time.

- [ ] Exakte Revision, Asset-Hash, Seed und Backend erfassen
- [ ] Positiv-/Negativkontrolle ausführen
- [ ] Trace/Contact/Geometry/Performance-Nachweis speichern; visuelle Abnahme getrennt

↳ [ENG · P1 · ANM-03 · ANM-P04b · Immutable AnimationAsset und per-Actor Sampling/Pose State implementieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-298a29e9)
ANM-T06 · Nur ein immutable asset je Revision, unabhängige Contexts; measured bytes/allocations/time.

↳ [ENG · P0 · ANM-00 · ANM-P04a · Animation Asset-, Pose- und Backend-Baseline erfassen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-7bd2cb4b)
ANM-T06 · Nur ein immutable asset je Revision, unabhängige Contexts; measured bytes/allocations/time.

---

### ANM-T07 · Asset Reimport

**Fixture:** Aktive Clips/constraints mit altem Lease, kompatibler und inkompatibler reimport.

**Oracle / Soll:** Kein stale pointer; alte Revision bleibt gültig bis atomic commit, mapping revalidation und rollback.

- [ ] Exakte Revision, Asset-Hash, Seed und Backend erfassen
- [ ] Positiv-/Negativkontrolle ausführen
- [ ] Trace/Contact/Geometry/Performance-Nachweis speichern; visuelle Abnahme getrennt

↳ [ENG · P1 · ANM-03 · ANM-P04b · Immutable AnimationAsset und per-Actor Sampling/Pose State implementieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-298a29e9)
ANM-T07 · Kein stale pointer; alte Revision bleibt gültig bis atomic commit, mapping revalidation und rollback.

↳ [ENG · P0 · ANM-02 · ANM-P03a · Versioniertes Skeleton-/RigDefinition-Schema und semantische IDs definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-baeefb6c)
ANM-T07 · Kein stale pointer; alte Revision bleibt gültig bis atomic commit, mapping revalidation und rollback.

---

### ANM-T08 · Interrupted Crossfade

**Fixture:** A→B→C bei 0/50/99% Fade, sprint→slide→jump, historical Ready/Run override seam.

**Oracle / Soll:** Start von aktueller displayed pose; continuity, no stale request, explicit priority; gameplay unverändert.

- [ ] Exakte Revision, Asset-Hash, Seed und Backend erfassen
- [ ] Positiv-/Negativkontrolle ausführen
- [ ] Trace/Contact/Geometry/Performance-Nachweis speichern; visuelle Abnahme getrennt

↳ [ENG · P0 · ANM-04 · ANM-P02a · Interruptible Crossfade vom aktuellen Pose-Zustand entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-23d9f9cf)
ANM-T08 · Start von aktueller displayed pose; continuity, no stale request, explicit priority; gameplay unverändert.

↳ [NEM · P0 · ANM-04 · ANM-P02b · Logische Character Animation und tatsächliche Clip-Zeit zusammenführen](../tasks/ANM.md#nem-df47d112)
ANM-T08 · Start von aktueller displayed pose; continuity, no stale request, explicit priority; gameplay unverändert.

---

### ANM-T09 · Additive Layer

**Fixture:** Analytische Quaternion/TRS relative reference; masks über control/deform branch; layers mit zero/full weight.

**Oracle / Soll:** Correct order, exact neutral delta, unmasked channels erhalten; ein committed evaluate.

- [ ] Exakte Revision, Asset-Hash, Seed und Backend erfassen
- [ ] Positiv-/Negativkontrolle ausführen
- [ ] Trace/Contact/Geometry/Performance-Nachweis speichern; visuelle Abnahme getrennt

↳ [ENG · P1 · ANM-04 · ANM-P05b · Override/Additive Layers, Sync Groups und Joint Masks kompilieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-432dd483)
ANM-T09 · Correct order, exact neutral delta, unmasked channels erhalten; ein committed evaluate.

↳ [ENG · P1 · ANM-04 · ANM-P05a · Typisierten Animation Graph mit State Machine und Pose Cache entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-7a8e7934)
ANM-T09 · Correct order, exact neutral delta, unmasked channels erhalten; ein committed evaluate.

---

### ANM-T10 · Directional Blend Space

**Fixture:** Idle→forward/back/strafe/diagonal, sample edges, degenerate points, start/stop und missing clip.

**Oracle / Soll:** Gewichte gültig, kontinuierliche Pose, semantisch korrektes sample, declared fallback.

- [ ] Exakte Revision, Asset-Hash, Seed und Backend erfassen
- [ ] Positiv-/Negativkontrolle ausführen
- [ ] Trace/Contact/Geometry/Performance-Nachweis speichern; visuelle Abnahme getrennt

↳ [ENG · P1 · ANM-05 · ANM-P05d · 1D/2D Locomotion Blend Spaces und Phase-Sync entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-fc48d878)
ANM-T10 · Gewichte gültig, kontinuierliche Pose, semantisch korrektes sample, declared fallback.

↳ [NEM · P1 · ANM-05 · ANM-P05c · Explizite Animation Clip Semantics und fehlende Traversal Assets inventarisieren](../tasks/ANM.md#nem-06fb8072)
ANM-T10 · Gewichte gültig, kontinuierliche Pose, semantisch korrektes sample, declared fallback.

---

### ANM-T11 · Foot Contact Sync

**Fixture:** Walk/run/strafe transitions, ramp/stairs, moving platform, hitch über mehrere markers.

**Oracle / Soll:** FootDown/Up und authored phase konsistent; drift/penetration und anchor revision messen.

- [ ] Exakte Revision, Asset-Hash, Seed und Backend erfassen
- [ ] Positiv-/Negativkontrolle ausführen
- [ ] Trace/Contact/Geometry/Performance-Nachweis speichern; visuelle Abnahme getrennt

↳ [NEM · P0 · ANM-04 · ANM-P02b · Logische Character Animation und tatsächliche Clip-Zeit zusammenführen](../tasks/ANM.md#nem-df47d112)
ANM-T11 · FootDown/Up und authored phase konsistent; drift/penetration und anchor revision messen.

↳ [ENG · P1 · ANM-06 · ANM-P06d · Foot Contact, Pelvis Compensation und Support-relative IK entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-a76ecc1a)
ANM-T11 · FootDown/Up und authored phase konsistent; drift/penetration und anchor revision messen.

---

### ANM-T12 · Mantle Cancellation

**Fixture:** Valid entry/pull/exit, blocked traversal, cancel zu airborne oder respawn.

**Oracle / Soll:** Animation folgt MOV confirmed transition; cancel≠complete; keine ungeprüfte Root Motion.

- [ ] Exakte Revision, Asset-Hash, Seed und Backend erfassen
- [ ] Positiv-/Negativkontrolle ausführen
- [ ] Trace/Contact/Geometry/Performance-Nachweis speichern; visuelle Abnahme getrennt

↳ [NEM · P1 · ANM-05 · ANM-P05e · Nemisis Locomotion-/Traversal-Pose-Policy an Movement States anbinden](../tasks/ANM.md#nem-94bc8fab)
ANM-T12 · Animation folgt MOV confirmed transition; cancel≠complete; keine ungeprüfte Root Motion.

↳ [NEM · P0 · ANM-04 · ANM-P02b · Logische Character Animation und tatsächliche Clip-Zeit zusammenführen](../tasks/ANM.md#nem-df47d112)
ANM-T12 · Animation folgt MOV confirmed transition; cancel≠complete; keine ungeprüfte Root Motion.

---

### ANM-T13 · Retargeting

**Fixture:** Source/target rest axes, andere Limb-Längen, helper chains und fehlendes mapping.

**Oracle / Soll:** Gültige relative motion, joint ranges, foot/hand/vertex error gegen vereinbarte tolerances.

- [ ] Exakte Revision, Asset-Hash, Seed und Backend erfassen
- [ ] Positiv-/Negativkontrolle ausführen
- [ ] Trace/Contact/Geometry/Performance-Nachweis speichern; visuelle Abnahme getrennt

↳ [ENG · P1 · ANM-10 · ANM-P10c · Offline Retargeting Map und Reference-Pose-Transfer entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-b52d4ecf)
ANM-T13 · Gültige relative motion, joint ranges, foot/hand/vertex error gegen vereinbarte tolerances.

↳ [STU · P1 · ANM-10 · ANM-P10d · Animation Graph, Blend Space und Retarget Preview in bestehenden Views integrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/ANM.md#stu-2dd18a4b)
ANM-T13 · Gültige relative motion, joint ranges, foot/hand/vertex error gegen vereinbarte tolerances.

---

### ANM-T14 · Two-Bone Reach

**Fixture:** Analytische direct chain, min/max reach, degenerate pole, soft limit und invalid transforms.

**Oracle / Soll:** Finite bounded pose, correct reachable/unreachable/invalid und original state bei invalid.

- [ ] Exakte Revision, Asset-Hash, Seed und Backend erfassen
- [ ] Positiv-/Negativkontrolle ausführen
- [ ] Trace/Contact/Geometry/Performance-Nachweis speichern; visuelle Abnahme getrennt

↳ [ENG · P0 · ANM-06 · ANM-P06a · Generischen Limb-/Aim-Constraint-Vertrag auf bestehender IK aufbauen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-78637942)
ANM-T14 · Finite bounded pose, correct reachable/unreachable/invalid und original state bei invalid.

↳ [NEM · P0 · ANM-06 · ANM-P06b · Project-/A1-Hand-Constraints auf gemeinsamen Rig-Vertrag migrieren](../tasks/ANM.md#nem-749096b0)
ANM-T14 · Finite bounded pose, correct reachable/unreachable/invalid und original state bei invalid.

---

### ANM-T15 · Rigify Multi-segment Chain

**Fixture:** Project fünf deform segments + nonuniform scales; A1 direct chain; Source oracle.

**Oracle / Soll:** Original TRS/weights/IBM erhalten, no bone stretch/axis swap; same actual weighted geometry.

- [ ] Exakte Revision, Asset-Hash, Seed und Backend erfassen
- [ ] Positiv-/Negativkontrolle ausführen
- [ ] Trace/Contact/Geometry/Performance-Nachweis speichern; visuelle Abnahme getrennt

↳ [ENG · P0 · ANM-02 · ANM-P03a · Versioniertes Skeleton-/RigDefinition-Schema und semantische IDs definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-baeefb6c)
ANM-T15 · Original TRS/weights/IBM erhalten, no bone stretch/axis swap; same actual weighted geometry.

↳ [NEM · P0 · ANM-02 · ANM-P03c · A1- und Project-Rig-spezifische Daten in Rig Profiles migrieren](../tasks/ANM.md#nem-d7abcfcd)
ANM-T15 · Original TRS/weights/IBM erhalten, no bone stretch/axis swap; same actual weighted geometry.

---

### ANM-T16 · Hand Target Error

**Fixture:** Tatsächliche authored R/L palm frames, mixed movement, stance/ADS, near reach boundary.

**Oracle / Soll:** Residual m/deg und iterations; bestehendes Project-Profil 1 mm/0,5° (nur erreichbare fixtures), Artist review getrennt.

- [ ] Exakte Revision, Asset-Hash, Seed und Backend erfassen
- [ ] Positiv-/Negativkontrolle ausführen
- [ ] Trace/Contact/Geometry/Performance-Nachweis speichern; visuelle Abnahme getrennt

↳ [NEM · P0 · ANM-06 · ANM-P06b · Project-/A1-Hand-Constraints auf gemeinsamen Rig-Vertrag migrieren](../tasks/ANM.md#nem-749096b0)
ANM-T16 · Residual m/deg und iterations; bestehendes Project-Profil 1 mm/0,5° (nur erreichbare fixtures), Artist review getrennt.

↳ [NEM · P0 · ANM-00 · ANM-P01a · First-/Third-Person Asset- und Contact-Baseline sichern](../tasks/ANM.md#nem-3facc224)
ANM-T16 · Residual m/deg und iterations; bestehendes Project-Profil 1 mm/0,5° (nur erreichbare fixtures), Artist review getrennt.

---

### ANM-T17 · Grip Profile Roundtrip

**Fixture:** Engine v1 JSON, neues Rig/Attachment Profile, Studio save/reopen, Game load.

**Oracle / Soll:** Identische Asset-/Socket-ID/Revision und final contact frames; invalid mapping rollback.

- [ ] Exakte Revision, Asset-Hash, Seed und Backend erfassen
- [ ] Positiv-/Negativkontrolle ausführen
- [ ] Trace/Contact/Geometry/Performance-Nachweis speichern; visuelle Abnahme getrennt

↳ [ENG · P1 · ANM-07 · ANM-P07a · GripProfile zu versioniertem Attachment-/Constraint-Asset erweitern](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-7f64a097)
ANM-T17 · Identische Asset-/Socket-ID/Revision und final contact frames; invalid mapping rollback.

↳ [NEM · P1 · ANM-07 · ANM-P07b · Nemisis Equipment-Presentation auf gemeinsame Grip-/Socket-Verträge umstellen](../tasks/ANM.md#nem-001124b9)
ANM-T17 · Identische Asset-/Socket-ID/Revision und final contact frames; invalid mapping rollback.

---

### ANM-T18 · Equipment Attachment

**Fixture:** Body+arms+eye+item, two-hand targets, switch, multiple mesh subsets, previous/current pose.

**Oracle / Soll:** Eine konsistente Revision für alle Outputs, no cyclic ownership oder stale mount.

- [ ] Exakte Revision, Asset-Hash, Seed und Backend erfassen
- [ ] Positiv-/Negativkontrolle ausführen
- [ ] Trace/Contact/Geometry/Performance-Nachweis speichern; visuelle Abnahme getrennt

↳ [NEM · P0 · ANM-06 · ANM-P06c · Gemeinsame Body-/Arms-/Eye-/Equipment Pose Publication konsolidieren](../tasks/ANM.md#nem-99a2caad)
ANM-T18 · Eine konsistente Revision für alle Outputs, no cyclic ownership oder stale mount.

↳ [NEM · P1 · ANM-07 · ANM-P07b · Nemisis Equipment-Presentation auf gemeinsame Grip-/Socket-Verträge umstellen](../tasks/ANM.md#nem-001124b9)
ANM-T18 · Eine konsistente Revision für alle Outputs, no cyclic ownership oder stale mount.

---

### ANM-T19 · Action Interruption

**Fixture:** Action beginnt, dann switch/sprint/slide/respawn, visual hand pose changes.

**Oracle / Soll:** Authoritative state bleibt maßgeblich; shared normalized action time, no stale contact/action events.

- [ ] Exakte Revision, Asset-Hash, Seed und Backend erfassen
- [ ] Positiv-/Negativkontrolle ausführen
- [ ] Trace/Contact/Geometry/Performance-Nachweis speichern; visuelle Abnahme getrennt

↳ [NEM · P1 · ANM-07 · ANM-P07c · Pose Library und gemeinsame Equipment Action Timeline integrieren](../tasks/ANM.md#nem-ecea89c4)
ANM-T19 · Authoritative state bleibt maßgeblich; shared normalized action time, no stale contact/action events.

↳ [ENG · P0 · ANM-04 · ANM-P02a · Interruptible Crossfade vom aktuellen Pose-Zustand entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-23d9f9cf)
ANM-T19 · Authoritative state bleibt maßgeblich; shared normalized action time, no stale contact/action events.

---

### ANM-T20 · Pose Transaction Failure

**Fixture:** Missing eye/mount/grip nach sample, invalid layer/global, fehlende companion resource, failed submit.

**Oracle / Soll:** Abort/rollback eindeutig, no pending deadlock; nachfolgend gültiges sample commit.

- [ ] Exakte Revision, Asset-Hash, Seed und Backend erfassen
- [ ] Positiv-/Negativkontrolle ausführen
- [ ] Trace/Contact/Geometry/Performance-Nachweis speichern; visuelle Abnahme getrennt

↳ [ENG · P0 · ANM-01 · ANM-P01d · Native Pose-Auswertung transaktional und revisionssicher machen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-dcb03efd)
ANM-T20 · Abort/rollback eindeutig, no pending deadlock; nachfolgend gültiges sample commit.

↳ [NEM · P0 · ANM-01 · ANM-P01e · SamplePending-Lifecycle und Remote Failure Recovery korrigieren](../tasks/ANM.md#nem-6711b053)
ANM-T20 · Abort/rollback eindeutig, no pending deadlock; nachfolgend gültiges sample commit.

---

### ANM-T21 · Native/Ozz Parity

**Fixture:** Step/linear/cubic-resampled, loop/clamp/reverse, 30° arcs, high scale, real GLB; identical times.

**Oracle / Soll:** Joint/socket/vertex/contact error, runtime bytes und P50/P95/P99; Ozz adoption nur bei agreed quality.

- [ ] Exakte Revision, Asset-Hash, Seed und Backend erfassen
- [ ] Positiv-/Negativkontrolle ausführen
- [ ] Trace/Contact/Geometry/Performance-Nachweis speichern; visuelle Abnahme getrennt

↳ [ENG · P1 · ANM-03 · ANM-P04c · Native/Ozz-Sampling-Fassade und Qualitätsbenchmark integrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-339c1330)
ANM-T21 · Joint/socket/vertex/contact error, runtime bytes und P50/P95/P99; Ozz adoption nur bei agreed quality.

↳ [ENG · P0 · ANM-00 · ANM-P04a · Animation Asset-, Pose- und Backend-Baseline erfassen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-7bd2cb4b)
ANM-T21 · Joint/socket/vertex/contact error, runtime bytes und P50/P95/P99; Ozz adoption nur bei agreed quality.

---

### ANM-T22 · CPU/GPU Skinning Parity

**Fixture:** 64-thread group tail, weight normalization/zero, multiple skin, nonuniform scale, frame slots und previous pose.

**Oracle / Soll:** Analytische unabhängige geometry oracle plus CPU/GPU parity; no overwrite, stable revision.

- [ ] Exakte Revision, Asset-Hash, Seed und Backend erfassen
- [ ] Positiv-/Negativkontrolle ausführen
- [ ] Trace/Contact/Geometry/Performance-Nachweis speichern; visuelle Abnahme getrennt

↳ [ENG · P0 · ANM-01 · ANM-P01b · Skinning Transformräume und Normal-/Tangent-Vertrag absichern](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-6e9c8ae3)
ANM-T22 · Analytische unabhängige geometry oracle plus CPU/GPU parity; no overwrite, stable revision.

↳ [ENG · P1 · ANM-08 · ANM-P08a · Skinned PoseRevision, Palette Mapping und GPU-Fallback-Consumer härten](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-40870f5e)
ANM-T22 · Analytische unabhängige geometry oracle plus CPU/GPU parity; no overwrite, stable revision.

---

### ANM-T23 · GPU Skinning Pressure

**Fixture:** Limited VRAM, rejected palette, temporary/permanent failure, CPU fallback in 6v6.

**Oracle / Soll:** Bounded allocations, explicit reason, last valid output, no unbounded retry/permanent unnecessary CPU path.

- [ ] Exakte Revision, Asset-Hash, Seed und Backend erfassen
- [ ] Positiv-/Negativkontrolle ausführen
- [ ] Trace/Contact/Geometry/Performance-Nachweis speichern; visuelle Abnahme getrennt

↳ [ENG · P1 · ANM-08 · ANM-P08a · Skinned PoseRevision, Palette Mapping und GPU-Fallback-Consumer härten](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-40870f5e)
ANM-T23 · Bounded allocations, explicit reason, last valid output, no unbounded retry/permanent unnecessary CPU path.

↳ [ENG · P1 · ANM-08 · ANM-P08c · Animation LOD und budgetierten Actor-Scheduler definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-7a32ba31)
ANM-T23 · Bounded allocations, explicit reason, last valid output, no unbounded retry/permanent unnecessary CPU path.

---

### ANM-T24 · Remote Pose Resumption

**Fixture:** Offscreen 1s, 15/30 Hz cadence, jitter, spawn/switch/hitch, variable render FPS.

**Oracle / Soll:** Absolute playback sample phase and life, no latest-state-vs-old-root mismatch, bounded pose age.

- [ ] Exakte Revision, Asset-Hash, Seed und Backend erfassen
- [ ] Positiv-/Negativkontrolle ausführen
- [ ] Trace/Contact/Geometry/Performance-Nachweis speichern; visuelle Abnahme getrennt

↳ [NEM · P1 · ANM-09 · ANM-P09b · ANM Consumer der gemeinsamen NET Presentation Timeline implementieren](../tasks/ANM.md#nem-64f89cf9)
ANM-T24 · Absolute playback sample phase and life, no latest-state-vs-old-root mismatch, bounded pose age.

↳ [ENG · P1 · ANM-08 · ANM-P08c · Animation LOD und budgetierten Actor-Scheduler definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-7a32ba31)
ANM-T24 · Absolute playback sample phase and life, no latest-state-vs-old-root mismatch, bounded pose age.

---

### ANM-T25 · Pose Event Replay

**Fixture:** Multiple crossed gait markers, equipment action replay/reconcile, mantle cancel, LOD skip.

**Oracle / Soll:** No duplicate or silently lost valid events within defined trace; gameplay not driven by render events.

- [ ] Exakte Revision, Asset-Hash, Seed und Backend erfassen
- [ ] Positiv-/Negativkontrolle ausführen
- [ ] Trace/Contact/Geometry/Performance-Nachweis speichern; visuelle Abnahme getrennt

↳ [NEM · P0 · ANM-04 · ANM-P02b · Logische Character Animation und tatsächliche Clip-Zeit zusammenführen](../tasks/ANM.md#nem-df47d112)
ANM-T25 · No duplicate or silently lost valid events within defined trace; gameplay not driven by render events.

↳ [NEM · P1 · ANM-07 · ANM-P07c · Pose Library und gemeinsame Equipment Action Timeline integrieren](../tasks/ANM.md#nem-ecea89c4)
ANM-T25 · No duplicate or silently lost valid events within defined trace; gameplay not driven by render events.

---

### ANM-T26 · Gameplay Pose History

**Fixture:** Same manifest tick/life/revision across headless, native/GPU render LOD, standing/crouch/traversal.

**Oracle / Soll:** Canonical gameplay shape transforms within agreed tolerance; PHY/NET read-only query and history unchanged by visual pose.

- [ ] Exakte Revision, Asset-Hash, Seed und Backend erfassen
- [ ] Positiv-/Negativkontrolle ausführen
- [ ] Trace/Contact/Geometry/Performance-Nachweis speichern; visuelle Abnahme getrennt

↳ [ENG · P1 · ANM-09 · ANM-P09a · Reduzierten Headless Gameplay-Pose-Compiler und Sampler bereitstellen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-082833bf)
ANM-T26 · Canonical gameplay shape transforms within agreed tolerance; PHY/NET read-only query and history unchanged by visual pose.

↳ [NEM · P1 · ANM-09 · ANM-P09c · Gameplay Pose in NET Hitbox-/SRV-Consumer anbinden](../tasks/ANM.md#nem-807e4596)
ANM-T26 · Canonical gameplay shape transforms within agreed tolerance; PHY/NET read-only query and history unchanged by visual pose.

---

### ANM-T27 · Animation Scheduling

**Fixture:** 12+ actors, workers, asset reload/cancel, mixed cadence, invalid pose during job.

**Oracle / Soll:** Serial/parallel parity, no race/stale publish, bounded scratch/queue and actual P99 critical path.

- [ ] Exakte Revision, Asset-Hash, Seed und Backend erfassen
- [ ] Positiv-/Negativkontrolle ausführen
- [ ] Trace/Contact/Geometry/Performance-Nachweis speichern; visuelle Abnahme getrennt

↳ [ENG · P1 · ANM-08 · ANM-P08d · Actor-basierte Animation Jobs an gemeinsamen Core-Scheduler anbinden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-57ac8d86)
ANM-T27 · Serial/parallel parity, no race/stale publish, bounded scratch/queue and actual P99 critical path.

↳ [ENG · P1 · ANM-08 · ANM-P08b · Pose Scratch, vorbereitete Indices und Dirty Subtree Evaluation benchmarken](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-2dd29127)
ANM-T27 · Serial/parallel parity, no race/stale publish, bounded scratch/queue and actual P99 critical path.

---

### ANM-T28 · Studio-to-Game Asset

**Fixture:** Import→mapping→constraints→pose/clip→graph→cook→preview/game, save/reopen/cancel, native UI.

**Oracle / Soll:** Stable IDs and compatible runtime consumer; authored contact, visuals, physical GPU and owner acceptance separately documented.

- [ ] Exakte Revision, Asset-Hash, Seed und Backend erfassen
- [ ] Positiv-/Negativkontrolle ausführen
- [ ] Trace/Contact/Geometry/Performance-Nachweis speichern; visuelle Abnahme getrennt

↳ [STU · P1 · ANM-10 · ANM-P10a · Character Rig Designer mit semantischen Joints und Constraints erweitern](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/ANM.md#stu-b0b70845)
ANM-T28 · Stable IDs and compatible runtime consumer; authored contact, visuals, physical GPU and owner acceptance separately documented.

↳ [STU · P1 · ANM-10 · ANM-P10d · Animation Graph, Blend Space und Retarget Preview in bestehenden Views integrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/ANM.md#stu-2dd18a4b)
ANM-T28 · Stable IDs and compatible runtime consumer; authored contact, visuals, physical GPU and owner acceptance separately documented.

**Vorhandene Tests weiterverwenden:**
- [tests/animation_runtime_tests.cpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tests/animation_runtime_tests.cpp)
- [tests/gltf_animation_import_tests.cpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tests/gltf_animation_import_tests.cpp)
- [tests/ozz_animation_tests.cpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tests/ozz_animation_tests.cpp)
- [tests/vulkan_skinning_parity_tests.cpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tests/vulkan_skinning_parity_tests.cpp)
- [tests/player_animation_tests.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/player_animation_tests.cpp)
- [tests/player_skeletal_animator_tests.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/player_skeletal_animator_tests.cpp)
- [tests/player_first_person_rig_tests.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/player_first_person_rig_tests.cpp)
- [tests/player_hand_constraints_tests.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/player_hand_constraints_tests.cpp)
- [tests/project_fps_cook_tests.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/project_fps_cook_tests.py)
- [tests/project_rifle_ready_cook_tests.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/project_rifle_ready_cook_tests.py)
- [tools/world_editor/tests/CharacterPoseContracts.cpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/tests/CharacterPoseContracts.cpp)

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

## 🧪 GPL · Regression und Production Gates

**Vorhandene Tests** (im Audit gelesen, nicht neu ausgeführt): `player_spawn_tests.cpp`, `player_health_tests.cpp`, `weapon_simulation_tests.cpp`, `weapon_shot_tests.cpp`, `weapon_metrics_tests.cpp`, `weapon_attachments_tests.cpp`, `dev_range_session_tests.cpp`, `match_rules_tests.cpp`, `match_codec_tests.cpp`, `hosted_match.py`, `local_facility_duel.py`. Bestehende Holster-, Health-/Damage-, Spawn-/Rewind- und Drill-Policies erhalten.

- **Neue GPL-Testfälle** · 30 · geplant
- **Neu ausgeführt** · 0
- **Hardware-/Owner-Abnahme** · offen

- [ ] G1 · Exakte Engine-/Game-/Consumer-Pins und gültige Gameplay Definition Closure
- [ ] G2 · Config-/Health-/Lifecycle-/Item-/Ability-/Effect-Contracts und Negative Tests
- [ ] G3 · Gemeinsame Policy-Replays, deterministische State-/Event-Invariants
- [ ] G4 · 1v1 vollständiger Match und manuelle Owner-Abnahme vor Expansion
- [ ] G5 · 6v6, NET WAN/Reconciliation und SRV Soak/Capacity
- [ ] G6 · 1,2-ms-Planungsbudget messen; bounded Ressourcen, kein unbeabsichtigter Cache-Rebuild
- [ ] G7 · Headless SDK/Package und Gameplay Manifest Gate
- [ ] G8 · Studio Save/Reopen/Cook/Preview und Game/Server Roundtrip, native Owner/HiDPI

### 🧪 GPL-T01 · Local/Match Parity

**Fixture:** Gleiche Profile, Initialstate, Commands über Training/PrivateMatch/Host; bewusste Policy-Unterschiede separat.

**Oracle / Abnahme:** Erster abweichender Tick erklärbar; gleiche Policy ergibt gleichen autoritativen State.

- [ ] Fixture und exakte Definition-/Build-Revisions erfassen
- [ ] Test ausführen, Result Trace archivieren
- [ ] Oracle und Regression vergleichen

↳ [NEM · P0 · GPL-00 · GPL-P01a · Gemeinsame Gameplay-Baseline für Training, Private Match und Host erfassen](../tasks/GPL.md#nem-50be4ffe)
GPL-T01/T30: reproduzierbare Ausgangsdaten, keine implizite Balanceänderung.

↳ [NEM · P0 · GPL-03 · GPL-P01c · Gemeinsame Gameplay-Systeme aus GameApp und MatchArena extrahieren](../tasks/GPL.md#nem-63d5e887)
GPL-T01/T30; 1v1-Slice erhalten; gemeinsame Game-Regeln nicht doppelt implementiert.

↳ [NEM · P1 · GPL-08 · GPL-P08b · Gemeinsame GPL-Commit-Phasen in Nemisis Match/Training integrieren](../tasks/GPL.md#nem-0cdadc6a)
GPL-T01/T22/T24/T30; keine unbeabsichtigte Container-Iterationsabhängigkeit.

---
### 🧪 GPL-T05 · Unknown Class

**Fixture:** Unbekannter Enum-String in Candidate.

**Oracle / Abnahme:** Keine stillschweigende Umklassifizierung.

- [ ] Fixture und exakte Definition-/Build-Revisions erfassen
- [ ] Test ausführen, Result Trace archivieren
- [ ] Oracle und Regression vergleichen

↳ [NEM · P0 · GPL-01 · GPL-P02a · Gameplay-Definitionen vor Registry-Mutation vollständig validieren](../tasks/GPL.md#nem-b942ecc2)
GPL-T02/T04/T05; keine ungültige Definition veröffentlicht; bisherige gültige Assets weiterhin ladbar.

---
### 🧪 GPL-T06 · Wrong Attachment Slot

**Fixture:** Falscher Slot und nicht zugelassener Host in importiertem Loadout.

**Oracle / Abnahme:** Validator lehnt vor Modifier-Anwendung ab; gültige Altprofile funktionieren.

- [ ] Fixture und exakte Definition-/Build-Revisions erfassen
- [ ] Test ausführen, Result Trace archivieren
- [ ] Oracle und Regression vergleichen

↳ [NEM · P0 · GPL-01 · GPL-P02c · Attachment-Slots und Host-Kompatibilität lückenlos prüfen](../tasks/GPL.md#nem-c4cc6e7c)
GPL-T06/T07; valide bestehende Kombinationen bleiben erhalten, keine ungültige Modifier-Anwendung.

↳ [ENG · P1 · GPL-06 · GPL-P07b · Attachment Compatibility und revisionsbasierte Effective Definition kompilieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-194c07da)
GPL-T06/T07/T08; unveränderte Definition wird nicht erneut kompiliert.

---
### 🧪 GPL-T07 · Duplicate Attachment

**Fixture:** Dieselbe ID in mehreren Slots; exklusive Gruppe.

**Oracle / Abnahme:** Keine unzulässige Mehrfachanwendung.

- [ ] Fixture und exakte Definition-/Build-Revisions erfassen
- [ ] Test ausführen, Result Trace archivieren
- [ ] Oracle und Regression vergleichen

↳ [NEM · P0 · GPL-01 · GPL-P02c · Attachment-Slots und Host-Kompatibilität lückenlos prüfen](../tasks/GPL.md#nem-c4cc6e7c)
GPL-T06/T07; valide bestehende Kombinationen bleiben erhalten, keine ungültige Modifier-Anwendung.

↳ [ENG · P1 · GPL-06 · GPL-P07b · Attachment Compatibility und revisionsbasierte Effective Definition kompilieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-194c07da)
GPL-T06/T07/T08; unveränderte Definition wird nicht erneut kompiliert.

---
### 🧪 GPL-T11 · Holster Policy

**Fixture:** Vorhandener Switch/Timer-Test, dann explizite Policy-Kandidaten getrennt.

**Oracle / Abnahme:** Bestehende Pause bleibt erhalten; Alternative nur bewusst freigegeben.

- [ ] Fixture und exakte Definition-/Build-Revisions erfassen
- [ ] Test ausführen, Result Trace archivieren
- [ ] Oracle und Regression vergleichen

↳ [NEM · P0 · GPL-01 · GPL-P04b · Zeitabhängige virtuelle Equipment-Aktionen an gemeinsamen Tick-Vertrag anbinden](../tasks/GPL.md#nem-9f077ee5)
GPL-T11/T12; dokumentierte Tick-Termine und unveränderte akzeptierte Regeln.

↳ [NEM · P0 · GPL-06 · GPL-P04d · Bestehende Equipment States auf Item Instances migrieren](../tasks/GPL.md#nem-142b7552)
GPL-T09/T11/T12/T15; bestehende akzeptierte virtuelle Spielregeln bleiben erhalten.

---
### 🧪 GPL-T12 · Action Scheduling

**Fixture:** Deterministische abstrakte Zeitsequenz, verschiedene Tickrate-Profile und Hitch.

**Oracle / Abnahme:** Akzeptierte Termine und Rundung/Restzeit reproduzierbar, Metriken als Schätzung/Trace getrennt.

- [ ] Fixture und exakte Definition-/Build-Revisions erfassen
- [ ] Test ausführen, Result Trace archivieren
- [ ] Oracle und Regression vergleichen

↳ [NEM · P0 · GPL-01 · GPL-P04b · Zeitabhängige virtuelle Equipment-Aktionen an gemeinsamen Tick-Vertrag anbinden](../tasks/GPL.md#nem-9f077ee5)
GPL-T11/T12; dokumentierte Tick-Termine und unveränderte akzeptierte Regeln.

---
### 🧪 GPL-T13 · Gültiger Nullwert

**Fixture:** Bestätigter numerischer Nullwert, Near-zero, Missing, invalid.

**Oracle / Abnahme:** Keine unbeabsichtigte Legacy-Ersatzberechnung.

- [ ] Fixture und exakte Definition-/Build-Revisions erfassen
- [ ] Test ausführen, Result Trace archivieren
- [ ] Oracle und Regression vergleichen

↳ [NEM · P0 · GPL-01 · GPL-P04a · Gültige Nullwerte im virtuellen Action-State ausdrücklich repräsentieren](../tasks/GPL.md#nem-8b6b3ff9)
GPL-T13; kein unbeabsichtigter Legacy-Fallback bei gültigen Werten. Kein Balance-Tuning in diesem Fix.

---
### 🧪 GPL-T14 · Eliminated Character

**Fixture:** Inputs zwischen Elimination und Respawn in lokalem und Matchpfad.

**Oracle / Abnahme:** Nur ausdrücklich erlaubte Operationen, keine unbeabsichtigte Mutation.

- [ ] Fixture und exakte Definition-/Build-Revisions erfassen
- [ ] Test ausführen, Result Trace archivieren
- [ ] Oracle und Regression vergleichen

↳ [NEM · P0 · GPL-01 · GPL-P03b · Explizite Life-State-Action-Permissions im lokalen und Match-Pfad prüfen](../tasks/GPL.md#nem-89f38850)
GPL-T14; kein unbeabsichtigtes Gameplay während nicht aktiver Life.

↳ [NEM · P0 · GPL-01 · GPL-P03a · Health-/Damage-Domäne und gültige Life-State-Übergänge absichern](../tasks/GPL.md#nem-2b805997)
GPL-T14/T16; gültige Zustände bleiben endlich und innerhalb ihrer Domäne.

---
### 🧪 GPL-T15 · Character Respawn

**Fixture:** Spawn, aktive Action, Elimination, Respawn, verspätetes altes Event.

**Oracle / Abnahme:** Neue Life, gültige Init, alte States/Events nicht angewandt.

- [ ] Fixture und exakte Definition-/Build-Revisions erfassen
- [ ] Test ausführen, Result Trace archivieren
- [ ] Oracle und Regression vergleichen

↳ [ENG · P0 · GPL-03 · GPL-P03c · Character-Archetype, Possession und Life-Generation-Vertrag schneiden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-8652600d)
GPL-T15; keine Mutation alter Life, kein eigener Spawn-Geometrie-Solver.

↳ [NEM · P0 · GPL-03 · GPL-P03d · Lokale Reset- und Match-Respawn-Operationen zusammenführen](../tasks/GPL.md#nem-f18c2241)
GPL-T15/T25; vollständiger, konsistenter Lifecycle ohne Duplikate.

---
### 🧪 GPL-T21 · Interaction Candidate

**Fixture:** Training Station und World Item; falsche Höhe, Query failure, stale target, ungültige Range.

**Oracle / Abnahme:** Prompt bleibt read-only; Commit validiert aktuelle Authority und Query.

- [ ] Fixture und exakte Definition-/Build-Revisions erfassen
- [ ] Test ausführen, Result Trace archivieren
- [ ] Oracle und Regression vergleichen

↳ [ENG · P1 · GPL-07 · GPL-P07e · Generische Interaction Definitions, Candidate- und Commit-Vertrag entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-5f36529c)
GPL-T21/T22; kein eigener Collision Layer, keine Teilmutation.

↳ [NEM · P1 · GPL-07 · GPL-P07f · Training Station und konsumierbare Item-Pickup als gemeinsame Consumer pilotieren](../tasks/GPL.md#nem-67068320)
GPL-T21/T22/T28; Station und echter Transfer sind unterscheidbar.

↳ [ENG · P1 · GPL-07 · GPL-P07g · Gameplay Entity Factory und Prefab-Component-Vertrag vorbereiten](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-942bb6b5)
GPL-T15/T21/T28; WORLD besitzt Serialisierung, GPL nur Gameplay-Semantik.

---
### 🧪 GPL-T22 · Simultaneous Pickup

**Fixture:** Zwei Anfragen für dieselbe gültige Item Instance im selben Tick.

**Oracle / Abnahme:** Genau eine erfolgreiche Transaktion, zweite begründet abgelehnt.

- [ ] Fixture und exakte Definition-/Build-Revisions erfassen
- [ ] Test ausführen, Result Trace archivieren
- [ ] Oracle und Regression vergleichen

↳ [ENG · P1 · GPL-06 · GPL-P07a · Slot-basiertes Inventory und atomare Transfers entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-742dcdfb)
GPL-T10/T22/T29; genau ein Owner, keine unzulässigen Kopien.

↳ [NEM · P1 · GPL-07 · GPL-P07f · Training Station und konsumierbare Item-Pickup als gemeinsame Consumer pilotieren](../tasks/GPL.md#nem-67068320)
GPL-T21/T22/T28; Station und echter Transfer sind unterscheidbar.

↳ [NEM · P1 · GPL-08 · GPL-P08b · Gemeinsame GPL-Commit-Phasen in Nemisis Match/Training integrieren](../tasks/GPL.md#nem-0cdadc6a)
GPL-T01/T22/T24/T30; keine unbeabsichtigte Container-Iterationsabhängigkeit.

---
### 🧪 GPL-T23 · Game Mode Definition

**Fixture:** Duel/TDM, unbekannter Mode und Control-Config ohne Runtime.

**Oracle / Abnahme:** Capability korrekt, unsupported mode nicht gestartet.

- [ ] Fixture und exakte Definition-/Build-Revisions erfassen
- [ ] Test ausführen, Result Trace archivieren
- [ ] Oracle und Regression vergleichen

↳ [ENG · P1 · GPL-08 · GPL-P08c · Game Mode Interface und explizite Team Identity schneiden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-3b417de8)
GPL-T23/T24/T30; kein zweiter Match Host oder Lifecycle.

↳ [NEM · P1 · GPL-08 · GPL-P08d · Tatsächliche Match-Mode-Config und unterstützte Regeln vereinheitlichen](../tasks/GPL.md#nem-cef3ed19)
GPL-T23/T26; Config-Felder entsprechen tatsächlichem Runtime-Support.

---
### 🧪 GPL-T24 · Simultaneous Events

**Fixture:** Konkurrierende Effects, Score-Ende, Item-/Life-Transition; unterschiedliche Input-Containerreihenfolge.

**Oracle / Abnahme:** Explizite akzeptierte Commit-Policy reproduzierbar.

- [ ] Fixture und exakte Definition-/Build-Revisions erfassen
- [ ] Test ausführen, Result Trace archivieren
- [ ] Oracle und Regression vergleichen

↳ [ENG · P1 · GPL-08 · GPL-P08a · Typisierte Gameplay Result Events und immutable Commit Batches definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-d1c73144)
GPL-T24/T25/T29; ein autoritativer Commit, mehrere read-only Consumer.

↳ [NEM · P1 · GPL-08 · GPL-P08b · Gemeinsame GPL-Commit-Phasen in Nemisis Match/Training integrieren](../tasks/GPL.md#nem-0cdadc6a)
GPL-T01/T22/T24/T30; keine unbeabsichtigte Container-Iterationsabhängigkeit.

↳ [NEM · P1 · GPL-04 · GPL-P05d · Training- und Match-Health über gemeinsame Effect-Commit-Verträge führen](../tasks/GPL.md#nem-b0c0c598)
GPL-T16/T17/T24; gleiche Regeln liefern gleiche Resultate; PHY/NET bleiben Query Owner.

---
### 🧪 GPL-T25 · Event Replay

**Fixture:** Prediction resim, Duplikat, correction/cancel, mehrere Ereignisse und alte Life.

**Oracle / Abnahme:** Keine doppelten autoritativen Commits/Presentation-Events.

- [ ] Fixture und exakte Definition-/Build-Revisions erfassen
- [ ] Test ausführen, Result Trace archivieren
- [ ] Oracle und Regression vergleichen

↳ [ENG · P1 · GPL-08 · GPL-P08a · Typisierte Gameplay Result Events und immutable Commit Batches definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-d1c73144)
GPL-T24/T25/T29; ein autoritativer Commit, mehrere read-only Consumer.

↳ [NEM · P1 · GPL-09 · GPL-P09c · GPL-States und Events in vorhandene Prediction/Reconciliation integrieren](../tasks/GPL.md#nem-b1abe8d7)
GPL-T25/T26/T27/T30; keine doppelte Mutation/Feedback bei Replay.

↳ [NEM · P1 · GPL-06 · GPL-P07d · Gemeinsame Equipment View Models für Menü, HUD und Presentation bereitstellen](../tasks/GPL.md#nem-a793ab41)
GPL-T08/T25/T26; UI zeigt State/Definition desselben gültigen Profils.

---
### 🧪 GPL-T26 · Definition Mismatch

**Fixture:** Unterschiedliche Gameplay/AST Revisions und identische rein kosmetische Settings.

**Oracle / Abnahme:** Inkompatibilität vor Match Ready; kosmetische Änderungen sind kein Gameplay-Mismatch.

- [ ] Fixture und exakte Definition-/Build-Revisions erfassen
- [ ] Test ausführen, Result Trace archivieren
- [ ] Oracle und Regression vergleichen

↳ [NEM · P0 · GPL-09 · GPL-P09a · GPL Definition Closure in vorhandenes Match Compatibility Manifest integrieren](../tasks/GPL.md#nem-ae86e681)
GPL-T26; Game-Pin und tatsächliche Gameplay Closure vor Ready kompatibel.

↳ [ENG · P0 · GPL-01 · GPL-P02b · Semantisch transaktionalen Gameplay-Reload an AST/Core anbinden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-916b29a5)
GPL-T03/T26: letzte gültige Revision bleibt verfügbar; keine Teilpublikation.

---
### 🧪 GPL-T27 · Gameplay Replication

**Fixture:** Owner/Remote roundtrip für Life, Item, Action und Effect, invalid schema und bounded count.

**Oracle / Abnahme:** Vollständiger Prediction-relevanter State, gültige Remote-Daten, kein unzulässiger State Apply.

- [ ] Fixture und exakte Definition-/Build-Revisions erfassen
- [ ] Test ausführen, Result Trace archivieren
- [ ] Oracle und Regression vergleichen

↳ [ENG · P1 · GPL-09 · GPL-P09b · Gameplay Component Schemas auf gemeinsamer NET Registry definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-af20ce34)
GPL-T27; keine separate GPL Replication Runtime.

↳ [NEM · P1 · GPL-09 · GPL-P09c · GPL-States und Events in vorhandene Prediction/Reconciliation integrieren](../tasks/GPL.md#nem-b1abe8d7)
GPL-T25/T26/T27/T30; keine doppelte Mutation/Feedback bei Replay.

---
### 🧪 GPL-T30 · Vollständiger Match Replay

**Fixture:** Accepted Commands, Manifest, initial state, stable IDs, decisions, random state, checkpoints; 1v1 vor 6v6.

**Oracle / Abnahme:** Gleicher autoritativer Endzustand im definierten Build/Profil; Cross-platform separat messen.

- [ ] Fixture und exakte Definition-/Build-Revisions erfassen
- [ ] Test ausführen, Result Trace archivieren
- [ ] Oracle und Regression vergleichen

↳ [NEM · P0 · GPL-00 · GPL-P01a · Gemeinsame Gameplay-Baseline für Training, Private Match und Host erfassen](../tasks/GPL.md#nem-50be4ffe)
GPL-T01/T30: reproduzierbare Ausgangsdaten, keine implizite Balanceänderung.

↳ [NEM · P0 · GPL-12 · GPL-P01e · Nemisis Gameplay Production Acceptance mit 1v1 und 6v6 abnehmen](../tasks/GPL.md#nem-a0306746)
GPL-T01/T14/T15/T24–30; keine neue Balance-/Mode-Freigabe aus grüner CI ableiten.

↳ [NEM · P1 · GPL-08 · GPL-P08b · Gemeinsame GPL-Commit-Phasen in Nemisis Match/Training integrieren](../tasks/GPL.md#nem-0cdadc6a)
GPL-T01/T22/T24/T30; keine unbeabsichtigte Container-Iterationsabhängigkeit.

---

### 📌 Weitere kanonische Tests in den Partnerprojekten

- **GPL-T02** · Novacore · Invalid Definition
- **GPL-T03** · Novacore · Config Reload Failure
- **GPL-T04** · Novacore · Duplicate Definition ID
- **GPL-T08** · Novacore · Effective Definition Cache
- **GPL-T09** · Novacore · Identische Item Definitions
- **GPL-T10** · Novacore · Inventory Transfer
- **GPL-T16** · Novacore · Health Validation
- **GPL-T17** · Novacore · Effect Stacking
- **GPL-T18** · Novacore · Ability Activation
- **GPL-T19** · Novacore · Ability Cancellation
- **GPL-T20** · Novacore · Action Conflict
- **GPL-T28** · Novacore Studio · Studio Roundtrip
- **GPL-T29** · Novacore · Gameplay Memory Pressure

### 📊 Workload und Invariants

Vergleiche gleiche Profile bei 60 Hz; 120/128 Hz sind kontrollierte Evaluationskandidaten, keine neue Tickrate. 1v1 vor 6v6; Local, Bot, PrivateMatch und Hosted; Replays mit Manifest, accepted inputs, stable Entity/Life/Item IDs, Action decisions, Effect Results und State Hash. NET Loss/Jitter/WAN und SRV CPU/Memory/Soak als bestehende Gates. Keine kosmetische Änderung beeinflusst autoritative State Hashes. Finite/Domain, genau ein Item Owner, keine doppelte Mutation, alte Life ungültig, failed reload preserves revision. Gameplay CPU P99 ≤1,2 ms als vorgeschlagenes Budget im definierten 6v6-Workload, keine Messung.

↳ [NEM · P0 · GPL-12 · GPL-P01e · Nemisis Gameplay Production Acceptance mit 1v1 und 6v6 abnehmen](../tasks/GPL.md#nem-a0306746)
GPL-T01/T14/T15/T24–30; keine neue Balance-/Mode-Freigabe aus grüner CI ableiten.

**Historische CI (aus vorherigen SRV/ANM-Audits):** [Nemisis Headless CI](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905805) Ubuntu/Windows 59/59; [Novacore Headless](https://github.com/YoungJibbit95/Novacore-Engine/actions/runs/47498348281) Ubuntu 22/22 + installierter SDK Consumer; [Studio-Roundtrip](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905858) separat fehlgeschlagen. Game-Pin ist nicht aktueller Engine-main. Keine neuen GPL-Testläufe.

**GPL Keywords:** `gameplay` · `GPL` · `character` · `abilities` · `attributes` · `effects` · `inventory` · `interaction` · `authority` · `studio` · `QA`

---

<a name="kapitel-16"></a>

## 🧪 CORE-T01–T34 · Regressionen, Benchmarks und Production Gates

**Testplanung, noch nicht ausgeführt.**

Audit 06.12.2026 · Engine Main `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game Main `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · beide Nemisis-Pins `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Codebasis der unmittelbar vorausgegangenen Fachanalyse; keine neue Implementierung oder Testausführung. Vor Arbeit erneut Revisionen/Consumer prüfen.

- **Geplante CORE-Regressionsfälle** · 34
- **Davon für diese Note relevant** · 26
- **Neue bestandene Tests** · keine
- **Production Gates** · 8

- **Neue CORE-T-Abnahmen dokumentiert (0/26)** · 0 %

---

### CORE-T01 · Entity Slot Reuse

**Fixture / Szenario:** Create A, destroy A, reuse slot B; null/dead/duplicate destroy und aliveCount.

**Soll:** A bleibt ungültig, B gültig; keine alten Components, Membership korrekt.

- [ ] CORE-T01 · Fixture und Revision dokumentiert
- [ ] CORE-T01 · Soll-Ergebnis und Trace nachgewiesen

↳ [ENG · P0 · CORE-01 · CORE-P02b · Entity Generation Wrap, Slot-Kapazität und Retirement definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-acc3677a)
CORE-T01: A bleibt ungültig, B gültig; keine alten Components, Membership korrekt.

---

### CORE-T02 · Cross-World Reference

**Fixture / Szenario:** World A/B mit gleichem local index/gen, reset/move und external ref.

**Soll:** Falsche World vor Lookup/Mutation ablehnen; keine Änderung in B.

- [ ] CORE-T02 · Fixture und Revision dokumentiert
- [ ] CORE-T02 · Soll-Ergebnis und Trace nachgewiesen

↳ [ENG · P0 · CORE-01 · CORE-P02a · World-übergreifende Entity-Referenzen und World Epoch absichern](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-a709d97f)
CORE-T02: Falsche World vor Lookup/Mutation ablehnen; keine Änderung in B.

---

### CORE-T06 · Transactional Spawn

**Fixture / Szenario:** Fault Injection in jedem der zehn PlayerSpawn-Inserts und Factory-Validate.

**Soll:** Keine veröffentlichte Teil-Entity, korrektes aliveCount und Destructor Count.

- [ ] CORE-T06 · Fixture und Revision dokumentiert
- [ ] CORE-T06 · Soll-Ergebnis und Trace nachgewiesen

↳ [ENG · P0 · CORE-01 · CORE-P02d · Transaktionalen Entity Builder und Component-Lifetime-Contract entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-d22f47f0)
CORE-T06: Keine veröffentlichte Teil-Entity, korrektes aliveCount und Destructor Count.

---

### CORE-T08 · Storage Reallocation

**Fixture / Szenario:** Reserve/growth, swap-and-pop, query borrow, structural epoch, stable/pinned storage.

**Soll:** Definierte Invalidation; stale view abgelehnt; migration consumer keine dangling pointer.

- [ ] CORE-T08 · Fixture und Revision dokumentiert
- [ ] CORE-T08 · Soll-Ergebnis und Trace nachgewiesen

↳ [ENG · P1 · CORE-02 · CORE-P05a · Hash Map, EnTT und Flecs unter identischem ECS-Workload vergleichen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-9528e75b)
CORE-T08: Definierte Invalidation; stale view abgelehnt; migration consumer keine dangling pointer.

---

### CORE-T09 · Query Matching

**Fixture / Szenario:** Seeded mixed components, required/excluded/missing/empty pool; cached/changed queries.

**Soll:** Ergebnismenge identisch zur Referenz, keine unzulässigen Writes, query diagnostics messbar.

- [ ] CORE-T09 · Fixture und Revision dokumentiert
- [ ] CORE-T09 · Soll-Ergebnis und Trace nachgewiesen

↳ [ENG · P1 · CORE-03 · CORE-P05c · Typisierte ECS Queries, Read-/Write-Views und Filter implementieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-c5d59d76)
CORE-T09: Ergebnismenge identisch zur Referenz, keine unzulässigen Writes, query diagnostics messbar.

---

### CORE-T10 · Structural Commit

**Fixture / Szenario:** Deferred create/token, duplicate add, add/remove, modify-after-destroy, transaction failure.

**Soll:** Stabile Reihenfolge, atomare Gruppen, gültige Entities und events nach Commit.

- [ ] CORE-T10 · Fixture und Revision dokumentiert
- [ ] CORE-T10 · Soll-Ergebnis und Trace nachgewiesen

↳ [ENG · P1 · CORE-03 · CORE-P06b · Bounded Entity Command Buffers und deterministischen Structural Commit entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-c6e89418)
CORE-T10: Stabile Reihenfolge, atomare Gruppen, gültige Entities und events nach Commit.

---

### CORE-T11 · Concurrent Commands

**Fixture / Szenario:** 1/2/4/8 worker, shuffled completion, bounded queues, conflicting access graph.

**Soll:** Definierter deterministischer Commit oder reject; keine data race.

- [ ] CORE-T11 · Fixture und Revision dokumentiert
- [ ] CORE-T11 · Soll-Ergebnis und Trace nachgewiesen

↳ [ENG · P1 · CORE-03 · CORE-P06b · Bounded Entity Command Buffers und deterministischen Structural Commit entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-c6e89418)
CORE-T11: Definierter deterministischer Commit oder reject; keine data race.

---

### CORE-T12 · Invalid Parent

**Fixture / Szenario:** Missing/dead/cross-world parent, reparent keep-local/keep-world und singular affine case.

**Soll:** Ungültige Referenz abgelehnt; local/world transform contract und dirty update korrekt.

- [ ] CORE-T12 · Fixture und Revision dokumentiert
- [ ] CORE-T12 · Soll-Ergebnis und Trace nachgewiesen

↳ [ENG · P1 · CORE-03 · CORE-P06c · World-lokale Entity-Hierarchie und Dirty Transform Evaluation schneiden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-33dd1ef3)
CORE-T12: Ungültige Referenz abgelehnt; local/world transform contract und dirty update korrekt.

---

### CORE-T14 · Nonfinite Tickrate

**Fixture / Szenario:** NaN, Inf, 0, extreme rates, invalid frame/delta und fake clock.

**Soll:** Finite positive dt, bounded work, expliziter Fehler/Default, kein Endlos-Loop.

- [ ] CORE-T14 · Fixture und Revision dokumentiert
- [ ] CORE-T14 · Soll-Ergebnis und Trace nachgewiesen

↳ [ENG · P0 · CORE-01 · CORE-P04a · Fixed-Step-Konfiguration und Clock-Eingaben endlich und begrenzt validieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-a4d78ba3)
CORE-T14: Finite positive dt, bounded work, expliziter Fehler/Default, kein Endlos-Loop.

---

### CORE-T15 · Catch-up Overload

**Fixture / Szenario:** 100/250/400 ms hitch, variable costs, rest accumulator, zero/multiple tick.

**Soll:** Accepted/dropped/debt und executed steps sichtbar; MOV input mapping und SRV recovery policy konsistent.

- [ ] CORE-T15 · Fixture und Revision dokumentiert
- [ ] CORE-T15 · Soll-Ergebnis und Trace nachgewiesen

↳ [ENG · P0 · CORE-07 · CORE-P04b · Tick-/Presentation-Kontexte und Client-Phasen kompatibel trennen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-9a59dc87)
CORE-T15: Accepted/dropped/debt und executed steps sichtbar; MOV input mapping und SRV recovery policy konsistent.

---

### CORE-T16 · Stop Request

**Fixture / Szenario:** Andere Thread, between ticks, repeated stop und runtime run/reset policy.

**Soll:** Threadsicherer Stop an sicherer Grenze; keine halbe Commit-Operation.

- [ ] CORE-T16 · Fixture und Revision dokumentiert
- [ ] CORE-T16 · Soll-Ergebnis und Trace nachgewiesen

↳ [ENG · P0 · CORE-07 · CORE-P04c · Threadsicheren Application Stop und exception-safe Lifecycle sicherstellen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-0f5666b1)
CORE-T16: Threadsicherer Stop an sicherer Grenze; keine halbe Commit-Operation.

---

### CORE-T17 · Callback Exception

**Fixture / Szenario:** Injected startup/tick/frame/shutdown exception bei teilweise gestarteten services.

**Soll:** Geeignete RAII-Cleanup und Shutdown genau für gestartete Phasen; ursprünglicher Fehler nachvollziehbar.

- [ ] CORE-T17 · Fixture und Revision dokumentiert
- [ ] CORE-T17 · Soll-Ergebnis und Trace nachgewiesen

↳ [ENG · P0 · CORE-07 · CORE-P04c · Threadsicheren Application Stop und exception-safe Lifecycle sicherstellen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-0f5666b1)
CORE-T17: Geeignete RAII-Cleanup und Shutdown genau für gestartete Phasen; ursprünglicher Fehler nachvollziehbar.

---

### CORE-T19 · Job Cancellation

**Fixture / Szenario:** Cancel-before-start, during work, stale asset/world revision und error propagation.

**Soll:** Kein stale publish, gültige leases bis completion; korrekter result status.

- [ ] CORE-T19 · Fixture und Revision dokumentiert
- [ ] CORE-T19 · Soll-Ergebnis und Trace nachgewiesen

↳ [ENG · P1 · CORE-05 · CORE-P08b · Job Dependencies, Scope, Cancellation und Completion sicher ausführen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-a02c2206)
CORE-T19: Kein stale publish, gültige leases bis completion; korrekter result status.

---

### CORE-T20 · Worker Shutdown

**Fixture / Szenario:** Slow disk/import, queued sky/capture work, shutdown during failure, world reset.

**Soll:** Join/drain vor release, kein worker use-after-free; capture backpressure semantics erhalten.

- [ ] CORE-T20 · Fixture und Revision dokumentiert
- [ ] CORE-T20 · Soll-Ergebnis und Trace nachgewiesen

↳ [ENG · P1 · CORE-05 · CORE-P08b · Job Dependencies, Scope, Cancellation und Completion sicher ausführen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-a02c2206)
CORE-T20: Join/drain vor release, kein worker use-after-free; capture backpressure semantics erhalten.

---

### CORE-T21 · Memory Budget Exhaustion

**Fixture / Szenario:** Bounded pmr/upstream, queue payload, OOM, fallback, trace sink pressure.

**Soll:** Typed capacity/error, kein unbounded growth; peak/current/alloc count und fallback sichtbar.

- [ ] CORE-T21 · Fixture und Revision dokumentiert
- [ ] CORE-T21 · Soll-Ergebnis und Trace nachgewiesen

↳ [ENG · P1 · CORE-04 · CORE-P07b · CPU Memory Domains und Tracking Resource als gemeinsame Basis etablieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-68e98823)
CORE-T21: Typed capacity/error, kein unbounded growth; peak/current/alloc count und fallback sichtbar.

---

### CORE-T22 · Scratch Lifetime

**Fixture / Szenario:** Worker scratch, aligned alloc, nontrivial destructor und scope reset vor/nach completion.

**Soll:** Kein read nach reset; destructor/ownership korrekt, keine ungeplanten Fallbacks im vereinbarten Normalprofil.

- [ ] CORE-T22 · Fixture und Revision dokumentiert
- [ ] CORE-T22 · Soll-Ergebnis und Trace nachgewiesen

↳ [ENG · P1 · CORE-04 · CORE-P07c · Bounded Tick-/Frame-/Worker Scratch und Pool-/Page-Verträge implementieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-d4d6f9a2)
CORE-T22: Kein read nach reset; destructor/ownership korrekt, keine ungeplanten Fallbacks im vereinbarten Normalprofil.

---

### CORE-T23 · Invalid JSON Number

**Fixture / Szenario:** 01, 1., 1e, -, trailing characters, type mismatch und malformed exponent.

**Soll:** Strict grammar reject; bestehende gültige Fixtures unverändert.

- [ ] CORE-T23 · Fixture und Revision dokumentiert
- [ ] CORE-T23 · Soll-Ergebnis und Trace nachgewiesen

↳ [ENG · P0 · CORE-01 · CORE-P03b · JSON-Grammatik, Unicode, Limits und numerische Konvertierung absichern](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-5335fc4a)
CORE-T23: Strict grammar reject; bestehende gültige Fixtures unverändert.

---

### CORE-T24 · Unicode JSON

**Fixture / Szenario:** UTF-8, gültige \u-escapes und surrogate pair, invalid surrogate/control/UTF-8.

**Soll:** Gültige Unicode-Werte korrekt; ungültige kontrolliert ablehnen.

- [ ] CORE-T24 · Fixture und Revision dokumentiert
- [ ] CORE-T24 · Soll-Ergebnis und Trace nachgewiesen

↳ [ENG · P0 · CORE-01 · CORE-P03b · JSON-Grammatik, Unicode, Limits und numerische Konvertierung absichern](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-5335fc4a)
CORE-T24: Gültige Unicode-Werte korrekt; ungültige kontrolliert ablehnen.

---

### CORE-T25 · JSON Path Collision

**Fixture / Szenario:** Dotted key vs nested key, duplicate key, array indices, empty array/object und typed leaves.

**Soll:** Eindeutige strukturierte Identität; Legacy ambiguous path reject; Typen erhalten.

- [ ] CORE-T25 · Fixture und Revision dokumentiert
- [ ] CORE-T25 · Soll-Ergebnis und Trace nachgewiesen

↳ [ENG · P0 · CORE-08 · CORE-P03c · Typisierte Config Documents mit kollisionsfreier Legacy-Path-Fassade entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-f11a56a6)
CORE-T25: Eindeutige strukturierte Identität; Legacy ambiguous path reject; Typen erhalten.

---

### CORE-T27 · Nonfinite Numeric Value

**Fixture / Szenario:** Overflow exponent, quoted 12abc, NaN/Inf via API, locale-sensitive decimals.

**Soll:** Vollständige locale-unabhängige finite/range-checked conversion; keine stille type coercion.

- [ ] CORE-T27 · Fixture und Revision dokumentiert
- [ ] CORE-T27 · Soll-Ergebnis und Trace nachgewiesen

↳ [ENG · P0 · CORE-01 · CORE-P03b · JSON-Grammatik, Unicode, Limits und numerische Konvertierung absichern](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-5335fc4a)
CORE-T27: Vollständige locale-unabhängige finite/range-checked conversion; keine stille type coercion.

---

### CORE-T28 · File Read Failure

**Fixture / Szenario:** Seek/tellg negative, short read, truncate/change, nonregular/missing/oversized file.

**Soll:** Typed error, bounded allocation und kein unvollständiger TextFile/Config publish.

- [ ] CORE-T28 · Fixture und Revision dokumentiert
- [ ] CORE-T28 · Soll-Ergebnis und Trace nachgewiesen

↳ [ENG · P0 · CORE-01 · CORE-P03a · Allgemeines readTextFile gegen Seek-/Größen-/Short-Read-Fehler härten](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-984fca49)
CORE-T28: Typed error, bounded allocation und kein unvollständiger TextFile/Config publish.

---

### CORE-T29 · Shared File Subscription

**Fixture / Szenario:** Zwei Config-Namen gleicher Pfad; unwatch einen, rewatch anderes Ziel, delete/recreate.

**Soll:** Verbleibender Watch erhält Änderungen; alte unnötige Subscription weg; error differenziert.

- [ ] CORE-T29 · Fixture und Revision dokumentiert
- [ ] CORE-T29 · Soll-Ergebnis und Trace nachgewiesen

↳ [ENG · P1 · CORE-08 · CORE-P03d · File Change Tracker mit Subscription Ownership und bounded Polling härten](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-26824f5a)
CORE-T29: Verbleibender Watch erhält Änderungen; alte unnötige Subscription weg; error differenziert.

---

### CORE-T30 · Invalid Config Reload

**Fixture / Szenario:** Valid A, invalid candidate B (syntax/schema/read), danach gültiges C, stale completion.

**Soll:** Active A bleibt verfügbar; error sichtbar; C erst nach safe commit; Competitive-Pin bleibt.

- [ ] CORE-T30 · Fixture und Revision dokumentiert
- [ ] CORE-T30 · Soll-Ergebnis und Trace nachgewiesen

↳ [ENG · P0 · CORE-08 · CORE-P03e · ConfigRegistry Last Known Good und transaktionale Publication einführen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-98b3b884)
CORE-T30: Active A bleibt verfügbar; error sichtbar; C erst nach safe commit; Competitive-Pin bleibt.

---

### CORE-T31 · Schema Migration

**Fixture / Szenario:** Golden vN/vN+1 und unknown/duplicate IDs, invalid references, serialized Runtime vs authored IDs.

**Soll:** Validierte reproduzierbare Migration; output unchanged on error; NET wire bleibt explizit.

- [ ] CORE-T31 · Fixture und Revision dokumentiert
- [ ] CORE-T31 · Soll-Ergebnis und Trace nachgewiesen

↳ [ENG · P1 · CORE-08 · CORE-P09a · Stabile Component Schema IDs und Property Reflection Registry entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-52df5ff5)
CORE-T31: Validierte reproduzierbare Migration; output unchanged on error; NET wire bleibt explizit.

---

### CORE-T33 · World Isolation

**Fixture / Szenario:** Zwei Preview/Match Worlds, entity/asset refs, deferred job während Reset.

**Soll:** Keine Cross-World-/Cross-Match-Mutation, sichere Epoch und immutable leases.

- [ ] CORE-T33 · Fixture und Revision dokumentiert
- [ ] CORE-T33 · Soll-Ergebnis und Trace nachgewiesen

↳ [ENG · P0 · CORE-01 · CORE-P02a · World-übergreifende Entity-Referenzen und World Epoch absichern](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-a709d97f)
CORE-T33: Keine Cross-World-/Cross-Match-Mutation, sichere Epoch und immutable leases.

---

### CORE-T34 · Replay Under Parallelism

**Fixture / Szenario:** Gleiche accepted commands/manifest/seed, serial vs 1/2/4/8 workers, shuffled completion.

**Soll:** Same-build kanonischer State/Events reproduzierbar; first divergence bei Abweichung; cross-compiler separat.

- [ ] CORE-T34 · Fixture und Revision dokumentiert
- [ ] CORE-T34 · Soll-Ergebnis und Trace nachgewiesen

↳ [ENG · P1 · CORE-06 · CORE-P06e · System Graph Execution, Parallel Batches und deterministischen Publish-Vertrag implementieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-9f23abff)
CORE-T34: Same-build kanonischer State/Events reproduzierbar; first divergence bei Abweichung; cross-compiler separat.

---

### 📈 Consumer-Abnahme

Core-Messmatrix und Rechenmodelle im kanonischen [02 · NovaCore Engine | QA, Benchmarks & Contracts](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/reference/Abnahme.md). Echte Game-/Studio-Workloads separat von synthetischen Entities und historischen CI-Nachweisen erfassen. Native UI/GPU/Owner und WAN nicht durch Headless ersetzen.

---

### 🚦 Acht Production Gates

- **G1 · Revision / Baseline** · Engine, Game, zwei Pins, compiler/hardware und funktionale Ausgangstests; neue Benchmarks getrennt.
- **G2 · Core Correctness** · CORE-T01–T17, T23–T30, fault injection und bounded parser/IO; keine partial commits.
- **G3 · ECS Backend Decision** · Identischer workload, query correctness, pointer/constructor/destructor/membership, measured decision.
- **G4 · Jobs / Concurrency** · CORE-T11/T18–T22/T34, serial vs workers, cycle/cancel/scope/race, keine Jolt-Parallelisierung ohne PHY-Gate.
- **G5 · Schema / Memory** · CORE-T21/T22/T25/T31/T32, memory high-water, leases, typed schema migrations.
- **G6 · SDK / Headless** · Private dependencies, minimal Core/ECS, installed SDK, actual link dependencies, Game-Pin compatibility.
- **G7 · Game / Studio Consumer** · Local/Private/Hosted 1v1/6v6, real loading/stop/config, Studio-to-Game-to-Headless; native/GPU/Owner separat.
- **G8 · Scale / Production** · Synthetische 12–100k Entities plus tatsächlicher Workload, P99/alloc/peak/worker traces, soak, sanitizers und replay; keine offene ungeklärte Invariant.

- [ ] G1 · Revision / Baseline · Nachweis offen
- [ ] G2 · Core Correctness · Nachweis offen
- [ ] G3 · ECS Backend Decision · Nachweis offen
- [ ] G4 · Jobs / Concurrency · Nachweis offen
- [ ] G5 · Schema / Memory · Nachweis offen
- [ ] G6 · SDK / Headless · Nachweis offen
- [ ] G7 · Game / Studio Consumer · Nachweis offen
- [ ] G8 · Scale / Production · Nachweis offen

↳ [NEM · P0 · CORE-12 · CORE-P10g · Nemisis Core-Consumer, Replay- und 6v6-Parität abnehmen](../tasks/CORE.md#nem-7f52d76a)
CORE-T14–T22/T28–T34; Game und Core-Consumer kompatibel; keine erfundene FPS- oder 6v6-Garantie.

**Vorhandene CI (früher geprüft, nicht neu ausgeführt):**
- [Novacore Headless CI 22/22 + installed SDK 1/1](https://github.com/YoungJibbit95/Novacore-Engine/actions/runs/47498348281)
- [Nemisis Headless CI 59/59 Ubuntu und Windows](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905805)
- [Separat fehlgeschlagener nativer Studio-/Software-Vulkan-Roundtrip](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905858)

**Testquellen:**
- [`tests/novacore_smoke_tests.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tests/novacore_smoke_tests.cpp)
- [`cmake/Tests.cmake`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/cmake/Tests.cmake)
- [`tests/hosted_match.py`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/hosted_match.py)
- [`game/src/player/PlayerSpawn.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSpawn.cpp)

**CORE Keywords:** `CORE` · `QA` · `ASan` · `UBSan` · `TSan` · `fuzzing` · `fault injection` · `replay` · `benchmark`

---

**🏷️ Keywords:** `Nemisis` · `qa` · `playtest`

---

<a name="kapitel-17"></a>

## 🧪 WLD · QA, Regressionen und Production Gates

**Veröffentlichte CI-Evidenz, im vorangegangenen World-Audit anhand Job-Logs überprüft:**

| Lauf / Datum | Ergebnis | Beleg |
| --- | --- | --- |
| Novacore Ubuntu Headless · 05.12.2026 | 22/22; WorldDocument, WorldSurface, WorldJSON, Editor CPU/Input/Assets bestanden; Installed SDK Consumer 1/1 | [Job 145606474150](https://github.com/YoungJibbit95/Novacore-Engine/actions/runs/47498348281/job/145606474150) |
| Nemisis Ubuntu Headless · 04.12.2026 | 59/59 inkl. authored world | [Job 145109750763](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905805/job/145109750763) |
| Nemisis Windows Headless · 04.12.2026 | 59/59 inkl. authored world | [Job 145109750548](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905805/job/145109750548) |
| Nemisis Native Studio · 04.12.2026 | fehlgeschlagen: `Editor exited before construction`; Ursache offen | [Job 145109749214](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905858/job/145109749214) |

Kein neu ausgeführter Build oder Test. Native Software-Vulkan-/GPU-/Owner-Gates getrennt. Nysa Editor Map Test ist im CMake registriert, sein aktueller grüner nativer Lauf wurde nicht nachgewiesen. Headless Game verwendet Consumer-Pin; nicht automatisch mit Engine Main gleichsetzen.

**Benchmark-Matrix (Vorschläge, nicht gemessen):** Objects 100/1k/10k/50k/100k; static colliders vorhandene Maps +512/4096/16384 synthetisch; XZ cells16/32/64m; foliage1k/10k/100k; 1/2/12 players; 1080/1440/2160p; 60/144/165fps; Windows/Linux Release, definierte Referenz-CPU/GPU/Treiber, exact pins, fixed camera route day/night, cold/warm cache. Synthetische Workloads überschreiten teilweise bestehende 4096/Physics limits; erst passende neue Profile erlauben. Metriken: p50/p95/p99, GPU pass timestamps, CPU critical path, submitted/culled instances/indices/draws, unique CPU/GPU bytes/peak/residency, queue age, map load-to-ready, cancellation latency, cache hit, allocated/retired resources. Ziele zur Evaluation: world scene update P99 <=0,20ms; extraction <=0,25ms; visibility/batch prep <=0,30ms; keine ungeplante synchrone IO während Playing. RND-Zeiten nicht doppelt zählen; 165 FPS = 6,06 ms Frameintervall, kein gemessener FPS. Visual-only edits ändern gameplay hash nicht; actual collision/manifest fully resident before Playing. Hardware und Owner-Abnahme offen.

- **Neue WLD-Testnachweise · 0 von 17 in diesem Projekt ausgeführt** · 0 %

Die Progress-Bar bezeichnet ausschließlich die neuen Prüffälle aus dieser Planung; historische CI nicht als neu ausgeführt zählen.

### WLD-T02 · Engine-/Game-Pin-Mismatch

**Szenario:** Neuen Studio-Export in älterem Game-Pin v3 und gepaartem v4 Candidate laden.

**Erwartung / Abnahme:** Mismatch vor Spielstart diagnostiziert; kein stilles v4 downgrade.

- [ ] WLD-T02 Fixture / Revision festlegen
- [ ] Test ausführen, Resultat und Artefakte sichern
- [ ] Abnahme bzw. Failure reproduzierbar dokumentieren

↳ [ENG · P0 · WLD-01 · WLD-P02a · World-Schema- und Consumer-Capabilities explizit verhandeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/WLD.md#eng-8a00365f)
Zugehöriger Auftrag für WLD-T02. WLD-T01–04; Unsupported schema ohne Datenverlust; #128-/Pin-Aktualisierung nur nach eigenem Gate.

↳ [NEM · P0 · WLD-01 · WLD-P02c · World-Schema-4-Consumer-Gate am tatsächlichen Game-/Studio-Pin durchführen](../tasks/WLD.md#nem-743e66c1)
Zugehöriger Auftrag für WLD-T02. WLD-T01/T02/T10/T12/T34; aktuelle v3-Policy bleibt bis zur freigegebenen v4-Adoption erhalten.

↳ [NEM · P0 · WLD-01 · WLD-P03a · Prototype- und Match-Textreader mit kumulierten Budgets härten](../tasks/WLD.md#nem-52a093a3)
Zugehöriger Auftrag für WLD-T02. WLD-T02/T04/T15/T33; ungültiger Kandidat wird vollständig abgelehnt; normale Maps bleiben lesbar.

### WLD-T05 · Persistent Object Identity

**Szenario:** Native model/light/prop löschen, umsortieren, promoten, save/reopen, stable references.

**Erwartung / Abnahme:** Unveränderte IDs stabil; migration/removed references ausdrücklich behandelt.

- [ ] WLD-T05 Fixture / Revision festlegen
- [ ] Test ausführen, Resultat und Artefakte sichern
- [ ] Abnahme bzw. Failure reproduzierbar dokumentieren

↳ [NEM · P0 · WLD-02 · WLD-P03c · Persistente Nysa-Record-IDs und Promotion-Referenzen absichern](../tasks/WLD.md#nem-d2ab168c)
Zugehöriger Auftrag für WLD-T05. WLD-T05/T16/T17; bestehender 414-Objekte-Fixture und No-op-Roundtrip erhalten.

↳ [STU · P1 · WLD-10 · WLD-P04h · World Outliner, Layers und Prefab-Overrides im bestehenden World Workspace integrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/WLD.md#stu-b48bda7c)
Zugehöriger Auftrag für WLD-T05. WLD-T05–09/T31; backendneutrale Editor-API, keine private ECS Store-Mutation.

↳ [STU · P0 · WLD-10 · WLD-P03d · Byte-bounded Editor History, sichere Source Revision und Recovery ergänzen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/WLD.md#stu-1b36d65b)
Zugehöriger Auftrag für WLD-T05. WLD-T05/T16/T18/T31/T36; alte History-/Save-Tests bleiben gültig.

### WLD-T10 · Mesh Collision

**Szenario:** None/inherit/explicit box/compound metadata und tatsächlicher KCC/Jolt optional consumer.

**Erwartung / Abnahme:** Explizite proxies mit stabilen IDs und exakten transforms; dekorative meshes keine versteckte collision.

- [ ] WLD-T10 Fixture / Revision festlegen
- [ ] Test ausführen, Resultat und Artefakte sichern
- [ ] Abnahme bzw. Failure reproduzierbar dokumentieren

↳ [NEM · P0 · WLD-01 · WLD-P02c · World-Schema-4-Consumer-Gate am tatsächlichen Game-/Studio-Pin durchführen](../tasks/WLD.md#nem-743e66c1)
Zugehöriger Auftrag für WLD-T10. WLD-T01/T02/T10/T12/T34; aktuelle v3-Policy bleibt bis zur freigegebenen v4-Adoption erhalten.

↳ [NEM · P1 · WLD-11 · WLD-P04g · Frontier Yard als modularen Prefab-/Material-Consumer pilotieren](../tasks/WLD.md#nem-5d5a8248)
Zugehöriger Auftrag für WLD-T10. WLD-T08/T10/T11/T25/T26/T34; bestehende 81 Objekt-Records als Referenz, kein Verlust.

### WLD-T12 · Unsupported Collision Transform

**Szenario:** Arbitrary pitch/roll bei nur unterstützter yaw/orthogonal policy, negative/invalid scale.

**Erwartung / Abnahme:** Explizite Ablehnung ohne geometrisch falschen Ersatz oder partial collider.

- [ ] WLD-T12 Fixture / Revision festlegen
- [ ] Test ausführen, Resultat und Artefakte sichern
- [ ] Abnahme bzw. Failure reproduzierbar dokumentieren

↳ [NEM · P0 · WLD-01 · WLD-P02c · World-Schema-4-Consumer-Gate am tatsächlichen Game-/Studio-Pin durchführen](../tasks/WLD.md#nem-743e66c1)
Zugehöriger Auftrag für WLD-T12. WLD-T01/T02/T10/T12/T34; aktuelle v3-Policy bleibt bis zur freigegebenen v4-Adoption erhalten.

### WLD-T13 · Spawn Clearance

**Szenario:** Floating/blocked/narrow/valid support, lokal und .match roster, actual controller check.

**Erwartung / Abnahme:** Klarer reason, keine unzulässige correction und nur gültige spawn publication.

- [ ] WLD-T13 Fixture / Revision festlegen
- [ ] Test ausführen, Resultat und Artefakte sichern
- [ ] Abnahme bzw. Failure reproduzierbar dokumentieren

↳ [NEM · P0 · WLD-01 · WLD-P02d · Lokalen Playtest als abgestufte World-Validation organisieren](../tasks/WLD.md#nem-5194d91a)
Zugehöriger Auftrag für WLD-T13. WLD-T03/T13/T14/T15/T32; alte Positiv-/Negativtests erhalten; Output bei Fehler unverändert.

↳ [ENG · P1 · WLD-09 · WLD-P09c · Authored Spawn-/Traversal-Profile und Clearance-Reports bereitstellen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/WLD.md#eng-a094bcf2)
Zugehöriger Auftrag für WLD-T13. WLD-T13/T14/T32/T33; keine unabhängige Editor-KCC-Simulation.

↳ [STU · P0 · WLD-10 · WLD-P10a · Abgestufte World Validation und Preview Snapshot Playtest bereitstellen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/WLD.md#stu-1bc03887)
Zugehöriger Auftrag für WLD-T13. WLD-T13/T16/T34; vorhandene #128- und native roundtrip tasks nicht ersetzen.

### WLD-T14 · Spawn an Geometry Seam

**Szenario:** Spawn über benachbarte tragende tiles/boxes und edge clearance.

**Erwartung / Abnahme:** Gemeinsame PHY support policy angewandt; konservative legacy restriction als solche dokumentiert.

- [ ] WLD-T14 Fixture / Revision festlegen
- [ ] Test ausführen, Resultat und Artefakte sichern
- [ ] Abnahme bzw. Failure reproduzierbar dokumentieren

↳ [NEM · P0 · WLD-01 · WLD-P02d · Lokalen Playtest als abgestufte World-Validation organisieren](../tasks/WLD.md#nem-5194d91a)
Zugehöriger Auftrag für WLD-T14. WLD-T03/T13/T14/T15/T32; alte Positiv-/Negativtests erhalten; Output bei Fehler unverändert.

↳ [ENG · P1 · WLD-09 · WLD-P09c · Authored Spawn-/Traversal-Profile und Clearance-Reports bereitstellen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/WLD.md#eng-a094bcf2)
Zugehöriger Auftrag für WLD-T14. WLD-T13/T14/T32/T33; keine unabhängige Editor-KCC-Simulation.

### WLD-T16 · Nysa Native Roundtrip

**Szenario:** 414 expected projected objects, no-edit bytes, edited line, overlay, protected refs.

**Erwartung / Abnahme:** Original bytes bei no-op; edit roundtrip verlustfrei innerhalb unterstützter Felder.

- [ ] WLD-T16 Fixture / Revision festlegen
- [ ] Test ausführen, Resultat und Artefakte sichern
- [ ] Abnahme bzw. Failure reproduzierbar dokumentieren

↳ [NEM · P0 · WLD-02 · WLD-P03c · Persistente Nysa-Record-IDs und Promotion-Referenzen absichern](../tasks/WLD.md#nem-d2ab168c)
Zugehöriger Auftrag für WLD-T16. WLD-T05/T16/T17; bestehender 414-Objekte-Fixture und No-op-Roundtrip erhalten.

↳ [STU · P0 · WLD-10 · WLD-P10a · Abgestufte World Validation und Preview Snapshot Playtest bereitstellen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/WLD.md#stu-1bc03887)
Zugehöriger Auftrag für WLD-T16. WLD-T13/T16/T34; vorhandene #128- und native roundtrip tasks nicht ersetzen.

### WLD-T17 · Native Promotion

**Szenario:** Texture/scale/non-yaw native model promote, repeated save/reopen, associated collider.

**Erwartung / Abnahme:** Promotion stable remap; keine still verlorenen source/links oder kollisionsändernde Magie.

- [ ] WLD-T17 Fixture / Revision festlegen
- [ ] Test ausführen, Resultat und Artefakte sichern
- [ ] Abnahme bzw. Failure reproduzierbar dokumentieren

↳ [NEM · P0 · WLD-02 · WLD-P03c · Persistente Nysa-Record-IDs und Promotion-Referenzen absichern](../tasks/WLD.md#nem-d2ab168c)
Zugehöriger Auftrag für WLD-T17. WLD-T05/T16/T17; bestehender 414-Objekte-Fixture und No-op-Roundtrip erhalten.

### WLD-T18 · Cook Source Protection

**Szenario:** Isolierte Arbeitskopie mit authored overlay, partial --layer, staged cook failure.

**Erwartung / Abnahme:** Keine Änderung der Source bei partial/failure, neue Outputs nur vollständig publiziert.

- [ ] WLD-T18 Fixture / Revision festlegen
- [ ] Test ausführen, Resultat und Artefakte sichern
- [ ] Abnahme bzw. Failure reproduzierbar dokumentieren

↳ [NEM · P0 · WLD-01 · WLD-P03b · Lore-Cooker von authored Working Copies und Publish-Pfaden entkoppeln](../tasks/WLD.md#nem-51d9a9a3)
Zugehöriger Auftrag für WLD-T18. WLD-T18/T19; Originaldatei bleibt bei Teilcook/Failure bytegleich; keine fehlenden Artefakte in publizierter Revision.

↳ [STU · P0 · WLD-10 · WLD-P03d · Byte-bounded Editor History, sichere Source Revision und Recovery ergänzen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/WLD.md#stu-1b36d65b)
Zugehöriger Auftrag für WLD-T18. WLD-T05/T16/T18/T31/T36; alte History-/Save-Tests bleiben gültig.

### WLD-T23 · Streaming Cancellation

**Szenario:** Map switch/teleport, slow IO und completion alter epoch; partial GPU upload.

**Erwartung / Abnahme:** Kein alter world result veröffentlicht; resources sauber retired; latest valid state bleibt.

- [ ] WLD-T23 Fixture / Revision festlegen
- [ ] Test ausführen, Resultat und Artefakte sichern
- [ ] Abnahme bzw. Failure reproduzierbar dokumentieren

↳ [ENG · P1 · WLD-06 · WLD-P06c · World Cell Relevance und Prefetch als AST-Streaming-Consumer entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/WLD.md#eng-cf7064da)
Zugehöriger Auftrag für WLD-T23. WLD-T22/T23/T35; keine blockierende ungeplante IO während Playing; AST bleibt IO/Decode-Owner.

↳ [ENG · P1 · WLD-06 · WLD-P06d · Cell Residency und gemeinsame Asset-Leases über World-Lifecycle organisieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/WLD.md#eng-05094b47)
Zugehöriger Auftrag für WLD-T23. WLD-T23/T24/T36; kein premature free oder unbemerkter gameplay collider unload.

↳ [NEM · P1 · WLD-06 · WLD-P06e · Map Loading und Visual Cell Streaming in Nemisis pilotieren](../tasks/WLD.md#nem-6391addc)
Zugehöriger Auftrag für WLD-T23. WLD-T23/T24/T36; kein falscher World Publish oder ungeplanter sync IO während Playing.

### WLD-T24 · Gameplay Residency

**Szenario:** Visual cells evict/pressure/optional visual failure während aktivem Match; server-only load.

**Erwartung / Abnahme:** Gameplay shape/spawn/manifest unverändert und vollständig resident bis Match-Ende.

- [ ] WLD-T24 Fixture / Revision festlegen
- [ ] Test ausführen, Resultat und Artefakte sichern
- [ ] Abnahme bzw. Failure reproduzierbar dokumentieren

↳ [ENG · P1 · WLD-06 · WLD-P06d · Cell Residency und gemeinsame Asset-Leases über World-Lifecycle organisieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/WLD.md#eng-05094b47)
Zugehöriger Auftrag für WLD-T24. WLD-T23/T24/T36; kein premature free oder unbemerkter gameplay collider unload.

↳ [NEM · P0 · WLD-09 · WLD-P09d · Nemisis World-Package-Adapter und Gameplay-Fingerprint-Parität integrieren](../tasks/WLD.md#nem-b645f5f8)
Zugehöriger Auftrag für WLD-T24. WLD-T24/T32/T33; client/server identische gameplay-relevante Inputs, ohne Render-Pflicht.

↳ [NEM · P1 · WLD-06 · WLD-P06e · Map Loading und Visual Cell Streaming in Nemisis pilotieren](../tasks/WLD.md#nem-6391addc)
Zugehöriger Auftrag für WLD-T24. WLD-T23/T24/T36; kein falscher World Publish oder ungeplanter sync IO während Playing.

### WLD-T26 · Material Variant

**Szenario:** Eine Geometry mit mehreren Textur-/Tiling-Varianten und echter UV topology variant.

**Erwartung / Abnahme:** Kompatible material variants share geometry, echte variants begründet, visuelle parity.

- [ ] WLD-T26 Fixture / Revision festlegen
- [ ] Test ausführen, Resultat und Artefakte sichern
- [ ] Abnahme bzw. Failure reproduzierbar dokumentieren

↳ [NEM · P1 · WLD-07 · WLD-P07e · Nemisis World-Presentation auf gemeinsame Instance-/Material-/LOD-Verträge migrieren](../tasks/WLD.md#nem-158107bc)
Zugehöriger Auftrag für WLD-T26. WLD-T25–28/T35; historische visuelle Identität erhalten; Owner review offen.

↳ [NEM · P1 · WLD-11 · WLD-P04g · Frontier Yard als modularen Prefab-/Material-Consumer pilotieren](../tasks/WLD.md#nem-5d5a8248)
Zugehöriger Auftrag für WLD-T26. WLD-T08/T10/T11/T25/T26/T34; bestehende 81 Objekt-Records als Referenz, kein Verlust.

### WLD-T28 · LOD Transition

**Szenario:** 16/22m near/far, coverage threshold crossing, camera cut/FOV, shadow LOD.

**Erwartung / Abnahme:** Stabile selection und fallback; Collision und competitive visibility unverändert.

- [ ] WLD-T28 Fixture / Revision festlegen
- [ ] Test ausführen, Resultat und Artefakte sichern
- [ ] Abnahme bzw. Failure reproduzierbar dokumentieren

↳ [ENG · P1 · WLD-07 · WLD-P07c · World Geometry Variant Profile und LOD-/HLOD-Übergangsverträge liefern](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/WLD.md#eng-65f06e3e)
Zugehöriger Auftrag für WLD-T28. WLD-T28/T24/T35; keine LOD-Popping-/Visibility-Regression im definierten Profil.

↳ [NEM · P1 · WLD-07 · WLD-P07e · Nemisis World-Presentation auf gemeinsame Instance-/Material-/LOD-Verträge migrieren](../tasks/WLD.md#nem-158107bc)
Zugehöriger Auftrag für WLD-T28. WLD-T25–28/T35; historische visuelle Identität erhalten; Owner review offen.

### WLD-T29 · Terrain Seam

**Szenario:** Legacy Nysa shelf und neuer tile/heightfield candidate, border, hole, slope, step, support.

**Erwartung / Abnahme:** Keine unzulässige Lücke oder Ground loss; measured visual/physics difference und feel gate.

- [ ] WLD-T29 Fixture / Revision festlegen
- [ ] Test ausführen, Resultat und Artefakte sichern
- [ ] Abnahme bzw. Failure reproduzierbar dokumentieren

↳ [ENG · P1 · WLD-08 · WLD-P08a · Terrain Tile Source, Material Layers und Seam-Verträge definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/WLD.md#eng-0794215b)
Zugehöriger Auftrag für WLD-T29. WLD-T29; keine neue RND heightfield shader oder PHY solver Implementierung.

↳ [NEM · P1 · WLD-08 · WLD-P08d · Nysa-Terrain-Shelf gegen gemeinsamen Terrain-/Collision-Vertrag evaluieren](../tasks/WLD.md#nem-c69ebf52)
Zugehöriger Auftrag für WLD-T29. WLD-T29/T35; dokumentierter Vergleich, keine ungeprüfte Collision-Änderung.

↳ [STU · P1 · WLD-10 · WLD-P08f · Terrain- und Foliage-Authoring als kleine validierte Slices integrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/WLD.md#stu-7146148c)
Zugehöriger Auftrag für WLD-T29. WLD-T29–31/T34; kein vollständiger Landschaftseditor ohne Runtime-Consumer.

### WLD-T32 · Gameplay Marker

**Szenario:** Typed spawn/interaction/trigger/traversal asset through Studio, Game, headless.

**Erwartung / Abnahme:** Actual supported consumer instantiates; unsupported modes diagnostic, kein stilles no-op.

- [ ] WLD-T32 Fixture / Revision festlegen
- [ ] Test ausführen, Resultat und Artefakte sichern
- [ ] Abnahme bzw. Failure reproduzierbar dokumentieren

↳ [ENG · P1 · WLD-09 · WLD-P09b · Typed World Gameplay Markers und Archetype Mapping an GPL anbinden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/WLD.md#eng-f5a8d968)
Zugehöriger Auftrag für WLD-T32. WLD-T32/T33; neue Marker nicht automatisch als implementierte Game Mode Features deklarieren.

↳ [NEM · P1 · WLD-09 · WLD-P09e · Authored Gameplay Entities im Training und Match tatsächlich konsumieren](../tasks/WLD.md#nem-0304167f)
Zugehöriger Auftrag für WLD-T32. WLD-T32/T33/T34; keine unimplementierten Objective-Modi implizit aktivieren.

### WLD-T33 · Gameplay Manifest

**Szenario:** Legacy/Helion/Nysa .map/.match & world package, visual-only vs geometry/roster edit, order sensitivity.

**Erwartung / Abnahme:** Identische gameplay revision for compatible builds; mismatch vor Playing; visuals getrennt.

- [ ] WLD-T33 Fixture / Revision festlegen
- [ ] Test ausführen, Resultat und Artefakte sichern
- [ ] Abnahme bzw. Failure reproduzierbar dokumentieren

↳ [ENG · P1 · WLD-04 · WLD-P09a · Gameplay-/Visual-World-Package und getrennte Revisionsverträge spezifizieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/WLD.md#eng-776a2f5e)
Zugehöriger Auftrag für WLD-T33. WLD-T19/T24/T33; manifest mismatch vor Playing erkennen; AST/SRV/NET Tasks bleiben kanonisch.

↳ [NEM · P0 · WLD-09 · WLD-P09d · Nemisis World-Package-Adapter und Gameplay-Fingerprint-Parität integrieren](../tasks/WLD.md#nem-b645f5f8)
Zugehöriger Auftrag für WLD-T33. WLD-T24/T32/T33; client/server identische gameplay-relevante Inputs, ohne Render-Pflicht.

↳ [NEM · P1 · WLD-11 · WLD-P09f · Helion als zweiten World-Package- und Multiplayer-Consumer prüfen](../tasks/WLD.md#nem-d1565fe4)
Zugehöriger Auftrag für WLD-T33. WLD-T33/T35/T36; zweiter Consumer, keine separate Match Runtime.

### WLD-T35 · 6v6 Map Performance

**Szenario:** Frontier/Nysa/Helion benchmark exact hardware/build/route, 1/2/12 players, cold/warm, day/night.

**Erwartung / Abnahme:** P50/P95/P99 CPU/GPU, draw/bytes/memory and stalls vs agreed target; no unmeasured claims.

- [ ] WLD-T35 Fixture / Revision festlegen
- [ ] Test ausführen, Resultat und Artefakte sichern
- [ ] Abnahme bzw. Failure reproduzierbar dokumentieren

↳ [NEM · P0 · WLD-12 · WLD-P10b · Nemisis World- und 6v6-Consumer-Acceptance abnehmen](../tasks/WLD.md#nem-8903ddff)
Zugehöriger Auftrag für WLD-T35. WLD-T24/T33–36; kein Freigabeversprechen bei fehlender Consumer-/Owner-Abnahme.

↳ [ENG · P0 · WLD-12 · WLD-P01b · World-Contract-, Cook-, Spatial- und Resource-Acceptance durchführen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/WLD.md#eng-af3ecbf5)
Zugehöriger Auftrag für WLD-T35. G1–G8; keine Produktionsfreigabe ohne alle erforderlichen fachlichen Gates.

### 🚦 G1–G8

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

↳ [NEM · P0 · WLD-12 · WLD-P10b · Nemisis World- und 6v6-Consumer-Acceptance abnehmen](../tasks/WLD.md#nem-8903ddff)
Kanonische native Aufgabe; vollständiger Auftrag, Abnahmekriterien, Subtasks und Abhängigkeiten im Task.

---

<a name="kapitel-18"></a>

## 🎧 AUD · QA, Regression & Production Gates

**Geplant** **Audit 06.12.2026**

### 🔬 Belegte Ausgangslage und Revisionskette

Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game/UI-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf` · Audit 06.12.2026. Nur Quellcode-/vorhandene CI-Evidenz, keine neue Implementierung, Geräte- oder Hörabnahme.

- Engine-Audio-Header und CPP sind auf Main und dem Game-Pin **bytegleich**: `AudioOutput.hpp` Blob `253e504ecf81dcf761dcdb0fb8534741096e1815`, `AudioOutput.cpp` Blob `0b5865fa7849234542309f0ed90511e84930484c`. Das bestätigt nur diese Dateien, nicht identische SDL-/Build-/Hardware-Konfigurationen.
- `nemisis_game_audio_tests` bestand in den veröffentlichten Headless-Job-Logs vom **04.12.2026** unter Ubuntu Clang (0,01 s) und Windows MSVC (0,04 s); beide Suites 59/59. Laufzeit des Tests ist keine Audiolatenz. Quellen: [CI Ubuntu Job 145109750763](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905805/job/145109750763) · [CI Windows Job 145109750548](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905805/job/145109750548).
- CMake registriert `nemisis_game_audio_tests` ohne `--device`. `deviceSmoke()` ist separater Testpfad: Open, vier Silence-Voices, gleichpriorisierte Ablehnung, höhere Priority, Play/Close/Reopen. Er wurde hier nicht neu ausgeführt; auch die CI-Nachweise bestätigen ihn nicht.
- Native Studio CI bleibt gesondert offen: [Run 47352905858](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905858), „Editor exited before construction“. Keine Audio-Ursache daraus ableiten.
- `vcpkg.json` deklariert miniaudio; Integrations-README beschreibt Paketverfügbarkeit, nicht laufenden Consumer. Kein produktiver miniaudio-, HRTF-, Acoustic- oder Voice-Chat-Consumer nachgewiesen. [`vcpkg.json`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/vcpkg.json) · [`docs/integrations/README.md`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/docs/integrations/README.md).

### 🧪 Benchmarks und Production Gates (Planungsannahmen)

- 48 kHz: 128/256/512 Frames = 2,67/5,33/10,67 ms; nominell 256×2/48.000 = 10,67 ms für zwei Blöcke, **nicht** gesamte End-to-End-Latenz. 165 FPS ≈6,06 ms Renderintervall; separate Critical Paths. Audio Command Prep CPU P99 ≤0,10 ms/Frame, Listener/Emitter Update ≤0,15 ms/Frame, Acoustic Queries separates begrenztes Budget. Mixer P99 ≤25 % Blockdauer als erster Kandidat (1,33 ms bei 256/48k); max/Jitter/Deadline/Underrun zusätzlich. Keine ungeplanten Heap Allocations im vereinbarten Callback-Normalprofil, 0 Underruns im definierten Soak, keine unbeabsichtigten doppelten bestätigten Events; keine unbounded Queues. Nicht gemessen, Referenzhardware und Szenario noch festlegen; nicht einfach zu Render-FPS addieren.
- Matrix: 4/16/32/64/128 physical voices, 64/256/1024 logical, 1/2/12 Spieler, Stereo/HRTF, direct/occlusion/room/baked probes, 0/2/8/16 Streams synthetisch, 30/60/144/165/240 FPS, 60/120/128 Hz, 128/256/512 frames, kurz/1h/4h, Windows/Linux, Kabel/USB/Bluetooth. Hohe Profile sind synthetische Evaluationsworkloads, keine gemessenen Szenen.
- Trace: Event create → queue → scheduled sample → DSP/mix → device buffer → OS/driver → physical output. Separate monotonic software timing und physischer Loopback (nicht CTest-Zeit). Requested/active/virtual/preempted/rejected, Queue High Water, P50/P95/P99/max block work und jitter, underruns, device format/change, decode memory, acoustic query time, tail memory. Reproduzierbare exact revisions, build flags, sample rate, device, hardware, duration, workload, test outputs und drop reasons archivieren.

- **AUD Testfälle gesamt** · 36
- **Neue Tests ausgeführt** · 0
- **Production Gates** · 8

- **Neue AUD-Gates belegt · 0/8** · 0 %

---

### AUD-T01 · Existing synthesized clips

**Fixture / Ausführung:** Alle zwölf Cues 2× synthesize; Dauer, Endpunkte, Signal, distinct clips, Same-Build sample equality.

**Abnahme:** Vorhandenes testClips bleibt grün. Keine Cross-libm Bitidentität behaupten.

- [ ] Fixture implementiert und Revision dokumentiert
- [ ] Test tatsächlich ausgeführt
- [ ] Trace/Log und Abnahme archiviert

↳ [ENG · P0 · AUD-00 · AUD-P01a · AudioOutput-Baseline und Offline-/Device-Diagnostik erfassen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-45c1446c)
AUD-T01–05, T06–08: Baseline reproduzierbar, keine behauptete Hardwareabnahme aus Headless-CI.

---

### AUD-T02 · Silent backend

**Fixture / Ausführung:** SDL-off/Null-Ausgabe, ungeöffnetes Device, headless Match und Offline Event Trace.

**Abnahme:** Spiel/Server ohne Device; keine unerwartete Capture-/Device-Initialisierung.

- [ ] Fixture implementiert und Revision dokumentiert
- [ ] Test tatsächlich ausgeführt
- [ ] Trace/Log und Abnahme archiviert

↳ [ENG · P0 · AUD-00 · AUD-P01a · AudioOutput-Baseline und Offline-/Device-Diagnostik erfassen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-45c1446c)
AUD-T01–05, T06–08: Baseline reproduzierbar, keine behauptete Hardwareabnahme aus Headless-CI.

---

### AUD-T03 · Device initialization failure

**Fixture / Ausführung:** Fehler an SDL Init, Open, Stream Create, Bind, Gain und Resume injizieren.

**Abnahme:** RAII und Subsystem-Lease korrekt; definierter Status, keine halbfertige Publication.

- [ ] Fixture implementiert und Revision dokumentiert
- [ ] Test tatsächlich ausgeführt
- [ ] Trace/Log und Abnahme archiviert

↳ [ENG · P0 · AUD-01 · AUD-P04a · Device Failure und sicheren SDL-Startup-/Shutdown-Vertrag härten](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-6fe64d77)
AUD-T02–05: kontrollierter Ausfall und Recovery; kein blockierender Retry im Tick.

---

### AUD-T04 · Device removal / recovery

**Fixture / Ausführung:** Testbackend und physische Gerätewechsel/Suspend; Reopen bei laufendem Loop.

**Abnahme:** Kontrollierter Retry, kein Hänger, alte One-shots nicht wiederholen.

- [ ] Fixture implementiert und Revision dokumentiert
- [ ] Test tatsächlich ausgeführt
- [ ] Trace/Log und Abnahme archiviert

↳ [ENG · P0 · AUD-03 · AUD-P04d · Audio Device State Machine und Formatwechsel im neuen Backend integrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-96bee80a)
AUD-T03–05, T15: reproduzierbare Recovery ohne Hänger oder Replay alter One-shots.

---

### AUD-T05 · Output format change

**Fixture / Ausführung:** 44,1/48/96 kHz, Mono/Stereo, variable Callbackgröße und Resampling.

**Abnahme:** Korrekte Frames/Channels, endliche Samples, explizite Clock-Discontinuity.

- [ ] Fixture implementiert und Revision dokumentiert
- [ ] Test tatsächlich ausgeführt
- [ ] Trace/Log und Abnahme archiviert

↳ [ENG · P0 · AUD-03 · AUD-P04b · Sample Clock und blockgenaues Audio Scheduling entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-6f69b357)
AUD-T05, T16, T34: kein Gameplay-Zeitdrift, reproduzierbare Sample Scheduling Resultate.

---

### AUD-T06 · Voice pool saturation

**Fixture / Ausführung:** Vier Referenzvoices füllen; neue gleiche Priorität; neue 32/64/128 Profile und Reservations.

**Abnahme:** Admission/Reject erwartungsgemäß; bounded pool und Queue.

- [ ] Fixture implementiert und Revision dokumentiert
- [ ] Test tatsächlich ausgeführt
- [ ] Trace/Log und Abnahme archiviert

↳ [ENG · P0 · AUD-01 · AUD-P03a · Bestehenden SDL-Voice-Pfad gegen falsche Idle-Erkennung und harte Preemption absichern](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-e14bd59e)
AUD-T06–09: klare Admission-Resultate, keine falsche Behauptung über hörbares Ende.

---

### AUD-T07 · Voice priority

**Fixture / Ausführung:** Niedrige, gleiche, höhere Priorität und definierte Tie-break-Fälle im gleichen Block.

**Abnahme:** Reproduzierbare Auswahl; keine unbeabsichtigte Änderung vorhandener Cues.

- [ ] Fixture implementiert und Revision dokumentiert
- [ ] Test tatsächlich ausgeführt
- [ ] Trace/Log und Abnahme archiviert

↳ [ENG · P0 · AUD-01 · AUD-P03a · Bestehenden SDL-Voice-Pfad gegen falsche Idle-Erkennung und harte Preemption absichern](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-e14bd59e)
AUD-T06–09: klare Admission-Resultate, keine falsche Behauptung über hörbares Ende.

---

### AUD-T08 · Voice stealing

**Fixture / Ausführung:** Nichtnull Testsignal verdrängen; Offline-Diskontinuität und hörbare Transition getrennt bewerten.

**Abnahme:** Fade/Tail-Reserve eingehalten; kein unkontrolliertes Clear/Click.

- [ ] Fixture implementiert und Revision dokumentiert
- [ ] Test tatsächlich ausgeführt
- [ ] Trace/Log und Abnahme archiviert

↳ [ENG · P1 · AUD-05 · AUD-P05f · Voice Admission, Concurrency Groups und kontrolliertes Stealing entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-5fc1c954)
AUD-T06–10, T34: nachvollziehbare bounded Voice Selection, keine Fairnessänderung durch bloße Quality-Stufe.

---

### AUD-T09 · Voice handle reuse

**Fixture / Ausführung:** Stop/Update nach Retire, Slot-Reuse und World Reset.

**Abnahme:** Stale Handle ändert keine neue Voice; Leases bis DSP-Tail-Ende gültig.

- [ ] Fixture implementiert und Revision dokumentiert
- [ ] Test tatsächlich ausgeführt
- [ ] Trace/Log und Abnahme archiviert

↳ [ENG · P1 · AUD-05 · AUD-P05e · Generational Voice Handles und vollständigen Playback-Lifecycle implementieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-ce4abf24)
AUD-T08–10, T15: kontrolliertes individuelles Playback ohne stale handles.

---

### AUD-T10 · Virtualized loop

**Fixture / Ausführung:** Loop mehrfach virtualisieren/reactivieren und Sample Cursor mit Referenz vergleichen.

**Abnahme:** Passende Loop-Phase, keine doppelte Instance, abgelaufener One-shot wird nicht nachgeholt.

- [ ] Fixture implementiert und Revision dokumentiert
- [ ] Test tatsächlich ausgeführt
- [ ] Trace/Log und Abnahme archiviert

↳ [ENG · P1 · AUD-05 · AUD-P05g · Logische Sound Instances und Virtualized Loop Playback entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-5cb17e29)
AUD-T10, T15, T34: Loop-Kontinuität und bounded Lifetime.

---

### AUD-T11 · Multiple equal events

**Fixture / Ausführung:** Zwei verschiedene Events gleicher Cue-Klasse im Tick und doppelter Landing-Kontakt.

**Abnahme:** Zwei echte Events bleiben getrennt; identisches Contact Event einmal.

- [ ] Fixture implementiert und Revision dokumentiert
- [ ] Test tatsächlich ausgeführt
- [ ] Trace/Log und Abnahme archiviert

↳ [ENG · P0 · AUD-01 · AUD-P02a · Audio Event Request als typisierten Consumer gemeinsamer Gameplay-Events definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-edc58c6e)
AUD-T11–16: eindeutige Event-Identität, kein zweiter Gameplay-Event-Bus.

---

### AUD-T12 · Event deduplication

**Fixture / Ausführung:** Gleiche ID aus Prediction, Bestätigung und Replay; verschiedene Life/Source IDs.

**Abnahme:** Genau einmal logische Präsentation je bestätigter ID, bounded History.

- [ ] Fixture implementiert und Revision dokumentiert
- [ ] Test tatsächlich ausgeführt
- [ ] Trace/Log und Abnahme archiviert

↳ [ENG · P0 · AUD-01 · AUD-P02a · Audio Event Request als typisierten Consumer gemeinsamer Gameplay-Events definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-edc58c6e)
AUD-T11–16: eindeutige Event-Identität, kein zweiter Gameplay-Event-Bus.

---

### AUD-T13 · Prediction replay

**Fixture / Ausführung:** Pending Commands bei Snapshot-Reconciliation neu simulieren, neu akzeptierte Inputs separat trace.

**Abnahme:** Kein erneutes Audio aus reinem Replay; lokale Vorhersage nachvollziehbar.

- [ ] Fixture implementiert und Revision dokumentiert
- [ ] Test tatsächlich ausgeführt
- [ ] Trace/Log und Abnahme archiviert

↳ [NEM · P0 · AUD-01 · AUD-P02c · Match-Audio von Counter-Differenzen auf tatsächliche neue Presentation-Events umstellen](../tasks/AUD.md#nem-3c13ef57)
AUD-T12–15: keine doppelten oder aus Reconciliation erfundenen Cues.

---

### AUD-T14 · Snapshot counter correction

**Fixture / Ausführung:** Counter rückwärts/vorwärts korrigieren, Equipment Switch, mehrere Results im Snapshot.

**Abnahme:** Kein aus bloßer Counter-Korrektur erfundenes Event; echte neue Results erhalten.

- [ ] Fixture implementiert und Revision dokumentiert
- [ ] Test tatsächlich ausgeführt
- [ ] Trace/Log und Abnahme archiviert

↳ [NEM · P0 · AUD-01 · AUD-P02c · Match-Audio von Counter-Differenzen auf tatsächliche neue Presentation-Events umstellen](../tasks/AUD.md#nem-3c13ef57)
AUD-T12–15: keine doppelten oder aus Reconciliation erfundenen Cues.

---

### AUD-T15 · Life / World change

**Fixture / Ausführung:** Respawn, Round Start, Map Change mit laufenden World Voices und alten Commands.

**Abnahme:** Alte World/Life nicht aktiv; UI/Music nur nach expliziter Policy erhalten.

- [ ] Fixture implementiert und Revision dokumentiert
- [ ] Test tatsächlich ausgeführt
- [ ] Trace/Log und Abnahme archiviert

↳ [NEM · P0 · AUD-01 · AUD-P02d · Audio-World-/Life-Reset und alte Voice-Lifetimes kontrollieren](../tasks/AUD.md#nem-7ed6d641)
AUD-T15: kein unbeabsichtigter alter World-/Life-Sound nach Wechsel.

---

### AUD-T16 · Fixed-tick catch-up

**Fixture / Ausführung:** 60/120/128 Hz, 30–240 FPS und 100/250-ms Hitches als Testprofile; Offline Sample Starts prüfen.

**Abnahme:** Bounded Late-/Catch-up-Policy; kein Burst veralteter Cues, kein Tick-Block.

- [ ] Fixture implementiert und Revision dokumentiert
- [ ] Test tatsächlich ausgeführt
- [ ] Trace/Log und Abnahme archiviert

↳ [ENG · P0 · AUD-03 · AUD-P04b · Sample Clock und blockgenaues Audio Scheduling entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-6f69b357)
AUD-T05, T16, T34: kein Gameplay-Zeitdrift, reproduzierbare Sample Scheduling Resultate.

---

### AUD-T17 · Listener orientation

**Fixture / Ausführung:** Achsenfixture links/rechts/vorne/hinten/oben, Rotation, degenerate Up/Forward, Teleport.

**Abnahme:** Korrekte Adapter-Konvention und gültiger Listener Snapshot; Discontinuity kontrolliert.

- [ ] Fixture implementiert und Revision dokumentiert
- [ ] Test tatsächlich ausgeführt
- [ ] Trace/Log und Abnahme archiviert

↳ [ENG · P1 · AUD-06 · AUD-P06a · Listener-/Emitter-Handles und Coordinate Adapter definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-6347fb28)
AUD-T17, T21: Links/Rechts/Oben/Hinten korrekt, keine Cross-World-Emitter.

---

### AUD-T18 · Distance attenuation

**Fixture / Ausführung:** Referenzkurve, Randpunkte, ungültige Distanzen/Parameter und Directivity.

**Abnahme:** Endliche begrenzte Gains und definierte Kurve; keine zufällige Backend-Policy.

- [ ] Fixture implementiert und Revision dokumentiert
- [ ] Test tatsächlich ausgeführt
- [ ] Trace/Log und Abnahme archiviert

↳ [ENG · P1 · AUD-06 · AUD-P06b · Stereo Spatializer und validierte räumliche Sound Profiles entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-4f4921e3)
AUD-T17–19: korrekte Kanäle, endliche Gains, klarer Stereo-Fallback.

---

### AUD-T19 · Stereo spatialization

**Fixture / Ausführung:** Equal-power Pan an -1, 0, +1 und Zwischenwerten; analytische Kanalenergie.

**Abnahme:** gL²+gR²≈1 im Referenzpfad; Kanalzuordnung korrekt.

- [ ] Fixture implementiert und Revision dokumentiert
- [ ] Test tatsächlich ausgeführt
- [ ] Trace/Log und Abnahme archiviert

↳ [ENG · P1 · AUD-06 · AUD-P06b · Stereo Spatializer und validierte räumliche Sound Profiles entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-4f4921e3)
AUD-T17–19: korrekte Kanäle, endliche Gains, klarer Stereo-Fallback.

---

### AUD-T20 · HRTF directional test

**Fixture / Ausführung:** Numerische impulse response und reale Kopfhörertests mit mehreren Richtungen/Listener Rotation.

**Abnahme:** Keine doppelte Spatialization; dokumentierte SDK-/Hörtest-Ergebnisse, Stereo-Fallback verfügbar.

- [ ] Fixture implementiert und Revision dokumentiert
- [ ] Test tatsächlich ausgeführt
- [ ] Trace/Log und Abnahme archiviert

↳ [ENG · P1 · AUD-06 · AUD-P06c · Optionalen HRTF-Spatializer mit Steam Audio evaluieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-c84a83fb)
AUD-T20, T34, T36: numerische und getrennte tatsächliche Hörabnahme, keine garantierte Verbesserung für jedes Gehör.

---

### AUD-T21 · Hidden remote emitter

**Fixture / Ausführung:** Gleiche Remote Event-History bei sichtbarem/unsichtbarem Actor, 15/30-Hz Pose Cadence.

**Abnahme:** Audio-Relevanz nicht Render Cone oder Skinning abhängig; NET-Relevanzvertrag eingehalten.

- [ ] Fixture implementiert und Revision dokumentiert
- [ ] Test tatsächlich ausgeführt
- [ ] Trace/Log und Abnahme archiviert

↳ [NEM · P1 · AUD-10 · AUD-P09f · Entfernte Character Emitter unabhängig von Render Visibility betreiben](../tasks/AUD.md#nem-bb737a4c)
AUD-T21–25, T36: Audio unabhängig von Render LOD, kein unzulässiger Informationsgewinn gegenüber vereinbarter Spielregel.

---

### AUD-T22 · Footstep marker

**Fixture / Ausführung:** Gait-/Clip-Sync, links/rechts, Crouch, Crossfade und Hitches; Animation und bestätigte Kontakte trace.

**Abnahme:** Kein doppelter/fehlender Kontakt im vereinbarten Profil, zeitliche Toleranz dokumentiert.

- [ ] Fixture implementiert und Revision dokumentiert
- [ ] Test tatsächlich ausgeführt
- [ ] Trace/Log und Abnahme archiviert

↳ [NEM · P1 · AUD-07 · AUD-P07b · Footstep- und Landing-Cues mit Surface und bestätigter Intensität verbinden](../tasks/AUD.md#nem-cff70c1c)
AUD-T22–24: bestätigte Kontakte stimmen mit Audio-Event und Surface überein.

---

### AUD-T23 · Surface audio

**Fixture / Ausführung:** Metall/Beton und unbekannte Surface-ID, dekoratives Material vs. PHY Contact.

**Abnahme:** Gemeinsame SurfaceType-Referenz und ausdrücklicher Fallback; keine Audio-eigene Kollisionsentscheidung.

- [ ] Fixture implementiert und Revision dokumentiert
- [ ] Test tatsächlich ausgeführt
- [ ] Trace/Log und Abnahme archiviert

↳ [ENG · P1 · AUD-07 · AUD-P07a · Gemeinsamen Surface-Audio-Contact-Vertrag definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-28b309d9)
AUD-T22–24: korrekte gemeinsame Surface Identity, kein Audio-eigener Physics State.

---

### AUD-T24 · Landing intensity

**Fixture / Ausführung:** Mehrere bestätigte Landing Impacts und Gewichte; gleiche Kontakt-ID aus zwei Quellen.

**Abnahme:** Validierter Parameter konsumiert, Landing nur einmal.

- [ ] Fixture implementiert und Revision dokumentiert
- [ ] Test tatsächlich ausgeführt
- [ ] Trace/Log und Abnahme archiviert

↳ [NEM · P1 · AUD-07 · AUD-P07b · Footstep- und Landing-Cues mit Surface und bestätigter Intensität verbinden](../tasks/AUD.md#nem-cff70c1c)
AUD-T22–24: bestätigte Kontakte stimmen mit Audio-Event und Surface überein.

---

### AUD-T25 · Movement loop lifecycle

**Fixture / Ausführung:** Slide/Wallrun/Ability Start, Update, Cancel, Respawn und Prediction Correction.

**Abnahme:** Genau eine passende Loop-Instance, kontrolliertes Ende und keine Leaks.

- [ ] Fixture implementiert und Revision dokumentiert
- [ ] Test tatsächlich ausgeführt
- [ ] Trace/Log und Abnahme archiviert

↳ [NEM · P1 · AUD-07 · AUD-P07c · Movement-Abilities und kontinuierliche Surface Loops konsumieren](../tasks/AUD.md#nem-39d645e1)
AUD-T25, T12–16: genau eine gültige Loop-Instance je Scope, keine Änderung von Movement-Regeln.

---

### AUD-T26 · Dynamic occlusion

**Fixture / Ausführung:** Offen/geschlossen, dynamische Tür, invalidierte World Revision und Audio-only Geometry.

**Abnahme:** Gültige aktualisierte Direct-/Filterdaten, kein Callback-World-Lock, geglättete Transition.

- [ ] Fixture implementiert und Revision dokumentiert
- [ ] Test tatsächlich ausgeführt
- [ ] Trace/Log und Abnahme archiviert

↳ [ENG · P1 · AUD-08 · AUD-P08b · Budgetierte Direct Sound-/Occlusion-Queries außerhalb des Audio-Pfads entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-de2be121)
AUD-T26, T34: gültige akustische Updates ohne blockierende Mixer-Arbeit.

---

### AUD-T27 · Room transition

**Fixture / Ausführung:** Outdoor/Indoor/Connected Rooms, dynamische Region-Änderung und schnelle Übergänge.

**Abnahme:** Kontrollierte Reverb-/Send-Überblendung und begrenzte Tails.

- [ ] Fixture implementiert und Revision dokumentiert
- [ ] Test tatsächlich ausgeführt
- [ ] Trace/Log und Abnahme archiviert

↳ [ENG · P1 · AUD-08 · AUD-P08c · Acoustic Rooms, Portals und Reverb Sends integrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-a38439a8)
AUD-T27, T34: kontrollierte Raumübergänge und bounded DSP-Tails.

---

### AUD-T28 · Acoustic bake revision

**Fixture / Ausführung:** Probe mit falschem Geometry/Material/SDK Hash, Cell Eviction und fehlende Bake-Daten.

**Abnahme:** Revision abgelehnt bzw. definierter Fallback; Bake-/Runtime-Leases konsistent.

- [ ] Fixture implementiert und Revision dokumentiert
- [ ] Test tatsächlich ausgeführt
- [ ] Trace/Log und Abnahme archiviert

↳ [ENG · P2 · AUD-08 · AUD-P08d · Steam Audio Acoustic Bake und versionierte Probe Cells evaluieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-67984852)
AUD-T28, T34: optionale Adoption erst nach Bake-/Runtime-/Licensing-Gate.

---

### AUD-T29 · Invalid audio asset

**Fixture / Ausführung:** Leere/truncated WAV/FLAC, große Dauer/Channels, invalid loop, über Budget, fehlende Referenzen.

**Abnahme:** Keine Partial Publish oder unkontrollierte Decoder Allocation; verständlicher Error.

- [ ] Fixture implementiert und Revision dokumentiert
- [ ] Test tatsächlich ausgeführt
- [ ] Trace/Log und Abnahme archiviert

↳ [ENG · P1 · AUD-04 · AUD-P05b · Bounded Audio Decoder und Offline-Cook-Rezepte entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-b16f5a2b)
AUD-T29–30: kein Partial Publish, unterstützte Formate und Limits dokumentiert.

---

### AUD-T30 · Shared sound assets

**Fixture / Ausführung:** Mehrere Voices/Worlds mit gleicher Clip Revision, Reimport und Device Reopen.

**Abnahme:** Eine gemeinsame immutable Revision, alte Lease gültig bis Retire.

- [ ] Fixture implementiert und Revision dokumentiert
- [ ] Test tatsächlich ausgeführt
- [ ] Trace/Log und Abnahme archiviert

↳ [ENG · P1 · AUD-04 · AUD-P05c · Shared Audio-Clip-Cache und revisionssichere Leases anbinden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-e78a0f0c)
AUD-T09, T15, T30, T31: keine veralteten Pointer, keine unnötigen Clipkopien.

---

### AUD-T31 · Streaming underrun

**Fixture / Ausführung:** Künstlich langsamer IO/Decode, Ring Buffer leer, EOF/Seek/Loop/Cancel.

**Abnahme:** Explizite Silence/Recovery und Counter, kein synchroner Read im Callback.

- [ ] Fixture implementiert und Revision dokumentiert
- [ ] Test tatsächlich ausgeführt
- [ ] Trace/Log und Abnahme archiviert

↳ [ENG · P1 · AUD-09 · AUD-P09a · Bounded Audio Streaming und Decoder Ring Buffers integrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-d7425744)
AUD-T31, T34: bounded IO und kontrollierter Underrun mit Telemetry.

---

### AUD-T32 · Mixer gain / clipping

**Fixture / Ausführung:** Analytische Summe, Bus Gain/Mute/Send, ungültige Graph-Zyklen, Peak/NaN und Limiter.

**Abnahme:** Gültiger endlicher Output, richtige Routing-/Gain-Policy, dokumentierter Limiter Delay.

- [ ] Fixture implementiert und Revision dokumentiert
- [ ] Test tatsächlich ausgeführt
- [ ] Trace/Log und Abnahme archiviert

↳ [ENG · P1 · AUD-05 · AUD-P05h · Hierarchische Audio Busse und typisierten DSP Graph entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-71b80897)
AUD-T32, T34: korrekter Mix, bounded Graph und keine unerlaubten Callback-Allokationen.

---

### AUD-T33 · Audio settings roundtrip

**Fixture / Ausführung:** Alte Config laden, Master/Bus/Output/Mono/Device ändern, Save/Reopen und malformed reload.

**Abnahme:** Gültige persistierte Einstellungen tatsächlich konsumiert, Last Known Good erhalten.

- [ ] Fixture implementiert und Revision dokumentiert
- [ ] Test tatsächlich ausgeführt
- [ ] Trace/Log und Abnahme archiviert

↳ [NEM · P1 · AUD-05 · AUD-P05j · Audio Settings in GameSettings und bestehende Persistenz integrieren](../tasks/AUD.md#nem-2632c508)
AUD-T33: gespeicherte Einstellungen wirken tatsächlich im Mixer; keine Audio-Settings im autoritativen Gameplay-Manifest.

---

### AUD-T34 · Real-time stress

**Fixture / Ausführung:** 4–128 physische Voices, bis 1024 logische, 0–16 Streams, 128/256/512 Blocks, Fault Injection und 1h/4h Soak.

**Abnahme:** P99/max/Jitter und Underruns protokolliert, bounded Arbeit und keine ungeplanten Callback Allocations im vereinbarten Profil.

- [ ] Fixture implementiert und Revision dokumentiert
- [ ] Test tatsächlich ausgeführt
- [ ] Trace/Log und Abnahme archiviert

↳ [ENG · P1 · AUD-11 · AUD-P01c · Audio Trace, Mixer-Metriken und blockbasierte Echtzeit-Diagnostics bereitstellen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-d23fe0df)
AUD-T34, T36: keine Audio-Performance-Behauptung nur aus CTest-Zeit oder Queue Acceptance.

---

### AUD-T35 · Studio-to-Game roundtrip

**Fixture / Ausführung:** Import, Preview, Event/Surface/Bus/Emitter Edit, Undo, Save/Reopen, Cook und actual Game Consumer.

**Abnahme:** Identische Asset-/Event-Revision und tatsächliches Audio; native UI/Owner-Abnahme getrennt.

- [ ] Fixture implementiert und Revision dokumentiert
- [ ] Test tatsächlich ausgeführt
- [ ] Trace/Log und Abnahme archiviert

↳ [STU · P0 · AUD-12 · AUD-P10g · Audio Studio-to-Game-Roundtrip und native Owner-Abnahme durchführen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/AUD.md#stu-9c036666)
AUD-T35–36: kein grünes UI-/Hardware-Gate allein durch statische Workspace-Validierung.

---

### AUD-T36 · Full 6v6 audio acceptance

**Fixture / Ausführung:** 1/2/12 Spieler, reale Map-Piloten, Stereo/HRTF, Netzimpairment, schnelle States, Device-Matrix und Hörtests.

**Abnahme:** Vereinbarte Budgets, Event-/Surface-/Timeline-/Accessibility-/Fairness-Abnahme; kein automatisch freigegebener Voice Chat.

- [ ] Fixture implementiert und Revision dokumentiert
- [ ] Test tatsächlich ausgeführt
- [ ] Trace/Log und Abnahme archiviert

↳ [NEM · P0 · AUD-12 · AUD-P10f · Nemisis 6v6 Spatial-/Movement-Audio und Consumer-Abnahme durchführen](../tasks/AUD.md#nem-253bc594)
AUD-T21–28, T33–36: tatsächliche Spielabnahme; 165 FPS nicht aus Audiobudget ableiten.

---

### 🏁 Acht Production Gates

**AUD-G01 · Offline / compatibility**

Vorhandene Synthese-/Cue-Tests, Null/Offline, Headless/SDK; exakte Pins und Backend-Flags.

- [ ] Nachweis vorhanden
- [ ] Abnahme dokumentiert

↳ [ENG · P0 · AUD-12 · AUD-P01d · Audio Engine Contract-, Device- und Real-time-Soak-Gates abnehmen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-0ddfb433)
Production Gate: Offline Contracts, Device Functionality und Performance einzeln belegt; optionale HRTF nur bei tatsächlicher Abnahme.

**AUD-G02 · Device & lifecycle**

Separate --device Lane, physische Geräte/Formatwechsel, Fault Injection, Reopen/Shutdown.

- [ ] Nachweis vorhanden
- [ ] Abnahme dokumentiert

↳ [ENG · P0 · AUD-12 · AUD-P01d · Audio Engine Contract-, Device- und Real-time-Soak-Gates abnehmen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-0ddfb433)
Production Gate: Offline Contracts, Device Functionality und Performance einzeln belegt; optionale HRTF nur bei tatsächlicher Abnahme.

**AUD-G03 · Event / timeline**

Local/Match parity, Replay, Counter corrections, Life/World/late events und sample scheduling.

- [ ] Nachweis vorhanden
- [ ] Abnahme dokumentiert

↳ [NEM · P1 · AUD-10 · AUD-P09e · Remote Audio Events in vorhandene NET-/GPL-Presentation-Verträge integrieren](../tasks/AUD.md#nem-435c104c)
AUD-T12–16, T21: gemeinsame Timeline und keine doppelte Replication.

**AUD-G04 · Assets / mixer / real-time**

Decode, Cook, Cache, Voice budget, DSP, Queue, Streaming, 1h/4h Soak und Loopback.

- [ ] Nachweis vorhanden
- [ ] Abnahme dokumentiert

↳ [ENG · P0 · AUD-12 · AUD-P01d · Audio Engine Contract-, Device- und Real-time-Soak-Gates abnehmen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-0ddfb433)
Production Gate: Offline Contracts, Device Functionality und Performance einzeln belegt; optionale HRTF nur bei tatsächlicher Abnahme.

**AUD-G05 · Spatial / acoustic**

Stereo math, Coordinate adapter, Hörtests, optionaler HRTF, Outdoor/Indoor/Connected Rooms, Nysa/Helion.

- [ ] Nachweis vorhanden
- [ ] Abnahme dokumentiert

↳ [NEM · P1 · AUD-08 · AUD-P08e · Nysa-/Helion-Raumabschnitt als Acoustic Consumer pilotieren](../tasks/AUD.md#nem-8bade2f5)
AUD-T26–28, T36: tatsächlicher Map-Consumer; keine vollständige Map-Hörabnahme aus Fixture ableiten.

**AUD-G06 · Gameplay / network**

Surface/Footsteps, Movement/Action Loops, Remote-Relevance und NET impairment.

- [ ] Nachweis vorhanden
- [ ] Abnahme dokumentiert

↳ [NEM · P0 · AUD-12 · AUD-P10f · Nemisis 6v6 Spatial-/Movement-Audio und Consumer-Abnahme durchführen](../tasks/AUD.md#nem-253bc594)
AUD-T21–28, T33–36: tatsächliche Spielabnahme; 165 FPS nicht aus Audiobudget ableiten.

**AUD-G07 · Studio-to-game**

Import/Event/Surface/World/Mixer Preview, Save/Reopen/Cook, tatsächlicher Runtime-Consumer; nativer Blocker separat.

- [ ] Nachweis vorhanden
- [ ] Abnahme dokumentiert

↳ [STU · P0 · AUD-12 · AUD-P10g · Audio Studio-to-Game-Roundtrip und native Owner-Abnahme durchführen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/AUD.md#stu-9c036666)
AUD-T35–36: kein grünes UI-/Hardware-Gate allein durch statische Workspace-Validierung.

**AUD-G08 · Production & owner**

6v6, Hardware, Accessibility/Fairness, echte Hör- und Owner-Abnahme, dokumentierte Budgets; Voice Chat optional.

- [ ] Nachweis vorhanden
- [ ] Abnahme dokumentiert

↳ [STU · P0 · AUD-12 · AUD-P10g · Audio Studio-to-Game-Roundtrip und native Owner-Abnahme durchführen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/AUD.md#stu-9c036666)
AUD-T35–36: kein grünes UI-/Hardware-Gate allein durch statische Workspace-Validierung.

### Quellen & Keywords (AUD)

[`game/src/GameApp.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp) · [`game/src/net/GameAppMatch.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp) · [`game/src/net/FacilityMatchClient.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatchClient.cpp) · [`game/src/net/FacilityMatchCodec.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatchCodec.cpp) · [`game/src/audio/GameAudio.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/audio/GameAudio.cpp) · [`game/src/player/PlayerAnimation.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerAnimation.cpp) · [`game/include/nemisis/player/PlayerAnimation.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/player/PlayerAnimation.hpp) · [`game/src/movement/FacilityMotor.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/movement/FacilityMotor.cpp) · [`game/include/nemisis/dev/GreyboxCollision.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/dev/GreyboxCollision.hpp) · [`game/include/nemisis/settings/GameSettings.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/settings/GameSettings.hpp) · [`game/src/settings/UserSettingsPersistence.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/settings/UserSettingsPersistence.cpp) · [`tests/game_audio_tests.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/game_audio_tests.cpp) · [CI Ubuntu Job 145109750763](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905805/job/145109750763) · [CI Windows Job 145109750548](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905805/job/145109750548)

Keywords: AUD, Audio Engine, Events, Sample Clock, Voice Lifetime, Surface Audio, Spatialization, HRTF, Acoustics, Mixer, Studio.

---

[Weiter zu Teil 2](Abnahme-2.md)
