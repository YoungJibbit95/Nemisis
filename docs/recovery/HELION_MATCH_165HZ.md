# Helion im Netzwerkspiel · 22. November 2026

Referenzrechner: Ryzen 5 5500, RTX 3070 Ti mit 8 GiB, NVIDIA 616.92, Windows, optimierter Vulkan-Client mit 1920 × 1080 nativen Pixeln. Ein dedizierter Host, ein Grafikclient und die übrigen UDP-Spieler laufen auf demselben Rechner. Als langsames Bild gilt ein Anwendungsintervall über 1000/165 ms. Es endet bei Rückkehr aus der Präsentation. Die Profilerfassung verbindet CPU- und GPU-Werte anhand derselben Vulkan-Submission. Weitere Fahrten erfassen separat den vom Treiber gemeldeten Ausgang zum Display.

Der reguläre Mailbox-Modus des CLion-Release erreichte im Duell 3,13 ms und im 6v6 3,16 ms im p99. Im 6v6 lagen 25 von 13.364 Renderer-Intervallen über dem Ziel von 6,06 ms. Die technische Verbesserung mit dem größten Effekt auf zwölf Spieler war die Verlagerung der Vertexverformung auf die GPU. Die Tabellen unten zeigen zusätzlich zum Mittelwert die langsamen Einzelbilder und die Wirkung des Präsentationsmodus.

### Wo die Zeit verloren ging

* Im ersten 1v1-Schusswechsel mit CPU-Skinning verfehlten alle 142 Bilder mit neu verformtem Gegner das Budget. Bei gleichzeitigem Fix-Tick und neuer Gegnerpose dauerte das Intervall im Median 11,3 ms. Davon entfielen 3,6 ms auf die CPU-Verformung des Gegners, 1,7 ms auf die lokale Figur und 4,4 ms auf den Rendereraufruf. Die GPU-Pässe dauerten auf denselben Bildern im Median 1,4 ms. [Rohdaten mit Frame-Zuordnung](visual/2026-11-22-helion-165/cpu-duel/run-01/frame_cohorts.json)
* Mit zwölf aktiven Spielern kamen bis zu elf neue Gegner- oder Mitspielerposen in einem Bild zusammen. In einem Intervall von 81,4 ms entfielen 48,3 ms auf das CPU-Skinning von zehn anderen Figuren. Auch die GPU wurde zum Engpass. Der Schattenpass erreichte 5,18 ms im p95, die Welt 5,47 ms. Die Perzentile stammen aus getrennten Verteilungen. Die Vorlage mit CPU-Verformung umfasst 164 aufeinanderfolgende Submissions von Hosttick 127 bis 479. Sie verfehlte die ursprüngliche Randprüfung und ist als Diagnose abgelegt. [CPU-Intervalle](visual/2026-11-22-helion-165/cpu-6v6/run-01/cpu.csv) · [GPU-Pässe](visual/2026-11-22-helion-165/cpu-6v6/run-01/gpu_passes.csv)
* Nach der Verlagerung der Vertexverformung auf die GPU brauchte eine einzelne Fensterabfrage auf Helion immer noch 2,51 ms im Median und 5,78 ms im p99. Der Renderer fragte die Vulkan-Oberflächenfähigkeiten, Bildformate und Präsentationsmodi bei unveränderter Fenstergröße in jedem Bild neu ab. Die 1.659 über die Submission-ID zugeordneten Messungen grenzen diese Zeit gegen Zaun-, Acquire- und Present-Wartezeit ab. [Messung der Fensterabfrage](visual/2026-11-22-helion-165/gpu-surface-duel/run-01/backend.csv)

### Änderungen am normalen Spielpfad

Die CPU löst weiterhin Animation, Gelenke, Handkontakt und Waffensockets. Für die Vertexverformung überträgt sie die Gelenkmatrizen. Ein Vulkan-Compute-Pass schreibt die verformten Positionen, Normalen und UV-Koordinaten in den Vertexpuffer des jeweiligen Frames. Farb- und Schattenpass greifen auf dasselbe Ergebnis zu. Ein erschöpftes Speicherbudget oder fehlende Geräteunterstützung führen auf den CPU-Pfad zurück.

