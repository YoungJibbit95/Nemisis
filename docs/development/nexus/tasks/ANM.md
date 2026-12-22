# Nemisis · Animation und Rigging

[Gemeinsame Integration](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/README.md) · [NovaCore Engine](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/README.md) · [Nemisis](../README.md) · [NovaCore Studio](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/README.md)

15 Aufgaben · [Reihenfolge](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/ORDER.md) · [NovaCore Engine](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md) · [NovaCore Studio](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/ANM.md)

| Aufgabe | Nexus | Stufe | Direkte Voraussetzungen |
| --- | --- | ---: | ---: |
| [ANM-00 · ANM-P01a · First-/Third-Person Asset- und Contact-Baseline sichern](#nem-3facc224) | P0 · Offen | 11 | 2 |
| [ANM-01 · ANM-P01e · SamplePending-Lifecycle und Remote Failure Recovery korrigieren](#nem-6711b053) | P0 · Offen | 2 | 1 |
| [ANM-02 · ANM-P03c · A1- und Project-Rig-spezifische Daten in Rig Profiles migrieren](#nem-d7abcfcd) | P0 · Offen | 11 | 1 |
| [ANM-03 · ANM-P04d · Bestehende Character-Cooker an AST Animation-Cook-Vertrag anbinden](#nem-2a4882e0) | P1 · Offen | 12 | 4 |
| [ANM-04 · ANM-P02b · Logische Character Animation und tatsächliche Clip-Zeit zusammenführen](#nem-df47d112) | P0 · Offen | 23 | 4 |
| [ANM-05 · ANM-P05c · Explizite Animation Clip Semantics und fehlende Traversal Assets inventarisieren](#nem-06fb8072) | P1 · Offen | 15 | 3 |
| [ANM-05 · ANM-P05e · Nemisis Locomotion-/Traversal-Pose-Policy an Movement States anbinden](#nem-94bc8fab) | P1 · Offen | 24 | 6 |
| [ANM-06 · ANM-P06b · Project-/A1-Hand-Constraints auf gemeinsamen Rig-Vertrag migrieren](#nem-749096b0) | P0 · Offen | 12 | 3 |
| [ANM-06 · ANM-P06c · Gemeinsame Body-/Arms-/Eye-/Equipment Pose Publication konsolidieren](#nem-99a2caad) | P0 · Offen | 22 | 5 |
| [ANM-07 · ANM-P07b · Nemisis Equipment-Presentation auf gemeinsame Grip-/Socket-Verträge umstellen](#nem-001124b9) | P1 · Offen | 23 | 5 |
| [ANM-07 · ANM-P07c · Pose Library und gemeinsame Equipment Action Timeline integrieren](#nem-ecea89c4) | P1 · Offen | 24 | 3 |
| [ANM-08 · ANM-P08e · Local/Remote Animation Budgets und GPU-/CPU-Fallbacks im Game messen](#nem-5fe179fa) | P1 · Offen | 17 | 5 |
| [ANM-09 · ANM-P09b · ANM Consumer der gemeinsamen NET Presentation Timeline implementieren](#nem-64f89cf9) | P1 · Offen | 24 | 6 |
| [ANM-09 · ANM-P09c · Gameplay Pose in NET Hitbox-/SRV-Consumer anbinden](#nem-807e4596) | P1 · Offen | 21 | 4 |
| [ANM-12 · ANM-P06e · Nemisis First-/Third-Person und 6v6 Animation Production Acceptance](#nem-a0e561eb) | P0 · Offen | 28 | 13 |

<a name="nem-3facc224"></a>

## NEM · P0 | ANM-00 · ANM-P01a · First-/Third-Person Asset- und Contact-Baseline sichern

**Offen** · Priorität `high` · Stufe 11 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [NEM · MOV-P01 · Movement-/Input-/Camera-Baseline mit echten Tick-Traces erfassen](MOV.md#nem-82340e6a) · [ENG · ANM-P04a · Animation Asset-, Pose- und Backend-Baseline erfassen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-7bd2cb4b)

**Direkte Folgeaufgaben**  [NEM · ANM-P05c · Explizite Animation Clip Semantics und fehlende Traversal Assets inventarisieren](#nem-06fb8072) · [NEM · ANM-P08e · Local/Remote Animation Budgets und GPU-/CPU-Fallbacks im Game messen](#nem-5fe179fa)

**Bestand / Quellcode:** Historische FPS-Subsets, Hand-IK und Pose-Cadence existieren. Nicht jede aktuelle Waffe/Ability oder Renderpose ist visuell abgenommen; vorhandene FP26-/Draft-Gates behalten.

**Technische Umsetzung:**

- [ ] Tatsächliche A1-/Project-Rigs und cooked Varianten mit Source-/Cook-Hash inventarisieren. <!-- 706427c0-8421-578e-a445-87951d952d5d -->
- [ ] State→Clip→Fallback Coverage für lokale und Observer-Pfade erfassen; fehlende authored Clips explizit markieren. <!-- 4096f3f4-68e4-5e92-816f-91bff60a20a4 -->
- [ ] Residual mm/deg, Iterationen, Invalid/Unreachable, Pose-/Skin-/Upload-Counts und stale pose age erfassen. <!-- 31f27210-4654-5044-98d9-5670dc913236 -->
- [ ] Bestehende native Wallrun-/Observer-Landing-Szenarien und Grip-Evidenz wiederverwenden; keine neue Freigabe erfinden. <!-- 7cb43e61-52a8-5792-9f34-89150c5e5cc8 -->
- [ ] 1v1/6v6 Release-Replay mit fixierter Map, Timing, Hardware und Candidate-Pin vorbereiten. <!-- 368fd663-9a33-5525-b29e-a34e2baee477 -->

**Abnahme:** ANM-T16/T18/T24; konkrete Ausgangstraces und visuelle Review-Matrix, historische Messungen getrennt.

**Abhängigkeiten:** NEM · P0 | MOV-00 · MOV-P01 · Movement-/Input-/Camera-Baseline mit echten Tick-Traces erfassen; ENG · P0 · ANM-00 · Animation Asset-, Pose- und Backend-Baseline erfassen

**Quellen (gepinnt):**
- [game/src/player/PlayerSkeletalAnimator.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSkeletalAnimator.cpp)
- [game/src/player/PlayerAnimation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerAnimation.cpp)
- [game/src/GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)
- [game/src/net/GameAppMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp)
- [docs/recovery/PHASE5_M4_ARMED_IDLE.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/PHASE5_M4_ARMED_IDLE.md)
- [docs/recovery/FIRST_PERSON_RECOVERY.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/FIRST_PERSON_RECOVERY.md)
- [docs/recovery/PROGRESS.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/PROGRESS.md)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-/Owner-Abnahme. Audit 06.12.2026; Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Game 2abcee7e51987c221c7bb60c9b6f2874d54ce116; Consumer-Pin 4957f2de14a10a8a49c74bc18d77e3904e5375bf separat prüfen.

`3facc224-7892-5ec7-8260-f742eb24ca19` · `Nemisis` · `animation-rigging` · `ANM-00` · `aaa-plan`
<!-- Nexus d6a54206-8764-57bf-8c7d-425e1394bc53 | 2026-12-06T07:47:03.744Z | 2026-12-06T07:47:03.744Z -->

<a name="nem-6711b053"></a>

## NEM · P0 | ANM-01 · ANM-P01e · SamplePending-Lifecycle und Remote Failure Recovery korrigieren

**Offen** · Priorität `high` · Stufe 2 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · ANM-P01d · Native Pose-Auswertung transaktional und revisionssicher machen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-dcb03efd)

**Direkte Folgeaufgaben**  [NEM · ANM-P06b · Project-/A1-Hand-Constraints auf gemeinsamen Rig-Vertrag migrieren](#nem-749096b0) · [NEM · ANM-P06c · Gemeinsame Body-/Arms-/Eye-/Equipment Pose Publication konsolidieren](#nem-99a2caad) · [NEM · ANM-P09b · ANM Consumer der gemeinsamen NET Presentation Timeline implementieren](#nem-64f89cf9)

**Bestand / Quellcode:** samplePose setzt samplePending_; Remote kann nach erfolgreichem Sample vor skinPose wegen fehlender Sockets/Grips zurückkehren. Folge-Sampling kann blockieren. Body/Arms/Equipment benötigen gemeinsame Revision.

**Technische Umsetzung:**

- [ ] Repro: erfolgreiches Sample, fehlender Socket/Contact, nächster gültiger Sample-Aufruf. <!-- 8c3061d4-10d5-514d-8138-d78476862cb3 -->
- [ ] RAII-Scope oder expliziten abortSample-Vertrag einführen; jeden Return-/Exception-Pfad abdecken. <!-- 8feae616-edf1-5d83-9c88-d105360434b4 -->
- [ ] Letzte gültige Pose und Equipment-Revision getrennt von Candidate halten; kein gemischter Commit. <!-- 370371fa-90eb-5cb2-93cb-975245d9b6ca -->
- [ ] Companion- oder GPU-Fallback-Fehler sowie Local/Remote/Respawn/Map-Wechsel testen. <!-- b10430cf-0376-5539-bd8c-1380693e8b3a -->
- [ ] Fehler mit Actor, Asset, Pose Revision und Phase protokollieren; begrenzte Diagnostics statt unbeschränkter Fehlerliste. <!-- 78ee7c8b-a340-501a-b7f8-3bbb1c1cfad0 -->

**Abnahme:** ANM-T18/T20; keine dauerhaft blockierten Samples, konsistente Publication und Wiederaufnahme.

**Abhängigkeiten:** ENG · P0 · ANM-01 · Native Pose-Auswertung transaktional und revisionssicher machen

**Quellen (gepinnt):**
- [game/src/player/PlayerSkeletalAnimator.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSkeletalAnimator.cpp)
- [game/include/nemisis/player/PlayerSkeletalAnimator.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/player/PlayerSkeletalAnimator.hpp)
- [game/src/GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)
- [game/src/net/GameAppMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-/Owner-Abnahme. Audit 06.12.2026; Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Game 2abcee7e51987c221c7bb60c9b6f2874d54ce116; Consumer-Pin 4957f2de14a10a8a49c74bc18d77e3904e5375bf separat prüfen.

`6711b053-1041-5cc3-a3b6-0e30591eea9b` · `Nemisis` · `animation-rigging` · `ANM-01` · `aaa-plan`
<!-- Nexus d5223e9e-b88c-5fa7-ba74-55c36d023b40 | 2026-12-06T07:47:03.744Z | 2026-12-06T07:47:03.744Z -->

<a name="nem-d7abcfcd"></a>

## NEM · P0 | ANM-02 · ANM-P03c · A1- und Project-Rig-spezifische Daten in Rig Profiles migrieren

**Offen** · Priorität `high` · Stufe 11 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · ANM-P03a · Versioniertes Skeleton-/RigDefinition-Schema und semantische IDs definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-baeefb6c)

**Direkte Folgeaufgaben**  [NEM · ANM-P04d · Bestehende Character-Cooker an AST Animation-Cook-Vertrag anbinden](#nem-2a4882e0) · [NEM · ANM-P05c · Explizite Animation Clip Semantics und fehlende Traversal Assets inventarisieren](#nem-06fb8072) · [NEM · ANM-P06b · Project-/A1-Hand-Constraints auf gemeinsamen Rig-Vertrag migrieren](#nem-749096b0) · [NEM · ANM-P06c · Gemeinsame Body-/Arms-/Eye-/Equipment Pose Publication konsolidieren](#nem-99a2caad)

**Bestand / Quellcode:** Hardcoded Rigify-Chest-, DEF-finger-, hand- und Vesper-Clip-Namen sowie spezielle Deform Chains; vorhandene authored Korrekturen nicht verwerfen.

**Technische Umsetzung:**

- [ ] Alle Namens-/Asset-/Clip-Verzweigungen inventarisieren und nach Semantik/Artistic Policy klassifizieren. <!-- 465b259d-5b55-505d-a428-d4f5e14e18b2 -->
- [ ] A1 und Project Chain-/Socket-/Mask-/Finger-/Chest-Profile aus realen cooked Daten erzeugen. <!-- 3be94073-4830-5e31-b24e-7a899fc07332 -->
- [ ] Source-Axes, Anatomie .L/.R, helper TRS und palm orientation beibehalten; keine globalen Axis Hacks. <!-- 7bc42cc0-2360-5451-a17d-e27ba65da9d4 -->
- [ ] Mechanische Migration mit exakt denselben Posen, Kontaktresiduals und Mesh-Vertices durchführen. <!-- 0ca414c6-0de1-5c8c-9f9b-4f2c4752d217 -->
- [ ] Unvollständige RigDefinition als sichtbaren Import-/Runtime-Fehler behandeln; erlaubte Fallbacks dokumentieren. <!-- 6cf3d4f9-d7af-561a-8c4c-913cb2e20664 -->

**Abnahme:** ANM-T15/T16/T17; zwei tatsächliche kompatible Rigs ohne neue spezielle Solver-Namen.

**Abhängigkeiten:** ENG · P0 · ANM-02 · Versioniertes Skeleton-/RigDefinition-Schema und semantische IDs definieren

**Quellen (gepinnt):**
- [game/src/player/PlayerSkeletalAnimator.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSkeletalAnimator.cpp)
- [game/src/player/ProjectHandConstraints.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/ProjectHandConstraints.cpp)
- [game/src/player/PlayerHandConstraints.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerHandConstraints.cpp)
- [tools/assets/cook_project_rifle_ready.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/assets/cook_project_rifle_ready.py)
- [tools/assets/author_project_rifle_ready.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/assets/author_project_rifle_ready.py)
- [docs/recovery/PHASE5_M4_ARMED_IDLE.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/PHASE5_M4_ARMED_IDLE.md)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-/Owner-Abnahme. Audit 06.12.2026; Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Game 2abcee7e51987c221c7bb60c9b6f2874d54ce116; Consumer-Pin 4957f2de14a10a8a49c74bc18d77e3904e5375bf separat prüfen.

`d7abcfcd-cb85-5896-bde6-59d2f2c2cd51` · `Nemisis` · `animation-rigging` · `ANM-02` · `aaa-plan`
<!-- Nexus 5854af90-d674-5f4c-8fc5-0b073a115f33 | 2026-12-06T07:47:03.744Z | 2026-12-06T07:47:03.744Z -->

<a name="nem-2a4882e0"></a>

## NEM · P1 | ANM-03 · ANM-P04d · Bestehende Character-Cooker an AST Animation-Cook-Vertrag anbinden

**Offen** · Priorität `mid` · Stufe 12 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · Skeleton-/Animation-Assets separat cooken und Kompression prüfen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AST.md#eng-5060b20d) · [ENG · Bestehende Cooker in versionierte Rezepte und Build Graph integrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AST.md#eng-d5bcdb3e) · [ENG · ANM-P03b · Pose Hierarchy von Deformation Palette und Skin Mapping trennen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-80253252) · [NEM · ANM-P03c · A1- und Project-Rig-spezifische Daten in Rig Profiles migrieren](#nem-d7abcfcd)

**Bestand / Quellcode:** AST-05 Task 96 besitzt bereits Offline-Skeleton/Clip-Cooking. ANM ergänzt tatsächliche FPS-Subset- und authored Ready-Consumer, keine zweite Cooker-Pipeline.

**Technische Umsetzung:**

- [ ] Bestehende Source-Hash-, Topologie-, Palette-Closure- und Oracle-Tests erhalten. <!-- 22e6d29c-853d-5924-a411-97fd5d1054b4 -->
- [ ] Versionierte Clip-/Rig-/Pose-Library-Rezepte und deterministische Output-Hashes in AST Build Graph aufnehmen. <!-- 7df9d992-6df5-5c41-b0dd-889ce5fc3222 -->
- [ ] Source Clips, authored Contact Frames, FPS Body/Arms und Observer aus gemeinsamem Skeleton-Fingerprint ableiten. <!-- 3823eec3-84b5-5b69-8cd3-25d4bb865679 -->
- [ ] Native/Ozz cooked Payload und retained native channels nach 96 validieren; kein Runtime-Cook je Actor. <!-- 3794af35-f2c8-5d37-b2f3-5eea9f2086ed -->
- [ ] Clean recook und source hash drift sowie alte und neue Subsets gegen Original-Geometrie prüfen. <!-- d52c2887-0297-5e3b-b783-8f76730b315b -->

**Abnahme:** ANM-T01/T05/T07/T13/T21; kanonischer AST-Cook liefert validierte Nemisis-Consumer.

**Abhängigkeiten:** ENG · P1 | AST-05 · Skeleton-/Animation-Assets separat cooken und Kompression prüfen; ENG · P0 | AST-04 · Bestehende Cooker in versionierte Rezepte und Build Graph integrieren; ENG · P1 · ANM-02 · Pose Hierarchy von Deformation Palette und Skin Mapping trennen; NEM · P0 · ANM-02 · A1- und Project-Rig-spezifische Daten in Rig Profiles migrieren

**Quellen (gepinnt):**
- [tools/assets/cook_project_fps_candidate.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/assets/cook_project_fps_candidate.py)
- [tools/assets/cook_project_rifle_ready.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/assets/cook_project_rifle_ready.py)
- [tools/assets/author_project_rifle_ready.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/assets/author_project_rifle_ready.py)
- [docs/recovery/FIRST_PERSON_RECOVERY.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/FIRST_PERSON_RECOVERY.md)
- [docs/recovery/PHASE5_M4_ARMED_IDLE.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/PHASE5_M4_ARMED_IDLE.md)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-/Owner-Abnahme. Audit 06.12.2026; Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Game 2abcee7e51987c221c7bb60c9b6f2874d54ce116; Consumer-Pin 4957f2de14a10a8a49c74bc18d77e3904e5375bf separat prüfen.

`2a4882e0-34c5-5f4e-b9ce-040fa47e8e9d` · `Nemisis` · `animation-rigging` · `ANM-03` · `aaa-plan`
<!-- Nexus f5cc2a1e-3198-540e-a04a-d3e510722d36 | 2026-12-06T07:47:03.744Z | 2026-12-06T07:47:03.744Z -->

<a name="nem-df47d112"></a>

## NEM · P0 | ANM-04 · ANM-P02b · Logische Character Animation und tatsächliche Clip-Zeit zusammenführen

**Offen** · Priorität `high` · Stufe 23 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · ANM-P02a · Interruptible Crossfade vom aktuellen Pose-Zustand entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-23d9f9cf) · [ENG · ANM-P05b · Override/Additive Layers, Sync Groups und Joint Masks kompilieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-432dd483) · [ENG · Movement Events, Presentation Dedup und Animation-/Audio-Vertrag definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/MOV.md#eng-fc60e4e4) · [NEM · Autoritative Gameplay Event IDs und Prediction-/Feedback-Dedup integrieren](NET.md#nem-281b54ec)

**Direkte Folgeaufgaben**  [NEM · ANM-P05e · Nemisis Locomotion-/Traversal-Pose-Policy an Movement States anbinden](#nem-94bc8fab) · [NEM · ANM-P07c · Pose Library und gemeinsame Equipment Action Timeline integrieren](#nem-ecea89c4) · [NEM · ANM-P09b · ANM Consumer der gemeinsamen NET Presentation Timeline implementieren](#nem-64f89cf9) · [STU · ANM-P10b · Persistente Pose Library, Clip Timeline und Sync-/Event-Marker authoren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/ANM.md#stu-068e3554) · [NEM · AUD-P07b · Footstep- und Landing-Cues mit Surface und bestätigter Intensität verbinden](AUD.md#nem-cff70c1c)

**Bestand / Quellcode:** PlayerAnimation eigene Phase, durations und Events; Animator getrennte Clip Time, speed scaling und wait-on-fade. Mantle Completion derzeit auch bei Mode Exit.

**Technische Umsetzung:**

- [ ] Gameplay-Tick, absolute presentation sample time, action progress und authored clip phase explizit zuordnen. <!-- 7c668295-f9de-514b-841a-c8568338281a -->
- [ ] Footstep/landing/mantle Events aus MOV-/NET-Identität plus authored markers ableiten; Cancel != Complete. <!-- f670e56d-0e84-552f-8f8c-4c1ebf7ffbe4 -->
- [ ] Loop-Marker-Range bei großen dt erfassen, keine verlorenen/doppelten Events im Replay-Test. <!-- 6e77fdb1-219c-5530-835a-e7fa946723bb -->
- [ ] Transition-Request und aktuelle tatsächlich dargestellte Clip/Phase getrennt diagnostizieren. <!-- 564fdf5d-197e-581b-b694-0544ef146c8f -->
- [ ] Catch-up und render-only sampling mit 30–240 FPS und Netzwerk-Replay vergleichen. <!-- 7125a0e4-3600-52ca-bca3-7ac6315f89cc -->

**Abnahme:** ANM-T08/T11/T12/T25; gleiche Action-/Pose-Zeit und eindeutige Event-Identität.

**Abhängigkeiten:** ENG · P0 · ANM-04 · Interruptible Crossfade vom aktuellen Pose-Zustand entwickeln; ENG · P1 · ANM-04 · Override/Additive Layers, Sync Groups und Joint Masks kompilieren; ENG · P1 | MOV-09 · Movement Events, Presentation Dedup und Animation-/Audio-Vertrag definieren; NEM · P1 | NET-05 · Autoritative Gameplay Event IDs und Prediction-/Feedback-Dedup integrieren

**Quellen (gepinnt):**
- [game/src/player/PlayerAnimation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerAnimation.cpp)
- [game/src/player/PlayerSkeletalAnimator.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSkeletalAnimator.cpp)
- [game/src/GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)
- [game/src/net/GameAppMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-/Owner-Abnahme. Audit 06.12.2026; Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Game 2abcee7e51987c221c7bb60c9b6f2874d54ce116; Consumer-Pin 4957f2de14a10a8a49c74bc18d77e3904e5375bf separat prüfen.

**AUD-Integration (06.12.2026; offen):** Gait-/Clip-Sync Marker an Audio weitergeben; visuelle Pose Cadence bestimmt keine akustische Event-Frequenz.
Kanonische Audio-Consumer: NEM · P1 | AUD-07 · AUD-P07b · Footstep- und Landing-Cues mit Surface und bestätigter Intensität verbinden (Task cff70c1c-8783-5489-8bad-687ab9e65717). Bestehende fachliche Ownership und Status unverändert; dies ist keine zusätzliche harte Voraussetzung für frühere Teilabnahmen.

**Weitere Teilschritte**

- [ ] AUD-Integration: Gait-/Clip-Sync Marker an Audio weitergeben; visuelle Pose Cadence bestimmt keine akustische Event-Frequenz. <!-- 9bb1c877-24da-51b0-8f81-9aafa1aacde3 -->

`df47d112-f1a1-5987-a6e3-a366e76b451a` · `Nemisis` · `animation-rigging` · `ANM-04` · `aaa-plan`
<!-- Nexus e2b3e0fd-d39a-5912-85a5-6e03ae581d85 | 2026-12-06T07:47:03.744Z | 2026-12-06T16:09:41.713Z -->

<a name="nem-06fb8072"></a>

## NEM · P1 | ANM-05 · ANM-P05c · Explizite Animation Clip Semantics und fehlende Traversal Assets inventarisieren

**Offen** · Priorität `mid` · Stufe 15 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [NEM · ANM-P03c · A1- und Project-Rig-spezifische Daten in Rig Profiles migrieren](#nem-d7abcfcd) · [NEM · ANM-P01a · First-/Third-Person Asset- und Contact-Baseline sichern](#nem-3facc224) · [ENG · ANM-P05a · Typisierten Animation Graph mit State Machine und Pose Cache entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-7a8e7934)

**Direkte Folgeaufgaben**  [NEM · ANM-P05e · Nemisis Locomotion-/Traversal-Pose-Policy an Movement States anbinden](#nem-94bc8fab)

**Bestand / Quellcode:** selectClip gruppiert Sprint, Slide, Jump, Fall, Wallrun, Mantle auf Ready Run/Run; Crouch auf Stand/Idle. Name-Hints bleiben nur kontrollierte Legacy-Fallbacks.

**Technische Umsetzung:**

- [ ] Erforderliche Semantics und Fallback-Policy als Asset Mapping erfassen; Studio zeigt Missing Coverage. <!-- 0c037751-db6f-59f9-bb75-47313246f4ca -->
- [ ] Idle/Walk/Run/Sprint/Crouch vorwärts, rückwärts, strafe/diagonal sowie Start/Stop/Turn authoren oder lizenzierte Clips auswählen. <!-- 37329d66-7a20-5899-8d59-f8b6e3b51f05 -->
- [ ] Jump Takeoff/Apex/Fall/Land, Slide Enter/Loop/Exit, Wallrun L/R/Detach, Dash, HoloStep, Mantle/Vault abdecken. <!-- cca3823f-9b4b-5c54-b5ff-a00877e38342 -->
- [ ] Bestehende Ready Compositions als Developer-Fallback kennzeichnen; nicht als vollständige authored Coverage ausgeben. <!-- debd01a8-2bab-514a-a4f0-72c418c2b4d0 -->
- [ ] Jede Clipgruppe mit Gameplay-State, Contact Markers und visual review akzeptieren. <!-- 6138b44e-4de7-5192-8500-66164c89f735 -->

**Abnahme:** ANM-T10/T11/T12; alle required states explizit gemappt oder bewusst akzeptierter Fallback.

**Abhängigkeiten:** NEM · P0 · ANM-02 · A1- und Project-Rig-spezifische Daten in Rig Profiles migrieren; NEM · P0 · ANM-00 · First-/Third-Person Asset- und Contact-Baseline sichern; ENG · P1 · ANM-04 · Typisierten Animation Graph mit State Machine und Pose Cache entwickeln

**Quellen (gepinnt):**
- [game/src/player/PlayerSkeletalAnimator.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSkeletalAnimator.cpp)
- [game/src/player/PlayerAnimation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerAnimation.cpp)
- [docs/recovery/PHASE5_M4_ARMED_IDLE.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/PHASE5_M4_ARMED_IDLE.md)
- [docs/recovery/FIRST_PERSON_RECOVERY.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/FIRST_PERSON_RECOVERY.md)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-/Owner-Abnahme. Audit 06.12.2026; Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Game 2abcee7e51987c221c7bb60c9b6f2874d54ce116; Consumer-Pin 4957f2de14a10a8a49c74bc18d77e3904e5375bf separat prüfen.

`06fb8072-9d0e-52f6-901e-6cbc8b82c678` · `Nemisis` · `animation-rigging` · `ANM-05` · `aaa-plan`
<!-- Nexus b8f79fd3-6ac0-51ff-bd16-8bcd9017fd34 | 2026-12-06T07:47:03.744Z | 2026-12-06T07:47:03.744Z -->

<a name="nem-94bc8fab"></a>

## NEM · P1 | ANM-05 · ANM-P05e · Nemisis Locomotion-/Traversal-Pose-Policy an Movement States anbinden

**Offen** · Priorität `mid` · Stufe 24 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [NEM · ANM-P05c · Explizite Animation Clip Semantics und fehlende Traversal Assets inventarisieren](#nem-06fb8072) · [ENG · ANM-P05d · 1D/2D Locomotion Blend Spaces und Phase-Sync entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-fc48d878) · [NEM · ANM-P02b · Logische Character Animation und tatsächliche Clip-Zeit zusammenführen](#nem-df47d112) · [NEM · MOV-P04 · Support, Locomotion, Stance, Traversal und Ability State entkoppeln](MOV.md#nem-386832c1) · [ENG · Typisierte Traversal Candidates, Motion Curves und sichere Entry/Exit Contracts entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/MOV.md#eng-4df24cd6) · [NEM · Mantle- und Vault-Profile mit Momentum-preserving Exit evaluieren](MOV.md#nem-7e765a3f)

**Direkte Folgeaufgaben**  [ENG · ANM-P10f · Stride-/Orientation-/Motion-Warping und Inertialization als bounded Pilot prüfen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-22362125) · [ENG · ANM-P10g · Motion Matching und weitere Rig-Technologien als getrennte Research-Kandidaten evaluieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-18b81164) · [NEM · ANM-P06e · Nemisis First-/Third-Person und 6v6 Animation Production Acceptance](#nem-a0e561eb) · [NEM · AUD-P07c · Movement-Abilities und kontinuierliche Surface Loops konsumieren](AUD.md#nem-39d645e1)

**Bestand / Quellcode:** Motor besitzt erweiterte Mechaniken; Pose darf nicht Movement/Collision oder Cooldowns bestimmen. MOV-06 besitzt Traversal Curves.

**Technische Umsetzung:**

- [ ] Graph Parameters aus bestätigtem support, velocity, stance, ability, wall side und mantle progress ableiten. <!-- fc9aece8-a8a5-5c85-ae4b-bf97bc0485a0 -->
- [ ] Locomotion mit Stride/Directional Blending und typisierten Traversal States verbinden. <!-- a864b367-da9f-5584-b5a4-a935aed21ae9 -->
- [ ] Entry/Loop/Exit und Cancellation von Jump/Slide/Wallrun/Dash/HoloStep/Mantle auf Gameplay-Events abbilden. <!-- a26062f4-191d-58cc-8cbc-8b65fddc10ef -->
- [ ] In-place Locomotion als Baseline, gewünschte Root Motion nur über MOV/PHY und definierte extraction/pose-removal policy. <!-- 13fbee1f-e015-5b7c-930d-99d4113f6d87 -->
- [ ] Sprint→Slide→Jump, Wallrun→Jump, Mantle abort und Landing auf realen Lab-Fixtures visuell und numerisch prüfen. <!-- 1d0c1e2b-c973-5169-b7ce-fae57be248e7 -->

**Abnahme:** ANM-T10–12/T25; schnelle bestätigte Movement-Transitions ohne animierte Gameplay-Verzögerung.

**Abhängigkeiten:** NEM · P1 · ANM-05 · Explizite Animation Clip Semantics und fehlende Traversal Assets inventarisieren; ENG · P1 · ANM-05 · 1D/2D Locomotion Blend Spaces und Phase-Sync entwickeln; NEM · P0 · ANM-04 · Logische Character Animation und tatsächliche Clip-Zeit zusammenführen; NEM · P0 | MOV-02 · MOV-P04 · Support, Locomotion, Stance, Traversal und Ability State entkoppeln; ENG · P1 | MOV-06 · Typisierte Traversal Candidates, Motion Curves und sichere Entry/Exit Contracts entwickeln; NEM · P1 | MOV-06 · Mantle- und Vault-Profile mit Momentum-preserving Exit evaluieren

**Quellen (gepinnt):**
- [game/src/player/PlayerAnimation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerAnimation.cpp)
- [game/src/player/PlayerSkeletalAnimator.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSkeletalAnimator.cpp)
- [game/src/GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)
- [game/src/net/GameAppMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-/Owner-Abnahme. Audit 06.12.2026; Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Game 2abcee7e51987c221c7bb60c9b6f2874d54ce116; Consumer-Pin 4957f2de14a10a8a49c74bc18d77e3904e5375bf separat prüfen.

**AUD-Integration (06.12.2026; offen):** Bestätigte Movement-/Traversal-Phasen als Audio Loop Start/Update/Stop/Cancel nutzbar machen.
Kanonische Audio-Consumer: NEM · P1 | AUD-07 · AUD-P07c · Movement-Abilities und kontinuierliche Surface Loops konsumieren (Task 39d645e1-f83b-5a1d-976b-17917267b75b). Bestehende fachliche Ownership und Status unverändert; dies ist keine zusätzliche harte Voraussetzung für frühere Teilabnahmen.

**Weitere Teilschritte**

- [ ] AUD-Integration: Bestätigte Movement-/Traversal-Phasen als Audio Loop Start/Update/Stop/Cancel nutzbar machen. <!-- 6a317d29-42b3-587b-ac44-d0f5be9683ae -->

`94bc8fab-d651-5c10-a893-3c0f6ea1f349` · `Nemisis` · `animation-rigging` · `ANM-05` · `aaa-plan`
<!-- Nexus 23135d6a-c939-590e-9da8-4bd99b5bc71f | 2026-12-06T07:47:03.744Z | 2026-12-06T16:09:41.713Z -->

<a name="nem-749096b0"></a>

## NEM · P0 | ANM-06 · ANM-P06b · Project-/A1-Hand-Constraints auf gemeinsamen Rig-Vertrag migrieren

**Offen** · Priorität `high` · Stufe 12 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · ANM-P06a · Generischen Limb-/Aim-Constraint-Vertrag auf bestehender IK aufbauen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-78637942) · [NEM · ANM-P03c · A1- und Project-Rig-spezifische Daten in Rig Profiles migrieren](#nem-d7abcfcd) · [NEM · ANM-P01e · SamplePending-Lifecycle und Remote Failure Recovery korrigieren](#nem-6711b053)

**Direkte Folgeaufgaben**  [NEM · ANM-P07b · Nemisis Equipment-Presentation auf gemeinsame Grip-/Socket-Verträge umstellen](#nem-001124b9) · [NEM · ANM-P06e · Nemisis First-/Third-Person und 6v6 Animation Production Acceptance](#nem-a0e561eb)

**Bestand / Quellcode:** Project Hand Adapter: max 4 passes pro Seite, position 1 mm, orientation 0,5°, best finite pose und invalid rollback. Mehrfachkopien/Hierarchy-Updates sind Profiling-Kandidaten.

**Technische Umsetzung:**

- [ ] Bestehende World/Model/Socket Frames, authored elbow plane und fünf Segment-TRS erhalten. <!-- 74ecd92b-2259-5102-8172-04a803bde20d -->
- [ ] Forearm-/cuff-twist, wrist orientation und Palm-Residuals als profilgebundene Constraints migrieren. <!-- a4f1067c-4d3d-587c-8907-8c8fe0c4361e -->
- [ ] Gültige A1/Project-Referenzen vor/nach Änderung vergleichen; keine Knochenverlängerung oder weight edits als Fix. <!-- 98c93b98-5c5b-5417-b74c-7da14e5eeb9b -->
- [ ] Prepared Indices, Scratch und dirty subtrees nur mit identischen Resultaten optimieren. <!-- 5b8739c7-a962-5ffe-81e3-db1ff2b071f3 -->
- [ ] Reachability, pole degeneracy, ADS/Sprint/Slide/Reload/Wallrun-Transitions und beide Handorientierungen testen. <!-- e1670ad0-20ef-5695-b731-ab1efc3fcb90 -->

**Abnahme:** ANM-T14–16/T19; numerische Contact Gates und separate visuelle Anatomie-Abnahme.

**Abhängigkeiten:** ENG · P0 · ANM-06 · Generischen Limb-/Aim-Constraint-Vertrag auf bestehender IK aufbauen; NEM · P0 · ANM-02 · A1- und Project-Rig-spezifische Daten in Rig Profiles migrieren; NEM · P0 · ANM-01 · SamplePending-Lifecycle und Remote Failure Recovery korrigieren

**Quellen (gepinnt):**
- [game/src/player/PlayerHandConstraints.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerHandConstraints.cpp)
- [game/src/player/ProjectHandConstraints.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/ProjectHandConstraints.cpp)
- [game/src/player/PlayerSkeletalAnimator.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSkeletalAnimator.cpp)
- [game/src/GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)
- [game/src/net/GameAppMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-/Owner-Abnahme. Audit 06.12.2026; Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Game 2abcee7e51987c221c7bb60c9b6f2874d54ce116; Consumer-Pin 4957f2de14a10a8a49c74bc18d77e3904e5375bf separat prüfen.

`749096b0-e16f-5158-a321-6356778602e6` · `Nemisis` · `animation-rigging` · `ANM-06` · `aaa-plan`
<!-- Nexus 03a7ac72-0a83-550d-b88b-d16a5f480ca4 | 2026-12-06T07:47:03.744Z | 2026-12-06T07:47:03.744Z -->

<a name="nem-99a2caad"></a>

## NEM · P0 | ANM-06 · ANM-P06c · Gemeinsame Body-/Arms-/Eye-/Equipment Pose Publication konsolidieren

**Offen** · Priorität `high` · Stufe 22 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [NEM · ANM-P01e · SamplePending-Lifecycle und Remote Failure Recovery korrigieren](#nem-6711b053) · [NEM · ANM-P03c · A1- und Project-Rig-spezifische Daten in Rig Profiles migrieren](#nem-d7abcfcd) · [NEM · MOV-P09a · Predicted Aim und High-frequency Presentation Look trennen](MOV.md#nem-62b6d493) · [NEM · MOV-P09b · Collision-aware Camera Travel und visuelle Reconciliation verbessern](MOV.md#nem-6c46614c) · [NEM · SRV-P05b · Gameplay Eye Geometry von Camera Presentation isolieren](SRV.md#nem-666daea3)

**Direkte Folgeaufgaben**  [NEM · ANM-P07b · Nemisis Equipment-Presentation auf gemeinsame Grip-/Socket-Verträge umstellen](#nem-001124b9) · [NEM · ANM-P06e · Nemisis First-/Third-Person und 6v6 Animation Production Acceptance](#nem-a0e561eb) · [NEM · AUD-P06d · Lokale Audio-Perspektive aus Camera-/Character-Vertrag publizieren](AUD.md#nem-58442889)

**Bestand / Quellcode:** Project Body/Arms nutzen gemeinsame Source-Hierarchie und eigene Paletten. Eye Socket und Stance Offset sind vorhanden; andere A1-Pfade besitzen abweichende Presentation. MOV/SRV führen Aim-/Eye-Authority.

**Technische Umsetzung:**

- [ ] Eine gültige PoseRevision für Body, Arms, Eye, Equipment, Sockets und Render-Submission definieren. <!-- 5312bec5-14ca-586f-954d-adb5eb4b6b18 -->
- [ ] Companion-Mesh Source-/Clip-/IBM-Parität erhalten; keinen zweiten Arm-/Body-Clock einführen. <!-- 40afb568-cec8-5a67-b103-088d4db43ff8 -->
- [ ] Gameplay Eye/Aim vom kosmetischen socket_fps_eye, Camera Roll und FOV-Effekten trennen. <!-- 04d7a5b2-b85c-5ea1-ab6d-f3c0165388f5 -->
- [ ] True-FP/isolierte Viewmodel-/Hybrid-Projektion über RND-74 bewerten; shared Root und Clearance sichern. <!-- 16f6eb57-449f-531b-9c9a-6ec1ef02bfa0 -->
- [ ] Camera Hitch, Low Ceiling, Crouch, rapid Look und Respawn/Teleport mit bewegter Pose testen. <!-- 59361cdd-a29b-5384-a06e-6ebde2d51596 -->

**Abnahme:** ANM-T18/T20/T24; gemeinsame Revision, keine inkonsistente Eye/Mount/Body Publication.

**Abhängigkeiten:** NEM · P0 · ANM-01 · SamplePending-Lifecycle und Remote Failure Recovery korrigieren; NEM · P0 · ANM-02 · A1- und Project-Rig-spezifische Daten in Rig Profiles migrieren; NEM · P0 | MOV-08 · MOV-P09a · Predicted Aim und High-frequency Presentation Look trennen; NEM · P1 | MOV-08 · MOV-P09b · Collision-aware Camera Travel und visuelle Reconciliation verbessern; NEM · P1 | SRV-05 · SRV-P05b · Gameplay Eye Geometry von Camera Presentation isolieren

**Quellen (gepinnt):**
- [game/src/player/PlayerSkeletalAnimator.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSkeletalAnimator.cpp)
- [game/src/GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)
- [game/src/player/PlayerFirstPersonRig.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerFirstPersonRig.cpp)
- [game/src/dev/DevRangeRenderScene.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/dev/DevRangeRenderScene.cpp)
- [docs/recovery/PHASE5_M4_ARMED_IDLE.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/PHASE5_M4_ARMED_IDLE.md)
- [tools/assets/cook_project_fps_candidate.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/assets/cook_project_fps_candidate.py)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-/Owner-Abnahme. Audit 06.12.2026; Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Game 2abcee7e51987c221c7bb60c9b6f2874d54ce116; Consumer-Pin 4957f2de14a10a8a49c74bc18d77e3904e5375bf separat prüfen.

**AUD-Integration (06.12.2026; offen):** Gemeinsame Eye-/Socket-Revision für Audio Listener/Emitter ohne kosmetische Gameplay-Mutation nutzen.
Kanonische Audio-Consumer: NEM · P1 | AUD-06 · AUD-P06d · Lokale Audio-Perspektive aus Camera-/Character-Vertrag publizieren (Task 58442889-1bdf-5388-9992-30c14dbb1950). Bestehende fachliche Ownership und Status unverändert; dies ist keine zusätzliche harte Voraussetzung für frühere Teilabnahmen.

**Weitere Teilschritte**

- [ ] AUD-Integration: Gemeinsame Eye-/Socket-Revision für Audio Listener/Emitter ohne kosmetische Gameplay-Mutation nutzen. <!-- ca9af79e-098f-5459-89a9-2e75f1ad781b -->

`99a2caad-1aea-5451-a0db-b2649e03bc7d` · `Nemisis` · `animation-rigging` · `ANM-06` · `aaa-plan`
<!-- Nexus e7723a89-416c-561e-bde0-429cd75135fb | 2026-12-06T07:47:03.744Z | 2026-12-06T16:09:41.713Z -->

<a name="nem-001124b9"></a>

## NEM · P1 | ANM-07 · ANM-P07b · Nemisis Equipment-Presentation auf gemeinsame Grip-/Socket-Verträge umstellen

**Offen** · Priorität `mid` · Stufe 23 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · ANM-P07a · GripProfile zu versioniertem Attachment-/Constraint-Asset erweitern](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-7f64a097) · [NEM · ANM-P06b · Project-/A1-Hand-Constraints auf gemeinsamen Rig-Vertrag migrieren](#nem-749096b0) · [NEM · ANM-P06c · Gemeinsame Body-/Arms-/Eye-/Equipment Pose Publication konsolidieren](#nem-99a2caad) · [NEM · FP26 und Weapon-Sockets im Spiel reviewen](BASE.md#nem-c9666f3f) · [STU · #128 Grip-Offsets am Kandidaten prüfen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/BASE.md#stu-d356f998)

**Direkte Folgeaufgaben**  [NEM · ANM-P07c · Pose Library und gemeinsame Equipment Action Timeline integrieren](#nem-ecea89c4) · [STU · STU-P06b · First-/Third-Person Preview-Perspektiven auf gemeinsamen Rig- und Camera-Vertrag anbinden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/STU.md#stu-46c2d39c)

**Bestand / Quellcode:** DevRangeRenderScene besitzt eigene Mounts, marker alignment, asset-specific offsets und A1/Project Action Branches. Existing FP-Reviews bleiben kanonisch.

**Technische Umsetzung:**

- [ ] Tatsächliche M4/A1/Project und weitere unterstützte virtuelle Items als geprüfte Profile abbilden. <!-- 6434b38e-3114-5314-ad81-6a6f6be821c3 -->
- [ ] Bestehende cooked Marker, handedness, authored carry und visuelle Referenzen erhalten. <!-- 49717fbd-d4e4-5958-9bce-c5aa4ba7bcbe -->
- [ ] Ein primary mount und final grip/world frames für render/IK/effects pro PoseRevision verwenden. <!-- a0ab3bfd-0d5d-5daa-a28c-3edb0f89054f -->
- [ ] Matrix-lerp Prüfrisiko mit großen Rotationswinkeln testen und passende rigid interpolation anbinden. <!-- 6e4a6cb7-f97c-5a32-b177-f8defc55b098 -->
- [ ] Studio save→game load→reopen, fehlende Marker und Switch/ADS/Action-Abbruch als Consumer-Test. <!-- c633f3d7-f43a-5a88-9fe9-f45c7c53fd36 -->

**Abnahme:** ANM-T17/T18/T19; neue kompatible Item-Presentation datengetrieben statt zusätzlicher C++-Sonderzweige.

**Abhängigkeiten:** ENG · P1 · ANM-07 · GripProfile zu versioniertem Attachment-/Constraint-Asset erweitern; NEM · P0 · ANM-06 · Project-/A1-Hand-Constraints auf gemeinsamen Rig-Vertrag migrieren; NEM · P0 · ANM-06 · Gemeinsame Body-/Arms-/Eye-/Equipment Pose Publication konsolidieren; NEM · P1 | FP26 und Weapon-Sockets im Spiel reviewen; STU · P0 | #128 Grip-Offsets am Kandidaten prüfen

**Quellen (gepinnt):**
- [game/src/dev/DevRangeRenderScene.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/dev/DevRangeRenderScene.cpp)
- [game/src/player/PlayerFirstPersonRig.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerFirstPersonRig.cpp)
- [game/src/player/PlayerSkeletalAnimator.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSkeletalAnimator.cpp)
- [game/src/GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)
- [game/src/net/GameAppMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp)
- [tools/assets/cook_project_rifle_ready.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/assets/cook_project_rifle_ready.py)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-/Owner-Abnahme. Audit 06.12.2026; Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Game 2abcee7e51987c221c7bb60c9b6f2874d54ce116; Consumer-Pin 4957f2de14a10a8a49c74bc18d77e3904e5375bf separat prüfen.

**STU-Integration · 07.12.2026:** Echte Nemisis Equipment-Presentation mit gespeichertem Studio-Grip/Rig und shared pose/camera/clip identity abgleichen.
Gemeinsame STU-Aufgabe: STU · P1 · STU-07 · STU-P06b · First-/Third-Person Preview-Perspektiven auf gemeinsamen Rig- und Camera-Vertrag anbinden (native ID `46c2d39c-6286-5746-af4a-8eb23f75cbc0`). Bestehender Fach-Scope und Status bleiben erhalten.

**Weitere Teilschritte**

- [ ] Echte Nemisis Equipment-Presentation mit gespeichertem Studio-Grip/Rig und shared pose/camera/clip identity abgleichen. <!-- 91af7ef6-ddb1-507b-ba22-956939c91dcd -->

`001124b9-f49f-5362-90cb-34368761e7d4` · `Nemisis` · `animation-rigging` · `ANM-07` · `aaa-plan`
<!-- Nexus a3176850-0782-5198-baf2-f833f4885688 | 2026-12-06T07:47:03.744Z | 2026-12-07T09:36:04.950Z -->

<a name="nem-ecea89c4"></a>

## NEM · P1 | ANM-07 · ANM-P07c · Pose Library und gemeinsame Equipment Action Timeline integrieren

**Offen** · Priorität `mid` · Stufe 24 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [NEM · ANM-P07b · Nemisis Equipment-Presentation auf gemeinsame Grip-/Socket-Verträge umstellen](#nem-001124b9) · [NEM · ANM-P02b · Logische Character Animation und tatsächliche Clip-Zeit zusammenführen](#nem-df47d112) · [NEM · Autoritative Gameplay Event IDs und Prediction-/Feedback-Dedup integrieren](NET.md#nem-281b54ec)

**Direkte Folgeaufgaben**  [NEM · ANM-P06e · Nemisis First-/Third-Person und 6v6 Animation Production Acceptance](#nem-a0e561eb) · [NEM · GPL-P07d · Gemeinsame Equipment View Models für Menü, HUD und Presentation bereitstellen](GPL.md#nem-a793ab41) · [NEM · AUD-P07d · Equipment- und Action-Audio an gemeinsame ANM-/GPL-Timeline anbinden](AUD.md#nem-a1fe0df9)

**Bestand / Quellcode:** Game besitzt authored Grip Clips, finger overrides, Vesper/Project-Sonderpfade und mehrere Action-Alphas. Gameplay-Dauer bleibt autoritativ; visuelle Pose folgt Action State.

**Technische Umsetzung:**

- [ ] Neutral/hold/support/release/reach/recovery poses mit Joint Roles und authored Fingerachsen speichern. <!-- 216ca52e-b710-5d14-8a39-852ea74d9f97 -->
- [ ] Eine versionierte Action Sequence/Phase/normalized time für Character, Item Parts, Contact Weights und kosmetische Events nutzen. <!-- 529e272c-e5f5-5322-b64f-0343f49c3053 -->
- [ ] Movement-/Equipment-Interruption-Policy mit Gameplay-Team definieren; Cancel, switch und respawn explizit. <!-- 294e8d9a-7a4b-50ab-ba3a-c576027e0a22 -->
- [ ] Joint Limits, twist, Kontaktresidual und sichtbare Anatomie messen; keine versteckte Asset-Korrektur. <!-- 485ed57b-6da2-5e26-bb58-4c1b17d42bcd -->
- [ ] Authoring- und Runtime-Trace über dieselbe Action Time, Event-ID und PoseRevision verifizieren. <!-- 54416e99-75f2-5f3b-baf9-7590cff38545 -->

**Abnahme:** ANM-T16/T19/T25; konsistente visuelle Actions, autoritative Gameplay-Dauer unverändert.

**Abhängigkeiten:** NEM · P1 · ANM-07 · Nemisis Equipment-Presentation auf gemeinsame Grip-/Socket-Verträge umstellen; NEM · P0 · ANM-04 · Logische Character Animation und tatsächliche Clip-Zeit zusammenführen; NEM · P1 | NET-05 · Autoritative Gameplay Event IDs und Prediction-/Feedback-Dedup integrieren

**Quellen (gepinnt):**
- [game/src/player/PlayerAnimation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerAnimation.cpp)
- [game/src/player/PlayerSkeletalAnimator.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSkeletalAnimator.cpp)
- [game/src/dev/DevRangeRenderScene.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/dev/DevRangeRenderScene.cpp)
- [tools/assets/cook_project_rifle_ready.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/assets/cook_project_rifle_ready.py)
- [tools/assets/author_project_rifle_ready.py](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/assets/author_project_rifle_ready.py)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-/Owner-Abnahme. Audit 06.12.2026; Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Game 2abcee7e51987c221c7bb60c9b6f2874d54ce116; Consumer-Pin 4957f2de14a10a8a49c74bc18d77e3904e5375bf separat prüfen.

**GPL-Consumer-Vertrag (06.12.2026, geplant):** Gemeinsame Action Identity, Phase, Fortschritt und Cancellation Reason aus GPL an ANM Action Timeline anbinden.

**AUD-Integration (06.12.2026; offen):** Action Identity/Phase/Marker für SoundEvent Mapping und lokale/entfernte Perspective bereitstellen.
Kanonische Audio-Consumer: NEM · P1 | AUD-07 · AUD-P07d · Equipment- und Action-Audio an gemeinsame ANM-/GPL-Timeline anbinden (Task a1fe0df9-17f8-5bc6-9340-a1ef28034661). Bestehende fachliche Ownership und Status unverändert; dies ist keine zusätzliche harte Voraussetzung für frühere Teilabnahmen.

**Weitere Teilschritte**

- [ ] Gemeinsame Action Identity, Phase, Fortschritt und Cancellation Reason aus GPL an ANM Action Timeline anbinden. <!-- ad49d0ce-7b65-5d11-83b8-cc24e482e257 -->
- [ ] AUD-Integration: Action Identity/Phase/Marker für SoundEvent Mapping und lokale/entfernte Perspective bereitstellen. <!-- 115ded56-4963-5eff-a8cd-e9d0f4f9cdac -->

`ecea89c4-0d1a-5d6b-b258-277a300f3f8c` · `Nemisis` · `animation-rigging` · `ANM-07` · `aaa-plan`
<!-- Nexus b7c7fedd-fa99-5d13-8e70-d2e3575403a6 | 2026-12-06T07:47:03.744Z | 2026-12-06T16:09:41.713Z -->

<a name="nem-5fe179fa"></a>

## NEM · P1 | ANM-08 · ANM-P08e · Local/Remote Animation Budgets und GPU-/CPU-Fallbacks im Game messen

**Offen** · Priorität `mid` · Stufe 17 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [NEM · ANM-P01a · First-/Third-Person Asset- und Contact-Baseline sichern](#nem-3facc224) · [ENG · ANM-P08a · Skinned PoseRevision, Palette Mapping und GPU-Fallback-Consumer härten](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-40870f5e) · [ENG · ANM-P08c · Animation LOD und budgetierten Actor-Scheduler definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-7a32ba31) · [ENG · ANM-P08b · Pose Scratch, vorbereitete Indices und Dirty Subtree Evaluation benchmarken](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-2dd29127) · [NEM · Nemisis-Render-Consumer schrittweise auf Engine-Verträge umstellen](RND.md#nem-c7c82d17)

**Direkte Folgeaufgaben**  [NEM · ANM-P06e · Nemisis First-/Third-Person und 6v6 Animation Production Acceptance](#nem-a0e561eb)

**Bestand / Quellcode:** 20.11. historisch coalesced sichtbare Pose pro Frame statt 15 catch-up-deforms; current pendingAnimationSeconds und remote cadence erhalten. Lokale A1-Ausgabe CPU, geeignete Project-Pfade GPU.

**Technische Umsetzung:**

- [ ] A1/Project und Observer je Backend messen; CPU sampling/IK/skin/upload und GPU dispatch getrennt erfassen. <!-- f67d20df-2720-54ef-a481-af6678c484ed -->
- [ ] Frame-Hitch, 30–240 FPS, 1v1/6v6, near/far und offscreen resume mit konkreter Pose Age protokollieren. <!-- 86b1f9b9-882c-5847-bff5-acc0460af9e8 -->
- [ ] Keine doppelte sichtbare Deformation je benötigter Revision; lokale Aim Presentation bleibt high frequency via MOV. <!-- 7594f236-1c59-5524-8c82-125cc64bcd6b -->
- [ ] Budget/Fallback-Warnungen und LOD-Quality A/B auf Referenzhardware prüfen. <!-- e4fcdb5a-cf77-54b6-af15-8ba5e4de03a5 -->
- [ ] Ambitionierte CPU/GPU Planungsbudgets gegen RND-Gesamtframe validieren, keine historische Messung als heutige Garantie. <!-- aca92c7c-744b-55b7-8adc-a59b5a25bd81 -->

**Abnahme:** ANM-T22–24/T27; reproducible matched 6v6 frame captures und kontrollierte Fallbacks.

**Abhängigkeiten:** NEM · P0 · ANM-00 · First-/Third-Person Asset- und Contact-Baseline sichern; ENG · P1 · ANM-08 · Skinned PoseRevision, Palette Mapping und GPU-Fallback-Consumer härten; ENG · P1 · ANM-08 · Animation LOD und budgetierten Actor-Scheduler definieren; ENG · P1 · ANM-08 · Pose Scratch, vorbereitete Indices und Dirty Subtree Evaluation benchmarken; NEM · P1 | RND-08 · Nemisis-Render-Consumer schrittweise auf Engine-Verträge umstellen

**Quellen (gepinnt):**
- [game/src/GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)
- [game/src/net/GameAppMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp)
- [game/include/nemisis/net/RemotePoseCadence.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/net/RemotePoseCadence.hpp)
- [game/src/player/PlayerSkeletalAnimator.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSkeletalAnimator.cpp)
- [docs/recovery/PROGRESS.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/PROGRESS.md)
- [docs/recovery/FIRST_PERSON_RECOVERY.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/FIRST_PERSON_RECOVERY.md)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-/Owner-Abnahme. Audit 06.12.2026; Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Game 2abcee7e51987c221c7bb60c9b6f2874d54ce116; Consumer-Pin 4957f2de14a10a8a49c74bc18d77e3904e5375bf separat prüfen.

`5fe179fa-5da3-5680-be22-4a8954ad58b0` · `Nemisis` · `animation-rigging` · `ANM-08` · `aaa-plan`
<!-- Nexus 0588df66-d51a-512c-9d7a-6975ffea90e8 | 2026-12-06T07:47:03.744Z | 2026-12-06T07:47:03.744Z -->

<a name="nem-64f89cf9"></a>

## NEM · P1 | ANM-09 · ANM-P09b · ANM Consumer der gemeinsamen NET Presentation Timeline implementieren

**Offen** · Priorität `mid` · Stufe 24 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [NEM · NET-P06b · Remote Root, Animation und Equipment auf eine Timeline bringen](NET.md#nem-1a21371b) · [ENG · Fractional Simulation Time und gemeinsame Presentation-/Command-Zeitreferenzen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/NET.md#eng-f8cab6ad) · [ENG · NET-P06a · Mehrsample-Playback, Jitter Buffer und bounded Extrapolation](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/NET.md#eng-016527ce) · [NEM · ANM-P02b · Logische Character Animation und tatsächliche Clip-Zeit zusammenführen](#nem-df47d112) · [ENG · ANM-P08c · Animation LOD und budgetierten Actor-Scheduler definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-7a32ba31) · [NEM · ANM-P01e · SamplePending-Lifecycle und Remote Failure Recovery korrigieren](#nem-6711b053)

**Direkte Folgeaufgaben**  [NEM · ANM-P06e · Nemisis First-/Third-Person und 6v6 Animation Production Acceptance](#nem-a0e561eb) · [NEM · AUD-P09f · Entfernte Character Emitter unabhängig von Render Visibility betreiben](AUD.md#nem-bb737a4c)

**Bestand / Quellcode:** NET-197 besitzt gemeinsame Root/Animation/Equipment-Timeline. ANM ergänzt Clip/Graph Phase, Sync und absolute reconstruction, kein separater Playback Buffer.

**Technische Umsetzung:**

- [ ] Gemeinsames CharacterPresentationSample mit sampleTime/life, root, stance, motion, action und graph phase konsumieren. <!-- 317e2249-7111-5788-8647-04a3d37445e1 -->
- [ ] Remote Root/Animation/Equipment aus zusammengehörigen Samples; keine latest-state-vs-old-root-Mischung. <!-- 9106f715-b1ab-5513-9cea-415b44c3ab92 -->
- [ ] Absolute phase reconstruction bei cadence skip, offscreen, jitter, late snapshot und reappear. <!-- c80f8f5b-345d-516b-b167-0455ca5870a7 -->
- [ ] Respawn/Teleport/asset revision als Discontinuity und Event-IDs deduplizieren. <!-- fc853405-fe63-529a-9c70-f2915eeb31db -->
- [ ] 30–240 FPS, 15/30-Hz cadence, packet impairment und rychche stance/ability changes mit Pose Age/Drift vergleichen. <!-- 5f2ccfd9-0792-55c6-ae2d-d67a4e39706b -->

**Abnahme:** ANM-T24/T25/T26; NET-P06b bleibt kanonischer Integrationsvertrag, visuelle Pose konsistent.

**Abhängigkeiten:** NEM · P1 | NET-06 · NET-P06b · Remote Root, Animation und Equipment auf eine Timeline bringen; ENG · P0 | NET-04 · Fractional Simulation Time und gemeinsame Presentation-/Command-Zeitreferenzen; ENG · P1 | NET-06 · NET-P06a · Mehrsample-Playback, Jitter Buffer und bounded Extrapolation; NEM · P0 · ANM-04 · Logische Character Animation und tatsächliche Clip-Zeit zusammenführen; ENG · P1 · ANM-08 · Animation LOD und budgetierten Actor-Scheduler definieren; NEM · P0 · ANM-01 · SamplePending-Lifecycle und Remote Failure Recovery korrigieren

**Quellen (gepinnt):**
- [game/src/net/GameAppMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp)
- [game/include/nemisis/net/RemotePoseCadence.hpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/net/RemotePoseCadence.hpp)
- [game/src/player/PlayerSkeletalAnimator.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSkeletalAnimator.cpp)
- [game/src/player/PlayerAnimation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerAnimation.cpp)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-/Owner-Abnahme. Audit 06.12.2026; Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Game 2abcee7e51987c221c7bb60c9b6f2874d54ce116; Consumer-Pin 4957f2de14a10a8a49c74bc18d77e3904e5375bf separat prüfen.

**AUD-Integration (06.12.2026; offen):** Audio Emitter und Remote Pose aus derselben Presentation-Time-Projektion versorgen.
Kanonische Audio-Consumer: NEM · P1 | AUD-10 · AUD-P09f · Entfernte Character Emitter unabhängig von Render Visibility betreiben (Task bb737a4c-bc8b-52c9-a18b-5ef472321247). Bestehende fachliche Ownership und Status unverändert; dies ist keine zusätzliche harte Voraussetzung für frühere Teilabnahmen.

**Weitere Teilschritte**

- [ ] AUD-Integration: Audio Emitter und Remote Pose aus derselben Presentation-Time-Projektion versorgen. <!-- 969dfcad-01b4-56b2-b318-04c8c136e9a0 -->

`64f89cf9-a96d-508c-a2cb-0e50a20cb87e` · `Nemisis` · `animation-rigging` · `ANM-09` · `aaa-plan`
<!-- Nexus 847d9fc8-fc57-565a-8b93-7e77cca04b7e | 2026-12-06T07:47:03.744Z | 2026-12-06T16:09:41.713Z -->

<a name="nem-807e4596"></a>

## NEM · P1 | ANM-09 · ANM-P09c · Gameplay Pose in NET Hitbox-/SRV-Consumer anbinden

**Offen** · Priorität `mid` · Stufe 21 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · ANM-P09a · Reduzierten Headless Gameplay-Pose-Compiler und Sampler bereitstellen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-082833bf) · [NEM · NET-P09 · Gameplay-Hitbox-Rig/Gameplay-Pose als Match-Consumer integrieren](NET.md#nem-62c563a0) · [ENG · Fractional History Sampling und read-only Query Context integrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/NET.md#eng-da76090b) · [NEM · SRV-P06b · Nemisis advanceMatch an einen deterministischen Tick-Systemgraph anbinden](SRV.md#nem-b86f2ba5)

**Direkte Folgeaufgaben**  [NEM · ANM-P06e · Nemisis First-/Third-Person und 6v6 Animation Production Acceptance](#nem-a0e561eb)

**Bestand / Quellcode:** NET-208 besitzt Match-Hitbox-Rig; SRV übernimmt Fixed Tick und World Ownership. ANM liefert canonical sample; keine zweite History oder Query-Implementierung.

**Technische Umsetzung:**

- [ ] Gameplay Pose mit Match Tick, Manifest, stance, traversal phase und life generation verbinden. <!-- aa1951f6-6336-5a08-8af1-20d62f915b82 -->
- [ ] NET Historical Query erhält nur validierte Shape Transforms, nicht vollständige Render-Meshes. <!-- 252e8a41-38d6-5a06-8023-e5ab1ce1f7c9 -->
- [ ] Render-/Gameplay-Pose-Differenzen in standing/crouch/slide/wallrun/mantle separat vergleichen. <!-- 425ace4b-b57d-5d53-8038-97c38cc883b1 -->
- [ ] Legacy vereinfachte Zonen als Referenz erhalten; Fairness-/Query-Policy bei NET/PHY lassen. <!-- cf135d73-cd6a-5cd7-b37d-607eb182f792 -->
- [ ] Headless CI, parity replay und historische sample/life discontinuity Tests durchführen. <!-- 1af58df3-98ae-5496-ba53-75162e3d9787 -->

**Abnahme:** ANM-T26; gemeinsame kanonische Hitbox-History und getrennte visuelle Abnahme.

**Abhängigkeiten:** ENG · P1 · ANM-09 · Reduzierten Headless Gameplay-Pose-Compiler und Sampler bereitstellen; NEM · P1 | NET-10 · NET-P09 · Gameplay-Hitbox-Rig/Gameplay-Pose als Match-Consumer integrieren; ENG · P1 | NET-09 · Fractional History Sampling und read-only Query Context integrieren; NEM · P0 | SRV-03 · SRV-P06b · Nemisis advanceMatch an einen deterministischen Tick-Systemgraph anbinden

**Quellen (gepinnt):**
- [game/src/player/PlayerAnimation.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerAnimation.cpp)
- [game/src/player/PlayerSkeletalAnimator.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSkeletalAnimator.cpp)
- [game/src/net/GameAppMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp)
- [game/src/net/MatchRules.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/MatchRules.cpp)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-/Owner-Abnahme. Audit 06.12.2026; Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Game 2abcee7e51987c221c7bb60c9b6f2874d54ce116; Consumer-Pin 4957f2de14a10a8a49c74bc18d77e3904e5375bf separat prüfen.

`807e4596-ab5e-522e-9edf-97cd22a920c7` · `Nemisis` · `animation-rigging` · `ANM-09` · `aaa-plan`
<!-- Nexus 2add0cc5-d1c7-5267-a406-b1f6d854255e | 2026-12-06T07:47:03.744Z | 2026-12-06T07:47:03.744Z -->

<a name="nem-a0e561eb"></a>

## NEM · P0 | ANM-12 · ANM-P06e · Nemisis First-/Third-Person und 6v6 Animation Production Acceptance

**Offen** · Priorität `high` · Stufe 28 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · ANM-P01f · Animation-/Rigging-Contract und SDK-/GPU-Acceptance abnehmen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-d251e29a) · [NEM · ANM-P08e · Local/Remote Animation Budgets und GPU-/CPU-Fallbacks im Game messen](#nem-5fe179fa) · [NEM · ANM-P07c · Pose Library und gemeinsame Equipment Action Timeline integrieren](#nem-ecea89c4) · [NEM · ANM-P06b · Project-/A1-Hand-Constraints auf gemeinsamen Rig-Vertrag migrieren](#nem-749096b0) · [NEM · ANM-P06c · Gemeinsame Body-/Arms-/Eye-/Equipment Pose Publication konsolidieren](#nem-99a2caad) · [NEM · ANM-P09c · Gameplay Pose in NET Hitbox-/SRV-Consumer anbinden](#nem-807e4596) · [NEM · ANM-P09b · ANM Consumer der gemeinsamen NET Presentation Timeline implementieren](#nem-64f89cf9) · [NEM · ANM-P05e · Nemisis Locomotion-/Traversal-Pose-Policy an Movement States anbinden](#nem-94bc8fab) · [NEM · Reproduzierbaren vollständigen Match-Test erstellen/prüfen](BASE.md#nem-7893fa02) · [NEM · Facility mit zwei echten Clients manuell abnehmen](BASE.md#nem-e09692a3) · [NEM · Movement Production Acceptance mit Input-, Camera-, Match- und Owner-Gates abnehmen](MOV.md#nem-9c8f3d71) · [NEM · NET-P10d · Match/WAN/Fairness- und Langzeit-Abnahme durchführen](NET.md#nem-ab36ad4a) · [NEM · SRV-P01c · Server Production Readiness, Capacity/Soak/Recovery und Owner-Gates abnehmen](SRV.md#nem-c9fdbf0f)

**Bestand / Quellcode:** Vorhandene Draft/FP26/2-client-Abnahmen und historische Tests behalten; grüne CPU CI ≠ visuelle Qualität. 165 FPS ist Ziel.

**Technische Umsetzung:**

- [ ] A1/Project und unterstützte Item-Kombinationen auf echten Maps und Movement-Lab-Transitions aufnehmen. <!-- bac9c366-1ba3-55a1-a053-8b9ece2925ea -->
- [ ] Local/observer, hip/ADS, sprint/slide/wallrun/mantle, crouch/low ceiling, spawn/switch/abort visuell und numerisch prüfen. <!-- 3b7f74b5-a9be-5756-ae28-ff5f10416e68 -->
- [ ] 6v6 Render/CPU/GPU/pose age/IK residual/queue/memory mit echten Release-Builds und NET-conditions messen. <!-- aaab8666-260d-55d9-8dfc-fdeb07c8488c -->
- [ ] Headless gameplay pose/history und visual LOD independence im gemeinsamen NET/PHY/SRV gate bestätigen. <!-- 35c657b2-d956-5bcb-8be4-619f6b611edd -->
- [ ] Owner-/Art-/Hardware-Gates mit konkreten Capture-/Trace-Links und bekannten Abweichungen abnehmen. <!-- 2d6ddbee-3927-57e5-ba54-281f957e5f4d -->

**Abnahme:** ANM-T08–28 je Consumer; kein Anspruch auf 165 FPS oder vollständige visuelle AAA-Abnahme ohne Messung.

**Abhängigkeiten:** ENG · P0 · ANM-12 · Animation-/Rigging-Contract und SDK-/GPU-Acceptance abnehmen; NEM · P1 · ANM-08 · Local/Remote Animation Budgets und GPU-/CPU-Fallbacks im Game messen; NEM · P1 · ANM-07 · Pose Library und gemeinsame Equipment Action Timeline integrieren; NEM · P0 · ANM-06 · Project-/A1-Hand-Constraints auf gemeinsamen Rig-Vertrag migrieren; NEM · P0 · ANM-06 · Gemeinsame Body-/Arms-/Eye-/Equipment Pose Publication konsolidieren; NEM · P1 · ANM-09 · Gameplay Pose in NET Hitbox-/SRV-Consumer anbinden; NEM · P1 · ANM-09 · ANM Consumer der gemeinsamen NET Presentation Timeline implementieren; NEM · P1 · ANM-05 · Nemisis Locomotion-/Traversal-Pose-Policy an Movement States anbinden; NEM · P0 | Reproduzierbaren vollständigen Match-Test erstellen/prüfen; NEM · P0 | Facility mit zwei echten Clients manuell abnehmen; NEM · P0 | MOV-11 · Movement Production Acceptance mit Input-, Camera-, Match- und Owner-Gates abnehmen; NEM · P0 | NET-12 · NET-P10d · Match/WAN/Fairness- und Langzeit-Abnahme durchführen; NEM · P0 | SRV-12 · SRV-P01c · Server Production Readiness, Capacity/Soak/Recovery und Owner-Gates abnehmen

**Quellen (gepinnt):**
- [game/src/GameApp.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)
- [game/src/net/GameAppMatch.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp)
- [game/src/player/PlayerSkeletalAnimator.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerSkeletalAnimator.cpp)
- [tests/player_hand_constraints_tests.cpp](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/player_hand_constraints_tests.cpp)
- [docs/recovery/FIRST_PERSON_RECOVERY.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/FIRST_PERSON_RECOVERY.md)
- [docs/recovery/PHASE5_M4_ARMED_IDLE.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/PHASE5_M4_ARMED_IDLE.md)
- [docs/recovery/PROGRESS.md](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/recovery/PROGRESS.md)

**Status:** geplant; keine Implementierung, neuer Test oder Hardware-/Owner-Abnahme. Audit 06.12.2026; Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Game 2abcee7e51987c221c7bb60c9b6f2874d54ce116; Consumer-Pin 4957f2de14a10a8a49c74bc18d77e3904e5375bf separat prüfen.

`a0e561eb-7d38-5974-a18f-dbd3a1e6b2f6` · `Nemisis` · `animation-rigging` · `ANM-12` · `aaa-plan`
<!-- Nexus 43b66386-f6f3-5c6e-9fd6-943d57716f80 | 2026-12-06T07:47:03.744Z | 2026-12-06T07:47:03.744Z -->
