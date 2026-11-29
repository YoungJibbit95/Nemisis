# Lore-Karten in Blender

Das Skript öffnet die beiden gekochten Render-Layer einer Lore-Karte, zeigt auf Wunsch die Kollisionsvolumen als Drahtgitter und erstellt einen Kamerastand für die Geometrieprüfung. Verfügbare Karten sind `helion`, `kairon`, `orison`, `nysa`, `khepra`, `boreas` und `umbra`.

## Öffnen und prüfen

Vom Repository-Hauptordner in einer Shell mit Blender im Pfad ausführen. Die erzeugte Datei anschließend in Blender öffnen.

```powershell
blender --background --python-exit-code 1 --python tools/blender/open_lore_map.py -- nysa --save-blend "$env:TEMP/nysa-art-review.blend"
```

Mit lokal installiertem `bpy` lässt sich dasselbe Skript direkt ausführen. Das lokale Testsetup verwendet Python 3.11, `bpy==4.3.0` und `numpy==1.26.4`.

```powershell
$env:PYTHONPATH = 'F:/Coding/.nemisis-blender-runtime'
py -3.11 tools/blender/open_lore_map.py nysa --render docs/map_concepts/nysa/blender-overview.png
```

Die Sammlung `core` enthält Baukörper und Spielflächen, `detail` enthält Ausstattung und dekorative Geometrie. `Prop Instances`, `Natural Model Instances` und `Industrial Model Instances` enthalten die jeweils separat platzierten Nahmodelle als geteilte Sammlungsinstanzen. Im Outliner lässt sich `Collision Reference` einblenden. Sie zeigt die soliden Volumen, die Kartenbegrenzung und Startpunkte aus `assets/maps/prototypes/<karte>.map`. Die Vorschaukamera liegt gemeinsam mit der Studiobeleuchtung in `Preview`. Ein Blender-Meter entspricht einem Spielmeter. Blender stellt den GLB-Import automatisch auf Z-up um. Raumpunkte aus der Map mit `(X, Y, Z)` erscheinen in Blender bei `(X, −Z, Y)`. [Naturmodule und Nah-/Fernansichten](NATURMODULE.md)

Für eine Kamera auf Spielhöhe werden Position und Ziel in Spielkoordinaten angegeben. Wähle beide Punkte anhand des Grundrisses in Blender oder der ursprünglichen Map-Datei.

```powershell
blender --background --python-exit-code 1 --python tools/blender/open_lore_map.py -- nysa --render "$env:TEMP/nysa-perspektive.png" --eye -8 1.7 12 --look 0 1.7 0
```

Cycles läuft standardmäßig auf der CPU. Bei einer verfügbaren NVIDIA-GPU mit OptiX unterstützt das Skript `--device optix`.

## Änderungen übergeben

Verschiebe und ergänze Mesh-Objekte in ihrer vorgesehenen Sammlung. Der Karten-Cooker bündelt Meshes pro Layer. Einzelne zusammenhängende Bauteile kannst du im Edit-Modus mit `L` unter dem Mauszeiger auswählen und bei Bedarf mit `P` ausgliedern. Behalte beim Einpassen in den Blockout den Maßstab und die Weltplatzierung bei. Speichere die geänderte `.blend` mit dem Kartenkürzel in einem Quellordner oder im vereinbarten Review-Pfad. Aus der gespeicherten Arbeitsdatei lassen sich zwei GLBs in einem frischen Übergabeordner erstellen.

```powershell
blender --background --python-exit-code 1 --python tools/blender/open_lore_map.py -- nysa --edited-blend "$env:TEMP/nysa-art-review.blend" --export-dir "$env:TEMP/nysa-export-review"
```

Der Export nutzt die Auswahl der jeweiligen Sammlung, GLB, Y-up, ausgewertete Modifikatoren und Tangenten für UV-Meshes. Vorschau, Kollisionsreferenz und die drei Instanzsammlungen bleiben in der Arbeitsdatei. Der Karten-Cooker besitzt seine aktuellen Eingaben in `tools/assets/lore_maps/`. Übertrage dauerhaft übernommene Änderungen zuerst in die Eingaben oder ergänze dort einen nachverfolgbaren Import der Künstlerdatei. Für versetzte Wände, Türen, Deckungen und Rampen müssen die zugehörigen Map-Volumen zusammen mit der Grafik angepasst und erneut geprüft werden. Bei Änderungen an den instanzierten Objekten prüfe zusätzlich die Nah- und Fernmodelle sowie die `prop`- und `model`-Positionen in der Kartendatei.

