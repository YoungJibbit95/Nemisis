# Von der Lore zur spielbaren Karte

[Atlas öffnen](index.html) · [Blender-Workflow](BLENDER.md) · [Geometrieprüfung](ABNAHME.md) · [Mehrspielerpläne und Serverdaten](MEHRSPIELER.md)

Die sieben Kapitel im Atlas führen vom Zielbild über die Wegeskizze zur tatsächlich gekochten Geometrie. Das Panorama legt Atmosphäre, Gebrauchsspuren und Materialkontraste fest. Für Abstände und Kollision gelten die Meterwerte im Layout. Ein Blender-Render zeigt dieselben Modelle mit Studiobeleuchtung. Das Spiel verwendet seine eigene Kamera, Sky-Einstellungen und Beleuchtung.

## Spielen

Im Nemisis-Checkout öffnet das folgende Kommando die Orison-Karte mit dem gebauten Vulkan-Client. Als weitere Kürzel stehen `helion`, `kairon`, `nysa`, `khepra`, `boreas` und `umbra` zur Wahl.

```powershell
.\tools\play_lore_map.ps1 -Map orison
```

In CLion das Preset **Nemisis - Latest Dev (Vulkan Release)** wählen und das Ziel `nemisis_game` bauen und starten. Im Play-Reiter lassen sich alle sieben Schauplätze auswählen. Der direkte Programmeinstieg aus dem Nemisis-Hauptordner lautet `.\build\playtest-vulkan\nemisis_game.exe --game --map=orison`. Für eine andere lokale Build-Konfiguration die passende EXE im Startskript über `-GameExecutable` angeben. Mit `-Time night` im Startskript oder `--time=night` am Programm startet die Nachtfassung. Im Spiel wechselt **T** zwischen beiden Zuständen.

Helion und Nysa besitzen zusätzlich getrennte Teamstarts und Serverdaten für Duelle (1v1) und Team-Deathmatch (2v2). In den Mehrspielerplänen sind die beiden Abgänge je Team, die mit Spielerkapsel gemessenen Wege und die Sichtachsen eingezeichnet. [Mehrspielerpläne](MEHRSPIELER.md) · [Aufnahmen aus dem Spiel](spielansicht.html)

## Gebauter Umfang und dramaturgische Grenzen

| Schauplatz | Was sich spielen und ansehen lässt | Weiterführende Kampagnenarbeit |
|---|---|---|
| Helion Station | Zollhalle und Transit, Manifestleser, Wartebereich, Frachtkran, Stufen auf das Zolldach, gebrochener Ring als Nordmarke | Übergang vom zivilen Betrieb zum Angriff, zeitgesteuerter Ringbruch, Evakuierung |
| Kairon-9 | Begehbare Schachtsohle, Förderquerung, Bohrkopf, zwei Betriebsgebäude, Schichtterminal | Zwangsarbeit in den Tiefensektoren aufdecken, Extraktionsanlage als Missionsziel |
| Orison Prime | Drei Arbeitsdecks, Archiv und Werft, Wartungsstege, Induktionsspulen, erreichbares Auffangdeck | Rückkatapultieren im Rettungsfeld, bewegte Plattformen, Angriff auf die Prototypdaten |
| Nysa-3 | Labor, Beobachtungsposten, nasser Hof mit trockenem Steg, begehbarer Fassadenweg, Wurzel- und Blattschichten | Wraith-Begegnungen, Hinweise auf einzelne Überlebende, Sicht- und Sensorspiel |
| Khepra | Gestaffelte Spiegel, Kühlrinne mit zwei nutzbaren Hauszugängen, Schalttechnik, erhöhte Außenroute | Hitzezustände, Umleitung der Energie und Konsequenzen für zivile Abnehmer |
| Boreas-17 | Serverhalle, Geothermiestation, Druckportale, Galerie und äußerer Eisweg | Freigabe der gelöschten Protokolle, Aris-Enthüllung, abgestimmte Eisphysik |
| Umbra Null | Synchronisator mit versetzten Ringen, Kontrollraum, Maschinenstützen und Umläufe | Dynamische Gravitation, Begegnung mit Oracle, Wahl über die Zukunft von Ascension |

## Maße und räumliche Übertragung

Ein Meter im Entwurf entspricht einer Einheit im Spiel. Y zeigt im Spiel nach oben, +Z nach Norden. Gebäudewände, Dächer, Türöffnungen und Treppen entstehen aus denselben Parametern wie ihre Kollisionskörper. Die zwei Durchgänge der Häuser halten einen zentralen Laufweg frei. Die Möbel sitzen in seitlichen Arbeitsbuchten. Vegetation erhält dort Volumen, wo sie etwas über Bewohnbarkeit und Pflege erzählt. Nysa besitzt mehrere Wuchshöhen. Im versiegelten Core von Umbra bestimmen Leitungen und Stützen die Silhouette.

