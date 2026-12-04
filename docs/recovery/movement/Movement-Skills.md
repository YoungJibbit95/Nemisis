# Movement-Studio · Skills und Prüfstand

Stand 4. Dezember 2026. **Superpowers 7.0.1** ist im offiziellen Codex-Marktplatz installiert und aktiv. **physics-tuning** wurde als zusätzlicher Benutzer-Skill installiert. Für NovaCore liegt ein neuer Projekt-Skill zur Auswertung der Jolt-Vergleichstests als eigener Commit vor.

## Superpowers

Die Anleitung des Herausgebers verweist für Codex-App und CLI auf den offiziellen Codex-Marktplatz. Die Plugin-Verwaltung meldete den Eintrag bereits als global installiert und aktiviert. Mit Codex CLI 0.167.0 wurde `codex plugin add superpowers@openai-curated-remote --json` ausgeführt. Der Marktplatz lieferte 7.0.1. Die anschließende Abfrage mit `codex plugin list --json` bestätigte 7.0.1 und `enabled=true`. Der installierte Ordner enthält 15 Skill-Einstiege. Die Quellen verwenden die MIT-Lizenz. Upstream hat bereits 7.0.2 veröffentlicht. Der eigenständige öffentliche Beispielkatalog führte im geprüften Commit sogar noch 6.3.0. Maßgeblich für diese Installation ist die Rückgabe des konfigurierten Remote-Marktplatzes. [Codex-Installation des Herausgebers](https://github.com/obra/superpowers/tree/22f0b463e7a5e579904dd6211a520321035526f7#codex-app) · [Release 7.0.2](https://github.com/obra/superpowers/releases/tag/v7.0.2) · [Manifest des öffentlichen Beispielkatalogs](https://github.com/openai/plugins/blob/981b02c0c44058b595f3b4180002c3ae3c806d40/plugins/superpowers/.codex-plugin/plugin.json)

In diesem Arbeitspaket wurden der Skill-Commit in einem isolierten Worktree erstellt und die Annahmen gegen die tatsächlichen CTest-Aufrufe und Testdaten geprüft. Die Reviewprüfung des separaten Replay-Commits ist weiter unten dokumentiert.

## Installierter Benutzer-Skill

**physics-tuning** ergänzt die knappe lokale Physik-Anleitung um zwei konkrete Versuche. Einer setzt Schrittweite und Körpergeschwindigkeit ins Verhältnis zur dünnsten Wand. Der andere wiederholt denselben simulierten Zeitraum mit anderer Gruppierung der Renderframes. Für NovaCore sind dies Vorlagen für den Versuchsaufbau. Die mitgelieferten Godot-Skripte, API-Namen und Jolt-Einstellungen des Godot-Backends gelten für die dort genannten Engine-Versionen. Die Nachweise für den eigenen Motor liefern NovaCores Sweep-/Replay-Tests.

Installation mit dem offiziellen Codex-Skill-Installer, `--method download`, aus `skills/disciplines/physics-tuning` bei Commit `e76df68d84fa7c2e059d2f2f9935cd51465fb988`. Der Zielordner war vorab frei. Die zwei Markdown-Dateien wurden vor der Installation vollständig gelesen. Der Git-Baum weist beide als reguläre Dateien aus. Der Skill enthält beschriebene lokale Testbeispiele und Dokumentationslinks, ohne ausführbare Helfer, Hooks, MCP-Verbindungen oder Zugangsdatenzugriff. Kopierte Lizenz und NOTICE liegen im Skill-Ordner. Die installierten Nutzdateien entsprachen dem geprüften Snapshot bytegenau. Der Codex-Validator akzeptierte die Struktur. Der Skill ist ab einem neuen Turn für die Benutzer-Skill-Erkennung verfügbar. [Geprüfter Skill](https://github.com/gamedev-skills/awesome-gamedev-agent-skills/tree/e76df68d84fa7c2e059d2f2f9935cd51465fb988/skills/disciplines/physics-tuning) · [Apache 2.0](https://github.com/gamedev-skills/awesome-gamedev-agent-skills/blob/e76df68d84fa7c2e059d2f2f9935cd51465fb988/LICENSE) · [NOTICE](https://github.com/gamedev-skills/awesome-gamedev-agent-skills/blob/e76df68d84fa7c2e059d2f2f9935cd51465fb988/NOTICE)

| Datei unter `~/.codex/skills/physics-tuning` | SHA-256 |
|---|---|
| SKILL.md | `0a1731f5752670547e10e0fa894cf6d383a07c2a691d4ee62e7155092b35ab27` |
| references/timestep-and-ccd.md | `4e253fb1255bd11ddced12b3dc6aff3cca9e35cb417dd5350895c37c33d90fd7` |
| LICENSE | `6f82dcfeb95a1c0a0452180a3b16f21bf82111780018fed59d95a052b5b75f6c` |
| NOTICE | `2dcb65b1c5be24e5ba11e937f3996100f4e980d8cf8ac5b30ba1d70dae6c40f8` |

## Untersuchte Quellen

Die Revisionen verweisen auf den bei der Prüfung gelesenen Stand. Das Datum bezeichnet den letzten Commit dieses Stands. Die Stichproben bewerten die Eignung für dieses Projekt. Die vollständige Inhaltsprüfung vor Installation umfasst die beiden Dateien des ausgewählten externen Skills.

| Quelle | Stand und Lizenz | Entscheidung für das Studio |
|---|---|---|
| [obra/superpowers](https://github.com/obra/superpowers/tree/22f0b463e7a5e579904dd6211a520321035526f7) | 03.11., MIT | Offiziellen Codex-Kanal verwendet. Upstream- und Marktplatzversion getrennt nachgewiesen. |
| [Jeffallan/claude-skills](https://github.com/Jeffallan/claude-skills/tree/f5612b3eec5d206d442e7ea38a3989e5407c5487/plugin/skills) | 04.12., MIT | `cpp-pro` 1.1.0 ist bereits als Benutzer-Skill vorhanden. `game-developer` behandelt vor allem Unity/Unreal und allgemeine Architektur. |
| [awesome-gamedev-agent-skills](https://github.com/gamedev-skills/awesome-gamedev-agent-skills/tree/e76df68d84fa7c2e059d2f2f9935cd51465fb988) | 04.12., Apache 2.0 | Aus den 80 gefundenen SKILL.md nur den oben geprüften Physik-Skill übernommen. |
| [bindaksu/gamedev-skills](https://github.com/bindaksu/gamedev-skills/tree/1ec60d3ba6585021c8d16a5c6db77c8c14425d9e/skills/gamedev-game-feel-designer) | 21.11., MIT | `gamedev-game-feel-designer` 1.1.0 enthält eine Latenz-/Feedback-Matrix. Der lokale Game-Feel-Skill erfasst Reaktionszeit, Feedback und Zugänglichkeit bereits. Die Mobile-Beispiele geben keine Arena-FPS-Abnahmeschwelle vor. |
| [setcodes/gamedev-skills](https://github.com/setcodes/gamedev-skills/tree/096c224aa498a789fa99d476583029fcb9f538e1) | 20.10., MIT | Drei Skills. Blender-Asset-Skill setzt einen zusätzlichen Live-MCP-Bridge-Prozess voraus. Godot-Engineering und allgemeines Gamedesign ergänzen den C++-Motor hier kaum. |
| [EL4CTEO/blender-skills](https://github.com/EL4CTEO/blender-skills/tree/71f20f214239fa50b39b5a5fce7bc374899c9848/skills/blender-animation) | 03.12., MIT | Upstream `blender-animation` 1.2.0 adressiert Blender 5.3 und die Channelbag-API. Die lokalen gleichnamigen Skills enthalten eigene Bake-/NovaCore-Prüfungen. Bestand erhalten. |
| [NVIDIA/skills](https://github.com/NVIDIA/skills/tree/64080b8393eae955fd5deba57e37f2d5f18b33c7) | 03.12., Dokumentation/Skills CC BY 4.0, Code Apache 2.0 | `newton-performance` setzt einen funktionierenden Newton-/CUDA-Workflow voraus. Für die Bewegungsdiagnose sind hier nativer KCC, optionaler Jolt-Adapter und CPU-Replays maßgeblich. |
| [openai/plugins](https://github.com/openai/plugins/tree/981b02c0c44058b595f3b4180002c3ae3c806d40) | 18.11., Lizenzen pro Paket | Beispielkatalog und Superpowers-Manifest geprüft. Archivierte und aktive Plugin-Versionen sind oben ausgewiesen. |
| [Skills-Verzeichnis](https://skills.sh/) | Laufend gepflegter Index | Dient der Suche. Herkunft, Lizenz und Inhalt des ausgewählten Kandidaten wurden direkt am Upstream-Commit geprüft. |
| [Everything Game Dev Code](https://github.com/MRCalderon3D/everything-game-dev-code/tree/a483ba7850f0081f0d47247e3bf67f4a3d4709c8/skills) | 06.11., MIT | Zusätzliche Quelle. Gemäß Studio-Provenienz sind bereits 22 Grundskills aus genau diesem Commit übernommen. Eine weitere Installation würde den Bestand duplizieren. |
| [Jolt Physics](https://github.com/jrouwe/JoltPhysics/tree/a307256c9485d7f4af5a0cd18392a67881e73fbc) | 03.12., MIT | Bibliothek und primäre Fachquelle. Der geprüfte Baum enthält keinen SKILL.md-Einstieg. Für die Änderungen an NovaCore zählt der im Engine-CMake gepinnte Stand. |

## Abdeckung beider Arbeitskopien

In Nemisis wurden alle 84 lokalen Skill-Einstiege gelesen und strukturell validiert. 82 sind im Index des lokalen Checkout enthalten. `chunking` und `heuristic-evaluation` stammen aus bestehenden, unverfolgten Änderungen. In NovaCore wurde der vorhandene Einstieg `novacore-modular-architecture` ebenso validiert. Erfasst wurden die physischen Repositories hinter der Studio-Junction ohne Doppeltzählung. Der geprüfte lokale Ausgangsstand war Nemisis `ec7b5bf` und NovaCore `93fa8ec`. Die folgende Auswahl nennt die Einstiege, die konkrete Bewegungs- und Animationsarbeit unterstützen.

| Arbeit | Bereits vorhandene Skills und ihr Einsatz |
|---|---|
| KCC, Motor, Kollision, Grounding, Hänge und Traversal | `novacore-modular-architecture`, `novacore-physics-kcc`, `physics-gameplay-patterns`, `nemisis-fps-movement`, `movement-map-validation`, `nemisis-gameplay-engineering`. Kontaktgrenzen, First-Divergence-Tick, Geometrie, Inputsequenz und tatsächlich erreichbaren Endzustand sammeln. |
| Eingabe, Prediction und Netzbetrieb | `input-abstraction`, `novacore-networking`, `multiplayer-netcode-patterns`, `match-telemetry-review`. Input-Flanken bei variabler Rendergruppierung, Serverzustand und korrigierten Client zusammen betrachten. |
| Skelett, Clips, Layer, Rigging und Rendering | `novacore-animation-runtime`, `animation-state-patterns`, `3d-animation-pipeline`, `rigging-skinning-pipeline`, `character-skeleton-rigging`, `3d-asset-pipeline`, `nemisis-asset-cooking`, `novacore-vulkan-rendering`. Für CPU/GPU-Parität Bind-Matrizen, Socket-Transforms und Vulkan-Pose vergleichen. |
| Blender, FP/TP und Kamera | 30 `blender-*`-Skills, darunter `blender-animation`, `blender-character-rigging`, `blender-export-pipelines`, `blender-asset-qa`; außerdem `fps-viewmodel-animation`, `third-person-character-animation`, `fps-camera-diagnostics`, `nemisis-gunplay`. Authored Bewegung, Bake und Spielwiedergabe einzeln prüfen. |
| Spielgefühl und Testbetrieb | `game-feel-design`, `combat-design`, `audio-implementation`, `vfx-pipeline`, `playtest-analysis`, `level-design`, `qa-test-matrix`, `performance-budgeting`, `memory-budgeting`, `verification-loop`, `studio-orchestration`, `orchestration-patterns`. Subjektive Rückmeldung benötigt eine spielbare Route. |

Ein vorhandener Oberbegriff belegt keine implementierte Funktion. Für Motion Matching, Motion Warping, Foot/Hand IK, Kompression und ein Netzwerkprotokoll für neue Traversal-Zustände ist vor einem weiteren spezialisierten Skill jeweils die tatsächliche, projektseitig verwendete Schnittstelle samt reproduzierbarem Test festzustellen. Die vorhandenen Spezialskills überschneiden sich bereits bei Kamera, Slide, Mantle und FP/TP. Der konkrete Fehler beim Lesen des Jolt-Vergleichs begründete dagegen einen eigenen Eintrag.

## Neuer Projekt-Skill und Prüfnachweis

`novacore-jolt-physics` erklärt, wie der Nutzer eines Testberichts den nativen Sweep, die optionalen Jolt-Rigid-Bodies und die isolierte CharacterVirtual-Vergleichsfixture erkennt. Dazu verlinkt der Skill acht Quellenpfade im eigenen Repository und beschreibt den einzeln gefilterten CTest-Lauf. Der Commit `675b01349f4bcc91d709453460bca687b20b470a` enthält genau eine neue Textdatei mit 24 Zeilen auf Basis `775a3313ef905b5341128d672d1bd7f5b70ec40b`. Branch `codex/mov26-jolt-controller-skill`. Die Tests prüfen die im Skill beschriebenen vorhandenen Verträge. Der Commit verändert keine Runtime. Der Skill und die zugehörigen Prüfungen sind seit [NovaCore-PR 122](https://github.com/YoungJibbit95/Novacore-Engine/pull/122) in main integriert.

| Prüfung | Beobachtung |
|---|---|
| Skillformat und Referenzen | `quick_validate.py` mit Python 3.10 und PyYAML 6.0.1 meldete für den neuen Skill und den Benutzer-Skill jeweils „Skill is valid!“. Alle acht im Text genannten Code-/Dokumentationspfade existieren im Kandidaten. |
| Jolt ausgeschaltet | Im vorhandenen MSVC-Debug-Build mit `NOVACORE_ENABLE_JOLT=OFF` meldete die isolierte Auswahl des CharacterVirtual-Tests mit `--no-tests=error` erwartungsgemäß einen Fehler. Der native KCC-Test lief erfolgreich. In diesem Build war kein zusätzlicher authored-collision-Test registriert. |
| Jolt eingeschaltet | Im vorhandenen Archivbuild `recovery/tech-20261202/physics-build`, Release, Jolt ON, lief der isolierte Vergleich erneut erfolgreich. SHA-256 der ausgeführten EXE `1eef926b46e6843091f2f847ebe16f9c71bee063454933b39183217c9ffb45af`. Alle fünf Routen liefen. Der Bordstein überschritt die 35-mm-Schwelle auf Tick 24, Spitze 0,320 m. Z-Endpositionen 4,00000 m bzw. 3,86501 m. Die anderen vier Routen blieben unter 35 mm. Der Lauf bestätigt die Interpretation der historischen Fixture. |

## Unabhängiges Review des Replay-Fixes

Commit `46bac82186ac724b58c67c939a4f0b7c88a712cc` ändert die Phasendauer des Sandbox-Skripts und den Regressionstest. Der Aufrufer `runEngineSandbox` prüft die tatsächliche simulierte Dauer und übernimmt die Replay-Telemetrie. Jede ausgegebene Phase ist jetzt positiv und höchstens so lang wie das Restbudget. Die vorherige Eingabereihenfolge und die längeren Skripte bleiben erhalten. Es ergaben sich keine Review-Findings.

Der KCC-Test lief im Release-Kandidatenbuild erfolgreich. Die Prüfung über `novacore_engine_sandbox --scenario movement_replay --ticks … --no-preview` erfolgte mit 1, 12, 13, 32, 48, 52, 53, 54, 96, 720, 721 und 4.294.967.295. Alle gültigen Werte lieferten Exit 0 mit der erwarteten Dauer zwischen 1 und 720 Ticks. Bei 13 Ticks lief auch die Variante ohne Sprint. Die öffentliche CLI lehnt 0 mit Exit 2 ab. Der direkte C++-Aufruf mit 0 liefert vertragsgemäß einen Tick.
