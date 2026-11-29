# Abnahme der Kartengeometrie

Der Prüflauf vom 22. November 2026 hat sieben Startpositionen, beide Außenzugänge von 14 Gebäuden, 14 Innenraumdurchquerungen, 13 Deckziele, 35 Instrumentenpositionen, 14 Industrieobjekte, 16 Naturmodule, 70 Leuchten und 80 GLB-Dateien erfolgreich geprüft. Alle Positionen unten sind Fußpunkte in Spielmetern (X, Y, Z).

## Kleinobjekte und Bepflanzung auf Helion und Nysa

Der nachfolgende Ausstattungscook fügt drei Gepäckwagen auf Helion und drei Filterstationen auf Nysa hinzu. Jeder Stellplatz besitzt einen eigenen festen Kollisionskörper. Die Körper schneiden weder benachbarte Kartenkörper noch versperren sie die geprüften Duellwege. Alle drei PBR-Kanäle des Geräteschilds sind in den GLBs und in den beiden Texturpaketen für Blender enthalten. Damit steigt die weiter unten dokumentierte erste AO-Lieferung von 164 auf 166 Materialeinträge in weiterhin 44 GLBs.

| Karte | Hauptmodell vorher → jetzt | Detailmodell vorher → jetzt | Zusätzliche Hauptmodell-Materialgruppen |
| --- | ---: | ---: | ---: |
| Helion | 25.088 → 26.970 Dreiecke | 2.566 → 3.862 Dreiecke | 1 |
| Nysa | 116.023 → 121.203 Dreiecke | 3.562 → 4.066 Dreiecke | 1 |

Auf Nysa enthalten diese Zahlen auch 96 niedrige Pflanzengruppen an acht Ufer- und Entwässerungsabschnitten. Die vier unabhängig geschalteten Baum-Instanzen nutzen je 3.710 Dreiecke im Nahmodell und 1.300 im Fernmodell. [Naturmodule](NATURMODULE.md) · [Weglängen der beiden Duellkarten](MEHRSPIELER.md)

## Wiederholen

Im Nemisis-Hauptordner mit Python und NumPy ausführen. Die Abnahme wurde mit NumPy 2.3.1 ausgeführt.

```powershell
python tools/assets/validate_lore_maps.py
python tools/assets/validate_lore_maps.py khepra
```

Der Rückgabewert 0 bedeutet, dass alle gewählten Kontrollen bestanden sind. Eingaben sind die gespeicherten Karten unter `assets/maps/prototypes/` und die zehn bzw. zwölf GLBs je Welt unter `assets/generated/lore_maps/`.

## Was die Wegeprüfung misst

Das Raster hat 0,25 m Kantenlänge und vier horizontale Nachbarn. Pro Ort prüft das Werkzeug begehbare Oberkanten solider Boxen und den Freiraum über ihnen. Die Prüfform ist ein aufrechter Zylinder mit rundem Grundriss, 0,42 m Radius und 1,80 m Höhe. Diese konservative Näherung verwendet die Maße aus `GreyboxCollision.hpp`. Zwischen Nachbarn darf der Höhenunterschied höchstens 0,42 m betragen. Der Startpunkt braucht zusätzlich eine Fläche unmittelbar unter seinem Mittelpunkt.

Ein erster Suchlauf verfolgt alle vom Start erreichbaren Standorte. Ein zweiter sperrt die Mitte aller Innenräume und prüft die äußere Erreichbarkeit beider Türen unabhängig vom Durchgang durch das Gebäude. Danach beschränkt sich die Suche auf die jeweilige Gebäudebreite und prüft den Weg vom ersten Türvorfeld durch den Raum bis zum zweiten Türvorfeld. Die Positionen der Türvorfelder liegen einen Meter vor der jeweiligen Fassadenachse. Jeder Treppenzug wird zusätzlich auf seine maximale Stufenhöhe geprüft.

Der Test rekonstruiert Geometrie aus Boxdaten. Bewegungsgeschwindigkeit, Kollisionsauflösung zwischen Rasterpunkten, Sprunggefühl, Mehrspielerablauf und Bildrate benötigen eigene Laufzeitprüfungen. Die 35 Instrumentenplätze werden auf einen übereinstimmenden Kollisionskörper am Fußpunkt geprüft. Bei jedem GLB werden Chunk- und Puffergrößen, BufferViews, Attribut- und Indexbereiche, Ausrichtung, Dreieckszahl und Vertex-Indexgrenzen gelesen.

## Behobener Befund

Auf Khepra lagen zwischen den Fassaden des Pumpenraums und den drei Meter hohen Rinnenwänden ursprünglich nur 0,80 m. Die Spielerfigur misst 0,84 m im Durchmesser. Nach dem Verbreitern der Rinne auf Z = 17 bis 31 m bleiben vor beiden Türen jeweils 2,80 m. Beide Vorfelder und der Weg durch den Pumpenraum bestehen den erneuten Test.

## Gemessene Wege


### Helion Station

Start bei `(0.0, 0.0, -26.0)`.