## Abnahme

- Die Vorschau zeigt das importierte Render-Mesh. Kontrolliere Framing, Umrisse, Materialzuordnung und Maßstab im Verhältnis zur Spielfigur.
- Blende die Kollisionsreferenz ein und kontrolliere Lage von Laufdeck, Türen, Deckung, Startpunkten und Randbegrenzung.
- Importiere die beiden Übergabe-GLBs erneut in eine saubere Blender-Datei und prüfe ihre Lage gegeneinander und zur Kollisionsreferenz. Kontrolliere besonders Flächennormalen, UVs und den Umfang der Materialslots.
- Prüfe die integrierte Fassung am normalen Kartenstart mit beiden Zugängen und jedem Ebenenwechsel. Verifiziere lesbare Figuren vor hellen und dunklen Flächen, freie Türen und den Materialwechsel im Spiel.

Der Blender-4.3-Test an Nysa umfasste Import, Speichern und erneutes Öffnen der `.blend`, Export beider GLBs und erneuten Import. Beide Layer behielten zusammen 119.585 Dreiecke und ihre äußeren Modellgrenzen bis auf weniger als einen Millimeter. In den drei Instanzsammlungen blieben fünf Objekte, vier Naturmodule und zwei Industriemodule platziert. Die Kollisionsreferenz enthielt alle 117 soliden Volumen der geprüften Kartendatei.

## Gerenderte Kartenansichten

Die Geometrieansichten zeigen die gekochten Kartenmeshes mit ihren PBR-Texturen. Blender Cycles verwendet für die Außenansichten ein Studio-Umgebungslicht. Die Innenansichten zeigen die eingerichteten Räume aus Spielhöhe mit einer zusätzlichen Studioleuchte. Die Tages- und Nachtbeleuchtung im Spiel verwendet separate Himmel und Laufzeiteinstellungen. Für die Reproduktion `--width 960 --samples 12` in der Übersicht und `--width 960 --samples 16` in der Innenansicht verwenden. Alle Koordinaten sind im Spielraum angegeben. [Natürliche Texturquellen und Backparameter](../../assets/source/textures/lore_surfaces/README.md)

| Karte | Modellübersicht | Innenansicht | Kamera X/Y/Z | Ziel X/Y/Z |
| --- | --- | --- | --- | --- |
| Helion Station | [Übersicht](helion/blender-overview.png) | [Zollhalle](helion/blender-interior.png) | −8,5 / 1,7 / −5,5 | −17,2 / 1,35 / 4 |
| Kairon-9 | [Übersicht](kairon/blender-overview.png) | [Messlabor](kairon/blender-interior.png) | −18,5 / 5,7 / −6 | −25,7 / 5,45 / 3 |
| Orison Prime | [Übersicht](orison/blender-overview.png) | [Arc-Archiv](orison/blender-interior.png) | −20,2 / 5,7 / 5,3 | −24,5 / 5,45 / 13,5 |
| Nysa-3 | [Übersicht](nysa/blender-overview.png) | [Probenlabor](nysa/blender-interior.png) | −44 / 1,68 / 47 | −51,35 / 1,30 / 46,06 |
| Khepra | [Übersicht](khepra/blender-overview.png) | [Kühlpumpen](khepra/blender-interior.png) | −2,8 / 1,7 / 21 | 4,2 / 1,35 / 26 |
| Boreas-17 | [Übersicht](boreas/blender-overview.png) | [Datenarchiv](boreas/blender-interior.png) | 6,7 / 1,7 / −5,9 | −3,6 / 1,45 / 3,2 |
| Umbra Null | [Übersicht](umbra/blender-overview.png) | [Kernkontrolle](umbra/blender-interior.png) | 5,7 / 1,7 / 23,2 | −3,9 / 1,45 / 28,3 |

