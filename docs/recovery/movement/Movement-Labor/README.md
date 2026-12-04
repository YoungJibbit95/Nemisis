# Nemisis-Bewegungslabor

Sechs Routen verwenden den Spielmotor `stepFacilityMotor`, die aufgelöste Kollision, `updateCameraRig` und die prozedurale Animationsauswertung. Jede Route beginnt mit einem frischen Zustand und läuft 150 Ticks bei 60 Hz. Die Ticknummern der CSV beginnen bei eins. Die flachen Routen haben einen einzigen Bodencollider. Wand und Vorsprung stammen aus der tatsächlichen Dev Range.

| Route | Eingabe oder Ausgangslage | Messung der Baseline |
|---|---|---|
| stop | 45 Ticks vorwärts gehen, dann loslassen | 5,2 m/s nach 7 Ticks. Ab Loslassen 15 Ticks und 0,405 m bis zum Stillstand. |
| reverse | Nach 45 Ticks den Stick vollständig umkehren | Erste negative Längsgeschwindigkeit im fünften Gegentick. |
| jump | Ein Bodensprung bei Tick 16 | Scheitel bei 1,167 m auf Tick 35. Erneuter Bodenkontakt auf Tick 51, 35 Tickintervalle bzw. 0,583 s nach Auslösung. |
| slide | 45 Ticks sprinten, auf Tick 46 Slide drücken | Einstieg bei 10,0 m/s, 53 Sliding-Ticks. Vom letzten Sprint-Tick bis zum letzten Slide-Tick 6,154 m. |
| mantle | 2,1 m vor der Vorderkante der Trainingsledge starten, mit Sprint anlaufen, auf Tick 7 springen und bis zum Mantle halten | Mantle ab Tick 36. Auf Tick 50 stehen die Füße auf `ledge_training_mid` in 1,30 m Höhe. |
| wall | Bereits in der Luft entlang `wallrun_left_panel_a` einsetzen, auf Tick 18 abspringen, auf Tick 26 die Energieplattform auslösen | 17 Wandlaufticks. Wandabsprung und Plattformwurf jeweils ein Ereignis. Landung auf `ramp_left_slide` bei Tick 68. |

Die Simulation und alle CSV-Felder außer den beiden Zeitspalten sind bei identischen Eingaben auf demselben geprüften Build vergleichbar. Die Wandroute beginnt absichtlich neben der Wand. Der Anlauf aus freier Bewegung braucht eine eigene Prüfung. Die Zeitwerte messen einen Motoraufruf inklusive Kollision bzw. den Aufbau des prozeduralen Animationsframes auf der CPU. CSV-Ausgabe, Skelett-Sampling, IK, Rendering und GPU-Skinning liegen außerhalb dieser Messbereiche. Das Labor zeichnet keine Augen-zu-Display-Latenz auf.

## Reproduzieren

Das CMake-Ziel `nemisis_movement_trace` verwendet dieselben Komponenten wie das Spiel. Beispiel für ein Windows-Release aus dem Repository-Hauptverzeichnis:

```powershell
cmake --build build/lab --config Release --target nemisis_movement_trace
& ./build/lab/Release/nemisis_movement_trace.exe configs/movement/player_movement.json > Wiederholung.csv
& ./build/lab/Release/nemisis_movement_trace.exe docs/recovery/movement/Movement-Labor/Stopptest-12.json > Vergleich.csv
```

Der Beispielpfad setzt einen entsprechend konfigurierten Buildordner voraus. Bei einem Single-Config-Generator liegt die EXE direkt im Buildordner.

Die archivierte Baseline stammt vom Nemisis-Ziel `nemisis_movement_trace` aus `ad1ac56d14739ab4b1a8c2270a7fd143a138fd85`. Der Pfaddiff der verwendeten Spielmodule gegen den anfänglichen CLion-Stand `ec7b5bfcf4a60894cd243a0f1dd557d3017739f4` war leer. Das Release-SDK stammt aus NovaCore `46bac82186ac724b58c67c939a4f0b7c88a712cc`, MSVC 19.44, x64, ohne Jolt/Vulkan. Für eine exakte Wiederholung diese Revisionen einsetzen. Spätere Änderungen am aktiven Checkout können die Messwerte verändern. Die Spalten `crouched` und `crouch_alpha` zeigen auch das Aufrichten nach einem Slide. Der Stoppvergleich verwendet identische Eingaben. Auf der Mantle-Route löst die Eingabe beim tatsächlichen Eintritt in den Mantle.

## A/B-Abnahme

Das Vergleichsprofil verändert ausschließlich die Bodenreibung von 9,5 auf 12. Der Bremsweg beim Gehen sinkt von 0,405 m auf 0,305 m, die Dauer von 250 ms auf 200 ms. Diese Dateien sind Entwicklungsdaten. Eine Übernahme ins gemeinsame Match-Tuning braucht einen menschlichen Gegenvergleich mit Gehen, kurzem Antippen, Gegenlenken und präzisem Anhalten an derselben Kante.

[Baseline](Baseline.csv) · [Vergleich](Stopptest-12.csv) · [Vergleichsprofil](Stopptest-12.json)
