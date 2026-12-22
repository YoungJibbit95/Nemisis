# Nemisis · Audio

[Gemeinsame Integration](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/README.md) · [NovaCore Engine](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/README.md) · [Nemisis](../README.md) · [NovaCore Studio](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/README.md)

17 Aufgaben · [Reihenfolge](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/ORDER.md) · [NovaCore Engine](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md) · [NovaCore Studio](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/AUD.md)

| Aufgabe | Nexus | Stufe | Direkte Voraussetzungen |
| --- | --- | ---: | ---: |
| [AUD-00 · AUD-P01b · Lokale und Match-Audio-Cues und Replay-Differenzen inventarisieren](#nem-d40a32e9) | P0 · Offen | 5 | 2 |
| [AUD-01 · AUD-P02b · Lokalen Cue Mapper auf echte Event-Identitäten migrieren](#nem-f58ae0fd) | P0 · Offen | 26 | 3 |
| [AUD-01 · AUD-P02c · Match-Audio von Counter-Differenzen auf tatsächliche neue Presentation-Events umstellen](#nem-3c13ef57) | P0 · Offen | 30 | 5 |
| [AUD-01 · AUD-P02d · Audio-World-/Life-Reset und alte Voice-Lifetimes kontrollieren](#nem-7ed6d641) | P0 · Offen | 27 | 6 |
| [AUD-04 · AUD-P05d · Synthetische Referenz-Cues und authored Sound Library über AST konsumieren](#nem-665d458e) | P1 · Offen | 30 | 5 |
| [AUD-05 · AUD-P05j · Audio Settings in GameSettings und bestehende Persistenz integrieren](#nem-2632c508) | P1 · Offen | 33 | 4 |
| [AUD-06 · AUD-P06d · Lokale Audio-Perspektive aus Camera-/Character-Vertrag publizieren](#nem-58442889) | P1 · Offen | 30 | 5 |
| [AUD-07 · AUD-P07b · Footstep- und Landing-Cues mit Surface und bestätigter Intensität verbinden](#nem-cff70c1c) | P1 · Offen | 31 | 6 |
| [AUD-07 · AUD-P07c · Movement-Abilities und kontinuierliche Surface Loops konsumieren](#nem-39d645e1) | P1 · Offen | 33 | 9 |
| [AUD-07 · AUD-P07d · Equipment- und Action-Audio an gemeinsame ANM-/GPL-Timeline anbinden](#nem-a1fe0df9) | P1 · Offen | 31 | 8 |
| [AUD-08 · AUD-P08e · Nysa-/Helion-Raumabschnitt als Acoustic Consumer pilotieren](#nem-8bade2f5) | P1 · Offen | 40 | 5 |
| [AUD-09 · AUD-P09c · Datengetriebene Nemisis Map-Ambience-Profile pilotieren](#nem-c7563f02) | P1 · Offen | 38 | 5 |
| [AUD-09 · AUD-P09d · Optionalen Music-/Menu-Audio-Consumer entwickeln und validieren](#nem-f3e8315b) | P2 · Offen | 37 | 4 |
| [AUD-10 · AUD-P09e · Remote Audio Events in vorhandene NET-/GPL-Presentation-Verträge integrieren](#nem-435c104c) | P1 · Offen | 31 | 11 |
| [AUD-10 · AUD-P09f · Entfernte Character Emitter unabhängig von Render Visibility betreiben](#nem-bb737a4c) | P1 · Offen | 33 | 6 |
| [AUD-10 · AUD-P09g · Separaten optionalen Voice-Chat-Medienpfad evaluieren](#nem-0a70d43d) | P2 · Offen | 32 | 6 |
| [AUD-12 · AUD-P10f · Nemisis 6v6 Spatial-/Movement-Audio und Consumer-Abnahme durchführen](#nem-253bc594) | P0 · Offen | 41 | 12 |

<a name="nem-d40a32e9"></a>

## NEM · P0 | AUD-00 · AUD-P01b · Lokale und Match-Audio-Cues und Replay-Differenzen inventarisieren

**Offen** · Priorität `high` · Stufe 5 · [01 · Nemisis · Development-Liste](../reference/Entwicklung.md)

**Voraussetzungen**  [NEM · GPL-P01a · Gemeinsame Gameplay-Baseline für Training, Private Match und Host erfassen](GPL.md#nem-50be4ffe) · [ENG · AUD-P01a · AudioOutput-Baseline und Offline-/Device-Diagnostik erfassen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-45c1446c)

**Direkte Folgeaufgaben**  [ENG · AUD-P02a · Audio Event Request als typisierten Consumer gemeinsamer Gameplay-Events definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-edc58c6e) · [NEM · AUD-P02c · Match-Audio von Counter-Differenzen auf tatsächliche neue Presentation-Events umstellen](#nem-3c13ef57)

**Bestand / Quellcode:** Lokal echtes FireResult, im Match rekonstruierte Flags und Zählerdifferenzen. Kein dryFire im rekonstruierten Match-Result.

**Technische Umsetzung:**

- Identische Inputs im Training und Match protokollieren und Eventquelle markieren.
- Vorhandene Cue-, Dry-Latch- und Hit/Elimination-Regeln als Referenz sichern.
- Replay, Counter-Sprung, Wechsel der Equipment-Definition und Respawn als Fixtures erfassen.
- Accepted/queued/rendered/physical playback in getrennten Feldern ausgeben.
- Remote Coverage und fehlende Events als Prüflücken, nicht als gemessene Hörfehler, dokumentieren.

**Abnahme:** AUD-T11–16, T21–25: konkrete Trace-Fixtures mit erwarteten Event-IDs und Status.

**Abhängigkeiten:** NEM · P0 | GPL-00 · GPL-P01a · Gemeinsame Gameplay-Baseline für Training, Private Match und Host erfassen · ENG · P0 | AUD-00 · AUD-P01a · AudioOutput-Baseline und Offline-/Device-Diagnostik erfassen

**Quellen (Audit-Stand):** [`game/src/audio/GameAudio.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/audio/GameAudio.cpp) · [`game/include/nemisis/audio/GameAudio.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/audio/GameAudio.hpp) · [`game/src/GameApp.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp) · [`game/src/net/GameAppMatch.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp) · [`game/src/net/FacilityMatchClient.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatchClient.cpp) · [`game/src/player/PlayerAnimation.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerAnimation.cpp) · [`tests/game_audio_tests.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/game_audio_tests.cpp)

**Status:** geplant, keine neue Implementierung oder Abnahme. Audit 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game/UI-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Vor Umsetzung erneut abgleichen.

**Weitere Teilschritte**

- [ ] Identische Inputs im Training und Match protokollieren und Eventquelle markieren <!-- 1f75aa68-0b0e-5cef-9f83-b8472933da15 -->
- [ ] Vorhandene Cue-, Dry-Latch- und Hit/Elimination-Regeln als Referenz sichern <!-- 8fef62ad-a5d3-5817-b524-1222df035814 -->
- [ ] Replay, Counter-Sprung, Wechsel der Equipment-Definition und Respawn als Fixtures erfassen <!-- a32bc89b-6ab3-5c07-a110-27ce45f13a8d -->
- [ ] Accepted/queued/rendered/physical playback in getrennten Feldern ausgeben <!-- 349d11cf-1e23-5bb8-b55f-ac45cea7b4de -->
- [ ] Remote Coverage und fehlende Events als Prüflücken, nicht als gemessene Hörfehler, dokumentieren <!-- 9cdceb4a-aac9-513b-a102-e8b2ed496376 -->

`d40a32e9-f2fa-5ca0-8362-3aa1c07de0cf` · `Nemisis` · `audio` · `AUD-00` · `aaa-plan`
<!-- Nexus e2cf6dc6-54e0-5f00-8bc0-274853904162 | 2026-12-06T16:09:41.713Z | 2026-12-06T16:09:41.713Z -->

<a name="nem-f58ae0fd"></a>

## NEM · P0 | AUD-01 · AUD-P02b · Lokalen Cue Mapper auf echte Event-Identitäten migrieren

**Offen** · Priorität `high` · Stufe 26 · [01 · Nemisis · Development-Liste](../reference/Entwicklung.md)

**Voraussetzungen**  [ENG · Movement Events, Presentation Dedup und Animation-/Audio-Vertrag definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/MOV.md#eng-fc60e4e4) · [ENG · GPL-P08a · Typisierte Gameplay Result Events und immutable Commit Batches definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-d1c73144) · [ENG · AUD-P02a · Audio Event Request als typisierten Consumer gemeinsamer Gameplay-Events definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-edc58c6e)

**Direkte Folgeaufgaben**  [NEM · AUD-P02d · Audio-World-/Life-Reset und alte Voice-Lifetimes kontrollieren](#nem-7ed6d641) · [NEM · AUD-P05d · Synthetische Referenz-Cues und authored Sound Library über AST konsumieren](#nem-665d458e) · [NEM · AUD-P06d · Lokale Audio-Perspektive aus Camera-/Character-Vertrag publizieren](#nem-58442889) · [NEM · AUD-P07b · Footstep- und Landing-Cues mit Surface und bestätigter Intensität verbinden](#nem-cff70c1c)

**Bestand / Quellcode:** GameAudio::collectCues verarbeitet alle Events in einem Bitset; Marker Weight nur als Gate.

**Technische Umsetzung:**

- Vorhandene synthetische Cues und Dry-Latch-Semantik als kompatibles Mapping erhalten.
- Land aus PHY und ANM über dieselbe Kontaktidentität deduplizieren.
- Footstep-Seite, Markerzeit und Weight im Event Context erhalten.
- Mehrere gültige Ereignisse in einem Tick separat weitergeben.
- Training-Trace gegen bisherigen Cue-Vertrag und neue Identitäten vergleichen.

**Abnahme:** AUD-T01, T11–12, T22–24: Referenzverhalten erhalten, Datenverlust entfernt.

**Abhängigkeiten:** ENG · P1 | MOV-09 · Movement Events, Presentation Dedup und Animation-/Audio-Vertrag definieren · ENG · P1 | GPL-08 · GPL-P08a · Typisierte Gameplay Result Events und immutable Commit Batches definieren · ENG · P0 | AUD-01 · AUD-P02a · Audio Event Request als typisierten Consumer gemeinsamer Gameplay-Events definieren

**Quellen (Audit-Stand):** [`game/src/audio/GameAudio.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/audio/GameAudio.cpp) · [`game/include/nemisis/audio/GameAudio.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/audio/GameAudio.hpp) · [`game/src/GameApp.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp) · [`game/src/player/PlayerAnimation.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerAnimation.cpp) · [`tests/game_audio_tests.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/game_audio_tests.cpp)

**Status:** geplant, keine neue Implementierung oder Abnahme. Audit 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game/UI-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Vor Umsetzung erneut abgleichen.

**Weitere Teilschritte**

- [ ] Vorhandene synthetische Cues und Dry-Latch-Semantik als kompatibles Mapping erhalten <!-- 79ff0cd2-b58e-5326-95c4-a2048873f08f -->
- [ ] Land aus PHY und ANM über dieselbe Kontaktidentität deduplizieren <!-- d0c070fb-6b12-5e60-b564-8787765cf0de -->
- [ ] Footstep-Seite, Markerzeit und Weight im Event Context erhalten <!-- 99afda2f-7934-5179-8880-a99598b0e989 -->
- [ ] Mehrere gültige Ereignisse in einem Tick separat weitergeben <!-- b2413373-d7b5-59b4-be35-01fae4027c8d -->
- [ ] Training-Trace gegen bisherigen Cue-Vertrag und neue Identitäten vergleichen <!-- 4a5dcdef-a991-5a26-be88-ec591c59fbab -->

`f58ae0fd-56c6-598f-9c92-b6cbd96d6ea5` · `Nemisis` · `audio` · `AUD-01` · `aaa-plan`
<!-- Nexus 534cd28e-5a9f-566c-9404-baa1406365b6 | 2026-12-06T16:09:41.713Z | 2026-12-06T16:09:41.713Z -->

<a name="nem-3c13ef57"></a>

## NEM · P0 | AUD-01 · AUD-P02c · Match-Audio von Counter-Differenzen auf tatsächliche neue Presentation-Events umstellen

**Offen** · Priorität `high` · Stufe 30 · [01 · Nemisis · Development-Liste](../reference/Entwicklung.md)

**Voraussetzungen**  [NEM · NET-P07b · Match Prediction auf gemeinsame Replay-/ACK-Verträge migrieren](NET.md#nem-5043cff8) · [NEM · Autoritative Gameplay Event IDs und Prediction-/Feedback-Dedup integrieren](NET.md#nem-281b54ec) · [NEM · GPL-P09c · GPL-States und Events in vorhandene Prediction/Reconciliation integrieren](GPL.md#nem-b1abe8d7) · [ENG · AUD-P02a · Audio Event Request als typisierten Consumer gemeinsamer Gameplay-Events definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-edc58c6e) · [NEM · AUD-P01b · Lokale und Match-Audio-Cues und Replay-Differenzen inventarisieren](#nem-d40a32e9)

**Direkte Folgeaufgaben**  [NEM · AUD-P07c · Movement-Abilities und kontinuierliche Surface Loops konsumieren](#nem-39d645e1) · [NEM · AUD-P07d · Equipment- und Action-Audio an gemeinsame ANM-/GPL-Timeline anbinden](#nem-a1fe0df9) · [NEM · AUD-P09e · Remote Audio Events in vorhandene NET-/GPL-Presentation-Verträge integrieren](#nem-435c104c)

**Bestand / Quellcode:** Reconciliation kann State und Counter ändern; GameAppMatch rekonstruiert FireResult und setzt dryFire nicht.

**Technische Umsetzung:**

- Nur neue Input-Simulation und bestätigte neue Result Events konsumieren, Replay als silent reconstruction markieren.
- Equipment-Wechsel, alte Life IDs und Counter-Korrektur explizit testen.
- Local predicted und confirmed IDs gemeinsam mit NET zusammenführen.
- Hit/Elimination-Feedback an bestätigte Resultate und gewünschte UI-Policy koppeln.
- Training-/Match-Dry-Cue-Abweichung explizit entscheiden und Test dokumentieren.

**Abnahme:** AUD-T12–15: keine doppelten oder aus Reconciliation erfundenen Cues.

**Abhängigkeiten:** NEM · P0 | NET-05 · NET-P07b · Match Prediction auf gemeinsame Replay-/ACK-Verträge migrieren · NEM · P1 | NET-05 · Autoritative Gameplay Event IDs und Prediction-/Feedback-Dedup integrieren · NEM · P1 | GPL-09 · GPL-P09c · GPL-States und Events in vorhandene Prediction/Reconciliation integrieren · ENG · P0 | AUD-01 · AUD-P02a · Audio Event Request als typisierten Consumer gemeinsamer Gameplay-Events definieren · NEM · P0 | AUD-00 · AUD-P01b · Lokale und Match-Audio-Cues und Replay-Differenzen inventarisieren

**Quellen (Audit-Stand):** [`game/src/net/GameAppMatch.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp) · [`game/src/net/FacilityMatchClient.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatchClient.cpp) · [`game/src/net/FacilityMatchCodec.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatchCodec.cpp) · [`game/src/audio/GameAudio.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/audio/GameAudio.cpp)

**Status:** geplant, keine neue Implementierung oder Abnahme. Audit 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game/UI-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Vor Umsetzung erneut abgleichen.

**Weitere Teilschritte**

- [ ] Nur neue Input-Simulation und bestätigte neue Result Events konsumieren, Replay als silent reconstruction markieren <!-- 86ea0da1-fabf-5e00-9898-b76c3670f763 -->
- [ ] Equipment-Wechsel, alte Life IDs und Counter-Korrektur explizit testen <!-- 7b1096c9-5ba9-5079-9b8b-76272dc214b1 -->
- [ ] Local predicted und confirmed IDs gemeinsam mit NET zusammenführen <!-- b9d53a2d-5903-5f25-9611-476b1489e30b -->
- [ ] Hit/Elimination-Feedback an bestätigte Resultate und gewünschte UI-Policy koppeln <!-- dad6bfbe-f08d-5b07-819e-738fe81f5f08 -->
- [ ] Training-/Match-Dry-Cue-Abweichung explizit entscheiden und Test dokumentieren <!-- a7315c89-4c30-577a-805d-e6376c2d50dc -->

`3c13ef57-f2f6-59ce-8a98-fdda24510918` · `Nemisis` · `audio` · `AUD-01` · `aaa-plan`
<!-- Nexus 1411d841-2339-5e70-ab3a-e8877d1d84dc | 2026-12-06T16:09:41.713Z | 2026-12-06T16:09:41.713Z -->

<a name="nem-7ed6d641"></a>

## NEM · P0 | AUD-01 · AUD-P02d · Audio-World-/Life-Reset und alte Voice-Lifetimes kontrollieren

**Offen** · Priorität `high` · Stufe 27 · [01 · Nemisis · Development-Liste](../reference/Entwicklung.md)

**Voraussetzungen**  [ENG · CORE-P07a · Gemeinsame Handle-, Borrow-, Lease- und Retirement-Konventionen definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-18ba151c) · [ENG · GPL-P03c · Character-Archetype, Possession und Life-Generation-Vertrag schneiden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-8652600d) · [NEM · GPL-P03d · Lokale Reset- und Match-Respawn-Operationen zusammenführen](GPL.md#nem-f18c2241) · [ENG · SRV-P03b · Process-, Match- und Session-Lifecycle mit validierten Transitionen trennen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/SRV.md#eng-446cbe16) · [ENG · AUD-P02a · Audio Event Request als typisierten Consumer gemeinsamer Gameplay-Events definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-edc58c6e) · [NEM · AUD-P02b · Lokalen Cue Mapper auf echte Event-Identitäten migrieren](#nem-f58ae0fd)

**Direkte Folgeaufgaben**  [NEM · AUD-P06d · Lokale Audio-Perspektive aus Camera-/Character-Vertrag publizieren](#nem-58442889)

**Bestand / Quellcode:** resetEvents leert nur CueHistory; laufende SDL-Sounds werden nicht einer neuen World/Life zugeordnet.

**Technische Umsetzung:**

- Reset-Aufrufstellen bei Range, Lobby, Round Start und Respawn inventarisieren.
- Audio Event Scope aus World/Match/Life übernehmen.
- World-gebundene Voices und Loops bei Scope-Ende kontrolliert stoppen.
- Globale UI- und Music-Busse ausdrücklich von World-Reset trennen.
- Verspätete Events und vorherige Voice Handles nach Reset als negative Fixtures prüfen.

**Abnahme:** AUD-T15: kein unbeabsichtigter alter World-/Life-Sound nach Wechsel.

**Abhängigkeiten:** ENG · P1 | CORE-04 · CORE-P07a · Gemeinsame Handle-, Borrow-, Lease- und Retirement-Konventionen definieren · ENG · P0 | GPL-03 · GPL-P03c · Character-Archetype, Possession und Life-Generation-Vertrag schneiden · NEM · P0 | GPL-03 · GPL-P03d · Lokale Reset- und Match-Respawn-Operationen zusammenführen · ENG · P0 | SRV-04 · SRV-P03b · Process-, Match- und Session-Lifecycle mit validierten Transitionen trennen · ENG · P0 | AUD-01 · AUD-P02a · Audio Event Request als typisierten Consumer gemeinsamer Gameplay-Events definieren · NEM · P0 | AUD-01 · AUD-P02b · Lokalen Cue Mapper auf echte Event-Identitäten migrieren

**Quellen (Audit-Stand):** [`game/src/audio/GameAudio.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/audio/GameAudio.cpp) · [`game/src/GameApp.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp) · [`game/src/net/GameAppMatch.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp)

**Status:** geplant, keine neue Implementierung oder Abnahme. Audit 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game/UI-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Vor Umsetzung erneut abgleichen.

**Weitere Teilschritte**

- [ ] Reset-Aufrufstellen bei Range, Lobby, Round Start und Respawn inventarisieren <!-- d2b0dd52-2855-57bd-b010-b4a5fccc37f7 -->
- [ ] Audio Event Scope aus World/Match/Life übernehmen <!-- 5e0ef167-d7a1-5150-b8a6-b164c576578a -->
- [ ] World-gebundene Voices und Loops bei Scope-Ende kontrolliert stoppen <!-- 67c2b616-c66a-51b2-8530-dd8b8fbbb324 -->
- [ ] Globale UI- und Music-Busse ausdrücklich von World-Reset trennen <!-- a430d0b2-a024-547a-a4f6-2126549ad803 -->
- [ ] Verspätete Events und vorherige Voice Handles nach Reset als negative Fixtures prüfen <!-- 5c97f48d-3a58-5e85-9c51-dd6ff128b04b -->

`7ed6d641-5b82-550e-86a3-3dbaa6d6e257` · `Nemisis` · `audio` · `AUD-01` · `aaa-plan`
<!-- Nexus f07f6154-3b2a-54f9-915b-d3408a0e9ed2 | 2026-12-06T16:09:41.713Z | 2026-12-06T16:09:41.713Z -->

<a name="nem-665d458e"></a>

## NEM · P1 | AUD-04 · AUD-P05d · Synthetische Referenz-Cues und authored Sound Library über AST konsumieren

**Offen** · Priorität `mid` · Stufe 30 · [01 · Nemisis · Development-Liste](../reference/Entwicklung.md)

**Voraussetzungen**  [ENG · Provenance-/Lizenz-Policy und Asset-Review-Vertrag entwerfen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AST.md#eng-a2aaf172) · [NEM · AST-P06 · Game-Asset-Loading an gemeinsame Engine-Verträge migrieren](AST.md#nem-04d2ce63) · [STU · Starter-Katalog & Rechte-Inventar](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/BASE.md#stu-93cf8dda) · [ENG · AUD-P05c · Shared Audio-Clip-Cache und revisionssichere Leases anbinden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-e78a0f0c) · [NEM · AUD-P02b · Lokalen Cue Mapper auf echte Event-Identitäten migrieren](#nem-f58ae0fd)

**Direkte Folgeaufgaben**  [NEM · AUD-P07b · Footstep- und Landing-Cues mit Surface und bestätigter Intensität verbinden](#nem-cff70c1c) · [NEM · AUD-P07d · Equipment- und Action-Audio an gemeinsame ANM-/GPL-Timeline anbinden](#nem-a1fe0df9) · [NEM · AUD-P09c · Datengetriebene Nemisis Map-Ambience-Profile pilotieren](#nem-c7563f02)

**Bestand / Quellcode:** 12 synthetische Cues sind funktionierende Referenz; hochwertige authored Audio-Daten nicht nachgewiesen.

**Technische Umsetzung:**

- Bestehende Cues unverändert als Test-/Fallback-Bank führen.
- Benötigte Gameplay, UI und Environment Sound-Kategorien und fehlende Assets erfassen.
- Nur lizenzierte oder eigene Source Assets mit Provenance importieren.
- SoundEvent Definitions statt C++-Cue-Erweiterungen nutzen.
- Asset-Fehler, fehlende Referenzen und Cook-/Game-Consumer-Parität dokumentieren.

**Abnahme:** AUD-T01, T29–30, T35: funktionierende Bank mit klarer Provenance; keine erfundene Art-Abnahme.

**Abhängigkeiten:** ENG · P1 | AST-03 · Provenance-/Lizenz-Policy und Asset-Review-Vertrag entwerfen · NEM · P0 | AST-09 · AST-P06 · Game-Asset-Loading an gemeinsame Engine-Verträge migrieren · STU · Entscheidung | Starter-Katalog & Rechte-Inventar · ENG · P1 | AUD-04 · AUD-P05c · Shared Audio-Clip-Cache und revisionssichere Leases anbinden · NEM · P0 | AUD-01 · AUD-P02b · Lokalen Cue Mapper auf echte Event-Identitäten migrieren

**Quellen (Audit-Stand):** [`game/src/audio/GameAudio.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/audio/GameAudio.cpp) · [`game/include/nemisis/audio/GameAudio.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/audio/GameAudio.hpp) · [`tests/game_audio_tests.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/game_audio_tests.cpp)

**Status:** geplant, keine neue Implementierung oder Abnahme. Audit 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game/UI-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Vor Umsetzung erneut abgleichen.

**Weitere Teilschritte**

- [ ] Bestehende Cues unverändert als Test-/Fallback-Bank führen <!-- f5036afd-d7e7-5ab6-9a86-9c673ec8d40d -->
- [ ] Benötigte Gameplay, UI und Environment Sound-Kategorien und fehlende Assets erfassen <!-- ed595a32-5d1d-5faf-8a05-9af0e227cc6e -->
- [ ] Nur lizenzierte oder eigene Source Assets mit Provenance importieren <!-- 26125a74-945b-5030-9886-6570b1b4bd66 -->
- [ ] SoundEvent Definitions statt C++-Cue-Erweiterungen nutzen <!-- 542f07e3-69e8-5fcd-b25d-0acf7e3fdfc7 -->
- [ ] Asset-Fehler, fehlende Referenzen und Cook-/Game-Consumer-Parität dokumentieren <!-- e2452dfa-af5c-5dcb-a285-5e83af70966e -->

`665d458e-cc0f-5598-9dc4-c5df4701173c` · `Nemisis` · `audio` · `AUD-04` · `aaa-plan`
<!-- Nexus 3afb7802-ead8-535a-a66e-8eee60b7ec7e | 2026-12-06T16:09:41.713Z | 2026-12-06T16:09:41.713Z -->

<a name="nem-2632c508"></a>

## NEM · P1 | AUD-05 · AUD-P05j · Audio Settings in GameSettings und bestehende Persistenz integrieren

**Offen** · Priorität `mid` · Stufe 33 · [01 · Nemisis · Development-Liste](../reference/Entwicklung.md)

**Voraussetzungen**  [ENG · CORE-P03e · ConfigRegistry Last Known Good und transaktionale Publication einführen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/CORE.md#eng-98b3b884) · [ENG · AUD-P04d · Audio Device State Machine und Formatwechsel im neuen Backend integrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-96bee80a) · [ENG · AUD-P05h · Hierarchische Audio Busse und typisierten DSP Graph entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-71b80897) · [ENG · AUD-P05i · Master Processing, Metering und Dynamic-Range-Profile evaluieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-116a04d5)

**Direkte Folgeaufgaben**  [NEM · AUD-P09d · Optionalen Music-/Menu-Audio-Consumer entwickeln und validieren](#nem-f3e8315b) · [NEM · AUD-P10f · Nemisis 6v6 Spatial-/Movement-Audio und Consumer-Abnahme durchführen](#nem-253bc594)

**Bestand / Quellcode:** GameSettings enthält Mouse, Controller, Gameplay und Video; keine Audio-Felder.

**Technische Umsetzung:**

- Versionierte AudioSettings mit Master/Gameplay/Environment/Music/UI/Voice und Device-Modus ergänzen.
- Finite Range, sichere Defaults und Last Known Good aus CORE verwenden.
- Output Mode, Mono Accessibility und Dynamic Range über vorhandene Settings UI konsumieren.
- Gain-Änderungen an Audio Command Queue übergeben, keine direkte Callback-Mutation.
- Save/Reopen, Device-Wechsel und alte Settings-Dateien testen.

**Abnahme:** AUD-T33: gespeicherte Einstellungen wirken tatsächlich im Mixer; keine Audio-Settings im autoritativen Gameplay-Manifest.

**Abhängigkeiten:** ENG · P0 | CORE-08 · CORE-P03e · ConfigRegistry Last Known Good und transaktionale Publication einführen · ENG · P0 | AUD-03 · AUD-P04d · Audio Device State Machine und Formatwechsel im neuen Backend integrieren · ENG · P1 | AUD-05 · AUD-P05h · Hierarchische Audio Busse und typisierten DSP Graph entwickeln · ENG · P1 | AUD-05 · AUD-P05i · Master Processing, Metering und Dynamic-Range-Profile evaluieren

**Quellen (Audit-Stand):** [`game/include/nemisis/settings/GameSettings.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/settings/GameSettings.hpp) · [`game/src/settings/UserSettingsPersistence.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/settings/UserSettingsPersistence.cpp) · [`game/src/GameApp.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp)

**Status:** geplant, keine neue Implementierung oder Abnahme. Audit 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game/UI-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Vor Umsetzung erneut abgleichen.

**Weitere Teilschritte**

- [ ] Versionierte AudioSettings mit Master/Gameplay/Environment/Music/UI/Voice und Device-Modus ergänzen <!-- dfa3d7b9-6338-518a-8e9c-83b35257e109 -->
- [ ] Finite Range, sichere Defaults und Last Known Good aus CORE verwenden <!-- 185bba72-20b3-5b61-9708-51c50fef8997 -->
- [ ] Output Mode, Mono Accessibility und Dynamic Range über vorhandene Settings UI konsumieren <!-- c7320187-2d7c-5eda-adb0-00726107619a -->
- [ ] Gain-Änderungen an Audio Command Queue übergeben, keine direkte Callback-Mutation <!-- 616c6b11-0124-5c3c-b2cf-364ee497dfb8 -->
- [ ] Save/Reopen, Device-Wechsel und alte Settings-Dateien testen <!-- 1557623a-12a5-5918-9905-7e849f84811a -->

`2632c508-663f-5865-8f2b-05a304addbfc` · `Nemisis` · `audio` · `AUD-05` · `aaa-plan`
<!-- Nexus bf5f4fc2-1d52-526c-bc7d-0a80e492d32d | 2026-12-06T16:09:41.713Z | 2026-12-06T16:09:41.713Z -->

<a name="nem-58442889"></a>

## NEM · P1 | AUD-06 · AUD-P06d · Lokale Audio-Perspektive aus Camera-/Character-Vertrag publizieren

**Offen** · Priorität `mid` · Stufe 30 · [01 · Nemisis · Development-Liste](../reference/Entwicklung.md)

**Voraussetzungen**  [NEM · Camera Feel, FOV/ADS und Reduced-Motion Profile ausbauen](MOV.md#nem-92a725c2) · [NEM · ANM-P06c · Gemeinsame Body-/Arms-/Eye-/Equipment Pose Publication konsolidieren](ANM.md#nem-99a2caad) · [ENG · AUD-P06a · Listener-/Emitter-Handles und Coordinate Adapter definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-6347fb28) · [NEM · AUD-P02b · Lokalen Cue Mapper auf echte Event-Identitäten migrieren](#nem-f58ae0fd) · [NEM · AUD-P02d · Audio-World-/Life-Reset und alte Voice-Lifetimes kontrollieren](#nem-7ed6d641)

**Direkte Folgeaufgaben**  [NEM · AUD-P08e · Nysa-/Helion-Raumabschnitt als Acoustic Consumer pilotieren](#nem-8bade2f5) · [NEM · AUD-P09c · Datengetriebene Nemisis Map-Ambience-Profile pilotieren](#nem-c7563f02)

**Bestand / Quellcode:** gameplayEyePosition ist von visuellen Camera Offsets getrennt.

**Technische Umsetzung:**

- Stabile Eye Position und aktuelle Blickorientierung aus MOV/ANM übernehmen.
- Kosmetische Bob/Shake-Policy ausdrücklich abgrenzen.
- Listener Update bei Local/Match, Spectator und World-Wechsel testen.
- Teleport/Respawn als Discontinuity behandeln.
- Keine separate Gameplay Camera oder Input Clock erzeugen.

**Abnahme:** AUD-T15, T17: gleiche gültige Listener-Perspektive unabhängig vom Render-Hitch.

**Abhängigkeiten:** NEM · P1 | MOV-08 · Camera Feel, FOV/ADS und Reduced-Motion Profile ausbauen · NEM · P0 | ANM-06 · ANM-P06c · Gemeinsame Body-/Arms-/Eye-/Equipment Pose Publication konsolidieren · ENG · P1 | AUD-06 · AUD-P06a · Listener-/Emitter-Handles und Coordinate Adapter definieren · NEM · P0 | AUD-01 · AUD-P02b · Lokalen Cue Mapper auf echte Event-Identitäten migrieren · NEM · P0 | AUD-01 · AUD-P02d · Audio-World-/Life-Reset und alte Voice-Lifetimes kontrollieren

**Quellen (Audit-Stand):** [`game/src/player/PlayerCameraRig.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerCameraRig.cpp) · [`game/src/GameApp.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp) · [`game/src/net/GameAppMatch.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp)

**Status:** geplant, keine neue Implementierung oder Abnahme. Audit 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game/UI-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Vor Umsetzung erneut abgleichen.

**Weitere Teilschritte**

- [ ] Stabile Eye Position und aktuelle Blickorientierung aus MOV/ANM übernehmen <!-- df54c6df-f7cd-594a-9bec-85cbf071ecbc -->
- [ ] Kosmetische Bob/Shake-Policy ausdrücklich abgrenzen <!-- 24ddb562-88bc-5d4f-901a-2075091b3654 -->
- [ ] Listener Update bei Local/Match, Spectator und World-Wechsel testen <!-- a87346e1-49c8-5174-a103-dae2261e024b -->
- [ ] Teleport/Respawn als Discontinuity behandeln <!-- 0b14fa46-7ef3-52d2-adfc-6b1f67cdefff -->
- [ ] Keine separate Gameplay Camera oder Input Clock erzeugen <!-- 25a6bafa-fef5-52b3-acbf-007c3b48ab21 -->

`58442889-1bdf-5388-9992-30c14dbb1950` · `Nemisis` · `audio` · `AUD-06` · `aaa-plan`
<!-- Nexus 3393830c-3454-5e90-a465-d972558f7cb1 | 2026-12-06T16:09:41.713Z | 2026-12-06T16:09:41.713Z -->

<a name="nem-cff70c1c"></a>

## NEM · P1 | AUD-07 · AUD-P07b · Footstep- und Landing-Cues mit Surface und bestätigter Intensität verbinden

**Offen** · Priorität `mid` · Stufe 31 · [01 · Nemisis · Development-Liste](../reference/Entwicklung.md)

**Voraussetzungen**  [NEM · Bestätigte Stance Height und Landing Events in Nemisis übernehmen](MOV.md#nem-9a71f2a1) · [NEM · ANM-P02b · Logische Character Animation und tatsächliche Clip-Zeit zusammenführen](ANM.md#nem-df47d112) · [ENG · ANM-P06d · Foot Contact, Pelvis Compensation und Support-relative IK entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-a76ecc1a) · [ENG · AUD-P07a · Gemeinsamen Surface-Audio-Contact-Vertrag definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-28b309d9) · [NEM · AUD-P05d · Synthetische Referenz-Cues und authored Sound Library über AST konsumieren](#nem-665d458e) · [NEM · AUD-P02b · Lokalen Cue Mapper auf echte Event-Identitäten migrieren](#nem-f58ae0fd)

**Direkte Folgeaufgaben**  [NEM · AUD-P07c · Movement-Abilities und kontinuierliche Surface Loops konsumieren](#nem-39d645e1) · [NEM · AUD-P09f · Entfernte Character Emitter unabhängig von Render Visibility betreiben](#nem-bb737a4c)

**Bestand / Quellcode:** Footstep left/right kollabieren zu Step; Gewicht >0,02 ist nur Gate. Landing Impact vor Velocity Clip vorhanden.

**Technische Umsetzung:**

- Gait-/Clip-Sync aus ANM verwenden und pro Kontakt stabile Seite/Phase erhalten.
- GroundPrimitive/SurfaceType aus tatsächlichem Sweep übernehmen.
- Landing Impact und Marker Weight als validierten normalisierten Parameter verwenden.
- Variantenwahl per stabiler Event Identity und bewusste Missing-Surface-Fallbacks definieren.
- Crouch, Stairs, Terrain-Seam, Landing, Moving Support und Replay prüfen.

**Abnahme:** AUD-T22–24: bestätigte Kontakte stimmen mit Audio-Event und Surface überein.

**Abhängigkeiten:** NEM · P0 | MOV-04 · Bestätigte Stance Height und Landing Events in Nemisis übernehmen · NEM · P0 | ANM-04 · ANM-P02b · Logische Character Animation und tatsächliche Clip-Zeit zusammenführen · ENG · P1 | ANM-06 · ANM-P06d · Foot Contact, Pelvis Compensation und Support-relative IK entwickeln · ENG · P1 | AUD-07 · AUD-P07a · Gemeinsamen Surface-Audio-Contact-Vertrag definieren · NEM · P1 | AUD-04 · AUD-P05d · Synthetische Referenz-Cues und authored Sound Library über AST konsumieren · NEM · P0 | AUD-01 · AUD-P02b · Lokalen Cue Mapper auf echte Event-Identitäten migrieren

**Quellen (Audit-Stand):** [`game/src/audio/GameAudio.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/audio/GameAudio.cpp) · [`game/src/player/PlayerAnimation.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerAnimation.cpp) · [`game/include/nemisis/player/PlayerAnimation.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/player/PlayerAnimation.hpp) · [`game/src/movement/FacilityMotor.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/movement/FacilityMotor.cpp) · [`game/include/nemisis/dev/GreyboxCollision.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/dev/GreyboxCollision.hpp)

**Status:** geplant, keine neue Implementierung oder Abnahme. Audit 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game/UI-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Vor Umsetzung erneut abgleichen.

**Weitere Teilschritte**

- [ ] Gait-/Clip-Sync aus ANM verwenden und pro Kontakt stabile Seite/Phase erhalten <!-- 0041abd0-2a40-5b32-8981-b8fda81aec5d -->
- [ ] GroundPrimitive/SurfaceType aus tatsächlichem Sweep übernehmen <!-- e5b3b946-2f07-5f96-a289-dabd3f6a30d4 -->
- [ ] Landing Impact und Marker Weight als validierten normalisierten Parameter verwenden <!-- 66a4ca42-d0c4-5c01-84c8-7cbf4ee04bc5 -->
- [ ] Variantenwahl per stabiler Event Identity und bewusste Missing-Surface-Fallbacks definieren <!-- 30638c9a-1e29-5a1d-bacd-56b722a03c60 -->
- [ ] Crouch, Stairs, Terrain-Seam, Landing, Moving Support und Replay prüfen <!-- 84e264ae-7527-5e65-b050-b1a24acac1ca -->

`cff70c1c-8783-5489-8bad-687ab9e65717` · `Nemisis` · `audio` · `AUD-07` · `aaa-plan`
<!-- Nexus 848bd80f-3a1d-5380-af0b-0fbefea87d58 | 2026-12-06T16:09:41.713Z | 2026-12-06T16:09:41.713Z -->

<a name="nem-39d645e1"></a>

## NEM · P1 | AUD-07 · AUD-P07c · Movement-Abilities und kontinuierliche Surface Loops konsumieren

**Offen** · Priorität `mid` · Stufe 33 · [01 · Nemisis · Development-Liste](../reference/Entwicklung.md)

**Voraussetzungen**  [ENG · Movement Events, Presentation Dedup und Animation-/Audio-Vertrag definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/MOV.md#eng-fc60e4e4) · [NEM · ANM-P05e · Nemisis Locomotion-/Traversal-Pose-Policy an Movement States anbinden](ANM.md#nem-94bc8fab) · [ENG · GPL-P08a · Typisierte Gameplay Result Events und immutable Commit Batches definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-d1c73144) · [ENG · GPL-P06a · Allgemeinen Ability Lifecycle mit validierten Activation Results entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-d645a23c) · [NEM · GPL-P06c · Bestehende Movement-Abilities schrittweise an gemeinsamen GPL-Lifecycle anbinden](GPL.md#nem-87322bb4) · [ENG · AUD-P05e · Generational Voice Handles und vollständigen Playback-Lifecycle implementieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-ce4abf24) · [ENG · AUD-P05g · Logische Sound Instances und Virtualized Loop Playback entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-5cb17e29) · [NEM · AUD-P07b · Footstep- und Landing-Cues mit Surface und bestätigter Intensität verbinden](#nem-cff70c1c) · [NEM · AUD-P02c · Match-Audio von Counter-Differenzen auf tatsächliche neue Presentation-Events umstellen](#nem-3c13ef57)

**Direkte Folgeaufgaben**  [NEM · AUD-P10f · Nemisis 6v6 Spatial-/Movement-Audio und Consumer-Abnahme durchführen](#nem-253bc594)

**Bestand / Quellcode:** WallLatch und Arc existieren, aktive Boots, Plattformflug, Detach, Mantle und Slide-Loops nicht im aktuellen Mapper.

**Technische Umsetzung:**

- Bestehende WallLatch/Arc-Cues erhalten und fehlende Event-Coverage inventarisieren.
- Slide/Wallrun/Dash/HoloStep/Mantle/Jump als authored SoundEvent-Profile abbilden.
- Start/Sustain/Stop an bestätigte Ability-/Movement-Lifecycle-ID binden.
- Speed/Contact-Parameter kontrolliert aktualisieren und Abbruch/Respawn/Reconciliation ausblenden.
- High-speed Transition- und Loop-Leak-Tests für Training und Match durchführen.

**Abnahme:** AUD-T25, T12–16: genau eine gültige Loop-Instance je Scope, keine Änderung von Movement-Regeln.

**Abhängigkeiten:** ENG · P1 | MOV-09 · Movement Events, Presentation Dedup und Animation-/Audio-Vertrag definieren · NEM · P1 | ANM-05 · ANM-P05e · Nemisis Locomotion-/Traversal-Pose-Policy an Movement States anbinden · ENG · P1 | GPL-08 · GPL-P08a · Typisierte Gameplay Result Events und immutable Commit Batches definieren · ENG · P1 | GPL-05 · GPL-P06a · Allgemeinen Ability Lifecycle mit validierten Activation Results entwickeln · NEM · P1 | GPL-05 · GPL-P06c · Bestehende Movement-Abilities schrittweise an gemeinsamen GPL-Lifecycle anbinden · ENG · P1 | AUD-05 · AUD-P05e · Generational Voice Handles und vollständigen Playback-Lifecycle implementieren · ENG · P1 | AUD-05 · AUD-P05g · Logische Sound Instances und Virtualized Loop Playback entwickeln · NEM · P1 | AUD-07 · AUD-P07b · Footstep- und Landing-Cues mit Surface und bestätigter Intensität verbinden · NEM · P0 | AUD-01 · AUD-P02c · Match-Audio von Counter-Differenzen auf tatsächliche neue Presentation-Events umstellen

**Quellen (Audit-Stand):** [`game/include/nemisis/movement/MovementTech.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/movement/MovementTech.hpp) · [`game/src/player/PlayerAnimation.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerAnimation.cpp) · [`game/src/audio/GameAudio.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/audio/GameAudio.cpp)

**Status:** geplant, keine neue Implementierung oder Abnahme. Audit 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game/UI-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Vor Umsetzung erneut abgleichen.

**Weitere Teilschritte**

- [ ] Bestehende WallLatch/Arc-Cues erhalten und fehlende Event-Coverage inventarisieren <!-- 5ea04fd4-b9a4-5680-a948-aaf1e0eb873e -->
- [ ] Slide/Wallrun/Dash/HoloStep/Mantle/Jump als authored SoundEvent-Profile abbilden <!-- 6c868ddb-91b2-5cc9-92b6-5c8273c015b4 -->
- [ ] Start/Sustain/Stop an bestätigte Ability-/Movement-Lifecycle-ID binden <!-- ec45e41d-8ba2-5116-979a-52aeb0b8ccd5 -->
- [ ] Speed/Contact-Parameter kontrolliert aktualisieren und Abbruch/Respawn/Reconciliation ausblenden <!-- 3e07984c-f612-5814-bc57-2db1a2e8a64b -->
- [ ] High-speed Transition- und Loop-Leak-Tests für Training und Match durchführen <!-- e09f23ec-3940-5a70-90f9-bcfbadce8186 -->

`39d645e1-f83b-5a1d-976b-17917267b75b` · `Nemisis` · `audio` · `AUD-07` · `aaa-plan`
<!-- Nexus 096af4bb-9799-5e52-b93b-d970ba3494e0 | 2026-12-06T16:09:41.713Z | 2026-12-06T16:09:41.713Z -->

<a name="nem-a1fe0df9"></a>

## NEM · P1 | AUD-07 · AUD-P07d · Equipment- und Action-Audio an gemeinsame ANM-/GPL-Timeline anbinden

**Offen** · Priorität `mid` · Stufe 31 · [01 · Nemisis · Development-Liste](../reference/Entwicklung.md)

**Voraussetzungen**  [NEM · ANM-P07c · Pose Library und gemeinsame Equipment Action Timeline integrieren](ANM.md#nem-ecea89c4) · [ENG · GPL-P08a · Typisierte Gameplay Result Events und immutable Commit Batches definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-d1c73144) · [NEM · GPL-P09c · GPL-States und Events in vorhandene Prediction/Reconciliation integrieren](GPL.md#nem-b1abe8d7) · [ENG · GPL-P04c · Individuelle Item Instance IDs und Ownership-State definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-e84dfc0f) · [NEM · GPL-P07d · Gemeinsame Equipment View Models für Menü, HUD und Presentation bereitstellen](GPL.md#nem-a793ab41) · [NEM · AUD-P05d · Synthetische Referenz-Cues und authored Sound Library über AST konsumieren](#nem-665d458e) · [NEM · AUD-P02c · Match-Audio von Counter-Differenzen auf tatsächliche neue Presentation-Events umstellen](#nem-3c13ef57) · [ENG · AUD-P05e · Generational Voice Handles und vollständigen Playback-Lifecycle implementieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-ce4abf24)

**Direkte Folgeaufgaben**  [NEM · AUD-P09f · Entfernte Character Emitter unabhängig von Render Visibility betreiben](#nem-bb737a4c) · [STU · AUD-P10b · Sound Event Designer und Surface-/Action-Mapping authoren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/AUD.md#stu-0c25fcd6) · [NEM · AUD-P10f · Nemisis 6v6 Spatial-/Movement-Audio und Consumer-Abnahme durchführen](#nem-253bc594)

**Bestand / Quellcode:** Aktuell festes WeaponClass-Cue und Reload Start. ANM enthält weitere Action Marker.

**Technische Umsetzung:**

- Action Identity/Phase aus GPL/ANM statt unabhängiger Audio-Timer verwenden.
- SoundEvent Profile über Definitionen und vorhandene Rig/Sockets referenzieren.
- Lokale und entfernte Perspektive als alternative Darstellung desselben Events behandeln.
- Action Cancel, Equip Switch, Reconciliation und Marker-Dedupe prüfen.
- Bestehende virtuelle Equipment- und UI-Rückmeldungen erhalten und Art-Freigabe separat führen.

**Abnahme:** AUD-T12–15, T25, T35: konsistente Action Timeline und keine doppelte Wiedergabe.

**Abhängigkeiten:** NEM · P1 | ANM-07 · ANM-P07c · Pose Library und gemeinsame Equipment Action Timeline integrieren · ENG · P1 | GPL-08 · GPL-P08a · Typisierte Gameplay Result Events und immutable Commit Batches definieren · NEM · P1 | GPL-09 · GPL-P09c · GPL-States und Events in vorhandene Prediction/Reconciliation integrieren · ENG · P0 | GPL-06 · GPL-P04c · Individuelle Item Instance IDs und Ownership-State definieren · NEM · P1 | GPL-06 · GPL-P07d · Gemeinsame Equipment View Models für Menü, HUD und Presentation bereitstellen · NEM · P1 | AUD-04 · AUD-P05d · Synthetische Referenz-Cues und authored Sound Library über AST konsumieren · NEM · P0 | AUD-01 · AUD-P02c · Match-Audio von Counter-Differenzen auf tatsächliche neue Presentation-Events umstellen · ENG · P1 | AUD-05 · AUD-P05e · Generational Voice Handles und vollständigen Playback-Lifecycle implementieren

**Quellen (Audit-Stand):** [`game/src/audio/GameAudio.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/audio/GameAudio.cpp) · [`game/src/player/PlayerAnimation.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerAnimation.cpp) · [`game/src/net/GameAppMatch.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp)

**Status:** geplant, keine neue Implementierung oder Abnahme. Audit 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game/UI-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Vor Umsetzung erneut abgleichen.

**Weitere Teilschritte**

- [ ] Action Identity/Phase aus GPL/ANM statt unabhängiger Audio-Timer verwenden <!-- a2fe5ee6-4eca-598c-8e2e-946c1282d8fa -->
- [ ] SoundEvent Profile über Definitionen und vorhandene Rig/Sockets referenzieren <!-- 6afd9d58-9ec9-5612-b220-ee59684e82cc -->
- [ ] Lokale und entfernte Perspektive als alternative Darstellung desselben Events behandeln <!-- 97f89160-37f2-54bc-b157-0646447b42eb -->
- [ ] Action Cancel, Equip Switch, Reconciliation und Marker-Dedupe prüfen <!-- 0950da8a-d530-56cc-9847-d5b4160cdf41 -->
- [ ] Bestehende virtuelle Equipment- und UI-Rückmeldungen erhalten und Art-Freigabe separat führen <!-- 85fce3b2-ff83-5721-b6bd-1f0893b5f8f6 -->

`a1fe0df9-17f8-5bc6-9340-a1ef28034661` · `Nemisis` · `audio` · `AUD-07` · `aaa-plan`
<!-- Nexus 18959265-5ae6-5270-b71a-622163222fe8 | 2026-12-06T16:09:41.713Z | 2026-12-06T16:09:41.713Z -->

<a name="nem-8bade2f5"></a>

## NEM · P1 | AUD-08 · AUD-P08e · Nysa-/Helion-Raumabschnitt als Acoustic Consumer pilotieren

**Offen** · Priorität `mid` · Stufe 40 · [01 · Nemisis · Development-Liste](../reference/Entwicklung.md)

**Voraussetzungen**  [NEM · WLD-P06f · Nysa als komplexen World-Cell-/Terrain-/Render-Pilot migrieren](WLD.md#nem-10b73d3e) · [NEM · WLD-P09f · Helion als zweiten World-Package- und Multiplayer-Consumer prüfen](WLD.md#nem-d1565fe4) · [ENG · AUD-P08c · Acoustic Rooms, Portals und Reverb Sends integrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-a38439a8) · [ENG · AUD-P08b · Budgetierte Direct Sound-/Occlusion-Queries außerhalb des Audio-Pfads entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-de2be121) · [NEM · AUD-P06d · Lokale Audio-Perspektive aus Camera-/Character-Vertrag publizieren](#nem-58442889)

**Direkte Folgeaufgaben**  [NEM · AUD-P10f · Nemisis 6v6 Spatial-/Movement-Audio und Consumer-Abnahme durchführen](#nem-253bc594)

**Bestand / Quellcode:** Nysa und Helion sind bestehende WLD-Piloten; kein nachgewiesenes Audio Room System.

**Technische Umsetzung:**

- Kleinen realen Raumabschnitt mit offenen/geschlossenen Verbindungen auswählen.
- Akustische Geometry und vorhandene Collision separat prüfen.
- Room Material/Direct Sound/Reverb Profile als authored Daten laden.
- Gameplay-relevante Verständlichkeit bei unterschiedlichen Mixprofilen mit Hörprobanden prüfen.
- Akustische Änderungen getrennt vom Gameplay-World-Fingerprint dokumentieren.

**Abnahme:** AUD-T26–28, T36: tatsächlicher Map-Consumer; keine vollständige Map-Hörabnahme aus Fixture ableiten.

**Abhängigkeiten:** NEM · P1 | WLD-11 · WLD-P06f · Nysa als komplexen World-Cell-/Terrain-/Render-Pilot migrieren · NEM · P1 | WLD-11 · WLD-P09f · Helion als zweiten World-Package- und Multiplayer-Consumer prüfen · ENG · P1 | AUD-08 · AUD-P08c · Acoustic Rooms, Portals und Reverb Sends integrieren · ENG · P1 | AUD-08 · AUD-P08b · Budgetierte Direct Sound-/Occlusion-Queries außerhalb des Audio-Pfads entwickeln · NEM · P1 | AUD-06 · AUD-P06d · Lokale Audio-Perspektive aus Camera-/Character-Vertrag publizieren

**Quellen (Audit-Stand):** [Steam Audio C API](https://valvesoftware.github.io/steam-audio/doc/capi/) · [`game/src/net/GameAppMatch.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp)

**Status:** geplant, keine neue Implementierung oder Abnahme. Audit 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game/UI-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Vor Umsetzung erneut abgleichen.

**Weitere Teilschritte**

- [ ] Kleinen realen Raumabschnitt mit offenen/geschlossenen Verbindungen auswählen <!-- 23f055a2-78e6-5d63-b7aa-d1152866badc -->
- [ ] Akustische Geometry und vorhandene Collision separat prüfen <!-- e7665745-c61f-5bd6-8526-9c4e560ab065 -->
- [ ] Room Material/Direct Sound/Reverb Profile als authored Daten laden <!-- b29e4fe4-6899-5064-a3ab-e0763a0ed3f1 -->
- [ ] Gameplay-relevante Verständlichkeit bei unterschiedlichen Mixprofilen mit Hörprobanden prüfen <!-- bb1339c2-1db8-58db-9448-d7dae8cc21ab -->
- [ ] Akustische Änderungen getrennt vom Gameplay-World-Fingerprint dokumentieren <!-- 129c4701-b6ea-51fd-b822-80b12ad297cb -->

`8bade2f5-affc-5ef5-a933-c678138171ed` · `Nemisis` · `audio` · `AUD-08` · `aaa-plan`
<!-- Nexus 55c8c87f-9170-5e50-a1bc-b4e5692c4a29 | 2026-12-06T16:09:41.713Z | 2026-12-06T16:09:41.713Z -->

<a name="nem-c7563f02"></a>

## NEM · P1 | AUD-09 · AUD-P09c · Datengetriebene Nemisis Map-Ambience-Profile pilotieren

**Offen** · Priorität `mid` · Stufe 38 · [01 · Nemisis · Development-Liste](../reference/Entwicklung.md)

**Voraussetzungen**  [ENG · WLD-P08c · Typed Environment-, Light- und Surface-Regionen als World-Verträge entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/WLD.md#eng-f81f8311) · [NEM · WLD-P08e · Nysa-Biome und Lore Environment Profiles datengetrieben migrieren](WLD.md#nem-bb258076) · [ENG · AUD-P09b · Audio Environment Regions und World Cell Residency anbinden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-b1f52599) · [NEM · AUD-P05d · Synthetische Referenz-Cues und authored Sound Library über AST konsumieren](#nem-665d458e) · [NEM · AUD-P06d · Lokale Audio-Perspektive aus Camera-/Character-Vertrag publizieren](#nem-58442889)

**Direkte Folgeaufgaben**  [NEM · AUD-P10f · Nemisis 6v6 Spatial-/Movement-Audio und Consumer-Abnahme durchführen](#nem-253bc594)

**Bestand / Quellcode:** Sieben Lore-Maps haben Environment-Profile, aber kein allgemeiner Audio Environment Consumer.

**Technische Umsetzung:**

- Nysa und Helion mit bewusst gewählten Ambient Regions pilotieren.
- Vorhandene Day/Night-/Environment-Werte als gemeinsame Parameter verwenden.
- Industrielle, natürliche und wetterbezogene Sounds mit Provenance kuratieren.
- Ambient Gain und Gameplay Cue-Verständlichkeit in Stereo/HRTF getrennt hören.
- Weitere fünf Lore-Map-Profile als offene Sound-Design-Kandidaten inventarisieren.

**Abnahme:** AUD-T27, T30–31, T36: tatsächlicher Consumer, keine erfundenen fertigen Map-Soundtracks.

**Abhängigkeiten:** ENG · P1 | WLD-08 · WLD-P08c · Typed Environment-, Light- und Surface-Regionen als World-Verträge entwickeln · NEM · P1 | WLD-08 · WLD-P08e · Nysa-Biome und Lore Environment Profiles datengetrieben migrieren · ENG · P1 | AUD-09 · AUD-P09b · Audio Environment Regions und World Cell Residency anbinden · NEM · P1 | AUD-04 · AUD-P05d · Synthetische Referenz-Cues und authored Sound Library über AST konsumieren · NEM · P1 | AUD-06 · AUD-P06d · Lokale Audio-Perspektive aus Camera-/Character-Vertrag publizieren

**Quellen (Audit-Stand):** [`game/src/GameApp.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp) · [`game/src/audio/GameAudio.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/audio/GameAudio.cpp)

**Status:** geplant, keine neue Implementierung oder Abnahme. Audit 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game/UI-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Vor Umsetzung erneut abgleichen.

**Weitere Teilschritte**

- [ ] Nysa und Helion mit bewusst gewählten Ambient Regions pilotieren <!-- 0d99929d-bc2d-5c75-8780-3988672e8d42 -->
- [ ] Vorhandene Day/Night-/Environment-Werte als gemeinsame Parameter verwenden <!-- 85795365-c414-59bf-974d-b9109ad285d4 -->
- [ ] Industrielle, natürliche und wetterbezogene Sounds mit Provenance kuratieren <!-- 21c9ec74-5055-54e6-a721-08a1e7baf8a6 -->
- [ ] Ambient Gain und Gameplay Cue-Verständlichkeit in Stereo/HRTF getrennt hören <!-- 205decb8-e912-54a6-b841-7de37db4ff1c -->
- [ ] Weitere fünf Lore-Map-Profile als offene Sound-Design-Kandidaten inventarisieren <!-- c8b94b5f-2d83-5e30-b362-ea21418066c9 -->

`c7563f02-a932-5ec1-854d-934a03d0c546` · `Nemisis` · `audio` · `AUD-09` · `aaa-plan`
<!-- Nexus d148bf0b-9da3-5339-a85a-55e6862258e7 | 2026-12-06T16:09:41.713Z | 2026-12-06T16:09:41.713Z -->

<a name="nem-f3e8315b"></a>

## NEM · P2 | AUD-09 · AUD-P09d · Optionalen Music-/Menu-Audio-Consumer entwickeln und validieren

**Offen** · Priorität `low` · Stufe 37 · [01 · Nemisis · Development-Liste](../reference/Entwicklung.md)

**Voraussetzungen**  [ENG · GPL-P08a · Typisierte Gameplay Result Events und immutable Commit Batches definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/GPL.md#eng-d1c73144) · [ENG · AUD-P09a · Bounded Audio Streaming und Decoder Ring Buffers integrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-d7425744) · [ENG · AUD-P05h · Hierarchische Audio Busse und typisierten DSP Graph entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-71b80897) · [NEM · AUD-P05j · Audio Settings in GameSettings und bestehende Persistenz integrieren](#nem-2632c508)

**Bestand / Quellcode:** Keine Music Runtime nachgewiesen; erst nach Basis-Mixer und Gameplay Audio.

**Technische Umsetzung:**

- Music Bus und Loop/Crossfade-Profile aus gemeinsamen Sound Assets beziehen.
- Menü/Lobby/Match/Result Presentation States konsumieren.
- Streaming und Übergänge samplezeitlich kontrollieren.
- Keine Änderung autoritativer Matchphase durch Audio.
- Rechte, Mute, Device Reopen und lange Streaming-Laufzeit prüfen.

**Abnahme:** AUD-T31–33: Music getrennt vom Gameplay, Produkt-/Sound-Design-Freigabe offen.

**Abhängigkeiten:** ENG · P1 | GPL-08 · GPL-P08a · Typisierte Gameplay Result Events und immutable Commit Batches definieren · ENG · P1 | AUD-09 · AUD-P09a · Bounded Audio Streaming und Decoder Ring Buffers integrieren · ENG · P1 | AUD-05 · AUD-P05h · Hierarchische Audio Busse und typisierten DSP Graph entwickeln · NEM · P1 | AUD-05 · AUD-P05j · Audio Settings in GameSettings und bestehende Persistenz integrieren

**Quellen (Audit-Stand):** [`game/src/audio/GameAudio.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/audio/GameAudio.cpp) · [`game/include/nemisis/settings/GameSettings.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/settings/GameSettings.hpp)

**Status:** geplant, keine neue Implementierung oder Abnahme. Audit 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game/UI-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Vor Umsetzung erneut abgleichen.

**Weitere Teilschritte**

- [ ] Music Bus und Loop/Crossfade-Profile aus gemeinsamen Sound Assets beziehen <!-- be25b5a7-035b-5a46-8799-cb5424fc4d91 -->
- [ ] Menü/Lobby/Match/Result Presentation States konsumieren <!-- 256518a6-c15b-5e42-99f8-7d55dadec99b -->
- [ ] Streaming und Übergänge samplezeitlich kontrollieren <!-- 7bac8cce-934f-54af-bc11-cf6bf044a50e -->
- [ ] Keine Änderung autoritativer Matchphase durch Audio <!-- ea0dfe8e-159f-53ae-8787-b8b20c3263ce -->
- [ ] Rechte, Mute, Device Reopen und lange Streaming-Laufzeit prüfen <!-- 74b41e57-bbdb-5051-8aae-cf884e4caaa3 -->

`f3e8315b-7810-5342-bc5a-4f9377b99489` · `Nemisis` · `audio` · `AUD-09` · `aaa-plan`
<!-- Nexus 921d40ff-0a7d-5b64-9c44-239c1d6dc4be | 2026-12-06T16:09:41.713Z | 2026-12-06T16:09:41.713Z -->

<a name="nem-435c104c"></a>

## NEM · P1 | AUD-10 · AUD-P09e · Remote Audio Events in vorhandene NET-/GPL-Presentation-Verträge integrieren

**Offen** · Priorität `mid` · Stufe 31 · [01 · Nemisis · Development-Liste](../reference/Entwicklung.md)

**Voraussetzungen**  [ENG · Message Delivery Classes und getrennte ACK-Ebenen schneiden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/NET.md#eng-6dc80feb) · [ENG · Fractional Simulation Time und gemeinsame Presentation-/Command-Zeitreferenzen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/NET.md#eng-f8cab6ad) · [NEM · Autoritative Gameplay Event IDs und Prediction-/Feedback-Dedup integrieren](NET.md#nem-281b54ec) · [NEM · NET-P06b · Remote Root, Animation und Equipment auf eine Timeline bringen](NET.md#nem-1a21371b) · [ENG · Network Entity-/Component-Registry und versionierte Owner-/Remote-Schemas](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/NET.md#eng-eeca9008) · [NEM · NET-P08c · Nemisis Match-Snapshots auf generische Replication migrieren](NET.md#nem-8c24caf5) · [NEM · GPL-P09c · GPL-States und Events in vorhandene Prediction/Reconciliation integrieren](GPL.md#nem-b1abe8d7) · [NEM · Match Compatibility Manifest und Ready-/Lifecycle-Integration](NET.md#nem-5f802b07) · [NEM · AUD-P02c · Match-Audio von Counter-Differenzen auf tatsächliche neue Presentation-Events umstellen](#nem-3c13ef57) · [ENG · AUD-P02a · Audio Event Request als typisierten Consumer gemeinsamer Gameplay-Events definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-edc58c6e) · [ENG · AUD-P06a · Listener-/Emitter-Handles und Coordinate Adapter definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-6347fb28)

**Direkte Folgeaufgaben**  [NEM · AUD-P09f · Entfernte Character Emitter unabhängig von Render Visibility betreiben](#nem-bb737a4c) · [NEM · AUD-P09g · Separaten optionalen Voice-Chat-Medienpfad evaluieren](#nem-0a70d43d)

**Bestand / Quellcode:** Remote Pose Codec hat Velocity, Stance, Mode und Counter, aber keinen vollständigen Audio Event Stream.

**Technische Umsetzung:**

- Gemeinsame Event-ID, Source Life, occurredAt, Sound Definition und relevante Parameter aus NET/GPL verwenden.
- Keine PCM-Daten für normale Gameplay-Sounds übertragen.
- Delivery, Relevance und bounded Late-Policy mit NET definieren, keine zusätzliche unnötige Positionsinformation veröffentlichen.
- Snapshot-Loss, Reorder, Counter-Correction und Respawn über bestehenden Relay testen.
- Event-Time und Remote Root-Presentation konsistent halten.

**Abnahme:** AUD-T12–16, T21: gemeinsame Timeline und keine doppelte Replication.

**Abhängigkeiten:** ENG · P0 | NET-03 · Message Delivery Classes und getrennte ACK-Ebenen schneiden · ENG · P0 | NET-04 · Fractional Simulation Time und gemeinsame Presentation-/Command-Zeitreferenzen · NEM · P1 | NET-05 · Autoritative Gameplay Event IDs und Prediction-/Feedback-Dedup integrieren · NEM · P1 | NET-06 · NET-P06b · Remote Root, Animation und Equipment auf eine Timeline bringen · ENG · P1 | NET-07 · Network Entity-/Component-Registry und versionierte Owner-/Remote-Schemas · NEM · P1 | NET-07 · NET-P08c · Nemisis Match-Snapshots auf generische Replication migrieren · NEM · P1 | GPL-09 · GPL-P09c · GPL-States und Events in vorhandene Prediction/Reconciliation integrieren · NEM · P0 | NET-03 · Match Compatibility Manifest und Ready-/Lifecycle-Integration · NEM · P0 | AUD-01 · AUD-P02c · Match-Audio von Counter-Differenzen auf tatsächliche neue Presentation-Events umstellen · ENG · P0 | AUD-01 · AUD-P02a · Audio Event Request als typisierten Consumer gemeinsamer Gameplay-Events definieren · ENG · P1 | AUD-06 · AUD-P06a · Listener-/Emitter-Handles und Coordinate Adapter definieren

**Quellen (Audit-Stand):** [`game/src/net/GameAppMatch.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp) · [`game/src/net/FacilityMatchClient.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatchClient.cpp) · [`game/src/net/FacilityMatchCodec.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatchCodec.cpp)

**Status:** geplant, keine neue Implementierung oder Abnahme. Audit 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game/UI-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Vor Umsetzung erneut abgleichen.

**Weitere Teilschritte**

- [ ] Gemeinsame Event-ID, Source Life, occurredAt, Sound Definition und relevante Parameter aus NET/GPL verwenden <!-- 7bb2d37f-2cc8-52cb-bc8a-ae61900b8743 -->
- [ ] Keine PCM-Daten für normale Gameplay-Sounds übertragen <!-- bb1fbb96-0927-58fe-8a67-ef625f68862b -->
- [ ] Delivery, Relevance und bounded Late-Policy mit NET definieren, keine zusätzliche unnötige Positionsinformation veröffentlichen <!-- 6b99ff11-8636-5c50-8e39-1578c8551248 -->
- [ ] Snapshot-Loss, Reorder, Counter-Correction und Respawn über bestehenden Relay testen <!-- 3a32fe4b-e3c5-5903-a549-f5191a583b0c -->
- [ ] Event-Time und Remote Root-Presentation konsistent halten <!-- 43f8576f-edf0-5e0d-bdf7-2c02fd3857f9 -->

`435c104c-b94a-5bf0-ad63-a0953f1af46d` · `Nemisis` · `audio` · `AUD-10` · `aaa-plan`
<!-- Nexus d9b251f2-1b31-5698-a1a8-e8ccbd9f7773 | 2026-12-06T16:09:41.713Z | 2026-12-06T16:09:41.713Z -->

<a name="nem-bb737a4c"></a>

## NEM · P1 | AUD-10 · AUD-P09f · Entfernte Character Emitter unabhängig von Render Visibility betreiben

**Offen** · Priorität `mid` · Stufe 33 · [01 · Nemisis · Development-Liste](../reference/Entwicklung.md)

**Voraussetzungen**  [NEM · NET-P06b · Remote Root, Animation und Equipment auf eine Timeline bringen](NET.md#nem-1a21371b) · [NEM · ANM-P09b · ANM Consumer der gemeinsamen NET Presentation Timeline implementieren](ANM.md#nem-64f89cf9) · [NEM · AUD-P09e · Remote Audio Events in vorhandene NET-/GPL-Presentation-Verträge integrieren](#nem-435c104c) · [ENG · AUD-P06b · Stereo Spatializer und validierte räumliche Sound Profiles entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-4f4921e3) · [NEM · AUD-P07b · Footstep- und Landing-Cues mit Surface und bestätigter Intensität verbinden](#nem-cff70c1c) · [NEM · AUD-P07d · Equipment- und Action-Audio an gemeinsame ANM-/GPL-Timeline anbinden](#nem-a1fe0df9)

**Direkte Folgeaufgaben**  [NEM · AUD-P10f · Nemisis 6v6 Spatial-/Movement-Audio und Consumer-Abnahme durchführen](#nem-253bc594)

**Bestand / Quellcode:** updateRemoteMatchPoses verarbeitet Camera Cone und Pose Cadence, keine Audio Submission pro Remote Entity.

**Technische Umsetzung:**

- Remote Emitter Owner und Life aus gültiger NET Presentation Identity binden.
- Position aus gemeinsamem interpoliertem Root und geeigneten bestätigten Kontaktparametern beziehen.
- Logische Audio Events unabhängig von Skinning/Camera Cone fortschreiben.
- Audio-Relevance und lokale/entfernte Perspective-Policy mit Gameplay/NET abstimmen.
- Hidden/visible, 15/30-Hz Pose Cadence und zwölf Actors in Offline/Device-Fixtures prüfen.

**Abnahme:** AUD-T21–25, T36: Audio unabhängig von Render LOD, kein unzulässiger Informationsgewinn gegenüber vereinbarter Spielregel.

**Abhängigkeiten:** NEM · P1 | NET-06 · NET-P06b · Remote Root, Animation und Equipment auf eine Timeline bringen · NEM · P1 | ANM-09 · ANM-P09b · ANM Consumer der gemeinsamen NET Presentation Timeline implementieren · NEM · P1 | AUD-10 · AUD-P09e · Remote Audio Events in vorhandene NET-/GPL-Presentation-Verträge integrieren · ENG · P1 | AUD-06 · AUD-P06b · Stereo Spatializer und validierte räumliche Sound Profiles entwickeln · NEM · P1 | AUD-07 · AUD-P07b · Footstep- und Landing-Cues mit Surface und bestätigter Intensität verbinden · NEM · P1 | AUD-07 · AUD-P07d · Equipment- und Action-Audio an gemeinsame ANM-/GPL-Timeline anbinden

**Quellen (Audit-Stand):** [`game/src/net/GameAppMatch.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp) · [`game/src/net/FacilityMatchCodec.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatchCodec.cpp) · [`game/src/player/PlayerAnimation.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerAnimation.cpp)

**Status:** geplant, keine neue Implementierung oder Abnahme. Audit 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game/UI-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Vor Umsetzung erneut abgleichen.

**Weitere Teilschritte**

- [ ] Remote Emitter Owner und Life aus gültiger NET Presentation Identity binden <!-- bda5b4c2-40f9-5071-8141-c526bc53b7a2 -->
- [ ] Position aus gemeinsamem interpoliertem Root und geeigneten bestätigten Kontaktparametern beziehen <!-- 868934a8-4259-5561-8d11-57466d8e5071 -->
- [ ] Logische Audio Events unabhängig von Skinning/Camera Cone fortschreiben <!-- 1a5b4d73-e455-5e8d-b557-ad8921aea8e7 -->
- [ ] Audio-Relevance und lokale/entfernte Perspective-Policy mit Gameplay/NET abstimmen <!-- 28365b45-873a-57f0-b66b-4a03406949ea -->
- [ ] Hidden/visible, 15/30-Hz Pose Cadence und zwölf Actors in Offline/Device-Fixtures prüfen <!-- a2813fdd-f3ef-5aca-ad2b-1947f773f66c -->

`bb737a4c-bc8b-52c9-a18b-5ef472321247` · `Nemisis` · `audio` · `AUD-10` · `aaa-plan`
<!-- Nexus 5a0d9bec-52e4-521c-a968-df5828ae14ae | 2026-12-06T16:09:41.713Z | 2026-12-06T16:09:41.713Z -->

<a name="nem-0a70d43d"></a>

## NEM · P2 | AUD-10 · AUD-P09g · Separaten optionalen Voice-Chat-Medienpfad evaluieren

**Offen** · Priorität `low` · Stufe 32 · [01 · Nemisis · Development-Liste](../reference/Entwicklung.md)

**Voraussetzungen**  [ENG · Message Delivery Classes und getrennte ACK-Ebenen schneiden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/NET.md#eng-6dc80feb) · [ENG · Geschützte Session-, Connection- und Epoch-Verträge integrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/NET.md#eng-19ca9db9) · [ENG · Connection Quality, Send Pacing und adaptive Snapshot Budgets](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/NET.md#eng-c46aafb8) · [ENG · AUD-P04d · Audio Device State Machine und Formatwechsel im neuen Backend integrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-96bee80a) · [ENG · AUD-P05h · Hierarchische Audio Busse und typisierten DSP Graph entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-71b80897) · [NEM · AUD-P09e · Remote Audio Events in vorhandene NET-/GPL-Presentation-Verträge integrieren](#nem-435c104c)

**Bestand / Quellcode:** Voice Chat nicht nachgewiesen; eigener späterer Medienpfad, kein verpflichtendes Match-Feature.

**Technische Umsetzung:**

- Scope und Produktfreigabe für Team Voice, Push-to-Talk, sichtbare Capture-Anzeige und individuelle Mutes klären.
- Opus-Pin, Codec-Budget, Jitter Buffer, PLC/FEC und getrennte Delivery-Policy evaluieren.
- Nur erlaubte Capture und geschützte Session/Team-Routing-Verträge verwenden.
- Block/Report, Datenschutz, Aufbewahrung und Moderation als Freigabegates dokumentieren.
- Offline/Loopback- und Netzwerk-Impairment-Pilot ohne unbemerkte Aufnahme durchführen.

**Abnahme:** Optionale R&D-Abnahme, keine Voice-Chat-Freigabe als Bedingung für reguläre Audio-Production Acceptance.

**Abhängigkeiten:** ENG · P0 | NET-03 · Message Delivery Classes und getrennte ACK-Ebenen schneiden · ENG · P1 | NET-03 · Geschützte Session-, Connection- und Epoch-Verträge integrieren · ENG · P1 | NET-08 · Connection Quality, Send Pacing und adaptive Snapshot Budgets · ENG · P0 | AUD-03 · AUD-P04d · Audio Device State Machine und Formatwechsel im neuen Backend integrieren · ENG · P1 | AUD-05 · AUD-P05h · Hierarchische Audio Busse und typisierten DSP Graph entwickeln · NEM · P1 | AUD-10 · AUD-P09e · Remote Audio Events in vorhandene NET-/GPL-Presentation-Verträge integrieren

**Quellen (Audit-Stand):** [Opus](https://opus-codec.org/) · [miniaudio Manual](https://miniaud.io/docs/manual/)

**Status:** geplant, keine neue Implementierung oder Abnahme. Audit 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game/UI-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Vor Umsetzung erneut abgleichen.

**Weitere Teilschritte**

- [ ] Scope und Produktfreigabe für Team Voice, Push-to-Talk, sichtbare Capture-Anzeige und individuelle Mutes klären <!-- 0064bc6e-a4f1-5ff1-bf0a-e02126dde927 -->
- [ ] Opus-Pin, Codec-Budget, Jitter Buffer, PLC/FEC und getrennte Delivery-Policy evaluieren <!-- 371d9821-83dd-5fb1-ab4b-25cad6c74f32 -->
- [ ] Nur erlaubte Capture und geschützte Session/Team-Routing-Verträge verwenden <!-- 65b7be1a-9072-54d0-bc2f-981b259cf944 -->
- [ ] Block/Report, Datenschutz, Aufbewahrung und Moderation als Freigabegates dokumentieren <!-- e2549a52-8012-53a3-b033-0658ff01ab70 -->
- [ ] Offline/Loopback- und Netzwerk-Impairment-Pilot ohne unbemerkte Aufnahme durchführen <!-- 73c250da-a825-5d6f-afeb-c54aafaae2a4 -->

`0a70d43d-b05a-558f-b3a1-c810b9ff9755` · `Nemisis` · `audio` · `AUD-10` · `aaa-plan`
<!-- Nexus 0d6ee0a0-c59d-5b8d-a089-9a78f2d35c8c | 2026-12-06T16:09:41.713Z | 2026-12-06T16:09:41.713Z -->

<a name="nem-253bc594"></a>

## NEM · P0 | AUD-12 · AUD-P10f · Nemisis 6v6 Spatial-/Movement-Audio und Consumer-Abnahme durchführen

**Offen** · Priorität `high` · Stufe 41 · [01 · Nemisis · Development-Liste](../reference/Entwicklung.md)

**Voraussetzungen**  [NEM · Movement Production Acceptance mit Input-, Camera-, Match- und Owner-Gates abnehmen](MOV.md#nem-9c8f3d71) · [NEM · NET-P10a · Bestehenden UDP-Impairment-Relay für reproduzierbare Profile ausbauen](NET.md#nem-ef396702) · [NEM · NET-P01 · Historische 6v6-Baseline mit heutiger Revision wiederholen](NET.md#nem-801e51af) · [NEM · WLD-P10b · Nemisis World- und 6v6-Consumer-Acceptance abnehmen](WLD.md#nem-8903ddff) · [NEM · NET-P10d · Match/WAN/Fairness- und Langzeit-Abnahme durchführen](NET.md#nem-ab36ad4a) · [ENG · AUD-P01d · Audio Engine Contract-, Device- und Real-time-Soak-Gates abnehmen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-0ddfb433) · [NEM · AUD-P09f · Entfernte Character Emitter unabhängig von Render Visibility betreiben](#nem-bb737a4c) · [NEM · AUD-P07c · Movement-Abilities und kontinuierliche Surface Loops konsumieren](#nem-39d645e1) · [NEM · AUD-P07d · Equipment- und Action-Audio an gemeinsame ANM-/GPL-Timeline anbinden](#nem-a1fe0df9) · [NEM · AUD-P09c · Datengetriebene Nemisis Map-Ambience-Profile pilotieren](#nem-c7563f02) · [NEM · AUD-P05j · Audio Settings in GameSettings und bestehende Persistenz integrieren](#nem-2632c508) · [NEM · AUD-P08e · Nysa-/Helion-Raumabschnitt als Acoustic Consumer pilotieren](#nem-8bade2f5)

**Direkte Folgeaufgaben**  [STU · AUD-P10g · Audio Studio-to-Game-Roundtrip und native Owner-Abnahme durchführen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/AUD.md#stu-9c036666)

**Bestand / Quellcode:** Aktuell keine allgemeine Remote Spatial Audio oder tatsächliche Hörabnahme nachgewiesen.

**Technische Umsetzung:**

- Training/1v1/6v6 und Hidden/Visible Actors mit gleicher Event History vergleichen.
- 60/120/128-Hz Evaluationsprofile und Frame-Hitches mit NET Relay prüfen.
- Local predicted/confirmed, Respawn, Map Change und Surface/Ability Loops testen.
- P99 CPU-Budgets, DSP Block-Zeit, Drop/Underrun und physische Latenz auf definierter Referenzhardware erfassen.
- Stereo/HRTF-Hörtests und Owner-/Accessibility-/Fairness-Abnahme separat dokumentieren.

**Abnahme:** AUD-T21–28, T33–36: tatsächliche Spielabnahme; 165 FPS nicht aus Audiobudget ableiten.

**Abhängigkeiten:** NEM · P0 | MOV-11 · Movement Production Acceptance mit Input-, Camera-, Match- und Owner-Gates abnehmen · NEM · P0 | NET-11 · NET-P10a · Bestehenden UDP-Impairment-Relay für reproduzierbare Profile ausbauen · NEM · P0 | NET-00 · NET-P01 · Historische 6v6-Baseline mit heutiger Revision wiederholen · NEM · P0 | WLD-12 · WLD-P10b · Nemisis World- und 6v6-Consumer-Acceptance abnehmen · NEM · P0 | NET-12 · NET-P10d · Match/WAN/Fairness- und Langzeit-Abnahme durchführen · ENG · P0 | AUD-12 · AUD-P01d · Audio Engine Contract-, Device- und Real-time-Soak-Gates abnehmen · NEM · P1 | AUD-10 · AUD-P09f · Entfernte Character Emitter unabhängig von Render Visibility betreiben · NEM · P1 | AUD-07 · AUD-P07c · Movement-Abilities und kontinuierliche Surface Loops konsumieren · NEM · P1 | AUD-07 · AUD-P07d · Equipment- und Action-Audio an gemeinsame ANM-/GPL-Timeline anbinden · NEM · P1 | AUD-09 · AUD-P09c · Datengetriebene Nemisis Map-Ambience-Profile pilotieren · NEM · P1 | AUD-05 · AUD-P05j · Audio Settings in GameSettings und bestehende Persistenz integrieren · NEM · P1 | AUD-08 · AUD-P08e · Nysa-/Helion-Raumabschnitt als Acoustic Consumer pilotieren

**Quellen (Audit-Stand):** [`game/src/net/GameAppMatch.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp) · [`game/src/GameApp.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp) · [`tests/game_audio_tests.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/game_audio_tests.cpp) · [CI Ubuntu Job 145109750763](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905805/job/145109750763) · [CI Windows Job 145109750548](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905805/job/145109750548)

**Status:** geplant, keine neue Implementierung oder Abnahme. Audit 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · Game/UI-Pin `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Vor Umsetzung erneut abgleichen.

**Weitere Teilschritte**

- [ ] Training/1v1/6v6 und Hidden/Visible Actors mit gleicher Event History vergleichen <!-- d69bcd08-dcfd-5a03-be43-7faf9baafe98 -->
- [ ] 60/120/128-Hz Evaluationsprofile und Frame-Hitches mit NET Relay prüfen <!-- bf0db1d7-ca27-5c63-8d3d-a11e9be18baa -->
- [ ] Local predicted/confirmed, Respawn, Map Change und Surface/Ability Loops testen <!-- dd863597-9d92-5fce-a2e3-caef67dc2173 -->
- [ ] P99 CPU-Budgets, DSP Block-Zeit, Drop/Underrun und physische Latenz auf definierter Referenzhardware erfassen <!-- 1a9c5e14-b72c-56cc-9033-5df3220f0178 -->
- [ ] Stereo/HRTF-Hörtests und Owner-/Accessibility-/Fairness-Abnahme separat dokumentieren <!-- e480e241-f31e-5f59-96c2-706f67b45fb5 -->

`253bc594-2acc-51eb-b523-fce66f95b81a` · `Nemisis` · `audio` · `AUD-12` · `aaa-plan`
<!-- Nexus 47b887e0-3b78-53f7-9c0b-657be1a18fc0 | 2026-12-06T16:09:41.713Z | 2026-12-06T16:09:41.713Z -->
