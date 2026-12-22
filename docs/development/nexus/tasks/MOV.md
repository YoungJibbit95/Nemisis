# Nemisis · Movement und Eingabe

[Gemeinsame Integration](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/README.md) · [NovaCore Engine](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/README.md) · [Nemisis](../README.md) · [NovaCore Studio](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/README.md)

22 Aufgaben · [Reihenfolge](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/ORDER.md) · [NovaCore Engine](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/MOV.md) · [NovaCore Studio](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/MOV.md)

| Aufgabe | Nexus | Stufe | Direkte Voraussetzungen |
| --- | --- | ---: | ---: |
| [MOV-00 · MOV-P01 · Movement-/Input-/Camera-Baseline mit echten Tick-Traces erfassen](#nem-82340e6a) | P0 · Offen | 3 | 2 |
| [MOV-01 · MOV-P03a · Speed Cap vor Displacement und Dash-Facing absichern](#nem-9036edb2) | P0 · Offen | 4 | 1 |
| [MOV-01 · MOV-P03b · Lokale Eingaben vor World-Rotation normalisieren](#nem-eecea75a) | P0 · Offen | 4 | 1 |
| [MOV-01 · MOV-P03c · Gemeinsame PHY Contact Response im Game konsumieren](#nem-dbaaf5be) | P0 · Offen | 15 | 3 |
| [MOV-01 · Ground-/Air-Timer und Landing-Buffer aus bestätigtem Support ableiten](#nem-33838504) | P0 · Offen | 16 | 3 |
| [MOV-02 · MOV-P08a · MovementSystem mechanisch in Locomotion-/Ability-Module teilen](#nem-16558050) | P0 · Offen | 4 | 1 |
| [MOV-02 · MOV-P04 · Support, Locomotion, Stance, Traversal und Ability State entkoppeln](#nem-386832c1) | P0 · Offen | 17 | 3 |
| [MOV-04 · Jump Intent, Coyote, Landing Jump und Vertical Profile vereinheitlichen](#nem-88ef53ca) | P0 · Offen | 17 | 3 |
| [MOV-04 · MOV-P08b · HoloStep als eigene bestätigte Movement Ability extrahieren](#nem-e3422e53) | P1 · Offen | 18 | 4 |
| [MOV-04 · Bestätigte Stance Height und Landing Events in Nemisis übernehmen](#nem-9a71f2a1) | P0 · Offen | 18 | 3 |
| [MOV-05 · MOV-P08c · Slide, Rampen-Gravity, Carving und Exit Policies modularisieren](#nem-a85f25a0) | P1 · Offen | 19 | 5 |
| [MOV-05 · Dash Ability Duration, Richtung, Impuls und Ground/Air-Policy finalisieren](#nem-815664c6) | P0 · Offen | 18 | 3 |
| [MOV-05 · MOV-P08d · Wallrun Contact Frame, Continuity und Wall Jump Policy](#nem-d06cc21a) | P1 · Offen | 18 | 5 |
| [MOV-06 · Mantle- und Vault-Profile mit Momentum-preserving Exit evaluieren](#nem-7e765a3f) | P1 · Offen | 19 | 4 |
| [MOV-07 · MOV-P05 · Nemisis Sprint/Tactical Sprint, Slide/Dash und Settings wirksam anbinden](#nem-03135b37) | P0 · Offen | 16 | 2 |
| [MOV-07 · MOV-P02b · Game Command Timeline auf Event-Sequenzen migrieren](#nem-649efa77) | P0 · Offen | 17 | 4 |
| [MOV-08 · MOV-P09a · Predicted Aim und High-frequency Presentation Look trennen](#nem-62b6d493) | P0 · Offen | 18 | 2 |
| [MOV-08 · MOV-P09b · Collision-aware Camera Travel und visuelle Reconciliation verbessern](#nem-6c46614c) | P1 · Offen | 19 | 4 |
| [MOV-08 · Camera Feel, FOV/ADS und Reduced-Motion Profile ausbauen](#nem-92a725c2) | P1 · Offen | 20 | 2 |
| [MOV-09 · MOV-P07b · Gemeinsame Training-/Match-Profile und Compatibility Gate anbinden](#nem-7f40aa9a) | P0 · Offen | 16 | 1 |
| [MOV-09 · Kanonischen Movement State und vollständige Prediction Serialization migrieren](#nem-9b0d04d7) | P0 · Offen | 19 | 4 |
| [MOV-11 · Movement Production Acceptance mit Input-, Camera-, Match- und Owner-Gates abnehmen](#nem-9c8f3d71) | P0 · Offen | 22 | 11 |

<a name="nem-82340e6a"></a>

## NEM · P0 | MOV-00 · MOV-P01 · Movement-/Input-/Camera-Baseline mit echten Tick-Traces erfassen

**Offen** · Priorität `high` · Stufe 3 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [NEM · Movement-Lab: Mantle, Slide, Rampen und Kamera](BASE.md#nem-f70610b7) · [ENG · KCC/Jolt/Sandbox-Regression prüfen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/BASE.md#eng-bfb8e6c0)

**Direkte Folgeaufgaben**  [NEM · MOV-P03a · Speed Cap vor Displacement und Dash-Facing absichern](#nem-9036edb2) · [NEM · MOV-P03b · Lokale Eingaben vor World-Rotation normalisieren](#nem-eecea75a) · [NEM · MOV-P03c · Gemeinsame PHY Contact Response im Game konsumieren](#nem-dbaaf5be) · [NEM · Ground-/Air-Timer und Landing-Buffer aus bestätigtem Support ableiten](#nem-33838504) · [NEM · MOV-P08a · MovementSystem mechanisch in Locomotion-/Ability-Module teilen](#nem-16558050) · [STU · MOV-P10b · Movement Laboratory, Replay Timeline und Profile A/B in Diagnostics](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/MOV.md#stu-cbbad4f3) · [NEM · ANM-P01a · First-/Third-Person Asset- und Contact-Baseline sichern](ANM.md#nem-3facc224) · [NEM · GPL-P01a · Gemeinsame Gameplay-Baseline für Training, Private Match und Host erfassen](GPL.md#nem-50be4ffe)

Bestand / Quellcode: tests/movement_replay_tests.cpp (921 physische Zeilen), input_command_tests.cpp, player_camera_rig_tests.cpp und greybox_collision_tests.cpp; bisherige Movement-Lab-Task bleibt kanonisch für die Route. Engine b1d6397 / Game 2abcee7. Tests wurden im Audit gelesen, nicht ausgeführt.

Technische Umsetzung: Auf unverändertem Build die vorhandenen Replays und Dev-Range-Routen erfassen. Tickweise Input-ID/Alter, gewünschte/Pre-Collision/Confirmed Velocity, Mode/Support, Ability-Timer, Collision-Korrektur, Kamera-Pose und Profile-Hash aufzeichnen. Separat Legacy Floor, authored und Match vergleichen. Baseline ohne Tuningänderung.

Abnahme:

- [ ] Exakte Engine-/Game-Revisionen, Consumer-Pins, Config, Compiler und Hardware festhalten <!-- b036042b-3031-54c9-b3ee-b55ecd4d607e -->
- [ ] Bestehende Replays und Input-/Camera-/Collision-Tests ausführen; ersten abweichenden Tick speichern <!-- 0a9aa6ab-ceac-59cc-96a3-12486f97eaf0 -->
- [ ] Ground, Air, Sprint, Slide, Dash, Wallrun, Mantle und HoloStep auf gleicher Route aufzeichnen <!-- a4e0adc8-d04f-5a48-b72c-19076796c0b8 -->
- [ ] Legacy/authored/Match Profile und Software-Latenztrace vergleichen <!-- 50fcafb7-6852-5236-a7b2-ee6ac827c2fe -->
- [ ] CSV/Trace und offene Hardware-/Owner-Gates an bestehendes Movement-Lab verlinken <!-- dd5fd18a-e8ab-5caa-8e3e-9ced350b6c89 -->

Abhängigkeiten: Movement-Lab: Mantle, Slide, Rampen und Kamera; KCC/Jolt/Sandbox-Regression prüfen

Status: geplant; kein neuer Implementierungs-/Build-/Hardware-Nachweis. Audit-Basis Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Nemisis 2abcee7e51987c221c7bb60c9b6f2874d54ce116 (05.12.2026).

`82340e6a-b048-5f24-83fb-7b7527e66f66` · `Nemisis` · `movement` · `motor` · `MOV-00` · `aaa-plan`
<!-- Nexus 8d393e93-567b-5015-8465-23f4620a98ff | 2026-12-05T18:16:44.732Z | 2026-12-05T18:16:44.732Z -->

<a name="nem-9036edb2"></a>

## NEM · P0 | MOV-01 · MOV-P03a · Speed Cap vor Displacement und Dash-Facing absichern

**Offen** · Priorität `high` · Stufe 4 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [NEM · MOV-P01 · Movement-/Input-/Camera-Baseline mit echten Tick-Traces erfassen](#nem-82340e6a)

**Direkte Folgeaufgaben**  [NEM · MOV-P04 · Support, Locomotion, Stance, Traversal und Ability State entkoppeln](#nem-386832c1) · [ENG · Air Acceleration, Counter Control und Momentum-Retention-Profile evaluieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/MOV.md#eng-042e8d11) · [NEM · Dash Ability Duration, Richtung, Impuls und Ground/Air-Policy finalisieren](#nem-815664c6)

Bestand / Quellcode: MovementSystem.cpp: Dash addiert impulse, position += velocity * dt geschieht vor clampHorizontalSpeed (L476–493, L548–621); stillstehender Dash verwendet +Z statt facing. MOV-F04/F12.

Technische Umsetzung: Pre-Integration-Hard-Cap für motor-eigene horizontale Bewegung festlegen, explizite externe Support-/Gameplay-Impulse im Vertrag unterscheiden. Dash-Richtung aus Input, aktuellem Momentum oder horizontaler Blickrichtung gemäß konfiguriertem Profil; Legacy-Fallback nur bewusst. Keine neue Fähigkeit oder höhere Cap ohne Owner.

Abnahme:

- [ ] MOV-T02: Dash aus Stillstand bei 0/90/180/270° Yaw und geneigtem Blick <!-- c5bc0f04-c412-5df9-931d-ad1443c5b004 -->
- [ ] MOV-T05: 8,6+9=17,6 m/s vor Clamp; bei 60 Hz maximal 13/60 m ohne externe Bewegung <!-- 7eabf97d-c65a-57b2-bdd0-10fb87644899 -->
- [ ] Pre-/Post-Integration und veröffentlichte Velocity im Trace prüfen <!-- 3fefea1c-8614-55fb-9e00-8767ca227460 -->
- [ ] Dash-Cooldown, Steering und bestehende Replays mit identischem Input erhalten <!-- e67dfafa-5235-5942-b555-aeb09f50bd19 -->
- [ ] Änderung der Bewegungsdistanz als semantischen Fix dokumentieren, nicht mechanischen Refactor <!-- cc76268b-2a6b-57e0-b8fb-e19811212f45 -->

Abhängigkeiten: MOV-00 · MOV-P01 · Movement-/Input-/Camera-Baseline mit echten Tick-Traces erfassen

Status: geplant; kein neuer Implementierungs-/Build-/Hardware-Nachweis. Audit-Basis Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Nemisis 2abcee7e51987c221c7bb60c9b6f2874d54ce116 (05.12.2026).

`9036edb2-365d-5e1e-b886-62e16055e42e` · `Nemisis` · `movement` · `motor` · `MOV-01` · `aaa-plan`
<!-- Nexus 201dfa75-de62-5627-b3bf-9873cf4352d2 | 2026-12-05T18:16:44.732Z | 2026-12-05T18:16:44.732Z -->

<a name="nem-eecea75a"></a>

## NEM · P0 | MOV-01 · MOV-P03b · Lokale Eingaben vor World-Rotation normalisieren

**Offen** · Priorität `high` · Stufe 4 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [NEM · MOV-P01 · Movement-/Input-/Camera-Baseline mit echten Tick-Traces erfassen](#nem-82340e6a)

Bestand / Quellcode: PlayerView.cpp::commandRelativeToView rotiert und clampt X/Z einzeln; bei lokal (1,1), Yaw 20° entsteht vor Clamp etwa (-0,598, 1,282), danach (-0,598,1). MOV-F05.

Technische Umsetzung: Lokalen Input auf Unit Disk begrenzen, Analog Magnitude erhalten, dann orthonormale Basis anwenden; keine component-wise Sättigung nach Rotation. Gemeinsamer Vertrag mit InputAction-Adapter und Match sanitize. Heading-Konvention beibehalten: gameplay +Z, Kamera-right −X bei yaw 0.

Abnahme:

- [ ] MOV-T06: alle Yaw-Winkel mit W+D/W+A und Gegenrichtungen prüfen <!-- ea4089c4-d6e0-5133-b3f0-c5cbfd3380c9 -->
- [ ] Analoge Magnitude 0..1 und radiale Normalisierung erhalten <!-- 3aa5c155-512f-5d09-874d-633c2a5b694f -->
- [ ] Rotation von diagonaler Richtung ohne winkelabhängigen Bias nachweisen <!-- 77bccc34-aab2-5889-a2e0-df7e4c6a4444 -->
- [ ] Local/Match/Prediction identische Transformation <!-- f5cf2a20-4f65-5ec5-bf6d-7ac4274f48f7 -->
- [ ] NaN/Inf und Nullvektor kontrolliert behandeln <!-- 83341992-5d8d-5ab1-8976-bdfbbd9f5df4 -->

Abhängigkeiten: MOV-00 · MOV-P01 · Movement-/Input-/Camera-Baseline mit echten Tick-Traces erfassen

Status: geplant; kein neuer Implementierungs-/Build-/Hardware-Nachweis. Audit-Basis Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Nemisis 2abcee7e51987c221c7bb60c9b6f2874d54ce116 (05.12.2026).

`eecea75a-1f4c-5322-b467-de704fe33123` · `Nemisis` · `movement` · `motor` · `MOV-01` · `aaa-plan`
<!-- Nexus 3ed7b582-50ce-54c1-a921-6ad1a4a86056 | 2026-12-05T18:16:44.732Z | 2026-12-05T18:16:44.732Z -->

<a name="nem-dbaaf5be"></a>

## NEM · P0 | MOV-01 · MOV-P03c · Gemeinsame PHY Contact Response im Game konsumieren

**Offen** · Priorität `high` · Stufe 15 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [NEM · MOV-P01 · Movement-/Input-/Camera-Baseline mit echten Tick-Traces erfassen](#nem-82340e6a) · [ENG · Desired Motion / Resolved Collision als generischen Character-Vertrag schneiden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-e8930e09) · [ENG · Multi-Plane Sweep-and-Slide und bounded Contact Recovery stabilisieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-6e50306f)

**Direkte Folgeaufgaben**  [NEM · MOV-P08c · Slide, Rampen-Gravity, Carving und Exit Policies modularisieren](#nem-a85f25a0) · [NEM · MOV-P08d · Wallrun Contact Frame, Continuity und Wall Jump Policy](#nem-d06cc21a)

Bestand / Quellcode: GreyboxCollision.cpp::clipGreyboxVelocity L270–292 nullt X/Z teilweise; RampWallResponse.hpp projiziert bereits auf Kontakt-Normalen. MOV-F11. PHY-04 besitzt bereits die Implementierungsaufgabe für Multi-Plane Response.

Technische Umsetzung: Kanonische bestätigte Velocity/Manifold aus PHY-04 konsumieren; Game-Clip nur bis zur kompatiblen Migration. Tangentiales Momentum bei obliquen Kontakten erhalten, relative Oberflächengeschwindigkeit berücksichtigen. Keine zweite Engine-Collision-Implementierung, kein blindes Ignorieren aller Kontakte während Wallrun.

Abnahme:

- [ ] MOV-T07: oblique Wall, corner, opposite planes und ramp-wall fixture <!-- c2b13b48-c313-5982-a17c-751be268ea1b -->
- [ ] Prüfen, dass weder zulässige Tangentialkomponente verloren geht noch Velocity in blockierende Fläche zeigt <!-- f162c11b-9477-5f3b-96f9-d8ca71f9b624 -->
- [ ] Wallrun darf nur eigenen erlaubten Kontakt anders behandeln; zweite Wand bleibt blockierend <!-- 0d8fbaea-c0b7-5ebe-80cf-45459352c27f -->
- [ ] Slide Jump und Ramp-Slide Replays gegen bisherige Akzeptanz <!-- 36caf2ab-6d78-5764-a43a-69803c744785 -->
- [ ] Engine besitzt Geometrie/Response; Nemisis besitzt Balance und Ability-Inheritance <!-- aaf686b7-d5c1-56bc-93b9-dec668f90eb7 -->

Abhängigkeiten: MOV-00 · MOV-P01 · Movement-/Input-/Camera-Baseline mit echten Tick-Traces erfassen; PHY-04 · Desired Motion / Resolved Collision als generischen Character-Vertrag schneiden; PHY-04 · Multi-Plane Sweep-and-Slide und bounded Contact Recovery stabilisieren

Status: geplant; kein neuer Implementierungs-/Build-/Hardware-Nachweis. Audit-Basis Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Nemisis 2abcee7e51987c221c7bb60c9b6f2874d54ce116 (05.12.2026).

`dbaaf5be-d3a4-5f74-99bf-53d2b9e2b43b` · `Nemisis` · `movement` · `motor` · `MOV-01` · `aaa-plan`
<!-- Nexus a252629c-e011-57bc-9424-b80a9b5cf0b2 | 2026-12-05T18:16:44.732Z | 2026-12-05T18:16:44.732Z -->

<a name="nem-33838504"></a>

## NEM · P0 | MOV-01 · Ground-/Air-Timer und Landing-Buffer aus bestätigtem Support ableiten

**Offen** · Priorität `high` · Stufe 16 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [NEM · MOV-P01 · Movement-/Input-/Camera-Baseline mit echten Tick-Traces erfassen](#nem-82340e6a) · [NEM · PHY-P02a · dt und Support-Informationen durch Facility/Greybox reichen](PHY.md#nem-5cb2cd1d) · [ENG · Ground State, Slope-Transitions und Shape-Cast Ground Snap vereinheitlichen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-ec1ebfae)

**Direkte Folgeaufgaben**  [NEM · MOV-P04 · Support, Locomotion, Stance, Traversal und Ability State entkoppeln](#nem-386832c1) · [NEM · Jump Intent, Coyote, Landing Jump und Vertical Profile vereinheitlichen](#nem-88ef53ca)

Bestand / Quellcode: MovementSystem.cpp::simulate L310–326, L551–621: isGroundedLike(Dashing), legacyFloor und analytische Landung; FacilityMotor.cpp L151–207 korrigiert Support getrennt. MOV-F03/F13/F23.

Technische Umsetzung: Timer erst nach bestätigtem Support fortschreiben; Coyote startet beim Support Loss, Buffer konsumiert exakt einmal beim zulässigen Landing/Jump. Analytischer Boden als Fixture, nicht zweite Gameplay-Policy. GroundedTime/AirborneTime und Hard Landing anhand bestätigtem Zustand, Deckenkontakt und normal-relativer Impact Velocity.

Abnahme:

- [ ] MOV-T08: gleiche Landungs-/Jump-Buffer-Regeln bei Legacy Floor und erhöhter authored Plattform <!-- c28cda8b-58eb-56e2-bc73-a319eb65126b -->
- [ ] Coyote-Grenze 100 ms / Jump Buffer 120 ms und Double-Jump-Buffer 160 ms tickgenau testen <!-- 3e47d8a9-43b5-581d-b047-dd7752939c54 -->
- [ ] Dashing in der Luft erzeugt weder Ground Support noch Jump Refresh <!-- 9b9cde2c-1d21-5679-a186-c128ab93dfb4 -->
- [ ] Landung, Deckenkontakt, Support Loss und buffered Slide ohne doppelte Events <!-- e42b7183-aa11-5b11-a971-971bb5f57098 -->
- [ ] Timer und Snapshot-Parität im Local/Match-Replay nachweisen <!-- be5404ee-fd0e-5315-b5c5-f6b12cc41672 -->

Abhängigkeiten: MOV-00 · MOV-P01 · Movement-/Input-/Camera-Baseline mit echten Tick-Traces erfassen; PHY-01 · PHY-P02a · dt und Support-Informationen durch Facility/Greybox reichen; PHY-05 · Ground State, Slope-Transitions und Shape-Cast Ground Snap vereinheitlichen

Status: geplant; kein neuer Implementierungs-/Build-/Hardware-Nachweis. Audit-Basis Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Nemisis 2abcee7e51987c221c7bb60c9b6f2874d54ce116 (05.12.2026).

`33838504-6528-5141-a789-bafabe335143` · `Nemisis` · `movement` · `motor` · `MOV-01` · `aaa-plan`
<!-- Nexus 7876419a-844a-550e-837e-c5c7f9f76b58 | 2026-12-05T18:16:44.732Z | 2026-12-05T18:16:44.732Z -->

<a name="nem-16558050"></a>

## NEM · P0 | MOV-02 · MOV-P08a · MovementSystem mechanisch in Locomotion-/Ability-Module teilen

**Offen** · Priorität `high` · Stufe 4 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [NEM · MOV-P01 · Movement-/Input-/Camera-Baseline mit echten Tick-Traces erfassen](#nem-82340e6a)

**Direkte Folgeaufgaben**  [ENG · Generisches Movement Framework auf PHY Desired Motion / Resolved Collision aufbauen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/MOV.md#eng-d1d900a6) · [NEM · MOV-P04 · Support, Locomotion, Stance, Traversal und Ability State entkoppeln](#nem-386832c1) · [NEM · MOV-P08b · HoloStep als eigene bestätigte Movement Ability extrahieren](#nem-e3422e53)

Bestand / Quellcode: MovementSystem.cpp ~724 Zeilen, MovementSystem.hpp, MovementTech.hpp, LandingImpact.hpp, surfaces/SlideDynamics.cpp; zahlreiche Moduswechsel und Helfer in einer Funktion.

Technische Umsetzung: Erst rein mechanisch extrahieren: Ground/Air math, velocity/friction, slide, wallrun, HoloStep, mantle, timer helpers. API und Verhalten erhalten; Game-spezifische HoloStep-/Gravity-Boots-Policy in Nemisis. Keine gleichzeitigen Balance-Fixes; nach jedem Slice Replays und Consumer-Build.

Abnahme:

- [ ] Verantwortlichkeiten und öffentliche Header vor Extraktion dokumentieren <!-- cb42cf1e-1f78-5be1-90b6-c232ede4d53c -->
- [ ] Ground/Air/Impulse-Math und Cues separat testen <!-- 56ab329a-d4a4-5c18-9caa-9c853453226c -->
- [ ] Bestehende 60-Hz-Replays vor/nach mechanischem Slice identisch vergleichen <!-- 003d24d4-8b72-55ea-95ad-71a0855a256c -->
- [ ] Keine leeren Wrapper oder zweite Motor-Implementierung <!-- 1840fc71-c601-56a1-a465-898a8ad69355 -->
- [ ] Semantische Änderungen getrennt versionieren und reviewen <!-- 354c2e71-6868-5f99-86dc-1651c7f36930 -->

Abhängigkeiten: MOV-00 · MOV-P01 · Movement-/Input-/Camera-Baseline mit echten Tick-Traces erfassen

Status: geplant; kein neuer Implementierungs-/Build-/Hardware-Nachweis. Audit-Basis Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Nemisis 2abcee7e51987c221c7bb60c9b6f2874d54ce116 (05.12.2026).

`16558050-ae41-5ff0-9007-e6e3461e5346` · `Nemisis` · `movement` · `motor` · `MOV-02` · `aaa-plan`
<!-- Nexus 21ca8bdb-b081-5951-be25-0286c031ed99 | 2026-12-05T18:16:44.732Z | 2026-12-05T18:16:44.732Z -->

<a name="nem-386832c1"></a>

## NEM · P0 | MOV-02 · MOV-P04 · Support, Locomotion, Stance, Traversal und Ability State entkoppeln

**Offen** · Priorität `high` · Stufe 17 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [NEM · MOV-P08a · MovementSystem mechanisch in Locomotion-/Ability-Module teilen](#nem-16558050) · [NEM · Ground-/Air-Timer und Landing-Buffer aus bestätigtem Support ableiten](#nem-33838504) · [NEM · MOV-P03a · Speed Cap vor Displacement und Dash-Facing absichern](#nem-9036edb2)

**Direkte Folgeaufgaben**  [NEM · Bestätigte Stance Height und Landing Events in Nemisis übernehmen](#nem-9a71f2a1) · [NEM · MOV-P08c · Slide, Rampen-Gravity, Carving und Exit Policies modularisieren](#nem-a85f25a0) · [NEM · Dash Ability Duration, Richtung, Impuls und Ground/Air-Policy finalisieren](#nem-815664c6) · [NEM · MOV-P08d · Wallrun Contact Frame, Continuity und Wall Jump Policy](#nem-d06cc21a) · [NEM · Mantle- und Vault-Profile mit Momentum-preserving Exit evaluieren](#nem-7e765a3f) · [NEM · Kanonischen Movement State und vollständige Prediction Serialization migrieren](#nem-9b0d04d7) · [NEM · ANM-P05e · Nemisis Locomotion-/Traversal-Pose-Policy an Movement States anbinden](ANM.md#nem-94bc8fab) · [ENG · GPL-P05a · Gameplay Tags und Conditions mit eindeutiger Source-Ownership entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-19c1e39a) · [ENG · GPL-P06b · Deterministische Action Arbitration und Channel-Policies definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-0f15489b)

Bestand / Quellcode: MovementSystem.hpp::MovementMode (Grounded/Airborne/Sliding/Dashing/WallRunning/Mantling); simulate und FacilityMotor setzen Modi in separaten if-Blöcken. MOV-F03.

Technische Umsetzung: Expliziten Support State führen; Dash als orthogonale Ability Phase mit Duration/Cooldown; MovementMode als kompatible abgeleitete Legacy-Ansicht. Definierte Transition Priorities und Reason Codes, Eingabe- und Charge-Verbrauch. Serializer-Kompatibilität mit MOV-09 koordinieren. Kein stiller Balance-Wechsel.

Abnahme:

- [ ] MOV-T03/T04: Ground Dash und Air Dash über ganze freigegebene Dauer, Landing während Dash <!-- 9bae3688-d64d-5407-88de-766bf9bc0b32 -->
- [ ] Slide Exit, Wallrun Detach und Mantle Cancel bei getrenntem Support <!-- 92d7553f-55b7-55bb-8f77-3ae2b7c6a539 -->
- [ ] Explizite Transition-Matrix inkl. Jump+Slide+Dash+Mantle gleichzeitig <!-- 4816c986-842c-5725-9451-712d382c136f -->
- [ ] Coyote, Jump-Verfügbarkeit und Ability-Charges nur bei gültigem Support aktualisieren <!-- d5578a49-8087-5d5a-aa55-fa1b52945dff -->
- [ ] State Roundtrip und Replay nach jedem Migrationsslice <!-- 60139d84-9dc0-522a-8774-a212819a345a -->

Abhängigkeiten: MOV-02 · MOV-P08a · MovementSystem mechanisch in Locomotion-/Ability-Module teilen; MOV-01 · Ground-/Air-Timer und Landing-Buffer aus bestätigtem Support ableiten; MOV-01 · MOV-P03a · Speed Cap vor Displacement und Dash-Facing absichern

Status: geplant; kein neuer Implementierungs-/Build-/Hardware-Nachweis. Audit-Basis Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Nemisis 2abcee7e51987c221c7bb60c9b6f2874d54ce116 (05.12.2026).

**GPL-Consumer-Vertrag (06.12.2026, geplant):** Support/Traversal bleibt MOV-Authority; GPL Derived Tags und Action Channels daraus ableiten.

**Weitere Teilschritte**

- [ ] Support/Traversal bleibt MOV-Authority; GPL Derived Tags und Action Channels daraus ableiten. <!-- 5fcdb14e-8a3f-5b85-be70-c1bdf4bfe06e -->

`386832c1-0a88-5c69-b519-1baa0689a40b` · `Nemisis` · `movement` · `motor` · `MOV-02` · `aaa-plan`
<!-- Nexus f7eca0f3-01da-55c5-96ca-8db854a40a56 | 2026-12-05T18:16:44.732Z | 2026-12-06T10:18:02.646Z -->

<a name="nem-88ef53ca"></a>

## NEM · P0 | MOV-04 · Jump Intent, Coyote, Landing Jump und Vertical Profile vereinheitlichen

**Offen** · Priorität `high` · Stufe 17 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [NEM · Ground-/Air-Timer und Landing-Buffer aus bestätigtem Support ableiten](#nem-33838504) · [ENG · Deterministischen Movement Intent-/Transition-Resolver entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/MOV.md#eng-3abe4eb1) · [ENG · Moving-/Rotating-Support mit Start-/Target-Pose und lokalen Anchors](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-e4f9a8ba)

**Direkte Folgeaufgaben**  [NEM · MOV-P08b · HoloStep als eigene bestätigte Movement Ability extrahieren](#nem-e3422e53) · [NEM · Bestätigte Stance Height und Landing Events in Nemisis übernehmen](#nem-9a71f2a1)

Bestand / Quellcode: MovementSystem.cpp::simulate: Jump 7,35 m/s, gravity −22, coyote 0,10 s, buffer 0,12 s, double-jump buffer 0,16 s. Legacy-floor konsumiert Landebuffer direkt; Facility nutzt tatsächlichen Kontakt.

Technische Umsetzung: Jump aus bestätigtem Support und Intent Ticket. Terminal Fall Speed/Support aus PHY. Analytisches h=v²/(2g), t=v/g als Designhilfe; diskreten semi-impliziten Integrator testen. Variable Height/Falling Gravity/Apex erst evaluieren, nicht still ändern.

Abnahme:

- [ ] Launch, Apex, Flight Time, Landing und Ceiling Hit im Trace <!-- 43d47c05-6ae6-53c5-8559-8f111e54552c -->
- [ ] Buffer-/Coyote-Grenzen, gehaltene Taste und zwei getrennte Presses <!-- 7ea04db5-2eea-50e3-b66e-f8d01d72befd -->
- [ ] Buffered Landing Jump auf tatsächlichem Collider und Legacy-Parität <!-- fd2418f8-cd4a-5231-853b-d957fc08e7a3 -->
- [ ] Support Point Velocity / Jump Inheritance mit PHY-05 <!-- bc5c4d50-60f5-52f0-a23f-944d0b07f51b -->
- [ ] Jump/land events exactly-once; Kamera/Animation folgen bestätigtem State <!-- 34452952-1330-5932-993b-51c87ae710e2 -->

Abhängigkeiten: MOV-01 · Ground-/Air-Timer und Landing-Buffer aus bestätigtem Support ableiten; MOV-02 · Deterministischen Movement Intent-/Transition-Resolver entwickeln; PHY-05 · Moving-/Rotating-Support mit Start-/Target-Pose und lokalen Anchors

Status: geplant; kein neuer Implementierungs-/Build-/Hardware-Nachweis. Audit-Basis Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Nemisis 2abcee7e51987c221c7bb60c9b6f2874d54ce116 (05.12.2026).

`88ef53ca-e701-5fc7-ac7b-32d41054656a` · `Nemisis` · `movement` · `motor` · `MOV-04` · `aaa-plan`
<!-- Nexus efcde14a-048f-50a7-93ca-41a614b83b35 | 2026-12-05T18:16:44.732Z | 2026-12-05T18:16:44.732Z -->

<a name="nem-e3422e53"></a>

## NEM · P1 | MOV-04 · MOV-P08b · HoloStep als eigene bestätigte Movement Ability extrahieren

**Offen** · Priorität `mid` · Stufe 18 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [NEM · MOV-P08a · MovementSystem mechanisch in Locomotion-/Ability-Module teilen](#nem-16558050) · [ENG · Deterministischen Movement Intent-/Transition-Resolver entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/MOV.md#eng-3abe4eb1) · [NEM · Jump Intent, Coyote, Landing Jump und Vertical Profile vereinheitlichen](#nem-88ef53ca) · [ENG · Desired Motion / Resolved Collision als generischen Character-Vertrag schneiden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-e8930e09)

**Direkte Folgeaufgaben**  [NEM · GPL-P06c · Bestehende Movement-Abilities schrittweise an gemeinsamen GPL-Lifecycle anbinden](GPL.md#nem-87322bb4)

Bestand / Quellcode: MovementSystem.cpp L192–251: HoloStep-Release 0,90 m forward +0,18 m right +1,47 m Höhe; velocity player −8,5 forward −2,5 right −23 y; Support Radius 0,50 m, max flight age 0,20 s. Kontakt vor Facility-Collision. MOV-F08.

Technische Umsetzung: Release, Charge, Flugbahn, Kontakt, Cancel und Launch als eigene Ability. Relative crossing auf bestätigtem swept feet path auswerten, bei Kollision/Traversal invalidieren. Subtick-Restintegration als separaten Kandidaten testen, nicht als Refactor; erhaltene Lore-/Animation-Cues über Event IDs.

Abnahme:

- [ ] MOV-T10: Wand-, Decken-, Boden- und Mantle-Kollision während HoloStep <!-- 2a1b5a1f-db35-5a3f-b704-af23fee30c56 -->
- [ ] Crossing-Interpolation, Radius und Age-Grenzen reproduzieren <!-- ef84d36e-2025-57a6-b704-564899866726 -->
- [ ] Verbrauch und Refresh von Double Jump einmalig, Cancel-Policy explizit <!-- f10d93db-8b4e-5d4a-8902-8f5103290cec -->
- [ ] Optionaler Rest-Tick-Launch gegen akzeptierte Replays und Owner prüfen <!-- 562fd448-24d4-552c-b623-679809c15cad -->
- [ ] Headless ohne Animations-/Render-Assets dieselbe Ability-Simulation <!-- ea570c65-5dd8-591c-b497-0cc2c9d09a7a -->

Abhängigkeiten: MOV-02 · MOV-P08a · MovementSystem mechanisch in Locomotion-/Ability-Module teilen; MOV-02 · Deterministischen Movement Intent-/Transition-Resolver entwickeln; MOV-04 · Jump Intent, Coyote, Landing Jump und Vertical Profile vereinheitlichen; PHY-04 · Desired Motion / Resolved Collision als generischen Character-Vertrag schneiden

Status: geplant; kein neuer Implementierungs-/Build-/Hardware-Nachweis. Audit-Basis Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Nemisis 2abcee7e51987c221c7bb60c9b6f2874d54ce116 (05.12.2026).

**GPL-Consumer-Vertrag (06.12.2026, geplant):** HoloStep bleibt MOV-Consumer; Activation/Cancel/Identity mit GPL-Vertrag koppeln, vorhandenes Feel-Gate erhalten.

**Weitere Teilschritte**

- [ ] HoloStep bleibt MOV-Consumer; Activation/Cancel/Identity mit GPL-Vertrag koppeln, vorhandenes Feel-Gate erhalten. <!-- 037e7282-bc6a-551f-acc5-c7814aa95458 -->

`e3422e53-68e5-59b7-9bcc-8d935d98cc9c` · `Nemisis` · `movement` · `motor` · `MOV-04` · `aaa-plan`
<!-- Nexus 8ba676de-bb18-5d3d-bda5-7acf72e1b385 | 2026-12-05T18:16:44.732Z | 2026-12-06T10:18:02.646Z -->

<a name="nem-9a71f2a1"></a>

## NEM · P0 | MOV-04 · Bestätigte Stance Height und Landing Events in Nemisis übernehmen

**Offen** · Priorität `high` · Stufe 18 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [NEM · MOV-P04 · Support, Locomotion, Stance, Traversal und Ability State entkoppeln](#nem-386832c1) · [NEM · Jump Intent, Coyote, Landing Jump und Vertical Profile vereinheitlichen](#nem-88ef53ca) · [ENG · PHY-P02b · Gemeinsame Stance- und Stand-up-Clearance implementieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-75b2a527)

**Direkte Folgeaufgaben**  [NEM · MOV-P08c · Slide, Rampen-Gravity, Carving und Exit Policies modularisieren](#nem-a85f25a0) · [NEM · Mantle- und Vault-Profile mit Momentum-preserving Exit evaluieren](#nem-7e765a3f) · [NEM · Camera Feel, FOV/ADS und Reduced-Motion Profile ausbauen](#nem-92a725c2) · [NEM · SRV-P05b · Gameplay Eye Geometry von Camera Presentation isolieren](SRV.md#nem-666daea3) · [NEM · AUD-P07b · Footstep- und Landing-Cues mit Surface und bestätigter Intensität verbinden](AUD.md#nem-cff70c1c)

Bestand / Quellcode: FacilityMotor.cpp prüft canStandFromCrouch außer Sliding; GreyboxCollision.hpp 1,80/1,33 m, radius 0,42; Engine crouchedHeight 1,20. LandingImpact.hpp 8,5 m/s, max recovery 0,16 s, control scale 0,68.

Technische Umsetzung: Vorhandene PHY-01 Stance Clearance konsumieren. Desired Stance, confirmed height/fraction, blocker reason und feet origin; Camera, Hitbox und Animation erhalten bestätigte Daten. Landing Severity aus relativer Aufprallgeschwindigkeit, separate Präsentation; keine doppelte Physik.

Abnahme:

- [ ] Slide-Ende unter niedrigem Dach und schräge Decke <!-- 5f0c6bbe-dcbe-5c57-a4ea-a5a9ce97a78e -->
- [ ] Stand-Up während Landing, Crouch Release und Respawn <!-- f245fb44-911f-5a0f-ad92-087466626b68 -->
- [ ] Kamera-/Hitbox-Höhe entspricht bestätigter Capsule; visuelle Offsets getrennt <!-- 7c9e0590-94bd-52da-91ed-3d818ceb6442 -->
- [ ] Landing-to-Slide bei verschiedenen Supports; Hard Landing Recovery prüfen <!-- b0e74be1-8142-5df2-b846-bef71c769feb -->
- [ ] Keine unzulässige Clearance, keine zusätzliche Engine-Shape-API <!-- 9b733783-e268-5fd5-bf3b-769ef9dd69cc -->

Abhängigkeiten: MOV-02 · MOV-P04 · Support, Locomotion, Stance, Traversal und Ability State entkoppeln; MOV-04 · Jump Intent, Coyote, Landing Jump und Vertical Profile vereinheitlichen; PHY-01 · PHY-P02b · Gemeinsame Stance- und Stand-up-Clearance implementieren

Status: geplant; kein neuer Implementierungs-/Build-/Hardware-Nachweis. Audit-Basis Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Nemisis 2abcee7e51987c221c7bb60c9b6f2874d54ce116 (05.12.2026).

**AUD-Integration (06.12.2026; offen):** Bestätigten Landing Impact und Support Surface vor Velocity Clip für AUD-Consumer publizieren.
Kanonische Audio-Consumer: NEM · P1 | AUD-07 · AUD-P07b · Footstep- und Landing-Cues mit Surface und bestätigter Intensität verbinden (Task cff70c1c-8783-5489-8bad-687ab9e65717). Bestehende fachliche Ownership und Status unverändert; dies ist keine zusätzliche harte Voraussetzung für frühere Teilabnahmen.

**Weitere Teilschritte**

- [ ] AUD-Integration: Bestätigten Landing Impact und Support Surface vor Velocity Clip für AUD-Consumer publizieren. <!-- a3c9c1d2-f961-517d-84b7-17e3c5a2f02b -->

`9a71f2a1-bc27-5dc8-9bb0-9455bf98efe9` · `Nemisis` · `movement` · `motor` · `MOV-04` · `aaa-plan`
<!-- Nexus 873a723a-6f0f-598d-8a7e-333d3fd86442 | 2026-12-05T18:16:44.732Z | 2026-12-06T16:09:41.713Z -->

<a name="nem-a85f25a0"></a>

## NEM · P1 | MOV-05 · MOV-P08c · Slide, Rampen-Gravity, Carving und Exit Policies modularisieren

**Offen** · Priorität `mid` · Stufe 19 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [NEM · MOV-P04 · Support, Locomotion, Stance, Traversal und Ability State entkoppeln](#nem-386832c1) · [NEM · Bestätigte Stance Height und Landing Events in Nemisis übernehmen](#nem-9a71f2a1) · [NEM · MOV-P03c · Gemeinsame PHY Contact Response im Game konsumieren](#nem-dbaaf5be) · [ENG · Air Acceleration, Counter Control und Momentum-Retention-Profile evaluieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/MOV.md#eng-042e8d11) · [ENG · Physics Material Registry und Surface Response aus AST anbinden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-df81c9b9)

**Direkte Folgeaufgaben**  [NEM · Movement Production Acceptance mit Input-, Camera-, Match- und Owner-Gates abnehmen](#nem-9c8f3d71) · [NEM · GPL-P06c · Bestehende Movement-Abilities schrittweise an gemeinsamen GPL-Lifecycle anbinden](GPL.md#nem-87322bb4)

Bestand / Quellcode: tryBeginBufferedSlide + simulate; SlideDynamics.cpp projiziert Gravity horizontal auf Support. Entry 4,2, Impulse 2,6, cap 11,5, friction 7, steering 8, end 4, duration 0,9 s, jump boost 2,5, cooldown 0,25 s.

Technische Umsetzung: Slide Ability mit Entry aus realem Momentum, Steering/Braking, Surface response, slope acceleration und bestätigtem Exit. Keine eigenständige Surface Registry. Slide-to-Jump und buffered Landing erhalten; bei Exit Stance nicht automatisch auf Standing setzen.

Abnahme:

- [ ] Entry-Speed/Impulse/Cap, Slide Distance und Dauer analytisch + diskret vergleichen <!-- db238fa3-4a65-5844-ad4a-ac40a4628f9e -->
- [ ] Flach, bergauf/bergab und Low-Traction mit Surface-Type aus PHY <!-- fe48e1c6-7614-54e5-8116-79a6ce47ab55 -->
- [ ] Steering, Backwards Braking und tangentiale Wandkontakte <!-- e84f50a7-4a2b-552d-8558-bad0a4706b35 -->
- [ ] Slide Jump/Slide-to-Sprint und Landebuffer ohne ungewollte Tempoeinbuße <!-- e777bf51-c4b8-5d79-800b-61a5bb7998ed -->
- [ ] Exit bei Support Loss, niedriger Decke und Cooldown-Grenze <!-- 98f712bf-d80b-5cdf-9b55-5fbe44e935c5 -->

Abhängigkeiten: MOV-02 · MOV-P04 · Support, Locomotion, Stance, Traversal und Ability State entkoppeln; MOV-04 · Bestätigte Stance Height und Landing Events in Nemisis übernehmen; MOV-01 · MOV-P03c · Gemeinsame PHY Contact Response im Game konsumieren; MOV-03 · Air Acceleration, Counter Control und Momentum-Retention-Profile evaluieren; PHY-07 · Physics Material Registry und Surface Response aus AST anbinden

Status: geplant; kein neuer Implementierungs-/Build-/Hardware-Nachweis. Audit-Basis Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Nemisis 2abcee7e51987c221c7bb60c9b6f2874d54ce116 (05.12.2026).

`a85f25a0-978e-5342-9c38-451a00c38ea5` · `Nemisis` · `movement` · `motor` · `MOV-05` · `aaa-plan`
<!-- Nexus a0bb049e-fdd3-5ea7-babf-bc19d88dabd7 | 2026-12-05T18:16:44.732Z | 2026-12-05T18:16:44.732Z -->

<a name="nem-815664c6"></a>

## NEM · P0 | MOV-05 · Dash Ability Duration, Richtung, Impuls und Ground/Air-Policy finalisieren

**Offen** · Priorität `high` · Stufe 18 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [NEM · MOV-P04 · Support, Locomotion, Stance, Traversal und Ability State entkoppeln](#nem-386832c1) · [NEM · MOV-P03a · Speed Cap vor Displacement und Dash-Facing absichern](#nem-9036edb2) · [ENG · Deterministischen Movement Intent-/Transition-Resolver entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/MOV.md#eng-3abe4eb1)

**Direkte Folgeaufgaben**  [NEM · Movement Production Acceptance mit Input-, Camera-, Match- und Owner-Gates abnehmen](#nem-9c8f3d71) · [NEM · GPL-P06c · Bestehende Movement-Abilities schrittweise an gemeinsamen GPL-Lifecycle anbinden](GPL.md#nem-87322bb4)

Bestand / Quellcode: MovementSystem.cpp: Dash impulse 9, duration 0,18 s, cooldown 0,8 s, steering 3; Dashing wird bei Legacy Floor oder Facility Support/kein Support vorzeitig verlassen. MOV-F03/F04/F12.

Technische Umsetzung: Nach Cap-/State-Fix getrennte Dash Active Phase; konfigurierbare Direction/Momentum/Collision/Cancel Policy. Ground-/Air-Dash, jump/slide interaction und Cooldown klar festlegen. Existierende Mechanik nicht pauschal schneller machen.

Abnahme:

- [ ] MOV-T02/T03/T04/T05 gegen neue State-Matrix wiederholen <!-- 3b7d1f79-a954-5698-b162-1a7b4b090188 -->
- [ ] Dash Duration über Boden, Luft und Landing; Cooldown genau einmal <!-- 168d081f-178c-51f6-82aa-365dd73e23b9 -->
- [ ] Wall impact und mehrfacher Input während Cooldown <!-- 764d3159-2ab5-5a36-a69c-b2dd70f5e72e -->
- [ ] Steering und Momentum-Cap vor Integration; kein falscher Ground Jump <!-- 66a8c3eb-0550-591a-8bf7-c43a64edba7e -->
- [ ] Online replay und Präsentations-Start/Ende stimmen überein <!-- 0c4f2c6e-f5df-5c76-ad2b-cb9504e3279b -->

Abhängigkeiten: MOV-02 · MOV-P04 · Support, Locomotion, Stance, Traversal und Ability State entkoppeln; MOV-01 · MOV-P03a · Speed Cap vor Displacement und Dash-Facing absichern; MOV-02 · Deterministischen Movement Intent-/Transition-Resolver entwickeln

Status: geplant; kein neuer Implementierungs-/Build-/Hardware-Nachweis. Audit-Basis Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Nemisis 2abcee7e51987c221c7bb60c9b6f2874d54ce116 (05.12.2026).

`815664c6-b3fd-5801-8da0-848ed147452f` · `Nemisis` · `movement` · `motor` · `MOV-05` · `aaa-plan`
<!-- Nexus b95ef430-7f6a-51ae-b69b-928cff80950c | 2026-12-05T18:16:44.732Z | 2026-12-05T18:16:44.732Z -->

<a name="nem-d06cc21a"></a>

## NEM · P1 | MOV-05 · MOV-P08d · Wallrun Contact Frame, Continuity und Wall Jump Policy

**Offen** · Priorität `mid` · Stufe 18 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [NEM · MOV-P04 · Support, Locomotion, Stance, Traversal und Ability State entkoppeln](#nem-386832c1) · [ENG · Deterministischen Movement Intent-/Transition-Resolver entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/MOV.md#eng-3abe4eb1) · [NEM · MOV-P03c · Gemeinsame PHY Contact Response im Game konsumieren](#nem-dbaaf5be) · [ENG · Ground State, Slope-Transitions und Shape-Cast Ground Snap vereinheitlichen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-ec1ebfae) · [ENG · Moving-/Rotating-Support mit Start-/Target-Pose und lokalen Anchors](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-e4f9a8ba)

**Direkte Folgeaufgaben**  [NEM · Movement Production Acceptance mit Input-, Camera-, Match- und Owner-Gates abnehmen](#nem-9c8f3d71) · [NEM · GPL-P06c · Bestehende Movement-Abilities schrittweise an gemeinsamen GPL-Lifecycle anbinden](GPL.md#nem-87322bb4)

Bestand / Quellcode: applyWallRunContact L625–689: Welt-Y ≥0,35, target 8,2, cap 10,6, entry 4, outward 1,35, vertical −0,35, duration 1,35 s, grace 0,12, detach 0,16. Wallrun/Walljump setzt hasDoubleJump=true. MOV-F09.

Technische Umsetzung: Contact Frame (stable collider/subshape, normal, tangent, support anchor/velocity, distance, traversal flags); relative Ground Clearance statt World-Y, Hysteresis bei Segmentübergängen, eindeutige detach/re-entry reason. Wall Jump übernimmt definierte Tangentialgeschwindigkeit; Refresh- und Momentum-Regel Owner-reviewen.

Abnahme:

- [ ] MOV-T09: identische Wände bei y=0, höherer Etage und negativem Welt-Y <!-- a9f81f01-4d7f-5eb1-9787-ca230d05dca9 -->
- [ ] Mirrored panels, Winkelübergang, Grace, Detach und zweite blockierende Wand <!-- e4d7a683-79df-520c-b3ae-c0a1d1ea122f -->
- [ ] Wall Jump Velocity und Charge-Refresh-Regel messen <!-- db0dc927-12e9-5c7c-8bb8-3810ac728354 -->
- [ ] Contact discontinuity, support velocity und ground clearance validieren <!-- 3c761c84-a107-5211-803c-f02b30b9a608 -->
- [ ] Animation/Cues nur aus bestätigtem Wallrun Entry/Exit <!-- 7510791a-30c8-57fb-870a-4e49a25bdf91 -->

Abhängigkeiten: MOV-02 · MOV-P04 · Support, Locomotion, Stance, Traversal und Ability State entkoppeln; MOV-02 · Deterministischen Movement Intent-/Transition-Resolver entwickeln; MOV-01 · MOV-P03c · Gemeinsame PHY Contact Response im Game konsumieren; PHY-05 · Ground State, Slope-Transitions und Shape-Cast Ground Snap vereinheitlichen; PHY-05 · Moving-/Rotating-Support mit Start-/Target-Pose und lokalen Anchors

Status: geplant; kein neuer Implementierungs-/Build-/Hardware-Nachweis. Audit-Basis Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Nemisis 2abcee7e51987c221c7bb60c9b6f2874d54ce116 (05.12.2026).

`d06cc21a-fa27-59c3-8392-250385e524ac` · `Nemisis` · `movement` · `motor` · `MOV-05` · `aaa-plan`
<!-- Nexus 474df544-f1b8-5251-bf4a-d0eaa9c02eee | 2026-12-05T18:16:44.732Z | 2026-12-05T18:16:44.732Z -->

<a name="nem-7e765a3f"></a>

## NEM · P1 | MOV-06 · Mantle- und Vault-Profile mit Momentum-preserving Exit evaluieren

**Offen** · Priorität `mid` · Stufe 19 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · Typisierte Traversal Candidates, Motion Curves und sichere Entry/Exit Contracts entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/MOV.md#eng-4df24cd6) · [ENG · Deterministischen Movement Intent-/Transition-Resolver entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/MOV.md#eng-3abe4eb1) · [NEM · MOV-P04 · Support, Locomotion, Stance, Traversal und Ability State entkoppeln](#nem-386832c1) · [NEM · Bestätigte Stance Height und Landing Events in Nemisis übernehmen](#nem-9a71f2a1)

**Direkte Folgeaufgaben**  [NEM · Movement Production Acceptance mit Input-, Camera-, Match- und Owner-Gates abnehmen](#nem-9c8f3d71) · [NEM · ANM-P05e · Nemisis Locomotion-/Traversal-Pose-Policy an Movement States anbinden](ANM.md#nem-94bc8fab)

Bestand / Quellcode: Mantle: range 1,25 m, height 1,4 m, duration 0,22 s, 2-phase smoothstep; Abschluss setzt velocity zunächst 0. FacilityMotor prüft zweigeteilte Sweeps. Vault ist nicht als eigener Modus nachgewiesen.

Technische Umsetzung: Vorhandenen Mantle auf generischen Traversal-Vertrag migrieren. Optionalen Vault-Pilot für niedrige Hindernisse mit kontrolliertem Exit Momentum und eigener Entry Policy bauen. Abbruchzustand, Support und Ability-Charge sauber finalisieren. Keine neue Animation als Voraussetzung für gültige Bewegung.

Abnahme:

- [ ] Legacy-Mantle und geblockter Ausstieg an realer Dev-Range-Kante <!-- fd440210-ecf6-5d48-b007-8a4b77cfd6bf -->
- [ ] Vault nur bei validiertem Candidate, ausreichender Landefläche und Clearance <!-- 7343ea5e-6c2f-50ec-b9b9-e7b51b7c4d5e -->
- [ ] Approach/Reach/Lift/Transfer/Exit und Momentum-Verlauf aufzeichnen <!-- 01f40080-91bb-5505-92d5-1bfe55bba300 -->
- [ ] Animation/IK greifen auf bestätigte Traversal Events zu <!-- 2b7e1d5e-dfac-50b5-b984-c71a2663dcc7 -->
- [ ] Owner-Freigabe für Vault, Exit Momentum und konkurrierende Jump-Intents <!-- b5f7e6d5-6c99-5745-ab13-fba0b6870fa2 -->

Abhängigkeiten: MOV-06 · Typisierte Traversal Candidates, Motion Curves und sichere Entry/Exit Contracts entwickeln; MOV-02 · Deterministischen Movement Intent-/Transition-Resolver entwickeln; MOV-02 · MOV-P04 · Support, Locomotion, Stance, Traversal und Ability State entkoppeln; MOV-04 · Bestätigte Stance Height und Landing Events in Nemisis übernehmen

Status: geplant; kein neuer Implementierungs-/Build-/Hardware-Nachweis. Audit-Basis Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Nemisis 2abcee7e51987c221c7bb60c9b6f2874d54ce116 (05.12.2026).

`7e765a3f-6c94-55f4-851a-db968c9a12de` · `Nemisis` · `movement` · `motor` · `MOV-06` · `aaa-plan`
<!-- Nexus c8a6c927-7b32-5d7d-867c-4043b7cd6216 | 2026-12-05T18:16:44.732Z | 2026-12-05T18:16:44.732Z -->

<a name="nem-03135b37"></a>

## NEM · P0 | MOV-07 · MOV-P05 · Nemisis Sprint/Tactical Sprint, Slide/Dash und Settings wirksam anbinden

**Offen** · Priorität `high` · Stufe 16 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · Versionierte Input Action Assets, Modifier, Trigger und Context Stack entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/MOV.md#eng-24f98d81) · [ENG · Deterministischen Movement Intent-/Transition-Resolver entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/MOV.md#eng-3abe4eb1)

**Direkte Folgeaufgaben**  [NEM · MOV-P02b · Game Command Timeline auf Event-Sequenzen migrieren](#nem-649efa77)

Bestand / Quellcode: InputBindings.cpp bindet beide sprint actions an LeftShift bzw. LeftStick; JSON tactical_sprint LeftShiftDoubleTap, Space=Jump/DoubleJump/Mantle, B=Dash+Slide. GameApp::applyConfig("input") lädt nur GameSettings. MOV-F02/F18.

Technische Umsetzung: Defaults/Benutzer-Overrides in Action Assets migrieren. Sprint vs. Tactical Sprint mit definierter Double-Tap/Toggle-Policy; kontextabhängige Jump/Dash/Slide Intents statt mehrere unabhängige physische Presses. HoldToSprint/ToggleAds wirklich konsumieren, Settings-UI benennt nicht implementierte Aim-Assist-Optionen korrekt; keine Aim-Assist-Implementierung ohne separate Fairnessentscheidung.

Abnahme:

- [ ] MOV-T01: single shift vs double tap ergibt 7,4 bzw. 8,6 m/s bei Legacy-Tuning <!-- 08205f39-8144-5a0d-bd01-15a702228c6d -->
- [ ] Keyboard und Gamepad B/Space/A mit eindeutigem Intent Resolver <!-- 13f93525-b805-576c-9b8a-08bf1f22eb0a -->
- [ ] Rebind, Reset Default und persistierte Settings Roundtrip <!-- 94917861-e045-51e4-8c3f-5baf3681c1c7 -->
- [ ] Menu Confirm / Fire Release guard und Context-Switch Regression <!-- 430c9efd-833a-53b3-a1b9-83e95ab00984 -->
- [ ] Aim-Assist-Verfügbarkeit getrennt von bloß gespeicherten Settings prüfen <!-- 76e91116-d750-56cc-9ef3-162ebb505533 -->

Abhängigkeiten: MOV-07 · Versionierte Input Action Assets, Modifier, Trigger und Context Stack entwickeln; MOV-02 · Deterministischen Movement Intent-/Transition-Resolver entwickeln

Status: geplant; kein neuer Implementierungs-/Build-/Hardware-Nachweis. Audit-Basis Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Nemisis 2abcee7e51987c221c7bb60c9b6f2874d54ce116 (05.12.2026).

`03135b37-0f92-53d7-a7a1-0c3ea04cd7b4` · `Nemisis` · `movement` · `input` · `MOV-07` · `aaa-plan`
<!-- Nexus d9e3ec7a-d136-55d5-8f3e-104ade5a9d4a | 2026-12-05T18:16:44.732Z | 2026-12-05T18:16:44.732Z -->

<a name="nem-649efa77"></a>

## NEM · P0 | MOV-07 · MOV-P02b · Game Command Timeline auf Event-Sequenzen migrieren

**Offen** · Priorität `high` · Stufe 17 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · MOV-P02a · Timestamped Input Event Queue, Device IDs und Clock Mapping entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/MOV.md#eng-068eeb14) · [ENG · Versionierte Input Action Assets, Modifier, Trigger und Context Stack entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/MOV.md#eng-24f98d81) · [NEM · MOV-P05 · Nemisis Sprint/Tactical Sprint, Slide/Dash und Settings wirksam anbinden](#nem-03135b37) · [ENG · Radiale Deadzones, Response Curves und tickrate-unabhängigen Stick Look einführen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/MOV.md#eng-b6ebd5dd)

**Direkte Folgeaufgaben**  [NEM · MOV-P09a · Predicted Aim und High-frequency Presentation Look trennen](#nem-62b6d493) · [NEM · NET-P02b · Match Command Gaps und Pending-Queue-Recovery korrigieren](NET.md#nem-dbe38394) · [ENG · GPL-P06b · Deterministische Action Arbitration und Channel-Policies definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-0f15489b)

Bestand / Quellcode: GameplayInputBuffer.cpp erfasst bool-OR, MouseDelta sum, stickPerTick; consumeTick konsumiert alle pending mouse deltas und edges beim ersten Tick, held aus latest actions.

Technische Umsetzung: Event-Zeitfenster pro Tick und eindeutige Cursors; kurze Eingaben auch ohne Render-Tick erhalten, mehrere physische Presses explizit serialisierbar oder begrenzt als definierte Intents. Keine Wiederverwendung des neuesten held state rückwirkend für alle Catch-up-Ticks. Lastest-slot-wins nur bewusst erhalten.

Abnahme:

- [ ] MOV-T11: geordnete zwei Presses und Press/Release im selben Renderframe <!-- 2f198348-5c1d-52c4-a566-1c091896fae2 -->
- [ ] Mouse counts exact-once bei 30–240 FPS und hitches <!-- 5c57002d-e190-5340-8a7d-215bbff8634d -->
- [ ] Held/edge/fire-tap/slot semantics getrennt testen <!-- 76d99e0f-f7ea-5738-9e49-cc4e12a85b99 -->
- [ ] Input Epoch bei menu, spawn, pause, disconnect; keine alten events <!-- 72f13927-4b07-53b9-8e12-6f1c586b339f -->
- [ ] Command timestamps/sequence und bounded overflow für späteres NET dokumentieren <!-- d7bebc23-97d8-5401-b9ee-b79f3e693445 -->

Abhängigkeiten: MOV-07 · MOV-P02a · Timestamped Input Event Queue, Device IDs und Clock Mapping entwickeln; MOV-07 · Versionierte Input Action Assets, Modifier, Trigger und Context Stack entwickeln; MOV-07 · MOV-P05 · Nemisis Sprint/Tactical Sprint, Slide/Dash und Settings wirksam anbinden; MOV-07 · Radiale Deadzones, Response Curves und tickrate-unabhängigen Stick Look einführen

Status: geplant; kein neuer Implementierungs-/Build-/Hardware-Nachweis. Audit-Basis Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Nemisis 2abcee7e51987c221c7bb60c9b6f2874d54ce116 (05.12.2026).

NET-Integration (06.12.2026): NET-01: Input Event IDs und Command Timeline als gemeinsamer MOV-Vertrag. Transport-/Apply-/Skip-ACK gehören NET.

**Weitere Teilschritte**

- [ ] NET: Command-ID und konsumierte Input Event Sequence eindeutig an NET weitergeben <!-- d18b28fc-e050-5fc0-b8ef-2cae51c48a31 -->

`649efa77-49f5-5e1a-a28d-846c20cb21c7` · `Nemisis` · `movement` · `input` · `MOV-07` · `aaa-plan`
<!-- Nexus ae4169bd-33ed-5b5e-ab56-7606b8b359f0 | 2026-12-05T18:16:44.732Z | 2026-12-05T23:25:06.380Z -->

<a name="nem-62b6d493"></a>

## NEM · P0 | MOV-08 · MOV-P09a · Predicted Aim und High-frequency Presentation Look trennen

**Offen** · Priorität `high` · Stufe 18 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · MOV-P02c · Pre-Simulation-Input-Phase und Catch-up-Timing-Vertrag integrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/MOV.md#eng-eef2b91b) · [NEM · MOV-P02b · Game Command Timeline auf Event-Sequenzen migrieren](#nem-649efa77)

**Direkte Folgeaufgaben**  [NEM · MOV-P09b · Collision-aware Camera Travel und visuelle Reconciliation verbessern](#nem-6c46614c) · [NEM · ANM-P06c · Gemeinsame Body-/Arms-/Eye-/Equipment Pose Publication konsolidieren](ANM.md#nem-99a2caad)

Bestand / Quellcode: GameApp::onFixedTick wendet applyLook an; PlayerCameraRig::updateCameraRig folgt authoredView sofort, glättet nur kosmetische offsets; onFrame pollt neues Look, aber kein genereller late-look path. MOV-F10.

Technische Umsetzung: Authoritative/predicted AimView, pending unconsumed local Look, cosmetic layer mit sequence cursors. Präsentation aus aktueller predicted view + tatsächlich noch nicht konsumierten Look-Deltas bilden (Pitch Clamp mit ordered events, kein doppeltes Addieren). Late update vor Render Extraction; Gameplay aim und Reticle/optische Kohärenz prüfen.

Abnahme:

- [ ] MOV-T16: pending delta erscheint in Presentation, nächster Tick konsumiert exakt einmal <!-- 80d513e3-aec2-52ba-9cfa-62447ef9f57e -->
- [ ] Pitch clamp, wrap ±180°, schnelle Richtungswechsel und ADS timing <!-- f545b65f-157c-5be6-97f4-312a42b5e631 -->
- [ ] Reconciliation/respawn/focus epoch ohne doppelte Rotation <!-- a57d0fd2-7914-5573-8ab7-ec1e2c1be24d -->
- [ ] 165/240-FPS Look Trace vs 60-Hz tick, Software- und reale Latenzmessung <!-- 81c44c8a-dee2-562b-bbab-9089c75047df -->
- [ ] Keine zusätzliche Mouse Smoothing der eigentlichen Aim Rotation <!-- a3f81222-b33d-5e05-8ae5-b40d03c9dbb0 -->

Abhängigkeiten: MOV-08 · MOV-P02c · Pre-Simulation-Input-Phase und Catch-up-Timing-Vertrag integrieren; MOV-07 · MOV-P02b · Game Command Timeline auf Event-Sequenzen migrieren

Status: geplant; kein neuer Implementierungs-/Build-/Hardware-Nachweis. Audit-Basis Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Nemisis 2abcee7e51987c221c7bb60c9b6f2874d54ce116 (05.12.2026).

**ANM Consumer-Ergänzung · 06.12.2026:** ANM: high-frequency predicted look bleibt unabhängig vom vollständigen Skeletal Evaluate; anatomical eye und cosmetic pose nur Presentation, Gameplay Aim getrennt.

**Weitere Teilschritte**

- [ ] ANM: high-frequency predicted look bleibt unabhängig vom vollständigen Skeletal Evaluate; anatomical eye und cosmetic pose nur Presentation, Gameplay Aim getrennt. <!-- 6712ccaa-5939-5c2d-8b2f-c8d68235370a -->

`62b6d493-a2df-5b4c-9daf-335289abde9a` · `Nemisis` · `movement` · `input` · `MOV-08` · `aaa-plan`
<!-- Nexus d595af00-1155-583d-abe0-a8173d705fa9 | 2026-12-05T18:16:44.732Z | 2026-12-06T07:47:03.744Z -->

<a name="nem-6c46614c"></a>

## NEM · P1 | MOV-08 · MOV-P09b · Collision-aware Camera Travel und visuelle Reconciliation verbessern

**Offen** · Priorität `mid` · Stufe 19 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [NEM · MOV-P09a · Predicted Aim und High-frequency Presentation Look trennen](#nem-62b6d493) · [ENG · Desired Motion / Resolved Collision als generischen Character-Vertrag schneiden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-e8930e09) · [ENG · Multi-Plane Sweep-and-Slide und bounded Contact Recovery stabilisieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-6e50306f) · [ENG · First-/Third-Person Rendering und Skinning-Presentation optimieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/RND.md#eng-f7ba1998)

**Direkte Folgeaufgaben**  [NEM · Camera Feel, FOV/ADS und Reduced-Motion Profile ausbauen](#nem-92a725c2) · [NEM · NET-P07b · Match Prediction auf gemeinsame Replay-/ACK-Verträge migrieren](NET.md#nem-5043cff8) · [NEM · SRV-P05b · Gameplay Eye Geometry von Camera Presentation isolieren](SRV.md#nem-666daea3) · [NEM · ANM-P06c · Gemeinsame Body-/Arms-/Eye-/Equipment Pose Publication konsolidieren](ANM.md#nem-99a2caad)

Bestand / Quellcode: PlayerCameraRig.cpp L202–225 confirmedCameraTravel nur gerades ground/slide segment ohne hit/step/ramp/stance change, travel ≤0,5 m; offset=(alpha−1)*travel. GameApp nutzt dies nur unter bestimmten Rig/Match-Conditions.

Technische Umsetzung: Sichere lokale Presentation Timeline; bestätigte Segmentpfade, keine Extrapolation durch Hindernisse. Kleine Correction Offsets nur visuell, große/invalid/teleport reset. Remote Snapshot Interpolation bleibt NET. RND Camera extraction und motion vectors an dieselbe Pose koppeln.

Abnahme:

- [ ] 165/240 Render samples pro 60-Hz movement; pose age und smoothness messen <!-- 326a48c1-dd6e-545e-8d49-ba0a6d5b6970 -->
- [ ] Stairs/ramp/air/traversal, low roof, wall stop und stance transition <!-- d1ae51cf-b6db-5cda-a047-0a817dbbf8dd -->
- [ ] Reconciliation correction darf Physics State nie zurückschreiben <!-- 7466b39b-fbc6-5d22-9029-e5b1fda544ad -->
- [ ] Respawn/teleport/map switch Camera reset <!-- fb6e3bad-dbf7-5935-afe1-41d5ef695e37 -->
- [ ] FP arms/world camera/reticle und RND frame extraction gleicher presentation state <!-- 00b3e286-6837-548e-9496-f59db7a5e475 -->

Abhängigkeiten: MOV-08 · MOV-P09a · Predicted Aim und High-frequency Presentation Look trennen; PHY-04 · Desired Motion / Resolved Collision als generischen Character-Vertrag schneiden; PHY-04 · Multi-Plane Sweep-and-Slide und bounded Contact Recovery stabilisieren; RND-06 · First-/Third-Person Rendering und Skinning-Presentation optimieren

Status: geplant; kein neuer Implementierungs-/Build-/Hardware-Nachweis. Audit-Basis Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Nemisis 2abcee7e51987c221c7bb60c9b6f2874d54ce116 (05.12.2026).

NET-Integration (06.12.2026): NET-05: Korrektur der autoritativen Simulation sofort; visueller Correction Offset bleibt bei MOV. Keine konkurrierende Camera-Smoothing-Technologie.

**Weitere Teilschritte**

- [ ] NET: Reconciliation-Trace, sichere Camera Correction und Life-Reset prüfen <!-- 8d7e86ff-3c43-5c1d-98a0-177629eb0f1c -->

`6c46614c-fc98-51e5-8ad2-20f093d01e7f` · `Nemisis` · `movement` · `input` · `MOV-08` · `aaa-plan`
<!-- Nexus ae4b84c9-777f-53b8-9ba4-caf89fde6a9c | 2026-12-05T18:16:44.732Z | 2026-12-05T23:25:06.380Z -->

<a name="nem-92a725c2"></a>

## NEM · P1 | MOV-08 · Camera Feel, FOV/ADS und Reduced-Motion Profile ausbauen

**Offen** · Priorität `mid` · Stufe 20 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [NEM · MOV-P09b · Collision-aware Camera Travel und visuelle Reconciliation verbessern](#nem-6c46614c) · [NEM · Bestätigte Stance Height und Landing Events in Nemisis übernehmen](#nem-9a71f2a1)

**Direkte Folgeaufgaben**  [NEM · Movement Production Acceptance mit Input-, Camera-, Match- und Owner-Gates abnehmen](#nem-9c8f3d71) · [NEM · AUD-P06d · Lokale Audio-Perspektive aus Camera-/Character-Vertrag publizieren](AUD.md#nem-58442889)

Bestand / Quellcode: CameraRigTuning: eye 1,65/1,18; base vFOV 74°, sprint +5/tactical +7, slide +3,5, dash +4, wallrun +3, air +1,25; ADS 0,82 Winkelziel. VisualMotionScale beeinflusst mehrere, aber nicht alle Effekte.

Technische Umsetzung: Authored Aim unverzögert, kosmetische Bob/Roll/Recoil/Sway/Landing/FOV je eigener Slider/Profile. Horizontal/vertical FOV und aspect ratio eindeutig, optics contract und reticle parity; bestätigtes Landing Event statt eigener unzuverlässiger Mode-Erkennung. Reduced Motion ohne Simulationseffekt.

Abnahme:

- [ ] FOV conversion und ADS profile bei 4:3/16:9/21:9 prüfen <!-- 98d35a4d-432a-5c37-a89b-28825f157cd4 -->
- [ ] Alle camera effects separat 0..allowed und reduced motion <!-- 032eb283-1dc2-5dd4-9006-e223132683e2 -->
- [ ] Eye height aus confirmed stance; landing kick nur einmal <!-- 5dd8b9ee-6e4b-5874-93f7-3b9dd2aa5dfd -->
- [ ] Recoil/reticle aim presentation in FP, Owner/Accessibility review <!-- c769486b-326a-5176-9282-f9ffd734e0d9 -->
- [ ] Alle Effekte aus/aktiv => gleiche Gameplay States und Query Origins <!-- 597bf1fa-5cde-5f5d-8bc9-9c791425383f -->

Abhängigkeiten: MOV-08 · MOV-P09b · Collision-aware Camera Travel und visuelle Reconciliation verbessern; MOV-04 · Bestätigte Stance Height und Landing Events in Nemisis übernehmen

Status: geplant; kein neuer Implementierungs-/Build-/Hardware-Nachweis. Audit-Basis Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Nemisis 2abcee7e51987c221c7bb60c9b6f2874d54ce116 (05.12.2026).

**AUD-Integration (06.12.2026; offen):** Audio Listener aus stabiler Eye Pose/Look-Richtung ableiten; Camera Bob/Shake-Policy explizit halten.
Kanonische Audio-Consumer: NEM · P1 | AUD-06 · AUD-P06d · Lokale Audio-Perspektive aus Camera-/Character-Vertrag publizieren (Task 58442889-1bdf-5388-9992-30c14dbb1950). Bestehende fachliche Ownership und Status unverändert; dies ist keine zusätzliche harte Voraussetzung für frühere Teilabnahmen.

**Weitere Teilschritte**

- [ ] AUD-Integration: Audio Listener aus stabiler Eye Pose/Look-Richtung ableiten; Camera Bob/Shake-Policy explizit halten. <!-- 6a0f39a8-127f-5b51-a64f-4bdfc9183c4f -->

`92a725c2-9eea-5830-8400-b9541daaed04` · `Nemisis` · `movement` · `input` · `MOV-08` · `aaa-plan`
<!-- Nexus 187f9301-f9be-5d97-b9a4-47dbf5d595b0 | 2026-12-05T18:16:44.732Z | 2026-12-06T16:09:41.713Z -->

<a name="nem-7f40aa9a"></a>

## NEM · P0 | MOV-09 · MOV-P07b · Gemeinsame Training-/Match-Profile und Compatibility Gate anbinden

**Offen** · Priorität `high` · Stufe 16 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · MOV-P07a · Versioniertes, validiertes Movement Profile Asset definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/MOV.md#eng-baf0d5d9)

**Direkte Folgeaufgaben**  [NEM · Kanonischen Movement State und vollständige Prediction Serialization migrieren](#nem-9b0d04d7) · [NEM · Match Compatibility Manifest und Ready-/Lifecycle-Integration](NET.md#nem-5f802b07) · [NEM · SRV-P05c · Expliziten Server Package Root und Gameplay-Manifest-Consumer anbinden](SRV.md#nem-1efc27fe) · [NEM · GPL-P01c · Gemeinsame Gameplay-Systeme aus GameApp und MatchArena extrahieren](GPL.md#nem-63d5e887) · [NEM · GPL-P09a · GPL Definition Closure in vorhandenes Match Compatibility Manifest integrieren](GPL.md#nem-ae86e681)

Bestand / Quellcode: GameApp lädt player_movement.json per ConfigRegistry; MatchArena konstruiert motor_ default, stepSeconds=1/60. LayoutFingerprint enthält Map-Geometrie/Spawn, nicht Movement Profile. MOV-F16.

Technische Umsetzung: Explizite gemeinsame, validierte Profile-Quelle in GameApp, MatchArena, PrivateMatch und server. Fingerprint aus profile/schema/tickrate/capsule/collision revision/ability params; Client mismatch ablehnen, live Match frozen. Development hot reload nur kontrolliert. Keine Änderung des bestehenden network protocol ohne koordinierte Migration.

Abnahme:

- [ ] MOV-T18: inkompatiblen Profile Hash vor Matchbeginn erkennen <!-- 17242f20-2e21-5c4d-bf1c-af497a4847b1 -->
- [ ] C++ 26 vs JSON 25 air counter bewusst auflösen und belegen <!-- 64b1375b-6e8c-5300-9546-81d43c39e9ec -->
- [ ] Training/Private/Online gleicher Input => gleicher State bei gleicher World/Profile <!-- a00ec226-5a6b-505a-90dd-f634e7f9ac7c -->
- [ ] User Sensitivity/Camera effects nicht in autoritativen Hash <!-- de81e341-3e59-5ea6-935f-578b1a420cdc -->
- [ ] Alte Protokollversion kontrolliert ablehnen/migrieren, NET-Gate dokumentieren <!-- ed43581e-c5cc-5b45-9974-cc22002f03c7 -->

Abhängigkeiten: MOV-09 · MOV-P07a · Versioniertes, validiertes Movement Profile Asset definieren

Status: geplant; kein neuer Implementierungs-/Build-/Hardware-Nachweis. Audit-Basis Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Nemisis 2abcee7e51987c221c7bb60c9b6f2874d54ce116 (05.12.2026).

NET-Integration (06.12.2026): NET-03: MOV Profile Fingerprint geht ins Match Compatibility Manifest; Training und Match verwenden denselben autoritativen Profilvertrag.

**SRV Consumer-Ergänzung · 06.12.2026:** SRV · Dedicated MatchArena lädt dasselbe validierte Gameplay/Movement-Profil wie Training/Prediction; Defaults/Prototype Registry nicht unbelegt als identisch markieren.

**GPL-Consumer-Vertrag (06.12.2026, geplant):** Training-/Match-Compatibility um GPL Definitions und identische beabsichtigte Policies ergänzen.

**Weitere Teilschritte**

- [ ] NET: Mismatch vor Ready/Playing erkennen, Mouse Sensitivity bleibt lokale Presentation/Input-Option <!-- e6370a29-6dff-5760-92fd-17fadab1765c -->
- [ ] SRV · Dedicated MatchArena lädt dasselbe validierte Gameplay/Movement-Profil wie Training/Prediction; Defaults/Prototype Registry nicht unbelegt als identisch markieren. <!-- dcb388d0-0905-50cb-aba0-583343a2e5ed -->
- [ ] Training-/Match-Compatibility um GPL Definitions und identische beabsichtigte Policies ergänzen. <!-- 24e3d30f-7772-52df-8650-9447f240453c -->

`7f40aa9a-30fd-5c25-b344-2c4a852c8ca3` · `Nemisis` · `movement` · `motor` · `MOV-09` · `aaa-plan`
<!-- Nexus 91c6fb1c-9bf1-5852-9957-337f90770017 | 2026-12-05T18:16:44.732Z | 2026-12-06T10:18:02.646Z -->

<a name="nem-9b0d04d7"></a>

## NEM · P0 | MOV-09 · Kanonischen Movement State und vollständige Prediction Serialization migrieren

**Offen** · Priorität `high` · Stufe 19 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [NEM · MOV-P04 · Support, Locomotion, Stance, Traversal und Ability State entkoppeln](#nem-386832c1) · [ENG · Deterministischen Movement Intent-/Transition-Resolver entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/MOV.md#eng-3abe4eb1) · [NEM · MOV-P07b · Gemeinsame Training-/Match-Profile und Compatibility Gate anbinden](#nem-7f40aa9a) · [ENG · Canonical Physics State, deterministische Hashes und historische Query-Snapshots](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-146543f4)

**Direkte Folgeaufgaben**  [ENG · Movement Events, Presentation Dedup und Animation-/Audio-Vertrag definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/MOV.md#eng-fc60e4e4) · [NEM · Movement Production Acceptance mit Input-, Camera-, Match- und Owner-Gates abnehmen](#nem-9c8f3d71) · [ENG · NET-P07a · Generisches Reconciliation-/Replay-Framework begrenzen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/NET.md#eng-259fd190) · [NEM · SRV-P06b · Nemisis advanceMatch an einen deterministischen Tick-Systemgraph anbinden](SRV.md#nem-b86f2ba5) · [ENG · SRV-P09b · Autoritativen Headless Replay Runner und Checkpoint-Contract entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-4d679af2) · [NEM · GPL-P09c · GPL-States und Events in vorhandene Prediction/Reconciliation integrieren](GPL.md#nem-b1abe8d7)

Bestand / Quellcode: SnapshotMessages.cpp speichert Basisteil, FacilityMatchCodec.cpp::visitTraversal ergänzt Timer/HoloStep/tech; FacilityMatchClient stellt Serverstate wieder her und replayt pending commands; PredictionHistory::reconcile ist Diagnose+Prune. MOV-F24.

Technische Umsetzung: Ein versioniertes Schema für alle Sim-relevanten Felder, support anchor/revision, consumed intent IDs, timers/ability, tick/profile hash. Remote Präsentationsdaten separat. Roundtrip-/new-field completeness tests. Pending queue full/input gap semantics mit NET definieren; keine zweite Replay-Engine und keine dekorativen Daten als Authority.

Abnahme:

- [ ] MOV-T17/T18: full state encode/decode + replay gleiche Entscheidungen <!-- 44b89c04-a729-5109-9f07-a62dc4fd7c7f -->
- [ ] Jedes neu hinzugefügte Sim-Feld im canonical serializer und hash abdecken <!-- 39de9081-61fc-5597-aba6-9d769e6ed5b5 -->
- [ ] Local diagnostics vs tatsächlichen Match replay separat testen <!-- a2900575-7e91-5779-8c9a-0616e60c2bbb -->
- [ ] 120 pending queue, delayed/gapped commands, ack/prune und respawn prüfen <!-- 39d5c133-713e-5e24-8761-3be73b61c79e -->
- [ ] 1200-byte packet contract und NET migration gemeinsam budgetieren <!-- c6c3ac4d-285d-5525-ba2d-da1ae77996d9 -->

Abhängigkeiten: MOV-02 · MOV-P04 · Support, Locomotion, Stance, Traversal und Ability State entkoppeln; MOV-02 · Deterministischen Movement Intent-/Transition-Resolver entwickeln; MOV-09 · MOV-P07b · Gemeinsame Training-/Match-Profile und Compatibility Gate anbinden; PHY-09 · Canonical Physics State, deterministische Hashes und historische Query-Snapshots

Status: geplant; kein neuer Implementierungs-/Build-/Hardware-Nachweis. Audit-Basis Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Nemisis 2abcee7e51987c221c7bb60c9b6f2874d54ce116 (05.12.2026).

NET-Integration (06.12.2026): NET-05: MOV canonical Movement State bleibt führend. NET ergänzt Connection/Life, Replay-/ACK- und Replication-Integration.

**Weitere Teilschritte**

- [ ] NET: Owner-State vollständig über Snapshot-/Delta-Roundtrip und Reconciliation prüfen <!-- 941637cb-dfad-5f05-89dc-fe10bbebab1f -->

`9b0d04d7-4e01-5256-907d-f11fff8d9d49` · `Nemisis` · `movement` · `motor` · `MOV-09` · `aaa-plan`
<!-- Nexus 26765d6c-d36a-5b7e-8dd5-4d0e6b6a5b1d | 2026-12-05T18:16:44.732Z | 2026-12-05T23:25:06.380Z -->

<a name="nem-9c8f3d71"></a>

## NEM · P0 | MOV-11 · Movement Production Acceptance mit Input-, Camera-, Match- und Owner-Gates abnehmen

**Offen** · Priorität `high` · Stufe 22 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [NEM · MOV-P08c · Slide, Rampen-Gravity, Carving und Exit Policies modularisieren](#nem-a85f25a0) · [NEM · Dash Ability Duration, Richtung, Impuls und Ground/Air-Policy finalisieren](#nem-815664c6) · [NEM · MOV-P08d · Wallrun Contact Frame, Continuity und Wall Jump Policy](#nem-d06cc21a) · [NEM · Mantle- und Vault-Profile mit Momentum-preserving Exit evaluieren](#nem-7e765a3f) · [NEM · Camera Feel, FOV/ADS und Reduced-Motion Profile ausbauen](#nem-92a725c2) · [NEM · Kanonischen Movement State und vollständige Prediction Serialization migrieren](#nem-9b0d04d7) · [ENG · Movement Events, Presentation Dedup und Animation-/Audio-Vertrag definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/MOV.md#eng-fc60e4e4) · [STU · MOV-P10b · Movement Laboratory, Replay Timeline und Profile A/B in Diagnostics](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/MOV.md#stu-cbbad4f3) · [STU · Input Mapping Editor, Deadzone-/Sensitivity-Preview und Context Diagnostics ergänzen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/MOV.md#stu-9d15007f) · [ENG · Physics Production Acceptance und Server-/Movement-/SDK-Gates abnehmen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-4082939a) · [NEM · Reproduzierbaren vollständigen Match-Test erstellen/prüfen](BASE.md#nem-7893fa02)

**Direkte Folgeaufgaben**  [NEM · NET-P10d · Match/WAN/Fairness- und Langzeit-Abnahme durchführen](NET.md#nem-ab36ad4a) · [NEM · ANM-P06e · Nemisis First-/Third-Person und 6v6 Animation Production Acceptance](ANM.md#nem-a0e561eb) · [NEM · AUD-P10f · Nemisis 6v6 Spatial-/Movement-Audio und Consumer-Abnahme durchführen](AUD.md#nem-253bc594)

Bestand / Quellcode: Bestehende Movement-/Input-/Camera-/Greybox- und Prediction-Tests sind Ausgangspunkt, nicht frisch ausgeführt. MOV-T01–18 plus Config/Device/queue cases. Keine automatische Freigabe höherer Tickrate.

Technische Umsetzung: Vollständige Regression, Software Input Latency und physische Input-to-Photon-Messung, echte Keyboard/Maus/Gamepad, 30/60/144/165/240 render, 60 baseline und 120/128 candidates; 12-player Match mit PHY/NET Gates. Hardware/Build/Map/Profile exact, P50/P95/P99 und first divergence. Owner-Spielgefühl separat.

Abnahme:

- [ ] Alle MOV-T01–18 und zusätzliche Regressionen mit reproduzierbaren Traces <!-- 542d5549-e4d6-52b3-9bcb-6c9eba53a58a -->
- [ ] P99-Ziele (Vorschlag) Input 0,10 ms/pump, policy 0,10 ms/tick, PHY 0,20 ms, camera 0,10 ms; keine Messung ohne Hardware <!-- f279e476-5bde-5f5d-a9e2-46145186628f -->
- [ ] Mouse counts/edges/ability dedup und same-build critical state parity <!-- d2a86c5a-201b-5f5d-828c-6f5db9143c13 -->
- [ ] Frame hitch, focus/disconnect, packet loss und 6v6; 60/120/128 getrennt bewerten <!-- 8820ac09-d601-53a5-810b-e942dea85d9f -->
- [ ] Native Studio/SDK/Consumer, reale Hardware und Owner-Akzeptanz separat dokumentieren <!-- 6cbf9d71-d752-50d8-85ea-749efeece741 -->

Abhängigkeiten: MOV-05 · MOV-P08c · Slide, Rampen-Gravity, Carving und Exit Policies modularisieren; MOV-05 · Dash Ability Duration, Richtung, Impuls und Ground/Air-Policy finalisieren; MOV-05 · MOV-P08d · Wallrun Contact Frame, Continuity und Wall Jump Policy; MOV-06 · Mantle- und Vault-Profile mit Momentum-preserving Exit evaluieren; MOV-08 · Camera Feel, FOV/ADS und Reduced-Motion Profile ausbauen; MOV-09 · Kanonischen Movement State und vollständige Prediction Serialization migrieren; MOV-09 · Movement Events, Presentation Dedup und Animation-/Audio-Vertrag definieren; MOV-10 · MOV-P10b · Movement Laboratory, Replay Timeline und Profile A/B in Diagnostics; MOV-10 · Input Mapping Editor, Deadzone-/Sensitivity-Preview und Context Diagnostics ergänzen; PHY-11 · Physics Production Acceptance und Server-/Movement-/SDK-Gates abnehmen; Reproduzierbaren vollständigen Match-Test erstellen/prüfen

Status: geplant; kein neuer Implementierungs-/Build-/Hardware-Nachweis. Audit-Basis Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Nemisis 2abcee7e51987c221c7bb60c9b6f2874d54ce116 (05.12.2026).

**AUD-Integration (06.12.2026; offen):** Movement-Acceptance um Loop-Cancel, Respawn und Audio-/Animation-Contact-Sync ergänzen.
Kanonische Audio-Consumer: NEM · P0 | AUD-12 · AUD-P10f · Nemisis 6v6 Spatial-/Movement-Audio und Consumer-Abnahme durchführen (Task 253bc594-2acc-51eb-b523-fce66f95b81a). Bestehende fachliche Ownership und Status unverändert; dies ist keine zusätzliche harte Voraussetzung für frühere Teilabnahmen.

**Weitere Teilschritte**

- [ ] AUD-Integration: Movement-Acceptance um Loop-Cancel, Respawn und Audio-/Animation-Contact-Sync ergänzen. <!-- 3c6db425-07e3-5f85-bc53-9f025b604a0c -->

`9c8f3d71-fe51-5d3c-af4f-58929efd1e50` · `Nemisis` · `movement` · `motor` · `MOV-11` · `aaa-plan`
<!-- Nexus b1644b93-ed37-5e89-8e3a-09f728d95550 | 2026-12-05T18:16:44.732Z | 2026-12-06T16:09:41.713Z -->