| Bereich | Türvorfelder oder Deckziel |
| --- | --- |
| `customs` | `(-14.0, 0.0, -9.0) → (-14.0, 0.0, 13.0)` |
| `transit` | `(17.0, 0.0, 5.0) → (17.0, 0.0, 23.0)` |
| `customs_roof` | `(-14.0, 3.2, 2.0)` |

### Kairon-9

Start bei `(0.0, 4.0, -30.0)`.

| Bereich | Türvorfelder oder Deckziel |
| --- | --- |
| `survey` | `(-23.0, 4.0, -10.0) → (-23.0, 4.0, 10.0)` |
| `tip_control` | `(23.0, 4.0, -3.0) → (23.0, 4.0, 15.0)` |
| `shaft_bed` | `(0.0, 0.0, 4.0)` |
| `conveyor_crossing` | `(0.0, 4.0, 3.0)` |

### Orison Prime

Start bei `(0.0, 4.0, -27.0)`.

| Bereich | Türvorfelder oder Deckziel |
| --- | --- |
| `prototype_vault` | `(-21.0, 4.0, 3.0) → (-21.0, 4.0, 21.0)` |
| `aegis_works` | `(21.0, 4.0, 4.5) → (21.0, 4.0, 23.5)` |
| `safety_field` | `(0.0, 0.0, 0.0)` |
| `coil` | `(0.0, 4.0, 2.0)` |
| `rear_catwalk` | `(0.0, 4.0, 16.0)` |
| `rescue_landing` | `(32.0, 4.0, 21.8)` |

### Nysa-3

Start bei `(-43.0, 0.0, 20.0)`.

| Bereich | Türvorfelder oder Deckziel |
| --- | --- |
| `laboratory` | `(0.0, 0.0, -10.0) → (0.0, 0.0, 10.0)` |
| `observation` | `(29.0, 0.0, -20.5) → (29.0, 0.0, -5.5)` |
| `gallery` | `(0.0, 3.0, -23.0)` |
| `dry_walk` | `(0.0, 0.16, 23.0)` |

### Khepra

Start bei `(-58.0, 3.0, -24.0)`.

| Bereich | Türvorfelder oder Deckziel |
| --- | --- |
| `coolant_pumps` | `(1.0, 0.0, 19.0) → (1.0, 0.0, 29.0)` |
| `grid_dispatch` | `(-37.0, 3.0, -8.5) → (-37.0, 3.0, 6.5)` |
| `gallery` | `(0.0, 6.0, -24.0)` |
| `coolant_floor` | `(0.0, 0.0, 24.0)` |

### Boreas-17

Start bei `(-42.0, 0.0, -19.0)`.

| Bereich | Türvorfelder oder Deckziel |
| --- | --- |
| `archive` | `(0.0, 0.0, -9.0) → (0.0, 0.0, 9.0)` |
| `heat_exchange` | `(32.0, 0.0, 6.0) → (32.0, 0.0, 22.0)` |
| `gallery` | `(0.0, 3.0, -20.0)` |

### Umbra Null

Start bei `(-43.0, 0.0, -24.0)`.

| Bereich | Türvorfelder oder Deckziel |
| --- | --- |
| `core_control` | `(0.0, 0.0, 21.0) → (0.0, 0.0, 33.0)` |
| `relay` | `(-30.0, 0.0, -17.0) → (-30.0, 0.0, -1.0)` |
| `gallery` | `(0.0, 3.0, -29.0)` |


## Materialprüfung für Ambient Occlusion

Der reguläre Offline-Cook und die Prüfung lassen sich vom Nemisis-Hauptordner aus wiederholen.

```powershell
python tools/assets/cook_lore_maps.py
python tools/assets/validate_lore_maps.py
```

Am 22. November 2026 enthielten 44 der 80 exportierten Lore-GLBs zusammen 164 Materialeinträge mit `occlusionTexture`. Alle nutzen denselben Texturindex, UV-Satz 0 und die Standardstärke 1 wie vorgesehen. Der GLB-Prüfer vergleicht Texturindex und UV-Satz mit `metallicRoughnessTexture`, prüft den UV-Accessor an der Primitive und prüft die Materialien mit neutralem Rotkanal auf unbeabsichtigte AO-Bindungen.

| Karte | GLBs mit AO | Materialeinträge mit AO |
| --- | ---: | ---: |
| Helion | 8 | 28 |
| Kairon-9 | 6 | 23 |
| Orison Prime | 6 | 26 |
| Nysa-3 | 6 | 22 |
| Khepra | 6 | 21 |
| Boreas-17 | 6 | 19 |
| Umbra Null | 6 | 25 |

36 weitere Materialeinträge verwenden Metall-/Rauheitstexturen mit neutral angelegtem Rotkanal. Die sieben unterschiedlichen eingebetteten ORM-Bitfolgen mit AO ergaben nach dem JPEG-Dekodieren Rotwerte zwischen 195 und 255. Jeder dieser Bildinhalte hatte eine Spannweite von mindestens 18 der 256 möglichen Werte. Vor und nach diesem Cook waren die Binärchunks aller 80 GLBs byteidentisch. Die JSON-Dokumente waren nach Entfernen der neuen AO-Bindungen inhaltlich identisch. Die Prüfung erfasst die Assetdeklaration und die Bilddaten. Die Auswertung im laufenden Renderer wurde hier nicht geprüft.