Die Hauptbetriebsebene auf Kairon und Orison liegt im Spiel auf Y = 4 m, auf Khepra auf Y = 3 m. Dadurch liegt auch der tiefste begehbare Sektor über der Untergrenze des Controllers. Auf Helion wurde der 3,2-m-Dachzugang für den Lore-Prototyp in 13 Stufen gegliedert. Die Konzeptgrundrisse zeigen die ursprünglichen Entwurfsmaße. Die Layoutdateien unter `assets/maps/prototypes` und der Geometriebericht dokumentieren den gebauten Stand.

## Geometrie und PBR weiterentwickeln

1. **Layout.** In `tools/assets/lore_maps/layouts.py` werden Grundflächen, Gebäudemittelpunkte, Höhen und die ortsspezifische Landmarke platziert. In `world.py` stehen die modularen Türen, Möbel, Treppen und Kollisionsformen. Beim Verschieben eines Gebäudes die zentrale Lauflinie und beide Außenanschlüsse gemeinsam prüfen.
2. **Architektur.** `dressing.py` ergänzt die für den Betrieb nötigen Details, etwa Tragwerke, Klimageräte, Vordächer, Spiegelstützen, Fördertechnik und Rohrbündel. Die sechs sichtbaren Flächen eines rechteckigen Kolliders können wesentlich reichere Geometrie umschließen. Größere Abweichungen an spielbaren Flächen mit der eingeblendeten Kapsel- und Kollisionsreferenz prüfen.
3. **Einzelassets.** `props.py` enthält sieben Instrument-Familien samt Positionen und Nah- und Fernausführung. Beim Modellieren in Blender den Ursprung an der Standfläche belassen. Baugruppen wie eine Lesekopf-Aufhängung, ein Keramikisolator oder ein Kühlmittelbehälter sollen bereits von der Seite erkennbar sein. Kleine Schrauben, Typenschilder und umlaufende Kühlrippen gehören in die Nahstufe. Der Blender-Leitfaden beschreibt Import, Bearbeitung und Export.
4. **Material.** `surfaces.py` erzeugt gerichtete Struktur, Fugen, Relief und Rauheit. Fassade, Boden und Gerätelack verwenden jeweils 1024² große PBR-Bilder. Das Standardmodul wiederholt die Textur nach 4 m, also mit etwa 256 Texeln/m. Dreiecke für Fels und Vegetation besitzen eigene UVs. Farbige Metallteile, Glasersatz, Blattflächen und Lichtstreifen verwenden daneben Materialparameter. Jedes Weltkapitel hat eine Materialprobe und ein ZIP mit den einzelnen, aus den Spiel-GLBs extrahierten Farb-, Normalen- und ORM-Bildern der jeweiligen Materialfamilien. In Blender die Basisfarbe als sRGB laden, Normale und ORM als Non-Color. Im ORM-Paket trägt Grün die Rauheit und Blau den Metallanteil. Die Industrieoberflächen verwenden den roten Kanal für die aus den Oberflächenfugen abgeleitete lokale Ambient Occlusion. Der glTF-Export bindet dafür dieselbe Textur und denselben UV-Satz wie für Metall und Rauheit. Bei Naturterrain, Laub und Rinde erzeugt der Cooker einen neutralen roten Kanal.
5. **Cook.** Python mit NumPy und Pillow erzeugt GLBs, Metadaten, Kollisionslayout und Registry-Größen. Die GLBs enthalten Texturen und Materialzuordnungen. Der Standard-Cook überschreibt die erzeugten Laufzeitartefakte. Handarbeit vorher als Blender-Quelle sichern und über den beschriebenen Übergabepfad übernehmen.

```powershell
python tools/assets/cook_lore_maps.py khepra
python tools/assets/export_lore_materials.py
python tools/assets/validate_lore_maps.py
```

## LOD und Licht

Der Core-Layer enthält Silhouette, Hauptflächen, Möbel und lesbare Wegmarken. Ein zusätzlicher Layer enthält kleine Blenden, Anzeigen, Lüftungslamellen und Beschläge. Die fünf Instrumente pro Karte teilen sich jeweils zwei GPU-Ressourcen. Die Nahstufe wird innerhalb von 16 m gezeichnet, danach die silhouetteerhaltende Fernstufe. Ihre vereinfachten Kollisionskörper bleiben über den Wechsel hinweg gleich. Kurze Markierungen und Fensterleuchten liefern Orientierung im Material. Jede Welt besitzt zwei eigene 360°-Panoramen. Höhennebel, Lichtrichtung und Lampen wechseln passend zur Umgebung. Die Blender-Studiolichter dienen der Modellprüfung.

| Instrumentfamilie | Dreiecke nah | Dreiecke fern |
|---|---:|---:|
| Helion · Frachtleser | 704 | 172 |
| Kairon · Vermessungsleuchte | 714 | 184 |
| Orison · Arc-Kalibrator | 2.346 | 304 |
| Nysa · Probenbehälter | 2.570 | 320 |
| Khepra · Netzisolator | 4.214 | 792 |
| Boreas · Wärmetauscher | 2.570 | 320 |
| Umbra · Phasenrelais | 2.346 | 304 |