Der Renderer reagiert auf SDL-Ereignisse für Fenstergröße, Pixeldichte und Displaywechsel. Erneuerte Vulkan-Swapchains ermitteln ihre Fähigkeiten weiterhin vom Treiber. Änderungen, die der Treiber unabhängig von SDL bei Acquire oder Present meldet, lösen ebenfalls den Neuaufbau aus.

Für die elf weiteren Spieler verteilt der Client die regelmäßigen Posen nach Slot über die verfügbaren Frames. Nahe Figuren behalten 30 Animationsupdates pro Sekunde, entfernte Figuren 15. Sichtbarwerden, Spawn, Waffenwechsel und neu bestätigte Schüsse lösen unmittelbar ein Update aus. Die Position der Figur folgt weiterhin der Netzwerk-Simulation. Die Skelettauswertung verwendet die vorbereitete Elternreihenfolge. Beim Wechsel von Animationsclips entstehen Fehlertexte nur für tatsächlich ungültige Kurven.

Ein 6v6-Zwischenlauf wies bei fünf von 3.841 Bildern Budgetüberschreitungen auf. Die Submissions 516, 517 und 535 benötigten allein für die ersten Uploads sichtbarer Spieler 12,34, 10,20 und 10,78 ms. Der Client bereitet die Teilnehmer der ausgehandelten Teamgröße jetzt über mehrere Lobby-Bilder vor und meldet sich anschließend beim Server bereit. Die Figuren teilen die unveränderliche Bind-Geometrie. Jede Figur hat eigene Pose-, Vertex- und Waffen-Zustände. [Zeitreihen des Zwischenlaufs](visual/2026-11-22-helion-165/full-detail-6v6/run-01/cpu.csv)

Die nahen Operatoren behalten 325.746 Indizes und sieben Materialbereiche. Für kleinere projizierte Figuren verwendet der Renderer 124.272 beziehungsweise 46.695 Indizes aus demselben Modell. Der Schattenpass bestimmt die Detailstufe auch für Schattenwerfer außerhalb des Kamerabildes. Verformung, Texturen und Gelenke verwenden alle Stufen gemeinsam. Die eingesparten Indizes werden pro Submission für Farb- und Schattenpass gezählt.

### Messung mit derselben Programmdatei

Alle vier Varianten liefen mit Release-Client `608e003cbd7b`, Host `4addbebac5eb` und denselben 96 geprüften Laufzeitdateien, darunter 31 Shader. Jeder der drei Läufe je Variante hatte zwei Sekunden Vorlauf. Gewertet wurden die Submissions zu den Hostticks 120–479. Perzentile und FPS in der Tabelle sind über die einzelnen Bildintervalle aller drei Läufe berechnet. [Vollständige Verteilungen, Hashes und Paarungen](visual/2026-11-22-helion-165/final-pooled.json)

| Modus | Bilder | Ø FPS | p95 | p99 | p99,9 | Maximum | Über 6,06 ms |
|---|---:|---:|---:|---:|---:|---:|---:|
| 1v1, Verformung auf CPU | 10.265 | 572 | 4,78 ms | 7,83 ms | 18,87 ms | 29,55 ms | 251 (2,45 %) |
| 1v1, Verformung auf GPU | 15.461 | 858 | 2,00 ms | 4,47 ms | 13,02 ms | 95,43 ms | 88 (0,57 %) |
| 6v6, Verformung auf CPU | 1.084 | 61 | 45,56 ms | 58,22 ms | 66,55 ms | 79,74 ms | 662 (61,07 %) |
| 6v6, Verformung auf GPU | 12.599 | 700 | 2,25 ms | 3,58 ms | 16,36 ms | 91,01 ms | 77 (0,61 %) |

