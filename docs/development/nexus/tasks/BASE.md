# Nemisis · Bestand und erste Abnahmen

[Gemeinsame Integration](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/README.md) · [NovaCore Engine](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/README.md) · [Nemisis](../README.md) · [NovaCore Studio](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/README.md)

16 Aufgaben · [Reihenfolge](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/ORDER.md) · [NovaCore Engine](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/BASE.md) · [NovaCore Studio](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/BASE.md)

| Aufgabe | Nexus | Stufe | Direkte Voraussetzungen |
| --- | --- | ---: | ---: |
| [Nysa Studio-Referenz integrieren](#nem-5d7a98f3) | Done · Erledigt | 1 | 0 |
| [Mantle-Sweep & Slide→Sprint](#nem-fe2258f6) | Done · Erledigt | 1 | 0 |
| [Landebuffer, Kamera, Replays & Ledge-Kurs](#nem-faece435) | Done · Erledigt | 1 | 0 |
| [Slide-Momentum an Rampen](#nem-cfe5fff5) | Done · Erledigt | 1 | 0 |
| [Nysa-3, Surface-Playtest & Skybox-Pin](#nem-aecc3b1c) | Done · Erledigt | 1 | 0 |
| [Reproduzierbaren vollständigen Match-Test erstellen/prüfen](#nem-7893fa02) | P0 · Offen | 2 | 1 |
| [Facility mit zwei echten Clients manuell abnehmen](#nem-e09692a3) | P0 · Offen | 3 | 1 |
| [Movement-Lab: Mantle, Slide, Rampen und Kamera](#nem-f70610b7) | P1 · Offen | 2 | 1 |
| [Native Observer-Landung belegen](#nem-0e21a7a3) | Draft #129 · In Arbeit | 2 | 1 |
| [First-Person Wallrun-Kontakt prüfen](#nem-d018da23) | Draft #130 · In Arbeit | 2 | 1 |
| [Issue #6 auf verbleibende FP-Anforderungen triagieren](#nem-d4a591ad) | P1 · Offen | 1 | 0 |
| [FP26 und Weapon-Sockets im Spiel reviewen](#nem-c9666f3f) | P1 · Offen | 2 | 1 |
| [HUD & Match-Replikation vergleichen](#nem-bf5967c0) | P1 · Offen | 3 | 1 |
| [Nysa-3 Authoring-Roundtrip am Consumer prüfen](#nem-49af50ae) | P1 · Offen | 2 | 1 |
| [Match-Gate auf Nysa / Helion übertragen](#nem-78b178e8) | P2 · Offen | 4 | 2 |
| [6v6 und weitere Modi entscheiden](#nem-41c6f3f3) | P2 · Offen | 4 | 1 |

<a name="nem-5d7a98f3"></a>

## NEM · Done | Nysa Studio-Referenz integrieren

**Erledigt** · Priorität `high` · Stufe 1 · [01 · Nemisis · Devlog & Quellen](../reference/Verlauf.md)

**Voraussetzungen**  Keine eingetragen

Beleg [#98](https://github.com/YoungJibbit95/Nemisis/pull/98) gemergt; 17 Objekte, 4 Mesh-Instanzen/3 GLBs, 12 Collider als historischer Referenzlauf. Nicht erneut implementieren.

`5d7a98f3-a3e1-5881-8813-bd5ffc3f403c` · `Nemisis` · `nemisis` · `movement` · `integration`
<!-- Nexus a9aa4a24-b5a6-50cf-888d-66ba927107f7 | 2026-12-05T08:55:26.360Z | 2026-12-05T08:55:26.360Z -->

<a name="nem-fe2258f6"></a>

## NEM · Done | Mantle-Sweep & Slide→Sprint

**Erledigt** · Priorität `high` · Stufe 1 · [01 · Nemisis · Devlog & Quellen](../reference/Verlauf.md)

**Voraussetzungen**  Keine eingetragen

[#99](https://github.com/YoungJibbit95/Nemisis/pull/99) ist gemergt. Replays am aktuellen Consumer separat nachprüfen.

`fe2258f6-c20a-5b2c-ab8e-2a8aeb878568` · `Nemisis` · `nemisis` · `movement`
<!-- Nexus 239f78b7-59d1-5cf0-903c-61cbc8220416 | 2026-12-05T08:55:26.360Z | 2026-12-05T08:55:26.360Z -->

<a name="nem-faece435"></a>

## NEM · Done | Landebuffer, Kamera, Replays & Ledge-Kurs

**Erledigt** · Priorität `mid` · Stufe 1 · [01 · Nemisis · Devlog & Quellen](../reference/Verlauf.md)

**Voraussetzungen**  Keine eingetragen

[#118](https://github.com/YoungJibbit95/Nemisis/pull/118), [#121](https://github.com/YoungJibbit95/Nemisis/pull/121), [#122](https://github.com/YoungJibbit95/Nemisis/pull/122), [#123](https://github.com/YoungJibbit95/Nemisis/pull/123), [#127](https://github.com/YoungJibbit95/Nemisis/pull/127) gemergt; abgegrenzte Fixes und Replay-Basis, keine vollständige Movement-Abnahme.

`faece435-cbe4-5fcb-84c9-18097566e9ed` · `Nemisis` · `nemisis` · `movement`
<!-- Nexus 4998e79e-4cfa-5956-b251-5d1722d1ea00 | 2026-12-05T08:55:26.360Z | 2026-12-05T08:55:26.360Z -->

<a name="nem-cfe5fff5"></a>

## NEM · Done | Slide-Momentum an Rampen

**Erledigt** · Priorität `mid` · Stufe 1 · [01 · Nemisis · Devlog & Quellen](../reference/Verlauf.md)

**Voraussetzungen**  Keine eingetragen

[#131](https://github.com/YoungJibbit95/Nemisis/pull/131) gemergt; Support-Korrektur von Wandkontakt getrennt und Hanggravitation. Replay-Ergebnisse im Bugregister.

`cfe5fff5-d036-5289-9d4a-760e040a4fac` · `Nemisis` · `nemisis` · `movement`
<!-- Nexus 17ec9ed4-1838-5503-92d8-5315156e8a64 | 2026-12-05T08:55:26.360Z | 2026-12-05T08:55:26.360Z -->

<a name="nem-aecc3b1c"></a>

## NEM · Done | Nysa-3, Surface-Playtest & Skybox-Pin

**Erledigt** · Priorität `mid` · Stufe 1 · [01 · Nemisis · Devlog & Quellen](../reference/Verlauf.md)

**Voraussetzungen**  Keine eingetragen

[#134](https://github.com/YoungJibbit95/Nemisis/pull/134), [#135](https://github.com/YoungJibbit95/Nemisis/pull/135), [#136](https://github.com/YoungJibbit95/Nemisis/pull/136) gemergt; Game-/Studio-Pins 4957f2de.

`aecc3b1c-72be-516b-973b-2d46a65b5adb` · `Nemisis` · `nemisis` · `maps` · `integration`
<!-- Nexus 4f5b6531-a3fe-555e-9b06-cad783c9a45d | 2026-12-05T08:55:26.360Z | 2026-12-05T08:55:26.360Z -->

<a name="nem-7893fa02"></a>

## NEM · P0 | Reproduzierbaren vollständigen Match-Test erstellen/prüfen

**Offen** · Priorität `high` · Stufe 2 · [01 · Nemisis · QA, Playtests & Acceptance](../reference/Abnahme.md)

**Voraussetzungen**  [HQ · Revisionsregister vor Consumer-Test aktualisieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/INTEGRATION.md#hq-3d61414d)

<details><summary>11 direkte Folgeaufgaben</summary>

[NEM · Facility mit zwei echten Clients manuell abnehmen](#nem-e09692a3) · [NEM · HUD & Match-Replikation vergleichen](#nem-bf5967c0) · [NEM · Movement Production Acceptance mit Input-, Camera-, Match- und Owner-Gates abnehmen](MOV.md#nem-9c8f3d71) · [NEM · NET-P01 · Historische 6v6-Baseline mit heutiger Revision wiederholen](NET.md#nem-801e51af) · [NEM · SRV-P03a · HostedRound mechanisch in Runtime-, Match- und Transport-Verantwortungen schneiden](SRV.md#nem-d028d569) · [NEM · SRV-P01c · Server Production Readiness, Capacity/Soak/Recovery und Owner-Gates abnehmen](SRV.md#nem-c9fdbf0f) · [NEM · ANM-P06e · Nemisis First-/Third-Person und 6v6 Animation Production Acceptance](ANM.md#nem-a0e561eb) · [NEM · GPL-P01a · Gemeinsame Gameplay-Baseline für Training, Private Match und Host erfassen](GPL.md#nem-50be4ffe) · [NEM · GPL-P01e · Nemisis Gameplay Production Acceptance mit 1v1 und 6v6 abnehmen](GPL.md#nem-a0306746) · [NEM · CORE-P10g · Nemisis Core-Consumer, Replay- und 6v6-Parität abnehmen](CORE.md#nem-7f52d76a) · [NEM · STU-P09c · Mehrprozess-Playtest mit isolierten Profiles und echten Match-Identitäten bereitstellen](STU.md#nem-9e4fa61b)

</details>

Facility: zwei reale Clients, autoritativer Server; primary/sidearm, Schaden, Tod/Respawn, Match-Ende, HP/Ammo/Score/Timer konsistent. Vorhandene Tests inventarisieren, fehlende Lücken gezielt ergänzen.

Physics Deep Dive 05.12.2026 · Ergänzung:
PHY-09/11 · Match-Akzeptanz um kanonischen Collision-Hash, 60-Hz-Baseline, deterministische State-/Event-Traces und getrennte query-error/miss-Prüfung ergänzen. 120/128 Hz nur Benchmark-Kandidaten.

MOV-Integration (05.12.2026): MOV-11: autoritativer vollständiger Match-Test bleibt führend, ergänzt durch gemeinsame Movement Profile und Replay-/Input-/Camera-Abnahme.

NET-Integration (06.12.2026): NET-00/12: Bestehender führender vollständiger Match-Test; hosted_match.py und Match-Impairment-Relay inventarisieren. Historische 22.11.2026 Zahlen sind keine neue Abnahme.

**SRV Consumer-Ergänzung · 06.12.2026:** SRV · Hosted-Match-Regression auf Linux Release im unabhängigen Gameplay Package und Terminal-Result-/Lifecycle-Fixtures prüfen.

**GPL-Consumer-Vertrag (06.12.2026, geplant):** GPL-T01/T30: bestehende Match-Tests um gleiche Definition-/Policy-Profile, Item-/Effect-/Life-Invariants und eindeutige Result Events erweitern.

**STU-Integration · 07.12.2026:** Bestehenden Match-Test als gemeinsamen Studio PlaytestSession-Consumer nutzen: Build-/World-/Manifest-Handshake und isolierte Prozesse/Profiles.
Gemeinsame STU-Aufgabe: NEM · P1 · STU-11 · STU-P09c · Mehrprozess-Playtest mit isolierten Profiles und echten Match-Identitäten bereitstellen (native ID `9e4fa61b-3498-5364-b57c-13fa457e3f44`). Bestehender Fach-Scope und Status bleiben erhalten.

**Weitere Teilschritte**

- [ ] Host/2 Clients verbinden <!-- 1173ba21-6598-502d-a389-2a2a286324d3 -->
- [ ] Autoritative Schaden-/Respawn-Sequenz <!-- 16da9ba0-d3c0-5aea-9f8e-52927e2a4643 -->
- [ ] Konsistenz und Match-Ende testen <!-- 844ae5ad-9952-5f74-8b21-a9ad71817fe2 -->
- [ ] Logs am exakten Revisionspaar sichern <!-- affbc8af-9a42-5733-ae9e-637fd8d2c75a -->
- [ ] Match-Replay inklusive Physics-Kosten und identischer Collision Revision belegen <!-- feacac8d-2011-5cce-a8ad-91ea3f68ee3a -->
- [ ] Profile fingerprint, command sequence/replay und tatsächliche 6v6 Tick-/Movement-Stabilität dokumentieren <!-- 447d1f47-5025-5e94-9ec9-d6d69fbf05bc -->
- [ ] NET: Vollständigen Match-Konsens inkl. ACK/History/Epoch und tatsächlichen Sendeerfolg protokollieren <!-- b40d4c6d-8eae-532a-8f04-9307f219c35c -->
- [ ] SRV · Hosted-Match-Regression auf Linux Release im unabhängigen Gameplay Package und Terminal-Result-/Lifecycle-Fixtures prüfen. <!-- 6b084746-25b5-57cb-b7c7-345157206e80 -->
- [ ] GPL-T01/T30: bestehende Match-Tests um gleiche Definition-/Policy-Profile, Item-/Effect-/Life-Invariants und eindeutige Result Events erweitern. <!-- d0811199-3a36-5303-b736-3d63bf8a18f1 -->
- [ ] Bestehenden Match-Test als gemeinsamen Studio PlaytestSession-Consumer nutzen: Build-/World-/Manifest-Handshake und isolierte Prozesse/Profiles. <!-- 88d739b0-d987-5900-8a39-9bf9888e783a -->

`7893fa02-d20d-5d37-a605-960701b6ce44` · `Nemisis` · `nemisis` · `multiplayer` · `P0`
<!-- Nexus 7cf1e3a7-e45b-583a-8386-34bd79ea5931 | 2026-12-05T08:55:26.360Z | 2026-12-07T09:36:04.950Z -->

<a name="nem-e09692a3"></a>

## NEM · P0 | Facility mit zwei echten Clients manuell abnehmen

**Offen** · Priorität `high` · Stufe 3 · [01 · Nemisis · QA, Playtests & Acceptance](../reference/Abnahme.md)

**Voraussetzungen**  [NEM · Reproduzierbaren vollständigen Match-Test erstellen/prüfen](#nem-7893fa02)

**Direkte Folgeaufgaben**  [NEM · Match-Gate auf Nysa / Helion übertragen](#nem-78b178e8) · [NEM · 6v6 und weitere Modi entscheiden](#nem-41c6f3f3) · [NEM · NET-P10d · Match/WAN/Fairness- und Langzeit-Abnahme durchführen](NET.md#nem-ab36ad4a) · [ENG · SRV-P10a · Server Instance Inventory und Allocation Lifecycle entwerfen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-ac601b83) · [NEM · SRV-P10c · Regionale QoS- und Matchmaking-/Online-Service-Verträge spezifizieren](SRV.md#nem-740361ba) · [NEM · SRV-P01c · Server Production Readiness, Capacity/Soak/Recovery und Owner-Gates abnehmen](SRV.md#nem-c9fdbf0f) · [NEM · ANM-P06e · Nemisis First-/Third-Person und 6v6 Animation Production Acceptance](ANM.md#nem-a0e561eb) · [NEM · GPL-P08f · Objective- und Control-Verträge als späteren Research-Pilot evaluieren](GPL.md#nem-e0abd7ad) · [NEM · GPL-P01e · Nemisis Gameplay Production Acceptance mit 1v1 und 6v6 abnehmen](GPL.md#nem-a0306746)

Kompletter realer Durchlauf, nicht lokale Bots. Matchzustand auf beiden Clients vergleichen, Hit-/Audiofeedback, Respawn und Endscreen dokumentieren.

NET-Integration (06.12.2026): NET-12: Zwei echte Clients bleiben erster Owner-Gate, lokale headless 6v6-Benchmarks sind getrennte Evidenz.

**SRV Consumer-Ergänzung · 06.12.2026:** SRV · Zwei echte Clients auf getrenntem Dedicated Host; Owner bestätigt vollständigen Match inkl. Ready, Respawn, Endresult und sauberem Leave.

**GPL-Consumer-Vertrag (06.12.2026, geplant):** Manuelle 1v1-Abnahme bleibt Voraussetzung vor zusätzlichem Mode/Arsenal; Gameplay- und Presentation-Revisions belegen.

**STU-Integration · 07.12.2026:** Zwei echte Clients mit Studio Session-ID, getrennten Logs, tatsächlicher Server Readiness und kontrolliertem Exit/Detach belegen.
Gemeinsame STU-Aufgabe: NEM · P1 · STU-11 · STU-P09c · Mehrprozess-Playtest mit isolierten Profiles und echten Match-Identitäten bereitstellen (native ID `9e4fa61b-3498-5364-b57c-13fa457e3f44`). Bestehender Fach-Scope und Status bleiben erhalten.

**Weitere Teilschritte**

- [ ] Zwei reale Clients verbinden <!-- a25f3aab-e437-5269-8fec-e6f2bad7f03a -->
- [ ] Primary & Sidearm und bestätigte Treffer <!-- 04eab366-59ce-53a3-864c-6f68d1170b7e -->
- [ ] Respawn und Match-Ende <!-- 09245ec3-46da-55be-bb3d-2b6dcf2f34a2 -->
- [ ] HUD/Score/Timer vergleichen <!-- fee12619-fa10-5d70-9edd-be981f886f4a -->
- [ ] Ergebnis mit SHA und Belegen festhalten <!-- 644ebc8e-57f5-5f31-8506-904164289130 -->
- [ ] NET: Echte Input-/Playback-/Query-Timeline und HUD-Konsens bei vollständiger Facility-Runde prüfen <!-- d608997b-2f51-50da-917b-ea81ca8df954 -->
- [ ] SRV · Zwei echte Clients auf getrenntem Dedicated Host; Owner bestätigt vollständigen Match inkl. Ready, Respawn, Endresult und sauberem Leave. <!-- a6a1e38b-c2c0-5faa-b6aa-cb1beec39a73 -->
- [ ] Manuelle 1v1-Abnahme bleibt Voraussetzung vor zusätzlichem Mode/Arsenal; Gameplay- und Presentation-Revisions belegen. <!-- f13b0217-e133-5371-b345-89200271dea2 -->
- [ ] Zwei echte Clients mit Studio Session-ID, getrennten Logs, tatsächlicher Server Readiness und kontrolliertem Exit/Detach belegen. <!-- 956a695e-3a9e-52a1-96a1-5e0f500de031 -->

`e09692a3-4a35-5060-ad40-cad9e60bf7d9` · `Nemisis` · `nemisis` · `multiplayer` · `P0`
<!-- Nexus 98823be2-291a-5028-8f4b-12d46d7f3c76 | 2026-12-05T08:55:26.360Z | 2026-12-07T09:36:04.950Z -->

<a name="nem-f70610b7"></a>

## NEM · P1 | Movement-Lab: Mantle, Slide, Rampen und Kamera

**Offen** · Priorität `high` · Stufe 2 · [01 · Nemisis · QA, Playtests & Acceptance](../reference/Abnahme.md)

**Voraussetzungen**  [HQ · Revisionsregister vor Consumer-Test aktualisieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/INTEGRATION.md#hq-3d61414d)

**Direkte Folgeaufgaben**  [NEM · MOV-P01 · Movement-/Input-/Camera-Baseline mit echten Tick-Traces erfassen](MOV.md#nem-82340e6a)

Sechs 60-Hz-Replays und echte Dev-Range-Kante wiederholen: blockierter Ausstieg, Slide→Sprint, Landebuffer-Grenze, Rampen und Camera-Stop. 30/60/144 Render-Hz vergleichen; keine spekulative Tuningänderung.

Physics Deep Dive 05.12.2026 · Ergänzung:
PHY-04/05 · Baseline-Spielgefühl erhalten: 32-cm-Curb, Stance unter Decke/Slide-Ende, moving supports und Contact/Recovery-Traces zusätzlich dokumentieren. MOV-Tuning später separat; keine automatische Jolt-Umstellung.

MOV-Integration (05.12.2026): MOV-00/11: bestehenden Movement-Lab-Umfang als kanonische Route behalten; MOV-P01 ergänzt instrumentierte Baseline. Nicht durch zweites Lab ersetzen.

**STU-Integration · 07.12.2026:** Reproduzierbare Input/World/Profile-Fixtures über gemeinsamen Laboratory Runner statt Editor-spezifischem Motor verwenden.
Gemeinsame STU-Aufgabe: STU · P1 · STU-10 · STU-P09b · Gemeinsamen Laboratory Fixture Runner und Trace-Navigation integrieren (native ID `a2d46810-22c7-5f40-8aeb-f2b4a96dc373`). Bestehender Fach-Scope und Status bleiben erhalten.

**Weitere Teilschritte**

- [ ] 6 Motor-Routen / Trace speichern <!-- 99e993fe-f6e4-547a-a404-f0c75169810c -->
- [ ] Blockierten Mantle testen <!-- 61d3c0f0-c35f-5aaa-bdfe-5b0c79fc2f0c -->
- [ ] Slide/Jump/Landing / Rampen vergleichen <!-- 72803856-e7c5-51db-b125-ac45634c4a50 -->
- [ ] Kamera-Drift und UI kontrollieren <!-- 523103ae-3b0f-52c0-ba00-01f2abe2512b -->
- [ ] Neue Controller-Kandidaten anhand gleicher Movement-Replays und confirmed collision/stance/support vergleichen <!-- 15e4ed3f-6965-5cf9-b41b-c35e89e94a54 -->
- [ ] Zusätzliche MOV-T01–10 Replays für Speed Cap, Dash-Phase, HoloStep, Ground-Timer und oblique contacts mit realer Route verknüpfen <!-- 20aefe3c-cb4a-5927-9a37-2ced71ccd0cf -->
- [ ] Profile hash, Engine-/Game-Revision und gewünschte/bestätigte Velocity in jedem Trace sichern <!-- b5a7c092-b5df-5533-b23a-a979080b72ca -->
- [ ] Reproduzierbare Input/World/Profile-Fixtures über gemeinsamen Laboratory Runner statt Editor-spezifischem Motor verwenden. <!-- 58e95fad-e9eb-5912-ae4f-eafd71688d6c -->

`f70610b7-9110-56f8-a6fa-aaffd5e7df02` · `Nemisis` · `nemisis` · `movement` · `regression`
<!-- Nexus 577bfabe-b5c5-56ea-85f2-1beb3ac4d63e | 2026-12-05T08:55:26.360Z | 2026-12-07T09:36:04.950Z -->

<a name="nem-0e21a7a3"></a>

## NEM · Draft #129 | Native Observer-Landung belegen

**In Arbeit** · Priorität `high` · Stufe 2 · [01 · Nemisis · Bugs & Regressionen](../reference/Befunde.md)

**Voraussetzungen**  [HQ · Revisionsregister vor Consumer-Test aktualisieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/INTEGRATION.md#hq-3d61414d)

[#129](https://github.com/YoungJibbit95/Nemisis/pull/129) ist offen/draft. Offline Pose-Messwerte vorhanden, bisheriger echter 2-Client-Run zeigte keine Landing-Transition. Remote A1 gezielt airborne→grounded bringen, Pose, Waffe und Telemetrie aufnehmen, dann Review.

**ANM Consumer-Ergänzung · 06.12.2026:** ANM: tatsächliche Observer-Landing Pose mit Root-/Clip-/Action-/Life-Zeit, authored foot contact und finaler Mesh-/Equipment-Revision aufnehmen; ursprünglichen Draft-Status nicht verändern.

**Weitere Teilschritte**

- [ ] Echten remote Landing-Übergang erzeugen <!-- 59dd8531-1067-56f0-b22f-d657dd76be52 -->
- [ ] Beide Client-Ansichten und Pose-Trace speichern <!-- ec44e3e1-6679-56c9-867c-5d8849f6b5e4 -->
- [ ] Review gegen Clip/Offline-Belege <!-- 8d4c31a4-6617-5bab-84fb-ae11ff86584f -->
- [ ] ANM: tatsächliche Observer-Landing Pose mit Root-/Clip-/Action-/Life-Zeit, authored foot contact und finaler Mesh-/Equipment-Revision aufnehmen; ursprünglichen Draft-Status nicht verändern. <!-- 3984039b-80e1-55ab-8fd8-05bf3ef3649b -->

`0e21a7a3-de69-5743-9c8b-6a4ebc011739` · `Nemisis` · `nemisis` · `animation` · `draft` · `P0`
<!-- Nexus bd8ac804-2edf-5189-83e1-f60263261107 | 2026-12-05T08:55:26.360Z | 2026-12-06T07:47:03.744Z -->

<a name="nem-d018da23"></a>

## NEM · Draft #130 | First-Person Wallrun-Kontakt prüfen

**In Arbeit** · Priorität `mid` · Stufe 2 · [01 · Nemisis · Bugs & Regressionen](../reference/Befunde.md)

**Voraussetzungen**  [HQ · Revisionsregister vor Consumer-Test aktualisieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/INTEGRATION.md#hq-3d61414d)

[#130](https://github.com/YoungJibbit95/Nemisis/pull/130) ist offen/draft. Native Aufnahme Ein-/Austritt und Unterbrechung an erreichbarer linker Wand; rechte Hand hält Weapon-Grip, keine ungewollte Kameraänderung. Erst nach echter Gameplay-Evidenz reviewen.

**ANM Consumer-Ergänzung · 06.12.2026:** ANM: First-Person Wallrun-Kontakt anhand authored Rig Profile, Hand residual mm/deg und confirmed MOV wall state/abort prüfen; kein neuer unabhängig simulierender Controller.

**Weitere Teilschritte**

- [ ] Wallrun-Einstieg aufzeichnen <!-- ccd22388-ab03-56c7-bf6d-e53851e089fd -->
- [ ] Unterbrechung und Exit aufzeichnen <!-- 8a10d693-25c5-5d08-b6ad-3dfc1fc60cf2 -->
- [ ] Kontakt/Grip/Camera-Trace vergleichen <!-- 45b15c14-fa49-51fb-86eb-859ebc42ec04 -->
- [ ] ANM: First-Person Wallrun-Kontakt anhand authored Rig Profile, Hand residual mm/deg und confirmed MOV wall state/abort prüfen; kein neuer unabhängig simulierender Controller. <!-- 5173448e-f4f0-5e71-8faf-b2f14d8ccdf0 -->

`d018da23-a048-518a-8c15-a391ddbe247a` · `Nemisis` · `nemisis` · `first-person` · `draft`
<!-- Nexus 948c828f-476f-5067-aa51-edc2a3058b23 | 2026-12-05T08:55:26.360Z | 2026-12-06T07:47:03.744Z -->

<a name="nem-d4a591ad"></a>

## NEM · P1 | Issue #6 auf verbleibende FP-Anforderungen triagieren

**Offen** · Priorität `high` · Stufe 1 · [01 · Nemisis · Bugs & Regressionen](../reference/Befunde.md)

**Voraussetzungen**  Keine eingetragen

**Direkte Folgeaufgaben**  [NEM · FP26 und Weapon-Sockets im Spiel reviewen](#nem-c9666f3f)

[Issue #6](https://github.com/YoungJibbit95/Nemisis/issues/6) ist offen. Bereits implementierte Sockets/Kamera/Feedback-Pakete nicht doppelt planen. Verbleibende rifle/SMG/sidearm-Pose, Muzzle/Ejection, ADS, Reload, HUD und Vulkan-Gates in kleine Slices teilen.

**ANM Consumer-Ergänzung · 06.12.2026:** ANM: Issue-#6-Triage um explizite Clip-Coverage, RigDefinition, Pose-Transaction und gemeinsames Grip-/Action-Profile ergänzen; vorhandene FP-Pakete nicht duplizieren.

**Weitere Teilschritte**

- [ ] Ist-Stand gegen Issue-Body prüfen <!-- 90f7555c-838b-5e1d-89da-1d7c2fa419ad -->
- [ ] Offene Waffensockets und Rigs benennen <!-- 1b0f742b-f61c-577d-877f-28d0f36df00e -->
- [ ] Restanforderungen mit Acceptance versehen <!-- 491300c5-6128-5013-89b3-017cbd83058d -->
- [ ] ANM: Issue-#6-Triage um explizite Clip-Coverage, RigDefinition, Pose-Transaction und gemeinsames Grip-/Action-Profile ergänzen; vorhandene FP-Pakete nicht duplizieren. <!-- 88022236-5b82-5684-8d98-3b946be7f241 -->

`d4a591ad-fced-5ab6-ba9d-4ee4d55e8d82` · `Nemisis` · `nemisis` · `first-person` · `triage`
<!-- Nexus 0d650c1e-87cb-5c2c-bc74-38b8c6e67050 | 2026-12-05T08:55:26.360Z | 2026-12-06T07:47:03.744Z -->

<a name="nem-c9666f3f"></a>

## NEM · P1 | FP26 und Weapon-Sockets im Spiel reviewen

**Offen** · Priorität `mid` · Stufe 2 · [01 · Nemisis · QA, Playtests & Acceptance](../reference/Abnahme.md)

**Voraussetzungen**  [NEM · Issue #6 auf verbleibende FP-Anforderungen triagieren](#nem-d4a591ad)

**Direkte Folgeaufgaben**  [ENG · First-/Third-Person Rendering und Skinning-Presentation optimieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/RND.md#eng-f7ba1998) · [NEM · ANM-P07b · Nemisis Equipment-Presentation auf gemeinsame Grip-/Socket-Verträge umstellen](ANM.md#nem-001124b9)

A1/Project-M4 sowie jeweils relevante weitere Waffen: Hip/ADS/Sprint/Reload, tatsächlicher Handkontakt und HUD. FP26-Belege als Baseline, nicht alle Waffen als abgenommen markieren.

**ANM Consumer-Ergänzung · 06.12.2026:** ANM: pro unterstütztem virtuellen Item tatsächlichen finalen Hand-/Mount-/Eye-/Equipment-PoseRevision- und Contact-Gate mit authored Source Hash prüfen.

**STU-Integration · 07.12.2026:** FP/Rig- und Grip-Profile mit tatsächlicher Studio Preview PoseRevision, Camera/Eye Frame und Nemisis Consumer vergleichen.
Gemeinsame STU-Aufgabe: STU · P1 · STU-07 · STU-P06b · First-/Third-Person Preview-Perspektiven auf gemeinsamen Rig- und Camera-Vertrag anbinden (native ID `46c2d39c-6286-5746-af4a-8eb23f75cbc0`). Bestehender Fach-Scope und Status bleiben erhalten.

**Weitere Teilschritte**

- [ ] ANM: pro unterstütztem virtuellen Item tatsächlichen finalen Hand-/Mount-/Eye-/Equipment-PoseRevision- und Contact-Gate mit authored Source Hash prüfen. <!-- dee8f303-0cb8-5512-8cf5-c8c0399f24b0 -->
- [ ] FP/Rig- und Grip-Profile mit tatsächlicher Studio Preview PoseRevision, Camera/Eye Frame und Nemisis Consumer vergleichen. <!-- ddb87d49-2478-57d2-8750-0a5119c9a326 -->

`c9666f3f-2f86-5496-81e2-0bb7e22d0331` · `Nemisis` · `nemisis` · `first-person` · `assets`
<!-- Nexus b7631ae6-867f-50c9-a5e7-7d00f1744b6b | 2026-12-05T08:55:26.360Z | 2026-12-07T09:36:04.950Z -->

<a name="nem-bf5967c0"></a>

## NEM · P1 | HUD & Match-Replikation vergleichen

**Offen** · Priorität `mid` · Stufe 3 · [01 · Nemisis · QA, Playtests & Acceptance](../reference/Abnahme.md)

**Voraussetzungen**  [NEM · Reproduzierbaren vollständigen Match-Test erstellen/prüfen](#nem-7893fa02)

**Direkte Folgeaufgaben**  [NEM · GPL-P07d · Gemeinsame Equipment View Models für Menü, HUD und Presentation bereitstellen](GPL.md#nem-a793ab41) · [NEM · STU-P08d · Einen realen Nemisis-Screen über vorhandenen RmlUi-Consumer migrieren](STU.md#nem-e9266f5d)

Im echten Match Gesundheit, Munition, Score, Timer, Ergebnis, Hit-/Audiofeedback mit Serverzustand auf beiden Clients vergleichen. Neue Abweichung im Bugregister dokumentieren.

NET-Integration (06.12.2026): NET-05/07: Counter-basierte Rückmeldung zu Event IDs und Full/Delta-Parität abgleichen; kein neues HUD-System.

**GPL-Consumer-Vertrag (06.12.2026, geplant):** HUD-/Match-Compare um autoritative Effective Definition, configured/effective/simulated Werte und Predicted/Confirmed View Model ergänzen.

**STU-Integration · 07.12.2026:** RmlUi Gallery ist nicht reguläres HUD; eine reale UI-Action/Settings- und Match-Binding-Regression mit gemeinsamer UI Geometry API belegen.
Gemeinsame STU-Aufgabe: NEM · P1 · STU-09 · STU-P08d · Einen realen Nemisis-Screen über vorhandenen RmlUi-Consumer migrieren (native ID `e9266f5d-ed1c-5df3-b79d-406d7c8873c5`). Bestehender Fach-Scope und Status bleiben erhalten.

**Weitere Teilschritte**

- [ ] NET: Mehrere bestätigte Events zwischen Snapshots und deduplizierte Rückmeldung prüfen <!-- 5674a7a9-39f3-5007-b791-e92dd41d5e9b -->
- [ ] HUD-/Match-Compare um autoritative Effective Definition, configured/effective/simulated Werte und Predicted/Confirmed View Model ergänzen. <!-- d00b80e0-e026-5fec-8eb2-4541d9c8f4a5 -->
- [ ] RmlUi Gallery ist nicht reguläres HUD; eine reale UI-Action/Settings- und Match-Binding-Regression mit gemeinsamer UI Geometry API belegen. <!-- eb232415-c5cc-544a-8ebc-19745a43c22b -->

`bf5967c0-0e32-5342-98ff-4f12a11d1cb6` · `Nemisis` · `nemisis` · `ui` · `multiplayer`
<!-- Nexus d5c88ba5-504f-5b5c-86a9-6a4fd12410c0 | 2026-12-05T08:55:26.360Z | 2026-12-07T09:36:04.950Z -->

<a name="nem-49af50ae"></a>

## NEM · P1 | Nysa-3 Authoring-Roundtrip am Consumer prüfen

**Offen** · Priorität `mid` · Stufe 2 · [01 · Nemisis · QA, Playtests & Acceptance](../reference/Abnahme.md)

**Voraussetzungen**  [HQ · Revisionsregister vor Consumer-Test aktualisieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/INTEGRATION.md#hq-3d61414d)

**Direkte Folgeaufgaben**  [NEM · Match-Gate auf Nysa / Helion übertragen](#nem-78b178e8) · [NEM · Nemisis-Render-Consumer schrittweise auf Engine-Verträge umstellen](RND.md#nem-c7c82d17) · [NEM · AST-P06 · Game-Asset-Loading an gemeinsame Engine-Verträge migrieren](AST.md#nem-04d2ce63) · [NEM · Authored Collision Proxy Roundtrip und gemeinsamen Facility-Motor integrieren](PHY.md#nem-2383a676) · [NEM · WLD-P04g · Frontier Yard als modularen Prefab-/Material-Consumer pilotieren](WLD.md#nem-5d5a8248) · [NEM · WLD-P06f · Nysa als komplexen World-Cell-/Terrain-/Render-Pilot migrieren](WLD.md#nem-10b73d3e) · [STU · WLD-P10a · Abgestufte World Validation und Preview Snapshot Playtest bereitstellen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/WLD.md#stu-1bc03887) · [NEM · WLD-P10b · Nemisis World- und 6v6-Consumer-Acceptance abnehmen](WLD.md#nem-8903ddff)

Gespeicherte Map aus Studio im Spiel laden: Instanzen, Collider, Materialien, Texturen, Startverhalten und mapbezogene Fehler. Aktuelle Objektzahlen messen statt alte Nysa-Zahlen übernehmen.

Asset Deep Dive 05.12.2026 · Ergänzung:
AST-09 · Bei späterer Asset-Migration denselben Nysa-3-Roundtrip als Regression verwenden. Materialoverride, geteilte Geometry und unabhängige Collision prüfen.

Physics Deep Dive 05.12.2026 · Ergänzung:
PHY-10 · Bestehenden Nysa-Roundtrip um explizite Shape/Proxy IDs, rotations/scale, no-collision Deko, Spawn und wall/opening Query-Gates ergänzen. #128/Migration weiterhin separat am exakt gepaarten Consumer.

World Deep Dive 06.12.2026 · Ergänzung (WLD, offen):
Nysa no-edit bytes, 414 projected objects, stable Record-ID/Promotion und tatsächlichen local/multiplayer Validation Report im selben Roundtrip prüfen; WLD-T05/T16/T17/T34.

**STU-Integration · 07.12.2026:** Nysa Working Copy über gemeinsame Document Transaction und versionierten Playtest öffnen; kanonische .map und Cook Sources erhalten.
Gemeinsame STU-Aufgabe: STU · P1 · STU-06 · STU-P05a · Gemeinsamen World-/Content-Authoring-Workflow als integrierten Slice abnehmen (native ID `927c54c5-1aa8-52dc-a8d8-b4da116d419f`). Bestehender Fach-Scope und Status bleiben erhalten.

**Weitere Teilschritte**

- [ ] Studio-Export und Game-Physics prüfen: explizite Proxies, Deko ohne Collider, Spawn-/Öffnungs-Clearance <!-- 809e8b83-2233-5f31-a754-0cfc196c83ce -->
- [ ] Nysa no-edit bytes, 414 projected objects, stable Record-ID/Promotion und tatsächlichen local/multiplayer Validation Report im selben Roundtrip prüfen; WLD-T05/T16/T17/T34. <!-- 666a8f63-1cbe-58c5-a75f-86102792488d -->
- [ ] Nysa Working Copy über gemeinsame Document Transaction und versionierten Playtest öffnen; kanonische .map und Cook Sources erhalten. <!-- 1968e8ee-029d-534f-ba3b-ec0cee8df757 -->

`49af50ae-e50e-529e-83ea-b96a663edc7d` · `Nemisis` · `nemisis` · `maps` · `integration`
<!-- Nexus 13bfe88a-74c5-5365-a202-d5d6adb4dbe3 | 2026-12-05T08:55:26.360Z | 2026-12-07T09:36:04.950Z -->

<a name="nem-78b178e8"></a>

## NEM · P2 | Match-Gate auf Nysa / Helion übertragen

**Offen** · Priorität `mid` · Stufe 4 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [NEM · Facility mit zwei echten Clients manuell abnehmen](#nem-e09692a3) · [NEM · Nysa-3 Authoring-Roundtrip am Consumer prüfen](#nem-49af50ae)

**Direkte Folgeaufgaben**  [NEM · WLD-P09f · Helion als zweiten World-Package- und Multiplayer-Consumer prüfen](WLD.md#nem-d1565fe4) · [NEM · WLD-P10b · Nemisis World- und 6v6-Consumer-Acceptance abnehmen](WLD.md#nem-8903ddff)

Nach Facility-Abnahme dasselbe Match in Nysa und Helion wiederholen, mapspezifische Bugs separat protokollieren. Helion Performance-Ziel 165 FPS/1080p ist keine Ist-Aussage.

NET-Integration (06.12.2026): NET-12: Map-specific Ready/Fingerprint und Collision-Query-Parität, reale Roster-Grenzen prüfen.

World Deep Dive 06.12.2026 · Ergänzung (WLD, offen):
WLD Gameplay-/Visual-Package und canonical spawn/collision manifest für Nysa/Helion prüfen, 2-player Gate vor 6v6; WLD-T33/T35.

**Weitere Teilschritte**

- [ ] NET: Nysa/Helion getrennt mit erlaubten Rostergrößen testen <!-- 96a9eac8-4316-5240-a576-560ed798fea7 -->
- [ ] WLD Gameplay-/Visual-Package und canonical spawn/collision manifest für Nysa/Helion prüfen, 2-player Gate vor 6v6; WLD-T33/T35. <!-- 36f66caf-699d-5c22-a117-e36f20c4a3e6 -->

`78b178e8-8c45-5577-8424-222bfded863e` · `Nemisis` · `nemisis` · `maps` · `multiplayer`
<!-- Nexus b17161fd-848f-5a87-9a48-003dd4f94921 | 2026-12-05T08:55:26.360Z | 2026-12-06T13:18:24.828Z -->

<a name="nem-41c6f3f3"></a>

## NEM · P2 | 6v6 und weitere Modi entscheiden

**Offen** · Priorität `low` · Stufe 4 · [01 · Nemisis · Ideenparkplatz & Game Design](../reference/Ideen.md)

**Voraussetzungen**  [NEM · Facility mit zwei echten Clients manuell abnehmen](#nem-e09692a3)

**Direkte Folgeaufgaben**  [ENG · SRV-P10a · Server Instance Inventory und Allocation Lifecycle entwerfen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-ac601b83) · [NEM · SRV-P10c · Regionale QoS- und Matchmaking-/Online-Service-Verträge spezifizieren](SRV.md#nem-740361ba) · [NEM · SRV-P01c · Server Production Readiness, Capacity/Soak/Recovery und Owner-Gates abnehmen](SRV.md#nem-c9fdbf0f) · [NEM · GPL-P08f · Objective- und Control-Verträge als späteren Research-Pilot evaluieren](GPL.md#nem-e0abd7ad)

Erst nach vollständig belegter Zweispieler-Vertikalscheibe 6v6, Accounts, Progression, Matchmaking und zusätzliche Modi bewerten. Dies ist ein Entscheidungs-/Research-Task, keine Implementierungsfreigabe.

NET-Integration (06.12.2026): NET-00/12: Helion/Dev Range 6v6 technisch vorgesehen; Nysa im aktuellen Lore-Vertrag enger. Historischer 12-Probe-Test ist kein Owner-Freigabenachweis.

**SRV Consumer-Ergänzung · 06.12.2026:** SRV · 6v6 und weitere Modi erst nach bestehendem 1v1-Gate entscheiden; tatsächliche Helion/Nysa/Dev-Range-Roster und Kapazitäts-/WAN-Nachweise berücksichtigen.

**GPL-Consumer-Vertrag (06.12.2026, geplant):** Control, zusätzliche Ressourcen und Modes nur nach bestehendem Match-Gate und Owner-Entscheidung evaluieren.

**Weitere Teilschritte**

- [ ] NET: 60-/120-/128-Hz-Evaluation und WAN-Gates vor weiterem Ausbau entscheiden <!-- 39ed5eb8-cb32-5b35-bd76-36848120086f -->
- [ ] SRV · 6v6 und weitere Modi erst nach bestehendem 1v1-Gate entscheiden; tatsächliche Helion/Nysa/Dev-Range-Roster und Kapazitäts-/WAN-Nachweise berücksichtigen. <!-- a2eb21f0-b152-5e77-99e6-f9897be6ed3c -->
- [ ] Control, zusätzliche Ressourcen und Modes nur nach bestehendem Match-Gate und Owner-Entscheidung evaluieren. <!-- ca5b7782-81e7-5df9-b6f8-45c111ca1f7f -->

`41c6f3f3-c485-5a41-ae05-64a68e979b68` · `Nemisis` · `nemisis` · `ideas` · `decision`
<!-- Nexus 22f5ca35-4016-5678-b9cb-2731d4d90996 | 2026-12-05T08:55:26.360Z | 2026-12-06T10:18:02.646Z -->
