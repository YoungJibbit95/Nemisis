# 🎮 Bugregister · Nemisis

[Gemeinsame Integration](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/README.md) · [NovaCore Engine](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/README.md) · [Nemisis](../README.md) · [NovaCore Studio](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/README.md)

Nexus-Export vom 12. Dezember 2026 · [Aktueller Abgleich](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/README.md)

Datierte Messwerte und Fortschrittsanzeigen gelten für den jeweiligen Quellstand. Die verlinkten Aufgaben enthalten die Voraussetzungen und Abnahmekriterien.

<!-- Nexus note d08f45f1-154e-5737-b769-1c63ad0ba525 · 2026-12-07T09:36:04.950Z -->

**Teil 1** · [Teil 2](Befunde-2.md)

- [🔎 Offene Prüfungen & Triage](#kapitel-1)
- [⚠️ Asset-Consumer · neue Prüflücken (05.12.2026)](#kapitel-2)
- [🟢 Behobene Regressionen](#kapitel-3)
- [🗂️ Triage-Workflow](#kapitel-4)
- [✍️ Neuen Bug erfassen](#kapitel-5)
- [⚠️ Physics-Consumer · Repro-Aufträge](#kapitel-6)
- [🐛 MOV · Konkrete Codebefunde und Prüfrisiken](#kapitel-7)
- [📚 Quellen & Belege](#kapitel-8)
- [🐛 NET · 18 technische Befunde und Prüfstellen](#kapitel-9)
- [🐛 SRV · Befunde und Produktionsprüfrisiken · 06.12.2026](#kapitel-10)
- [🐛 ANM · Befunde und Prüfstellen · 06.12.2026](#kapitel-11)
- [🎮 Bereich 08 · Advanced Gameplay Framework](#kapitel-12)
- [🐛 GPL · Triage und Source Findings](#kapitel-13)
- [🐛 CORE-F01–F24 · Quellcodebefunde und Prüfrisiken](#kapitel-14)
- [🐛 WLD · Risikoregister und konkrete Prüfstellen](#kapitel-15)
- [🎧 AUD · Bugtracking & konkrete Prüfrisiken](Befunde-2.md#kapitel-16)
- [🐛 STU · Prüfrisiken und Codebefunde · Nemisis](Befunde-2.md#kapitel-17)

> **🛠️ Fachanalyse 12 · STU ergänzt**
>
> 12/14 Fachbereiche analysiert und dokumentiert; kein Engine-Fertigstellungsgrad. Neuer STU-Abschnitt weiter unten. 45 neue native Tasks offen. Frühere Fachwidgets bleiben historische Momentaufnahmen.

> **🎧 Fachanalyse 11 · AUD ergänzt**
>
> 11/14 Fachbereiche analysiert und dokumentiert; kein Engine-Fertigstellungsgrad. Neuer AUD-Abschnitt weiter unten. 52 neue native Tasks offen; frühere Fachwidgets bleiben historische Momentaufnahmen.

> **🗺️ Fachanalyse 10 · WLD ergänzt**
>
> 10/14 Fachbereiche analysiert und dokumentiert; kein Engine-Fertigstellungsgrad. WLD-Abschnitt in dieser Note weiter unten. Alle neuen Tasks offen; frühere Fachwidgets bleiben historische Momentaufnahmen.

**Fehler, Regressionen und offene Gameplay-Prüfungen** · Stand **5. Dezember 2026**

- **Dokumentierte historische Fixes** · 4
- **Prüfpunkte / Triage** · 4
- **Verknüpfte Aufgaben hier** · 3

**Prüflücke**  **Bestätigt**  **Fix gemergt**

> **Fehler ≠ fehlende Abnahme**
>
> Nur reproduzierbare Fehler als bestätigt markieren. Bei offenen Abnahmen ohne Repro „Prüflücke“ verwenden. Ein früherer Fix bleibt gemergt, bis eine neue Regression belegt wird.

> **🌐 Fachanalyse 05 · NET jetzt dokumentiert**
>
> Neuer NET-Abschnitt weiter unten. 5 von 14 Bereichen analysiert und dokumentiert; kein Engine-Fertigstellungsgrad. Frühere RND-/AST-/PHY-/MOV-Statuswidgets sind historische Momentaufnahmen. Alle neuen NET-Aufgaben sind offen.

> **🎮 Fachanalyse 08 · GPL ergänzt**
>
> 8/14 Fachbereiche analysiert und dokumentiert. Kein Engine-Fertigstellungsgrad. Neuer GPL-Abschnitt weiter unten; alle neuen Aufgaben offen. Frühere Fachwidgets bleiben historische Momentaufnahmen.

---

<a name="kapitel-1"></a>

## 🔎 Offene Prüfungen & Triage

**Keine neu bestätigten Bugs aus Prüflücken ableiten**

- **NEM-QA-01** · #129: Testlauf 600 Host-Ticks mit 2 Clients zeigte keine Landetransition; native Observer-Landung noch nicht belegt.
- **NEM-QA-02** · #130: realer Gameplay-Nachweis Ein-/Austritt und Unterbrechung des Wallruns fehlt.
- **NEM-QA-03** · Vollständige manuelle Zwei-Client-Matchabnahme fehlt als Nachweis.
- **NEM-QA-04** · Issue #6: offenen Scope nach aktueller Pose-/Socket-/UI-Implementierung triagieren.

### ✅ Verknüpfte Prüfaufgaben

↳ [NEM · Draft #129 · Native Observer-Landung belegen](../tasks/BASE.md#nem-0e21a7a3)
[#129](https://github.com/YoungJibbit95/Nemisis/pull/129) ist offen/draft. Offline Pose-Messwerte vorhanden, bisheriger echter 2-Client-Run zeigte keine Landing-Transition. Remote A1 gezielt airborne→grounded bringen, Pose, Waffe und Telemetrie aufnehmen, dann Review.

↳ [NEM · Draft #130 · First-Person Wallrun-Kontakt prüfen](../tasks/BASE.md#nem-d018da23)
[#130](https://github.com/YoungJibbit95/Nemisis/pull/130) ist offen/draft. Native Aufnahme Ein-/Austritt und Unterbrechung an erreichbarer linker Wand; rechte Hand hält Weapon-Grip, keine ungewollte Kameraänderung. Erst nach echter Gameplay-Evidenz reviewen.

↳ [NEM · P1 · Issue #6 auf verbleibende FP-Anforderungen triagieren](../tasks/BASE.md#nem-d4a591ad)
[Issue #6](https://github.com/YoungJibbit95/Nemisis/issues/6) ist offen. Bereits implementierte Sockets/Kamera/Feedback-Pakete nicht doppelt planen. Verbleibende rifle/SMG/sidearm-Pose, Muzzle/Ejection, ADS, Reload, HUD und Vulkan-Gates in kleine Slices teilen.

---

<a name="kapitel-2"></a>

## ⚠️ Asset-Consumer · neue Prüflücken (05.12.2026)

> **Hinweis**
>
> Audit am Game-Main 2abcee7. Quellcode-Risiken, keine neu reproduzierten Crashes oder bestätigten Performancewerte.

### AST-R05 · Material-/Tiling-Varianten

`AuthoredMeshes.cpp::addAuthoredMesh` verwendet Geometry+Texture+Tiling als Key. Gleiche Props mit verschiedenen Oberflächen können mehrmals importiert/gehalten werden. Test: dieselbe Geometry in mehreren Instanzen und Tiling-Varianten; unique data/bytes zählen, Collision und Screenshot vergleichen.

↳ [ENG · P0 · AST-02 · AST-P03 · Shared Geometry ohne Material-/Tiling-Kopien](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AST.md#eng-aff4cbc1)
Shared Engine Geometry; Game und Editor verwenden unabhängige Material-Bindings.

### AST-R09 · Mapwechsel und Readiness

`GameApp` besitzt bereits jthread und StopToken, daneben direkte Load-Pfade. Test: Facility laden, abbrechen, andere Map starten, zurückkehren; keine stale result publication, fehlenden T0-Ressourcen oder unbegrenzten CPU-Cache. Nicht als nachgewiesenen Stall deklarieren.

↳ [NEM · P0 · AST-09 · AST-P06 · Game-Asset-Loading an gemeinsame Engine-Verträge migrieren](../tasks/AST.md#nem-04d2ce63)
Gemeinsame Asset Loading Integration und Cancel-Regression.

↳ [ENG · P0 · RND-02 · Asset-Streamer mit I/O, Decode und Residency verbinden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/RND.md#eng-94def849)
Shared Engine Scheduler und Backpressure.

---

<a name="kapitel-3"></a>

## 🟢 Behobene Regressionen

**Merge belegt**

- **NEM-REG-01** · Ledge-/Slide→Sprint (#99): Sweep und Handoff integriert.
- **NEM-REG-02** · Gepufferter Slide beim Landen (#118): 150 ms akzeptiert, 166,7 ms abgelaufener Input bleibt abgelaufen.
- **NEM-REG-03** · Kamera driftet nach Stop / Airborne (#122): gelöste Translation direkt; Bob/Stance geglättet.
- **NEM-REG-04** · Rampen-Korrektur als Wand interpretiert (#131): Support-Korrektur getrennt, Hanggravitation. Tick 12 im 1:4-Replay: 6,565 bergauf / 7,600 eben / 8,635 bergab m/s.

---

<a name="kapitel-4"></a>

## 🗂️ Triage-Workflow

- **Repro / Verify** · #129 native landing
- **Repro / Verify** · #130 wallrun
- **Repro / Verify** · Match-Gate (Prüflücken)
- **Triage** · Issue #6 Restumfang
- **Done · Merge** · #99
- **Done · Merge** · #118
- **Done · Merge** · #122
- **Done · Merge** · #131

- **1 · Repro** · Exakte Revision und Umgebung festhalten
- **2 · Triage** · Ursache und zuständiges Projekt bestimmen
- **3 · Fix** · Regressionstest und begrenzte Änderung
- **4 · Verify** · Passende Abnahme und belegte Schließung

> **Bug-Triage**
>
> Repro am exakten Pin → Ursache eingrenzen (Game/Engine/Studio) → Regressionstest → Fix-PR → passende Abnahme → schließen.

---

<a name="kapitel-5"></a>

## ✍️ Neuen Bug erfassen

**ID:** NEM-BUG-XXX

**Status:** Neu / Repro / Fix / Verify / Closed

**Titel / Subsystem:** …

**Schwere:** P0 Datenverlust/Blocker · P1 Funktionsfehler · P2 Polish

**Revisionen:** Game / Engine / Pin / Build / Branch …

**Umgebung:** OS, GPU/Backend, Auflösung/DPI, Szene, Preset …

**Reproduktion:**

1. …
2. …
3. …

**Erwartet:** …

**Tatsächlich:** …

**Belege:** Log, Screenshot, Trace, Video, PR/Issue …

**Regressionstest / Fix:** …

**Verifikation und Datum:** …

Nur reproduzierbare Fehler als bestätigt markieren. Bei offenen Abnahmen ohne Repro „Prüflücke“ statt Bug verwenden. Operativen Fix als Aufgabe anlegen und diese Notiz zuordnen.

### ✅ Repro- und Fix-Check

- [ ] Repro mit Revision und Umgebung erfassen
- [ ] Erwartetes und tatsächliches Verhalten vergleichen
- [ ] Fix und Regressionstest verknüpfen

---

<a name="kapitel-6"></a>

## ⚠️ Physics-Consumer · Repro-Aufträge

Die folgenden Punkte sind Quellcode-Befunde/Prüfrisiken aus dem Engine-Audit, keine neu reproduzierten Match-Bugs. Zentrale IDs bleiben PHY-Fxx im Novacore Bugregister.

- **PHY-F03/F13** · Engine/Game-Motor und Stance/Slide-Ende unter niedriger Decke prüfen
- **PHY-F04/F12** · dt=0 im Greybox-Sweep, moving Collider bei stationärer Capsule
- **PHY-F09** · static AABB vs Ramp/Wedge Query-Parität im Range-/Match-Consumer
- **PHY-F16** · authored mesh collision proxies sind nicht durchgängig am geprüften Game-Pin eingebunden

- [ ] Facility/Match Replay mit exakt gleichem collision hash und dt
- [ ] Low-ceiling stance / slide release / mantle und moving support
- [ ] Analytische Ramp-/OBB-/Öffnungs-Fixture im gemeinsamen Query-Pfad
- [ ] Nysa-/Helion Roundtrip explicit collision und no-collision Deko

↳ [NEM · P0 · PHY-01 · PHY-P02a · dt und Support-Informationen durch Facility/Greybox reichen](../tasks/PHY.md#nem-5cb2cd1d)
Expliziten Tick/dt sowie Support-ID, Kontaktpunkt, Normalen und Oberflächengeschwindigkeit durch Query-/Result-Adapter führen. Start-/End-Pose-Semantik mit PHY-05 abstimmen. Statische Legacy-Pfade und Game-Policy erhalten. Kein doppeltes Advance; bei vorhergesagten und autoritativen States gleiche Semantik.
Abnahme: Engine und Nemisis mit festem dt an beweglicher Wand vergleichen; Gemeinsames FacilityMotor-Replay und MatchArena-Consumer am exakten Pin.

↳ [NEM · P0 · PHY-09 · PHY-P03 Consumer · Range/Match auf gemeinsame World Queries migrieren](../tasks/PHY.md#nem-f82fb27b)
Gemeinsamen statischen Query-Vertrag aus PHY-P03 konsumieren; zunächst dual trace in QA, keine stillen Änderungen von Hit-/Miss-Semantik. Range, Bot-Sichtprüfung und Match-Consumer konsistent auf kanonische Collision Revision. Historische dynamische Query später über PHY-09, Gameplay- und Zeit-/Netzwerkpolitik in NET separat.
Abnahme: Rampen-/OBB-/Öffnungs-Fixtures: Legacy vs kanonisches Query-Ergebnis dokumentieren; Keine Änderung der Match-Regeln oder Rewind-Fenster ohne NET-/Owner-Gate.

↳ [NEM · P0 · PHY-10 · Authored Collision Proxy Roundtrip und gemeinsamen Facility-Motor integrieren](../tasks/PHY.md#nem-2383a676)
Game konsumiert gekochte Collider/Query Assets aus Engine und authored world; keine automatische unsichtbare Kollision für Deko. Spawn Clearance über echte Query. Gemeinsame Engine Stance/Support/ResolvedMotion schrittweise in FacilityMotor, GameApp/MatchArena/Prediction. Stance-aware Proxy nur nach Vertrag; alte World JSON kompatibel halten.
Abnahme: Nysa/Helion authored map mit explizitem Proxy, Wand/Öffnung, Rotationen; Kein voreiliger Produktionspin-Wechsel; bestehender Nysa-Roundtrip bleibt Acceptance.

---

<a name="kapitel-7"></a>

## 🐛 MOV · Konkrete Codebefunde und Prüfrisiken

**MOV-F01 bis MOV-F25** · 05.12.2026 · Ursprüngliche 15 Befunde aus Fachanalyse 04, ergänzt um zehn weitere dort benannte Prüfstellen. **Repro/Abnahme offen**

- **Prüfstellen in diesem Abschnitt** · 16
- **P0** · 7
- **Neu ausgeführte Repros** · 0

Code-Eigenschaft bedeutet direkt aus dem gelesenen Code ableitbar, nicht reproduziertes Gameplay-Symptom. Prüfrisiko verlangt reproduzierbaren Test. Historische Merges und ältere Bugs bleiben erhalten.

---

### MOV-F02 · Sprint und Tactical Sprint nicht getrennt

**P0**  **Prüfung offen**  **Code-Eigenschaft**

**Ist / Auswirkung:** C++ bindet beide Shift-Actions gleich, Motor bevorzugt tactical. JSON nennt LeftShiftDoubleTap, wird nicht als Action-Binding geparst. Gamepad LeftStick ähnlich.

**Repro:** Ein Shift-Tap/Hold und Double Tap bei konstantem Forward Input; Active Action Flags und Tempo erfassen.

**Soll / Fix-Vertrag:** Explizites single/double tap/hold/toggle, normaler Sprint 7,4 und Tactical 8,6 m/s im Baseline-Profil.

**Quellen:** [InputBindings.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/input/InputBindings.cpp#L68-L89) · [default_input.json](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/configs/input/default_input.json) · [MovementSystem.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/movement/MovementSystem.cpp#L348-L364)

- [ ] Exakte Revision und Build festgehalten
- [ ] Repro/Trace auf Baseline gesichert
- [ ] Fix-Kandidat mit Regression geprüft

↳ [NEM · P0 · MOV-07 · MOV-P05 · Nemisis Sprint/Tactical Sprint, Slide/Dash und Settings wirksam anbinden](../tasks/MOV.md#nem-03135b37)
Defaults/Benutzer-Overrides in Action Assets migrieren. Sprint vs. Tactical Sprint mit definierter Double-Tap/Toggle-Policy; kontextabhängige Jump/Dash/Slide Intents statt mehrere unabhängige physische Presses. HoldToSprint/ToggleAds wirklich konsumieren, Settings-UI benennt nicht implementierte Aim-Assist-Optionen korrekt; keine Aim-Assist-Implementierung ohne separate Fairnessentscheidung.

↳ [ENG · P0 · MOV-07 · Versionierte Input Action Assets, Modifier, Trigger und Context Stack entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/MOV.md#eng-24f98d81)
Action mapping aus Asset mit stable action/control ID, physical/logical keys, context priority/consume/pass, per-binding modifier und eindeutigem threshold vor scaling. Tap/DoubleTap/Hold/Toggle/Chord/Axis-Hysteresis, mehrere Quellen und releases korrekt auflösen. UI-/Console-Context darf keine Gameplay-Aktion leaken.

---

### MOV-F03 · Dashing vermischt Ability und Support

**P0**  **Prüfung offen**  **Code-Eigenschaft; Repro je Pfad offen**

**Ist / Auswirkung:** isGroundedLike enthält Dashing. Legacy Floor und Facility Ground/Air-Übergänge können Dashing vor Duration-Ende verlassen; Coyote und Ground-Jump-Verfügbarkeit können vom Modus statt Support abhängen.

**Repro:** Ground Dash, Air Dash, Dash über Kante und Landung bei Resttimer >0; Timer/Mode/Support/Jump Availability trace.

**Soll / Fix-Vertrag:** Dash-Active-Phase getrennt von tatsächlichem Support; nur definierte Cancel- oder Exit-Regeln.

**Quellen:** [MovementSystem.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/movement/MovementSystem.cpp#L176-L180) · [MovementSystem.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/movement/MovementSystem.cpp#L363-L380) · [MovementSystem.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/movement/MovementSystem.cpp#L551-L621) · [FacilityMotor.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/movement/FacilityMotor.cpp#L180-L207)

- [ ] Exakte Revision und Build festgehalten
- [ ] Repro/Trace auf Baseline gesichert
- [ ] Fix-Kandidat mit Regression geprüft

↳ [NEM · P0 · MOV-02 · MOV-P04 · Support, Locomotion, Stance, Traversal und Ability State entkoppeln](../tasks/MOV.md#nem-386832c1)
Expliziten Support State führen; Dash als orthogonale Ability Phase mit Duration/Cooldown; MovementMode als kompatible abgeleitete Legacy-Ansicht. Definierte Transition Priorities und Reason Codes, Eingabe- und Charge-Verbrauch. Serializer-Kompatibilität mit MOV-09 koordinieren. Kein stiller Balance-Wechsel.

↳ [NEM · P0 · MOV-05 · Dash Ability Duration, Richtung, Impuls und Ground/Air-Policy finalisieren](../tasks/MOV.md#nem-815664c6)
Nach Cap-/State-Fix getrennte Dash Active Phase; konfigurierbare Direction/Momentum/Collision/Cancel Policy. Ground-/Air-Dash, jump/slide interaction und Cooldown klar festlegen. Existierende Mechanik nicht pauschal schneller machen.

↳ [NEM · P0 · MOV-01 · Ground-/Air-Timer und Landing-Buffer aus bestätigtem Support ableiten](../tasks/MOV.md#nem-33838504)
Timer erst nach bestätigtem Support fortschreiben; Coyote startet beim Support Loss, Buffer konsumiert exakt einmal beim zulässigen Landing/Jump. Analytischer Boden als Fixture, nicht zweite Gameplay-Policy. GroundedTime/AirborneTime und Hard Landing anhand bestätigtem Zustand, Deckenkontakt und normal-relativer Impact Velocity.

---

### MOV-F04 · Hard Cap nach Positionsintegration

**P0**  **Prüfung offen**  **Code-Eigenschaft**

**Ist / Auswirkung:** Dash addiert impulse; position wird mit nicht begrenzter velocity integriert, erst dann horizontal speed clamp. Beispiel 8,6+9=17,6 vs 13 m/s, ~7,7 cm Differenz pro 60-Hz-Tick ohne Collision.

**Repro:** Gleichgerichteter Dash aus vollem Sprint auf freier Fläche, pre/post velocity und requested displacement vergleichen.

**Soll / Fix-Vertrag:** Autoritativen Motor-Cap vor Integration anwenden; externe Support-Bewegung gesondert.

**Quellen:** [MovementSystem.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/movement/MovementSystem.cpp#L476-L493) · [MovementSystem.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/movement/MovementSystem.cpp#L548-L622)

- [ ] Exakte Revision und Build festgehalten
- [ ] Repro/Trace auf Baseline gesichert
- [ ] Fix-Kandidat mit Regression geprüft

↳ [NEM · P0 · MOV-01 · MOV-P03a · Speed Cap vor Displacement und Dash-Facing absichern](../tasks/MOV.md#nem-9036edb2)
Pre-Integration-Hard-Cap für motor-eigene horizontale Bewegung festlegen, explizite externe Support-/Gameplay-Impulse im Vertrag unterscheiden. Dash-Richtung aus Input, aktuellem Momentum oder horizontaler Blickrichtung gemäß konfiguriertem Profil; Legacy-Fallback nur bewusst. Keine neue Fähigkeit oder höhere Cap ohne Owner.

---

### MOV-F05 · Diagonal-Input-Richtung durch World-Axis-Clamp verzerrt

**P0**  **Prüfung offen**  **Mathematisch aus Code ableitbar**

**Ist / Auswirkung:** (1,1) wird zuerst rotiert und dann je Komponente geclampt. yaw 20°: x≈−0,598, z≈1,282 → z=1; anschließende Normalisierung repariert Richtung nicht.

**Repro:** Property test für 360° yaw, diagonale und analoge Vektoren; Winkel und Länge vergleichen.

**Soll / Fix-Vertrag:** Local unit disk vor orthonormaler Rotation, analoge magnitude erhalten.

**Quellen:** [PlayerView.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerView.cpp#L68-L80) · [MovementSystem.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/movement/MovementSystem.cpp#L48-L63)

- [ ] Exakte Revision und Build festgehalten
- [ ] Repro/Trace auf Baseline gesichert
- [ ] Fix-Kandidat mit Regression geprüft

↳ [NEM · P0 · MOV-01 · MOV-P03b · Lokale Eingaben vor World-Rotation normalisieren](../tasks/MOV.md#nem-eecea75a)
Lokalen Input auf Unit Disk begrenzen, Analog Magnitude erhalten, dann orthonormale Basis anwenden; keine component-wise Sättigung nach Rotation. Gemeinsamer Vertrag mit InputAction-Adapter und Match sanitize. Heading-Konvention beibehalten: gameplay +Z, Kamera-right −X bei yaw 0.

---

### MOV-F08 · HoloStep prüft ungeklärte Fußtrajektorie

**P1**  **Prüfung offen**  **Code-Eigenschaft; resultierendes Gameplay-Risiko**

**Ist / Auswirkung:** advanceHoloStep läuft nach motor-integration, bevor Facility Collision die tatsächliche Position bestätigt. Collision kann geplanten Crossing/Offset verändern.

**Repro:** HoloStep-Launch bei Wand-, Decken-, Boden- oder Mantle-Kollision; geplante und bestätigte Trajektorie vergleichen.

**Soll / Fix-Vertrag:** Kontakt/Cancel/Launch auf confirmed swept path; Charge und Events genau einmal.

**Quellen:** [MovementSystem.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/movement/MovementSystem.cpp#L192-L251) · [MovementSystem.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/movement/MovementSystem.cpp#L548-L555) · [FacilityMotor.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/movement/FacilityMotor.cpp#L100-L136)

- [ ] Exakte Revision und Build festgehalten
- [ ] Repro/Trace auf Baseline gesichert
- [ ] Fix-Kandidat mit Regression geprüft

↳ [NEM · P1 · MOV-04 · MOV-P08b · HoloStep als eigene bestätigte Movement Ability extrahieren](../tasks/MOV.md#nem-e3422e53)
Release, Charge, Flugbahn, Kontakt, Cancel und Launch als eigene Ability. Relative crossing auf bestätigtem swept feet path auswerten, bei Kollision/Traversal invalidieren. Subtick-Restintegration als separaten Kandidaten testen, nicht als Refactor; erhaltene Lore-/Animation-Cues über Event IDs.

---

### MOV-F09 · Wallrun-Mindesthöhe ist absolutes Welt-Y

**P1**  **Prüfung offen**  **Code-Eigenschaft**

**Ist / Auswirkung:** state.position.y >= wallRunMinHeight (0,35) ist kein Abstand über tragender Fläche.

**Repro:** Gleiche Wallrun-Route auf mehreren Etagen und bei negativem Welt-Y.

**Soll / Fix-Vertrag:** Relativ zum tatsächlichen Support bzw. geeigneter Ground Clearance prüfen.

**Quellen:** [MovementSystem.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/movement/MovementSystem.cpp#L625-L689)

- [ ] Exakte Revision und Build festgehalten
- [ ] Repro/Trace auf Baseline gesichert
- [ ] Fix-Kandidat mit Regression geprüft

↳ [NEM · P1 · MOV-05 · MOV-P08d · Wallrun Contact Frame, Continuity und Wall Jump Policy](../tasks/MOV.md#nem-d06cc21a)
Contact Frame (stable collider/subshape, normal, tangent, support anchor/velocity, distance, traversal flags); relative Ground Clearance statt World-Y, Hysteresis bei Segmentübergängen, eindeutige detach/re-entry reason. Wall Jump übernimmt definierte Tangentialgeschwindigkeit; Refresh- und Momentum-Regel Owner-reviewen.

---

### MOV-F10 · Local Aim Presentation an Fixed Tick gebunden

**P1**  **Prüfung offen**  **Code-Eigenschaft; Latenz noch nicht gemessen**

**Ist / Auswirkung:** CameraRig übernimmt authored view direkt, aber update erfolgt im Tick-Pfad; onFrame erfasst neue Mouse Deltas erst danach. Keine generelle late-look-Schicht nachgewiesen.

**Repro:** Mouse event bei Renderframes ohne tick, 165/240 Hz; aim state, pending sequence und present pose age vergleichen.

**Soll / Fix-Vertrag:** Predicted aim + geordnete unconsumed deltas für Presentation; kein doppeltes Consume.

**Quellen:** [GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp#L551-L580) · [GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp#L763-L781) · [PlayerCameraRig.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerCameraRig.cpp#L279-L306)

- [ ] Exakte Revision und Build festgehalten
- [ ] Repro/Trace auf Baseline gesichert
- [ ] Fix-Kandidat mit Regression geprüft

↳ [NEM · P0 · MOV-08 · MOV-P09a · Predicted Aim und High-frequency Presentation Look trennen](../tasks/MOV.md#nem-62b6d493)
Authoritative/predicted AimView, pending unconsumed local Look, cosmetic layer mit sequence cursors. Präsentation aus aktueller predicted view + tatsächlich noch nicht konsumierten Look-Deltas bilden (Pitch Clamp mit ordered events, kein doppeltes Addieren). Late update vor Render Extraction; Gameplay aim und Reticle/optische Kohärenz prüfen.

↳ [NEM · P1 · MOV-08 · MOV-P09b · Collision-aware Camera Travel und visuelle Reconciliation verbessern](../tasks/MOV.md#nem-6c46614c)
Sichere lokale Presentation Timeline; bestätigte Segmentpfade, keine Extrapolation durch Hindernisse. Kleine Correction Offsets nur visuell, große/invalid/teleport reset. Remote Snapshot Interpolation bleibt NET. RND Camera extraction und motion vectors an dieselbe Pose koppeln.

---

### MOV-F11 · Achsenbasierte Velocity-Korrektur kann Momentum verlieren

**P0**  **Prüfung offen**  **Code-Eigenschaft / Prüfrisiko**

**Ist / Auswirkung:** clipGreyboxVelocity nullt X/Z abhängig von correction/normal threshold; bei obliquen Kontakten kann zulässige Tangentialkomponente verloren gehen. Spezieller RampWall-Pfad projiziert normalbasiert.

**Repro:** Glancing oblique wall, 2-plane corner, Ramp→Wall und Wallrun mit zweiter Wand; requested/confirmed velocity vergleichen.

**Soll / Fix-Vertrag:** PHY-04 canonical multi-plane response konsumieren, nur unzulässige normale Komponente entfernen.

**Quellen:** [GreyboxCollision.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/dev/GreyboxCollision.cpp#L270-L292) · [RampWallResponse.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/dev/collision/RampWallResponse.hpp)

- [ ] Exakte Revision und Build festgehalten
- [ ] Repro/Trace auf Baseline gesichert
- [ ] Fix-Kandidat mit Regression geprüft

↳ [NEM · P0 · MOV-01 · MOV-P03c · Gemeinsame PHY Contact Response im Game konsumieren](../tasks/MOV.md#nem-dbaaf5be)
Kanonische bestätigte Velocity/Manifold aus PHY-04 konsumieren; Game-Clip nur bis zur kompatiblen Migration. Tangentiales Momentum bei obliquen Kontakten erhalten, relative Oberflächengeschwindigkeit berücksichtigen. Keine zweite Engine-Collision-Implementierung, kein blindes Ignorieren aller Kontakte während Wallrun.

↳ [ENG · P0 · PHY-04 · Multi-Plane Sweep-and-Slide und bounded Contact Recovery stabilisieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-6e50306f)
Bestehende native Aufgabe bleibt kanonisch; siehe ergänzten MOV-Integrationsvertrag im Task.

---

### MOV-F12 · Dash-Fallback nutzt Welt-Z statt Facing

**P0**  **Prüfung offen**  **Code-Eigenschaft**

**Ist / Auswirkung:** Ohne move input/velocity ist impulseDirection=(0,0,1).

**Repro:** Dash aus Stillstand bei yaw 0/90/180/270 und geneigtem Blick.

**Soll / Fix-Vertrag:** Konfigurierbarer horizontaler facing fallback und dokumentierte Direction Policy.

**Quellen:** [MovementSystem.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/movement/MovementSystem.cpp#L476-L493)

- [ ] Exakte Revision und Build festgehalten
- [ ] Repro/Trace auf Baseline gesichert
- [ ] Fix-Kandidat mit Regression geprüft

↳ [NEM · P0 · MOV-01 · MOV-P03a · Speed Cap vor Displacement und Dash-Facing absichern](../tasks/MOV.md#nem-9036edb2)
Pre-Integration-Hard-Cap für motor-eigene horizontale Bewegung festlegen, explizite externe Support-/Gameplay-Impulse im Vertrag unterscheiden. Dash-Richtung aus Input, aktuellem Momentum oder horizontaler Blickrichtung gemäß konfiguriertem Profil; Legacy-Fallback nur bewusst. Keine neue Fähigkeit oder höhere Cap ohne Owner.

↳ [NEM · P0 · MOV-05 · Dash Ability Duration, Richtung, Impuls und Ground/Air-Policy finalisieren](../tasks/MOV.md#nem-815664c6)
Nach Cap-/State-Fix getrennte Dash Active Phase; konfigurierbare Direction/Momentum/Collision/Cancel Policy. Ground-/Air-Dash, jump/slide interaction und Cooldown klar festlegen. Existierende Mechanik nicht pauschal schneller machen.

---

### MOV-F13 · Grounded-/Airborne-Timer weichen im authored Pfad ab

**P1**  **Prüfung offen**  **Code-Eigenschaft**

**Ist / Auswirkung:** Bei legacyFloor=false wird airborneTime erhöht/groundedTime genullt, Facility korrigiert airborneTime bei stabilen Kontakten, akkumuliert groundedTime aber nicht gleich wie Legacy.

**Repro:** Konstanter grounded Lauf auf Legacy und erhöhter authored Fläche; Timer je Tick vergleichen.

**Soll / Fix-Vertrag:** Timer aus bestätigtem Support finalisieren, gleiche Rules/Replay.

**Quellen:** [MovementSystem.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/movement/MovementSystem.cpp#L551-L621) · [FacilityMotor.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/movement/FacilityMotor.cpp#L180-L207)

- [ ] Exakte Revision und Build festgehalten
- [ ] Repro/Trace auf Baseline gesichert
- [ ] Fix-Kandidat mit Regression geprüft

↳ [NEM · P0 · MOV-01 · Ground-/Air-Timer und Landing-Buffer aus bestätigtem Support ableiten](../tasks/MOV.md#nem-33838504)
Timer erst nach bestätigtem Support fortschreiben; Coyote startet beim Support Loss, Buffer konsumiert exakt einmal beim zulässigen Landing/Jump. Analytischer Boden als Fixture, nicht zweite Gameplay-Policy. GroundedTime/AirborneTime und Hard Landing anhand bestätigtem Zustand, Deckenkontakt und normal-relativer Impact Velocity.

---

### MOV-F16 · Training und Match verwenden nicht nachweislich dasselbe Profile

**P0**  **Prüfung offen**  **Code-Eigenschaft**

**Ist / Auswirkung:** Air Counter 25 JSON vs 26 C++; GameApp lädt config, MatchArena default motor_; layout fingerprint enthält nicht das Movement Profile.

**Repro:** Training/Private/Online gleiches Profil, Map und commands; hash + per-tick state vergleichen.

**Soll / Fix-Vertrag:** Eine validated Profile-Quelle, autoritativer fingerprint und frozen match profile.

**Quellen:** [player_movement.json](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/configs/movement/player_movement.json) · [MovementTuning.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/movement/MovementTuning.hpp) · [GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp#L2216-L2231) · [MatchRules.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchRules.cpp#L96-L115)

- [ ] Exakte Revision und Build festgehalten
- [ ] Repro/Trace auf Baseline gesichert
- [ ] Fix-Kandidat mit Regression geprüft

↳ [ENG · P0 · MOV-09 · MOV-P07a · Versioniertes, validiertes Movement Profile Asset definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/MOV.md#eng-baf0d5d9)
Canonical profile schema mit eindeutigen SI-Einheiten, schema/revision/hash, bounds/finite/cross-field checks, ability refs und tickrate. Seconds in Authoring, kanonische Tick deadlines mit dokumentierter rounding policy. AST Registry/Hot Reload nutzen; last-known-good bei Fehler. Keine neuen Defaults ohne Freigabe.

↳ [NEM · P0 · MOV-09 · MOV-P07b · Gemeinsame Training-/Match-Profile und Compatibility Gate anbinden](../tasks/MOV.md#nem-7f40aa9a)
Explizite gemeinsame, validierte Profile-Quelle in GameApp, MatchArena, PrivateMatch und server. Fingerprint aus profile/schema/tickrate/capsule/collision revision/ability params; Client mismatch ablehnen, live Match frozen. Development hot reload nur kontrolliert. Keine Änderung des bestehenden network protocol ohne koordinierte Migration.

---

### MOV-F18 · Konfigurierte Input-Settings und JSON-Actions nicht vollständig angewandt

**P1**  **Prüfung offen**  **Code-Eigenschaft im untersuchten Pfad**

**Ist / Auswirkung:** Config stores deadzones, curve, holdToSprint/toggleAds, aim assist, Action Strings; hardcoded map und builder verwenden nicht alle. 0,06 threshold nach X-scale 2,4 entspricht raw 0,025. Aim-Assist-Implementation nicht aus Settings ableiten.

**Repro:** Settings je einzeln ändern, Raw Axis und ActionState/Command bei gleichen Inputs messen.

**Soll / Fix-Vertrag:** Wirksame deklarative Bindings/Modifiers/Triggers; unimplementierte Options klar kennzeichnen.

**Quellen:** [default_input.json](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/configs/input/default_input.json) · [GameSettings.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/settings/GameSettings.cpp) · [InputCommandBuilder.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/input/InputCommandBuilder.cpp) · [GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp#L2216-L2225) · [InputAction.cpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/platform/InputAction.cpp#L110-L167)

- [ ] Exakte Revision und Build festgehalten
- [ ] Repro/Trace auf Baseline gesichert
- [ ] Fix-Kandidat mit Regression geprüft

↳ [ENG · P0 · MOV-07 · Versionierte Input Action Assets, Modifier, Trigger und Context Stack entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/MOV.md#eng-24f98d81)
Action mapping aus Asset mit stable action/control ID, physical/logical keys, context priority/consume/pass, per-binding modifier und eindeutigem threshold vor scaling. Tap/DoubleTap/Hold/Toggle/Chord/Axis-Hysteresis, mehrere Quellen und releases korrekt auflösen. UI-/Console-Context darf keine Gameplay-Aktion leaken.

↳ [ENG · P1 · MOV-07 · Radiale Deadzones, Response Curves und tickrate-unabhängigen Stick Look einführen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/MOV.md#eng-b6ebd5dd)
Raw radial deadzone vor sensitivity, remap (r−d)/(1−d), curve exponent/profile, outer deadzone und hysteresis. Look als degrees/sec * fixed dt, Mouse displacement ohne dt. Last meaningful activity pro Device statt first active action; Drift darf UI nicht umschalten.

↳ [NEM · P0 · MOV-07 · MOV-P05 · Nemisis Sprint/Tactical Sprint, Slide/Dash und Settings wirksam anbinden](../tasks/MOV.md#nem-03135b37)
Defaults/Benutzer-Overrides in Action Assets migrieren. Sprint vs. Tactical Sprint mit definierter Double-Tap/Toggle-Policy; kontextabhängige Jump/Dash/Slide Intents statt mehrere unabhängige physische Presses. HoldToSprint/ToggleAds wirklich konsumieren, Settings-UI benennt nicht implementierte Aim-Assist-Optionen korrekt; keine Aim-Assist-Implementierung ohne separate Fairnessentscheidung.

---

### MOV-F20 · Relative Mouse Mode speichert Wunsch trotz Fehlversuch

**P1**  **Prüfung offen**  **Code-Eigenschaft**

**Ist / Auswirkung:** relativeMouseDesired_ wird vor setRelativeMouseMode gesetzt; unveränderter Wunsch führt zu frühem Return auch wenn native Mode nicht gesetzt ist. SDL flushes pending motion beim Wechsel laut API-Doku.

**Repro:** Backend-Failure simulieren, focus regain und menu/game transition; desired/actual/epoch und motion counts prüfen.

**Soll / Fix-Vertrag:** Getrennte Desired/Actual State, bounded retry und definierte Flush-/Epoch-Semantik.

**Quellen:** [GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp#L2627-L2640) · [Window.cpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/platform/Window.cpp#L238-L255) · [SDL_SetWindowRelativeMouseMode](https://wiki.libsdl.org/SDL3/SDL_SetWindowRelativeMouseMode)

- [ ] Exakte Revision und Build festgehalten
- [ ] Repro/Trace auf Baseline gesichert
- [ ] Fix-Kandidat mit Regression geprüft

↳ [ENG · P0 · MOV-07 · MOV-P06 · SDL Gamepad Lifecycle, Mapping und Focus-Recovery härten](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/MOV.md#eng-ca282dd4)
Symbolischer SDL-to-Engine-Control-Adapter, Physical/Logical-Keycode-Konvention, RAII Device Registry (open/close, hotplug, instance ownership); Focus Loss / disconnect neutral state und epoch, desired vs actual relative mouse state mit kontrolliertem retry. Prüfen, ob weitere SDL-Lifecycle-Pfade existieren. Nicht ungeprüft globale SDL Ownership ändern.

↳ [NEM · P0 · MOV-07 · MOV-P02b · Game Command Timeline auf Event-Sequenzen migrieren](../tasks/MOV.md#nem-649efa77)
Event-Zeitfenster pro Tick und eindeutige Cursors; kurze Eingaben auch ohne Render-Tick erhalten, mehrere physische Presses explizit serialisierbar oder begrenzt als definierte Intents. Keine Wiederverwendung des neuesten held state rückwirkend für alle Catch-up-Ticks. Lastest-slot-wins nur bewusst erhalten.

---

### MOV-F23 · Buffered Landing Jump und Stance Exit unterschiedliche Pfade

**P1**  **Prüfung offen**  **Prüfrisiko; historische Landing-Fixes erhalten**

**Ist / Auswirkung:** Analytischer Boden konsumiert buffered jump unmittelbar, Facility verarbeitet confirmed collision separat. Standing clearance nimmt Sliding aus der geprüften Bedingung heraus; andere Schutzpfade müssen getestet werden.

**Repro:** Landing auf erhöhter Plattform mit Jump Buffer an Grenzticks, Slide-Ende unter niedrigem Dach.

**Soll / Fix-Vertrag:** Gemeinsamer confirmed landing/stance-Vertrag, keine Doppel- oder verpasste Activation.

**Quellen:** [MovementSystem.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/movement/MovementSystem.cpp#L551-L621) · [FacilityMotor.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/movement/FacilityMotor.cpp#L95-L207)

- [ ] Exakte Revision und Build festgehalten
- [ ] Repro/Trace auf Baseline gesichert
- [ ] Fix-Kandidat mit Regression geprüft

↳ [NEM · P0 · MOV-01 · Ground-/Air-Timer und Landing-Buffer aus bestätigtem Support ableiten](../tasks/MOV.md#nem-33838504)
Timer erst nach bestätigtem Support fortschreiben; Coyote startet beim Support Loss, Buffer konsumiert exakt einmal beim zulässigen Landing/Jump. Analytischer Boden als Fixture, nicht zweite Gameplay-Policy. GroundedTime/AirborneTime und Hard Landing anhand bestätigtem Zustand, Deckenkontakt und normal-relativer Impact Velocity.

↳ [NEM · P0 · MOV-04 · Jump Intent, Coyote, Landing Jump und Vertical Profile vereinheitlichen](../tasks/MOV.md#nem-88ef53ca)
Jump aus bestätigtem Support und Intent Ticket. Terminal Fall Speed/Support aus PHY. Analytisches h=v²/(2g), t=v/g als Designhilfe; diskreten semi-impliziten Integrator testen. Variable Height/Falling Gravity/Apex erst evaluieren, nicht still ändern.

↳ [NEM · P0 · MOV-04 · Bestätigte Stance Height und Landing Events in Nemisis übernehmen](../tasks/MOV.md#nem-9a71f2a1)
Vorhandene PHY-01 Stance Clearance konsumieren. Desired Stance, confirmed height/fraction, blocker reason und feet origin; Camera, Hitbox und Animation erhalten bestätigte Daten. Landing Severity aus relativer Aufprallgeschwindigkeit, separate Präsentation; keine doppelte Physik.

↳ [ENG · P0 · PHY-01 · PHY-P02b · Gemeinsame Stance- und Stand-up-Clearance implementieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-75b2a527)
Bestehende native Aufgabe bleibt kanonisch; siehe ergänzten MOV-Integrationsvertrag im Task.

---

### MOV-F24 · Prediction-Schema auf mehrere Codepfade verteilt; Pending-Gap-Policy begrenzt

**P1**  **Prüfung offen**  **Architektur-/Prüfrisiko**

**Ist / Auswirkung:** Basissnapshot + visitTraversal; lokale PredictionHistory ist Diagnose/Prune, MatchClient restore/replay. Max 120 Pending, Server neutral input bei fehlendem nächsten Command. Keine neu gemessene Divergenz oder packet loss rate.

**Repro:** Full-state roundtrip, neu hinzugefügte Timer, Replay, ausstehende commands bis limit und gap/loss/ack testen.

**Soll / Fix-Vertrag:** Versioniertes Schema vollständig, definierte NET Recovery-Policy und keine doppelte Presentation.

**Quellen:** [SnapshotMessages.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/SnapshotMessages.cpp) · [FacilityMatchCodec.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatchCodec.cpp) · [FacilityMatchClient.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatchClient.cpp#L110-L176) · [FacilityMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatch.cpp#L200-L210)

- [ ] Exakte Revision und Build festgehalten
- [ ] Repro/Trace auf Baseline gesichert
- [ ] Fix-Kandidat mit Regression geprüft

↳ [NEM · P0 · MOV-09 · Kanonischen Movement State und vollständige Prediction Serialization migrieren](../tasks/MOV.md#nem-9b0d04d7)
Ein versioniertes Schema für alle Sim-relevanten Felder, support anchor/revision, consumed intent IDs, timers/ability, tick/profile hash. Remote Präsentationsdaten separat. Roundtrip-/new-field completeness tests. Pending queue full/input gap semantics mit NET definieren; keine zweite Replay-Engine und keine dekorativen Daten als Authority.

↳ [ENG · P1 · MOV-09 · Movement Events, Presentation Dedup und Animation-/Audio-Vertrag definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/MOV.md#eng-fc60e4e4)
Immutable MovementEvent(character,tick,seq,type,magnitude,surface,position), stable predicted/confirmed/corrected/cancelled IDs. Präsentation konsumiert getrennte History; Simulation ohne Assets. Game liefert HoloStep/Gravity Boots cues. Kein VFX/Audio aus Replay doppelt, keine Animation blockiert autoritative Steuerung.

↳ [NEM · P0 · MOV-09 · MOV-P07b · Gemeinsame Training-/Match-Profile und Compatibility Gate anbinden](../tasks/MOV.md#nem-7f40aa9a)
Explizite gemeinsame, validierte Profile-Quelle in GameApp, MatchArena, PrivateMatch und server. Fingerprint aus profile/schema/tickrate/capsule/collision revision/ability params; Client mismatch ablehnen, live Match frozen. Development hot reload nur kontrolliert. Keine Änderung des bestehenden network protocol ohne koordinierte Migration.

---

### MOV-F25 · Konservative Camera-Interpolation und reduzierte Bewegung nicht universell

**P1**  **Prüfung offen**  **Code-Eigenschaft / UX-Prüfrisiko**

**Ist / Auswirkung:** confirmed travel nur gerades unchanged-stance ground/slide, nur bestimmte Consumer; alpha-1 kann zusätzliche Pose Age erzeugen. visualMotionScale wirkt nicht auf alle FOV-/Sway-Teile.

**Repro:** Ground, ramp, stairs, wall stop, air, traversal, 165/240 samples; alle Effekte reduziert/aus, aim/reticle und position prüfen.

**Soll / Fix-Vertrag:** Kollisionssichere Presentation Timeline und separate Motion Settings, keine Simulationsänderung.

**Quellen:** [PlayerCameraRig.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerCameraRig.cpp#L202-L225) · [PlayerCameraRig.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerCameraRig.cpp#L228-L319) · [GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp#L1301-L1335)

- [ ] Exakte Revision und Build festgehalten
- [ ] Repro/Trace auf Baseline gesichert
- [ ] Fix-Kandidat mit Regression geprüft

↳ [NEM · P1 · MOV-08 · MOV-P09b · Collision-aware Camera Travel und visuelle Reconciliation verbessern](../tasks/MOV.md#nem-6c46614c)
Sichere lokale Presentation Timeline; bestätigte Segmentpfade, keine Extrapolation durch Hindernisse. Kleine Correction Offsets nur visuell, große/invalid/teleport reset. Remote Snapshot Interpolation bleibt NET. RND Camera extraction und motion vectors an dieselbe Pose koppeln.

↳ [NEM · P1 · MOV-08 · Camera Feel, FOV/ADS und Reduced-Motion Profile ausbauen](../tasks/MOV.md#nem-92a725c2)
Authored Aim unverzögert, kosmetische Bob/Roll/Recoil/Sway/Landing/FOV je eigener Slider/Profile. Horizontal/vertical FOV und aspect ratio eindeutig, optics contract und reticle parity; bestätigtes Landing Event statt eigener unzuverlässiger Mode-Erkennung. Reduced Motion ohne Simulationseffekt.

↳ [NEM · P0 · MOV-08 · MOV-P09a · Predicted Aim und High-frequency Presentation Look trennen](../tasks/MOV.md#nem-62b6d493)
Authoritative/predicted AimView, pending unconsumed local Look, cosmetic layer mit sequence cursors. Präsentation aus aktueller predicted view + tatsächlich noch nicht konsumierten Look-Deltas bilden (Pitch Clamp mit ordered events, kein doppeltes Addieren). Late update vor Render Extraction; Gameplay aim und Reticle/optische Kohärenz prüfen.

---

<a name="kapitel-8"></a>

## 📚 Quellen & Belege

- [#99](https://github.com/YoungJibbit95/Nemisis/pull/99)
- [#118](https://github.com/YoungJibbit95/Nemisis/pull/118)
- [#122](https://github.com/YoungJibbit95/Nemisis/pull/122)
- [#131](https://github.com/YoungJibbit95/Nemisis/pull/131)
- [#129](https://github.com/YoungJibbit95/Nemisis/pull/129)
- [#130](https://github.com/YoungJibbit95/Nemisis/pull/130)
- [Issue #6](https://github.com/YoungJibbit95/Nemisis/issues/6)

- [Nemisis Loading Worker](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp#L1915-L2021)
- [Game Asset Bindings](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/assets/DevAssetBindings.cpp)
- [Game Catalog](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/assets/GameAssetCatalog.cpp)
- [Authored Meshes](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/world/AuthoredMeshes.cpp)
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

<a name="kapitel-9"></a>

## 🐛 NET · 18 technische Befunde und Prüfstellen

**Quellcode-Befunde, keine neu ausgeführten Repros.** „Ist“ bezeichnet belegte Implementierungseigenschaften; Wirkung/Schwere muss im angegebenen Test gemessen werden. NET-F07 ist derselbe Sachverhalt wie PHY-F09.

### NET-F02 · Command-Gap blockiert neuere Eingaben

**P0** **Repro offen**

**Quelle:** `FacilityMatch.cpp#L150-L209; MatchSimulation.cpp` · Quellcode-Audit 05./06.12.2026

**Ist:** Server nimmt genau ack+1; fehlender Input führt zu neutralem Command, Simulation läuft weiter.

**Repro / Test:** Verwirf gezielt eine Command-Sequenz, protokolliere Empfang, Execution, ACK, Velocity und Ability State.

**Soll / Fix:** Deadline/Skip-/Apply-ACK, bounded Hold für kontinuierliche Eingaben; kein wiederholtes Look/Edge.

↳ [ENG · P0 · NET-01 · NET-P02a · Command Sequence, Target Tick und Deadline-Vertrag](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/NET.md#eng-412261b0)
NET-P02a · Command Sequence, Target Tick und Deadline-Vertrag

↳ [NEM · P0 · NET-01 · NET-P02b · Match Command Gaps und Pending-Queue-Recovery korrigieren](../tasks/NET.md#nem-dbe38394)
NET-P02b · Match Command Gaps und Pending-Queue-Recovery korrigieren

### NET-F03 · Command-Rückstau bleibt bestehen

**P0** **Repro offen**

**Quelle:** `FacilityMatchClient.cpp#L158-L173; FacilityMatch.cpp#L200-L209` · Quellcode-Audit 05./06.12.2026

**Ist:** Client erzeugt und Server verarbeitet regulär je einen Command pro Tick; nach einer Lücke verschwindet Rückstand bei gleicher Rate nicht automatisch.

**Repro / Test:** Erzeuge mehrere aufeinanderfolgende Gaps, danach verlustfreie Verbindung; erfasse Queue Age und Pending Count bis zur Recovery.

**Soll / Fix:** Target Tick statt Sequenz als Zeit, explizite Skip/Resync-Regel; keine Extra-Simulation alter Commands.

↳ [NEM · P0 · NET-01 · NET-P02b · Match Command Gaps und Pending-Queue-Recovery korrigieren](../tasks/NET.md#nem-dbe38394)
NET-P02b · Match Command Gaps und Pending-Queue-Recovery korrigieren

### NET-F04 · Pending Queue verwirft neue Eingaben bei Kapazität

**P0** **Repro offen**

**Quelle:** `FacilityMatchClient.cpp#L158-L173` · Quellcode-Audit 05./06.12.2026

**Ist:** 120 Pending Commands; bei voller Queue wird neuer Command nicht aufgenommen. Bei 60 Hz nominell 2 s.

**Repro / Test:** Erzeuge bounded outage, erreiche Kapazität, prüfe Input Consumption, Recovery und sichtbaren Zustand.

**Soll / Fix:** Explizites Recovery/Resync, keine stillen Inputverluste und keine erfundenen Aktionen.

↳ [NEM · P0 · NET-01 · NET-P02b · Match Command Gaps und Pending-Queue-Recovery korrigieren](../tasks/NET.md#nem-dbe38394)
NET-P02b · Match Command Gaps und Pending-Queue-Recovery korrigieren

↳ [NEM · P0 · NET-05 · NET-P07b · Match Prediction auf gemeinsame Replay-/ACK-Verträge migrieren](../tasks/NET.md#nem-5043cff8)
NET-P07b · Match Prediction auf gemeinsame Replay-/ACK-Verträge migrieren

### NET-F05 · Rewind-Zeit nur begrenzt servervalidiert

**P0** **Repro offen**

**Quelle:** `MatchRules.cpp#L188-L243; RemoteMatchPlayback.hpp` · Quellcode-Audit 05./06.12.2026

**Ist:** Client observedTick aus gerundetem Cursor; 12 Ticks Maxfenster. Zu alt/zukünftig/vor Spawn → aktueller Tick; keine umfassende Clock-/Arrival-/Presentation-Plausibilisierung im untersuchten Pfad.

**Repro / Test:** Trace Input Time, dargestellte Timeline und tatsächlichen Server-Tick bei verschiedenen RTT/Jitter/asymmetrischen Pfaden; old/future/missing/life testen.

**Soll / Fix:** Servervalidierter Rewind Resolver und explizite Fairness-Policy, nicht einfach Fenster vergrößern.

↳ [ENG · P0 · NET-04 · NET-P04a · Monotone Network Clock und RTT/Jitter-Schätzung entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/NET.md#eng-1b3ccc99)
NET-P04a · Monotone Network Clock und RTT/Jitter-Schätzung entwickeln

↳ [ENG · P0 · NET-04 · Fractional Simulation Time und gemeinsame Presentation-/Command-Zeitreferenzen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/NET.md#eng-f8cab6ad)
Fractional Simulation Time und gemeinsame Presentation-/Command-Zeitreferenzen

↳ [NEM · P0 · NET-09 · NET-P04b · Serverseitig validierte Rewind-Time- und Fairness-Policy](../tasks/NET.md#nem-240b4e32)
NET-P04b · Serverseitig validierte Rewind-Time- und Fairness-Policy

### NET-F06 · Vier feste virtuelle Hit Zones statt poseabhängigem Rig

**P0** **Repro offen**

**Quelle:** `game/include/nemisis/dev/DebugTarget.hpp; MatchRules.cpp::record` · Quellcode-Audit 05./06.12.2026

**Ist:** Vier floor-relative Boxes, Yaw und Höhe skaliert; keine tatsächliche historische Skeleton-Pose.

**Repro / Test:** Vergleiche Standing/Crouch/Slide/Wallrun/Mantle gegen autoritative und sichtbare Pose-Overlays.

**Soll / Fix:** AST/PHY Gameplay Hitbox Rig, reduzierte Gameplay Pose und History, Render LOD nicht Authority.

↳ [ENG · P1 · PHY-09 · Historischen Hitbox-Asset-/Physics-Pose-Vertrag vorbereiten](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-87e1a6ed)
Gemeinsamer kanonischer Task; NET nutzt dieselbe ID und ergänzt die Consumer-Abnahme.

↳ [NEM · P1 · NET-10 · NET-P09 · Gameplay-Hitbox-Rig/Gameplay-Pose als Match-Consumer integrieren](../tasks/NET.md#nem-62c563a0)
NET-P09 · Gameplay-Hitbox-Rig/Gameplay-Pose als Match-Consumer integrieren

### NET-F07 · Movement und statische virtuelle Treffer-Occlusion weichen ab

**P0** **Repro offen**

**Quelle:** `MatchRules.cpp#L194-L231; DevTargetRange.cpp; GreyboxCollision.cpp` · Quellcode-Audit 05./06.12.2026

**Ist:** traceDevRangeShot prüft AABB-Primitives, KCC Rampen anders. Bereits PHY-F09, kein neuer doppelter Bug.

**Repro / Test:** Kanonische Rampen-/Box-/rotierte Collider-Fixtures, unterschiedliche Query-Klassen getrennt prüfen.

**Soll / Fix:** PHY-P03 und dessen bestehender Consumer-Task verantworten Fix. NET konsumiert gemeinsame API.

↳ [ENG · P0 · PHY-03 · PHY-P03 · Kanonische statische Query-Geometrie für Movement und virtuelle Trefferprüfungen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-52135e30)
Gemeinsamer kanonischer Task; NET nutzt dieselbe ID und ergänzt die Consumer-Abnahme.

↳ [NEM · P0 · PHY-09 · PHY-P03 Consumer · Range/Match auf gemeinsame World Queries migrieren](../tasks/PHY.md#nem-f82fb27b)
Gemeinsamer kanonischer Task; NET nutzt dieselbe ID und ergänzt die Consumer-Abnahme.

### NET-F08 · Simultane Gameplay-Ereignisse nicht ausdrücklich neutral definiert

**P0** **Repro offen**

**Quelle:** `MatchSimulation.cpp::advanceMatch; MatchRules.cpp::resolveShot` · Quellcode-Audit 05./06.12.2026

**Ist:** Alle Traces gesammelt, danach sequenzielle Slot-Reihenfolge; bereits eliminierte Ziele werden abgelehnt, vorher erzeugte Traces bleiben möglich. Ist-Vertrag, keine behauptete reproduzierte Unfairness.

**Repro / Test:** Permutation der Slots und simultane Events, gleiche Life-/Score-Konstellation vergleichen.

**Soll / Fix:** Zweiphasige Evaluation/Commit, explizite Owner-Regel, deterministische Konfliktauflösung.

↳ [NEM · P0 · NET-10 · Simultaneous Gameplay Resolution als explizite Match-Regel definieren](../tasks/NET.md#nem-3202f4a6)
Simultaneous Gameplay Resolution als explizite Match-Regel definieren

### NET-F09 · Remote Root und Animation auf verschiedenen Timelines

**P1** **Repro offen**

**Quelle:** `GameAppMatch.cpp#L286-L367; RemoteMatchPlayback.hpp` · Quellcode-Audit 05./06.12.2026

**Ist:** Root interpoliert; Velocity, Mode, ADS, Pitch und Equipment aus neuester Authority.

**Repro / Test:** Frame-by-frame Trace der root/pose timestamps bei schnellen Traversals und Stance-Wechseln; Pose-Lod variieren.

**Soll / Fix:** Gemeinsamer RemotePresentationSample, kritische Life-Discontinuities ausdrücklich behandeln.

↳ [NEM · P1 · NET-06 · NET-P06b · Remote Root, Animation und Equipment auf eine Timeline bringen](../tasks/NET.md#nem-1a21371b)
NET-P06b · Remote Root, Animation und Equipment auf eine Timeline bringen

### NET-F12 · Remote Velocity quantisiert mit begrenztem Bereich

**P1** **Repro offen**

**Quelle:** `FacilityMatchCodec.cpp#L89-L116` · Quellcode-Audit 05./06.12.2026

**Ist:** 0,25 m/s Schritte, −32 bis +31,75 m/s je Achse; Pitch ca. 1°. Risiko bei zukünftigen hohen Fall-/Ability-Geschwindigkeiten.

**Repro / Test:** Quantisierungsgrenzen, Overflow, Replays und Darstellung bei schnellen Zuständen testen.

**Soll / Fix:** Profile-spezifische Error Budgets, Overflow/Escape und Owner-State nicht aggressiv komprimieren.

↳ [NEM · P1 · NET-08 · Remote Position/Velocity/Rotation und Input Encoding evaluieren](../tasks/NET.md#nem-4bfc8142)
Remote Position/Velocity/Rotation und Input Encoding evaluieren

### NET-F15 · Feedback teilweise über Counter-Differenzen

**P1** **Repro offen**

**Quelle:** `GameAppMatch.cpp#L260-L283 und #L306-L323` · Quellcode-Audit 05./06.12.2026

**Ist:** shotIndex/hits/score-Differenzen; mehrere Events in Snapshot können zusammenfallen, Equipment/Life braucht eindeutige IDs.

**Repro / Test:** Mehrere Ereignisse zwischen Snapshots und Reconciliation, Switch/Respawn, duplicate/reorder.

**Soll / Fix:** Canonical Event IDs, deduplizierte Prediction/Confirmation und Presentation Timeline.

↳ [NEM · P1 · NET-05 · Autoritative Gameplay Event IDs und Prediction-/Feedback-Dedup integrieren](../tasks/NET.md#nem-281b54ec)
Autoritative Gameplay Event IDs und Prediction-/Feedback-Dedup integrieren

↳ [NEM · P1 · NET-06 · NET-P06b · Remote Root, Animation und Equipment auf eine Timeline bringen](../tasks/NET.md#nem-1a21371b)
NET-P06b · Remote Root, Animation und Equipment auf eine Timeline bringen

### NET-F17 · Kompatibilität nicht über vollständiges Match Manifest abgesichert

**P1** **Repro offen**

**Quelle:** `MatchRules.cpp::fingerprint; FacilityMatchCodec.cpp::decodeMatchReady` · Quellcode-Audit 05./06.12.2026

**Ist:** Lore-Fingerprint für ausgewählte Blocking Primitives/Spawns; Legacy 0; keine umfassende Movement-/Physics-/Gameplay-Revision.

**Repro / Test:** Ändere in Testfixture genau eine relevante Profil-/Collision-/Rig-Version, erwarte Ablehnung vor Playing.

**Soll / Fix:** MOV Profile + PHY Revision + AST Closure und NET Schema in kanonischem Compatibility Manifest.

↳ [NEM · P0 · NET-03 · Match Compatibility Manifest und Ready-/Lifecycle-Integration](../tasks/NET.md#nem-5f802b07)
Match Compatibility Manifest und Ready-/Lifecycle-Integration

- **Reproduzieren** · exakte Revision, Map, Seed und Netzwerkbedingungen
- **Isolieren** · erster abweichender Command/Query/Snapshot und Life/Revision
- **Korrigieren** · kanonischen Task nutzen und kleinsten Fix prüfen
- **Abnehmen** · Regression, Consumer und tatsächliche Hardware/WAN getrennt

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

<a name="kapitel-10"></a>

## 🐛 SRV · Befunde und Produktionsprüfrisiken · 06.12.2026

**20 ursprüngliche Audit-IDs SRV-F01–F20.** Code-Eigenschaft ist nicht gleich neu reproduzierter Laufzeitbug. P0/P1/P2 sind vorgeschlagene Prioritäten, alle neuen Nachweise offen.

> **Prüfgrenze**
>
> Keine neuen Builds, Stalls, Security-, WAN- oder Hardware-Tests ausgeführt. Vor dem Fix mit exaktem SHA, Build, Profil, Map, Seed und Trace reproduzieren. Keine bestehende Bug-/Merge-Historie umschreiben.

- **SRV-F03 · Verstreute 60-Hz-Konstanten** · P0 · Prüfung offen
- **SRV-F04 · Deadline Rebase ohne vollständige Zeitabweichungs-Telemetrie** · P0 · Prüfung offen
- **SRV-F05 · Graceful Shutdown und Drain fehlen** · P0 · Prüfung offen
- **SRV-F06 · Lobby ohne globale Lifetime Deadline** · P0 · Prüfung offen
- **SRV-F07 · Playing Peer Timeout unterbricht Match** · P0 · Prüfung offen
- **SRV-F08 · Terminales Result ohne Receipt/Persistenz** · P0 · Prüfung offen
- **SRV-F10 · Relative Map-Pfade und fehlendes unabhängiges Server Package** · P1 · Prüfung offen
- **SRV-F11 · Mutable Match-History und Map Resource nicht getrennt** · P1 · Prüfung offen
- **SRV-F12 · Match-Profil aus Defaults/Prototype Registry** · P1 · Prüfung offen
- **SRV-F13 · Globales Receive-Budget ohne vollständige Peer-Fairness** · P1 · Prüfung offen
- **SRV-F14 · RoundStats misst Work, nicht Deadline** · P1 · Prüfung offen
- **SRV-F15 · Feste Respawn-Positionen ohne allgemeine aktuelle Occupancy-Prüfung** · P1 · Prüfung offen
- **SRV-F16 · Headless Debug CI ist kein Linux-Release-Deployment-Gate** · P1 · Prüfung offen
- **SRV-F17 · Synchrones Logging im Serverpfad** · P1 · Prüfung offen
- **SRV-F18 · Process Supervisor und Fleet Lifecycle nicht nachgewiesen** · P2 · Prüfung offen
- **SRV-F19 · Unbekannte Dauerlast- und Multi-Match-Grenzen** · P2 · Prüfung offen
- **SRV-F20 · Probes und Private Bots noch kein allgemeines Load Harness** · P2 · Prüfung offen

---

### SRV-F03 — Verstreute 60-Hz-Konstanten

**P0** · **Nachweis offen**

**Ist / belegt:** stepTime, durationTicks=seconds*60, FixedDelta, Rewind 12 Ticks, Respawn 90 Ticks und Presentation/Codec-Annahmen liegen in mehreren Pfaden.

**Auswirkung / Prüfrisiko:** Einseitige Rate-Änderung kann Respawn, Rewind, Timer, Animation und Input-Zeitvertrag ändern.

**Reproduktion und Soll:** Konstanteninventar und 60/90/120/128 Profile vergleichen; gleiche beabsichtigte Zeitdauern und kompatible Manifest/Protocol-Version.

**Revision:** Engine `b1d6397`, Game `2abcee7` (jeweilige Quelle).

- [game/src/net/FacilityMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatch.cpp)
- [game/src/net/MatchCommandLine.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchCommandLine.cpp)
- [game/src/net/MatchRules.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchRules.cpp)
- [game/include/nemisis/net/MatchRules.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/net/MatchRules.hpp)
- [game/include/nemisis/net/RemoteMatchPlayback.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/net/RemoteMatchPlayback.hpp)
- [game/src/net/FacilityMatchCodec.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatchCodec.cpp)
- [game/src/net/GameAppMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp)

- [ ] Exakten Repro und Ausgangstrace dokumentieren
- [ ] Erwarteten Vertrag und minimalen Fix prüfen
- [ ] Neue Regression am gepinnten Consumer ausführen

↳ [ENG · P0 · SRV-02 · SRV-P07a · Gemeinsames Simulation Timing Profile mit Sekunden-zu-Ticks-Vertrag](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-6579f5ae)
SRV-F03: Konstanteninventar und 60/90/120/128 Profile vergleichen; gleiche beabsichtigte Zeitdauern und kompatible Manifest/Protocol-Version.

↳ [NEM · P0 · SRV-03 · SRV-P06b · Nemisis advanceMatch an einen deterministischen Tick-Systemgraph anbinden](../tasks/SRV.md#nem-b86f2ba5)
SRV-F03: Konstanteninventar und 60/90/120/128 Profile vergleichen; gleiche beabsichtigte Zeitdauern und kompatible Manifest/Protocol-Version.

---

### SRV-F04 — Deadline Rebase ohne vollständige Zeitabweichungs-Telemetrie

**P0** · **Nachweis offen**

**Ist / belegt:** next += stepTime; bei next < start - stepTime*4 wird next=start. Work Duration wird während Playing gemessen, verlorene Zeit und Lateness nicht separat.

**Auswirkung / Prüfrisiko:** Match dauert bei Stall real länger; Work P99 erklärt Scheduler-Delay nicht vollständig.

**Reproduktion und Soll:** Fake Clock mit Sleep-Overshoot, Stall und Rebase; Work, Lateness, Deadline Miss und verlorene Zeit separat; kein variabler Gameplay-dt.

**Revision:** Engine `b1d6397`, Game `2abcee7` (jeweilige Quelle).

- [game/src/net/FacilityMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatch.cpp)

- [ ] Exakten Repro und Ausgangstrace dokumentieren
- [ ] Erwarteten Vertrag und minimalen Fix prüfen
- [ ] Neue Regression am gepinnten Consumer ausführen

↳ [ENG · P0 · SRV-00 · SRV-P01a · Deadline-, Tick- und Clock-Telemetrie definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-5bb76e9b)
SRV-F04: Fake Clock mit Sleep-Overshoot, Stall und Rebase; Work, Lateness, Deadline Miss und verlorene Zeit separat; kein variabler Gameplay-dt.

↳ [ENG · P0 · SRV-02 · SRV-P02c · Absoluten Fixed-Tick Scheduler mit bounded Catch-up entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-8755321e)
SRV-F04: Fake Clock mit Sleep-Overshoot, Stall und Rebase; Work, Lateness, Deadline Miss und verlorene Zeit separat; kein variabler Gameplay-dt.

↳ [NEM · P0 · SRV-02 · SRV-P02d · Host-Überlastungs- und Deadline-Recovery-Policy anbinden](../tasks/SRV.md#nem-7ac8578b)
SRV-F04: Fake Clock mit Sleep-Overshoot, Stall und Rebase; Work, Lateness, Deadline Miss und verlorene Zeit separat; kein variabler Gameplay-dt.

---

### SRV-F05 — Graceful Shutdown und Drain fehlen

**P0** · **Nachweis offen**

**Ist / belegt:** Endlose Rotation außer singleRound; Hosting nennt Ctrl+C. Kein vollständiger Stop-/Drain-/Finalization-Vertrag. Application::requestStop nutzt bool.

**Auswirkung / Prüfrisiko:** Geplanter Stopp kann aktive Runde oder finalisiertes Result verlieren; bei künftigen Cross-thread Stops Synchronisation prüfen.

**Reproduktion und Soll:** Stop in Boot/Loading/Waiting/Playing/Finished; Result/Queue/Worker/Asset-Lifetime und Exit-Grund kontrolliert.

**Revision:** Engine `b1d6397`, Game `2abcee7` (jeweilige Quelle).

- [game/src/net/FacilityMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatch.cpp)
- [server/src/main.cpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/server/src/main.cpp)
- [engine/include/novacore/core/Application.hpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/core/Application.hpp)
- [docs/HOSTING.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/HOSTING.md)

- [ ] Exakten Repro und Ausgangstrace dokumentieren
- [ ] Erwarteten Vertrag und minimalen Fix prüfen
- [ ] Neue Regression am gepinnten Consumer ausführen

↳ [ENG · P0 · SRV-08 · SRV-P03e · Stop-Token, Drain und RAII-Shutdown-Vertrag implementieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-cbdaae7b)
SRV-F05: Stop in Boot/Loading/Waiting/Playing/Finished; Result/Queue/Worker/Asset-Lifetime und Exit-Grund kontrolliert.

↳ [NEM · P0 · SRV-04 · SRV-P03c · Immutable Match Result und terminale Zustandszustellung definieren](../tasks/SRV.md#nem-fc773f4e)
SRV-F05: Stop in Boot/Loading/Waiting/Playing/Finished; Result/Queue/Worker/Asset-Lifetime und Exit-Grund kontrolliert.

↳ [ENG · P1 · SRV-04 · SRV-P04d · Bounded Result Outbox und idempotente Übergabe vorbereiten](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-2ccbe5de)
SRV-F05: Stop in Boot/Loading/Waiting/Playing/Finished; Result/Queue/Worker/Asset-Lifetime und Exit-Grund kontrolliert.

---

### SRV-F06 — Lobby ohne globale Lifetime Deadline

**P0** · **Nachweis offen**

**Ist / belegt:** Ready Barrier wartet auf alle belegten und ready Slots; 8 s Peer Timeout; keine gesamte Allocation-/Lobby-Frist.

**Auswirkung / Prüfrisiko:** Reservierte Server können bei unvollständiger Lobby ohne Endzeit belegt bleiben; privates Warten kann ausdrücklich gewollt sein.

**Reproduktion und Soll:** Teilroster mit gültigen Heartbeats und verspätetem Ready; Competitive-Allocation läuft nach konfigurierter Deadline aus, Community-Policy separat.

**Revision:** Engine `b1d6397`, Game `2abcee7` (jeweilige Quelle).

- [game/src/net/FacilityMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatch.cpp)
- [game/src/net/FacilityMatchClient.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatchClient.cpp)
- [tests/hosted_match.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/hosted_match.py)

- [ ] Exakten Repro und Ausgangstrace dokumentieren
- [ ] Erwarteten Vertrag und minimalen Fix prüfen
- [ ] Neue Regression am gepinnten Consumer ausführen

↳ [NEM · P0 · SRV-04 · SRV-P04a · Allocation-, Lobby- und Ready-Deadlines ergänzen](../tasks/SRV.md#nem-a6cd608d)
SRV-F06: Teilroster mit gültigen Heartbeats und verspätetem Ready; Competitive-Allocation läuft nach konfigurierter Deadline aus, Community-Policy separat.

↳ [NEM · P1 · SRV-04 · SRV-P04b · Match Roster, Slot Reservation und Team-Zuordnung validieren](../tasks/SRV.md#nem-7fc66a8b)
SRV-F06: Teilroster mit gültigen Heartbeats und verspätetem Ready; Competitive-Allocation läuft nach konfigurierter Deadline aus, Community-Policy separat.

---

### SRV-F07 — Playing Peer Timeout unterbricht Match

**P0** · **Nachweis offen**

**Ist / belegt:** Nach 8 s ohne akzeptierte Nachricht: Waiting Peer wird geleert, Playing setzt interrupted und Finished. Playing lastSeen folgt Commands.

**Auswirkung / Prüfrisiko:** Temporäre Unterbrechung eines Spielers kann gesamte 6v6-Runde beenden; separater Heartbeat fehlt in diesem Pfad.

**Reproduktion und Soll:** Reale Headless Clients mit kurzer/langer Unterbrechung, aktuellem Reconnect-/Life-State und Timeout; NET-Session-Contract statt künstlicher Gameplay Inputs.

**Revision:** Engine `b1d6397`, Game `2abcee7` (jeweilige Quelle).

- [game/src/net/FacilityMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatch.cpp)
- [game/src/net/FacilityMatchClient.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatchClient.cpp)
- [tests/match_lobby_timeout_tests.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/match_lobby_timeout_tests.cpp)

- [ ] Exakten Repro und Ausgangstrace dokumentieren
- [ ] Erwarteten Vertrag und minimalen Fix prüfen
- [ ] Neue Regression am gepinnten Consumer ausführen

↳ [NEM · P0 · SRV-04 · SRV-P04c · Playing Disconnect und Reconnect als Match-Policy integrieren](../tasks/SRV.md#nem-8c137f18)
SRV-F07: Reale Headless Clients mit kurzer/langer Unterbrechung, aktuellem Reconnect-/Life-State und Timeout; NET-Session-Contract statt künstlicher Gameplay Inputs.

↳ [NEM · P1 · SRV-08 · SRV-P04e · Runtime-Failure-Klassifikation und begrenzte Management-Hooks integrieren](../tasks/SRV.md#nem-9edfc2fb)
SRV-F07: Reale Headless Clients mit kurzer/langer Unterbrechung, aktuellem Reconnect-/Life-State und Timeout; NET-Session-Contract statt künstlicher Gameplay Inputs.

---

### SRV-F08 — Terminales Result ohne Receipt/Persistenz

**P0** · **Nachweis offen**

**Ist / belegt:** Finished sendet ungefähr alle vier Pulses, endet nach 40 terminalen Pulses (~0,667 s @60 Hz normal). MATCH_RESULT ist Konsolenausgabe. Kein dauerhaftes Result Receipt nachgewiesen.

**Auswirkung / Prüfrisiko:** Verlorene letzte Pakete oder Prozessende können Ergebniszustellung und spätere Auswertung verhindern.

**Reproduktion und Soll:** Drop terminaler Nachrichten, Retry, Wiederholung, Roundwechsel und Backend offline testen; finalisiertes Result bleibt immutable und idempotent.

**Revision:** Engine `b1d6397`, Game `2abcee7` (jeweilige Quelle).

- [game/src/net/FacilityMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatch.cpp)
- [game/src/net/FacilityMatchClient.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatchClient.cpp)
- [game/src/net/MatchSimulation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchSimulation.cpp)

- [ ] Exakten Repro und Ausgangstrace dokumentieren
- [ ] Erwarteten Vertrag und minimalen Fix prüfen
- [ ] Neue Regression am gepinnten Consumer ausführen

↳ [NEM · P0 · SRV-04 · SRV-P03c · Immutable Match Result und terminale Zustandszustellung definieren](../tasks/SRV.md#nem-fc773f4e)
SRV-F08: Drop terminaler Nachrichten, Retry, Wiederholung, Roundwechsel und Backend offline testen; finalisiertes Result bleibt immutable und idempotent.

↳ [ENG · P1 · SRV-04 · SRV-P04d · Bounded Result Outbox und idempotente Übergabe vorbereiten](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-2ccbe5de)
SRV-F08: Drop terminaler Nachrichten, Retry, Wiederholung, Roundwechsel und Backend offline testen; finalisiertes Result bleibt immutable und idempotent.

---

### SRV-F10 — Relative Map-Pfade und fehlendes unabhängiges Server Package

**P1** · **Nachweis offen**

**Ist / belegt:** Helion/Nysa .map/.match relativ CWD; configure_file kopiert vier Gameplay-Dateien. Alle Rotation-Maps vor Bind validiert.

**Auswirkung / Prüfrisiko:** Serverinstallation kann bei falschem CWD oder inkompatiblen Daten scheitern; kein vollständiger Release Root/Closure.

**Reproduktion und Soll:** Clean Directory mit/ohne korrekte Closure; Negativtest ohne Nysa bereits vorhanden und erhalten. Kein MATCH_LISTEN/Ready bei ungültigen Daten.

**Revision:** Engine `b1d6397`, Game `2abcee7` (jeweilige Quelle).

- [game/src/net/LoreMatchLayout.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/LoreMatchLayout.cpp)
- [game/src/dev/GreyboxWorld.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/dev/GreyboxWorld.cpp)
- [cmake/FacilityMatch.cmake](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/cmake/FacilityMatch.cmake)
- [tests/hosted_match.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/hosted_match.py)

- [ ] Exakten Repro und Ausgangstrace dokumentieren
- [ ] Erwarteten Vertrag und minimalen Fix prüfen
- [ ] Neue Regression am gepinnten Consumer ausführen

↳ [NEM · P0 · SRV-06 · SRV-P05c · Expliziten Server Package Root und Gameplay-Manifest-Consumer anbinden](../tasks/SRV.md#nem-1efc27fe)
SRV-F10: Clean Directory mit/ohne korrekte Closure; Negativtest ohne Nysa bereits vorhanden und erhalten. Kein MATCH_LISTEN/Ready bei ungültigen Daten.

↳ [NEM · P1 · SRV-09 · SRV-P05d · Eigenständiges Linux-x86-64 Release Package und Clean-Install-Test herstellen](../tasks/SRV.md#nem-5668f6c4)
SRV-F10: Clean Directory mit/ohne korrekte Closure; Negativtest ohne Nysa bereits vorhanden und erhalten. Kein MATCH_LISTEN/Ready bei ungültigen Daten.

---

### SRV-F11 — Mutable Match-History und Map Resource nicht getrennt

**P1** · **Nachweis offen**

**Ist / belegt:** std::map<MatchMap, MatchArena> hält pro Map World, collision_, motor_, Definitionen und history_; HostedRound leert History.

**Auswirkung / Prüfrisiko:** Seriell korrekt; zukünftiges Multi-Match Sharing wäre ohne Trennung fehleranfällig.

**Reproduktion und Soll:** Zwei MatchInstances derselben Map und wiederholte Rotation prüfen: getrennte History, Scores, Lifecycle, Asset Lease.

**Revision:** Engine `b1d6397`, Game `2abcee7` (jeweilige Quelle).

- [game/include/nemisis/net/MatchRules.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/net/MatchRules.hpp)
- [game/src/net/FacilityMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatch.cpp)

- [ ] Exakten Repro und Ausgangstrace dokumentieren
- [ ] Erwarteten Vertrag und minimalen Fix prüfen
- [ ] Neue Regression am gepinnten Consumer ausführen

↳ [ENG · P0 · SRV-03 · SRV-P06a · Isolierte MatchInstance und immutable Simulation Snapshots definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-eaff4db6)
SRV-F11: Zwei MatchInstances derselben Map und wiederholte Rotation prüfen: getrennte History, Scores, Lifecycle, Asset Lease.

↳ [ENG · P1 · SRV-06 · SRV-P06d · Immutable Map Resource Cache und Warm-Load-Lifetime integrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-1a12182e)
SRV-F11: Zwei MatchInstances derselben Map und wiederholte Rotation prüfen: getrennte History, Scores, Lifecycle, Asset Lease.

↳ [ENG · P1 · SRV-06 · SRV-P08a · Server Memory Scope, Allocator-Budgets und High-Water Telemetrie definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-612691ea)
SRV-F11: Zwei MatchInstances derselben Map und wiederholte Rotation prüfen: getrennte History, Scores, Lifecycle, Asset Lease.

---

### SRV-F12 — Match-Profil aus Defaults/Prototype Registry

**P1** · **Nachweis offen**

**Ist / belegt:** MatchArena konstruiert motor_ mit Defaults; registerPrototypeLoadout stellt Definitionen bereit. Game Training kann JSON laden.

**Auswirkung / Prüfrisiko:** Tuning- und Config-Abweichungen gegenüber Training/Prediction; Gameplay Manifest noch nicht vollständig eingefroren.

**Reproduktion und Soll:** Vergleich tatsächlicher Game-/Server Profiles; invalid Profile und Mismatch ablehnen; MOV-09/NET-03 kanonisch anbinden.

**Revision:** Engine `b1d6397`, Game `2abcee7` (jeweilige Quelle).

- [game/src/net/MatchRules.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchRules.cpp)
- [game/include/nemisis/net/MatchRules.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/net/MatchRules.hpp)
- [game/src/net/MatchCommandLine.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchCommandLine.cpp)

- [ ] Exakten Repro und Ausgangstrace dokumentieren
- [ ] Erwarteten Vertrag und minimalen Fix prüfen
- [ ] Neue Regression am gepinnten Consumer ausführen

↳ [ENG · P0 · SRV-02 · SRV-P07a · Gemeinsames Simulation Timing Profile mit Sekunden-zu-Ticks-Vertrag](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-6579f5ae)
SRV-F12: Vergleich tatsächlicher Game-/Server Profiles; invalid Profile und Mismatch ablehnen; MOV-09/NET-03 kanonisch anbinden.

↳ [NEM · P0 · SRV-06 · SRV-P05c · Expliziten Server Package Root und Gameplay-Manifest-Consumer anbinden](../tasks/SRV.md#nem-1efc27fe)
SRV-F12: Vergleich tatsächlicher Game-/Server Profiles; invalid Profile und Mismatch ablehnen; MOV-09/NET-03 kanonisch anbinden.

---

### SRV-F13 — Globales Receive-Budget ohne vollständige Peer-Fairness

**P1** · **Nachweis offen**

**Ist / belegt:** Maximal 128 Datagramme pro Serverpulse; c.pending/Peer.inputs begrenzt über 120-Window, aber keine explizite pro Peer zeitliche Arbeitsteilung im Loop.

**Auswirkung / Prüfrisiko:** Ein stark belasteter Receive-Pfad kann andere Verbindungen und Tick-Deadline verzögern. Kein Ausnutzungstest behauptet.

**Reproduktion und Soll:** Definierte harmlose Last-/Malformed-Input-Fixture mit mehreren Peers; NET Receive-/Pacing-Budget und SRV Overload/Deadline messen.

**Revision:** Engine `b1d6397`, Game `2abcee7` (jeweilige Quelle).

- [game/src/net/FacilityMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatch.cpp)

- [ ] Exakten Repro und Ausgangstrace dokumentieren
- [ ] Erwarteten Vertrag und minimalen Fix prüfen
- [ ] Neue Regression am gepinnten Consumer ausführen

↳ [ENG · P0 · NET-02 · Datagram-Socket Status, Payload Budget und begrenzte Receive-Batches härten](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/NET.md#eng-6ee955f2)
SRV-F13: Definierte harmlose Last-/Malformed-Input-Fixture mit mehreren Peers; NET Receive-/Pacing-Budget und SRV Overload/Deadline messen.

↳ [ENG · P1 · NET-08 · Connection Quality, Send Pacing und adaptive Snapshot Budgets](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/NET.md#eng-c46aafb8)
SRV-F13: Definierte harmlose Last-/Malformed-Input-Fixture mit mehreren Peers; NET Receive-/Pacing-Budget und SRV Overload/Deadline messen.

↳ [NEM · P0 · SRV-02 · SRV-P02d · Host-Überlastungs- und Deadline-Recovery-Policy anbinden](../tasks/SRV.md#nem-7ac8578b)
SRV-F13: Definierte harmlose Last-/Malformed-Input-Fixture mit mehreren Peers; NET Receive-/Pacing-Budget und SRV Overload/Deadline messen.

↳ [NEM · P1 · SRV-07 · SRV-P08c · CPU Scheduling und Multi-Process Capacity Benchmark durchführen](../tasks/SRV.md#nem-923f7317)
SRV-F13: Definierte harmlose Last-/Malformed-Input-Fixture mit mehreren Peers; NET Receive-/Pacing-Budget und SRV Overload/Deadline messen.

---

### SRV-F14 — RoundStats misst Work, nicht Deadline

**P1** · **Nachweis offen**

**Ist / belegt:** 1000 Buckets à 100 µs, P50/P95/P99/Max/over_budget und Snapshot-Bytes; record während Playing. Send-Counter zählt Aufrufversuche.

**Auswirkung / Prüfrisiko:** Kurzer Work Tick kann dennoch verspätet sein; aggregierte P99 und Send-Zählung sind keine Delivery-Messung.

**Reproduktion und Soll:** Jitter/Log-Sink/Send-Status-Fixtures; Start Lateness, actual finish, CPU und erfolgreiche Send Status getrennt exportieren.

**Revision:** Engine `b1d6397`, Game `2abcee7` (jeweilige Quelle).

- [game/src/net/FacilityMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatch.cpp)
- [docs/recovery/PROGRESS.md#L1447-L1472](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/PROGRESS.md#L1447-L1472)

- [ ] Exakten Repro und Ausgangstrace dokumentieren
- [ ] Erwarteten Vertrag und minimalen Fix prüfen
- [ ] Neue Regression am gepinnten Consumer ausführen

↳ [ENG · P0 · SRV-00 · SRV-P01a · Deadline-, Tick- und Clock-Telemetrie definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-5bb76e9b)
SRV-F14: Jitter/Log-Sink/Send-Status-Fixtures; Start Lateness, actual finish, CPU und erfolgreiche Send Status getrennt exportieren.

↳ [ENG · P1 · SRV-08 · SRV-P08d · Structured Server Logs, bounded Exporter und aggregierbare Metriken anbinden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-41304189)
SRV-F14: Jitter/Log-Sink/Send-Status-Fixtures; Start Lateness, actual finish, CPU und erfolgreiche Send Status getrennt exportieren.

↳ [NEM · P0 · SRV-00 · SRV-P01b · Server-Ressourcenbaseline und System-Slices erfassen](../tasks/SRV.md#nem-9b86fe40)
SRV-F14: Jitter/Log-Sink/Send-Status-Fixtures; Start Lateness, actual finish, CPU und erfolgreiche Send Status getrennt exportieren.

---

### SRV-F15 — Feste Respawn-Positionen ohne allgemeine aktuelle Occupancy-Prüfung

**P1** · **Nachweis offen**

**Ist / belegt:** Lore-Spawn beim Arena-Konstruktor auf Geometrie und Overlap geprüft; MatchArena::spawn setzt feste Position und State.

**Auswirkung / Prüfrisiko:** Bei später dynamischer World und Character-Kollision können statische Spawns ungültig werden. Kein aktuell reproduzierter Spawn-Bug.

**Reproduktion und Soll:** Aktuelle Dynamic/Character Occupancy, Bounds, Support und Clearance bei Respawn prüfen; Game bestimmt erlaubte Auswahl.

**Revision:** Engine `b1d6397`, Game `2abcee7` (jeweilige Quelle).

- [game/src/net/MatchRules.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchRules.cpp)
- [game/src/net/LoreMatchLayout.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/LoreMatchLayout.cpp)
- [game/src/net/MatchSimulation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchSimulation.cpp)

- [ ] Exakten Repro und Ausgangstrace dokumentieren
- [ ] Erwarteten Vertrag und minimalen Fix prüfen
- [ ] Neue Regression am gepinnten Consumer ausführen

↳ [NEM · P1 · SRV-04 · SRV-P06c · Autoritative Spawn- und Respawn-Validierung erweitern](../tasks/SRV.md#nem-b346d109)
SRV-F15: Aktuelle Dynamic/Character Occupancy, Bounds, Support und Clearance bei Respawn prüfen; Game bestimmt erlaubte Auswahl.

---

### SRV-F16 — Headless Debug CI ist kein Linux-Release-Deployment-Gate

**P1** · **Nachweis offen**

**Ist / belegt:** Exakte CI belegt Headless Ubuntu/Windows einschließlich Hosted Match. Keine eigenständige Production-Installation oder lange WAN-Last daraus belegt.

**Auswirkung / Prüfrisiko:** Release Link/Runtime Dependencies, Package Root und Supervisor-/Shutdown-Verträge bleiben offen.

**Reproduktion und Soll:** Clean Linux Release Package ohne Checkout installieren, 1v1/6v6 echte Prozesse, Negativtests und separate WAN-/Soak-Gates.

**Revision:** Engine `b1d6397`, Game `2abcee7` (jeweilige Quelle).

- [CMakePresets.json](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/CMakePresets.json)
- [.github/workflows/ci.yml](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/.github/workflows/ci.yml)
- [.github/workflows/ci.yml](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/.github/workflows/ci.yml)
- [cmake/NovacoreConfig.cmake.in](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/cmake/NovacoreConfig.cmake.in)

- [ ] Exakten Repro und Ausgangstrace dokumentieren
- [ ] Erwarteten Vertrag und minimalen Fix prüfen
- [ ] Neue Regression am gepinnten Consumer ausführen

↳ [NEM · P1 · SRV-09 · SRV-P05d · Eigenständiges Linux-x86-64 Release Package und Clean-Install-Test herstellen](../tasks/SRV.md#nem-5668f6c4)
SRV-F16: Clean Linux Release Package ohne Checkout installieren, 1v1/6v6 echte Prozesse, Negativtests und separate WAN-/Soak-Gates.

↳ [NEM · P1 · SRV-09 · SRV-P05e · systemd Host Supervisor, Berechtigungs- und Shutdown-Profil pilotieren](../tasks/SRV.md#nem-1ee53831)
SRV-F16: Clean Linux Release Package ohne Checkout installieren, 1v1/6v6 echte Prozesse, Negativtests und separate WAN-/Soak-Gates.

↳ [ENG · P0 · SRV-12 · SRV-P05g · Server Runtime-, Scheduler- und unabhängige SDK-/Package-Gates abnehmen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-e6e28aaf)
SRV-F16: Clean Linux Release Package ohne Checkout installieren, 1v1/6v6 echte Prozesse, Negativtests und separate WAN-/Soak-Gates.

---

### SRV-F17 — Synchrones Logging im Serverpfad

**P1** · **Nachweis offen**

**Ist / belegt:** Logger::write hält mutex_ und std::cout; Host direkte Ausgaben/flush mit std::endl.

**Auswirkung / Prüfrisiko:** Langsamer Pipe/Log Sink kann kritische Tickarbeit verzögern. Einfluss auf echte Latenz nicht gemessen.

**Reproduktion und Soll:** Kontrolliert langsamen Sink bei Debug/Trace vergleichen; bounded queue, drop counters, Result Outbox separat.

**Revision:** Engine `b1d6397`, Game `2abcee7` (jeweilige Quelle).

- [engine/src/core/Log.cpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/core/Log.cpp)
- [game/src/net/FacilityMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatch.cpp)

- [ ] Exakten Repro und Ausgangstrace dokumentieren
- [ ] Erwarteten Vertrag und minimalen Fix prüfen
- [ ] Neue Regression am gepinnten Consumer ausführen

↳ [ENG · P1 · SRV-08 · SRV-P08d · Structured Server Logs, bounded Exporter und aggregierbare Metriken anbinden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-41304189)
SRV-F17: Kontrolliert langsamen Sink bei Debug/Trace vergleichen; bounded queue, drop counters, Result Outbox separat.

↳ [ENG · P0 · SRV-00 · SRV-P01a · Deadline-, Tick- und Clock-Telemetrie definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-5bb76e9b)
SRV-F17: Kontrolliert langsamen Sink bei Debug/Trace vergleichen; bounded queue, drop counters, Result Outbox separat.

---

### SRV-F18 — Process Supervisor und Fleet Lifecycle nicht nachgewiesen

**P2** · **Nachweis offen**

**Ist / belegt:** Manueller Prozess pro Port, serielle Rotation; kein nachgewiesener Allocation/Health/Drain/Fleet-Vertrag.

**Auswirkung / Prüfrisiko:** Spätere öffentliche Flotte benötigt isolierten Betrieb, ohne vorzeitigen Cluster-Bau.

**Reproduktion und Soll:** Einzelhost-Release und Supervisor zuerst, dann lokale Allocation-/Canary-/Drain-Fixture; Matchmaking erst hinter bestehendem Owner-Gate.

**Revision:** Engine `b1d6397`, Game `2abcee7` (jeweilige Quelle).

- [docs/HOSTING.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/HOSTING.md)
- [docs/recovery/ROADMAP.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/ROADMAP.md)
- [game/src/net/FacilityMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatch.cpp)

- [ ] Exakten Repro und Ausgangstrace dokumentieren
- [ ] Erwarteten Vertrag und minimalen Fix prüfen
- [ ] Neue Regression am gepinnten Consumer ausführen

↳ [NEM · P1 · SRV-09 · SRV-P05e · systemd Host Supervisor, Berechtigungs- und Shutdown-Profil pilotieren](../tasks/SRV.md#nem-1ee53831)
SRV-F18: Einzelhost-Release und Supervisor zuerst, dann lokale Allocation-/Canary-/Drain-Fixture; Matchmaking erst hinter bestehendem Owner-Gate.

↳ [ENG · P2 · SRV-10 · SRV-P10a · Server Instance Inventory und Allocation Lifecycle entwerfen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-ac601b83)
SRV-F18: Einzelhost-Release und Supervisor zuerst, dann lokale Allocation-/Canary-/Drain-Fixture; Matchmaking erst hinter bestehendem Owner-Gate.

↳ [NEM · P2 · SRV-10 · SRV-P10b · Fleet Controller, Ready Reserve und Rolling Update als Pilot evaluieren](../tasks/SRV.md#nem-adf68b53)
SRV-F18: Einzelhost-Release und Supervisor zuerst, dann lokale Allocation-/Canary-/Drain-Fixture; Matchmaking erst hinter bestehendem Owner-Gate.

---

### SRV-F19 — Unbekannte Dauerlast- und Multi-Match-Grenzen

**P2** · **Nachweis offen**

**Ist / belegt:** Historische 1200-Tick-12-Client-Messung, funktionaler Prozess-Test; keine daraus abgeleitete sichere CPU-/RAM-Hostdichte.

**Auswirkung / Prüfrisiko:** Überbuchung und Ressourcenwachstum können trotz grüner kurzer Tests auftreten.

**Reproduktion und Soll:** 1/2/4/8 Prozesse mit getrennten Clients und 10min/1h/4h/24h Profilen; P99, Deadline, RSS, Queue und Result Konsens.

**Revision:** Engine `b1d6397`, Game `2abcee7` (jeweilige Quelle).

- [docs/recovery/PROGRESS.md#L1447-L1472](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/PROGRESS.md#L1447-L1472)
- [tests/hosted_match.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/hosted_match.py)
- [game/src/net/FacilityMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatch.cpp)

- [ ] Exakten Repro und Ausgangstrace dokumentieren
- [ ] Erwarteten Vertrag und minimalen Fix prüfen
- [ ] Neue Regression am gepinnten Consumer ausführen

↳ [NEM · P1 · SRV-07 · SRV-P08c · CPU Scheduling und Multi-Process Capacity Benchmark durchführen](../tasks/SRV.md#nem-923f7317)
SRV-F19: 1/2/4/8 Prozesse mit getrennten Clients und 10min/1h/4h/24h Profilen; P99, Deadline, RSS, Queue und Result Konsens.

↳ [ENG · P1 · SRV-06 · SRV-P08a · Server Memory Scope, Allocator-Budgets und High-Water Telemetrie definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-612691ea)
SRV-F19: 1/2/4/8 Prozesse mit getrennten Clients und 10min/1h/4h/24h Profilen; P99, Deadline, RSS, Queue und Result Konsens.

↳ [NEM · P0 · SRV-12 · SRV-P01c · Server Production Readiness, Capacity/Soak/Recovery und Owner-Gates abnehmen](../tasks/SRV.md#nem-c9fdbf0f)
SRV-F19: 1/2/4/8 Prozesse mit getrennten Clients und 10min/1h/4h/24h Profilen; P99, Deadline, RSS, Queue und Result Konsens.

---

### SRV-F20 — Probes und Private Bots noch kein allgemeines Load Harness

**P2** · **Nachweis offen**

**Ist / belegt:** PrivateMatch Navigation Grid 1,25m, vier Distance Fields; externe Probes/Profilbots; dimensioniert aus World Bounds, width*height vor Allokation gezielt prüfen.

**Auswirkung / Prüfrisiko:** Workloads unterschiedlich; CPU-/Netzlast nicht gleich. Große/ungültige Grid Bounds können Ressourcenlimits verletzen.

**Reproduktion und Soll:** Headless/Private/WAN Workloads trennen; checked Grid-Budgets, Seeds, Cleanup und Multi-Process-Trace mit deterministischem Konsens.

**Revision:** Engine `b1d6397`, Game `2abcee7` (jeweilige Quelle).

- [game/src/net/PrivateMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/PrivateMatch.cpp)
- [game/src/net/FacilityMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatch.cpp)
- [game/src/net/LoreProfile.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/LoreProfile.cpp)
- [tests/hosted_match.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/hosted_match.py)

- [ ] Exakten Repro und Ausgangstrace dokumentieren
- [ ] Erwarteten Vertrag und minimalen Fix prüfen
- [ ] Neue Regression am gepinnten Consumer ausführen

↳ [NEM · P1 · SRV-11 · SRV-P09a · Bestehende Headless Probes zu Server Load Harness erweitern](../tasks/SRV.md#nem-8627b62d)
SRV-F20: Headless/Private/WAN Workloads trennen; checked Grid-Budgets, Seeds, Cleanup und Multi-Process-Trace mit deterministischem Konsens.

↳ [ENG · P1 · SRV-11 · SRV-P09b · Autoritativen Headless Replay Runner und Checkpoint-Contract entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-4d679af2)
SRV-F20: Headless/Private/WAN Workloads trennen; checked Grid-Budgets, Seeds, Cleanup und Multi-Process-Trace mit deterministischem Konsens.

**SRV Keywords:** `dedicated-server` · `SRV` · `fixed-tick` · `headless` · `match-lifecycle` · `deployment` · `QA`

---

<a name="kapitel-11"></a>

## 🐛 ANM · Befunde und Prüfstellen · 06.12.2026

**18 ursprüngliche Audit-IDs ANM-F01–F18 plus vier zusätzliche fokussierte Prüfstellen (F19–F22).** Prioritäten sind Planung; belegte Code-Eigenschaften ≠ neu reproduzierte Bugs.

> **Prüfgrenze**
>
> Keine neuen Builds, Animation Captures, GPU-, Runtime- oder Artist-Tests. Exakte Repro- und Acceptance-Nachweise sind offen; keine frühere Bug-/Merge-Historie umschreiben.

- **ANM-F01 · Crossfade nicht unterbrechbar** · P0 · Prüfung offen
- **ANM-F02 · Mehrere Traversal States nutzen Run-Fallback** · P0 · Prüfung offen
- **ANM-F03 · Gait-/Action-Zeit und Skeletal Clip Time getrennt** · P0 · Prüfung offen
- **ANM-F04 · Rig-spezifische Bone-/Asset-/Clip-Branches** · P0 · Prüfung offen
- **ANM-F05 · Normalen bei nichtuniformer Scale** · P0 · Prüfung offen
- **ANM-F06 · SamplePending bei vorzeitigem Return** · P0 · Prüfung offen
- **ANM-F07 · Per-Actor Skeleton-/Clip-Duplikation** · P1 · Prüfung offen
- **ANM-F08 · Mehrfache Layer-/Pose-Auswertung** · P1 · Prüfung offen
- **ANM-F09 · Cubic Spline nur linear approximiert** · P1 · Prüfung offen
- **ANM-F10 · Ozz nicht regulärer Game Pose Backend** · P1 · Prüfung offen
- **ANM-F11 · Studio GripProfile und Game Mount-Pfade getrennt** · P1 · Prüfung offen
- **ANM-F12 · Project-IK iterative Pose-Kopien** · P1 · Prüfung offen
- **ANM-F13 · GPU Budget/Fallback kann dauerhaft teuer sein** · P1 · Prüfung offen
- **ANM-F14 · Remote Root und Animation unterschiedliche Sample-Zeit** · P1 · Prüfung offen
- **ANM-F15 · Animation Events aus Mode-Differenzen/Gait** · P1 · Prüfung offen
- **ANM-F17 · Allgemeine Rig-/Retarget-/Graph Assets fehlen** · P1 · Prüfung offen
- **ANM-F18 · Gameplay-/Render-Pose und LOD-Vertrag** · P2 · Prüfung offen
- **ANM-F19 · Zusatzprüfung: Scale-Segment und kumuliertes Bytebudget** · P1 · Prüfung offen
- **ANM-F20 · Zusatzprüfung: komponentenweises Matrix-Mount-Blending** · P1 · Prüfung offen
- **ANM-F21 · Zusatzprüfung: native State-Änderung vor erfolgreichem Pose-Build** · P1 · Prüfung offen
- **ANM-F22 · Zusatzprüfung: Rig-/Skin-Index- und Output-Reuse** · P1 · Prüfung offen

---

### ANM-F01 — Crossfade nicht unterbrechbar

**P0** · **Nachweis offen**

**Ist / belegt:** AnimationRuntime::crossFade lehnt aktive Transition ab. samplePose wartet auf !transitioning(); Dauer 80/100/120/160 ms, mit playbackDelta skaliert.

**Auswirkung / Prüfrisiko:** Kurzlebige Requests können visuell verspätet sein oder verfallen. Kein Input-/Gameplay-Latenznachweis.

**Reproduktion und Soll:** Run→Idle starten, während Fade Slide/Jump/Mantle anfordern; Source und tatsächlich ausgewertete Zielpose pro Frame vergleichen. Interrupt-from-current-pose und Priority prüfen.

**Revision:** Engine `b1d6397`, Game `2abcee7` (jeweilige Quelle).

- [engine/src/animation/AnimationRuntime.cpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/animation/AnimationRuntime.cpp)
- [game/src/player/PlayerSkeletalAnimator.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSkeletalAnimator.cpp)

- [ ] Repro und Ausgangstrace dokumentieren
- [ ] Minimalen Fix und unabhängigen Oracle prüfen
- [ ] Regression am gepinnten Consumer ausführen

↳ [ENG · P0 · ANM-04 · ANM-P02a · Interruptible Crossfade vom aktuellen Pose-Zustand entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-23d9f9cf)
ANM-F01 · Run→Idle starten, während Fade Slide/Jump/Mantle anfordern; Source und tatsächlich ausgewertete Zielpose pro Frame vergleichen. Interrupt-from-current-pose und Priority prüfen.

↳ [NEM · P0 · ANM-04 · ANM-P02b · Logische Character Animation und tatsächliche Clip-Zeit zusammenführen](../tasks/ANM.md#nem-df47d112)
ANM-F01 · Run→Idle starten, während Fade Slide/Jump/Mantle anfordern; Source und tatsächlich ausgewertete Zielpose pro Frame vergleichen. Interrupt-from-current-pose und Priority prüfen.

---

### ANM-F02 — Mehrere Traversal States nutzen Run-Fallback

**P0** · **Nachweis offen**

**Ist / belegt:** selectClip gruppiert Sprint, Slide, Airborne, WallRun, Mantle, Jump und Fall; Crouch nutzt Idle/Stand. Name-Hints suchen ersten Treffer.

**Auswirkung / Prüfrisiko:** Logisch implementierte Ability besitzt nicht zwingend passende authored Pose; unklare Clip-Coverage.

**Reproduktion und Soll:** State→Clip/Reason-Matrix erzeugen; fehlende required semantics als explizite Lücke kennzeichnen; keine ungeprüfte Fallback-Freigabe.

**Revision:** Engine `b1d6397`, Game `2abcee7` (jeweilige Quelle).

- [game/src/player/PlayerSkeletalAnimator.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSkeletalAnimator.cpp)
- [game/src/player/PlayerAnimation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerAnimation.cpp)
- [docs/recovery/PHASE5_M4_ARMED_IDLE.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/PHASE5_M4_ARMED_IDLE.md)

- [ ] Repro und Ausgangstrace dokumentieren
- [ ] Minimalen Fix und unabhängigen Oracle prüfen
- [ ] Regression am gepinnten Consumer ausführen

↳ [NEM · P1 · ANM-05 · ANM-P05c · Explizite Animation Clip Semantics und fehlende Traversal Assets inventarisieren](../tasks/ANM.md#nem-06fb8072)
ANM-F02 · State→Clip/Reason-Matrix erzeugen; fehlende required semantics als explizite Lücke kennzeichnen; keine ungeprüfte Fallback-Freigabe.

↳ [NEM · P1 · ANM-05 · ANM-P05e · Nemisis Locomotion-/Traversal-Pose-Policy an Movement States anbinden](../tasks/ANM.md#nem-94bc8fab)
ANM-F02 · State→Clip/Reason-Matrix erzeugen; fehlende required semantics als explizite Lücke kennzeichnen; keine ungeprüfte Fallback-Freigabe.

---

### ANM-F03 — Gait-/Action-Zeit und Skeletal Clip Time getrennt

**P0** · **Nachweis offen**

**Ist / belegt:** CharacterAnimationFrame gibt u.a. normalized time/Gait Phase aus; samplePose aktiviert meistens bei Zeit 0 und skaliert native Runtime delta, Land speziell.

**Auswirkung / Prüfrisiko:** Footstep, stance/traversal und tatsächliche Pose können zeitlich abweichen.

**Reproduktion und Soll:** Gait FootDown/Up, clip phase, action progress und actual pose gegen fixed ticks/Render 30–240 FPS und hitches vergleichen; gemeinsame Timeline.

**Revision:** Engine `b1d6397`, Game `2abcee7` (jeweilige Quelle).

- [game/src/player/PlayerAnimation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerAnimation.cpp)
- [game/src/player/PlayerSkeletalAnimator.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSkeletalAnimator.cpp)
- [game/src/GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)

- [ ] Repro und Ausgangstrace dokumentieren
- [ ] Minimalen Fix und unabhängigen Oracle prüfen
- [ ] Regression am gepinnten Consumer ausführen

↳ [NEM · P0 · ANM-04 · ANM-P02b · Logische Character Animation und tatsächliche Clip-Zeit zusammenführen](../tasks/ANM.md#nem-df47d112)
ANM-F03 · Gait FootDown/Up, clip phase, action progress und actual pose gegen fixed ticks/Render 30–240 FPS und hitches vergleichen; gemeinsame Timeline.

↳ [ENG · P1 · ANM-04 · ANM-P05b · Override/Additive Layers, Sync Groups und Joint Masks kompilieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-432dd483)
ANM-F03 · Gait FootDown/Up, clip phase, action progress und actual pose gegen fixed ticks/Render 30–240 FPS und hitches vergleichen; gemeinsame Timeline.

---

### ANM-F04 — Rig-spezifische Bone-/Asset-/Clip-Branches

**P0** · **Nachweis offen**

**Ist / belegt:** Chest control vs DEF branch, DEF-finger names, A1/Project, sidearm und Vesper hardcoded.

**Auswirkung / Prüfrisiko:** Integration neuer Characters erzwingt C++-Sondercode; Gefahr, echte deforming helper zu verlieren.

**Reproduktion und Soll:** A1/Project Profile mit realen Chain-/Socket-/Axis-IDs erstellen; Migration gegen originale Pose/weights/contacts vergleichen.

**Revision:** Engine `b1d6397`, Game `2abcee7` (jeweilige Quelle).

- [game/src/player/PlayerSkeletalAnimator.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSkeletalAnimator.cpp)
- [game/src/player/ProjectHandConstraints.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/ProjectHandConstraints.cpp)
- [game/src/player/PlayerHandConstraints.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerHandConstraints.cpp)
- [game/src/dev/DevRangeRenderScene.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/dev/DevRangeRenderScene.cpp)

- [ ] Repro und Ausgangstrace dokumentieren
- [ ] Minimalen Fix und unabhängigen Oracle prüfen
- [ ] Regression am gepinnten Consumer ausführen

↳ [ENG · P0 · ANM-02 · ANM-P03a · Versioniertes Skeleton-/RigDefinition-Schema und semantische IDs definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-baeefb6c)
ANM-F04 · A1/Project Profile mit realen Chain-/Socket-/Axis-IDs erstellen; Migration gegen originale Pose/weights/contacts vergleichen.

↳ [NEM · P0 · ANM-02 · ANM-P03c · A1- und Project-Rig-spezifische Daten in Rig Profiles migrieren](../tasks/ANM.md#nem-d7abcfcd)
ANM-F04 · A1/Project Profile mit realen Chain-/Socket-/Axis-IDs erstellen; Migration gegen originale Pose/weights/contacts vergleichen.

---

### ANM-F05 — Normalen bei nichtuniformer Scale

**P0** · **Nachweis offen**

**Ist / belegt:** CPU und GPU verwenden linearen 3×3-Anteil gewichteter Skin Matrices und normalisieren.

**Auswirkung / Prüfrisiko:** Allgemein nicht orthogonal zur deformierten Oberfläche; CPU/GPU-Parität allein kann gemeinsamen Fehler verdecken.

**Reproduktion und Soll:** Analytische geneigte Fläche mit nonuniform/mirror/weighted transforms; unabhängige geometrische Normal-/Tangent-Oracles und CPU/GPU-Vergleich.

**Revision:** Engine `b1d6397`, Game `2abcee7` (jeweilige Quelle).

- [engine/src/assets/GltfAnimationBridge.cpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/assets/GltfAnimationBridge.cpp)
- [shaders/vulkan/skin_mesh.comp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/shaders/vulkan/skin_mesh.comp)
- [engine/src/render/GpuSkinningData.hpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/render/GpuSkinningData.hpp)

- [ ] Repro und Ausgangstrace dokumentieren
- [ ] Minimalen Fix und unabhängigen Oracle prüfen
- [ ] Regression am gepinnten Consumer ausführen

↳ [ENG · P0 · ANM-01 · ANM-P01b · Skinning Transformräume und Normal-/Tangent-Vertrag absichern](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-6e9c8ae3)
ANM-F05 · Analytische geneigte Fläche mit nonuniform/mirror/weighted transforms; unabhängige geometrische Normal-/Tangent-Oracles und CPU/GPU-Vergleich.

↳ [ENG · P0 · AST-01 · AST-P01 · Node-Normalen und Transformketten korrigieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AST.md#eng-b5676c68)
ANM-F05 · Analytische geneigte Fläche mit nonuniform/mirror/weighted transforms; unabhängige geometrische Normal-/Tangent-Oracles und CPU/GPU-Vergleich.

---

### ANM-F06 — SamplePending bei vorzeitigem Return

**P0** · **Nachweis offen**

**Ist / belegt:** samplePose setzt samplePending_; skinPose löscht es. Remote sample→eye/mount/left/right-grip Prüfung kann vorher zurückkehren.

**Auswirkung / Prüfrisiko:** Folgesample könnte dauerhaft abgelehnt werden; inkonsistente Body/Arms/Item Publication. Codebeleg, kein neuer Laufzeit-Repro.

**Reproduktion und Soll:** Fehlenden erforderlichen Socket oder Contact nach gültigem Sample injizieren, dann gültige Pose anfordern. Candidate abort, last valid revision und next sample prüfen.

**Revision:** Engine `b1d6397`, Game `2abcee7` (jeweilige Quelle).

- [game/src/player/PlayerSkeletalAnimator.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSkeletalAnimator.cpp)
- [game/include/nemisis/player/PlayerSkeletalAnimator.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/player/PlayerSkeletalAnimator.hpp)
- [game/src/net/GameAppMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp)

- [ ] Repro und Ausgangstrace dokumentieren
- [ ] Minimalen Fix und unabhängigen Oracle prüfen
- [ ] Regression am gepinnten Consumer ausführen

↳ [NEM · P0 · ANM-01 · ANM-P01e · SamplePending-Lifecycle und Remote Failure Recovery korrigieren](../tasks/ANM.md#nem-6711b053)
ANM-F06 · Fehlenden erforderlichen Socket oder Contact nach gültigem Sample injizieren, dann gültige Pose anfordern. Candidate abort, last valid revision und next sample prüfen.

↳ [ENG · P0 · ANM-01 · ANM-P01d · Native Pose-Auswertung transaktional und revisionssicher machen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-dcb03efd)
ANM-F06 · Fehlenden erforderlichen Socket oder Contact nach gültigem Sample injizieren, dann gültige Pose anfordern. Candidate abort, last valid revision und next sample prüfen.

---

### ANM-F07 — Per-Actor Skeleton-/Clip-Duplikation

**P1** · **Nachweis offen**

**Ist / belegt:** initializeShared teilt Mesh; kopiert AnimationData und baut eigene GltfAnimationAsset-Instanz; Companion ebenfalls eigene Daten.

**Auswirkung / Prüfrisiko:** Initialisierungs- und RAM-Kosten wachsen mit Actors.

**Reproduktion und Soll:** Ein, zwei, zwölf identische Operatoren laden; unique clip bytes, init allocations und memory leases zählen; immutable sharing plus per-actor context.

**Revision:** Engine `b1d6397`, Game `2abcee7` (jeweilige Quelle).

- [game/src/player/PlayerSkeletalAnimator.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSkeletalAnimator.cpp)
- [game/include/nemisis/player/PlayerSkeletalAnimator.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/player/PlayerSkeletalAnimator.hpp)

- [ ] Repro und Ausgangstrace dokumentieren
- [ ] Minimalen Fix und unabhängigen Oracle prüfen
- [ ] Regression am gepinnten Consumer ausführen

↳ [ENG · P1 · ANM-03 · ANM-P04b · Immutable AnimationAsset und per-Actor Sampling/Pose State implementieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-298a29e9)
ANM-F07 · Ein, zwei, zwölf identische Operatoren laden; unique clip bytes, init allocations und memory leases zählen; immutable sharing plus per-actor context.

↳ [ENG · P0 · ANM-00 · ANM-P04a · Animation Asset-, Pose- und Backend-Baseline erfassen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-7bd2cb4b)
ANM-F07 · Ein, zwei, zwölf identische Operatoren laden; unique clip bytes, init allocations und memory leases zählen; immutable sharing plus per-actor context.

---

### ANM-F08 — Mehrfache Layer-/Pose-Auswertung

**P1** · **Nachweis offen**

**Ist / belegt:** setLayer validiert Clip/Mask, baut Pose neu; clearLayer rebuildet auch; update baut Pose wieder. rebuildPose erzeugt temporäre Vektoren.

**Auswirkung / Prüfrisiko:** Vermeidbare CPU/Allokationsarbeit im Frame-Hotpath.

**Reproduktion und Soll:** Instrumentiere calls/allocations, identische Clip/Weight changes in einem gebatchten Evaluate vergleichen; validation-on-bind statt pro Weight.

**Revision:** Engine `b1d6397`, Game `2abcee7` (jeweilige Quelle).

- [engine/src/animation/AnimationRuntime.cpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/animation/AnimationRuntime.cpp)
- [game/src/player/PlayerSkeletalAnimator.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSkeletalAnimator.cpp)

- [ ] Repro und Ausgangstrace dokumentieren
- [ ] Minimalen Fix und unabhängigen Oracle prüfen
- [ ] Regression am gepinnten Consumer ausführen

↳ [ENG · P1 · ANM-04 · ANM-P05b · Override/Additive Layers, Sync Groups und Joint Masks kompilieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-432dd483)
ANM-F08 · Instrumentiere calls/allocations, identische Clip/Weight changes in einem gebatchten Evaluate vergleichen; validation-on-bind statt pro Weight.

↳ [ENG · P1 · ANM-08 · ANM-P08b · Pose Scratch, vorbereitete Indices und Dirty Subtree Evaluation benchmarken](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-2dd29127)
ANM-F08 · Instrumentiere calls/allocations, identische Clip/Weight changes in einem gebatchten Evaluate vergleichen; validation-on-bind statt pro Weight.

---

### ANM-F09 — Cubic Spline nur linear approximiert

**P1** · **Nachweis offen**

**Ist / belegt:** Importer hat Tangenten, Bridge warnt und mappt auf Linear.

**Auswirkung / Prüfrisiko:** Verlorene Bewegungsbahn und Kontakte trotz gleicher Keys.

**Reproduktion und Soll:** Analytische Hermite-Translation/Scale/Quaternion und reale Cubic Assets gegen fehlerbegrenzten Cook auswerten.

**Revision:** Engine `b1d6397`, Game `2abcee7` (jeweilige Quelle).

- [engine/src/assets/GltfAnimationBridge.cpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/assets/GltfAnimationBridge.cpp)
- [engine/src/animation/AnimationClip.cpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/animation/AnimationClip.cpp)
- [engine/include/novacore/assets/GltfDocument.hpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/assets/GltfDocument.hpp)

- [ ] Repro und Ausgangstrace dokumentieren
- [ ] Minimalen Fix und unabhängigen Oracle prüfen
- [ ] Regression am gepinnten Consumer ausführen

↳ [ENG · P0 · ANM-01 · ANM-P01c · Cubic-Spline-Treue und segmentbezogene Clip Validation herstellen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-34915099)
ANM-F09 · Analytische Hermite-Translation/Scale/Quaternion und reale Cubic Assets gegen fehlerbegrenzten Cook auswerten.

↳ [ENG · P0 · AST-01 · glTF Capability-Matrix und unterstützte Datenpfade definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AST.md#eng-3d81b39d)
ANM-F09 · Analytische Hermite-Translation/Scale/Quaternion und reale Cubic Assets gegen fehlerbegrenzten Cook auswerten.

---

### ANM-F10 — Ozz nicht regulärer Game Pose Backend

**P1** · **Nachweis offen**

**Ist / belegt:** Optional Engine Target vorhanden; Game normal native, opt-in Ozz Hand IK.

**Auswirkung / Prüfrisiko:** Potenzielle Sampling-/Memory-Gewinne noch nicht integriert oder gemessen.

**Reproduktion und Soll:** Native prepared hierarchy vs Hybrid/Ozz bei identischen Rigs/Phasen und Contact Oracles messen; default/optional SDK Gates.

**Revision:** Engine `b1d6397`, Game `2abcee7` (jeweilige Quelle).

- [cmake/OzzAnimation.cmake](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/cmake/OzzAnimation.cmake)
- [engine/src/animation/ozz/CompressedAnimation.cpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/animation/ozz/CompressedAnimation.cpp)
- [engine/src/animation/ozz/OzzPoseEvaluator.cpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/animation/ozz/OzzPoseEvaluator.cpp)
- [game/src/player/PlayerSkeletalAnimator.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSkeletalAnimator.cpp)

- [ ] Repro und Ausgangstrace dokumentieren
- [ ] Minimalen Fix und unabhängigen Oracle prüfen
- [ ] Regression am gepinnten Consumer ausführen

↳ [ENG · P1 · ANM-03 · ANM-P04c · Native/Ozz-Sampling-Fassade und Qualitätsbenchmark integrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-339c1330)
ANM-F10 · Native prepared hierarchy vs Hybrid/Ozz bei identischen Rigs/Phasen und Contact Oracles messen; default/optional SDK Gates.

↳ [ENG · P0 · ANM-00 · ANM-P04a · Animation Asset-, Pose- und Backend-Baseline erfassen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-7bd2cb4b)
ANM-F10 · Native prepared hierarchy vs Hybrid/Ozz bei identischen Rigs/Phasen und Contact Oracles messen; default/optional SDK Gates.

---

### ANM-F11 — Studio GripProfile und Game Mount-Pfade getrennt

**P1** · **Nachweis offen**

**Ist / belegt:** GripProfile v1 Save/Load und Studio Draw; kein gemeinsamer loadGripProfile-Consumer im untersuchten Nemisis-Pfad nachgewiesen.

**Auswirkung / Prüfrisiko:** Studio-Korrektur kann ohne passenden Game-Consumer wirkungslos bleiben.

**Reproduktion und Soll:** Profile speichern/reopen, Game-Consumer derselben Revision und finale Contact Frames prüfen; v1 Migration und required markers.

**Revision:** Engine `b1d6397`, Game `2abcee7` (jeweilige Quelle).

- [engine/src/animation/GripProfile.cpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/animation/GripProfile.cpp)
- [tools/world_editor/workspaces/character/CharacterGrip.cpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/workspaces/character/CharacterGrip.cpp)
- [tools/world_editor/workspaces/character/CharacterGripInspector.cpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/workspaces/character/CharacterGripInspector.cpp)
- [game/src/dev/DevRangeRenderScene.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/dev/DevRangeRenderScene.cpp)

- [ ] Repro und Ausgangstrace dokumentieren
- [ ] Minimalen Fix und unabhängigen Oracle prüfen
- [ ] Regression am gepinnten Consumer ausführen

↳ [ENG · P1 · ANM-07 · ANM-P07a · GripProfile zu versioniertem Attachment-/Constraint-Asset erweitern](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-7f64a097)
ANM-F11 · Profile speichern/reopen, Game-Consumer derselben Revision und finale Contact Frames prüfen; v1 Migration und required markers.

↳ [NEM · P1 · ANM-07 · ANM-P07b · Nemisis Equipment-Presentation auf gemeinsame Grip-/Socket-Verträge umstellen](../tasks/ANM.md#nem-001124b9)
ANM-F11 · Profile speichern/reopen, Game-Consumer derselben Revision und finale Contact Frames prüfen; v1 Migration und required markers.

---

### ANM-F12 — Project-IK iterative Pose-Kopien

**P1** · **Nachweis offen**

**Ist / belegt:** Maximal vier Passes je Arm, lokale/globale best-pose Kopien, mehrere evaluateHandPose; 1 mm und 0,5° aktuelle Toleranzen.

**Auswirkung / Prüfrisiko:** CPU-Peaks bei vielen Actors; nicht als gemessener Engpass ausgeben.

**Reproduktion und Soll:** Residual/iteration/copy/eval/alloc counts für erreichbare, near-singular, unreachable Ziele messen; Scratch und dirty subtrees gegen Referenz.

**Revision:** Engine `b1d6397`, Game `2abcee7` (jeweilige Quelle).

- [game/src/player/ProjectHandConstraints.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/ProjectHandConstraints.cpp)
- [engine/src/animation/Skeleton.cpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/animation/Skeleton.cpp)
- [game/src/player/PlayerSkeletalAnimator.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSkeletalAnimator.cpp)

- [ ] Repro und Ausgangstrace dokumentieren
- [ ] Minimalen Fix und unabhängigen Oracle prüfen
- [ ] Regression am gepinnten Consumer ausführen

↳ [ENG · P1 · ANM-08 · ANM-P08b · Pose Scratch, vorbereitete Indices und Dirty Subtree Evaluation benchmarken](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-2dd29127)
ANM-F12 · Residual/iteration/copy/eval/alloc counts für erreichbare, near-singular, unreachable Ziele messen; Scratch und dirty subtrees gegen Referenz.

↳ [ENG · P0 · ANM-06 · ANM-P06a · Generischen Limb-/Aim-Constraint-Vertrag auf bestehender IK aufbauen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-78637942)
ANM-F12 · Residual/iteration/copy/eval/alloc counts für erreichbare, near-singular, unreachable Ziele messen; Scratch und dirty subtrees gegen Referenz.

---

### ANM-F13 — GPU Budget/Fallback kann dauerhaft teuer sein

**P1** · **Nachweis offen**

**Ist / belegt:** Budget min(192MiB, heap/32); gpuSkinningRejected bei fehlgeschlagenem Upload gesetzt; CPU fallback aus finaler Pose möglich.

**Auswirkung / Prüfrisiko:** Temporärer Druck könnte teure dauerhaft abgelehnte GPU-Instanzen erzeugen.

**Reproduktion und Soll:** Budgetdruck, invalid palette und unsupported device separat injizieren, CPU fallback spike, retry/LOD/revision und recovery messen.

**Revision:** Engine `b1d6397`, Game `2abcee7` (jeweilige Quelle).

- [engine/src/render/vulkan/pipelines/SkinningPipeline.cpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/render/vulkan/pipelines/SkinningPipeline.cpp)
- [engine/src/render/vulkan/resources/mesh/GpuMeshSkinningResources.cpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/render/vulkan/resources/mesh/GpuMeshSkinningResources.cpp)
- [engine/src/render/vulkan/passes/compute/SkinningPass.cpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/render/vulkan/passes/compute/SkinningPass.cpp)
- [game/src/GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)

- [ ] Repro und Ausgangstrace dokumentieren
- [ ] Minimalen Fix und unabhängigen Oracle prüfen
- [ ] Regression am gepinnten Consumer ausführen

↳ [ENG · P1 · ANM-08 · ANM-P08a · Skinned PoseRevision, Palette Mapping und GPU-Fallback-Consumer härten](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-40870f5e)
ANM-F13 · Budgetdruck, invalid palette und unsupported device separat injizieren, CPU fallback spike, retry/LOD/revision und recovery messen.

↳ [NEM · P1 · ANM-08 · ANM-P08e · Local/Remote Animation Budgets und GPU-/CPU-Fallbacks im Game messen](../tasks/ANM.md#nem-5fe179fa)
ANM-F13 · Budgetdruck, invalid palette und unsupported device separat injizieren, CPU fallback spike, retry/LOD/revision und recovery messen.

---

### ANM-F14 — Remote Root und Animation unterschiedliche Sample-Zeit

**P1** · **Nachweis offen**

**Ist / belegt:** Root remotePlayback.sample; Pose/weapon aus neuestem Duelist, cadence und offscreen skip.

**Auswirkung / Prüfrisiko:** Pose/Action kann älter/jünger als sichtbarer Root sein, Resume springt oder hinkt. Gemeinsamer NET-F09/F10.

**Reproduktion und Soll:** Loss/Jitter, schnelle stance/ability, offscreen→visible, Respawn bei 30–240 FPS auf absolute sample time prüfen.

**Revision:** Engine `b1d6397`, Game `2abcee7` (jeweilige Quelle).

- [game/src/net/GameAppMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp)
- [game/include/nemisis/net/RemotePoseCadence.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/net/RemotePoseCadence.hpp)
- [game/src/player/PlayerAnimation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerAnimation.cpp)

- [ ] Repro und Ausgangstrace dokumentieren
- [ ] Minimalen Fix und unabhängigen Oracle prüfen
- [ ] Regression am gepinnten Consumer ausführen

↳ [NEM · P1 · ANM-09 · ANM-P09b · ANM Consumer der gemeinsamen NET Presentation Timeline implementieren](../tasks/ANM.md#nem-64f89cf9)
ANM-F14 · Loss/Jitter, schnelle stance/ability, offscreen→visible, Respawn bei 30–240 FPS auf absolute sample time prüfen.

↳ [NEM · P1 · NET-06 · NET-P06b · Remote Root, Animation und Equipment auf eine Timeline bringen](../tasks/NET.md#nem-1a21371b)
ANM-F14 · Loss/Jitter, schnelle stance/ability, offscreen→visible, Respawn bei 30–240 FPS auf absolute sample time prüfen.

---

### ANM-F15 — Animation Events aus Mode-Differenzen/Gait

**P1** · **Nachweis offen**

**Ist / belegt:** Footsteps aus prozeduralen Phasen 0/0,5; Mantle Mode Exit erzeugt Completion; Cue-Timer/Action Fortschritt separat.

**Auswirkung / Prüfrisiko:** Falscher Completion bei Cancel; fehlende/mehrfache Effekte beim Replay oder Hitch.

**Reproduktion und Soll:** Cancel vs Complete, mehrere crossed markers, rewind/replay und action switch mit stabilen Event IDs; Gameplay-Autorität bei MOV/NET.

**Revision:** Engine `b1d6397`, Game `2abcee7` (jeweilige Quelle).

- [game/src/player/PlayerAnimation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerAnimation.cpp)
- [game/src/player/PlayerSkeletalAnimator.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSkeletalAnimator.cpp)

- [ ] Repro und Ausgangstrace dokumentieren
- [ ] Minimalen Fix und unabhängigen Oracle prüfen
- [ ] Regression am gepinnten Consumer ausführen

↳ [NEM · P0 · ANM-04 · ANM-P02b · Logische Character Animation und tatsächliche Clip-Zeit zusammenführen](../tasks/ANM.md#nem-df47d112)
ANM-F15 · Cancel vs Complete, mehrere crossed markers, rewind/replay und action switch mit stabilen Event IDs; Gameplay-Autorität bei MOV/NET.

↳ [NEM · P1 · ANM-07 · ANM-P07c · Pose Library und gemeinsame Equipment Action Timeline integrieren](../tasks/ANM.md#nem-ecea89c4)
ANM-F15 · Cancel vs Complete, mehrere crossed markers, rewind/replay und action switch mit stabilen Event IDs; Gameplay-Autorität bei MOV/NET.

---

### ANM-F17 — Allgemeine Rig-/Retarget-/Graph Assets fehlen

**P1** · **Nachweis offen**

**Ist / belegt:** Native Skeleton, Clip, Mask und Grip existieren; kein vollständiger semantischer Retarget/Graph Vertrag im untersuchten API.

**Auswirkung / Prüfrisiko:** Neue Characters/Clips benötigen Sonderlösungen; Namensmatching allein ungenügend.

**Reproduktion und Soll:** Source/target mit unterschiedlichen rest axes/proportions, typed graph invalid cycles, mapping and cook errors; zwei reale Rigs.

**Revision:** Engine `b1d6397`, Game `2abcee7` (jeweilige Quelle).

- [engine/include/novacore/animation/Skeleton.hpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/animation/Skeleton.hpp)
- [engine/src/animation/AnimationRuntime.cpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/animation/AnimationRuntime.cpp)
- [game/src/player/PlayerSkeletalAnimator.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSkeletalAnimator.cpp)
- [tools/world_editor/workspaces/character/CharacterWorkspace.cpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/workspaces/character/CharacterWorkspace.cpp)

- [ ] Repro und Ausgangstrace dokumentieren
- [ ] Minimalen Fix und unabhängigen Oracle prüfen
- [ ] Regression am gepinnten Consumer ausführen

↳ [ENG · P0 · ANM-02 · ANM-P03a · Versioniertes Skeleton-/RigDefinition-Schema und semantische IDs definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-baeefb6c)
ANM-F17 · Source/target mit unterschiedlichen rest axes/proportions, typed graph invalid cycles, mapping and cook errors; zwei reale Rigs.

↳ [ENG · P1 · ANM-04 · ANM-P05a · Typisierten Animation Graph mit State Machine und Pose Cache entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-7a8e7934)
ANM-F17 · Source/target mit unterschiedlichen rest axes/proportions, typed graph invalid cycles, mapping and cook errors; zwei reale Rigs.

---

### ANM-F18 — Gameplay-/Render-Pose und LOD-Vertrag

**P2** · **Nachweis offen**

**Ist / belegt:** Render Rigs/Palette/visual cadence vorhanden, NET historische vereinfachte Zonen. Allgemeine kompakte CPU Gameplay Pose nicht nachgewiesen.

**Auswirkung / Prüfrisiko:** Visuelle LOD/IK und Authority dürfen nicht gekoppelt werden.

**Reproduktion und Soll:** Identischer tick/life/revision bei headless, local/remote, LOD und Render FPS; Gameplay Shape Transforms vergleichen.

**Revision:** Engine `b1d6397`, Game `2abcee7` (jeweilige Quelle).

- [engine/src/assets/GltfAnimationBridge.cpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/assets/GltfAnimationBridge.cpp)
- [game/src/player/PlayerSkeletalAnimator.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSkeletalAnimator.cpp)
- [game/src/net/GameAppMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp)
- [game/src/net/MatchRules.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchRules.cpp)

- [ ] Repro und Ausgangstrace dokumentieren
- [ ] Minimalen Fix und unabhängigen Oracle prüfen
- [ ] Regression am gepinnten Consumer ausführen

↳ [ENG · P1 · ANM-09 · ANM-P09a · Reduzierten Headless Gameplay-Pose-Compiler und Sampler bereitstellen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-082833bf)
ANM-F18 · Identischer tick/life/revision bei headless, local/remote, LOD und Render FPS; Gameplay Shape Transforms vergleichen.

↳ [NEM · P1 · ANM-09 · ANM-P09c · Gameplay Pose in NET Hitbox-/SRV-Consumer anbinden](../tasks/ANM.md#nem-807e4596)
ANM-F18 · Identischer tick/life/revision bei headless, local/remote, LOD und Render FPS; Gameplay Shape Transforms vergleichen.

---

### ANM-F19 — Zusatzprüfung: Scale-Segment und kumuliertes Bytebudget

**P1** · **Nachweis offen**

**Ist / belegt:** Key validation verlangt nichtnull Scale; Vorzeichenwechsel zwischen gültigen Keys kann interpolierte Null erzeugen. Keys/Channel max 1M, Tracks max 4096.

**Auswirkung / Prüfrisiko:** Singuläre Pose und große kumulierte Asset-Größe. Kein beobachteter Crash.

**Reproduktion und Soll:** +1→−1 und große legitime/unzulässige Key-Sets; bounded cook und segment validation, transaktionaler Fehler.

**Revision:** Engine `b1d6397`, Game `2abcee7` (jeweilige Quelle).

- [engine/src/animation/AnimationClip.cpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/animation/AnimationClip.cpp)
- [engine/src/animation/Skeleton.cpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/animation/Skeleton.cpp)
- [engine/src/assets/GltfAnimationBridge.cpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/assets/GltfAnimationBridge.cpp)

- [ ] Repro und Ausgangstrace dokumentieren
- [ ] Minimalen Fix und unabhängigen Oracle prüfen
- [ ] Regression am gepinnten Consumer ausführen

↳ [ENG · P0 · ANM-01 · ANM-P01c · Cubic-Spline-Treue und segmentbezogene Clip Validation herstellen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-34915099)
ANM-F19 · +1→−1 und große legitime/unzulässige Key-Sets; bounded cook und segment validation, transaktionaler Fehler.

↳ [ENG · P0 · ANM-01 · ANM-P01b · Skinning Transformräume und Normal-/Tangent-Vertrag absichern](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-6e9c8ae3)
ANM-F19 · +1→−1 und große legitime/unzulässige Key-Sets; bounded cook und segment validation, transaktionaler Fehler.

---

### ANM-F20 — Zusatzprüfung: komponentenweises Matrix-Mount-Blending

**P1** · **Nachweis offen**

**Ist / belegt:** blendWeaponMount lerpt 3×4 Matrixkomponenten und orthonormalisiert via rigidChestAttachment.

**Auswirkung / Prüfrisiko:** Bei großen relativen Rotationen nahezu degenerierte Basis möglich; kein reproduzierter Spielbug.

**Reproduktion und Soll:** Nahe 180°-Rotation und interpolation endpoints gegen quaternion/translation reference prüfen.

**Revision:** Engine `b1d6397`, Game `2abcee7` (jeweilige Quelle).

- [game/src/dev/DevRangeRenderScene.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/dev/DevRangeRenderScene.cpp)
- [engine/src/animation/GripProfile.cpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/animation/GripProfile.cpp)

- [ ] Repro und Ausgangstrace dokumentieren
- [ ] Minimalen Fix und unabhängigen Oracle prüfen
- [ ] Regression am gepinnten Consumer ausführen

↳ [ENG · P1 · ANM-07 · ANM-P07a · GripProfile zu versioniertem Attachment-/Constraint-Asset erweitern](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-7f64a097)
ANM-F20 · Nahe 180°-Rotation und interpolation endpoints gegen quaternion/translation reference prüfen.

↳ [NEM · P1 · ANM-07 · ANM-P07b · Nemisis Equipment-Presentation auf gemeinsame Grip-/Socket-Verträge umstellen](../tasks/ANM.md#nem-001124b9)
ANM-F20 · Nahe 180°-Rotation und interpolation endpoints gegen quaternion/translation reference prüfen.

---

### ANM-F21 — Zusatzprüfung: native State-Änderung vor erfolgreichem Pose-Build

**P1** · **Nachweis offen**

**Ist / belegt:** update mutiert Zeit/Layers vor rebuildPose, setLayer bindet vor rebuild, clearLayer ignoriert Fehler.

**Auswirkung / Prüfrisiko:** Bei invalid candidate könnte state/output mismatch auftreten.

**Reproduktion und Soll:** Fehler bei rebuild nach valid bind injizieren; candidate state und last valid output konsistent halten.

**Revision:** Engine `b1d6397`, Game `2abcee7` (jeweilige Quelle).

- [engine/src/animation/AnimationRuntime.cpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/animation/AnimationRuntime.cpp)
- [engine/src/animation/Skeleton.cpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/animation/Skeleton.cpp)

- [ ] Repro und Ausgangstrace dokumentieren
- [ ] Minimalen Fix und unabhängigen Oracle prüfen
- [ ] Regression am gepinnten Consumer ausführen

↳ [ENG · P0 · ANM-01 · ANM-P01d · Native Pose-Auswertung transaktional und revisionssicher machen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-dcb03efd)
ANM-F21 · Fehler bei rebuild nach valid bind injizieren; candidate state und last valid output konsistent halten.

---

### ANM-F22 — Zusatzprüfung: Rig-/Skin-Index- und Output-Reuse

**P1** · **Nachweis offen**

**Ist / belegt:** Game submitActorMesh nimmt für Project und FPS Subsets skin 0 an. CPU Skin output reuse prüft primär Größen; palette umfasst Pose Nodes.

**Auswirkung / Prüfrisiko:** Generische mehrere Skins oder inkompatible Revisionen benötigen expliziten Skin/Source-Vertrag.

**Reproduktion und Soll:** Mehrere Meshes/Skins, gleiche Größen mit unterschiedlichen weights/source revision, missing normals/zero weights, palette remapping prüfen.

**Revision:** Engine `b1d6397`, Game `2abcee7` (jeweilige Quelle).

- [engine/src/assets/GltfAnimationBridge.cpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/assets/GltfAnimationBridge.cpp)
- [game/src/player/PlayerSkeletalAnimator.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSkeletalAnimator.cpp)
- [game/src/GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)

- [ ] Repro und Ausgangstrace dokumentieren
- [ ] Minimalen Fix und unabhängigen Oracle prüfen
- [ ] Regression am gepinnten Consumer ausführen

↳ [ENG · P0 · ANM-01 · ANM-P01b · Skinning Transformräume und Normal-/Tangent-Vertrag absichern](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-6e9c8ae3)
ANM-F22 · Mehrere Meshes/Skins, gleiche Größen mit unterschiedlichen weights/source revision, missing normals/zero weights, palette remapping prüfen.

↳ [ENG · P1 · ANM-02 · ANM-P03b · Pose Hierarchy von Deformation Palette und Skin Mapping trennen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-80253252)
ANM-F22 · Mehrere Meshes/Skins, gleiche Größen mit unterschiedlichen weights/source revision, missing normals/zero weights, palette remapping prüfen.

**ANM Keywords:** `animation` · `rigging` · `ANM` · `ozz` · `skinning` · `pose` · `constraints` · `studio` · `QA`

---

---

<a name="kapitel-12"></a>

## 🎮 Bereich 08 · Advanced Gameplay Framework

**Stand: Analyse 06.12.2026, Planung offen.** Audit 06.12.2026 · Novacore `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Nemisis `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf` (aus bisherigen Pin-Prüfungen; Engine main ≠ Consumer).

- **Neue Tasks in Nemisis** · 22
- **GPL gesamt** · 47 Tasks · 20 Befunde · 30 Regressionen
- **Neue GPL-Tasks erledigt** · 0/47 · Status-Momentaufnahme

- **GPL · neue Tasks Nemisis (0/22)** · 0 %

**Keine neuen Builds, Gameplay-Replays, Performance-/WAN-/Owner-Abnahmen.** Bestehende Nachweise und Status bleiben erhalten.

<a name="kapitel-13"></a>

## 🐛 GPL · Triage und Source Findings

Befunde sind Code-Eigenschaften bzw. abgeleitete Prüfrisiken; keine neu reproduzierten Laufzeitfehler. P0 vor produktionsreifer Competitive-Version; P1/P2 nach Abhängigkeiten. Holster Pause und Training-Regeln nicht automatisch als Fehler behandeln.

- **Repro** · Pin, Fixture, State Trace und Policy dokumentieren
- **Triage** · Code-Eigenschaft, Laufzeitfehler und bewusste Designentscheidung unterscheiden
- **Fix** · Kleinster Slice, keine unbeabsichtigte Änderung an Gameplay Feel
- **Abnahme** · Regression + Consumer; Status erst mit Nachweis ändern

### ⚠️ GPL-F01 · Zwei Gameplay-Integrationspfade

**P0** **Prüfung offen**

**Ist / Nachweis:** GameApp.cpp L456–617 delegiert Match früh, lokaler Pfad verwaltet ECS und Training separat; MatchArena/Duelist und advanceMatch teilen bereits Motor, Health und Equipment.

**Reproduktion (geplant):** Identische Initialzustände, Manifest/Policy und Commands über lokale, PrivateMatch- und Hosted-Adapter laufen lassen; ersten abweichenden Tick markieren.

**Soll / Lösung:** Gemeinsame Gameplay-Ports extrahieren, ECS und kompakten State als Adapter erhalten, Mode-spezifische Regeln bewusst getrennt lassen.

**Status:** Quellbefund / Prüfrisiko – offen; keine neue Reproduktion.

- [ ] Exakte Revision und reproduzierbare Fixture festhalten
- [ ] Ist/Soll und tatsächliche Auswirkung prüfen
- [ ] Kleinsten geeigneten Fix und Consumer-Gate belegen

↳ [NEM · P0 · GPL-00 · GPL-P01a · Gemeinsame Gameplay-Baseline für Training, Private Match und Host erfassen](../tasks/GPL.md#nem-50be4ffe)
GPL-T01/T30: reproduzierbare Ausgangsdaten, keine implizite Balanceänderung.

↳ [ENG · P0 · GPL-03 · GPL-P01b · Schmalen GameplayTickContext und gemeinsame System-Ports definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-fa7adce2)
GPL-T01/T30; gemeinsame Simulationsfunktionen, keine zweite World/Clock.

↳ [NEM · P0 · GPL-03 · GPL-P01c · Gemeinsame Gameplay-Systeme aus GameApp und MatchArena extrahieren](../tasks/GPL.md#nem-63d5e887)
GPL-T01/T30; 1v1-Slice erhalten; gemeinsame Game-Regeln nicht doppelt implementiert.

**Quellen:**
- [game/src/GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)
- [game/src/net/MatchRules.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchRules.cpp)
- [game/src/net/MatchSimulation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchSimulation.cpp)
- [cmake/FacilityMatch.cmake](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/cmake/FacilityMatch.cmake)
- [engine/include/novacore/ecs/World.hpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/ecs/World.hpp)

---

### ⚠️ GPL-F02 · Definitionen Training/Match

**P0** **Prüfung offen**

**Ist / Nachweis:** GameApp::applyConfig(weapons) lädt JSON und Effective Build; MatchRules.cpp L111–114 übernimmt Prototype-Definitionen für das feste Match-Loadout. Lokale Einstellungen sind nicht automatisch Match-Daten.

**Reproduktion (geplant):** Gültige unterschiedliche Definition-Revisions in Training und Match protokollieren; Profile absichtlich gleichsetzen und erneut vergleichen.

**Soll / Lösung:** Gemeinsame eingefrorene Definition Closure via AST/NET/SRV; bisherige Match-Defaults bis Abnahme beibehalten.

**Status:** Quellbefund / Prüfrisiko – offen; keine neue Reproduktion.

- [ ] Exakte Revision und reproduzierbare Fixture festhalten
- [ ] Ist/Soll und tatsächliche Auswirkung prüfen
- [ ] Kleinsten geeigneten Fix und Consumer-Gate belegen

↳ [NEM · P0 · GPL-01 · GPL-P02a · Gameplay-Definitionen vor Registry-Mutation vollständig validieren](../tasks/GPL.md#nem-b942ecc2)
GPL-T02/T04/T05; keine ungültige Definition veröffentlicht; bisherige gültige Assets weiterhin ladbar.

↳ [NEM · P0 · GPL-09 · GPL-P09a · GPL Definition Closure in vorhandenes Match Compatibility Manifest integrieren](../tasks/GPL.md#nem-ae86e681)
GPL-T26; Game-Pin und tatsächliche Gameplay Closure vor Ready kompatibel.

**Quellen:**
- [game/src/weapons/WeaponSystem.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/weapons/WeaponSystem.cpp)
- [configs/weapons/core_trio.json](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/configs/weapons/core_trio.json)
- [engine/src/core/ConfigDocument.cpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/core/ConfigDocument.cpp)
- [game/src/net/MatchRules.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchRules.cpp)
- [game/src/GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)

---

### ⚠️ GPL-F03 · Numerische Config-Domäne

**P0** **Prüfung offen**

**Ist / Nachweis:** WeaponSystem.cpp intOrU16 castet direkt; unbekannte Class fällt auf AssaultRifle zurück; Zahlwerte werden ohne vollständige Domänenprüfung übernommen.

**Reproduktion (geplant):** Negative, außerhalb U16, fehlende/ungültige Werte, unbekannte Enums und extreme endliche Zahlen in synthetischen Kandidaten prüfen.

**Soll / Lösung:** Typ, Range, Finite, Semantik und Referenzen vor Conversion validieren; strukturierte Fehler statt implizitem Fallback.

**Status:** Quellbefund / Prüfrisiko – offen; keine neue Reproduktion.

- [ ] Exakte Revision und reproduzierbare Fixture festhalten
- [ ] Ist/Soll und tatsächliche Auswirkung prüfen
- [ ] Kleinsten geeigneten Fix und Consumer-Gate belegen

↳ [NEM · P0 · GPL-01 · GPL-P02a · Gameplay-Definitionen vor Registry-Mutation vollständig validieren](../tasks/GPL.md#nem-b942ecc2)
GPL-T02/T04/T05; keine ungültige Definition veröffentlicht; bisherige gültige Assets weiterhin ladbar.

**Quellen:**
- [game/src/weapons/WeaponSystem.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/weapons/WeaponSystem.cpp)
- [configs/weapons/core_trio.json](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/configs/weapons/core_trio.json)
- [engine/src/core/ConfigDocument.cpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/core/ConfigDocument.cpp)

---

### ⚠️ GPL-F05 · Attachment-Kompatibilität

**P0** **Prüfung offen**

**Ist / Nachweis:** WeaponAttachments.cpp L316–350: Builder prüft Existenz, nicht Index/Slot oder Duplikat; UserSettingsPersistence.cpp L89–105 prüft Existenz; kein allgemeiner Host-Tag-Vertrag.

**Reproduktion (geplant):** Falschslot, doppelte ID, nicht unterstützter Host, unbekannte Referenz als importierte Fixtures.

**Soll / Lösung:** Gemeinsame Compatibility Validation vor Publication, UI und persistierten Loadouts.

**Status:** Quellbefund / Prüfrisiko – offen; keine neue Reproduktion.

- [ ] Exakte Revision und reproduzierbare Fixture festhalten
- [ ] Ist/Soll und tatsächliche Auswirkung prüfen
- [ ] Kleinsten geeigneten Fix und Consumer-Gate belegen

↳ [NEM · P0 · GPL-01 · GPL-P02c · Attachment-Slots und Host-Kompatibilität lückenlos prüfen](../tasks/GPL.md#nem-c4cc6e7c)
GPL-T06/T07; valide bestehende Kombinationen bleiben erhalten, keine ungültige Modifier-Anwendung.

↳ [ENG · P1 · GPL-06 · GPL-P07b · Attachment Compatibility und revisionsbasierte Effective Definition kompilieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-194c07da)
GPL-T06/T07/T08; unveränderte Definition wird nicht erneut kompiliert.

**Quellen:**
- [game/src/weapons/WeaponAttachments.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/weapons/WeaponAttachments.cpp)
- [game/include/nemisis/weapons/WeaponAttachments.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/weapons/WeaponAttachments.hpp)
- [game/src/settings/UserSettingsPersistence.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/settings/UserSettingsPersistence.cpp)
- [game/src/GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)

---

### ⚠️ GPL-F07 · Eliminated-Permission im lokalen Pfad

**P0** **Prüfung offen**

**Ist / Nachweis:** MatchArena::simulate L147–150 kehrt früh zurück; GameApp L552–629 Movement/Equipment vor Health/Respawn L714+. Keine entsprechende Alive-Prüfung in diesem Abschnitt.

**Reproduktion (geplant):** Character im Training eliminieren, bis Respawn gültige Inputs einspeisen; State Trace mit Match vergleichen.

**Soll / Lösung:** Life-State Permissions zentral, bewusste Training-Ausnahme ggf. Owner-freigegeben. Kein neuer Laufzeitfehler behauptet.

**Status:** Quellbefund / Prüfrisiko – offen; keine neue Reproduktion.

- [ ] Exakte Revision und reproduzierbare Fixture festhalten
- [ ] Ist/Soll und tatsächliche Auswirkung prüfen
- [ ] Kleinsten geeigneten Fix und Consumer-Gate belegen

↳ [NEM · P0 · GPL-01 · GPL-P03b · Explizite Life-State-Action-Permissions im lokalen und Match-Pfad prüfen](../tasks/GPL.md#nem-89f38850)
GPL-T14; kein unbeabsichtigtes Gameplay während nicht aktiver Life.

↳ [NEM · P0 · GPL-03 · GPL-P03d · Lokale Reset- und Match-Respawn-Operationen zusammenführen](../tasks/GPL.md#nem-f18c2241)
GPL-T15/T25; vollständiger, konsistenter Lifecycle ohne Duplikate.

**Quellen:**
- [game/src/GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)
- [game/src/net/MatchRules.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchRules.cpp)
- [game/src/player/PlayerHealth.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerHealth.cpp)
- [game/src/player/PlayerSpawn.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSpawn.cpp)
- [game/src/net/GameAppMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp)

---

### ⚠️ GPL-F08 · Nullwert und fehlender Offset vermischt

**P0** **Prüfung offen**

**Ist / Nachweis:** WeaponShot.cpp behandelt near-zero bestätigten virtuellen Offset als fehlend und verwendet Legacy-Fallback. Gültige Null kann andere Semantik erhalten.

**Reproduktion (geplant):** Synthetische Action-State-Fixture für zero, near-zero, missing; Ausgabe und Event-Herkunft prüfen.

**Soll / Lösung:** Explizites Optional/Origin; keine stillschweigende Legacy-Ersatzberechnung bei vollständigem State. Kein Gameplay-Tuning in diesem Fix.

**Status:** Quellbefund / Prüfrisiko – offen; keine neue Reproduktion.

- [ ] Exakte Revision und reproduzierbare Fixture festhalten
- [ ] Ist/Soll und tatsächliche Auswirkung prüfen
- [ ] Kleinsten geeigneten Fix und Consumer-Gate belegen

↳ [NEM · P0 · GPL-01 · GPL-P04a · Gültige Nullwerte im virtuellen Action-State ausdrücklich repräsentieren](../tasks/GPL.md#nem-8b6b3ff9)
GPL-T13; kein unbeabsichtigter Legacy-Fallback bei gültigen Werten. Kein Balance-Tuning in diesem Fix.

**Quellen:**
- [game/src/weapons/WeaponShot.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/weapons/WeaponShot.cpp)
- [game/src/weapons/WeaponSimulation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/weapons/WeaponSimulation.cpp)
- [tests/weapon_shot_tests.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/weapon_shot_tests.cpp)

---

### ⚠️ GPL-F09 · Action Timing und Metriken

**P1** **Prüfung offen**

**Ist / Nachweis:** WeaponSimulation.cpp verbraucht Float-Timer mit clamp und setzt neue Dauer; Restzeit kann verloren gehen. WeaponMetrics berechnet Definitionsschätzung, kein Tick-Trace.

**Reproduktion (geplant):** Geplante versus tatsächlich beobachtete Action-Termine aus identischer Fixed-Tick-Fixture bei 60/120/128 Hz vergleichen.

**Soll / Lösung:** Gemeinsamen SRV-Timing-Vertrag, Rundungs-/Restzeit-/Missed-Event-Policy und eindeutige Metriksemantik vereinbaren.

**Status:** Quellbefund / Prüfrisiko – offen; keine neue Reproduktion.

- [ ] Exakte Revision und reproduzierbare Fixture festhalten
- [ ] Ist/Soll und tatsächliche Auswirkung prüfen
- [ ] Kleinsten geeigneten Fix und Consumer-Gate belegen

↳ [NEM · P0 · GPL-01 · GPL-P04b · Zeitabhängige virtuelle Equipment-Aktionen an gemeinsamen Tick-Vertrag anbinden](../tasks/GPL.md#nem-9f077ee5)
GPL-T11/T12; dokumentierte Tick-Termine und unveränderte akzeptierte Regeln.

↳ [NEM · P1 · GPL-06 · GPL-P07d · Gemeinsame Equipment View Models für Menü, HUD und Presentation bereitstellen](../tasks/GPL.md#nem-a793ab41)
GPL-T08/T25/T26; UI zeigt State/Definition desselben gültigen Profils.

**Quellen:**
- [game/src/weapons/WeaponSimulation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/weapons/WeaponSimulation.cpp)
- [game/src/weapons/WeaponMetrics.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/weapons/WeaponMetrics.cpp)
- [tests/weapon_simulation_tests.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/weapon_simulation_tests.cpp)
- [game/src/net/GameAppMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp)
- [game/src/GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)

---

### ⚠️ GPL-F10 · Health-/Damage-Domäne

**P1** **Prüfung offen**

**Ist / Nachweis:** PlayerHealth.cpp begrenzt per min/max, sourcePlayerId und tick nicht für History/Events genutzt; keine vollständige Finite-/Life-/Source-Validation.

**Reproduktion (geplant):** Finite/NaN/Inf, invalid MaxHealth, falsche Zone und alter Life Context in Unit Tests.

**Soll / Lösung:** Typisierte accepted/rejected/no-op Results, Domain-Checks und einmaliger Life-Commit.

**Status:** Quellbefund / Prüfrisiko – offen; keine neue Reproduktion.

- [ ] Exakte Revision und reproduzierbare Fixture festhalten
- [ ] Ist/Soll und tatsächliche Auswirkung prüfen
- [ ] Kleinsten geeigneten Fix und Consumer-Gate belegen

↳ [NEM · P0 · GPL-01 · GPL-P03a · Health-/Damage-Domäne und gültige Life-State-Übergänge absichern](../tasks/GPL.md#nem-2b805997)
GPL-T14/T16; gültige Zustände bleiben endlich und innerhalb ihrer Domäne.

↳ [ENG · P1 · GPL-04 · GPL-P05b · Attribute Set und deterministische Modifier-Aggregation entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-03908cbf)
GPL-T16/T17; deterministische, nachvollziehbare Attributwerte.

↳ [NEM · P1 · GPL-04 · GPL-P05d · Training- und Match-Health über gemeinsame Effect-Commit-Verträge führen](../tasks/GPL.md#nem-b0c0c598)
GPL-T16/T17/T24; gleiche Regeln liefern gleiche Resultate; PHY/NET bleiben Query Owner.

**Quellen:**
- [game/src/player/PlayerHealth.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerHealth.cpp)
- [game/include/nemisis/player/PlayerHealth.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/player/PlayerHealth.hpp)
- [tests/player_health_tests.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/player_health_tests.cpp)
- [game/include/nemisis/player/PlayerComponents.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/player/PlayerComponents.hpp)
- [game/include/nemisis/weapons/WeaponAttachments.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/weapons/WeaponAttachments.hpp)

---

### ⚠️ GPL-F11 · Separate Target- und Player-Health

**P1** **Prüfung offen**

**Ist / Nachweis:** DebugTarget hat eigene Health-/Hit-Mutation, Training berechnet Zone vorher, Match wendet Zone bei applyDamage an.

**Reproduktion (geplant):** Gültigen gemeinsamen Effect Context auf Training Target und Match Character mit gleicher Policy anwenden.

**Soll / Lösung:** Gemeinsame Effect Pipeline; Modifier genau einmal; getrennte Score- und Respawn-Policies.

**Status:** Quellbefund / Prüfrisiko – offen; keine neue Reproduktion.

- [ ] Exakte Revision und reproduzierbare Fixture festhalten
- [ ] Ist/Soll und tatsächliche Auswirkung prüfen
- [ ] Kleinsten geeigneten Fix und Consumer-Gate belegen

↳ [NEM · P1 · GPL-04 · GPL-P05d · Training- und Match-Health über gemeinsame Effect-Commit-Verträge führen](../tasks/GPL.md#nem-b0c0c598)
GPL-T16/T17/T24; gleiche Regeln liefern gleiche Resultate; PHY/NET bleiben Query Owner.

↳ [NEM · P1 · GPL-08 · GPL-P08e · Dev Range Session als eigenständigen Gameplay Scenario Consumer organisieren](../tasks/GPL.md#nem-04cbacf6)
GPL-T01/T15/T25/T30; kein Verlust bestehender Practice-Funktionen.

**Quellen:**
- [game/src/dev/DebugTarget.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/dev/DebugTarget.cpp)
- [game/src/dev/DevTargetRange.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/dev/DevTargetRange.cpp)
- [game/src/player/PlayerHealth.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerHealth.cpp)
- [game/src/net/MatchRules.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchRules.cpp)
- [game/src/dev/DevRangeSession.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/dev/DevRangeSession.cpp)

---

### ⚠️ GPL-F12 · Training Pickup ist Auswahlstation

**P1** **Prüfung offen**

**Ist / Nachweis:** GameApp L83–123 und L2347–2407: statische Positionen, XZ-Distanz, kein genereller Entity-/Transfer-Lifecycle, keine Height-/Occlusion-Prüfung in Auswahlfunktion.

**Reproduktion (geplant):** Station, tatsächliche Item Instance, invalid Height/Query/Capacity und zwei konkurrierende Transfers als Fixtures.

**Soll / Lösung:** Station explizit behalten, allgemeines Interaction Framework konsumiert PHY Queries und atomare Inventory-Operationen.

**Status:** Quellbefund / Prüfrisiko – offen; keine neue Reproduktion.

- [ ] Exakte Revision und reproduzierbare Fixture festhalten
- [ ] Ist/Soll und tatsächliche Auswirkung prüfen
- [ ] Kleinsten geeigneten Fix und Consumer-Gate belegen

↳ [ENG · P1 · GPL-07 · GPL-P07e · Generische Interaction Definitions, Candidate- und Commit-Vertrag entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-5f36529c)
GPL-T21/T22; kein eigener Collision Layer, keine Teilmutation.

↳ [NEM · P1 · GPL-07 · GPL-P07f · Training Station und konsumierbare Item-Pickup als gemeinsame Consumer pilotieren](../tasks/GPL.md#nem-67068320)
GPL-T21/T22/T28; Station und echter Transfer sind unterscheidbar.

↳ [ENG · P1 · GPL-07 · GPL-P07g · Gameplay Entity Factory und Prefab-Component-Vertrag vorbereiten](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-942bb6b5)
GPL-T15/T21/T28; WORLD besitzt Serialisierung, GPL nur Gameplay-Semantik.

**Quellen:**
- [game/src/GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)
- [engine/include/novacore/world/WorldDocument.hpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/world/WorldDocument.hpp)
- [game/src/world/AuthoredWorld.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/world/AuthoredWorld.cpp)

---

### ⚠️ GPL-F14 · Mobility Modifier ohne nachgewiesenen Consumer

**P1** **Prüfung offen**

**Ist / Nachweis:** AttachmentBuildSummary berechnet mobilityModifier und begrenzt ihn; Suche fand Definition, Builder und Test, keinen produktiven Movement-Consumer.

**Reproduktion (geplant):** Effective Modifier und tatsächlich konsumiertes Movement Profile im Trace vergleichen.

**Soll / Lösung:** Owner entscheidet Wirksamkeit; MOV Modifier-Vertrag oder nicht unterstütztes Feld kennzeichnen.

**Status:** Quellbefund / Prüfrisiko – offen; keine neue Reproduktion.

- [ ] Exakte Revision und reproduzierbare Fixture festhalten
- [ ] Ist/Soll und tatsächliche Auswirkung prüfen
- [ ] Kleinsten geeigneten Fix und Consumer-Gate belegen

↳ [NEM · P1 · GPL-06 · GPL-P07c · Mobility Modifier über vereinbarten MOV-Attributvertrag entscheiden](../tasks/GPL.md#nem-eef8667a)
GPL-T01/T08/T20; keine heimliche Änderung des Movement Feel.

**Quellen:**
- [game/src/weapons/WeaponAttachments.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/weapons/WeaponAttachments.cpp)
- [game/src/GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)
- [game/include/nemisis/movement/MovementSystem.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/movement/MovementSystem.hpp)

---

### ⚠️ GPL-F15 · Mode-Config ohne Runtime-Support

**P1** **Prüfung offen**

**Ist / Nachweis:** tdm_control.json enthält TDM und Control; GameApp watchJson modes, applyLoadedConfigs ruft modes nicht auf; MatchMode nur Duel/TDM.

**Reproduktion (geplant):** Config Capability-Matrix gegen actual supported mode, CLI, Codec und HUD prüfen.

**Soll / Lösung:** Duel/TDM über validierte Regeln; Control als späteren Kandidaten markieren, nicht vorzeitig freigeben.

**Status:** Quellbefund / Prüfrisiko – offen; keine neue Reproduktion.

- [ ] Exakte Revision und reproduzierbare Fixture festhalten
- [ ] Ist/Soll und tatsächliche Auswirkung prüfen
- [ ] Kleinsten geeigneten Fix und Consumer-Gate belegen

↳ [ENG · P1 · GPL-08 · GPL-P08c · Game Mode Interface und explizite Team Identity schneiden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-3b417de8)
GPL-T23/T24/T30; kein zweiter Match Host oder Lifecycle.

↳ [NEM · P1 · GPL-08 · GPL-P08d · Tatsächliche Match-Mode-Config und unterstützte Regeln vereinheitlichen](../tasks/GPL.md#nem-cef3ed19)
GPL-T23/T26; Config-Felder entsprechen tatsächlichem Runtime-Support.

↳ [NEM · P2 · GPL-11 · GPL-P08f · Objective- und Control-Verträge als späteren Research-Pilot evaluieren](../tasks/GPL.md#nem-e0abd7ad)
GPL-T23/T24; Forschungsoption, keine beschlossene neue Spielmechanik.

**Quellen:**
- [game/include/nemisis/net/MatchRules.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/net/MatchRules.hpp)
- [game/include/nemisis/net/FacilityMatch.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/net/FacilityMatch.hpp)
- [game/src/net/MatchSimulation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchSimulation.cpp)
- [configs/game_modes/tdm_control.json](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/configs/game_modes/tdm_control.json)
- [game/src/GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)

---

### ⚠️ GPL-F17 · Respawn-/Reset-Scopes verteilt

**P1** **Prüfung offen**

**Ist / Nachweis:** GameApp::resetDevRangeState setzt Movement, Transform, Health, Equipment, History, Input, Camera, Animation, Audio und Props zurück; MatchArena::spawn und Client-Resets separat.

**Reproduktion (geplant):** Respawn und Map-Wechsel mit laufender Action, pending Events und failed spawn validation trace.

**Soll / Lösung:** Transaktionaler Character Lifecycle; Session/Score/Training/Presentation getrennt, old life invalidieren.

**Status:** Quellbefund / Prüfrisiko – offen; keine neue Reproduktion.

- [ ] Exakte Revision und reproduzierbare Fixture festhalten
- [ ] Ist/Soll und tatsächliche Auswirkung prüfen
- [ ] Kleinsten geeigneten Fix und Consumer-Gate belegen

↳ [ENG · P0 · GPL-03 · GPL-P03c · Character-Archetype, Possession und Life-Generation-Vertrag schneiden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-8652600d)
GPL-T15; keine Mutation alter Life, kein eigener Spawn-Geometrie-Solver.

↳ [NEM · P0 · GPL-03 · GPL-P03d · Lokale Reset- und Match-Respawn-Operationen zusammenführen](../tasks/GPL.md#nem-f18c2241)
GPL-T15/T25; vollständiger, konsistenter Lifecycle ohne Duplikate.

**Quellen:**
- [engine/src/ecs/World.cpp](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/ecs/World.cpp)
- [game/include/nemisis/player/PlayerComponents.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/player/PlayerComponents.hpp)
- [game/include/nemisis/net/FacilityMatch.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/net/FacilityMatch.hpp)
- [game/src/GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)
- [game/src/player/PlayerSpawn.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSpawn.cpp)

---

### ⚠️ GPL-F18 · Holstered Timer und Item Lifecycle

**P1** **Prüfung offen**

**Ist / Nachweis:** Tests bestätigen pausierten Timer und Erhalt pro Definition über Switching. Kein allgemeiner Item-Lifecycle.

**Reproduktion (geplant):** Bestehenden testWeaponSwitchKeepsEachMagazineAndTimers unverändert ausführen; neue Policy-Fixtures getrennt.

**Soll / Lösung:** Pause als aktueller Default erhalten, Continue/Cancel nur nach expliziter Designfreigabe.

**Status:** Quellbefund / Prüfrisiko – offen; keine neue Reproduktion.

- [ ] Exakte Revision und reproduzierbare Fixture festhalten
- [ ] Ist/Soll und tatsächliche Auswirkung prüfen
- [ ] Kleinsten geeigneten Fix und Consumer-Gate belegen

↳ [NEM · P0 · GPL-01 · GPL-P04b · Zeitabhängige virtuelle Equipment-Aktionen an gemeinsamen Tick-Vertrag anbinden](../tasks/GPL.md#nem-9f077ee5)
GPL-T11/T12; dokumentierte Tick-Termine und unveränderte akzeptierte Regeln.

↳ [NEM · P0 · GPL-06 · GPL-P04d · Bestehende Equipment States auf Item Instances migrieren](../tasks/GPL.md#nem-142b7552)
GPL-T09/T11/T12/T15; bestehende akzeptierte virtuelle Spielregeln bleiben erhalten.

**Quellen:**
- [game/src/weapons/WeaponSimulation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/weapons/WeaponSimulation.cpp)
- [game/src/weapons/WeaponMetrics.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/weapons/WeaponMetrics.cpp)
- [tests/weapon_simulation_tests.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/weapon_simulation_tests.cpp)
- [game/src/net/MatchRules.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchRules.cpp)

---

### ⚠️ GPL-F19 · UI-/Training-/Match-Datenquelle

**P1** **Prüfung offen**

**Ist / Nachweis:** syncRuntimeLoadout baut Effective Summary erneut auf; drawFacilityMatch L482–513 liest lokale weapons_ Registry neben predicted/confirmed State.

**Reproduktion (geplant):** Menu/Training/Match mit absichtlich verschiedenen Definition-Revisions prüfen, Render- und Simulation-Trace vergleichen.

**Soll / Lösung:** Effective Definition Cache, versionierte View Models, configured/effective/simulated trennen.

**Status:** Quellbefund / Prüfrisiko – offen; keine neue Reproduktion.

- [ ] Exakte Revision und reproduzierbare Fixture festhalten
- [ ] Ist/Soll und tatsächliche Auswirkung prüfen
- [ ] Kleinsten geeigneten Fix und Consumer-Gate belegen

↳ [ENG · P1 · GPL-06 · GPL-P07b · Attachment Compatibility und revisionsbasierte Effective Definition kompilieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-194c07da)
GPL-T06/T07/T08; unveränderte Definition wird nicht erneut kompiliert.

↳ [NEM · P1 · GPL-06 · GPL-P07d · Gemeinsame Equipment View Models für Menü, HUD und Presentation bereitstellen](../tasks/GPL.md#nem-a793ab41)
GPL-T08/T25/T26; UI zeigt State/Definition desselben gültigen Profils.

↳ [NEM · P0 · GPL-09 · GPL-P09a · GPL Definition Closure in vorhandenes Match Compatibility Manifest integrieren](../tasks/GPL.md#nem-ae86e681)
GPL-T26; Game-Pin und tatsächliche Gameplay Closure vor Ready kompatibel.

**Quellen:**
- [game/src/weapons/WeaponAttachments.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/weapons/WeaponAttachments.cpp)
- [game/src/GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)
- [game/include/nemisis/weapons/WeaponAttachments.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/weapons/WeaponAttachments.hpp)
- [game/src/net/GameAppMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp)
- [game/src/ui/GameMenu.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/ui/GameMenu.cpp)

---

### 🔗 Weitere kanonische GPL-Befunde im Partnerprojekt

- **GPL-F04** · Novacore · Reload ist nicht vollständig transaktional
- **GPL-F06** · Novacore · Definition ID statt Item Instance
- **GPL-F13** · Novacore · Getrennte Ability- und Action-Regeln
- **GPL-F16** · Novacore · Feedback und Events ohne gemeinsamen Lifecycle
- **GPL-F20** · Novacore · Allgemeine GPL-Authoring-Verträge fehlen

**GPL Keywords:** `gameplay` · `GPL` · `character` · `abilities` · `attributes` · `effects` · `inventory` · `interaction` · `authority` · `studio` · `QA`

---

<a name="kapitel-14"></a>

## 🐛 CORE-F01–F24 · Quellcodebefunde und Prüfrisiken

**Offene Prüfrisiken — keine neu reproduzierten Laufzeitfehler.**

Audit 06.12.2026 · Engine Main `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game Main `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · beide Nemisis-Pins `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Codebasis der unmittelbar vorausgegangenen Fachanalyse; keine neue Implementierung oder Testausführung. Vor Arbeit erneut Revisionen/Consumer prüfen.

> **Triage und Evidenz**
>
> Code-Eigenschaft ist belegbar; Auswirkung, Häufigkeit und echte Performance müssen mit dem jeweiligen Repro nachgewiesen werden. Kein Bug gilt als behoben. P0/P1 aus dem Audit; zusätzliche Verbraucher-Tests sind nicht neue Defektbehauptungen.

- **Befunde im gemeinsamen Register** · 24
- **Für diese Note relevant** · 24
- **P0 in dieser Note** · 13
- **Neu ausgeführte Regressionen** · keine

---

### CORE-F01 · EntityId ohne World Identity

**P0 · Prüfbedarf**

**Ist:** Entity.hpp: uint32 index und generation, packed() = generation<<32 | index. World.cpp isAlive prüft nur Index, alive, generation.

**Auswirkung / Grenze:** Ein Handle einer anderen World kann bei identischer lokaler Identität akzeptiert werden. Bei zwei neuen Worlds ist dies direkt aus dem Code ableitbar. Kein belegter aktueller Multi-World-Laufzeitfehler.

**Reproduktion:** World A und B erstellen je ihre erste Entity (0/1). A-Handle bei B an isAlive/get/add/destroy übergeben; Ziel nach künftigem EntityRef-Contract: Ablehnung.

**Lösung / Soll:** Kompakte Local ID intern, WorldId/Epoch+EntityId als externe EntityRef; alle Cross-World-Grenzen prüfen. RigidBodyHandle ist vorhandene Referenz.

**Regression:** CORE-T02/T33.

**Quellen:**
- [`engine/include/novacore/ecs/Entity.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/ecs/Entity.hpp)
- [`engine/src/ecs/World.cpp#L8-L56`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/ecs/World.cpp#L8-L56)
- [`engine/include/novacore/physics/RigidBodyWorld.hpp#L18-L25`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/physics/RigidBodyWorld.hpp#L18-L25)

↳ [ENG · P0 · CORE-01 · CORE-P02a · World-übergreifende Entity-Referenzen und World Epoch absichern](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-a709d97f)
CORE-F01 · Kompakte Local ID intern, WorldId/Epoch+EntityId als externe EntityRef; alle Cross-World-Grenzen prüfen. RigidBodyHandle ist vorhandene Referenz. Abnahme: CORE-T02/T33.

---

### CORE-F02 · Generation Wrap und Slot Capacity

**P1 · Prüfbedarf**

**Ist:** World.cpp erhöht generation ohne Wrap-Policy; create castet slots_.size() zu uint32.

**Auswirkung / Grenze:** Bei extremem Churn kann ein alter Handle wieder gültig werden; Index-Sentinel darf nicht als lebendiger Slot entstehen. Produktionsrisiko, nicht beobachteter Normalbetriebsausfall.

**Reproduktion:** Test-Generation künstlich klein injizieren; Wrap, reuse und max index simulieren; stale handle und aliveCount prüfen.

**Lösung / Soll:** Generation 0 reservieren, Kapazitätsprüfung, Slot Retirement/World Epoch statt unkontrolliertem Wrap.

**Regression:** CORE-T01/T03/T07.

**Quellen:**
- [`engine/include/novacore/ecs/Entity.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/ecs/Entity.hpp)
- [`engine/src/ecs/World.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/ecs/World.cpp)

↳ [ENG · P0 · CORE-01 · CORE-P02b · Entity Generation Wrap, Slot-Kapazität und Retirement definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-acc3677a)
CORE-F02 · Generation 0 reservieren, Kapazitätsprüfung, Slot Retirement/World Epoch statt unkontrolliertem Wrap. Abnahme: CORE-T01/T03/T07.

---

### CORE-F03 · Lesender Zugriff legt Store an

**P0 · Prüfbedarf**

**Ist:** World.hpp: mutable getComponent und removeComponent nutzen store<T>(), das fehlende Stores erstellt. const getComponent nutzt storeIfExists.

**Auswirkung / Grenze:** Read-only Phase kann Registry allokieren/mutieren; fehlender Store ist nicht dasselbe wie registrierter leerer Store.

**Reproduktion:** In leerer World unbekannten Component-Typ per mutable get/remove abfragen; Store-/Allocation Count vor/nach vergleichen; const Vergleich.

**Lösung / Soll:** findStore und ensureStore trennen, Alive/World-Validation und explizite Registrierung vor parallelen Phasen.

**Regression:** CORE-T04/T05.

**Quellen:**
- [`engine/include/novacore/ecs/World.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/ecs/World.hpp)

↳ [ENG · P0 · CORE-01 · CORE-P02c · Nicht mutierende Component Reads und Store-Registrierung trennen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-9b6966c2)
CORE-F03 · findStore und ensureStore trennen, Alive/World-Validation und explizite Registrierung vor parallelen Phasen. Abnahme: CORE-T04/T05.

---

### CORE-F04 · Hash Map statt dichter Component-Iteration

**P1 · Prüfbedarf**

**Ist:** stores_ unordered_map<type_index,unique_ptr<IComponentStore>>; je Store unordered_map<packedId,T>.

**Auswirkung / Grenze:** Potenzielle Indirektion/Cache-Kosten bei vielen Entities. Der tatsächliche lokale Game-Consumer ist klein; kein gemessener aktueller FPS-Engpass.

**Reproduktion:** Hash-Map-Referenz mit denselben Daten, Operationen und Seeds wie EnTT/Flecs; Random Lookup getrennt von Dense/Multi-Query und Churn.

**Lösung / Soll:** Backend nach Messung auswählen; kompakte Pools, Hot/Cold-Daten und stable/pinned Storage Policy bei Bedarf.

**Regression:** CORE-T07/T08/T09.

**Quellen:**
- [`engine/include/novacore/ecs/World.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/ecs/World.hpp)
- [`game/src/player/PlayerSpawn.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSpawn.cpp)

↳ [ENG · P1 · CORE-02 · CORE-P05a · Hash Map, EnTT und Flecs unter identischem ECS-Workload vergleichen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-9528e75b)
CORE-F04 · Backend nach Messung auswählen; kompakte Pools, Hot/Cold-Daten und stable/pinned Storage Policy bei Bedarf. Abnahme: CORE-T07/T08/T09.

---

### CORE-F05 · Destroy iteriert alle registrierten Stores

**P1 · Prüfbedarf**

**Ist:** World.cpp destroyEntity loops alle stores_, nicht nur vorhandene Components der Entity.

**Auswirkung / Grenze:** Kosten steigen mit registrierten Typen auch bei sparse Entity; Free-list-/Component-Lifetime müssen bei Fehlerpfaden konsistent bleiben.

**Reproduktion:** Entity mit vier Components bei 4/16/64/128 bzw. 200 registrierten Typen zerstören; stores visited, latency, destructor count messen.

**Lösung / Soll:** Component Membership/Signatur bzw. Archetype-Location aus gewähltem Backend nutzen, targeted destroy; idempotente Remove/Destroy.

**Regression:** CORE-T01/T07/T08.

**Quellen:**
- [`engine/src/ecs/World.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/ecs/World.cpp)
- [`engine/include/novacore/ecs/World.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/ecs/World.hpp)

↳ [ENG · P0 · CORE-01 · CORE-P02b · Entity Generation Wrap, Slot-Kapazität und Retirement definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-acc3677a)
CORE-F05 · Component Membership/Signatur bzw. Archetype-Location aus gewähltem Backend nutzen, targeted destroy; idempotente Remove/Destroy. Abnahme: CORE-T01/T07/T08.

---

### CORE-F06 · Teilweise Entity-Erstellung möglich

**P0 · Prüfbedarf**

**Ist:** PlayerSpawn erzeugt eine Entity, fügt nacheinander zehn Components hinzu; kein eigener Rollback. addComponent kann Store/Value allokieren.

**Auswirkung / Grenze:** Failure während Konstruktion kann Teil-Entity zurücklassen; nachgelagerte Consumer erwarten vollständige State-Sets.

**Reproduktion:** Fault Injection an jedem addComponent-Schritt; aliveCount, Component-Dtors und published entity refs prüfen.

**Lösung / Soll:** EntityBuilder/Transaction mit unveröffentlichtem Kandidat, required components, full rollback. Gameplay/Physics registration über gemeinsame Commit-Ports.

**Regression:** CORE-T06/T07/T10.

**Quellen:**
- [`game/src/player/PlayerSpawn.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSpawn.cpp)
- [`engine/include/novacore/ecs/World.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/ecs/World.hpp)

↳ [ENG · P0 · CORE-01 · CORE-P02d · Transaktionalen Entity Builder und Component-Lifetime-Contract entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-d22f47f0)
CORE-F06 · EntityBuilder/Transaction mit unveröffentlichtem Kandidat, required components, full rollback. Gameplay/Physics registration über gemeinsame Commit-Ports. Abnahme: CORE-T06/T07/T10.

---

### CORE-F07 · Keine allgemeine Query-/Structural-Change-API

**P1 · Prüfbedarf**

**Ist:** World public API nur Create/Destroy/Alive und Einzelkomponenten. Keine Views, system registration oder deferred commands im untersuchten ECS.

**Auswirkung / Grenze:** Große Worlds müssten eigene Listen/Iteration pflegen; bei dichtem Storage können direkte Mutationen Iteratoren invalidieren.

**Reproduktion:** Synthetische mixed component fixture; include/exclude, missing pool, add/remove während iteration und concurrent command buffers testen.

**Lösung / Soll:** Typisierte Read/Write Queries, Change Tracking, deferred entity tokens und Structural Commit.

**Regression:** CORE-T08/T09/T10/T11.

**Quellen:**
- [`engine/include/novacore/ecs/World.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/ecs/World.hpp)

↳ [ENG · P1 · CORE-03 · CORE-P05c · Typisierte ECS Queries, Read-/Write-Views und Filter implementieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-c5d59d76)
CORE-F07 · Typisierte Read/Write Queries, Change Tracking, deferred entity tokens und Structural Commit. Abnahme: CORE-T08/T09/T10/T11.

---

### CORE-F08 · Kein sicherer paralleler ECS-Zugriffsvertrag

**P0 · Prüfbedarf**

**Ist:** Raw component pointer und lazy Store creation; kein Lock/Read-/Write-Scope/structural barrier in World API.

**Auswirkung / Grenze:** Unkoordinierte parallele Aufrufe können Datenrennen, invalidation oder nichtdeterministische Mutationen verursachen. Nicht als vorhandenes Race im seriellen Game behaupten.

**Reproduktion:** Künftigen Read/Write-Graph mit absichtlich kollidierenden accesses validieren; CPU TSan, parallel disjoint batches und forbidden structural mutation.

**Lösung / Soll:** System access descriptors, immutable read snapshots, single writer oder nachgewiesen disjunkte Writes, bounded structural commands und deterministischer Commit.

**Regression:** CORE-T11/T18/T34.

**Quellen:**
- [`engine/include/novacore/ecs/World.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/ecs/World.hpp)
- [`game/src/net/MatchSimulation.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchSimulation.cpp)

↳ [ENG · P1 · CORE-06 · CORE-P06d · System Registry und typisierte Component-/Resource-Access-Descriptors entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-fe0f3a8f)
CORE-F08 · System access descriptors, immutable read snapshots, single writer oder nachgewiesen disjunkte Writes, bounded structural commands und deterministischer Commit. Abnahme: CORE-T11/T18/T34.

---

### CORE-F09 · Nonfinite Fixed-Step-Werte

**P0 · Prüfbedarf**

**Ist:** FixedStep.cpp/Application.cpp prüfen tickHz<=0. NaN passiert Vergleich; positive Inf ergibt dt=0, shouldStep/consumeStep können ohne Fortschritt bleiben.

**Auswirkung / Grenze:** Ungültiger Konfigurationswert kann Tick-Fortschritt blockieren oder Endlositeration auslösen.

**Reproduktion:** Mit FakeClock und timeout-sicherem Test NaN/Inf/0/extreme rates, maxFrameSeconds und delta testen; keine ungebremste Schleife starten.

**Lösung / Soll:** Finite/positive/upper-bound validation, expliziter Fehler oder dokumentierter Default, Step/alpha invariant.

**Regression:** CORE-T14/T15.

**Quellen:**
- [`engine/src/core/FixedStep.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/core/FixedStep.cpp)
- [`engine/src/core/Application.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/core/Application.cpp)

↳ [ENG · P0 · CORE-01 · CORE-P04a · Fixed-Step-Konfiguration und Clock-Eingaben endlich und begrenzt validieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-a4d78ba3)
CORE-F09 · Finite/positive/upper-bound validation, expliziter Fehler oder dokumentierter Default, Step/alpha invariant. Abnahme: CORE-T14/T15.

---

### CORE-F10 · Catch-up-Arbeitsbudget und Dropped Time fehlen

**P0 · Prüfbedarf**

**Ist:** Application clamp delta auf 0,25 s; innerer while(shouldStep()) ohne explizites Work-/Step-Limit. Nominal 15 steps @60 Hz oder 32 @128 Hz bei leerem Accumulator, Restzeit/Rundung beachten.

**Auswirkung / Grenze:** Stall-Recovery kann langen Frame erzeugen; verworfene Zeit nicht gesondert sichtbar. Client/Server dürfen Zeit nicht gleich behandeln.

**Reproduktion:** 100/250/400-ms fake-clock hitch und variierende Tickkosten; accepted/dropped time, debt, executed steps und frame latency erfassen.

**Lösung / Soll:** Gemeinsame Time Contracts; MOV-08 PrePoll/Catch-up und SRV-02 Deadline/Overload bleiben kanonisch. Stop zwischen Ticks und explicit recovery.

**Regression:** CORE-T14/T15/T16.

**Quellen:**
- [`engine/src/core/Application.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/core/Application.cpp)
- [`engine/src/core/FixedStep.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/core/FixedStep.cpp)
- [`game/src/GameApp.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)

↳ [ENG · P0 · CORE-01 · CORE-P04a · Fixed-Step-Konfiguration und Clock-Eingaben endlich und begrenzt validieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-a4d78ba3)
CORE-F10 · Gemeinsame Time Contracts; MOV-08 PrePoll/Catch-up und SRV-02 Deadline/Overload bleiben kanonisch. Stop zwischen Ticks und explicit recovery. Abnahme: CORE-T14/T15/T16.

---

### CORE-F11 · Pre-Simulation Input Poll fehlt im heutigen Client Loop

**P0 · Prüfbedarf**

**Ist:** Application führt fixed callbacks vor onFrame aus; Nemisis onFrame pollt Input. Bereits MOV-F01/MOV-08 erfasst.

**Auswirkung / Grenze:** Bei 0/multi Tick Frames können input age und Edge-Zuordnung abweichen; keine neue gemessene Input-Latenz.

**Reproduktion:** Timestamped Event Trace mit Null-/Multi-Tick Frame, hitch, focus changes und input edge replay.

**Lösung / Soll:** MOV-P02c bestehende Task als Owner behalten; CORE Tick/PresentationContext und sichere Phase bereitstellen.

**Regression:** CORE-T15 (plus MOV-Tests).

**Quellen:**
- [`engine/src/core/Application.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/core/Application.cpp)
- [`game/src/GameApp.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)

↳ [ENG · P0 · CORE-07 · CORE-P04b · Tick-/Presentation-Kontexte und Client-Phasen kompatibel trennen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-9a59dc87)
CORE-F11 · MOV-P02c bestehende Task als Owner behalten; CORE Tick/PresentationContext und sichere Phase bereitstellen. Abnahme: CORE-T15 (plus MOV-Tests).

---

### CORE-F12 · Stop State ist gewöhnlicher bool

**P0 · Prüfbedarf**

**Ist:** Application::requestStop setzt stopRequested_; äußere loop condition prüft Wert, kein inner tick stop check.

**Auswirkung / Grenze:** Cross-thread Stop ohne Synchronisierung wäre data race; bei Single-thread-Aufrufen unproblematisch.

**Reproduktion:** Stop aus Worker simulieren; stop zwischen Fixed Ticks und während startup/commit; TSan geeigneter CPU-Build.

**Lösung / Soll:** StopToken/atomic state, eindeutige Run/Reset-Semantik und safe tick boundaries; SRV signal/drain als Consumer.

**Regression:** CORE-T16/T20.

**Quellen:**
- [`engine/include/novacore/core/Application.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/core/Application.hpp)
- [`engine/src/core/Application.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/core/Application.cpp)

↳ [ENG · P0 · CORE-07 · CORE-P04c · Threadsicheren Application Stop und exception-safe Lifecycle sicherstellen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-0f5666b1)
CORE-F12 · StopToken/atomic state, eindeutige Run/Reset-Semantik und safe tick boundaries; SRV signal/drain als Consumer. Abnahme: CORE-T16/T20.

---

### CORE-F13 · Callback-Exception umgeht normalen Shutdown

**P0 · Prüfbedarf**

**Ist:** Application::run ruft onShutdown nur am normalen Ende; GameApp destructor stopAssetImport; jthread bewusst letztes Member.

**Auswirkung / Grenze:** Explizite Cleanup-Callbacks können ausbleiben, RAII kann trotzdem bereinigen. Kein pauschaler Leak-Claim.

**Reproduktion:** onStartup/onFixedTick/onFrame/onShutdown gezielt scheitern lassen; welche Services initialisiert, gestoppt und freigegeben wurden erfassen.

**Lösung / Soll:** Exception-safe Lifecycle mit Teilerfolgsjournal, original error erhalten, inverse Service Dependencies; Worker vor Resource Release.

**Regression:** CORE-T17/T20.

**Quellen:**
- [`engine/src/core/Application.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/core/Application.cpp)
- [`game/src/GameApp.cpp#L162-L174`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp#L162-L174)
- [`game/include/nemisis/GameApp.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/GameApp.hpp)

↳ [ENG · P0 · CORE-07 · CORE-P04c · Threadsicheren Application Stop und exception-safe Lifecycle sicherstellen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-0f5666b1)
CORE-F13 · Exception-safe Lifecycle mit Teilerfolgsjournal, original error erhalten, inverse Service Dependencies; Worker vor Resource Release. Abnahme: CORE-T17/T20.

---

### CORE-F14 · Unvollständig validierter File Read

**P0 · Prüfbedarf**

**Ist:** readTextFile seekg/tellg/resize/read ohne Status-/Größenlimit nach open. Negative tellg cast zu size_t; Short Read kann TextFile ergeben.

**Auswirkung / Grenze:** Übermäßige Allocation oder unvollständiges Dokument; kein neuer exploit-/crash-Nachweis.

**Reproduktion:** Injizierter seek/tell/read failure, file shrink, nonregular/oversize file und short read; output unchanged/typed error.

**Lösung / Soll:** Bounded Reader mit checked size, vollständigem Status/gcount, capacity und Error Contract; AST-P02a/VFS konsumieren allgemeine IO.

**Regression:** CORE-T28/T21.

**Quellen:**
- [`engine/src/io/FileSystem.cpp#L17-L32`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/io/FileSystem.cpp#L17-L32)
- [`engine/include/novacore/io/FileSystem.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/io/FileSystem.hpp)

↳ [ENG · P0 · CORE-01 · CORE-P03a · Allgemeines readTextFile gegen Seek-/Größen-/Short-Read-Fehler härten](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-984fca49)
CORE-F14 · Bounded Reader mit checked size, vollständigem Status/gcount, capacity und Error Contract; AST-P02a/VFS konsumieren allgemeine IO. Abnahme: CORE-T28/T21.

---

### CORE-F15 · JSON-Grammatik, Unicode und Nesting Limits

**P0 · Prüfbedarf**

**Ist:** parseNumber liest optional minus/dot/exponent ohne vollständige Ziffernregeln; parseString kein \u-Escape, raw control chars nicht ausdrücklich abgelehnt; recursive parse ohne depth bound.

**Auswirkung / Grenze:** Syntaxfehler können akzeptiert, gültiges Unicode abgelehnt und tiefe Eingaben zu hohem Aufwand führen.

**Reproduktion:** 01, 1., 1e, -, raw controls, Unicode surrogate pair, deep object/array, bad UTF8, duplicate key und byte limits testen.

**Lösung / Soll:** Strikter bounded Parser mit vollständigen Typen, grammar/UTF-8/depth validation; WorldJson als stärkere Referenz bewahren.

**Regression:** CORE-T23/T24/T26.

**Quellen:**
- [`engine/src/core/ConfigDocument.cpp#L14-L213`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/core/ConfigDocument.cpp#L14-L213)
- [`engine/src/world/WorldJson.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/world/WorldJson.cpp)

↳ [ENG · P0 · CORE-01 · CORE-P03b · JSON-Grammatik, Unicode, Limits und numerische Konvertierung absichern](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-5335fc4a)
CORE-F15 · Strikter bounded Parser mit vollständigen Typen, grammar/UTF-8/depth validation; WorldJson als stärkere Referenz bewahren. Abnahme: CORE-T23/T24/T26.

---

### CORE-F16 · Flache Config String Map verliert Typen und Pfade

**P0 · Prüfbedarf**

**Ist:** ConfigDocument set insert_or_assign. Dotted key und nested object können gleichen Pfad erzeugen; true/string true, null/string null und number/string number werden gleich gespeichert; leere Container verschwinden.

**Auswirkung / Grenze:** Fehlerhafte Schema-/Asset-Interpretation; doppelte Keys überschreiben.

**Reproduktion:** {"movement.speed":1,"movement":{"speed":2}} sowie leere arrays/objects, duplicate keys und primitive/string Varianten gegeneinander prüfen.

**Lösung / Soll:** Typed DOM und segmentierte Pfadidentität; ambiguity im Legacy Adapter ablehnen; Candidate erst vollständig publizieren.

**Regression:** CORE-T25/T23/T24.

**Quellen:**
- [`engine/src/core/ConfigDocument.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/core/ConfigDocument.cpp)
- [`engine/include/novacore/core/ConfigDocument.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/core/ConfigDocument.hpp)
- [`engine/src/assets/import/gltf/GltfReadUtils.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/assets/import/gltf/GltfReadUtils.hpp)

↳ [ENG · P0 · CORE-08 · CORE-P03c · Typisierte Config Documents mit kollisionsfreier Legacy-Path-Fassade entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-f11a56a6)
CORE-F16 · Typed DOM und segmentierte Pfadidentität; ambiguity im Legacy Adapter ablehnen; Candidate erst vollständig publizieren. Abnahme: CORE-T25/T23/T24.

---

### CORE-F17 · Numerische Config-Konvertierung akzeptiert Teilverbrauch

**P0 · Prüfbedarf**

**Ist:** numberValue strtod prüft nur end==begin; kein full consumption, errno/range/finite check. intValue nutzt bereits from_chars full parse.

**Auswirkung / Grenze:** String 12abc kann 12 liefern; große Exponenten oder nicht endliche Werte können weitergegeben werden, sofern Consumer sie nicht abfangen.

**Reproduktion:** Malformed numeric tokens, quoted 12abc, overflow exponent, locale variants und NaN/Inf in ConfigDocument.set testen.

**Lösung / Soll:** Typ- und domain-strikte, locale-unabhängige numerische Konvertierung mit complete-consumption und finite checks. GPL/AST/MOV validieren fachliche Domänen.

**Regression:** CORE-T23/T27.

**Quellen:**
- [`engine/src/core/ConfigDocument.cpp#L265-L373`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/core/ConfigDocument.cpp#L265-L373)

↳ [ENG · P0 · CORE-01 · CORE-P03b · JSON-Grammatik, Unicode, Limits und numerische Konvertierung absichern](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-5335fc4a)
CORE-F17 · Typ- und domain-strikte, locale-unabhängige numerische Konvertierung mit complete-consumption und finite checks. GPL/AST/MOV validieren fachliche Domänen. Abnahme: CORE-T23/T27.

---

### CORE-F18 · Last Known Good bei Reload nicht zuverlässig abrufbar

**P1 · Prüfbedarf**

**Ist:** ConfigRegistry reload setzt loaded=false bei read/parse failure, find liefert dann nullptr; altes document kann intern verbleiben. watchJson ersetzt Entry beim Rewatch.

**Auswirkung / Grenze:** Neue fehlerhafte Datei kann vorherige gültige Konfiguration für Consumer unsichtbar machen; kein belegter aktueller Runtime-Ausfall.

**Reproduktion:** Valid revision A laden, invalid B schreiben/poll, active lookup und error prüfen; missing file/recovery/re-register testen.

**Lösung / Soll:** Active vs Candidate revision + ErrorStatus, schema validation vor safe boundary publication; immutable leases, Match Profile frozen.

**Regression:** CORE-T30/T19.

**Quellen:**
- [`engine/src/core/ConfigRegistry.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/core/ConfigRegistry.cpp)
- [`game/src/GameApp.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)

↳ [ENG · P0 · CORE-08 · CORE-P03e · ConfigRegistry Last Known Good und transaktionale Publication einführen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-98b3b884)
CORE-F18 · Active vs Candidate revision + ErrorStatus, schema validation vor safe boundary publication; immutable leases, Match Profile frozen. Abnahme: CORE-T30/T19.

---

### CORE-F19 · File Watcher begrenzte Identität und Subscription Ownership

**P1 · Prüfbedarf**

**Ist:** lexically_normal path, exists/size/mtime. pollReloadsIfDue 250 ms. unwatch eines Namens entfernt shared path, rewatch kann alten Pfad weiter tracken.

**Auswirkung / Grenze:** Gleich große Änderungen bei gleichem timestamp können fehlen; mehrere Nutzer eines Pfads können sich gegenseitig unwatchen.

**Reproduktion:** Zwei Config-Namen auf gleichen Pfad, unwatch einen, ändern und poll; rewatch anderem Pfad, atomic rename, missing/permission/same-size mtime.

**Lösung / Soll:** Refcount/Subscription tokens, VFS identity, typed errors, budgeted scan und targeted content hash/debounce; nicht jede Datei pro Frame lesen.

**Regression:** CORE-T29/T28/T30.

**Quellen:**
- [`engine/src/io/FileSystem.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/io/FileSystem.cpp)
- [`engine/src/core/ConfigRegistry.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/core/ConfigRegistry.cpp)

↳ [ENG · P1 · CORE-08 · CORE-P03d · File Change Tracker mit Subscription Ownership und bounded Polling härten](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-26824f5a)
CORE-F19 · Refcount/Subscription tokens, VFS identity, typed errors, budgeted scan und targeted content hash/debounce; nicht jede Datei pro Frame lesen. Abnahme: CORE-T29/T28/T30.

---

### CORE-F20 · Spezialisierte Worker ohne gemeinsamen Scheduler

**P1 · Prüfbedarf**

**Ist:** Nemisis jthread asset worker, sky std::async, capture writer, Jolt SingleThreaded. Import besitzt release/acquire+join, CPU-only und StopToken; capture bounded backpressure.

**Auswirkung / Grenze:** Unkoordinierte CPU-Budgets/Shutdown bei künftigen Pools; nicht behaupten, existierende Worker seien generell unsicher.

**Reproduktion:** Baseline Thread Count, queue wait, critical path, stale results, cancellation und slow IO; repräsentativer job pilot.

**Lösung / Soll:** enkiTS/Taskflow vergleichen, CPU/IO/thread-affine Lanes; AST/RND/ANM/NET Consumer, Jolt erst nach sicherer PHY capture.

**Regression:** CORE-T18/T19/T20/T34.

**Quellen:**
- [`game/src/GameApp.cpp#L1915-L2021`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp#L1915-L2021)
- [`engine/src/render/VulkanMaterialTextures.cpp#L462-L509`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/render/VulkanMaterialTextures.cpp#L462-L509)
- [`engine/src/render/VulkanFrameCapture.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/render/VulkanFrameCapture.hpp)
- [`engine/src/physics/RigidBodyWorld.cpp#L267-L332`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/physics/RigidBodyWorld.cpp#L267-L332)

↳ [ENG · P1 · CORE-05 · CORE-P08a · Gemeinsame Job-Fassade und enkiTS-/Taskflow-Pilot benchmarken](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-1832aa39)
CORE-F20 · enkiTS/Taskflow vergleichen, CPU/IO/thread-affine Lanes; AST/RND/ANM/NET Consumer, Jolt erst nach sicherer PHY capture. Abnahme: CORE-T18/T19/T20/T34.

---

### CORE-F21 · Keine gemeinsame CPU Memory Telemetry

**P1 · Prüfbedarf**

**Ist:** Core STL-Container, kein gemeinsames PMR/CPU-Domain-System gefunden. Jolt 8 MiB + malloc fallback; VMA optionaler staging adapter.

**Auswirkung / Grenze:** Fehlende gemeinsame Budgets, schwierige Peak-/Allocation-/Lifetime-Zuordnung bei paralleler Last. Nicht mit GPU VRAM gleichsetzen.

**Reproduktion:** Instrumentierte allocate/deallocate/peak und pressure fixtures bei ECS, physics scratch, pose, network/history, reset und shutdown.

**Lösung / Soll:** std::pmr tracking/bounded upstream, arenas/pools/worker scratch, explicit fallback and reset; mimalloc nur als gemessener Kandidat.

**Regression:** CORE-T21/T22/T07.

**Quellen:**
- [`engine/src/physics/RigidBodyWorld.cpp#L574-L610`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/physics/RigidBodyWorld.cpp#L574-L610)
- [`cmake/VmaStaging.cmake`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/cmake/VmaStaging.cmake)
- [`engine/include/novacore/ecs/World.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/ecs/World.hpp)

↳ [ENG · P1 · CORE-04 · CORE-P07b · CPU Memory Domains und Tracking Resource als gemeinsame Basis etablieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-68e98823)
CORE-F21 · std::pmr tracking/bounded upstream, arenas/pools/worker scratch, explicit fallback and reset; mimalloc nur als gemessener Kandidat. Abnahme: CORE-T21/T22/T07.

---

### CORE-F22 · type_index ist keine persistente Component Identity

**P1 · Prüfbedarf**

**Ist:** World stores keyed std::type_index(typeid(T)); keine stabile versionierte Field/Type Registry im Core.

**Auswirkung / Grenze:** Runtime identity nicht geeignet für Prefab/Scene/Replay/Wire/Inspector über Builds.

**Reproduktion:** Zwei schema revisions, stable field IDs, unknown/duplicate type und forbidden property write in preview testen.

**Lösung / Soll:** ComponentDescriptor, stable schema IDs, typed PropertyMetadata, getrennte Serialization Profiles und NET explicit schema mappings.

**Regression:** CORE-T31/T32.

**Quellen:**
- [`engine/include/novacore/ecs/World.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/ecs/World.hpp)
- [`engine/src/world/WorldJson.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/world/WorldJson.cpp)
- [`engine/src/net/SnapshotReplication.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/net/SnapshotReplication.cpp)

↳ [ENG · P1 · CORE-08 · CORE-P09a · Stabile Component Schema IDs und Property Reflection Registry entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-52df5ff5)
CORE-F22 · ComponentDescriptor, stable schema IDs, typed PropertyMetadata, getrennte Serialization Profiles und NET explicit schema mappings. Abnahme: CORE-T31/T32.

---

### CORE-F23 · Synchroner globaler Logger

**P1 · Prüfbedarf**

**Ist:** Logger Singleton, mutex + std::cout. Thread-safe im Loggerpfad, aber blockierende Ausgabe. Nemisis eigene RAII phase timers.

**Auswirkung / Grenze:** Slow Sink kann wichtige Worker/Ticks blockieren; Trace-Volumen und Memory Pressure nicht zentral budgetiert.

**Reproduktion:** Langsamen Sink injizieren, concurrent logs, full queue, error/flush/shutdown; Tick work und wait getrennt messen.

**Lösung / Soll:** Structured bounded log/trace, per-worker metrics, sampling, explicit critical error channel; SRV Exporter konsumiert Core.

**Regression:** CORE-T20/T21/T17.

**Quellen:**
- [`engine/src/core/Log.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/core/Log.cpp)
- [`game/include/nemisis/GameApp.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/GameApp.hpp)
- [`engine/include/novacore/render/Renderer.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/render/Renderer.hpp)

↳ [ENG · P1 · CORE-10 · CORE-P10b · Gemeinsame Trace-/Metrics-API und CPU Critical Path messen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-1fb8628e)
CORE-F23 · Structured bounded log/trace, per-worker metrics, sampling, explicit critical error channel; SRV Exporter konsumiert Core. Abnahme: CORE-T20/T21/T17.

---

### CORE-F24 · Source-Modularität ohne separate Core/ECS Targets

**P1 · Prüfbedarf**

**Ist:** CMakeLists registriert Subsysteme via target_sources auf novacore_engine STATIC; öffentliche Novacore::Engine-Fassade. SDL/Vulkan optional.

**Auswirkung / Grenze:** Dependency-Grenzen nicht vollständig erzwungen; kein direkter Schluss auf Größe oder RAM des gelinkten Binary.

**Reproduktion:** Headless minimal Core/ECS und installed SDK consumer, Include/Link graph, actual binary dependencies und native consumers prüfen.

**Lösung / Soll:** Kompatible Core/ECS Targets und private Backend-Adapter; SRV-05 Server-only Target-Gate und später Build/Platform wiederverwenden.

**Regression:** CORE-T07/T09/T31 + G6.

**Quellen:**
- [`CMakeLists.txt#L56-L95`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/CMakeLists.txt#L56-L95)
- [`engine/src/core/CMakeLists.txt`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/core/CMakeLists.txt)
- [`engine/src/ecs/CMakeLists.txt`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/ecs/CMakeLists.txt)

↳ [ENG · P1 · CORE-09 · CORE-P10a · Core-/ECS-Buildgrenzen und öffentliche Backend-Fassade vorbereiten](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-6a0def20)
CORE-F24 · Kompatible Core/ECS Targets und private Backend-Adapter; SRV-05 Server-only Target-Gate und später Build/Platform wiederverwenden. Abnahme: CORE-T07/T09/T31 + G6.

**Kanonisches Register:** [02 · NovaCore Engine | Bugs & Regressionen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/reference/Befunde.md) · [02 · NovaCore Engine | QA, Benchmarks & Contracts](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/reference/Abnahme.md)

**CORE Keywords:** `CORE` · `invariants` · `race` · `IO` · `Config` · `Lifetime` · `triage`

---

**🏷️ Keywords:** `Nemisis` · `bugs` · `qa`

---

<a name="kapitel-15"></a>

## 🐛 WLD · Risikoregister und konkrete Prüfstellen

**Offene Prüfrisiken** · Quellcode-Eigenschaften belegt, abgeleitete Laufzeiteffekte nicht als reproduziert ausgeben. Audit 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game/UI-Consumer-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Vor Umsetzung erneut abgleichen.

- **WLD-Befunde im gemeinsamen Register** · 24
- **Primär in diesem Projekt** · 8

### WLD-F02 · Authored Mesh Collision Consumer fehlt

**P0 · Prüfbedarf**

**Beobachtung:** AuthoredWorld.cpp importiert WorldMeshInstance als Deko und fügt keinen Collider ein. Engine/Pinned AuthoredCollision-Helper unterstützt explizite lokale Boxproxies; Main besitzt collision-box Tag + optional override.

**Auswirkung / Risiko:** Neue Collision-Flags allein bewirken im aktuellen Game keine korrekte Physics World. Automatische Gesamt-AABB kann Öffnungen füllen.

**Reproduktion (offen):** Ein Mesh mit None, Box, Compound (Türrahmen) und unsupported pitch/roll in exaktem Candidate SDK/Consumer cooken, KCC und Query abfragen.

**Lösung und Abnahme:** Vorhandene AST-05/PHY-10/#128 Tasks benutzen; explizite Proxy-Metadaten, IDs/Transforms/Surface, none/inherit/override kontrolliert. WLD-T10/11/12/34 (siehe QA).

**Quellen:** [`game/src/world/AuthoredWorld.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/world/AuthoredWorld.cpp) · [`engine/include/novacore/physics/AuthoredCollision.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/physics/AuthoredCollision.hpp) · [`engine/include/novacore/assets/StaticWorldMesh.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/assets/StaticWorldMesh.hpp)

- [ ] Repro/Oracle und genaue Revision sichern
- [ ] Minimalen Fix bzw. Vertragsentscheidung prüfen
- [ ] Regression und Consumer-Gate belegen

↳ [NEM · P0 · WLD-01 · WLD-P02c · World-Schema-4-Consumer-Gate am tatsächlichen Game-/Studio-Pin durchführen](../tasks/WLD.md#nem-743e66c1)
WLD-F02: World-Schema-4-Consumer-Gate am tatsächlichen Game-/Studio-Pin durchführen. WLD-T01/T02/T10/T12/T34; aktuelle v3-Policy bleibt bis zur freigegebenen v4-Adoption erhalten.

↳ [NEM · P0 · WLD-01 · WLD-P02d · Lokalen Playtest als abgestufte World-Validation organisieren](../tasks/WLD.md#nem-5194d91a)
WLD-F02: Lokalen Playtest als abgestufte World-Validation organisieren. WLD-T03/T13/T14/T15/T32; alte Positiv-/Negativtests erhalten; Output bei Fehler unverändert.

### WLD-F03 · Strukturvalidierung ist keine Playability

**P0 · Prüfbedarf**

**Beobachtung:** WorldDocument strukturell; AuthoredWorld maximal 4096 Objekte, genau ein spawn, separate Boxen; AssetReference bekannt aber unsupported, andere Marker abgelehnt; conservative support/clearance und KCC resolve.

**Auswirkung / Risiko:** Ein speicherbares Dokument kann später nicht spielbar sein; seam support möglicherweise zu konservativ.

**Reproduktion (offen):** Missing/duplicate/floating spawn, spawn über zwei Bodenplatten, unknown marker/reference, fehlendes Asset und gültige Mesh-World prüfen.

**Lösung und Abnahme:** Getrennte validation statuses/profiles und tatsächliche PHY-KCC Queries; Legacy Ein-Spawn-Regel bis zur ausdrücklichen Migration erhalten. WLD-T13/14/32 (siehe QA).

**Quellen:** [`game/src/world/AuthoredWorld.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/world/AuthoredWorld.cpp) · [`engine/src/world/WorldDocument.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/world/WorldDocument.cpp) · [`tests/world/authored_world_tests.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/world/authored_world_tests.cpp)

- [ ] Repro/Oracle und genaue Revision sichern
- [ ] Minimalen Fix bzw. Vertragsentscheidung prüfen
- [ ] Regression und Consumer-Gate belegen

↳ [NEM · P0 · WLD-01 · WLD-P02d · Lokalen Playtest als abgestufte World-Validation organisieren](../tasks/WLD.md#nem-5194d91a)
WLD-F03: Lokalen Playtest als abgestufte World-Validation organisieren. WLD-T03/T13/T14/T15/T32; alte Positiv-/Negativtests erhalten; Output bei Fehler unverändert.

↳ [ENG · P1 · WLD-02 · WLD-P04c · World-Settings und per-Consumer Validation Profiles kompilieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/WLD.md#eng-8aec5e1e)
WLD-F03: World-Settings und per-Consumer Validation Profiles kompilieren. WLD-T02/T03/T13/T15/T32/T33; eindeutige Status statt Saved=Playable.

↳ [ENG · P1 · WLD-09 · WLD-P09c · Authored Spawn-/Traversal-Profile und Clearance-Reports bereitstellen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/WLD.md#eng-a094bcf2)
WLD-F03: Authored Spawn-/Traversal-Profile und Clearance-Reports bereitstellen. WLD-T13/T14/T32/T33; keine unabhängige Editor-KCC-Simulation.

### WLD-F07 · Native IDs aus Record-Reihenfolge

**P1 · Prüfbedarf**

**Beobachtung:** Nysa projection model/light/prop IDs anhand Zähler; Promotion ändert ID in studio.<id>, fixed objects geschützt.

**Auswirkung / Risiko:** Delete/Reorder/Promotion kann nachfolgende IDs verschieben und Referenzen zukünftiger Hierarchy/Prefab/Comments brechen.

**Reproduktion (offen):** Erstes Model löschen oder promoten, unveränderte nachfolgende Record IDs und linked proxies nach Reopen vergleichen.

**Lösung und Abnahme:** Einmalige Migration zu persistent Record IDs und remap table; no-edit Source-Bytes erhalten; invalid ref eindeutig melden. WLD-T05/16/17 (siehe QA).

**Quellen:** [`game/src/world/NysaEditorMap.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/world/NysaEditorMap.cpp) · [`tests/nysa_editor_map_tests.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/nysa_editor_map_tests.cpp)

- [ ] Repro/Oracle und genaue Revision sichern
- [ ] Minimalen Fix bzw. Vertragsentscheidung prüfen
- [ ] Regression und Consumer-Gate belegen

↳ [NEM · P0 · WLD-02 · WLD-P03c · Persistente Nysa-Record-IDs und Promotion-Referenzen absichern](../tasks/WLD.md#nem-d2ab168c)
WLD-F07: Persistente Nysa-Record-IDs und Promotion-Referenzen absichern. WLD-T05/T16/T17; bestehender 414-Objekte-Fixture und No-op-Roundtrip erhalten.

↳ [ENG · P1 · WLD-02 · WLD-P04a · Versioniertes World Source Model und stabile Object-Indizes definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/WLD.md#eng-8a659687)
WLD-F07: Versioniertes World Source Model und stabile Object-Indizes definieren. WLD-T03–05/T15; kein typeid-/runtime-handle im dauerhaften Format; korrektes, transaktionales Load.

### WLD-F16 · Prototype Textparser ohne Gesamtlitätsbudget

**P1 · Prüfbedarf**

**Beobachtung:** GreyboxWorld reads records via getline, finite vectors, unique boxes, positive extents, studio overlay 64MiB. Kein ausdrückliches gesamtes native record/line/coordinate budget im Reader.

**Auswirkung / Risiko:** Sehr große oder ungültige trusted project files können übermäßige allocations oder ungeprüfte Geometrie verursachen.

**Reproduktion (offen):** Oversized line/file, excessive records/lights, out-of-range finite vector, malformed overlay und truncated read prüfen.

**Lösung und Abnahme:** CORE bounded IO und gemeinsame budgets; validate total combined records incl overlay; structured errors und unchanged output. WLD-T02/04/15/33 (siehe QA).

**Quellen:** [`game/src/dev/GreyboxWorld.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/dev/GreyboxWorld.cpp) · [`game/src/net/LoreMatchLayout.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/LoreMatchLayout.cpp) · [`engine/include/novacore/world/WorldJson.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/world/WorldJson.hpp)

- [ ] Repro/Oracle und genaue Revision sichern
- [ ] Minimalen Fix bzw. Vertragsentscheidung prüfen
- [ ] Regression und Consumer-Gate belegen

↳ [NEM · P0 · WLD-01 · WLD-P03a · Prototype- und Match-Textreader mit kumulierten Budgets härten](../tasks/WLD.md#nem-52a093a3)
WLD-F16: Prototype- und Match-Textreader mit kumulierten Budgets härten. WLD-T02/T04/T15/T33; ungültiger Kandidat wird vollständig abgelehnt; normale Maps bleiben lesbar.

↳ [ENG · P1 · WLD-02 · WLD-P04c · World-Settings und per-Consumer Validation Profiles kompilieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/WLD.md#eng-8aec5e1e)
WLD-F16: World-Settings und per-Consumer Validation Profiles kompilieren. WLD-T02/T03/T13/T15/T32/T33; eindeutige Status statt Saved=Playable.

### WLD-F19 · Async Map Loading noch kein Cell Lifecycle

**P1 · Prüfbedarf**

**Beobachtung:** GameApp jthread imports and caches cancelled results, main thread registrations; AssetStreamer only request queue, no IO/eviction.

**Auswirkung / Risiko:** Keine durchgehende Cell revision/eviction/last lease policy für größere Worlds, ungeplante synchrone Arbeit möglich.

**Reproduktion (offen):** Cold/warm map load, cancel/map switch while worker active, pressure/shared dependency release und stale completion prüfen.

**Lösung und Abnahme:** World relevance/prefetch und state machine als AST/CORE/RND consumer; match critical gameplay resident. WLD-T23/24/36 (siehe QA).

**Quellen:** [`game/src/GameApp.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp) · [`engine/src/assets/AssetStreamer.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/assets/AssetStreamer.cpp)

- [ ] Repro/Oracle und genaue Revision sichern
- [ ] Minimalen Fix bzw. Vertragsentscheidung prüfen
- [ ] Regression und Consumer-Gate belegen

↳ [ENG · P1 · WLD-06 · WLD-P06c · World Cell Relevance und Prefetch als AST-Streaming-Consumer entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/WLD.md#eng-cf7064da)
WLD-F19: World Cell Relevance und Prefetch als AST-Streaming-Consumer entwickeln. WLD-T22/T23/T35; keine blockierende ungeplante IO während Playing; AST bleibt IO/Decode-Owner.

↳ [ENG · P1 · WLD-06 · WLD-P06d · Cell Residency und gemeinsame Asset-Leases über World-Lifecycle organisieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/WLD.md#eng-05094b47)
WLD-F19: Cell Residency und gemeinsame Asset-Leases über World-Lifecycle organisieren. WLD-T23/T24/T36; kein premature free oder unbemerkter gameplay collider unload.

↳ [NEM · P1 · WLD-06 · WLD-P06e · Map Loading und Visual Cell Streaming in Nemisis pilotieren](../tasks/WLD.md#nem-6391addc)
WLD-F19: Map Loading und Visual Cell Streaming in Nemisis pilotieren. WLD-T23/T24/T36; kein falscher World Publish oder ungeplanter sync IO während Playing.

### WLD-F21 · Typed Gameplay Markers noch ohne allgemeinen Consumer

**P1 · Prüfbedarf**

**Beobachtung:** WorldMarker type string; standalone AuthoredWorld spawn only; Nysa native fixed references, overlay boxes/meshes.

**Auswirkung / Risiko:** Editor speicherbare Marker sind nicht automatisch gültige Gameplay entities; keine allgemeine entity instantiation.

**Reproduktion (offen):** Spawn/interaction/trigger/traversal fixture, missing definition, unsupported mode, headless/load replay.

**Lösung und Abnahme:** CORE reflection und GPL entity factory; WLD typed components and closure, actual consumer gate. WLD-T32/33/34 (siehe QA).

**Quellen:** [`engine/include/novacore/world/WorldDocument.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/world/WorldDocument.hpp) · [`game/src/world/AuthoredWorld.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/world/AuthoredWorld.cpp) · [`game/src/dev/GreyboxWorld.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/dev/GreyboxWorld.cpp)

- [ ] Repro/Oracle und genaue Revision sichern
- [ ] Minimalen Fix bzw. Vertragsentscheidung prüfen
- [ ] Regression und Consumer-Gate belegen

↳ [ENG · P1 · WLD-09 · WLD-P09b · Typed World Gameplay Markers und Archetype Mapping an GPL anbinden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/WLD.md#eng-f5a8d968)
WLD-F21: Typed World Gameplay Markers und Archetype Mapping an GPL anbinden. WLD-T32/T33; neue Marker nicht automatisch als implementierte Game Mode Features deklarieren.

↳ [ENG · P1 · WLD-09 · WLD-P09c · Authored Spawn-/Traversal-Profile und Clearance-Reports bereitstellen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/WLD.md#eng-a094bcf2)
WLD-F21: Authored Spawn-/Traversal-Profile und Clearance-Reports bereitstellen. WLD-T13/T14/T32/T33; keine unabhängige Editor-KCC-Simulation.

↳ [NEM · P1 · WLD-09 · WLD-P09e · Authored Gameplay Entities im Training und Match tatsächlich konsumieren](../tasks/WLD.md#nem-0304167f)
WLD-F21: Authored Gameplay Entities im Training und Match tatsächlich konsumieren. WLD-T32/T33/T34; keine unimplementierten Objective-Modi implizit aktivieren.

### WLD-F23 · Teilcook kann authored .map überschreiben

**P0 · Prüfbedarf**

**Beobachtung:** cook_lore_maps.py schreibt prototype .map vor GLB layer filter; source lines nur aus recipe. Dokumentation empfiehlt working copies außerhalb canonical paths.

**Auswirkung / Risiko:** Manuelle/editor studio-world Änderungen können bei partial cook verloren gehen; kein tatsächlicher Nutzerverlust festgestellt.

**Reproduktion (offen):** In isolierter Kopie .map mit sentinel overlay versehen, partial --layer/--model-kit ausführen, byte compare. Failure zwischen writes injizieren.

**Lösung und Abnahme:** Source/recipe/overrides/generated outputs trennen; partial layer cook ohne layout mutation, staging+manifest atomic publish, explizite Migration. WLD-T18/19 (siehe QA).

**Quellen:** [`tools/assets/cook_lore_maps.py`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/assets/cook_lore_maps.py) · [`docs/NOVACORE_STUDIO_LAUNCHER.md`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/NOVACORE_STUDIO_LAUNCHER.md)

- [ ] Repro/Oracle und genaue Revision sichern
- [ ] Minimalen Fix bzw. Vertragsentscheidung prüfen
- [ ] Regression und Consumer-Gate belegen

↳ [NEM · P0 · WLD-01 · WLD-P03b · Lore-Cooker von authored Working Copies und Publish-Pfaden entkoppeln](../tasks/WLD.md#nem-51d9a9a3)
WLD-F23: Lore-Cooker von authored Working Copies und Publish-Pfaden entkoppeln. WLD-T18/T19; Originaldatei bleibt bei Teilcook/Failure bytegleich; keine fehlenden Artefakte in publizierter Revision.

↳ [ENG · P1 · WLD-04 · WLD-P06a · World-Cook-Rezepte und fachliche Dependency-/Invalidierungsregeln festlegen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/WLD.md#eng-e7e7445a)
WLD-F23: World-Cook-Rezepte und fachliche Dependency-/Invalidierungsregeln festlegen. WLD-T18/T19/T33; keine zweite AST-Cooking-/DDC-Runtime.

↳ [STU · P0 · WLD-10 · WLD-P03d · Byte-bounded Editor History, sichere Source Revision und Recovery ergänzen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/WLD.md#stu-1b36d65b)
WLD-F23: Byte-bounded Editor History, sichere Source Revision und Recovery ergänzen. WLD-T05/T16/T18/T31/T36; alte History-/Save-Tests bleiben gültig.

### WLD-F24 · Terrain-Collision bewusst approximiert

**P1 · Prüfbedarf**

**Beobachtung:** nysa_terrain.py continuous crest zu diskreten KCC support treads; doc half tread rise max12.5cm, zusätzliche visuelle offsets.

**Auswirkung / Risiko:** Foot IK/Grounding/Surface query können visuelle Abweichung zeigen; bisher bewusster Kompromiss, keine Fehlerreproduktion.

**Reproduktion (offen):** Sample crest edge/center height, walk/slide/ground support/foot contact trace und visual capture; compare small heightfield/static mesh candidate.

**Lösung und Abnahme:** Legacy treads erhalten bis actual PHY/MOV/ANM parity, Terrain tile seam + canonical collision source evaluieren. WLD-T29/35 (siehe QA).

**Quellen:** [`tools/assets/lore_maps/nysa_terrain.py`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/assets/lore_maps/nysa_terrain.py) · [`tests/greybox_collision_tests.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/greybox_collision_tests.cpp)

- [ ] Repro/Oracle und genaue Revision sichern
- [ ] Minimalen Fix bzw. Vertragsentscheidung prüfen
- [ ] Regression und Consumer-Gate belegen

↳ [ENG · P1 · WLD-08 · WLD-P08a · Terrain Tile Source, Material Layers und Seam-Verträge definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/WLD.md#eng-0794215b)
WLD-F24: Terrain Tile Source, Material Layers und Seam-Verträge definieren. WLD-T29; keine neue RND heightfield shader oder PHY solver Implementierung.

↳ [NEM · P1 · WLD-08 · WLD-P08d · Nysa-Terrain-Shelf gegen gemeinsamen Terrain-/Collision-Vertrag evaluieren](../tasks/WLD.md#nem-c69ebf52)
WLD-F24: Nysa-Terrain-Shelf gegen gemeinsamen Terrain-/Collision-Vertrag evaluieren. WLD-T29/T35; dokumentierter Vergleich, keine ungeprüfte Collision-Änderung.

---

[Weiter zu Teil 2](Befunde-2.md)