Für die nächste Detailstufe zuerst den kritischen Bereich einer Karte aus Operator-Augenhöhe ausarbeiten. Kamera und Objektgröße aus einem bestehenden Spielbild übernehmen. Dann Silhouette, Griffhöhe, Bodenanschluss, Oberflächenreflex, größte negative Räume und Orientierung gegen die Bildvorlage vergleichen. Die erste vollständige Laufroute im Spiel mit beiden Hauseingängen und der erhöhten Rückführung abnehmen. Bei höherer Texturdichte Detailstufen aus Sprintgeschwindigkeit beobachten und die Framezeiten auf Zielhardware messen. Die Bilder im Atlas sind das künstlerische Ziel für diese Iterationen.


## Atmosphäre, Material und Bewegung im Spiel

Die sieben Tages- und sieben Nachtpanoramen sind je 1774 × 887 Pixel groß. Sie liegen als equirektangulare Texturen auf einer kamerazentrierten Kugel. Die Ausrichtung ihrer sichtbaren Lichtquelle bestimmt die Richtung der Kartenbeleuchtung. Auf Umbra Null zeigen die beiden Fassungen Betriebs- und Notlicht im Schatten eines sternlosen Planeten. Bei Helion wechseln die Lichtverhältnisse zwischen direkter Bestrahlung und Orbitalschatten. [Lichtquellen und Himmelsrichtungen](../../assets/source/lore_skies/README.md)

Der Vulkan-Materialshader wertet Basisfarbe, Tangentennormale, Rauheit und Metallanteil aus. Bearbeitete Metallteile besitzen Fasen und geglättete Rundprofile für wandernde Glanzkanten. Abrieb, Fugen, Holzfasern und Bruchflächen erhalten eigene Materialantworten. Für jedes Gebäude wurden die Leuchtkörper und die dazugehörigen Lichtpositionen gemeinsam platziert. Pro Karte gibt es zehn Lichtquellen. Der Renderer wählt bis zu acht für das aktuelle Bild. Sie beleuchten Oberflächen über eine begrenzte Reichweite mit entfernungsabhängigem Abfall. Gerichtete Schatten folgen dem Hauptlicht. Der Höhennebel berücksichtigt Sichtstrecke, Höhe und Gegenlicht. Die Umgebungsspiegelung verwendet eine an den Himmel angepasste Lichtverteilung. Punktlichtschatten, gescannte HDR-Umgebungen und volumetrisches Raymarching gehören zu möglichen späteren Ausbaustufen.

| Karte | Bewegtes Umgebungselement | Atmosphärische Lesart |
|---|---|---|
| Helion | Frachtschiff mit Begleitverkehr | Klare Fernsicht auf den Dockring, beleuchtete Abfertigung |
| Kairon | Erzfrachter mit Lastgondel | Staub über den Förderstufen und der Grube |
| Orison | Arc-Gleiter mit seitlichen Triebwerken | Bewegte Wolkenfelder und warme Streuung zwischen den Arbeitsdecks |
| Nysa | Kleine Überwachungsdrohne | Dichtes bodennahes Streulicht, lesbare Laboreingänge |
| Khepra | Versorgungsfahrzeug über dem Spiegelfeld | Staubige Fernsicht bei tiefem Sonnen- oder Mondstand |
| Boreas | Messgondel unter einem Aerostaten | Eisiger Dunst, kalte Außenflächen und beleuchtete Archivschleusen |
| Umbra | Beschädigtes Relais mit losen Trümmern | Dunkle Orbitalkulisse und Notbeleuchtung an den Zugängen |

Die Kamerafahrt im Atlas zeigt Bewegung im Spiel. Panoramaeffekte verändern obere Himmelsbereiche. Sichtbare Geländelinien bleiben für die Orientierung stabil. Flugbahnen sind visuell und verwenden die interpolierte Simulationszeit. Die Fernkurven besitzen eigene Modelle und erzeugen keine Kollisionskörper im Laufweg.

## Einzelmodelle weiterverwenden

Der Modellbau ist in drei Bibliotheken gegliedert. `props.py` enthält Karteninstrumente. `salvage_kit.py` enthält zerlegte Raumfahrtteile und Industrieausrüstung. `field_kit.py` enthält Gestein oder Pflanzen für Orte, an denen diese zur Nutzungsgeschichte passen. Die `near`- und `far`-GLBs der Kits lassen sich einzeln in Blender importieren. Ihre Texturen sind eingebettet. Bei den Fernstufen reduziert der Cook zusätzlich die Texturauflösung auf höchstens 128 Pixel je Achse. Standardinstrumente wechseln bei 16 m, Bergungsgut und Naturmodule bei 22 m. Die vereinfachten Kollisionskörper bleiben beim Wechsel erhalten. [Bergungsgut und Industriekit](BERGUNGSGUT.md) · [Naturmodule mit LOD-Vergleich](NATURMODULE.md)

```powershell
python tools/assets/cook_lore_maps.py --skies-only umbra
python tools/assets/cook_lore_maps.py --model-kit salvage helion
python tools/assets/cook_lore_maps.py --model-kit field nysa
```
