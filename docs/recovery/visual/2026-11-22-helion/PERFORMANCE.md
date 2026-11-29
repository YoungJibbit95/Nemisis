# Performance-Abnahme Helion

Windows, Ryzen 5 5500, GeForce RTX 3070 Ti, Treiber 32.0.16.1692. Vulkan-Release mit Jolt, M4 und Hand-IK. Die Helion-Läufe liefen nacheinander auf demselben gemeinsam genutzten Desktop. Nach 90 Sekunden Wartezeit liefen weiterhin unabhängige Vulkan-Prototypprozesse. Zwischen den Reihen waren zudem Headless-Matchtests aktiv. Game-Basis `e1d8801bb249bacb3afd0c8377d1bc08f4be481c`, NovaCore-Basis `fbbbfb3a18e945c28c2dc0bc7c5a8d8f8d541f56`, jeweils mit lokalen Änderungen.

Helion-EXE SHA-256 `cd4a38734eb9c341999124c7db55a18d8ff7420aee6f00a572f76d248bed44bd`. Die 540-Tick-Läufe verwenden die native 1920 × 1080 Vulkan-Swapchain. Der Ablauf fährt ab dem Südeingang Sprint, Slide, Sprung, ADS und Salven sowie Nachladen. Pro Lauf beginnt die Aufzeichnung nach mindestens zwölf erfolgreichen Presents und dem ersten bestätigten Reflexions-Draw. Die Zeitstempel werden bis zum Ende gesammelt und dann ausgegeben. Die Läufe enden nach exakt 540 Simulationsschritten zu 60 Hz. Die drei Prozesse lieferten denselben Endpunkt und Trefferstand. [JSON und Hardwarezustand](benchmark/summary.json) · [Framewerte](benchmark/frametimes.csv)

Der historische Vergleich behält 900 Frames pro Prozess und die Fenstermethode des Audits bei. Die Anzahl simulierter Ticks, Schüsse und Aufwärmzeit kann abweichen. Der erste asynchrone Reflexions-Upload kann in das Messfenster fallen. Geometrie, Materialien, Sichtwaffe, HUD und Rendering änderten sich zusammen. Die geteilte Rechnerlast und die unterschiedlichen Bildinhalte begrenzen den Vergleich. Die Werte dokumentieren das beobachtete Laufverhalten. [Helion-Framedaten](legacy-frametimes.csv) · [Audit-Framedaten](../2026-11-22/facility-frametimes.csv)

| Lauf | Frames | Ticks | Ø FPS | p50 ms | p95 ms | p99 ms | Max. ms | Schüsse / Treffer |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 540 Ticks · 1 | 1.565 | 540 | 174,15 | 5,54 | 9,91 | 11,43 | 12,84 | 13 / 4 |
| 540 Ticks · 2 | 1.859 | 540 | 206,92 | 4,43 | 8,71 | 11,03 | 19,02 | 13 / 4 |
| 540 Ticks · 3 | 1.047 | 540 | 118,92 | 7,99 | 14,11 | 19,56 | 42,36 | 13 / 4 |
| Audit 1280 × 720 · 1 | 900 | 632 | 85,57 | 10,10 | 22,52 | 43,74 | 82,36 | 21 / 6 |
| Audit 1920 × 1080 · 1 | 900 | 469 | 115,17 | 8,47 | 12,73 | 15,77 | 27,55 | 12 / 6 |
| Audit 1920 × 1080 · 2 | 900 | 367 | 147,33 | 6,62 | 10,00 | 11,57 | 17,12 | 12 / 6 |
| Audit 1920 × 1080 · 3 | 900 | 414 | 130,50 | 7,33 | 12,05 | 13,48 | 20,20 | 12 / 6 |
| Helion 1280 × 720 · 1 | 900 | 1.360 | 39,54 | 15,06 | 79,55 | 135,36 | 322,16 | 42 / 4 |
| Helion 1920 × 1080 · 1 | 900 | 1.153 | 46,74 | 13,76 | 64,91 | 102,81 | 160,73 | 42 / 4 |
| Helion 1920 × 1080 · 2 | 900 | 394 | 136,98 | 7,16 | 12,55 | 14,72 | 17,43 | 12 / 4 |
| Helion 1920 × 1080 · 3 | 900 | 938 | 57,58 | 10,43 | 52,73 | 128,14 | 196,18 | 42 / 4 |

## Histogramme

