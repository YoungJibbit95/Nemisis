# Nemisis · Physik und Kollision

[Gemeinsame Integration](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/README.md) · [NovaCore Engine](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/README.md) · [Nemisis](../README.md) · [NovaCore Studio](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/README.md)

3 Aufgaben · [Reihenfolge](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/ORDER.md) · [NovaCore Engine](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md) · [NovaCore Studio](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/PHY.md)

| Aufgabe | Nexus | Stufe | Direkte Voraussetzungen |
| --- | --- | ---: | ---: |
| [PHY-01 · PHY-P02a · dt und Support-Informationen durch Facility/Greybox reichen](#nem-5cb2cd1d) | P0 · Offen | 4 | 3 |
| [PHY-09 · PHY-P03 Consumer · Range/Match auf gemeinsame World Queries migrieren](#nem-f82fb27b) | P0 · Offen | 12 | 3 |
| [PHY-10 · Authored Collision Proxy Roundtrip und gemeinsamen Facility-Motor integrieren](#nem-2383a676) | P0 · Offen | 17 | 6 |

<a name="nem-5cb2cd1d"></a>

## NEM · P0 | PHY-01 · PHY-P02a · dt und Support-Informationen durch Facility/Greybox reichen

**Offen** · Priorität `high` · Stufe 4 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · KCC/Jolt/Sandbox-Regression prüfen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/BASE.md#eng-bfb8e6c0) · [HQ · Revisionsregister vor Consumer-Test aktualisieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/INTEGRATION.md#hq-3d61414d) · [ENG · PHY-P01b · Collision-Toleranzen, TOI und begrenzte Recovery validieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-fac0bbd3)

**Direkte Folgeaufgaben**  [ENG · Relative Sweeps auch bei stationären Charakteren absichern](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-406004c8) · [ENG · Moving-/Rotating-Support mit Start-/Target-Pose und lokalen Anchors](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-e4f9a8ba) · [NEM · Ground-/Air-Timer und Landing-Buffer aus bestätigtem Support ableiten](MOV.md#nem-33838504)

Bestand / Quellcode: game/include/nemisis/dev/GreyboxCollision.hpp, game/src/dev/GreyboxCollision.cpp:173–205, game/src/movement/FacilityMotor.cpp. CharacterSweepQuery::deltaSeconds bleibt im Game-Adapter 0; Greybox-Resultate verlieren Ground-/Support-Velocity.

Technische Umsetzung: Expliziten Tick/dt sowie Support-ID, Kontaktpunkt, Normalen und Oberflächengeschwindigkeit durch Query-/Result-Adapter führen. Start-/End-Pose-Semantik mit PHY-05 abstimmen. Statische Legacy-Pfade und Game-Policy erhalten. Kein doppeltes Advance; bei vorhergesagten und autoritativen States gleiche Semantik.

Abnahme:

- [ ] Engine und Nemisis mit festem dt an beweglicher Wand vergleichen <!-- 00a19c2c-f3b9-5539-80bd-6830c09136f7 -->
- [ ] Stationären Charakter und bewegten Support im 60-Hz-Replay prüfen <!-- 2684b9f6-a1cd-59e8-afc4-4839e602c249 -->
- [ ] Support-Informationen bis zu Game-Motor/Prediction erhalten <!-- cdb8093d-6815-5512-bc75-7d53842a309c -->
- [ ] Kein doppelter Plattformversatz oder neuer Legacy-Momentumverlust <!-- b1d9481a-8c06-5f7d-9c9e-0735d70c73b6 -->
- [ ] Gemeinsames FacilityMotor-Replay und MatchArena-Consumer am exakten Pin <!-- d33cbe4f-d4cf-5ee9-af31-3fd8095c30c0 -->

Abhängigkeiten: ENG · P1 | KCC/Jolt/Sandbox-Regression prüfen; HQ · P0 | Revisionsregister vor Consumer-Test aktualisieren; PHY-01 / PHY-P01b · Collision-Toleranzen, TOI und begrenzte Recovery validieren

Planung 05.12.2026 · Quellcode-Audit, keine neue Implementierung oder Abnahme. Engine/Game-Pin und Scope vor Umsetzung prüfen; keine Änderung von autoritativen Spielregeln ohne Consumer-/Owner-Gate.

MOV-Integration (05.12.2026): MOV-01/04: Facility-Adapter reicht dt, tatsächlichen Support State, Support Velocity und Revision an MOV weiter; Coyote/Landing-Timer erst nach bestätigtem Kontakt.

**Weitere Teilschritte**

- [ ] MOV-T03/T04/T08 in gemeinsamen Adapter-Fixtures berücksichtigen <!-- d73cc553-6add-59e6-a06e-b5450bdc3887 -->

`5cb2cd1d-20cd-5c22-a240-72a8ace04409` · `Nemisis` · `physics` · `PHY-01` · `aaa-plan`
<!-- Nexus d6f893e3-067f-5a07-85c1-edfb676566ff | 2026-12-05T17:35:04.126Z | 2026-12-05T18:16:44.732Z -->

<a name="nem-f82fb27b"></a>

## NEM · P0 | PHY-09 · PHY-P03 Consumer · Range/Match auf gemeinsame World Queries migrieren

**Offen** · Priorität `high` · Stufe 12 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · PHY-P03 · Kanonische statische Query-Geometrie für Movement und virtuelle Trefferprüfungen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-52135e30) · [ENG · Collision Channels und symmetrische Pair-/Query-Filter vereinheitlichen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-60dca437) · [HQ · Revisionsregister vor Consumer-Test aktualisieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/INTEGRATION.md#hq-3d61414d)

**Direkte Folgeaufgaben**  [NEM · Authored Collision Proxy Roundtrip und gemeinsamen Facility-Motor integrieren](#nem-2383a676) · [NEM · NET-P09 · Gameplay-Hitbox-Rig/Gameplay-Pose als Match-Consumer integrieren](NET.md#nem-62c563a0) · [NEM · Historische kinematische und kritische World-Collider im Match nutzen](NET.md#nem-cfe5a12a) · [NEM · Simultaneous Gameplay Resolution als explizite Match-Regel definieren](NET.md#nem-3202f4a6) · [NEM · GPL-P05d · Training- und Match-Health über gemeinsame Effect-Commit-Verträge führen](GPL.md#nem-b0c0c598)

Bestand / Quellcode: MatchRules.cpp::resolveShot, DevTargetRange.cpp::traceDevRangeShot, PrivateMatch.cpp, GreyboxCollision. Aktuell static AABB Occlusion vs Ramp-/Box-KCC; Match 60 Hz, 12 Rewind-Ticks.

Technische Umsetzung: Gemeinsamen statischen Query-Vertrag aus PHY-P03 konsumieren; zunächst dual trace in QA, keine stillen Änderungen von Hit-/Miss-Semantik. Range, Bot-Sichtprüfung und Match-Consumer konsistent auf kanonische Collision Revision. Historische dynamische Query später über PHY-09, Gameplay- und Zeit-/Netzwerkpolitik in NET separat.

Abnahme:

- [ ] Rampen-/OBB-/Öffnungs-Fixtures: Legacy vs kanonisches Query-Ergebnis dokumentieren <!-- c6fa100a-7008-568a-be1f-389346f30cb0 -->
- [ ] Gültiger Query-Fehler nicht als freie Sicht/Miss behandeln <!-- e3ec0387-6d69-5b12-9ddf-3699001a3c9f -->
- [ ] FacilityMatch und PrivateMatch verwenden denselben statischen Collision-Stand <!-- f681904f-0dea-52ed-8b28-8bed1b1c42bd -->
- [ ] 2 reale Clients und 6v6 Replay/Range Tests am exakten Pin <!-- 0ddfae00-c7a5-5fe3-9332-a96b8a0c17a9 -->
- [ ] Keine Änderung der Match-Regeln oder Rewind-Fenster ohne NET-/Owner-Gate <!-- fdaa23d4-ebbe-5f13-86b1-5d7952af4566 -->

Abhängigkeiten: PHY-03 / PHY-P03 · Kanonische statische Query-Geometrie für Movement und virtuelle Trefferprüfungen; PHY-07 / Collision Channels und symmetrische Pair-/Query-Filter vereinheitlichen; HQ · P0 | Revisionsregister vor Consumer-Test aktualisieren

Planung 05.12.2026 · Quellcode-Audit, keine neue Implementierung oder Abnahme. Engine/Game-Pin und Scope vor Umsetzung prüfen; keine Änderung von autoritativen Spielregeln ohne Consumer-/Owner-Gate.

NET-Integration (06.12.2026): NET-P03: Bestehender PHY-P03 Consumer ist führend; MatchRules/DevTargetRange auf gemeinsamen Query-Vertrag migrieren.

**GPL-Consumer-Vertrag (06.12.2026, geplant):** Range/Match gemeinsame Query-Geometrie für GPL Effect Context nutzen; keine zweite Damage Query Library.

**Weitere Teilschritte**

- [ ] NET: Historische Query-Fehler, Life/Epoch und bewusst unterschiedliche Proxy-Klassen im Match-Test abgrenzen <!-- 7921b587-2d56-5bf2-9652-7878b01a822d -->
- [ ] Range/Match gemeinsame Query-Geometrie für GPL Effect Context nutzen; keine zweite Damage Query Library. <!-- fe17e1f6-9883-51ab-a97b-2ee14d43d304 -->

`f82fb27b-24fe-5ea1-8175-c8552319a8b6` · `Nemisis` · `physics` · `PHY-09` · `aaa-plan`
<!-- Nexus fb720834-ec46-5d81-af08-0e1f3b18ef5d | 2026-12-05T17:35:04.126Z | 2026-12-06T10:18:02.646Z -->

<a name="nem-2383a676"></a>

## NEM · P0 | PHY-10 · Authored Collision Proxy Roundtrip und gemeinsamen Facility-Motor integrieren

**Offen** · Priorität `high` · Stufe 17 · [01 · Nemisis · Roadmap & Milestones](../reference/Roadmap.md)

**Voraussetzungen**  [ENG · PHY-P10a · Cooked Collision Shapes laden und World/Server anbinden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-f1fec137) · [ENG · Desired Motion / Resolved Collision als generischen Character-Vertrag schneiden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-e8930e09) · [ENG · Moving-/Rotating-Support mit Start-/Target-Pose und lokalen Anchors](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-e4f9a8ba) · [ENG · PHY-P02b · Gemeinsame Stance- und Stand-up-Clearance implementieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-75b2a527) · [NEM · PHY-P03 Consumer · Range/Match auf gemeinsame World Queries migrieren](#nem-f82fb27b) · [NEM · Nysa-3 Authoring-Roundtrip am Consumer prüfen](BASE.md#nem-49af50ae)

**Direkte Folgeaufgaben**  [ENG · Physics Production Acceptance und Server-/Movement-/SDK-Gates abnehmen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/PHY.md#eng-4082939a) · [NEM · WLD-P02c · World-Schema-4-Consumer-Gate am tatsächlichen Game-/Studio-Pin durchführen](WLD.md#nem-743e66c1) · [ENG · WLD-P04e · Parametrische Construction Definitions aus Room-/Wall-Tools ableiten](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/WLD.md#eng-0442e934) · [NEM · WLD-P09d · Nemisis World-Package-Adapter und Gameplay-Fingerprint-Parität integrieren](WLD.md#nem-b645f5f8)

Bestand / Quellcode: AuthoredWorld.cpp behandelt WorldMeshInstance als dekorativ; buildGreyboxPhysicsWorld filtert blocksMovement; GreyboxPrimitive ohne allgemeine Shape-Rotation. DevRange proxy feste stehende Höhe.

Technische Umsetzung: Game konsumiert gekochte Collider/Query Assets aus Engine und authored world; keine automatische unsichtbare Kollision für Deko. Spawn Clearance über echte Query. Gemeinsame Engine Stance/Support/ResolvedMotion schrittweise in FacilityMotor, GameApp/MatchArena/Prediction. Stance-aware Proxy nur nach Vertrag; alte World JSON kompatibel halten.

Abnahme:

- [ ] Nysa/Helion authored map mit explizitem Proxy, Wand/Öffnung, Rotationen <!-- 850ad179-7aa3-54fa-b57d-e7e2ffa2371a -->
- [ ] Deko bleibt ohne Collision, Fehler bei fehlender kritischer Collision <!-- 5b3d4b7e-2acc-5c04-8345-add8cedbea3a -->
- [ ] Spawn/standing/crouch/slide/mantle und moving support im Game prüfen <!-- 39b814e5-d317-55f7-8b8c-c502fe4fada2 -->
- [ ] Engine/Game/Studio IDs, collider hash und transforms identisch <!-- 9f225f03-4d38-55f1-83b2-03ac8448f69a -->
- [ ] Kein voreiliger Produktionspin-Wechsel; bestehender Nysa-Roundtrip bleibt Acceptance <!-- a52201fd-bc96-58c2-b8b7-53ca0a90dfc9 -->

Abhängigkeiten: PHY-10 / PHY-P10a · Cooked Collision Shapes laden und World/Server anbinden; PHY-04 / Desired Motion / Resolved Collision als generischen Character-Vertrag schneiden; PHY-05 / Moving-/Rotating-Support mit Start-/Target-Pose und lokalen Anchors; PHY-01 / PHY-P02b · Gemeinsame Stance- und Stand-up-Clearance implementieren; PHY-09 / PHY-P03 Consumer · Range/Match auf gemeinsame World Queries migrieren; NEM · P1 | Nysa-3 Authoring-Roundtrip am Consumer prüfen

Planung 05.12.2026 · Quellcode-Audit, keine neue Implementierung oder Abnahme. Engine/Game-Pin und Scope vor Umsetzung prüfen; keine Änderung von autoritativen Spielregeln ohne Consumer-/Owner-Gate.

World Deep Dive 06.12.2026 · Ergänzung (WLD, offen):
World schema v4 adoption, standalone and Nysa overlay, collision tags vs explicit proxies, actual KCC door/clearance, exact candidate pin.

**Weitere Teilschritte**

- [ ] World schema v4 adoption, standalone and Nysa overlay, collision tags vs explicit proxies, actual KCC door/clearance, exact candidate pin. <!-- 923e5b8b-8b11-5935-8ac7-587ce5a81d36 -->

`2383a676-6e85-5404-913e-af59884078cd` · `Nemisis` · `physics` · `PHY-10` · `aaa-plan`
<!-- Nexus c5602a5d-c04f-51dd-a746-669375aca4b1 | 2026-12-05T17:35:04.126Z | 2026-12-06T13:18:24.828Z -->
