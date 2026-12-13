# 🎮 Bugregister · Nemisis · Teil 2

[Gemeinsame Integration](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/README.md) · [NovaCore Engine](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/README.md) · [Nemisis](../README.md) · [NovaCore Studio](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/README.md)

Nexus-Export vom 12. Dezember 2026 · [Aktueller Abgleich](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/README.md)

Datierte Messwerte und Fortschrittsanzeigen gelten für den jeweiligen Quellstand. Die verlinkten Aufgaben enthalten die Voraussetzungen und Abnahmekriterien.

<!-- Nexus note d08f45f1-154e-5737-b769-1c63ad0ba525 · 2026-12-07T09:36:04.950Z -->

[Teil 1](Befunde.md) · **Teil 2**

- [🎧 AUD · Bugtracking & konkrete Prüfrisiken](#kapitel-16)
- [🐛 STU · Prüfrisiken und Codebefunde · Nemisis](#kapitel-17)

<a name="kapitel-16"></a>

## 🎧 AUD · Bugtracking & konkrete Prüfrisiken

**Geplant** **Audit 06.12.2026**

> **⚠️ Einordnung**
>
> Direkte Codebefunde und daraus abgeleitete Prüfrisiken; noch keine neu reproduzierten hörbaren Fehler. P0/P1/P2 sind vorgeschlagene Engineering-Prioritäten. Vollständiges Register in Novacore/Notes/03-Bugtracking.md.

- **AUD-Befunde gesamt** · 24
- **Relevante Befunde in dieser Note** · 22
- **Neu ausgeführte Repros** · 0

---

### AUD-F01 · Kurze monophone PCM-Ausgabe

**P0** **Prüfung offen**

**Ist / Nachweis:** AudioOutput::play akzeptiert nur S16-Mono bei 24 kHz und maximal 24.000 Samples; kein Clip- oder Voice-Handle.

**Repro / Testidee:** Offline Fixture mit leerem, 24.000- und 24.001-Sample-Clip; verschiedene Quellformate und Loop-Anforderung gegen aktuelle API prüfen.

**Soll / Lösung:** AudioEngine-Fassade mit validiertem Format, Backend Adapter, individuellen Voices und Null-/Offline-Consumer; vorhandene Ausgabe als Referenz.

**Regression:** AUD-T01, AUD-T02, AUD-T05, AUD-T09.

- [ ] Repro auf exakter Revision ausführen
- [ ] Ist/Soll und Trace dokumentieren
- [ ] Fix/Consumer-Test und Abnahme belegen

↳ [ENG · P0 · AUD-02 · AUD-P03c · Allgemeine AudioEngine-Fassade und Null-/Offline-Backend bereitstellen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-9ef30fbf)
AUD-T01–05, T09: optionale Audio-Hardware, stabile Fassade, kein SDL-/SDK-Typ im Gameplay.

↳ [ENG · P0 · AUD-02 · AUD-P03b · SDL-Referenz und miniaudio-Backend-Piloten vergleichen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-db361d92)
Backend-Entscheidung mit AUD-T01–05, T32, T34 und nachvollziehbaren Messwerten, nicht Paketpräsenz.

↳ [ENG · P1 · AUD-05 · AUD-P05e · Generational Voice Handles und vollständigen Playback-Lifecycle implementieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-ce4abf24)
AUD-T08–10, T15: kontrolliertes individuelles Playback ohne stale handles.

**Quelle:** [`engine/include/novacore/platform/AudioOutput.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/platform/AudioOutput.hpp) · [`engine/src/platform/AudioOutput.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/platform/AudioOutput.cpp) · [`game/include/nemisis/audio/GameAudio.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/audio/GameAudio.hpp) · [`CMakeLists.txt`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/CMakeLists.txt) · [`vcpkg.json`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/vcpkg.json) · [`docs/integrations/README.md`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/docs/integrations/README.md)

---

### AUD-F02 · Nur vier SDL Voices / strikte Priorität

**P0** **Prüfung offen**

**Ist / Nachweis:** Bei belegtem Pool nimmt der Algorithmus nur eine Voice mit strikt kleinerer Priority; gleiche Priorität wird verworfen.

**Repro / Testidee:** Vier 1-s-Testclips, danach gleich- und höherpriorisierte Anfrage; Device Dummy und physisch getrennt testen.

**Soll / Lösung:** Explizite Admission Results, Gruppenlimits, Reserven und deterministische Tie-break-Policy; 32/64/128 physische Voices nur als Kandidaten.

**Regression:** AUD-T06, AUD-T07.

- [ ] Repro auf exakter Revision ausführen
- [ ] Ist/Soll und Trace dokumentieren
- [ ] Fix/Consumer-Test und Abnahme belegen

↳ [ENG · P0 · AUD-01 · AUD-P03a · Bestehenden SDL-Voice-Pfad gegen falsche Idle-Erkennung und harte Preemption absichern](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-e14bd59e)
AUD-T06–09: klare Admission-Resultate, keine falsche Behauptung über hörbares Ende.

↳ [ENG · P1 · AUD-05 · AUD-P05f · Voice Admission, Concurrency Groups und kontrolliertes Stealing entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-5fc1c954)
AUD-T06–10, T34: nachvollziehbare bounded Voice Selection, keine Fairnessänderung durch bloße Quality-Stufe.

**Quelle:** [`engine/src/platform/AudioOutput.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/platform/AudioOutput.cpp) · [`engine/include/novacore/platform/AudioOutput.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/platform/AudioOutput.hpp) · [SDL_GetAudioStreamQueued](https://wiki.libsdl.org/SDL3/SDL_GetAudioStreamQueued) · [SDL_ClearAudioStream](https://wiki.libsdl.org/SDL3/SDL_ClearAudioStream) · [`tests/game_audio_tests.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/game_audio_tests.cpp) · [`game/src/audio/GameAudio.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/audio/GameAudio.cpp)

---

### AUD-F05 · Bitset verliert Event-Details

**P0** **Prüfung offen**

**Ist / Nachweis:** collectCues gibt bitset<12> zurück; mehrere gleiche Cues kollabieren, Position/Source/Seite/Timing fehlen.

**Repro / Testidee:** Zwei unterschiedliche Footstep-Events und derselbe Landing-Kontakt über PHY und ANM im gleichen Tick einspeisen.

**Soll / Lösung:** Individuelle gemeinsame Event-Identität beibehalten, nur semantisch identisches Ereignis deduplizieren.

**Regression:** AUD-T11, AUD-T12, AUD-T22.

- [ ] Repro auf exakter Revision ausführen
- [ ] Ist/Soll und Trace dokumentieren
- [ ] Fix/Consumer-Test und Abnahme belegen

↳ [ENG · P0 · AUD-01 · AUD-P02a · Audio Event Request als typisierten Consumer gemeinsamer Gameplay-Events definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-edc58c6e)
AUD-T11–16: eindeutige Event-Identität, kein zweiter Gameplay-Event-Bus.

↳ [NEM · P0 · AUD-01 · AUD-P02b · Lokalen Cue Mapper auf echte Event-Identitäten migrieren](../tasks/AUD.md#nem-f58ae0fd)
AUD-T01, T11–12, T22–24: Referenzverhalten erhalten, Datenverlust entfernt.

**Quelle:** [`game/include/nemisis/audio/GameAudio.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/audio/GameAudio.hpp) · [`game/src/audio/GameAudio.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/audio/GameAudio.cpp) · [`game/src/player/PlayerAnimation.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerAnimation.cpp) · [`game/src/GameApp.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp) · [`tests/game_audio_tests.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/game_audio_tests.cpp)

---

### AUD-F06 · Dedup nur lastTick und Dry Latch

**P0** **Prüfung offen**

**Ist / Nachweis:** CueHistory speichert lastTick und dryLatched. input.tick<=lastTick wird ignoriert; kein Entity-, Life- oder Event-Kontext.

**Repro / Testidee:** Mehrere Source IDs im selben Tick, verspätete Events, Respawn und Reconciliation bei identischer Ticknummer testen.

**Soll / Lösung:** NET/GPL/MOV Event Identity und begrenzte History übernehmen; Dry-Latch-Policy als bisherigen Vertrag erhalten.

**Regression:** AUD-T11, AUD-T12, AUD-T13, AUD-T15.

- [ ] Repro auf exakter Revision ausführen
- [ ] Ist/Soll und Trace dokumentieren
- [ ] Fix/Consumer-Test und Abnahme belegen

↳ [ENG · P0 · AUD-01 · AUD-P02a · Audio Event Request als typisierten Consumer gemeinsamer Gameplay-Events definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-edc58c6e)
AUD-T11–16: eindeutige Event-Identität, kein zweiter Gameplay-Event-Bus.

↳ [NEM · P0 · AUD-01 · AUD-P02c · Match-Audio von Counter-Differenzen auf tatsächliche neue Presentation-Events umstellen](../tasks/AUD.md#nem-3c13ef57)
AUD-T12–15: keine doppelten oder aus Reconciliation erfundenen Cues.

↳ [NEM · P0 · AUD-01 · AUD-P02d · Audio-World-/Life-Reset und alte Voice-Lifetimes kontrollieren](../tasks/AUD.md#nem-7ed6d641)
AUD-T15: kein unbeabsichtigter alter World-/Life-Sound nach Wechsel.

**Quelle:** [`game/include/nemisis/audio/GameAudio.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/audio/GameAudio.hpp) · [`game/src/audio/GameAudio.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/audio/GameAudio.cpp) · [`game/src/player/PlayerAnimation.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerAnimation.cpp) · [`game/src/net/GameAppMatch.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp) · [`game/src/net/FacilityMatchClient.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatchClient.cpp) · [`game/src/net/FacilityMatchCodec.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatchCodec.cpp)

---

### AUD-F07 · Match rekonstruiert Audio aus State-Differenzen

**P0** **Prüfung offen**

**Ist / Nachweis:** Local nutzt echtes FireResult; Match vergleicht shotIndex, reloading, confirmed.hits und score; dryFire wird dort nicht gesetzt. FacilityMatchClient rekonstruiert pending commands.

**Repro / Testidee:** Snapshot-Korrektur, Counter-Sprung, Wechsel der aktiven Definition, alte Life und echtes neues Result getrennt auslösen.

**Soll / Lösung:** Nur neue Prediction Events bzw. bestätigte Results publizieren, Replay stumm rekonstruieren; Match Dry Feedback explizit entscheiden.

**Regression:** AUD-T13, AUD-T14, AUD-T15.

- [ ] Repro auf exakter Revision ausführen
- [ ] Ist/Soll und Trace dokumentieren
- [ ] Fix/Consumer-Test und Abnahme belegen

↳ [NEM · P0 · AUD-00 · AUD-P01b · Lokale und Match-Audio-Cues und Replay-Differenzen inventarisieren](../tasks/AUD.md#nem-d40a32e9)
AUD-T11–16, T21–25: konkrete Trace-Fixtures mit erwarteten Event-IDs und Status.

↳ [NEM · P0 · AUD-01 · AUD-P02c · Match-Audio von Counter-Differenzen auf tatsächliche neue Presentation-Events umstellen](../tasks/AUD.md#nem-3c13ef57)
AUD-T12–15: keine doppelten oder aus Reconciliation erfundenen Cues.

↳ [NEM · P1 · AUD-10 · AUD-P09e · Remote Audio Events in vorhandene NET-/GPL-Presentation-Verträge integrieren](../tasks/AUD.md#nem-435c104c)
AUD-T12–16, T21: gemeinsame Timeline und keine doppelte Replication.

**Quelle:** [`game/src/audio/GameAudio.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/audio/GameAudio.cpp) · [`game/include/nemisis/audio/GameAudio.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/audio/GameAudio.hpp) · [`game/src/GameApp.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp) · [`game/src/net/GameAppMatch.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp) · [`game/src/net/FacilityMatchClient.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatchClient.cpp) · [`game/src/player/PlayerAnimation.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerAnimation.cpp) · [`tests/game_audio_tests.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/game_audio_tests.cpp)

---

### AUD-F08 · Keine Remote Character Audio-Ausgabe

**P0** **Prüfung offen**

**Ist / Nachweis:** updateRemoteMatchPoses erkennt Remote Counter und aktualisiert Pose, übergibt jedoch keinen räumlichen Audio-Event pro Remote Entity.

**Repro / Testidee:** Entfernten Actor innerhalb und außerhalb Camera Cone mit derselben gültigen Event-History beobachten.

**Soll / Lösung:** NET Presentation Sample + separate Audio-Relevance/Emitter-Lifetime; kein PCM für normale Gameplay Events, keine Render-Cone-Abhängigkeit.

**Regression:** AUD-T21, AUD-T36.

- [ ] Repro auf exakter Revision ausführen
- [ ] Ist/Soll und Trace dokumentieren
- [ ] Fix/Consumer-Test und Abnahme belegen

↳ [NEM · P1 · AUD-10 · AUD-P09e · Remote Audio Events in vorhandene NET-/GPL-Presentation-Verträge integrieren](../tasks/AUD.md#nem-435c104c)
AUD-T12–16, T21: gemeinsame Timeline und keine doppelte Replication.

↳ [NEM · P1 · AUD-10 · AUD-P09f · Entfernte Character Emitter unabhängig von Render Visibility betreiben](../tasks/AUD.md#nem-bb737a4c)
AUD-T21–25, T36: Audio unabhängig von Render LOD, kein unzulässiger Informationsgewinn gegenüber vereinbarter Spielregel.

**Quelle:** [`game/src/net/GameAppMatch.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp) · [`game/src/net/FacilityMatchClient.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatchClient.cpp) · [`game/src/net/FacilityMatchCodec.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatchCodec.cpp) · [`game/src/player/PlayerAnimation.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerAnimation.cpp)

---

### AUD-F09 · Device Failure beendet Audio

**P0** **Prüfung offen**

**Ist / Nachweis:** AudioOutput::play schließt bei Queue-/Put-/Flush-Fehler das gesamte Playback. GameApp öffnet beim Startup; keine aktive Retry-Runtime gefunden.

**Repro / Testidee:** Fehler an jeder SDL-Stufe und Device Removal im Testbackend injizieren; Status nach Recovery prüfen.

**Soll / Lösung:** Device-State-Machine, kontrollierter Reopen außerhalb Callback, resident Assets erhalten, abgelaufene One-shots nicht nachholen.

**Regression:** AUD-T03, AUD-T04, AUD-T05, AUD-T15.

- [ ] Repro auf exakter Revision ausführen
- [ ] Ist/Soll und Trace dokumentieren
- [ ] Fix/Consumer-Test und Abnahme belegen

↳ [ENG · P0 · AUD-01 · AUD-P04a · Device Failure und sicheren SDL-Startup-/Shutdown-Vertrag härten](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-6fe64d77)
AUD-T02–05: kontrollierter Ausfall und Recovery; kein blockierender Retry im Tick.

↳ [ENG · P0 · AUD-03 · AUD-P04d · Audio Device State Machine und Formatwechsel im neuen Backend integrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-96bee80a)
AUD-T03–05, T15: reproduzierbare Recovery ohne Hänger oder Replay alter One-shots.

**Quelle:** [`engine/src/platform/AudioOutput.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/platform/AudioOutput.cpp) · [`engine/include/novacore/platform/AudioOutput.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/platform/AudioOutput.hpp) · [`game/src/GameApp.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp) · [SDL_GetAudioDeviceFormat](https://wiki.libsdl.org/SDL3/SDL_GetAudioDeviceFormat) · [SDL_OpenAudioDevice](https://wiki.libsdl.org/SDL3/SDL_OpenAudioDevice)

---

### AUD-F10 · Gameplay Tick ruft Device-Operationen direkt auf

**P0** **Prüfung offen**

**Ist / Nachweis:** onTick -> play -> GetQueued/Clear/Put/Flush auf App-Thread; keine getrennte samplebasierte Command Queue.

**Repro / Testidee:** Fixed-Step Catch-up und langsam antwortendes Testbackend; Tick-Zeit und Audio-Schedule trace getrennt erfassen.

**Soll / Lösung:** Bounded Commands, Echtzeit-Ownership, Sample Clock; keine blockierenden Device-/IO-Operationen im Tick/Callback.

**Regression:** AUD-T16, AUD-T34.

- [ ] Repro auf exakter Revision ausführen
- [ ] Ist/Soll und Trace dokumentieren
- [ ] Fix/Consumer-Test und Abnahme belegen

↳ [ENG · P0 · AUD-03 · AUD-P04b · Sample Clock und blockgenaues Audio Scheduling entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-6f69b357)
AUD-T05, T16, T34: kein Gameplay-Zeitdrift, reproduzierbare Sample Scheduling Resultate.

↳ [ENG · P0 · AUD-03 · AUD-P04c · Bounded Audio Command Queue und Echtzeit-Ownership umsetzen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-0e6f016a)
AUD-T16, T34: bounded Workload, keine Blockierung der autoritativen Simulation durch Mixer.

**Quelle:** [`engine/src/platform/AudioOutput.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/platform/AudioOutput.cpp) · [`game/src/GameApp.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp) · [`game/src/net/FacilityMatchClient.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatchClient.cpp) · [SDL_GetAudioDeviceFormat](https://wiki.libsdl.org/SDL3/SDL_GetAudioDeviceFormat) · [`game/src/audio/GameAudio.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/audio/GameAudio.cpp)

---

### AUD-F11 · Footstep ohne Surface Mapping

**P1** **Prüfung offen**

**Ist / Nachweis:** Beide Footstep-Marker werden Cue::Step; Greybox/PHY Ground-ID existiert, wird nicht an Audio gereicht.

**Repro / Testidee:** Gleiche Gait-Kontakte auf zwei explizit unterschiedlichen SurfaceType-Fixtures.

**Soll / Lösung:** Gemeinsame AST/PHY/WLD SurfaceTypeId und per-Contact Audio Profile; keine Ableitung aus bloßer Visual Roughness oder SurfaceKind.

**Regression:** AUD-T22, AUD-T23.

- [ ] Repro auf exakter Revision ausführen
- [ ] Ist/Soll und Trace dokumentieren
- [ ] Fix/Consumer-Test und Abnahme belegen

↳ [ENG · P1 · AUD-07 · AUD-P07a · Gemeinsamen Surface-Audio-Contact-Vertrag definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-28b309d9)
AUD-T22–24: korrekte gemeinsame Surface Identity, kein Audio-eigener Physics State.

↳ [NEM · P1 · AUD-07 · AUD-P07b · Footstep- und Landing-Cues mit Surface und bestätigter Intensität verbinden](../tasks/AUD.md#nem-cff70c1c)
AUD-T22–24: bestätigte Kontakte stimmen mit Audio-Event und Surface überein.

**Quelle:** [`engine/include/novacore/physics/CharacterController.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/physics/CharacterController.hpp) · [`game/include/nemisis/dev/GreyboxCollision.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/dev/GreyboxCollision.hpp) · [`game/src/movement/FacilityMotor.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/movement/FacilityMotor.cpp) · [`game/src/player/PlayerAnimation.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerAnimation.cpp) · [`game/src/audio/GameAudio.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/audio/GameAudio.cpp) · [`game/include/nemisis/player/PlayerAnimation.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/player/PlayerAnimation.hpp)

---

### AUD-F12 · Contact Weight/Impact wird nicht konsumiert

**P1** **Prüfung offen**

**Ist / Nachweis:** Step Marker weight >0,02 ist Gate, Landing Marker/landedThisTick setzt Land-Bit; Gewicht ändert Clip/Gain nicht.

**Repro / Testidee:** Kontaktmarker mit 0, 0,02, 0,5 und 1; Landings mit unterschiedlichen bestätigten Impact-Parametern.

**Soll / Lösung:** Validierte Intensität und geeignete authored Soundparameter, PHY/MOV Impact vor Velocity-Korrektur erhalten.

**Regression:** AUD-T23, AUD-T24.

- [ ] Repro auf exakter Revision ausführen
- [ ] Ist/Soll und Trace dokumentieren
- [ ] Fix/Consumer-Test und Abnahme belegen

↳ [ENG · P1 · AUD-07 · AUD-P07a · Gemeinsamen Surface-Audio-Contact-Vertrag definieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-28b309d9)
AUD-T22–24: korrekte gemeinsame Surface Identity, kein Audio-eigener Physics State.

↳ [NEM · P1 · AUD-07 · AUD-P07b · Footstep- und Landing-Cues mit Surface und bestätigter Intensität verbinden](../tasks/AUD.md#nem-cff70c1c)
AUD-T22–24: bestätigte Kontakte stimmen mit Audio-Event und Surface überein.

**Quelle:** [`engine/include/novacore/physics/CharacterController.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/physics/CharacterController.hpp) · [`game/include/nemisis/dev/GreyboxCollision.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/dev/GreyboxCollision.hpp) · [`game/src/movement/FacilityMotor.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/movement/FacilityMotor.cpp) · [`game/src/player/PlayerAnimation.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerAnimation.cpp) · [`game/src/audio/GameAudio.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/audio/GameAudio.cpp) · [`game/include/nemisis/player/PlayerAnimation.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/player/PlayerAnimation.hpp)

---

### AUD-F13 · Prozedurale Gait Phase vs. Clip Timeline

**P1** **Prüfung offen**

**Ist / Nachweis:** PlayerAnimation erzeugt Marker an Phase 0 und 0,5, bei passenden Locomotion-Zuständen und TransitionAlpha >0,35; Skeletal Playback getrennte Zeit (ANM-F03/F15).

**Repro / Testidee:** Gleiche Locomotion mit Crossfade/LOD/Hitch: Markerzeit gegen tatsächlichen bestätigten Kontakt prüfen.

**Soll / Lösung:** ANM Sync Groups und Contact Marker nutzen; Audio logisch von Skinning unabhängig, Surface aus bestätigtem Kontakt.

**Regression:** AUD-T21, AUD-T22.

- [ ] Repro auf exakter Revision ausführen
- [ ] Ist/Soll und Trace dokumentieren
- [ ] Fix/Consumer-Test und Abnahme belegen

↳ [NEM · P1 · AUD-07 · AUD-P07b · Footstep- und Landing-Cues mit Surface und bestätigter Intensität verbinden](../tasks/AUD.md#nem-cff70c1c)
AUD-T22–24: bestätigte Kontakte stimmen mit Audio-Event und Surface überein.

↳ [NEM · P1 · AUD-10 · AUD-P09f · Entfernte Character Emitter unabhängig von Render Visibility betreiben](../tasks/AUD.md#nem-bb737a4c)
AUD-T21–25, T36: Audio unabhängig von Render LOD, kein unzulässiger Informationsgewinn gegenüber vereinbarter Spielregel.

**Quelle:** [`game/src/audio/GameAudio.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/audio/GameAudio.cpp) · [`game/src/player/PlayerAnimation.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerAnimation.cpp) · [`game/include/nemisis/player/PlayerAnimation.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/player/PlayerAnimation.hpp) · [`game/src/movement/FacilityMotor.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/movement/FacilityMotor.cpp) · [`game/include/nemisis/dev/GreyboxCollision.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/dev/GreyboxCollision.hpp) · [`game/src/net/GameAppMatch.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp) · [`game/src/net/FacilityMatchCodec.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatchCodec.cpp)

---

### AUD-F14 · Unvollständige Movement-/Action Coverage

**P1** **Prüfung offen**

**Ist / Nachweis:** WallLatch und Arc existieren; Gravity Boots Loop, Plattformflug, Detach, Mantle und weitere vorhandene Animation Marker werden nicht als eigene Cues ausgewertet.

**Repro / Testidee:** Vollständige Transition-Matrix über Start/Ende/Cancel für existierende Movement States; Coverage protokollieren.

**Soll / Lösung:** SoundEvent Profiles, gemeinsame Action-/Movement-Identity und kontinuierliche Start/Update/Stop-Lifetimes.

**Regression:** AUD-T25, AUD-T36.

- [ ] Repro auf exakter Revision ausführen
- [ ] Ist/Soll und Trace dokumentieren
- [ ] Fix/Consumer-Test und Abnahme belegen

↳ [NEM · P1 · AUD-07 · AUD-P07c · Movement-Abilities und kontinuierliche Surface Loops konsumieren](../tasks/AUD.md#nem-39d645e1)
AUD-T25, T12–16: genau eine gültige Loop-Instance je Scope, keine Änderung von Movement-Regeln.

↳ [NEM · P1 · AUD-07 · AUD-P07d · Equipment- und Action-Audio an gemeinsame ANM-/GPL-Timeline anbinden](../tasks/AUD.md#nem-a1fe0df9)
AUD-T12–15, T25, T35: konsistente Action Timeline und keine doppelte Wiedergabe.

**Quelle:** [`game/include/nemisis/movement/MovementTech.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/movement/MovementTech.hpp) · [`game/src/player/PlayerAnimation.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerAnimation.cpp) · [`game/src/audio/GameAudio.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/audio/GameAudio.cpp) · [`game/src/net/GameAppMatch.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp)

---

### AUD-F15 · Keine individuellen Handles/Loop-Lifetimes

**P1** **Prüfung offen**

**Ist / Nachweis:** play liefert bool; kein Update/Stop/Loop/Emitter-Vertrag.

**Repro / Testidee:** Eine laufende Loop-Voice mit stale Handle nach Slot-Reuse ansprechen und World Reset testen.

**Soll / Lösung:** Generational Handles, Scope, Logical/Physical/Tail, validierte Parameter Commands.

**Regression:** AUD-T09, AUD-T10, AUD-T15, AUD-T25.

- [ ] Repro auf exakter Revision ausführen
- [ ] Ist/Soll und Trace dokumentieren
- [ ] Fix/Consumer-Test und Abnahme belegen

↳ [ENG · P1 · AUD-05 · AUD-P05e · Generational Voice Handles und vollständigen Playback-Lifecycle implementieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-ce4abf24)
AUD-T08–10, T15: kontrolliertes individuelles Playback ohne stale handles.

↳ [ENG · P1 · AUD-05 · AUD-P05g · Logische Sound Instances und Virtualized Loop Playback entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-5cb17e29)
AUD-T10, T15, T34: Loop-Kontinuität und bounded Lifetime.

↳ [NEM · P0 · AUD-01 · AUD-P02d · Audio-World-/Life-Reset und alte Voice-Lifetimes kontrollieren](../tasks/AUD.md#nem-7ed6d641)
AUD-T15: kein unbeabsichtigter alter World-/Life-Sound nach Wechsel.

**Quelle:** [`engine/include/novacore/platform/AudioOutput.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/platform/AudioOutput.hpp) · [`engine/src/platform/AudioOutput.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/platform/AudioOutput.cpp) · [`game/src/audio/GameAudio.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/audio/GameAudio.cpp) · [`game/src/GameApp.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp) · [`game/src/net/GameAppMatch.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp)

---

### AUD-F16 · Kein Audio Decoder/Cooker im produktiven Pfad

**P1** **Prüfung offen**

**Ist / Nachweis:** 12 Clips werden bei GameAudio::open synthetisiert; miniaudio ist in vcpkg und Integrationsdoku deklariert, nicht als laufender Consumer belegt.

**Repro / Testidee:** Gültiges WAV/FLAC und beschädigten Header über einen geplanten Decoder-Piloten laden; tatsächliche Buildabhängigkeiten kontrollieren.

**Soll / Lösung:** AST Audio Asset Types, bounded Decoder, Recipe/DDC, Provenance, immutable Leases; synthetische Bank als Referenz erhalten.

**Regression:** AUD-T01, AUD-T29, AUD-T30.

- [ ] Repro auf exakter Revision ausführen
- [ ] Ist/Soll und Trace dokumentieren
- [ ] Fix/Consumer-Test und Abnahme belegen

↳ [ENG · P1 · AUD-04 · AUD-P05a · SoundAsset- und SoundEvent-Schemas in AST integrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-8f890544)
AUD-T29–30, T35: keine parallele Registry, versionierte validierte Audio Assets.

↳ [ENG · P1 · AUD-04 · AUD-P05b · Bounded Audio Decoder und Offline-Cook-Rezepte entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-b16f5a2b)
AUD-T29–30: kein Partial Publish, unterstützte Formate und Limits dokumentiert.

↳ [ENG · P1 · AUD-04 · AUD-P05c · Shared Audio-Clip-Cache und revisionssichere Leases anbinden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-e78a0f0c)
AUD-T09, T15, T30, T31: keine veralteten Pointer, keine unnötigen Clipkopien.

↳ [NEM · P1 · AUD-04 · AUD-P05d · Synthetische Referenz-Cues und authored Sound Library über AST konsumieren](../tasks/AUD.md#nem-665d458e)
AUD-T01, T29–30, T35: funktionierende Bank mit klarer Provenance; keine erfundene Art-Abnahme.

**Quelle:** [`game/src/audio/GameAudio.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/audio/GameAudio.cpp) · [`game/include/nemisis/audio/GameAudio.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/audio/GameAudio.hpp) · [`vcpkg.json`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/vcpkg.json) · [miniaudio Manual](https://miniaud.io/docs/manual/)

---

### AUD-F17 · Keine Audio Settings im Game-Vertrag

**P1** **Prüfung offen**

**Ist / Nachweis:** GameSettings enthält Mouse, Controller, Gameplay und Video; UserSettingsPersistence hat keine Audio-Parameter.

**Repro / Testidee:** Alte Settings laden, neue Audio-Optionen speichern und erneut laden, tatsächlichen Mixer-Gain prüfen.

**Soll / Lösung:** Bestehende Settings/Persistenz erweitern; finite Werte, alte Defaults, Device/Mode, Mute und Dynamic Range.

**Regression:** AUD-T32, AUD-T33.

- [ ] Repro auf exakter Revision ausführen
- [ ] Ist/Soll und Trace dokumentieren
- [ ] Fix/Consumer-Test und Abnahme belegen

↳ [NEM · P1 · AUD-05 · AUD-P05j · Audio Settings in GameSettings und bestehende Persistenz integrieren](../tasks/AUD.md#nem-2632c508)
AUD-T33: gespeicherte Einstellungen wirken tatsächlich im Mixer; keine Audio-Settings im autoritativen Gameplay-Manifest.

↳ [ENG · P1 · AUD-05 · AUD-P05h · Hierarchische Audio Busse und typisierten DSP Graph entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-71b80897)
AUD-T32, T34: korrekter Mix, bounded Graph und keine unerlaubten Callback-Allokationen.

**Quelle:** [`game/include/nemisis/settings/GameSettings.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/settings/GameSettings.hpp) · [`game/src/settings/UserSettingsPersistence.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/settings/UserSettingsPersistence.cpp) · [`game/src/GameApp.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp) · [`engine/src/platform/AudioOutput.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/platform/AudioOutput.cpp) · [miniaudio Manual](https://miniaud.io/docs/manual/)

---

### AUD-F18 · Reset löscht nur Cue History

**P1** **Prüfung offen**

**Ist / Nachweis:** GameAudio::resetEvents() setzt history_={} und stoppt keine Streams; bei Range-/Match-Wechsel aufgerufen.

**Repro / Testidee:** Langen Referenzclip/Loop starten, World/Life wechseln, alte Commands nachreichen.

**Soll / Lösung:** World/Match/Life Scope, kontrollierte Retire/Fade Policy; UI/Music getrennt, keine veralteten One-shots.

**Regression:** AUD-T09, AUD-T15.

- [ ] Repro auf exakter Revision ausführen
- [ ] Ist/Soll und Trace dokumentieren
- [ ] Fix/Consumer-Test und Abnahme belegen

↳ [NEM · P0 · AUD-01 · AUD-P02d · Audio-World-/Life-Reset und alte Voice-Lifetimes kontrollieren](../tasks/AUD.md#nem-7ed6d641)
AUD-T15: kein unbeabsichtigter alter World-/Life-Sound nach Wechsel.

↳ [ENG · P1 · AUD-05 · AUD-P05e · Generational Voice Handles und vollständigen Playback-Lifecycle implementieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-ce4abf24)
AUD-T08–10, T15: kontrolliertes individuelles Playback ohne stale handles.

↳ [ENG · P0 · AUD-03 · AUD-P04d · Audio Device State Machine und Formatwechsel im neuen Backend integrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-96bee80a)
AUD-T03–05, T15: reproduzierbare Recovery ohne Hänger oder Replay alter One-shots.

**Quelle:** [`game/src/audio/GameAudio.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/audio/GameAudio.cpp) · [`game/src/GameApp.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp) · [`game/src/net/GameAppMatch.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp) · [`engine/include/novacore/platform/AudioOutput.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/platform/AudioOutput.hpp) · [`engine/src/platform/AudioOutput.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/platform/AudioOutput.cpp) · [SDL_GetAudioDeviceFormat](https://wiki.libsdl.org/SDL3/SDL_GetAudioDeviceFormat)

---

### AUD-F19 · audio_queued ist kein Hörnachweis

**P1** **Prüfung offen**

**Ist / Nachweis:** GameAppMatch MATCH_FEEDBACK meldet bitset der erfolgreichen play-Aufrufe.

**Repro / Testidee:** Queue Acceptance, Mixer Cursor, Device Submission und physische Ausgabe mit separaten Tracepunkten vergleichen.

**Soll / Lösung:** Eindeutige Statusnamen, Software-Trace und Loopback getrennt; keine Audio-Latenz aus CTest-Laufzeit.

**Regression:** AUD-T34, AUD-T36.

- [ ] Repro auf exakter Revision ausführen
- [ ] Ist/Soll und Trace dokumentieren
- [ ] Fix/Consumer-Test und Abnahme belegen

↳ [ENG · P0 · AUD-00 · AUD-P01a · AudioOutput-Baseline und Offline-/Device-Diagnostik erfassen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-45c1446c)
AUD-T01–05, T06–08: Baseline reproduzierbar, keine behauptete Hardwareabnahme aus Headless-CI.

↳ [ENG · P1 · AUD-11 · AUD-P01c · Audio Trace, Mixer-Metriken und blockbasierte Echtzeit-Diagnostics bereitstellen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-d23fe0df)
AUD-T34, T36: keine Audio-Performance-Behauptung nur aus CTest-Zeit oder Queue Acceptance.

↳ [NEM · P0 · AUD-12 · AUD-P10f · Nemisis 6v6 Spatial-/Movement-Audio und Consumer-Abnahme durchführen](../tasks/AUD.md#nem-253bc594)
AUD-T21–28, T33–36: tatsächliche Spielabnahme; 165 FPS nicht aus Audiobudget ableiten.

**Quelle:** [`engine/src/platform/AudioOutput.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/platform/AudioOutput.cpp) · [`engine/include/novacore/platform/AudioOutput.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/platform/AudioOutput.hpp) · [`tests/game_audio_tests.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/game_audio_tests.cpp) · [`CMakeLists.txt`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/CMakeLists.txt) · [CI Ubuntu Job 145109750763](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905805/job/145109750763) · [CI Windows Job 145109750548](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905805/job/145109750548) · [`game/src/audio/GameAudio.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/audio/GameAudio.cpp)

---

### AUD-F20 · Fehlende Audio-Performance-Diagnostics

**P1** **Prüfung offen**

**Ist / Nachweis:** Keine gemeinsame Callback-, Underrun-, Voice-, Decode- oder Device-Latenz-Metrik in AudioOutput/GameAudio.

**Repro / Testidee:** Saturierte Voice Pool/Decoder-Hitch und Device Reconfig im Trace mit festen Budgets testen.

**Soll / Lösung:** CORE Trace API, RT-geeignete Counter-Übergabe, P50/P95/P99/max, Queue High Water und Fehlerklassifizierung.

**Regression:** AUD-T31, AUD-T34, AUD-T36.

- [ ] Repro auf exakter Revision ausführen
- [ ] Ist/Soll und Trace dokumentieren
- [ ] Fix/Consumer-Test und Abnahme belegen

↳ [ENG · P1 · AUD-11 · AUD-P01c · Audio Trace, Mixer-Metriken und blockbasierte Echtzeit-Diagnostics bereitstellen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-d23fe0df)
AUD-T34, T36: keine Audio-Performance-Behauptung nur aus CTest-Zeit oder Queue Acceptance.

↳ [ENG · P0 · AUD-12 · AUD-P01d · Audio Engine Contract-, Device- und Real-time-Soak-Gates abnehmen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-0ddfb433)
Production Gate: Offline Contracts, Device Functionality und Performance einzeln belegt; optionale HRTF nur bei tatsächlicher Abnahme.

↳ [STU · P1 · AUD-11 · AUD-P10e · Audio Diagnostics in bestehende Trace-/Memory-Ansichten einbinden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/AUD.md#stu-cabfb3db)
AUD-T34–35: Diagnostics bis zur zuständigen Runtime-Phase nachvollziehbar.

**Quelle:** [`engine/src/platform/AudioOutput.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/src/platform/AudioOutput.cpp) · [`game/src/audio/GameAudio.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/audio/GameAudio.cpp) · [`game/src/net/GameAppMatch.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp) · [`tests/game_audio_tests.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/game_audio_tests.cpp) · [`CMakeLists.txt`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/CMakeLists.txt) · [CI Ubuntu Job 145109750763](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905805/job/145109750763) · [CI Windows Job 145109750548](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905805/job/145109750548) · [`tools/world_editor/CMakeLists.txt`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/CMakeLists.txt)

---

### AUD-F21 · Keine Acoustic World

**P1** **Prüfung offen**

**Ist / Nachweis:** Kein Listener/Emitter, Occlusion, Acoustic Material, Room, Reverb oder Probe Consumer im Audio-Pfad nachgewiesen.

**Repro / Testidee:** Outdoor, geschlossener Raum, verbundene Räume und dynamischer Türwechsel; falsche World Revision und unsichtbare Gameplay Boundary prüfen.

**Soll / Lösung:** Separate Acoustic Geometry Policy; PHY/WLD Queries außerhalb Callback, Reverb Sends, optional Steam Audio/Bake.

**Regression:** AUD-T26, AUD-T27, AUD-T28, AUD-T34.

- [ ] Repro auf exakter Revision ausführen
- [ ] Ist/Soll und Trace dokumentieren
- [ ] Fix/Consumer-Test und Abnahme belegen

↳ [ENG · P1 · AUD-08 · AUD-P08a · Akustische Material- und Geometry-Policies im World Contract ergänzen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-0f13a5fb)
AUD-T26–28: keine implizite akustische Wand aus reinem Gameplay Collider.

↳ [ENG · P1 · AUD-08 · AUD-P08b · Budgetierte Direct Sound-/Occlusion-Queries außerhalb des Audio-Pfads entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-de2be121)
AUD-T26, T34: gültige akustische Updates ohne blockierende Mixer-Arbeit.

↳ [ENG · P1 · AUD-08 · AUD-P08c · Acoustic Rooms, Portals und Reverb Sends integrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-a38439a8)
AUD-T27, T34: kontrollierte Raumübergänge und bounded DSP-Tails.

↳ [ENG · P2 · AUD-08 · AUD-P08d · Steam Audio Acoustic Bake und versionierte Probe Cells evaluieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-67984852)
AUD-T28, T34: optionale Adoption erst nach Bake-/Runtime-/Licensing-Gate.

**Quelle:** [`engine/include/novacore/physics/CharacterController.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/physics/CharacterController.hpp) · [Steam Audio C API](https://valvesoftware.github.io/steam-audio/doc/capi/)

---

### AUD-F22 · Keine Streaming-/Music-/Ambient-Residency

**P2** **Prüfung offen**

**Ist / Nachweis:** Aktuelle API maximal 1 s PCM; keine allgemeinen Loop-/Streaming-/Region-Contracts.

**Repro / Testidee:** Längere Testdatei, künstliche Storage-Hitches, Map-Wechsel und Cell Eviction testen.

**Soll / Lösung:** AST/VFS Range Reads, Decoder Ring Buffer, bounded Underrun Policy, gemeinsame WLD Cells/Leases; Music optional.

**Regression:** AUD-T10, AUD-T15, AUD-T30, AUD-T31.

- [ ] Repro auf exakter Revision ausführen
- [ ] Ist/Soll und Trace dokumentieren
- [ ] Fix/Consumer-Test und Abnahme belegen

↳ [ENG · P1 · AUD-09 · AUD-P09a · Bounded Audio Streaming und Decoder Ring Buffers integrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-d7425744)
AUD-T31, T34: bounded IO und kontrollierter Underrun mit Telemetry.

↳ [ENG · P1 · AUD-09 · AUD-P09b · Audio Environment Regions und World Cell Residency anbinden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/AUD.md#eng-b1f52599)
AUD-T15, T27–31: keine zweite World Clock oder Asset-Residency.

↳ [NEM · P2 · AUD-09 · AUD-P09d · Optionalen Music-/Menu-Audio-Consumer entwickeln und validieren](../tasks/AUD.md#nem-f3e8315b)
AUD-T31–33: Music getrennt vom Gameplay, Produkt-/Sound-Design-Freigabe offen.

**Quelle:** [miniaudio Manual](https://miniaud.io/docs/manual/) · [`engine/include/novacore/platform/AudioOutput.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/engine/include/novacore/platform/AudioOutput.hpp) · [`game/src/audio/GameAudio.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/audio/GameAudio.cpp) · [`game/include/nemisis/settings/GameSettings.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/settings/GameSettings.hpp)

---

### AUD-F23 · Studio Audio Authoring nicht nachgewiesen

**P2** **Prüfung offen**

**Ist / Nachweis:** World Editor CMake registriert Character und Diagnostics, kein Audio Workspace; vorhandene UI-/Runtime-Werkzeuge erweitern.

**Repro / Testidee:** Audio Asset -> Sound Event -> World Emitter -> Save/Reopen -> tatsächlicher Game Playtest; Native UI getrennt prüfen.

**Soll / Lösung:** Content Browser, Event/Surface Editor, Mixer, Spatial-/Acoustic Inspector und gemeinsame Preview Runtime.

**Regression:** AUD-T35, AUD-T36.

- [ ] Repro auf exakter Revision ausführen
- [ ] Ist/Soll und Trace dokumentieren
- [ ] Fix/Consumer-Test und Abnahme belegen

↳ [STU · P1 · AUD-11 · AUD-P10a · Sound Browser und Waveform Preview in bestehenden Content-Bereich integrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/AUD.md#stu-402cb1ef)
AUD-T29–30, T35: kein unabhängiger Studio-only Decoder oder Mixer.

↳ [STU · P1 · AUD-11 · AUD-P10b · Sound Event Designer und Surface-/Action-Mapping authoren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/AUD.md#stu-0c25fcd6)
AUD-T23, T25, T35: authoring-to-runtime Parität.

↳ [STU · P1 · AUD-11 · AUD-P10c · Mixer-, Attenuation- und Voice-Inspector in Studio integrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/AUD.md#stu-9861331c)
AUD-T18–20, T32–35: tatsächliche Daten, keine dekorativen fiktiven Live-Werte.

↳ [STU · P1 · AUD-11 · AUD-P10d · Acoustic Region-, Emitter- und Room-Authoring in World Workspace integrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/AUD.md#stu-b3a7c3d8)
AUD-T26–28, T35: World-/Audio-Revisionen konsistent, kein eigener Studio-Acoustic-Solver.

↳ [STU · P1 · AUD-11 · AUD-P10e · Audio Diagnostics in bestehende Trace-/Memory-Ansichten einbinden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/AUD.md#stu-cabfb3db)
AUD-T34–35: Diagnostics bis zur zuständigen Runtime-Phase nachvollziehbar.

↳ [STU · P0 · AUD-12 · AUD-P10g · Audio Studio-to-Game-Roundtrip und native Owner-Abnahme durchführen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/AUD.md#stu-9c036666)
AUD-T35–36: kein grünes UI-/Hardware-Gate allein durch statische Workspace-Validierung.

**Quelle:** [`tools/world_editor/CMakeLists.txt`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/CMakeLists.txt) · [miniaudio Manual](https://miniaud.io/docs/manual/) · [`game/include/nemisis/audio/GameAudio.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/audio/GameAudio.hpp) · [Steam Audio C API](https://valvesoftware.github.io/steam-audio/doc/capi/)

---

### AUD-F24 · Voice Chat ist ein separater offener Medienpfad

**P2** **Prüfung offen**

**Ist / Nachweis:** Kein Voice Chat Consumer im untersuchten Code; keine bereits beschlossene Produktfunktion.

**Repro / Testidee:** Nur nach Scope-/Privacy-Freigabe isolierte Capture-/Codec-/Transport-/Jitter-Fixtures und Mute/Block/Report testen.

**Soll / Lösung:** Opus als optionaler Kandidat mit geschützter NET Session, erlaubter Capture, sichtbarer Aktivität, PTT und Moderation; kein Blocker für normales Gameplay Audio.

**Regression:** AUD-T34, AUD-T36.

- [ ] Repro auf exakter Revision ausführen
- [ ] Ist/Soll und Trace dokumentieren
- [ ] Fix/Consumer-Test und Abnahme belegen

↳ [NEM · P2 · AUD-10 · AUD-P09g · Separaten optionalen Voice-Chat-Medienpfad evaluieren](../tasks/AUD.md#nem-0a70d43d)
Optionale R&D-Abnahme, keine Voice-Chat-Freigabe als Bedingung für reguläre Audio-Production Acceptance.

**Quelle:** [Opus](https://opus-codec.org/) · [miniaudio Manual](https://miniaud.io/docs/manual/)

### Quellen & Keywords (AUD)

[`game/src/GameApp.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/GameApp.cpp) · [`game/src/net/GameAppMatch.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/GameAppMatch.cpp) · [`game/src/net/FacilityMatchClient.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatchClient.cpp) · [`game/src/net/FacilityMatchCodec.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/net/FacilityMatchCodec.cpp) · [`game/src/audio/GameAudio.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/audio/GameAudio.cpp) · [`game/src/player/PlayerAnimation.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/player/PlayerAnimation.cpp) · [`game/include/nemisis/player/PlayerAnimation.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/player/PlayerAnimation.hpp) · [`game/src/movement/FacilityMotor.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/movement/FacilityMotor.cpp) · [`game/include/nemisis/dev/GreyboxCollision.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/dev/GreyboxCollision.hpp) · [`game/include/nemisis/settings/GameSettings.hpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/include/nemisis/settings/GameSettings.hpp) · [`game/src/settings/UserSettingsPersistence.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/game/src/settings/UserSettingsPersistence.cpp) · [`tests/game_audio_tests.cpp`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tests/game_audio_tests.cpp) · [CI Ubuntu Job 145109750763](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905805/job/145109750763) · [CI Windows Job 145109750548](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905805/job/145109750548)

Keywords: AUD, Audio Engine, Events, Sample Clock, Voice Lifetime, Surface Audio, Spatialization, HRTF, Acoustics, Mixer, Studio.

---

<a name="kapitel-17"></a>

## 🐛 STU · Prüfrisiken und Codebefunde · Nemisis

Fachanalyse 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · beide Game/UI-Pins `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Dokumentation 07.12.2026.

**Offene Prüfpunkte** · Vollständiges Register STU-F01–24 in Novacore Studio / Bugs & Regressionen. 5 für diese Note relevante Befunde. Keine pauschale Behauptung, dass alle Risiken bereits in der App reproduziert wurden.

| ID | Priorität | Art | Thema |
| --- | --- | --- | --- |
| STU-F02 | P0 | belegte Revisionsdifferenz | Main/Pinned Studio Schema-Parität |
| STU-F05 | P0 | Vertragsgrenze | Playtest Admission unvollständig |
| STU-F06 | P0 | Lifecycle-Risiko | SDL Process Lifetime |
| STU-F21 | P1 | Consumer-Lücke | Grip-Profile nicht durchgehend im Game konsumiert |
| STU-F24 | P2 | Architekturgrenze | Build-time Project Adapter Injection |

---

### STU-F02 · Main/Pinned Studio Schema-Parität

**P0** · belegte Revisionsdifferenz · offen

**Beobachtung / Auswirkung:** Engine Main unterstützt Schema 4 / optionalen Mesh blocksMovement Override; Game/UI-Pin nur Schema 1–3. Main StudioPanels und EditorSession unterscheiden sich; StudioDrawData identisch; Character-Probe fordert auf Main indexedDraws.

**Reproduktion / Prüfschritt:** Dateien an beiden SHAs vergleichen, Schema-3 und Schema-4 Working Copy am tatsächlich gepinnten Consumer öffnen und check-map/Collision prüfen.

**Lösungsvorschlag:** Capability Preflight, WLD-01 und #128-Gates verwenden; kein stiller Pinwechsel, kein falsches Supported/Active.

**Regression:** STU-T04–05.

↳ [STU · P0 · STU-00 · STU-P01c · Studio Capability- und Revisions-Preflight vor Authoring ergänzen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/STU.md#stu-1d0b022a)
STU-T04–05: inkompatibler Consumer sichtbar abgelehnt; kein automatischer Repin.

↳ [ENG · P0 · WLD-01 · WLD-P02a · World-Schema- und Consumer-Capabilities explizit verhandeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/WLD.md#eng-8a00365f)
World schema capability in Studio Preflight für Main/Pinned Game/Editor explizit anzeigen, unsupported edit blockieren.

↳ [NEM · P0 · WLD-01 · WLD-P02c · World-Schema-4-Consumer-Gate am tatsächlichen Game-/Studio-Pin durchführen](../tasks/WLD.md#nem-743e66c1)
Schema-4 Gate auch als geladene World/GameplayManifest Identity im tatsächlichen Playtest melden, kein stiller Pinwechsel.

↳ [STU · P0 · #128 Mesh-Box-Kollision am Kandidaten prüfen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/BASE.md#stu-a7d8fd76)
Engine Main Schema 4 vs. gepinnter Game Schema 3 sichtbar prüfen; Preview Inspector allein gilt nicht als KCC-Nachweis.

---

### STU-F05 · Playtest Admission unvollständig

**P0** · Vertragsgrenze · offen

**Beobachtung / Auswirkung:** preparePlaytest validiert dirty, Pfade und reguläre Dateien; nicht das vollständige Asset-/Gameplay-Manifest oder tatsächlich geladene Revision.

**Reproduktion / Prüfschritt:** Stale build, fehlende Assets, falsches Schema und abweichenden World Hash gegen tatsächlichen Game-Start prüfen.

**Lösungsvorschlag:** WLD-/SRV-Validation + versionierte PlaytestSession + vom Spiel bestätigte Readiness/Manifest Identity; Preview Snapshot ausdrücklich validieren.

**Regression:** STU-T04–05,34–35.

↳ [NEM · P0 · STU-11 · STU-P02g · Game Playtest Admission mit Build-/World-/Manifest-Handshake absichern](../tasks/STU.md#nem-9704e6a4)
STU-T04–05, T34–35: Start einer gültigen Datei allein reicht nicht; echte geladene Revision wird belegt.

↳ [STU · P1 · STU-11 · STU-P10a · Versionierte Playtest Sessions und Preview-Snapshot Consumer organisieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/STU.md#stu-aea6faca)
STU-T05, T34–36: externer stabiler Playtest vor allgemeinem Embedded PIE.

↳ [NEM · P0 · WLD-01 · WLD-P02d · Lokalen Playtest als abgestufte World-Validation organisieren](../tasks/WLD.md#nem-5194d91a)
Abgestufte World Validation mit actual Game readiness/loaded revision verbinden; save/existence nicht allein playable.

↳ [STU · P0 · WLD-10 · WLD-P10a · Abgestufte World Validation und Preview Snapshot Playtest bereitstellen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/WLD.md#stu-1bc03887)
Preview Snapshot als validierte immutable Playtest Revision mit Build/Manifest handshake, kein normales Source Save nötig und kein versteckter overwrite.

---

### STU-F06 · SDL Process Lifetime

**P0** · Lifecycle-Risiko · offen

**Beobachtung / Auswirkung:** NativeServices::~NativeServices zerstört SDL_Process-Objekt, kein ausdrücklicher Stop/Detach-Vertrag. SDL_DestroyProcess beendet laut SDL-Doku nicht den Prozess. Kein tatsächlicher orphaned Prozess nachgewiesen.

**Reproduktion / Prüfschritt:** Child läuft, Editor close/stop/detach, Crash/Timeout und Mehrprozess-Test; eigene Prozess-IDs und Exit Reason protokollieren.

**Lösungsvorschlag:** Explizite Process Ownership/Stop/Detach/Confirm; begrenzte Logs, Graceful Shutdown und Cleanup nur eigener Prozesse.

**Regression:** STU-T34–35.

↳ [STU · P0 · STU-01 · STU-P02c · Expliziten Stop-/Detach- und Exit-Vertrag für externe Playtests entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/STU.md#stu-805d50cc)
STU-T34: nachvollziehbarer Prozesszustand, kein unbeabsichtigter orphaned Prozess; bewusstes Detach bleibt erlaubt.

↳ [NEM · P1 · STU-11 · STU-P09c · Mehrprozess-Playtest mit isolierten Profiles und echten Match-Identitäten bereitstellen](../tasks/STU.md#nem-9e4fa61b)
STU-T34–35: echte Prozessgruppen und gemeinsame Manifest-Identitäten, keine zweite Netzwerkruntime.

↳ [STU · P1 · STU-11 · STU-P10a · Versionierte Playtest Sessions und Preview-Snapshot Consumer organisieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/STU.md#stu-aea6faca)
STU-T05, T34–36: externer stabiler Playtest vor allgemeinem Embedded PIE.

---

### STU-F21 · Grip-Profile nicht durchgehend im Game konsumiert

**P1** · Consumer-Lücke · offen

**Beobachtung / Auswirkung:** CharacterGrip sucht configs/characters/*.grip.json, handJoint/socket, marker, clip, offset und rotation, Save/Revert real; allgemeiner loadGripProfile-Consumer im Game nicht nachgewiesen.

**Reproduktion / Prüfschritt:** A1/Project Rig und passende Item Definition im Studio editieren, save/reopen, Game mit exakt gleicher Asset/Grip/pose revision vergleichen.

**Lösungsvorschlag:** ANM-07/10 und #128-Consumer-Gate wiederverwenden, gemeinsamer First-/Third-Person Preview und actual Game Consumer.

**Regression:** STU-T26–27,36.

↳ [STU · P1 · STU-07 · STU-P06b · First-/Third-Person Preview-Perspektiven auf gemeinsamen Rig- und Camera-Vertrag anbinden](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/STU.md#stu-46c2d39c)
STU-T26–27, T36: tatsächlicher Studio-to-Nemisis-Rig-Roundtrip, keine Mock-Pose.

↳ [STU · P1 · STU-07 · STU-P06a · Character-Archetype-Assembly als gemeinsames Document und Editor Workflow integrieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/STU.md#stu-4395fa67)
STU-T26, T31, T36: echtes zusammengesetztes Character-Archetype-Asset; kein zweiter Character Motor.

↳ [STU · P0 · #128 Grip-Offsets am Kandidaten prüfen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/BASE.md#stu-d356f998)
Grip Dirty State bei sauberer Map, Close/Open, Catalog Revision und Save Failure prüfen; keine unbemerkte Verwerfung. Tatsächlicher ANM Game-Consumer separat.

↳ [ENG · P1 · ANM-07 · ANM-P07a · GripProfile zu versioniertem Attachment-/Constraint-Asset erweitern](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/ANM.md#eng-7f64a097)
Grip/Attachment Schema über registrierten persistenten Document-Type mit shared Dirty/Save/Undo und source revision authoren.

---

### STU-F24 · Build-time Project Adapter Injection

**P2** · Architekturgrenze · offen

**Beobachtung / Auswirkung:** Nemisis CMake fügt NysaEditorMap.cpp und Projektdefinition NOVACORE_EDITOR_PROJECT_MAP in novacore_world_editor ein. main ändert process cwd auf projectRoot; kein allgemeiner Extension/Project-Service-Vertrag.

**Reproduktion / Prüfschritt:** Standalone und Nemisis build, project switch, invalid capabilities, source paths und legacy map byte-roundtrip prüfen.

**Lösungsvorschlag:** Statisch registrierte Document/Importer/Preview/Validation/Playtest Provider und expliziter Project Manifest; dynamische Plugins später eval.

**Regression:** STU-T04–05,14,36.

↳ [STU · P1 · STU-11 · STU-P10b · Versionierten Project Service und explizite Pfad-/Build-Kontexte entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/STU.md#stu-c55645ae)
STU-T04–09, T14, T36: reproduzierbarer isolierter Projektkontext ohne automatische Pin- oder Source-Änderung.

↳ [STU · P1 · STU-11 · STU-P10c · Statisch registrierte Editor Extensions für Projekt- und Fachadapter entwickeln](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/STU.md#stu-38610f2a)
STU-T04–05, T14, T36: Projektadapter modular, bestehende Source- und Consumer-Semantik erhalten.

↳ [STU · P1 · STU-11 · STU-P10d · Agent-freundliche CLI- und Validation-Schnittstellen aus gemeinsamen Services bereitstellen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/STU.md#stu-7f6e914f)
STU-T04, T07–08, T28–35: identische Validierung in CLI/UI, keine automatische Nexus- oder Git-Schreibaktion.

↳ [NEM · P0 · WLD-02 · WLD-P03c · Persistente Nysa-Record-IDs und Promotion-Referenzen absichern](../tasks/WLD.md#nem-d2ab168c)
Nysa Record identity und byte-preserving no-edit roundtrip beim statischen ProjectMapFormat-Adapter erhalten.

### 🔗 Quellen und Keywords · STU

Fachanalyse 06.12.2026 · Engine `b1d639714f68d0d472e1cf8e9c56786522a390ef` · Game `2abcee7e51987c221c7bb60c9b6f2874d54ce116` · beide Game/UI-Pins `4957f2de14a10a8a49c74bc18d77e3904e5375bf`. Dokumentation 07.12.2026.

[`tools/world_editor/CMakeLists.txt`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/CMakeLists.txt) · [`tools/world_editor/app/EditorApplication.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/app/EditorApplication.cpp) · [`tools/world_editor/document/EditorSession.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/document/EditorSession.hpp) · [`tools/world_editor/document/WorldFile.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/document/WorldFile.cpp) · [`tools/world_editor/ui/studio/StudioUi.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/ui/studio/StudioUi.cpp) · [`tools/world_editor/ui/studio/StudioDrawData.cpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/ui/studio/StudioDrawData.cpp) · [`tools/world_editor/ui/studio/ImGui.cmake`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/ui/studio/ImGui.cmake) · [`tools/world_editor/workspaces/StudioWorkspace.hpp`](https://github.com/YoungJibbit95/Novacore-Engine/blob/b1d639714f68d0d472e1cf8e9c56786522a390ef/tools/world_editor/workspaces/StudioWorkspace.hpp) · [`tools/studio/Run-StudioValidation.py`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/tools/studio/Run-StudioValidation.py) · [`docs/NOVACORE_STUDIO_LAUNCHER.md`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/NOVACORE_STUDIO_LAUNCHER.md) · [`docs/ui/UI_ROADMAP.md`](https://github.com/YoungJibbit95/Nemisis/blob/2abcee7e51987c221c7bb60c9b6f2874d54ce116/docs/ui/UI_ROADMAP.md) · [Native CI](https://github.com/YoungJibbit95/Nemisis/actions/runs/47352905858/job/145109749214)

Keywords: STU, Studio, Editor, Document, Transactions, ImGui, Preview, RmlUi, Runtime Roundtrip, Native QA.
