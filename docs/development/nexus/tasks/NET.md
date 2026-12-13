# Nemisis · Netzwerk und Replikation

[Gemeinsame Integration](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/README.md) · [NovaCore Engine](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/README.md) · [Nemisis](../README.md) · [NovaCore Studio](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/README.md)

14 Aufgaben · [Reihenfolge](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/ORDER.md) · [NovaCore Engine](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/NET.md) · [NovaCore Studio](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/NET.md)

| Aufgabe | Nexus | Stufe | Direkte Voraussetzungen |
| --- | --- | ---: | ---: |
| [NET-00 · NET-P01 · Historische 6v6-Baseline mit heutiger Revision wiederholen](#nem-801e51af) | P0 · Offen | 3 | 2 |
| [NET-01 · NET-P02b · Match Command Gaps und Pending-Queue-Recovery korrigieren](#nem-dbe38394) | P0 · Offen | 18 | 3 |
| [NET-03 · Match Compatibility Manifest und Ready-/Lifecycle-Integration](#nem-5f802b07) | P0 · Offen | 20 | 4 |
| [NET-05 · NET-P07b · Match Prediction auf gemeinsame Replay-/ACK-Verträge migrieren](#nem-5043cff8) | P0 · Offen | 21 | 4 |
| [NET-05 · Autoritative Gameplay Event IDs und Prediction-/Feedback-Dedup integrieren](#nem-281b54ec) | P1 · Offen | 22 | 3 |
| [NET-06 · NET-P06b · Remote Root, Animation und Equipment auf eine Timeline bringen](#nem-1a21371b) | P1 · Offen | 23 | 3 |
| [NET-07 · NET-P08c · Nemisis Match-Snapshots auf generische Replication migrieren](#nem-8c24caf5) | P1 · Offen | 22 | 3 |
| [NET-08 · Remote Position/Velocity/Rotation und Input Encoding evaluieren](#nem-4bfc8142) | P1 · Offen | 24 | 3 |
| [NET-09 · NET-P04b · Serverseitig validierte Rewind-Time- und Fairness-Policy](#nem-240b4e32) | P0 · Offen | 19 | 3 |
| [NET-10 · NET-P09 · Gameplay-Hitbox-Rig/Gameplay-Pose als Match-Consumer integrieren](#nem-62c563a0) | P1 · Offen | 20 | 5 |
| [NET-10 · Historische kinematische und kritische World-Collider im Match nutzen](#nem-cfe5a12a) | P1 · Offen | 20 | 3 |
| [NET-10 · Simultaneous Gameplay Resolution als explizite Match-Regel definieren](#nem-3202f4a6) | P0 · Offen | 13 | 2 |
| [NET-11 · NET-P10a · Bestehenden UDP-Impairment-Relay für reproduzierbare Profile ausbauen](#nem-ef396702) | P0 · Offen | 4 | 2 |
| [NET-12 · NET-P10d · Match/WAN/Fairness- und Langzeit-Abnahme durchführen](#nem-ab36ad4a) | P0 · Offen | 25 | 13 |

<a name="nem-801e51af"></a>

## NEM · P0 | NET-00 · NET-P01 · Historische 6v6-Baseline mit heutiger Revision wiederholen

**Offen** · Priorität `high` · Stufe 3 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · NET-P01 · Packet-/Command-/Snapshot-Trace und Network-Metriken etablieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/NET.md#eng-74e479b8) · [NEM · Reproduzierbaren vollständigen Match-Test erstellen/prüfen](BASE.md#nem-7893fa02)

**Direkte Folgeaufgaben**  [NEM · NET-P02b · Match Command Gaps und Pending-Queue-Recovery korrigieren](#nem-dbe38394) · [ENG · NET-P05 · GameNetworkingSockets optional als Production-Kandidat evaluieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/NET.md#eng-26b6f83e) · [NEM · NET-P08c · Nemisis Match-Snapshots auf generische Replication migrieren](#nem-8c24caf5) · [NEM · NET-P10a · Bestehenden UDP-Impairment-Relay für reproduzierbare Profile ausbauen](#nem-ef396702) · [NEM · SRV-P01b · Server-Ressourcenbaseline und System-Slices erfassen](SRV.md#nem-9b86fe40) · [NEM · GPL-P01a · Gemeinsame Gameplay-Baseline für Training, Private Match und Host erfassen](GPL.md#nem-50be4ffe) · [NEM · AUD-P10f · Nemisis 6v6 Spatial-/Movement-Audio und Consumer-Abnahme durchführen](AUD.md#nem-253bc594)

**Bestand / Quellcode:** docs/recovery/PROGRESS.md 22.11.2026: Ryzen 5 5500, Win11 MSVC Release, Dev Range 12 lokale Clients / 1200 Ticks. P50 0,6 / P95 3,0 / P99 7,4 ms; 7 >16,67 ms; max 36,406 ms; 29.443 B/s je Client; max Datagramm 982 B. Keine neue Messung.

**Technische Umsetzung:** Bestehende Match-Gates und hosted_match.py wiederverwenden. Heutige exakte Pins sowie Engine-Kandidat getrennt protokollieren; lokale, LAN- und WAN-Tests nicht vermischen.

**Abnahme:**

- [ ] Alte Messung reproduzieren oder Unterschiede erklären <!-- c5396be8-f73f-5a6b-a206-27878ebd646c -->
- [ ] Engine/Game/Pins, Build/Hardware/Map/Seed festhalten <!-- 6956a028-5688-57aa-936e-dd3a78190aa1 -->
- [ ] ACK-Gaps und Pending Queue Age aufzeichnen <!-- 5021b3a5-e86c-505d-95b0-7dc9fae9de7b -->
- [ ] Komponentengrößen und Sendeerfolg erfassen <!-- 91317dfc-972a-5c7f-8ba7-8abb90020421 -->
- [ ] Remote Playback Age und Correction Traces erfassen <!-- cc74fa73-aad8-5daa-af5b-1f5e37f0d58c -->

**Abhängigkeiten:** ENG · P0 | NET-00 · NET-P01 · Packet-/Command-/Snapshot-Trace und Network-Metriken etablieren; NEM · P0 | Reproduzierbaren vollständigen Match-Test erstellen/prüfen

Status: geplant; kein neuer Implementierungs-/Build-/Hardware-Nachweis. Quellcode-Audit 05./06.12.2026; Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Game 2abcee7e51987c221c7bb60c9b6f2874d54ce116. Consumer-Pin und Scope vor Umsetzung prüfen.

**SRV Consumer-Ergänzung · 06.12.2026:** SRV · Historischen 22.11.2026 1200-Tick-12-Client-Test auf aktuellem gepinntem Release wiederholen; separate CPU-Zeit, Lateness und Memory, keine Hostdichte aus P99.

**AUD-Integration (06.12.2026; offen):** 6v6-Baseline mit separatem Audio Command-/Mixer-/Underrun-Trace wiederholen; keine CPU-Zeiten addieren.
Kanonische Audio-Consumer: NEM · P0 | AUD-12 · AUD-P10f · Nemisis 6v6 Spatial-/Movement-Audio und Consumer-Abnahme durchführen (Task 253bc594-2acc-51eb-b523-fce66f95b81a). Bestehende fachliche Ownership und Status unverändert; dies ist keine zusätzliche harte Voraussetzung für frühere Teilabnahmen.

**Weitere Teilschritte**

- [ ] SRV · Historischen 22.11.2026 1200-Tick-12-Client-Test auf aktuellem gepinntem Release wiederholen; separate CPU-Zeit, Lateness und Memory, keine Hostdichte aus P99. <!-- 887edcc4-0982-577f-9f22-6c9aa1e2e39b -->
- [ ] AUD-Integration: 6v6-Baseline mit separatem Audio Command-/Mixer-/Underrun-Trace wiederholen; keine CPU-Zeiten addieren. <!-- cdfa1bcb-2a72-5271-b762-880f9649938c -->

`801e51af-2ea0-5dcd-97a3-fc19d82a3d93` · `Nemisis` · `networking` · `NET-00` · `aaa-plan`
<!-- Nexus 99e9e1a3-8176-56b3-8fdd-efae02555936 | 2026-12-05T23:25:06.380Z | 2026-12-06T16:09:41.713Z -->

<a name="nem-dbe38394"></a>

## NEM · P0 | NET-01 · NET-P02b · Match Command Gaps und Pending-Queue-Recovery korrigieren

**Offen** · Priorität `high` · Stufe 18 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · NET-P02a · Command Sequence, Target Tick und Deadline-Vertrag](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/NET.md#eng-412261b0) · [NEM · NET-P01 · Historische 6v6-Baseline mit heutiger Revision wiederholen](#nem-801e51af) · [NEM · MOV-P02b · Game Command Timeline auf Event-Sequenzen migrieren](MOV.md#nem-649efa77)

**Direkte Folgeaufgaben**  [NEM · NET-P07b · Match Prediction auf gemeinsame Replay-/ACK-Verträge migrieren](#nem-5043cff8) · [NEM · NET-P04b · Serverseitig validierte Rewind-Time- und Fairness-Policy](#nem-240b4e32) · [NEM · SRV-P02d · Host-Überlastungs- und Deadline-Recovery-Policy anbinden](SRV.md#nem-7ac8578b) · [NEM · SRV-P04c · Playing Disconnect und Reconnect als Match-Policy integrieren](SRV.md#nem-8c137f18)

**Bestand / Quellcode:** FacilityMatch.cpp: inputWindow=120, nur ack+1. FacilityMatchClient.cpp: 120 pending, oldest + sieben recent, neue Commands bei voller Queue nicht übernommen.

**Technische Umsetzung:** Host/Client auf generischen Scheduler migrieren; bounded Hold/Neutral-Policy für kontinuierliche Eingaben, keine Wiederholung von Look/Edges, keine willkürliche Extra-Simulation. Bei Rückstau Deadline/Skip/Resync explizit; MOV Event IDs konsumieren.

**Abnahme:**

- [ ] Einzel-/Burst-Loss mit normalisierendem Backlog <!-- c12ba172-feae-5e56-9669-e68222be1411 -->
- [ ] Kein doppeltes Event oder Look Delta <!-- 5ee011ea-5c5d-531f-b6e1-1b183b7b090f -->
- [ ] Full Queue sichtbar und kontrollierte Recovery <!-- eb5d319f-a3a4-522a-9ffa-58e2b686e0d4 -->
- [ ] Gehaltene Eingabe nur begrenzt, dann neutral <!-- c119cc6f-4fcc-5dc1-9eb7-c359b545898e -->
- [ ] ACK/Replay State konsistent <!-- f60bc267-241f-5c1b-85bd-afb0698eed79 -->

**Abhängigkeiten:** ENG · P0 | NET-01 · NET-P02a · Command Sequence, Target Tick und Deadline-Vertrag; NEM · P0 | NET-00 · NET-P01 · Historische 6v6-Baseline mit heutiger Revision wiederholen; NEM · P0 | MOV-07 · MOV-P02b · Game Command Timeline auf Event-Sequenzen migrieren

Status: geplant; kein neuer Implementierungs-/Build-/Hardware-Nachweis. Quellcode-Audit 05./06.12.2026; Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Game 2abcee7e51987c221c7bb60c9b6f2874d54ce116. Consumer-Pin und Scope vor Umsetzung prüfen.

`dbe38394-85d6-5798-bde5-86b9fa9991d6` · `Nemisis` · `networking` · `NET-01` · `aaa-plan`
<!-- Nexus 03a4a8bb-574f-5260-bfa6-e2bdd7d718c2 | 2026-12-05T23:25:06.380Z | 2026-12-05T23:25:06.380Z -->

<a name="nem-5f802b07"></a>

## NEM · P0 | NET-03 · Match Compatibility Manifest und Ready-/Lifecycle-Integration

**Offen** · Priorität `high` · Stufe 20 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · Versionierte Codec-/Parser-Validierung und Paketgrenzen vereinheitlichen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/NET.md#eng-02b6bcb8) · [NEM · MOV-P07b · Gemeinsame Training-/Match-Profile und Compatibility Gate anbinden](MOV.md#nem-7f40aa9a) · [ENG · Versionierte Asset-Packages und Client-/Server-Closure pilotieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AST.md#eng-adb82a30) · [ENG · Historischen Hitbox-Asset-/Physics-Pose-Vertrag vorbereiten](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-87e1a6ed)

**Direkte Folgeaufgaben**  [NEM · NET-P07b · Match Prediction auf gemeinsame Replay-/ACK-Verträge migrieren](#nem-5043cff8) · [NEM · SRV-P04a · Allocation-, Lobby- und Ready-Deadlines ergänzen](SRV.md#nem-a6cd608d) · [NEM · SRV-P05c · Expliziten Server Package Root und Gameplay-Manifest-Consumer anbinden](SRV.md#nem-1efc27fe) · [NEM · GPL-P08d · Tatsächliche Match-Mode-Config und unterstützte Regeln vereinheitlichen](GPL.md#nem-cef3ed19) · [NEM · GPL-P09a · GPL Definition Closure in vorhandenes Match Compatibility Manifest integrieren](GPL.md#nem-ae86e681) · [ENG · WLD-P09a · Gameplay-/Visual-World-Package und getrennte Revisionsverträge spezifizieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/WLD.md#eng-776a2f5e) · [NEM · WLD-P09d · Nemisis World-Package-Adapter und Gameplay-Fingerprint-Parität integrieren](WLD.md#nem-b645f5f8) · [NEM · AUD-P09e · Remote Audio Events in vorhandene NET-/GPL-Presentation-Verträge integrieren](AUD.md#nem-435c104c)

**Bestand / Quellcode:** MatchRules.cpp: Lore Layout Fingerprint umfasst ausgewählte Primitives/Spawns, Legacy-Maps Fingerprint 0. MOV Profile Gate und AST Server Closure existieren als Tasks.

**Technische Umsetzung:** Kanonisches Manifest aus Protocol-, Movement-/Physics-, Collision-, Gameplay Pose-/Equipment-/Ability-/Rules-Revisionsdaten. Bestehende Ready-Prüfung erweitern; visuelle Assets nicht unnötig einbeziehen; Fehler verständlich melden.

**Abnahme:**

- [ ] Beide Engine-Pins getrennt erfassen <!-- 3d811422-5d58-5b45-bb8d-d3110239cdd1 -->
- [ ] Mismatch vor Playing erkennen <!-- 9bbb2a7c-7c44-5cb5-86fc-228ebef12bf1 -->
- [ ] Legacy/Helion/Nysa kontrolliert migrieren <!-- 96e00666-04b1-5b57-afe7-829b71445c7d -->
- [ ] Keine Asset-/Profile-Kopien oder automatische Repins <!-- 40bbcb27-6dd8-54fe-ab35-1e80028adad7 -->
- [ ] NET-T09/T18 <!-- aafb21f6-563a-56cc-aca2-ccbf253b4e88 -->

**Abhängigkeiten:** ENG · P0 | NET-03 · Versionierte Codec-/Parser-Validierung und Paketgrenzen vereinheitlichen; NEM · P0 | MOV-09 · MOV-P07b · Gemeinsame Training-/Match-Profile und Compatibility Gate anbinden; ENG · P0 | AST-06 · Versionierte Asset-Packages und Client-/Server-Closure pilotieren; ENG · P1 | PHY-09 · Historischen Hitbox-Asset-/Physics-Pose-Vertrag vorbereiten

Status: geplant; kein neuer Implementierungs-/Build-/Hardware-Nachweis. Quellcode-Audit 05./06.12.2026; Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Game 2abcee7e51987c221c7bb60c9b6f2874d54ce116. Consumer-Pin und Scope vor Umsetzung prüfen.

**SRV Consumer-Ergänzung · 06.12.2026:** SRV · Bestehendes Compatibility Manifest/Ready Wire Schema als kanonisch nutzen; Package Root, Simulation Timing, Gameplay-Hash und Allocation Readiness getrennt prüfen.

**GPL-Consumer-Vertrag (06.12.2026, geplant):** Match Compatibility Manifest um Character, Item, Ability, Effect und Mode Definition Closure ergänzen.

World Deep Dive 06.12.2026 · Ergänzung (WLD, offen):
WLD gameplay revision aus collision/spawn/typed marker/surface and relevant profiles; visual-only edits independent, semantic ordering nicht blind sortieren.

**AUD-Integration (06.12.2026; offen):** Gameplay-relevante Audio Event Schemas in Compatibility prüfen, persönliche Gains/HRTF und rein kosmetische Assets nicht unnötig koppeln.
Kanonische Audio-Consumer: NEM · P1 | AUD-10 · AUD-P09e · Remote Audio Events in vorhandene NET-/GPL-Presentation-Verträge integrieren (Task 435c104c-b94a-5bf0-ad63-a0953f1af46d). Bestehende fachliche Ownership und Status unverändert; dies ist keine zusätzliche harte Voraussetzung für frühere Teilabnahmen.

**Weitere Teilschritte**

- [ ] SRV · Bestehendes Compatibility Manifest/Ready Wire Schema als kanonisch nutzen; Package Root, Simulation Timing, Gameplay-Hash und Allocation Readiness getrennt prüfen. <!-- 426eb283-ddf8-52b4-8e26-1359921e8040 -->
- [ ] Match Compatibility Manifest um Character, Item, Ability, Effect und Mode Definition Closure ergänzen. <!-- 652c5a2f-e9a6-5c26-b422-4fd9554def77 -->
- [ ] WLD gameplay revision aus collision/spawn/typed marker/surface and relevant profiles; visual-only edits independent, semantic ordering nicht blind sortieren. <!-- 846a50e5-9c3e-54f2-85d3-f909c5b9cff5 -->
- [ ] AUD-Integration: Gameplay-relevante Audio Event Schemas in Compatibility prüfen, persönliche Gains/HRTF und rein kosmetische Assets nicht unnötig koppeln. <!-- c0a2b831-51d8-5b2b-998a-61e0006517ac -->

`5f802b07-e05c-51be-a830-39b3656fae4d` · `Nemisis` · `networking` · `NET-03` · `aaa-plan`
<!-- Nexus 72a2bc91-ad05-5ff2-b474-a0a23d8323ee | 2026-12-05T23:25:06.380Z | 2026-12-06T16:09:41.713Z -->

<a name="nem-5043cff8"></a>

## NEM · P0 | NET-05 · NET-P07b · Match Prediction auf gemeinsame Replay-/ACK-Verträge migrieren

**Offen** · Priorität `high` · Stufe 21 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · NET-P07a · Generisches Reconciliation-/Replay-Framework begrenzen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/NET.md#eng-259fd190) · [NEM · NET-P02b · Match Command Gaps und Pending-Queue-Recovery korrigieren](#nem-dbe38394) · [NEM · Match Compatibility Manifest und Ready-/Lifecycle-Integration](#nem-5f802b07) · [NEM · MOV-P09b · Collision-aware Camera Travel und visuelle Reconciliation verbessern](MOV.md#nem-6c46614c)

**Direkte Folgeaufgaben**  [NEM · Autoritative Gameplay Event IDs und Prediction-/Feedback-Dedup integrieren](#nem-281b54ec) · [NEM · NET-P08c · Nemisis Match-Snapshots auf generische Replication migrieren](#nem-8c24caf5) · [NEM · GPL-P03d · Lokale Reset- und Match-Respawn-Operationen zusammenführen](GPL.md#nem-f18c2241) · [NEM · GPL-P09c · GPL-States und Events in vorhandene Prediction/Reconciliation integrieren](GPL.md#nem-b1abe8d7) · [NEM · AUD-P02c · Match-Audio von Counter-Differenzen auf tatsächliche neue Presentation-Events umstellen](AUD.md#nem-3c13ef57)

**Bestand / Quellcode:** FacilityMatchClient.cpp: setzt predicted auf newest, prune ACK, replays all pending. GameAppMatch kopiert Ergebnis in ECS.

**Technische Umsetzung:** Vorhandenen aktiven Matchpfad mit Engine-Reconcile und MOV State Schema verbinden. Auf Apply/Skip ACK und tatsächliche Input-Queue Recovery reagieren; sichere Simulation Correction, visuelle Offsets bei MOV belassen.

**Abnahme:**

- [ ] Kein Replay bereits bestätigter/übersprungener Inputs <!-- f28c698a-b81d-50c7-b975-13781ac74db2 -->
- [ ] Full-state Roundtrip mit Traversal/Equipment <!-- ba426d2a-cfb3-52bf-89e3-34d206652c8e -->
- [ ] State Error first divergence <!-- cf5d54b6-bcf7-578b-90ab-5ab1a21c432a -->
- [ ] bounded replay und Hard Resync <!-- 8288c389-24a1-51bc-967a-d92fdc78d2c5 -->
- [ ] NET-T05/T17/T24 <!-- 7e8990bd-f095-5bca-bcce-74ac785a596f -->

**Abhängigkeiten:** ENG · P0 | NET-05 · NET-P07a · Generisches Reconciliation-/Replay-Framework begrenzen; NEM · P0 | NET-01 · NET-P02b · Match Command Gaps und Pending-Queue-Recovery korrigieren; NEM · P0 | NET-03 · Match Compatibility Manifest und Ready-/Lifecycle-Integration; NEM · P1 | MOV-08 · MOV-P09b · Collision-aware Camera Travel und visuelle Reconciliation verbessern

Status: geplant; kein neuer Implementierungs-/Build-/Hardware-Nachweis. Quellcode-Audit 05./06.12.2026; Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Game 2abcee7e51987c221c7bb60c9b6f2874d54ce116. Consumer-Pin und Scope vor Umsetzung prüfen.

**AUD-Integration (06.12.2026; offen):** Pending Replay erzeugt keine neuen Playback-Events; nur neue bestätigte/predicted Actions an AUD.
Kanonische Audio-Consumer: NEM · P0 | AUD-01 · AUD-P02c · Match-Audio von Counter-Differenzen auf tatsächliche neue Presentation-Events umstellen (Task 3c13ef57-f2f6-59ce-8a98-fdda24510918). Bestehende fachliche Ownership und Status unverändert; dies ist keine zusätzliche harte Voraussetzung für frühere Teilabnahmen.

**Weitere Teilschritte**

- [ ] AUD-Integration: Pending Replay erzeugt keine neuen Playback-Events; nur neue bestätigte/predicted Actions an AUD. <!-- ec229062-7eb4-5baa-b9a7-6a12396ccdb7 -->

`5043cff8-2354-521d-8c6c-4f5f43ea9768` · `Nemisis` · `networking` · `NET-05` · `aaa-plan`
<!-- Nexus 07fbdb8a-4183-516a-bfec-e95355e52bba | 2026-12-05T23:25:06.380Z | 2026-12-06T16:09:41.713Z -->

<a name="nem-281b54ec"></a>

## NEM · P1 | NET-05 · Autoritative Gameplay Event IDs und Prediction-/Feedback-Dedup integrieren

**Offen** · Priorität `mid` · Stufe 22 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · Message Delivery Classes und getrennte ACK-Ebenen schneiden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/NET.md#eng-6dc80feb) · [ENG · Movement Events, Presentation Dedup und Animation-/Audio-Vertrag definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/MOV.md#eng-fc60e4e4) · [NEM · NET-P07b · Match Prediction auf gemeinsame Replay-/ACK-Verträge migrieren](#nem-5043cff8)

<details><summary>11 direkte Folgeaufgaben</summary>

[NEM · NET-P06b · Remote Root, Animation und Equipment auf eine Timeline bringen](#nem-1a21371b) · [NEM · NET-P10d · Match/WAN/Fairness- und Langzeit-Abnahme durchführen](#nem-ab36ad4a) · [NEM · SRV-P03c · Immutable Match Result und terminale Zustandszustellung definieren](SRV.md#nem-fc773f4e) · [ENG · SRV-P09b · Autoritativen Headless Replay Runner und Checkpoint-Contract entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-4d679af2) · [NEM · ANM-P02b · Logische Character Animation und tatsächliche Clip-Zeit zusammenführen](ANM.md#nem-df47d112) · [NEM · ANM-P07c · Pose Library und gemeinsame Equipment Action Timeline integrieren](ANM.md#nem-ecea89c4) · [ENG · GPL-P08a · Typisierte Gameplay Result Events und immutable Commit Batches definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-d1c73144) · [NEM · GPL-P09c · GPL-States und Events in vorhandene Prediction/Reconciliation integrieren](GPL.md#nem-b1abe8d7) · [ENG · AUD-P02a · Audio Event Request als typisierten Consumer gemeinsamer Gameplay-Events definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-edc58c6e) · [NEM · AUD-P02c · Match-Audio von Counter-Differenzen auf tatsächliche neue Presentation-Events umstellen](AUD.md#nem-3c13ef57) · [NEM · AUD-P09e · Remote Audio Events in vorhandene NET-/GPL-Presentation-Verträge integrieren](AUD.md#nem-435c104c)

</details>

**Bestand / Quellcode:** GameAppMatch.cpp: shotIndex/hits/score-Differenzen, mehrere Ereignisse können zusammenfallen; MOV hat gemeinsamen Event-Vertrag geplant.

**Technische Umsetzung:** EventId aus Epoch, Entity/Life, Sequence und expliziter Zeit; Predicted/Confirmed/Corrected/Cancelled. Zuverlässige bzw. deduplizierte Delivery; lokale Präsentation getrennt von bestätigtem Gameplay.

**Abnahme:**

- [ ] Kein doppelter Feedback-Event bei Replay <!-- 273ac879-2dbb-53f5-8463-9e9aaba66a07 -->
- [ ] mehrere Events in einem Snapshot erhalten <!-- 16e7f471-5651-5b01-a3a1-c38a9d288f9a -->
- [ ] Respawn/Equipment-Wechsel/Lifecycle korrekt <!-- a7efed86-2f26-5f35-a65a-0fcc09f166a4 -->
- [ ] bestätigte HUD-/Audio-Rückmeldung <!-- 4b40b5c8-2569-58bb-9acf-f4a01296745a -->
- [ ] NET-T11/T17 <!-- 67d16940-4766-5257-8e3c-b992598b2e9d -->

**Abhängigkeiten:** ENG · P0 | NET-03 · Message Delivery Classes und getrennte ACK-Ebenen schneiden; ENG · P1 | MOV-09 · Movement Events, Presentation Dedup und Animation-/Audio-Vertrag definieren; NEM · P0 | NET-05 · NET-P07b · Match Prediction auf gemeinsame Replay-/ACK-Verträge migrieren

Status: geplant; kein neuer Implementierungs-/Build-/Hardware-Nachweis. Quellcode-Audit 05./06.12.2026; Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Game 2abcee7e51987c221c7bb60c9b6f2874d54ce116. Consumer-Pin und Scope vor Umsetzung prüfen.

**SRV Consumer-Ergänzung · 06.12.2026:** SRV · Stabile autoritative Event IDs auch für Lifecycle/Result Commit und Server Replay referenzieren; Result Persistence eigener Scope.

**GPL-Consumer-Vertrag (06.12.2026, geplant):** Gameplay ItemInstance/Life/Action/Effect-Kontext in bestehende Event IDs und Feedback-Dedup aufnehmen.

**AUD-Integration (06.12.2026; offen):** Audio Event Identity/Prediction-Dedup als konkreten Consumer abnehmen, Counter-Differenz nicht als Event-ID behandeln.
Kanonische Audio-Consumer: ENG · P0 | AUD-01 · AUD-P02a · Audio Event Request als typisierten Consumer gemeinsamer Gameplay-Events definieren (Task edc58c6e-8f4d-5df5-b3c3-974364d7b6ab), NEM · P0 | AUD-01 · AUD-P02c · Match-Audio von Counter-Differenzen auf tatsächliche neue Presentation-Events umstellen (Task 3c13ef57-f2f6-59ce-8a98-fdda24510918), NEM · P1 | AUD-10 · AUD-P09e · Remote Audio Events in vorhandene NET-/GPL-Presentation-Verträge integrieren (Task 435c104c-b94a-5bf0-ad63-a0953f1af46d). Bestehende fachliche Ownership und Status unverändert; dies ist keine zusätzliche harte Voraussetzung für frühere Teilabnahmen.

**Weitere Teilschritte**

- [ ] SRV · Stabile autoritative Event IDs auch für Lifecycle/Result Commit und Server Replay referenzieren; Result Persistence eigener Scope. <!-- 62d1e87f-d970-5fb8-8536-96d26b434f6c -->
- [ ] Gameplay ItemInstance/Life/Action/Effect-Kontext in bestehende Event IDs und Feedback-Dedup aufnehmen. <!-- e1ce53b1-85ab-53fc-89ca-13e57a061981 -->
- [ ] AUD-Integration: Audio Event Identity/Prediction-Dedup als konkreten Consumer abnehmen, Counter-Differenz nicht als Event-ID behandeln. <!-- 8e7510bb-2c93-5804-b6f3-e243c5ff8841 -->

`281b54ec-1313-5d89-ac91-3f3953dbffca` · `Nemisis` · `networking` · `NET-05` · `aaa-plan`
<!-- Nexus 9861533d-c11d-50bf-b5b2-96e4da749c8c | 2026-12-05T23:25:06.380Z | 2026-12-06T16:09:41.713Z -->

<a name="nem-1a21371b"></a>

## NEM · P1 | NET-06 · NET-P06b · Remote Root, Animation und Equipment auf eine Timeline bringen

**Offen** · Priorität `mid` · Stufe 23 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · NET-P06a · Mehrsample-Playback, Jitter Buffer und bounded Extrapolation](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/NET.md#eng-016527ce) · [NEM · Autoritative Gameplay Event IDs und Prediction-/Feedback-Dedup integrieren](#nem-281b54ec) · [ENG · First-/Third-Person Rendering und Skinning-Presentation optimieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/RND.md#eng-f7ba1998)

**Direkte Folgeaufgaben**  [NEM · Remote Position/Velocity/Rotation und Input Encoding evaluieren](#nem-4bfc8142) · [NEM · NET-P10d · Match/WAN/Fairness- und Langzeit-Abnahme durchführen](#nem-ab36ad4a) · [NEM · ANM-P09b · ANM Consumer der gemeinsamen NET Presentation Timeline implementieren](ANM.md#nem-64f89cf9) · [NEM · AUD-P09e · Remote Audio Events in vorhandene NET-/GPL-Presentation-Verträge integrieren](AUD.md#nem-435c104c) · [NEM · AUD-P09f · Entfernte Character Emitter unabhängig von Render Visibility betreiben](AUD.md#nem-bb737a4c)

**Bestand / Quellcode:** GameAppMatch.cpp: interpolierter Root via RemoteMatchPlayback; Motion/ADS/Pitch/Equipment aus neuestem Duelist.

**Technische Umsetzung:** RemotePresentationSample mit fractional time, life, root/velocity/stance/locomotion/traversal/phase/equipment/events. Neueste Authority nur für bewusst abweichende Lifecycle-Regeln. Render Animation LOD unabhängig von Gameplay Pose.

**Abnahme:**

- [ ] Root und Pose-Tick gemeinsam protokollieren <!-- 6fbfafd8-5ced-5aa0-9358-5abf349035cc -->
- [ ] Slide/Wallrun/Mantle/Respawn bei Jitter <!-- 4f2e4d21-15ed-5c53-85ef-02c35dea1949 -->
- [ ] keine unzulässigen Zwischenzustände <!-- 322b2fe6-e822-5e6c-bd0a-4b606b3db98a -->
- [ ] begrenzte Delay-/Underrun-Werte <!-- 26c9253c-688e-5da7-b1eb-84eef49efc31 -->
- [ ] near/far pose cadence ohne Gameplay-Effekt <!-- 299c80d3-2278-521a-b640-33ff094141e6 -->

**Abhängigkeiten:** ENG · P1 | NET-06 · NET-P06a · Mehrsample-Playback, Jitter Buffer und bounded Extrapolation; NEM · P1 | NET-05 · Autoritative Gameplay Event IDs und Prediction-/Feedback-Dedup integrieren; ENG · P1 | RND-06 · First-/Third-Person Rendering und Skinning-Presentation optimieren

Status: geplant; kein neuer Implementierungs-/Build-/Hardware-Nachweis. Quellcode-Audit 05./06.12.2026; Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Game 2abcee7e51987c221c7bb60c9b6f2874d54ce116. Consumer-Pin und Scope vor Umsetzung prüfen.

**ANM Consumer-Ergänzung · 06.12.2026:** ANM: gleicher fractional playback sample für Root, stance, graph/clip phase, equipment/action und events; absolute phase nach offscreen/cadence skip rekonstruieren, no separate playback buffer.

**AUD-Integration (06.12.2026; offen):** Remote Root/Action/Audio Event Time gemeinsam publizieren; Audio nicht an Camera Cone oder Skinning Cadence binden.
Kanonische Audio-Consumer: NEM · P1 | AUD-10 · AUD-P09e · Remote Audio Events in vorhandene NET-/GPL-Presentation-Verträge integrieren (Task 435c104c-b94a-5bf0-ad63-a0953f1af46d), NEM · P1 | AUD-10 · AUD-P09f · Entfernte Character Emitter unabhängig von Render Visibility betreiben (Task bb737a4c-bc8b-52c9-a18b-5ef472321247). Bestehende fachliche Ownership und Status unverändert; dies ist keine zusätzliche harte Voraussetzung für frühere Teilabnahmen.

**Weitere Teilschritte**

- [ ] ANM: gleicher fractional playback sample für Root, stance, graph/clip phase, equipment/action und events; absolute phase nach offscreen/cadence skip rekonstruieren, no separate playback buffer. <!-- a7945c7a-bdaa-58b4-ae32-c9c39b098cff -->
- [ ] AUD-Integration: Remote Root/Action/Audio Event Time gemeinsam publizieren; Audio nicht an Camera Cone oder Skinning Cadence binden. <!-- 0e277ce1-3cfa-51d0-9161-e9b6dd6060a3 -->

`1a21371b-caf0-5f09-bf83-5edb32f9074a` · `Nemisis` · `networking` · `NET-06` · `aaa-plan`
<!-- Nexus 97e3815f-463d-5639-8542-0dc076dfd261 | 2026-12-05T23:25:06.380Z | 2026-12-06T16:09:41.713Z -->

<a name="nem-8c24caf5"></a>

## NEM · P1 | NET-07 · NET-P08c · Nemisis Match-Snapshots auf generische Replication migrieren

**Offen** · Priorität `mid` · Stufe 22 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · NET-P08b · Field-level Deltas, Packetization und bounded Snapshot Buffers](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/NET.md#eng-1060967d) · [NEM · NET-P07b · Match Prediction auf gemeinsame Replay-/ACK-Verträge migrieren](#nem-5043cff8) · [NEM · NET-P01 · Historische 6v6-Baseline mit heutiger Revision wiederholen](#nem-801e51af)

**Direkte Folgeaufgaben**  [NEM · Remote Position/Velocity/Rotation und Input Encoding evaluieren](#nem-4bfc8142) · [NEM · NET-P10d · Match/WAN/Fairness- und Langzeit-Abnahme durchführen](#nem-ab36ad4a) · [NEM · GPL-P09c · GPL-States und Events in vorhandene Prediction/Reconciliation integrieren](GPL.md#nem-b1abe8d7) · [NEM · AUD-P09e · Remote Audio Events in vorhandene NET-/GPL-Presentation-Verträge integrieren](AUD.md#nem-435c104c)

**Bestand / Quellcode:** FacilityMatchCodec.cpp encodeMatch: per-client Vollzustand, komprimierte Remote Pose; Decode begrenzt auf 1200 B.

**Technische Umsetzung:** Kleiner Consumer-Slice mit Full/Delta-Parität, Baseline ACK und keyframe recovery; Legacy-Codec kompatibel als Vergleich erhalten bis Abnahme. Owner state vollständig, Remote bewusst reduziert.

**Abnahme:**

- [ ] 1v1 und 6v6 gleiche Endzustände <!-- 3feea46f-93f3-51ab-be8d-97ed39b53fe5 -->
- [ ] Worst-Case 216000 counters und packet budget <!-- a75523c2-b0c4-5565-860e-408b4a3c1173 -->
- [ ] Loss/reorder und generation tests <!-- 7b0056ad-7044-5460-ad7f-65f0e71340e2 -->
- [ ] Replay-/HUD-Parität <!-- 8da67c11-3c60-5894-891d-fc2db9995c8e -->
- [ ] Bytes/CPU gegenüber Baseline dokumentieren <!-- 7c099684-2987-5eb7-8e5c-4ec11a76d054 -->

**Abhängigkeiten:** ENG · P1 | NET-07 · NET-P08b · Field-level Deltas, Packetization und bounded Snapshot Buffers; NEM · P0 | NET-05 · NET-P07b · Match Prediction auf gemeinsame Replay-/ACK-Verträge migrieren; NEM · P0 | NET-00 · NET-P01 · Historische 6v6-Baseline mit heutiger Revision wiederholen

Status: geplant; kein neuer Implementierungs-/Build-/Hardware-Nachweis. Quellcode-Audit 05./06.12.2026; Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Game 2abcee7e51987c221c7bb60c9b6f2874d54ce116. Consumer-Pin und Scope vor Umsetzung prüfen.

**GPL-Consumer-Vertrag (06.12.2026, geplant):** GPL State über vorhandene Snapshot-Replication konsumieren; keine parallele GPL Codec-Runtime.

**AUD-Integration (06.12.2026; offen):** Audio Presentation Fields in vorhandene Replication aufnehmen, nicht separates Protokoll erfinden.
Kanonische Audio-Consumer: NEM · P1 | AUD-10 · AUD-P09e · Remote Audio Events in vorhandene NET-/GPL-Presentation-Verträge integrieren (Task 435c104c-b94a-5bf0-ad63-a0953f1af46d). Bestehende fachliche Ownership und Status unverändert; dies ist keine zusätzliche harte Voraussetzung für frühere Teilabnahmen.

**Weitere Teilschritte**

- [ ] GPL State über vorhandene Snapshot-Replication konsumieren; keine parallele GPL Codec-Runtime. <!-- ebf3d2e3-af21-56a3-ae2e-c9711cbad7b6 -->
- [ ] AUD-Integration: Audio Presentation Fields in vorhandene Replication aufnehmen, nicht separates Protokoll erfinden. <!-- dd7b9f66-45b5-55dd-bf74-3313f899886c -->

`8c24caf5-43c9-5168-a5d4-e02a28dc15bb` · `Nemisis` · `networking` · `NET-07` · `aaa-plan`
<!-- Nexus ea640b50-6e36-52c7-b49f-2087cbd13ef6 | 2026-12-05T23:25:06.380Z | 2026-12-06T16:09:41.713Z -->

<a name="nem-4bfc8142"></a>

## NEM · P1 | NET-08 · Remote Position/Velocity/Rotation und Input Encoding evaluieren

**Offen** · Priorität `mid` · Stufe 24 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · Bit Reader/Writer, Varints und kanonische Quantisierungs-API](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/NET.md#eng-1a70a73e) · [NEM · NET-P08c · Nemisis Match-Snapshots auf generische Replication migrieren](#nem-8c24caf5) · [NEM · NET-P06b · Remote Root, Animation und Equipment auf eine Timeline bringen](#nem-1a21371b)

**Direkte Folgeaufgaben**  [NEM · NET-P10d · Match/WAN/Fairness- und Langzeit-Abnahme durchführen](#nem-ab36ad4a)

**Bestand / Quellcode:** 44 B Command + 4 B observedTick; 27+48n application bytes; velocityByte 0,25 m/s, −32..31,75, pitch 1°; Position 3×float32.

**Technische Umsetzung:** Pro Profile definierte Präzision, cell-relative Position optional, bounded Velocity mit Escape/Overflow, View und Stance; Input bits ohne Look-Drift. Keine aggressive Owner-Kompression ohne Replays.

**Abnahme:**

- [ ] Quantisierungsfehler-Budget und saturation counter <!-- 39ecf5cf-92a9-5f86-9e98-4da5959cbaab -->
- [ ] alle repräsentativen Movement-Profile <!-- 128e47d4-4e24-5865-9408-0fb8d407b84b -->
- [ ] Worst-case und 1–8 Commands <!-- f57f58fa-944d-501b-a60b-7f00beb9be93 -->
- [ ] Owner replay parity <!-- 6d64c636-2cc4-5aec-93d3-a180f681b949 -->
- [ ] Savings und visual acceptance <!-- 1df1e552-cd34-59c4-a912-ed0a413b437c -->

**Abhängigkeiten:** ENG · P1 | NET-08 · Bit Reader/Writer, Varints und kanonische Quantisierungs-API; NEM · P1 | NET-07 · NET-P08c · Nemisis Match-Snapshots auf generische Replication migrieren; NEM · P1 | NET-06 · NET-P06b · Remote Root, Animation und Equipment auf eine Timeline bringen

Status: geplant; kein neuer Implementierungs-/Build-/Hardware-Nachweis. Quellcode-Audit 05./06.12.2026; Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Game 2abcee7e51987c221c7bb60c9b6f2874d54ce116. Consumer-Pin und Scope vor Umsetzung prüfen.

`4bfc8142-f488-53fe-8c0f-8d79a00260bd` · `Nemisis` · `networking` · `NET-08` · `aaa-plan`
<!-- Nexus b54dd519-94e7-53e8-981e-7f0ab7bae7e6 | 2026-12-05T23:25:06.380Z | 2026-12-05T23:25:06.380Z -->

<a name="nem-240b4e32"></a>

## NEM · P0 | NET-09 · NET-P04b · Serverseitig validierte Rewind-Time- und Fairness-Policy

**Offen** · Priorität `high` · Stufe 19 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · Fractional Simulation Time und gemeinsame Presentation-/Command-Zeitreferenzen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/NET.md#eng-f8cab6ad) · [NEM · NET-P02b · Match Command Gaps und Pending-Queue-Recovery korrigieren](#nem-dbe38394) · [ENG · Canonical Physics State, deterministische Hashes und historische Query-Snapshots](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-146543f4)

**Direkte Folgeaufgaben**  [NEM · NET-P09 · Gameplay-Hitbox-Rig/Gameplay-Pose als Match-Consumer integrieren](#nem-62c563a0) · [NEM · NET-P10d · Match/WAN/Fairness- und Langzeit-Abnahme durchführen](#nem-ab36ad4a)

**Bestand / Quellcode:** MatchArena::resolveShot: maxRewindTicks=12, old/future/life mismatch fällt auf aktuellen Tick; viewedTick client reported.

**Technische Umsetzung:** Zeitreferenz über serverseitig validiertes Clock-/Command-/Snapshot-Modell und begrenzte Playback-Policy. 200 ms Baseline zunächst behalten; ältere/future/fehlende History differenziert begründen. Fairness-Entscheidung Owner, kein automatisches größeres Fenster.

**Abnahme:**

- [ ] Zeitkontext und Ablehnungs-/Fallbackgrund nachvollziehbar <!-- 7b0d04e5-b84d-58d4-b94f-d4569935b0a7 -->
- [ ] old/future/missing/life/epoch <!-- 1b0aadac-e4cf-5980-a5a4-2a6d025e794f -->
- [ ] RTT/asymmetric/jitter und delayed commands <!-- fa023215-432d-5e70-8bc2-df6cc362866c -->
- [ ] 200-ms Baseline vs Kandidaten dokumentieren <!-- 870d6ee4-01be-5a84-885e-6ec28cc01745 -->
- [ ] NET-T10/T11 <!-- 5e7f05bd-e6a2-5810-bd7f-73482e3e2036 -->

**Abhängigkeiten:** ENG · P0 | NET-04 · Fractional Simulation Time und gemeinsame Presentation-/Command-Zeitreferenzen; NEM · P0 | NET-01 · NET-P02b · Match Command Gaps und Pending-Queue-Recovery korrigieren; ENG · P0 | PHY-09 · Canonical Physics State, deterministische Hashes und historische Query-Snapshots

Status: geplant; kein neuer Implementierungs-/Build-/Hardware-Nachweis. Quellcode-Audit 05./06.12.2026; Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Game 2abcee7e51987c221c7bb60c9b6f2874d54ce116. Consumer-Pin und Scope vor Umsetzung prüfen.

`240b4e32-3501-5d0e-9ca4-25351530a6e2` · `Nemisis` · `networking` · `NET-09` · `aaa-plan`
<!-- Nexus 1ed860f5-26e8-5b83-9508-d34acda827ff | 2026-12-05T23:25:06.380Z | 2026-12-05T23:25:06.380Z -->

<a name="nem-62c563a0"></a>

## NEM · P1 | NET-10 · NET-P09 · Gameplay-Hitbox-Rig/Gameplay-Pose als Match-Consumer integrieren

**Offen** · Priorität `mid` · Stufe 20 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · Fractional History Sampling und read-only Query Context integrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/NET.md#eng-da76090b) · [NEM · NET-P04b · Serverseitig validierte Rewind-Time- und Fairness-Policy](#nem-240b4e32) · [ENG · Historischen Hitbox-Asset-/Physics-Pose-Vertrag vorbereiten](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-87e1a6ed) · [ENG · Skeleton-/Animation-Assets separat cooken und Kompression prüfen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AST.md#eng-5060b20d) · [NEM · PHY-P03 Consumer · Range/Match auf gemeinsame World Queries migrieren](PHY.md#nem-f82fb27b)

**Direkte Folgeaufgaben**  [STU · Historical Gameplay-Pose-/Collision-Overlay im Character/Diagnostics Workspace](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/NET.md#stu-ffeb98e5) · [NEM · NET-P10d · Match/WAN/Fairness- und Langzeit-Abnahme durchführen](#nem-ab36ad4a) · [NEM · SRV-P05b · Gameplay Eye Geometry von Camera Presentation isolieren](SRV.md#nem-666daea3) · [ENG · SRV-P08b · Single-writer Server Job- und Snapshot-Publish-Vertrag evaluieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-fede2200) · [NEM · ANM-P09c · Gameplay Pose in NET Hitbox-/SRV-Consumer anbinden](ANM.md#nem-807e4596)

**Bestand / Quellcode:** DebugTarget.hpp vier floor-relative boxes; MatchRules::record feet/yaw/crouch scale; Render-Pose folgt anderen Quellen. PHY-09 definiert Shape/Pose-Vertrag, AST Skeleton/Cook.

**Technische Umsetzung:** Kanonische reduzierte Gameplay Pose aus Animation State, stabile Joint/Shape IDs; virtuelle Shapes in Headless auswerten. Vorhandene Legacy-Zones als Vergleich; Render IK/LOD nicht Authority.

**Abnahme:**

- [ ] Standing/crouch/slide/wallrun/mantle pose fixtures <!-- ac7d22fa-e838-5b96-9c49-d9816fe1e2dc -->
- [ ] Pose-Overlay und temporale Konsistenz <!-- aabb84ec-0b41-513f-806b-239929c02bcf -->
- [ ] Life/epoch/revision <!-- a4136ad8-3de6-599f-a1bf-6ca719056ac1 -->
- [ ] Speicher und Querykosten messen <!-- 16544d0e-0c65-5e54-bb1a-2bfc28f4253d -->
- [ ] Keine neue generische Physics Shape Library <!-- d8fcc970-740e-5f23-94a7-577d2911ef86 -->

**Abhängigkeiten:** ENG · P1 | NET-09 · Fractional History Sampling und read-only Query Context integrieren; NEM · P0 | NET-09 · NET-P04b · Serverseitig validierte Rewind-Time- und Fairness-Policy; ENG · P1 | PHY-09 · Historischen Hitbox-Asset-/Physics-Pose-Vertrag vorbereiten; ENG · P1 | AST-05 · Skeleton-/Animation-Assets separat cooken und Kompression prüfen; NEM · P0 | PHY-09 · PHY-P03 Consumer · Range/Match auf gemeinsame World Queries migrieren

Status: geplant; kein neuer Implementierungs-/Build-/Hardware-Nachweis. Quellcode-Audit 05./06.12.2026; Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Game 2abcee7e51987c221c7bb60c9b6f2874d54ce116. Consumer-Pin und Scope vor Umsetzung prüfen.

**SRV Consumer-Ergänzung · 06.12.2026:** SRV · CPU-only Gameplay Pose ohne GPU/SDL/Presentation; gleiche Gameplay-Pose und Hitbox Revision in Dedicated Release und Prediction.

**ANM Consumer-Ergänzung · 06.12.2026:** ANM: Hitbox Rig bleibt NET-/PHY-Consumer; canonical CPU Gameplay Pose aus validated shared skeleton and simulation profile mit life/revision, keine kosmetische Render-LOD-Abhängigkeit.

**Weitere Teilschritte**

- [ ] SRV · CPU-only Gameplay Pose ohne GPU/SDL/Presentation; gleiche Gameplay-Pose und Hitbox Revision in Dedicated Release und Prediction. <!-- c854bf0a-89f1-5b0e-9699-440350a8dd34 -->
- [ ] ANM: Hitbox Rig bleibt NET-/PHY-Consumer; canonical CPU Gameplay Pose aus validated shared skeleton and simulation profile mit life/revision, keine kosmetische Render-LOD-Abhängigkeit. <!-- 4f5df69d-e7bc-51b0-959a-0f41d0a8728a -->

`62c563a0-bb2f-50f9-8291-ade246d7b37a` · `Nemisis` · `networking` · `NET-10` · `aaa-plan`
<!-- Nexus 6ee0d40d-3fc9-5090-9d52-07ebe802de78 | 2026-12-05T23:25:06.380Z | 2026-12-06T07:47:03.744Z -->

<a name="nem-cfe5a12a"></a>

## NEM · P1 | NET-10 · Historische kinematische und kritische World-Collider im Match nutzen

**Offen** · Priorität `mid` · Stufe 20 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · Fractional History Sampling und read-only Query Context integrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/NET.md#eng-da76090b) · [ENG · Moving-/Rotating-Support mit Start-/Target-Pose und lokalen Anchors](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-e4f9a8ba) · [NEM · PHY-P03 Consumer · Range/Match auf gemeinsame World Queries migrieren](PHY.md#nem-f82fb27b)

**Direkte Folgeaufgaben**  [STU · Historical Gameplay-Pose-/Collision-Overlay im Character/Diagnostics Workspace](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/NET.md#stu-ffeb98e5) · [NEM · NET-P10d · Match/WAN/Fairness- und Langzeit-Abnahme durchführen](#nem-ab36ad4a)

**Bestand / Quellcode:** MatchRules::resolveShot prüft statische Map im aktuellen Zustand. PHY-09 und PHY-05 planen query snapshots und moving supports.

**Technische Umsetzung:** Nur autoritative relevante Shape/transform/filter/lifecycle records aus PHY-History verwenden; statische Collision shared immutable. Dynamic World Rewind nicht mit kosmetischen Props vermischen.

**Abnahme:**

- [ ] Historische Türen/Plattformen Fixtures <!-- 0c2a42a1-554d-5801-9990-1b3e09122c98 -->
- [ ] gemeinsame Query Geometry <!-- dd548474-b5c4-5b13-b547-44462adb731c -->
- [ ] keine Mutation Live-World <!-- cd4f652f-df44-5a7f-b572-e543f0d8d6ca -->
- [ ] Shape lease bis History expiry <!-- 5c61cd68-e522-5d6d-88af-834bb06b647f -->
- [ ] NET-T15 <!-- d28352c6-f435-508c-9d59-881162889c21 -->

**Abhängigkeiten:** ENG · P1 | NET-09 · Fractional History Sampling und read-only Query Context integrieren; ENG · P0 | PHY-05 · Moving-/Rotating-Support mit Start-/Target-Pose und lokalen Anchors; NEM · P0 | PHY-09 · PHY-P03 Consumer · Range/Match auf gemeinsame World Queries migrieren

Status: geplant; kein neuer Implementierungs-/Build-/Hardware-Nachweis. Quellcode-Audit 05./06.12.2026; Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Game 2abcee7e51987c221c7bb60c9b6f2874d54ce116. Consumer-Pin und Scope vor Umsetzung prüfen.

World Deep Dive 06.12.2026 · Ergänzung (WLD, offen):
World dynamic/kinematic gameplay collider revisions und history pins unabhängig von visual cell eviction, no stale rewind resource.

**Weitere Teilschritte**

- [ ] World dynamic/kinematic gameplay collider revisions und history pins unabhängig von visual cell eviction, no stale rewind resource. <!-- 14776445-c46e-5dd0-afb9-75e0cb9d85d5 -->

`cfe5a12a-7980-5591-ad30-70e69a2d9357` · `Nemisis` · `networking` · `NET-10` · `aaa-plan`
<!-- Nexus 68fc7f8c-0ea2-56a9-850b-97fa721a6624 | 2026-12-05T23:25:06.380Z | 2026-12-06T13:18:24.828Z -->

<a name="nem-3202f4a6"></a>

## NEM · P0 | NET-10 · Simultaneous Gameplay Resolution als explizite Match-Regel definieren

**Offen** · Priorität `high` · Stufe 13 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · NET-P01 · Packet-/Command-/Snapshot-Trace und Network-Metriken etablieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/NET.md#eng-74e479b8) · [NEM · PHY-P03 Consumer · Range/Match auf gemeinsame World Queries migrieren](PHY.md#nem-f82fb27b)

**Direkte Folgeaufgaben**  [NEM · NET-P10d · Match/WAN/Fairness- und Langzeit-Abnahme durchführen](#nem-ab36ad4a) · [NEM · SRV-P06b · Nemisis advanceMatch an einen deterministischen Tick-Systemgraph anbinden](SRV.md#nem-b86f2ba5) · [NEM · SRV-P03c · Immutable Match Result und terminale Zustandszustellung definieren](SRV.md#nem-fc773f4e) · [NEM · GPL-P05d · Training- und Match-Health über gemeinsame Effect-Commit-Verträge führen](GPL.md#nem-b0c0c598) · [ENG · GPL-P08a · Typisierte Gameplay Result Events und immutable Commit Batches definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-d1c73144) · [NEM · GPL-P08b · Gemeinsame GPL-Commit-Phasen in Nemisis Match/Training integrieren](GPL.md#nem-0cdadc6a)

**Bestand / Quellcode:** MatchSimulation.cpp sammelt traces, wertet anschließend Slot-Reihenfolge aus; resolveShot prüft aktuellen Life/Elimination und historische Geometrie.

**Technische Umsetzung:** Zweiphasig: immutable validierte Ergebnisrecords, explizite Konflikt-/Life-/Score-Regel, dann Commit. Owner entscheidet Gleichzeitigkeit; bestehende Tests erhalten und keine stillschweigende Balance-Änderung.

**Abnahme:**

- [ ] Slot permutation und gleichzeitige Events <!-- 266d0d87-1ce8-5df3-8970-c5e6956b9191 -->
- [ ] Life generation und score consistency <!-- a1dfa6a8-f925-574e-a342-4e3169d837cd -->
- [ ] deterministic ordering <!-- e9fc4c0a-4ee3-54d0-95be-38ae2dc27622 -->
- [ ] Feedback Event IDs <!-- 2acc2bc0-7aa0-5894-98d6-982569f41392 -->
- [ ] NET-T16 <!-- fb1af7ae-705b-54bb-bc51-70ae35b8e5de -->

**Abhängigkeiten:** ENG · P0 | NET-00 · NET-P01 · Packet-/Command-/Snapshot-Trace und Network-Metriken etablieren; NEM · P0 | PHY-09 · PHY-P03 Consumer · Range/Match auf gemeinsame World Queries migrieren

Status: geplant; kein neuer Implementierungs-/Build-/Hardware-Nachweis. Quellcode-Audit 05./06.12.2026; Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Game 2abcee7e51987c221c7bb60c9b6f2874d54ce116. Consumer-Pin und Scope vor Umsetzung prüfen.

**SRV Consumer-Ergänzung · 06.12.2026:** SRV · Gleichzeitige Gameplay-Event-Policy aus NET im Tick-Systemgraph integrieren; keine zweite Damage-/Event-Regel entwickeln.

**GPL-Consumer-Vertrag (06.12.2026, geplant):** Gleichzeitige Item-/Effect-/Score-Konflikte als explizite Gameplay-Policy am bestehenden Evaluation/Commit-Gate prüfen.

**Weitere Teilschritte**

- [ ] SRV · Gleichzeitige Gameplay-Event-Policy aus NET im Tick-Systemgraph integrieren; keine zweite Damage-/Event-Regel entwickeln. <!-- e483fa18-8b4a-530d-8ec0-baa7b80a0009 -->
- [ ] Gleichzeitige Item-/Effect-/Score-Konflikte als explizite Gameplay-Policy am bestehenden Evaluation/Commit-Gate prüfen. <!-- ff9611cd-a67c-5db2-9b2a-00b81fe0ab78 -->

`3202f4a6-a93b-58bb-bf0b-51d23a7d3bfe` · `Nemisis` · `networking` · `NET-10` · `aaa-plan`
<!-- Nexus 225e051a-01f1-5948-982a-ca70849a325a | 2026-12-05T23:25:06.380Z | 2026-12-06T10:18:02.646Z -->

<a name="nem-ef396702"></a>

## NEM · P0 | NET-11 · NET-P10a · Bestehenden UDP-Impairment-Relay für reproduzierbare Profile ausbauen

**Offen** · Priorität `high` · Stufe 4 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · NET-P01 · Packet-/Command-/Snapshot-Trace und Network-Metriken etablieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/NET.md#eng-74e479b8) · [NEM · NET-P01 · Historische 6v6-Baseline mit heutiger Revision wiederholen](#nem-801e51af)

**Direkte Folgeaufgaben**  [STU · NET-P10b · Network Diagnostics und Command-/Baseline-Timeline in Studio](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/NET.md#stu-7a762ebb) · [NEM · NET-P10d · Match/WAN/Fairness- und Langzeit-Abnahme durchführen](#nem-ab36ad4a) · [NEM · SRV-P08c · CPU Scheduling und Multi-Process Capacity Benchmark durchführen](SRV.md#nem-923f7317) · [NEM · SRV-P09a · Bestehende Headless Probes zu Server Load Harness erweitern](SRV.md#nem-8627b62d) · [NEM · AUD-P10f · Nemisis 6v6 Spatial-/Movement-Audio und Consumer-Abnahme durchführen](AUD.md#nem-253bc594)

**Bestand / Quellcode:** tools/match_test_network.py: jeder 11./13. Drop, 30–36 ms pro Richtung, seeded 20–46 ms; hosted_match.py mixed rotation, ready gates.

**Technische Umsetzung:** Erweitere vorhandenes Werkzeug um seed, burst, asymmetry, reorder, duplication, congestion, outage, time metrics; kein paralleles Testframework. Deterministische Trace-Replays und echte Prozess-Tests getrennt.

**Abnahme:**

- [ ] Profile/seed/real applied conditions loggen <!-- baf493c9-78b0-50fd-8534-5f35af3eb060 -->
- [ ] Gap recovery und baseline loss <!-- f53c712b-ef21-57c3-a9c3-be122d6bab30 -->
- [ ] Timeout und reconnect <!-- 2ec6f222-918a-5bb2-8494-4a9af7f8c0fb -->
- [ ] Regression der bestehenden hosted tests <!-- aa5647ea-4cb9-5d9d-8601-0c0fff17d84f -->
- [ ] Fixtures für 1v1/6v6 <!-- 17608a4b-86cf-59b3-9332-2b3058778e1d -->

**Abhängigkeiten:** ENG · P0 | NET-00 · NET-P01 · Packet-/Command-/Snapshot-Trace und Network-Metriken etablieren; NEM · P0 | NET-00 · NET-P01 · Historische 6v6-Baseline mit heutiger Revision wiederholen

Status: geplant; kein neuer Implementierungs-/Build-/Hardware-Nachweis. Quellcode-Audit 05./06.12.2026; Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Game 2abcee7e51987c221c7bb60c9b6f2874d54ce116. Consumer-Pin und Scope vor Umsetzung prüfen.

**SRV Consumer-Ergänzung · 06.12.2026:** SRV · Seeded NET Impairment Relay im Server Load Harness und multi-process Soak wiederverwenden.

**AUD-Integration (06.12.2026; offen):** Audio-Trace unter Packet Loss/Reorder/Jitter und verspäteten Snapshots als bestehende Relay-Regression ergänzen.
Kanonische Audio-Consumer: NEM · P0 | AUD-12 · AUD-P10f · Nemisis 6v6 Spatial-/Movement-Audio und Consumer-Abnahme durchführen (Task 253bc594-2acc-51eb-b523-fce66f95b81a). Bestehende fachliche Ownership und Status unverändert; dies ist keine zusätzliche harte Voraussetzung für frühere Teilabnahmen.

**Weitere Teilschritte**

- [ ] SRV · Seeded NET Impairment Relay im Server Load Harness und multi-process Soak wiederverwenden. <!-- 4f434dd1-726e-52a0-8fa3-91d6ad5434e5 -->
- [ ] AUD-Integration: Audio-Trace unter Packet Loss/Reorder/Jitter und verspäteten Snapshots als bestehende Relay-Regression ergänzen. <!-- a28bc69e-ef60-5d90-a6b6-1a5d73898a40 -->

`ef396702-cd33-55b0-bce2-217063f1aaa7` · `Nemisis` · `networking` · `NET-11` · `aaa-plan`
<!-- Nexus 0f5ef6fb-847b-5cbb-b23f-71443d0d26a7 | 2026-12-05T23:25:06.380Z | 2026-12-06T16:09:41.713Z -->

<a name="nem-ab36ad4a"></a>

## NEM · P0 | NET-12 · NET-P10d · Match/WAN/Fairness- und Langzeit-Abnahme durchführen

**Offen** · Priorität `high` · Stufe 25 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · NET-P10c · Transport-/Replication-/History-Contract Acceptance](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/NET.md#eng-4214c5aa) · [NEM · NET-P08c · Nemisis Match-Snapshots auf generische Replication migrieren](#nem-8c24caf5) · [NEM · Remote Position/Velocity/Rotation und Input Encoding evaluieren](#nem-4bfc8142) · [NEM · NET-P06b · Remote Root, Animation und Equipment auf eine Timeline bringen](#nem-1a21371b) · [NEM · Autoritative Gameplay Event IDs und Prediction-/Feedback-Dedup integrieren](#nem-281b54ec) · [NEM · NET-P04b · Serverseitig validierte Rewind-Time- und Fairness-Policy](#nem-240b4e32) · [NEM · NET-P09 · Gameplay-Hitbox-Rig/Gameplay-Pose als Match-Consumer integrieren](#nem-62c563a0) · [NEM · Historische kinematische und kritische World-Collider im Match nutzen](#nem-cfe5a12a) · [NEM · Simultaneous Gameplay Resolution als explizite Match-Regel definieren](#nem-3202f4a6) · [NEM · NET-P10a · Bestehenden UDP-Impairment-Relay für reproduzierbare Profile ausbauen](#nem-ef396702) · [STU · Historical Gameplay-Pose-/Collision-Overlay im Character/Diagnostics Workspace](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/NET.md#stu-ffeb98e5) · [NEM · Facility mit zwei echten Clients manuell abnehmen](BASE.md#nem-e09692a3) · [NEM · Movement Production Acceptance mit Input-, Camera-, Match- und Owner-Gates abnehmen](MOV.md#nem-9c8f3d71)

**Direkte Folgeaufgaben**  [NEM · SRV-P01c · Server Production Readiness, Capacity/Soak/Recovery und Owner-Gates abnehmen](SRV.md#nem-c9fdbf0f) · [NEM · ANM-P06e · Nemisis First-/Third-Person und 6v6 Animation Production Acceptance](ANM.md#nem-a0e561eb) · [NEM · GPL-P01e · Nemisis Gameplay Production Acceptance mit 1v1 und 6v6 abnehmen](GPL.md#nem-a0306746) · [NEM · AUD-P10f · Nemisis 6v6 Spatial-/Movement-Audio und Consumer-Abnahme durchführen](AUD.md#nem-253bc594)

**Bestand / Quellcode:** Historischer 22.11. Benchmark und hosted_match.py; reale WAN-/Owner-Abnahme offen. Bestehender Zwei-Client-Gate und 6v6-Entscheidung nicht ersetzen.

**Technische Umsetzung:** 1v1 zuerst, danach Helion/Dev Range 6v6 gemäß unterstützten Map-Regeln, mehrstündige Sessions, physische WAN-Geräte, Owner-Fairness. 60/120/128 getrennt, kein unbelegter Produktionsstatus.

**Abnahme:**

- [ ] Alle NET-T01–24 <!-- 33db846d-40c9-5530-870c-94c3a51f158b -->
- [ ] exakte Revision/Pins/Hardware/Map/Seed <!-- 62b8cd47-c5bb-5fbe-b07d-4d9fce462f59 -->
- [ ] P99 8 ms initiales 60-Hz-Ziel und tatsächliche Budgets <!-- 9cc504e1-da78-581c-a383-7ecdb14cea94 -->
- [ ] Verlust/Recovery und terminaler Konsens <!-- 75c42ac9-e07d-5fe1-9b84-28a74c2bb0ff -->
- [ ] Hitbox-Pose-/Physics-/MOV-/RND-Gates und Owner-Abnahme <!-- fd6474a8-bb49-5f16-b443-f678431d2bfb -->

**Abhängigkeiten:** ENG · P0 | NET-12 · NET-P10c · Transport-/Replication-/History-Contract Acceptance; NEM · P1 | NET-07 · NET-P08c · Nemisis Match-Snapshots auf generische Replication migrieren; NEM · P1 | NET-08 · Remote Position/Velocity/Rotation und Input Encoding evaluieren; NEM · P1 | NET-06 · NET-P06b · Remote Root, Animation und Equipment auf eine Timeline bringen; NEM · P1 | NET-05 · Autoritative Gameplay Event IDs und Prediction-/Feedback-Dedup integrieren; NEM · P0 | NET-09 · NET-P04b · Serverseitig validierte Rewind-Time- und Fairness-Policy; NEM · P1 | NET-10 · NET-P09 · Gameplay-Hitbox-Rig/Gameplay-Pose als Match-Consumer integrieren; NEM · P1 | NET-10 · Historische kinematische und kritische World-Collider im Match nutzen; NEM · P0 | NET-10 · Simultaneous Gameplay Resolution als explizite Match-Regel definieren; NEM · P0 | NET-11 · NET-P10a · Bestehenden UDP-Impairment-Relay für reproduzierbare Profile ausbauen; STU · P1 | NET-11 · Historical Gameplay-Pose-/Collision-Overlay im Character/Diagnostics Workspace; NEM · P0 | Facility mit zwei echten Clients manuell abnehmen; NEM · P0 | MOV-11 · Movement Production Acceptance mit Input-, Camera-, Match- und Owner-Gates abnehmen

Status: geplant; kein neuer Implementierungs-/Build-/Hardware-Nachweis. Quellcode-Audit 05./06.12.2026; Engine b1d639714f68d0d472e1cf8e9c56786522a390ef / Game 2abcee7e51987c221c7bb60c9b6f2874d54ce116. Consumer-Pin und Scope vor Umsetzung prüfen.

**SRV Consumer-Ergänzung · 06.12.2026:** SRV · Kanonische NET WAN/Fairness/Langzeit-Abnahme beibehalten; zusätzlich Release-Deployment, Recovery, Result Integrity, Capacity/Soak und SLO-Nachweise gemeinsam verlinken.

**AUD-Integration (06.12.2026; offen):** WAN-/Fairness-Abnahme um räumliche Audio-Relevanz, Stereo-/HRTF-Fallback und Event-Konsistenz ergänzen.
Kanonische Audio-Consumer: NEM · P0 | AUD-12 · AUD-P10f · Nemisis 6v6 Spatial-/Movement-Audio und Consumer-Abnahme durchführen (Task 253bc594-2acc-51eb-b523-fce66f95b81a). Bestehende fachliche Ownership und Status unverändert; dies ist keine zusätzliche harte Voraussetzung für frühere Teilabnahmen.

**Weitere Teilschritte**

- [ ] SRV · Kanonische NET WAN/Fairness/Langzeit-Abnahme beibehalten; zusätzlich Release-Deployment, Recovery, Result Integrity, Capacity/Soak und SLO-Nachweise gemeinsam verlinken. <!-- 5bed70ed-2212-5421-b1fc-26658f74e0cd -->
- [ ] AUD-Integration: WAN-/Fairness-Abnahme um räumliche Audio-Relevanz, Stereo-/HRTF-Fallback und Event-Konsistenz ergänzen. <!-- 110f6d23-0f84-575e-944a-eb84be940f0e -->

`ab36ad4a-fed8-5b47-a162-f740403f36f6` · `Nemisis` · `networking` · `NET-12` · `aaa-plan`
<!-- Nexus 9761c09d-0bd5-519a-a86a-58db375486fa | 2026-12-05T23:25:06.380Z | 2026-12-06T16:09:41.713Z -->