Die drei gewerteten GPU-Squad-Runden hatten 2, 75 und 0 Budgetüberschreitungen. Ihr Server bestätigte im Messfenster insgesamt 202 Schüsse und 163 Treffer. Die CPU-Vergleichsrunden hatten 200 Schüsse und 162 Treffer. Ein zusätzlicher GPU-Versuch mit zwölf verbundenen Teilnehmern ist separat abgelegt. Der Grafikclient und sein zugeordneter Gegner bewegten sich, erreichten aber die Schussposition bis Rundenende nicht. Die 4.355 Intervalle dieses Versuchs hatten acht Überschreitungen. Die Auswahlbedingung war Kampflast und wurde unabhängig von der Framezeit geprüft. [Hostprotokoll dieser Runde](visual/2026-11-22-helion-165/final-squad-gpu/run-02/server.log)

Im langen Ende der Verteilung kostet der CPU-Pfad im 6v6 im Mittel 13,54 ms allein für die Verformung der anderen Figuren. In den langsamen GPU-Bildern desselben Szenarios liegen durchschnittlich 3,79 ms im Present-Aufruf und 2,96 ms in der Aktualisierung der anderen Figuren. Der längste GPU-Duellframe enthielt 93,08 ms in `vkQueuePresentKHR` bei 0,58 ms zeitgestempelter GPU-Arbeit. Beim längsten GPU-Squadframe lagen 89,82 von 91,01 ms im Present-Aufruf. Diese CPU-Zeiten grenzen die blockierende Schnittstelle ein. Die Ursache innerhalb von Treiber, Betriebssystem und Desktop-Komposition bleibt offen. [Duell-Submission 6469](visual/2026-11-22-helion-165/final-duel-gpu/run-01/backend.csv) · [6v6-Submission und GPU-Zeitstempel](visual/2026-11-22-helion-165/final-squad-gpu/run-03/frame_cohorts.json)

Gewichtet über alle gewerteten 6v6-GPU-Bilder entfielen 54,47 % der sonst eingereichten Weltindizes und 65,76 % der Schattenindizes. Ein zusätzlicher, separat aufgezeichneter 6v6-Lauf zeigt alle drei Operator-Detailstufen mit sichtbaren Körpern, Waffen, Materialien und Architektur. In Submission 432 waren sechs ferne und fünf nahe Figuren in der Sichtprüfung. Das Bild enthält rund 846.630 Welt- und 637.042 Schattendreiecke. Ein echtes Duell lieferte außerdem getrennte Aufnahmen vom eigenen Schuss und vom schießenden Gegner. Der Fenstertest erfasste mit aktivierter Vulkan-Synchronisationsvalidierung den Wechsel von 1280 × 720 auf 1024 × 661 ohne Validierungsfehler. [6v6-Bild](visual/2026-11-22-helion-165/final-6v6-visual/far-submission-432.png) · [Bildzuordnung](visual/2026-11-22-helion-165/final-6v6-visual/summary.json) · [Schusswechsel](visual/2026-11-22-helion-165/final-combat-visual/summary.json) · [Fensterprüfung](visual/2026-11-22-helion-165/wsi-validation/validation-resize.log)

### Präsentation des regulären CLion-Clients

Release `1db91987ee5a` enthält zusätzlich die Wahl der Präsentationsrichtlinie für die Messung. Der normale Start bevorzugt auf dieser Grafikkarte Mailbox. Die unveränderten 1080p-Helion-Ressourcen und das aktualisierte Nysa-Assetverzeichnis waren in allen neun Vergleichsrunden identisch. Windows meldete 1920 × 1080 bei 165 Hz für den primären Bildschirm. [Gepoolter Modusvergleich samt Hashes und Einzelrunden](visual/2026-11-22-helion-165/presentation-comparison.json)

| Modus | Bilder | Ø FPS | p95 | p99 | p99,9 | Maximum | Über 6,06 ms |
|---|---:|---:|---:|---:|---:|---:|---:|
| 1v1, Mailbox | 16.990 | 943 | 1,86 ms | 3,13 ms | 8,21 ms | 24,61 ms | 51 (0,30 %) |
| 6v6, Mailbox | 13.364 | 744 | 2,15 ms | 3,16 ms | 7,38 ms | 31,79 ms | 25 (0,19 %) |
| 6v6, Immediate | 13.484 | 749 | 2,19 ms | 2,65 ms | 3,98 ms | 9,00 ms | 2 (0,015 %) |