Anzahl der Frames je Zeitintervall in Millisekunden. Die Grenzen sind die exakten Bildbudgets bei 144, 120, 90, 60 und 30 Hz. Perzentile verwenden den aufgerundeten Rang, Ø FPS ist 1000 geteilt durch das arithmetische Mittel der Intervalle.

| Lauf | ≤ 6,94 | > 6,94 bis 8,33 | > 8,33 bis 11,11 | > 11,11 bis 16,67 | > 16,67 bis 33,33 | > 33,33 |
|---|---:|---:|---:|---:|---:|---:|
| 540 Ticks · 1 | 1.097 | 242 | 206 | 20 | 0 | 0 |
| 540 Ticks · 2 | 1.587 | 150 | 104 | 14 | 4 | 0 |
| 540 Ticks · 3 | 356 | 218 | 325 | 129 | 18 | 1 |
| Audit 1280 × 720 · 1 | 86 | 136 | 350 | 235 | 75 | 18 |
| Audit 1920 × 1080 · 1 | 218 | 209 | 351 | 117 | 5 | 0 |
| Audit 1920 × 1080 · 2 | 520 | 195 | 170 | 14 | 1 | 0 |
| Audit 1920 × 1080 · 3 | 388 | 198 | 226 | 86 | 2 | 0 |
| Helion 1280 × 720 · 1 | 119 | 48 | 143 | 181 | 210 | 199 |
| Helion 1920 × 1080 · 1 | 77 | 66 | 173 | 221 | 220 | 143 |
| Helion 1920 × 1080 · 2 | 423 | 171 | 214 | 90 | 2 | 0 |
| Helion 1920 × 1080 · 3 | 153 | 119 | 229 | 179 | 131 | 89 |

## Phasen und Speicher

`pre_frame_ms` umfasst feste Ticks und verstrichene Zeit vor dem Frame-Callback. `scene_ms` misst den Frame-Callback bis zur Renderer-Übergabe, einschließlich fälliger Pose-Updates und Szenenaufbau. `renderer_wall_ms` umfasst CPU-Submission und mögliche Wartezeit auf Treiber oder GPU. Jeder Wert beschreibt das Perzentil seiner eigenen Phase. GPU-Zeitstempel pro Pass fehlen. Das Budgetprofil mit zwölf Spielern blieb offen.

| 1080p-Lauf | Warmlauf (Presents) | Vor Frame p95 / p99 ms | Szenenaufbau p95 / p99 ms | Renderer p95 / p99 ms |
|---|---:|---:|---:|---:|
| 1 | 129 | 0,43 / 0,58 | 3,30 / 4,25 | 6,97 / 7,96 |
| 2 | 139 | 0,39 / 0,65 | 2,68 / 3,20 | 6,07 / 7,78 |
| 3 | 176 | 1,26 / 4,68 | 4,04 / 5,59 | 9,75 / 12,28 |

Die Messläufe meldeten gerichtete Schatten aktiv, Himmelsreflexionen angefordert und aktiv und SDL-Audio bereit. Sie endeten bei gleicher Position `[0, 0, -0.62422]`, 13 Schüssen und 4 Treffern. Vulkan meldete 476.165.632 Byte Materialbilder (454,11 MiB) und 0 Budgetablehnungen. Im Audit waren es 559.350.784 Byte bzw. 533,44 MiB. Materialbilder umfassen hier auch die IBL-Bilder. Der Zähler deckt einen Teil des Grafikspeichers ab. [Vulkan-Protokoll](benchmark/run-1.log)

Der Renderer teilte sich im einzelnen Facility-Start 17.353.336 Byte statische CPU-Vertex- und Indexdaten mit dem Assetkatalog. Nach den Kartenwechseln waren es 20.697.684 Byte. Der Wert zählt die weiterverwendeten Geometriedaten, die der Renderer zuvor zusätzlich kopiert hatte. Texturen, dynamische Formdaten und weiterer Prozess-RAM haben eigene Lebensdauern. Der zusätzliche Deployment-Lauf endete bei 1.044.502.016 Materialbild-Byte, 62 Bildern und 0 Budgetablehnungen. Der Audit-Lauf meldete 1.051.520.000 Byte, 48 Bilder und sechs Ablehnungen. [Kartenwechsel-Protokoll](deployment-vulkan.txt) · [Audit-Protokoll](../2026-11-22/deployment-vulkan.txt)
