# Helion und Nysa im Mehrspieler

Auf Helion beginnt das Duell in zwei geräumten Passagiergebäuden. Auf Nysa trennt ein überwuchertes Feldlabor die beiden Teams. Für jede Karte sind ein Start pro Seite für das Duell und ein zweiter Platz pro Seite für Team-Deathmatch bis 2 gegen 2 entworfen. Beide Spieler eines Teams stehen zwei Meter auseinander. Die Erkundungsstarts der Karten bleiben eigene Einstiegspunkte.

## Helion Station · The Broken Ring

![Maßstäblicher Mehrspielerplan für Helion](helion/duellplan.png)

Der Westzoll und die Abfertigung im Osttransit sind die beiden Startorte. In der Halle kann jeder Spieler sofort ein Tor wählen. Die bernsteinfarbenen Südtore führen zur gelb markierten Frachtspur. Hier kreuzen sich die Wege auf Höhe des südlichen Zolleingangs. Die eisblauen Nordtore öffnen sich zum Portalvorfeld. Der gebrochene Andockring über den Gebäuden hält die Richtung auch dort lesbar, wo ein Türlicht aus dem Blick verschwindet. Schalter, Gepäckwaage und Sitzreihen erklären, wofür die Station vor der Räumung genutzt wurde.

| Ziel über den markierten Ausgang | Westzoll, Plätze 1 / 2 | Osttransit, Plätze 1 / 2 | Freie Blickachse am Ziel |
| --- | ---: | ---: | ---: |
| Frachtspur Süd | 32,78 / 30,78 m | 31,80 / 29,80 m | 8,00 m quer zur Spur |
| Vorfeld am Nordportal | 29,30 / 31,30 m | 30,45 / 32,45 m | 10,00 m in Portalrichtung |

## Nysa-3 · Green Silence

![Maßstäblicher Mehrspielerplan für Nysa](nysa/duellplan.png)

Team West startet am Wartungsweg hinter dem Feldlabor. Team Ost steht im Durchgang zur nachträglich errichteten Beobachtungsstation. Damit begegnen sich die beiden Zeitschichten der Kolonie bereits auf dem ersten Weg. An der Galerieseite des Labors kennzeichnet eine warmorange Türleuchte den Zugang. Die längere Flanke steigt auf drei Meter Höhe und gibt eine schräge Sicht entlang der Fassade frei. Auf der gegenüberliegenden Seite führen das blaue Türlicht und die flache Silhouette des Wasserstegs zum kürzeren Vorhof. Beide Teams können zwischen diesen Wegen wählen, ohne zuerst durch das Labor zu müssen.

| Ziel über den markierten Ausgang | Westseite, Plätze 1 / 2 | Ostseite, Plätze 1 / 2 | Freie Blickachse am Ziel |
| --- | ---: | ---: | ---: |
| Fassadengalerie | 46,26 / 48,26 m | 46,86 / 48,86 m | 10,11 m auf Deckhöhe |
| Laborvorhof am Wassersteg | 36,67 / 34,67 m | 36,89 / 34,89 m | 10,15 m diagonal über den Hof |

Der gemeinsame Vorhofpunkt liegt bei X −2,75 m und Z +12,50 m. Die Wegdifferenz zwischen gleichrangigen Startplätzen beträgt hier 0,22 m, an der Galerie 0,60 m. [Messprotokoll der produktiven Nysa-Karte](../recovery/visual/2026-11-22-nysa-expansion/nysa-walk-and-match.txt)

## Daten für Host und Client

Die JSON-Quellen enthalten je Team die Fußpunkte, Blickwinkel, Ausgänge und Flanken. Der Export schreibt die beiden Spielmodi und vier Startplätze als ASCII. In `spawn TEAM SLOT X Y Z YAW` beginnt die Slotnummer **innerhalb jedes Teams** bei 0. Duell verwendet Slot 0 beider Teams, 2 gegen 2 zusätzlich Slot 1. Die Positionen sind Fußpunkte in Metern, +Y ist oben. Bei Yaw 0° blickt der Spieler nach +Z, bei +90° nach +X. `mode tdm 2` bezeichnet die Obergrenze pro Team. Der MAP-Cook für die Welt liefert die Kollisionskörper. Das Einlesen der Daten und die Modusfreigabe gehören zur jeweiligen Serverversion.

| Karte | Autorenquelle | Serverdeskriptor | Kartenkollision |
| --- | --- | --- | --- |
| Helion | [helion.json](../../configs/maps/duel/helion.json) | [helion.match](../../assets/maps/multiplayer/helion.match) | [helion.map](../../assets/maps/prototypes/helion.map) |
| Nysa | [nysa.json](../../configs/maps/duel/nysa.json) | [nysa.match](../../assets/maps/multiplayer/nysa.match) | [nysa.map](../../assets/maps/prototypes/nysa.map) |

## Prüfung wiederholen

Im Nemisis-Verzeichnis mit Python und NumPy ausführen. Für die Pläne wird zusätzlich Pillow benötigt.

```powershell
python tools/assets/validate_lore_duels.py
python tools/assets/validate_lore_duels.py --cook
python tools/assets/plot_lore_duels.py
```

Der erste Befehl liest Quellen, Spielgeometrie und vorhandene Deskriptoren. Der zweite aktualisiert die Deskriptoren nach erfolgreicher Prüfung. Die Pläne können anschließend aus denselben Koordinaten neu erzeugt werden.

Die Weglängen sind horizontale Distanzen auf einem 0,25-m-Raster mit acht Laufrichtungen. Das Modell verwendet 0,42 m Kapselradius, 1,80 m Stehhöhe und 0,42 m maximale Stufenhöhe. Für einen diagonalen Schritt müssen beide benachbarten Seiten Platz lassen. Gemessen wird vom jeweiligen Start über den zugeordneten Ausgang bis zum gemeinsamen Ziel. Auf dem ersten Teilstück sperrt die Prüfung 2,5 m zu jeder Seite um den jeweils anderen Ausgang. So weist sie zwei eigenständig erreichbare Abgänge nach. Das Entwurfsziel für die Seitendifferenz gleichrangiger Plätze liegt bei höchstens 1,50 m.

Je Karte prüft das Werkzeug alle vier gegnerischen Startpaarungen in beiden Richtungen. Es tastet den Körper auf Augenhöhe in der Mitte und seitlich ab. Solide Collider müssen diese Linien unterbrechen und die eingezeichneten Zielblicke freilassen. Für sechs Lichtanker prüft es Leuchtenposition, Radius, freie Verbindung zum Auge und Auswahl unter den acht nächsten Lichtquellen. Der Renderpfad gewichtet lokale Leuchten tagsüber mit 30 Prozent und nachts mit voller Intensität. Die geometrische Prüfung liefert keine Aussage über wahrgenommenen Kontrast, Laufzeiten unter Spielereingabe, Respawns während eines laufenden Gefechts oder Bildrate. Dafür stehen die markierten Standpunkte für die spätere Spielabnahme zur Verfügung.