Die verbliebenen langsamen Bilder haben mehrere Ursachen. Im längsten Mailbox-6v6-Intervall waren sieben neue Posen fällig. Die Aktualisierung der Figuren beanspruchte 13,14 ms, der gesamte gemessene Frameaufruf 16,74 ms. Dazu kamen 0,53 ms Fix-Tick-Arbeit und rund 14,52 ms außerhalb dieser beiden Bereiche. Die zugeordneten GPU-Pässe dauerten 1,06 ms. Beim längsten Mailbox-Duellbild entfielen 17,47 von 24,61 ms auf die HUD-Phase. Diese Werte messen verstrichene Zeit einschließlich möglicher Unterbrechungen des Threads. [6v6-Submission 1517](visual/2026-11-22-helion-165/wsi-squad-auto/run-02/cpu.csv) · [Duell-Submission 2235](visual/2026-11-22-helion-165/wsi-duel-auto/run-01/cpu.csv)

Die hohe Einreichungsrate unter Mailbox lässt keinen unmittelbaren Rückschluss darauf zu, wie viele unterschiedliche Bilder der Monitor gezeigt hat. In einer weiteren 6v6-Runde endete der Spieltest regulär. Die zusätzliche PresentMon-2.6-Aufzeichnung erhielt vom Betriebssystem keine Berechtigung für die ETW-Sitzung. Der Versuch lieferte deshalb keine zugeordneten Displayzeitstempel. [ETW-Protokoll](visual/2026-11-22-helion-165/display-trace/presentmon.log) · [Messumfang von PresentMon](https://github.com/GameTechDev/PresentMon/blob/v2.6.0/README-ConsoleApplication.md)

### Ausgabe zum 165-Hz-Display

Release `0d65131aa492` kann unter `NOVACORE_CAPTURE_PRESENT_TIMING=1` die Vulkan-Erweiterung `VK_EXT_present_timing` nutzen. Der Treiber meldete für die 1080p-Mailbox-Swapchains die Stufe `IMAGE_FIRST_PIXEL_OUT`. Ihre Zeitstempel messen den Ausgang der Präsentation zum Display in Nanosekunden. Die Zeitdomäne ist stufenlokal, sodass Differenzen innerhalb einer Fahrt gültig sind. Die Zuordnung zur Anwendung verwendet die Submission-ID. Die Reaktionszeit des Panels bleibt ungemessen. [Definition der Vulkan-Präsentationsstufen](https://docs.vulkan.org/refpages/latest/refpages/source/VkPresentStageFlagBitsEXT.html)

| 6v6-Fahrt | Submissions im Fenster | Positive Ausgangszeitstempel | Beobachtete Intervalle | Median | p99 | Maximum |
|---|---:|---:|---:|---:|---:|---:|
| 1 | 1.976 | 988 | 987 | 6,0606 ms | 6,0611 ms | 6,0616 ms |
| 2 | 1.986 | 993 | 992 | 6,0606 ms | 6,0611 ms | 6,0615 ms |
| 3, finaler CLion-Build | 1.972 | 984 | 983 | 6,0606 ms | 6,0611 ms | 30,3031 ms |

Alle drei Runden waren 6v6-Schusswechsel mit 600 Hostticks. In den ersten beiden Messfenstern gab es durchgehend positive Ausgangszeitstempel im 165-Hz-Takt. Der finale CLion-Release `40724067c330` prüft zusätzlich Wechsel der Zeitdomäne und Ausgabefehler. Im dritten Fenster gab es zwei größere Abstände zwischen positiven Zeitstempeln. Zwischen Submission 738 und 742 lagen 30,30 ms, zwischen 1059 und 1063 waren es 12,12 ms. Bei den dazwischenliegenden Einreichungen war der tatsächliche Ausgang unbekannt. Die GPU-Arbeit der betreffenden Submissions lag unter 1 ms. Von insgesamt 2.962 beobachteten Intervallen lagen 2.960 unter anderthalb Refreshperioden. Der p99 lag in jeder Fahrt bei 6,0611 ms. [Fahrt 1](visual/2026-11-22-helion-165/native-display-squad/run-01/display-intervals.json) · [Fahrt 2](visual/2026-11-22-helion-165/native-display-squad/run-02/display-intervals.json) · [Finaler Release mit den beiden Lücken](visual/2026-11-22-helion-165/native-display-release/run-01/display-intervals.json)

Der Treiber lieferte für 2.965 von 5.934 Einreichungen positive Ausgangszeitstempel. Die übrigen sind als unbekannt verzeichnet. Alle drei Runden hatten eine stabile Zeitdomäne. Bei aktivierter Messung reichte der Client etwa 330 Bilder/s ein. Drei Kontrollrunden mit derselben Programmdatei wie Fahrt 1 und 2 und deaktivierter Ausgabeabfrage kamen auf 769 FPS, 2,53 ms im p99 und 5 von 13.842 Intervallen über Budget. Ein vierter Kontrollversuch verfehlte die Kampflast und ist separat im Laufprotokoll erhalten. Die uninstrumentierten Fahrten sind der Maßstab für den Renderer. [Kontrollrunden](visual/2026-11-22-helion-165/native-control-squad/pooled-control.json) · [Bedeutung fehlender Vulkan-Zeitstempel](https://docs.vulkan.org/refpages/latest/refpages/source/VkPastPresentationTimingEXT.html)

### Reproduktion

Aus dem Nemisis-Hauptordner mit dem konfigurierten CLion-Preset:

```powershell
cmake --build build/playtest-vulkan --target nemisis_game nemisis_match_server
$build = 'build/playtest-vulkan'
python -B tools/profile_match.py "$build/nemisis_match_server.exe" "$build/nemisis_game.exe" build/helion-mailbox-6v6 --runtime-root $build --team-size 6 --runs 3 --present-mode auto
```

Für das Duell wird `--team-size 1` verwendet. `--present-mode immediate` wählt die ungebremste Referenz. `--cpu-skinning` erzwingt den CPU-Vergleich mit demselben Client. Jeder Aufruf erhält ein neues Ausgabeverzeichnis. Die Fenster werden vom Spiel regulär nach der Runde geschlossen.

Für eine separate Ausgabemessung vor dem Start in PowerShell `$env:NOVACORE_CAPTURE_PRESENT_TIMING='1'` setzen und den Mailbox-Aufruf mit einem neuen Ausgabeverzeichnis wiederholen. `python -B tools/analyze_match_display.py <Laufordner/run-01> --output <Bericht.json>` ordnet die Ausgangszeitstempel den gewerteten Submissions zu. Für die uninstrumentierte Kontrollfahrt gilt `$env:NOVACORE_CAPTURE_PRESENT_TIMING='0'`.

Alle 61 Nemisis-Tests bestanden im abschließenden Durchlauf, davon 54 ohne GPU-Label und sieben GPU-Tests. Eine ursprüngliche Cook-Prüfung entdeckte die hinzugekommenen LOD-Verweise. Sie prüft nun die neuen Indexbereiche und vergleicht die ursprüngliche Geometrie weiterhin vollständig. Elf NovaCore-Tests und elf Fixtures für die Auswertung bestanden ebenfalls. Die optionale native Zeitmessung bestand einen Fenstergrößenwechsel bei aktivierter Vulkan-Synchronisationsvalidierung und meldete zwei erfolgreiche Swapchains ohne Abfragefehler. [54 Nemisis-Prüfungen](visual/2026-11-22-helion-165/validation/final-non-gpu.log) · [Sieben GPU-Prüfungen](visual/2026-11-22-helion-165/validation/final-gpu.log) · [Engine-Prüfungen](visual/2026-11-22-helion-165/validation/engine-headless.log) · [Validierung der Ausgabetimestamps](visual/2026-11-22-helion-165/native-display-resize/validation-resize.log)
