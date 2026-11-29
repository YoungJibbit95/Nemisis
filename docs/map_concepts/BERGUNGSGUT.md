# Bergungsgut und Industrieausrüstung

Sieben Einzelobjekte übersetzen die Silhouetten des [Entwurfsblatts](salvage-reference.jpg) in eigene, maßstäbliche Spielmodelle. Die Referenz wurde für dieses Projekt mit OpenAI ImageGen erzeugt. Das [Blender-Blatt](salvage-blender.jpg) zeigt die importierten GLBs aller sieben Welten. Die [Nahansicht](salvage-close.jpg) zeigt die beiden beschädigten Flugkörper.

## Maße, Geometrie und Stellplätze

Die Maße beziehen sich auf die tatsächliche Geometrie der Nahstufe, jeweils Breite × Höhe × Tiefe in Metern. Die Positionsangaben sind Fußpunkte im Spielkoordinatensystem (X, Y, Z). Die Kollisionsbox umfasst beide Detailstufen und liegt zentriert über dem Ursprung. Dadurch können die Kollisionsmaße einzelner asymmetrischer Objekte größer sein als das sichtbare Modell.

| Welt und Modell | Außenmaße | Dreiecke nah / fern | Stellplätze |
| --- | --- | --- | --- |
| Helion · aufgerissener Frachtrumpf | 3,94 × 2,48 × 3,14 m | 2554 / 580 | (-12, 0, -19) und (13, 0, -22) |
| Kairon-9 · Förderantrieb | 3,98 × 2,35 × 2,44 m | 936 / 376 | (-25, 4, -16) und (22, 4, -13) |
| Orison · gebrochene Gleitertragfläche | 4,75 × 2,47 × 2,54 m | 2082 / 330 | (-8, 4, -30) und (9, 4, -18) |
| Nysa-3 · Filterbank | 2,91 × 2,65 × 2,53 m | 1944 / 1004 | (-20, 0, 5) und (18, 0, -9) |
| Khepra · Kühlaggregat | 4,05 × 2,55 × 2,18 m | 1260 / 468 | (-25, 0, 25) und (26, 0, 24) |
| Boreas-17 · Archivschrank | 2,23 × 2,88 × 2,01 m | 1864 / 544 | (-16, 0, -5) und (23, 0, 6) |
| Umbra Null · Orbitalrelais | 2,71 × 2,95 × 2,48 m | 1456 / 472 | (-19, 0, 13) und (21, 0, -10) |

## Form und Oberfläche

Am Helion-Frachtrumpf fehlen Teile einer Außenbucht. Durch die Öffnung sieht man den Boden des Frachtraums, umlaufende Spanten und angeschmorte Kabel. Zwischen den geknickten Rändern sitzt gewellte Isolierfolie. Die daneben liegende Düsenglocke hat eine zurückgesetzte Innenwand. Orisons Tragfläche hat einen gebrochenen rechten Flügel mit offenem Wabenkern. Am Fahrwerk sind die Hydraulikhülsen, Bolzen und Gabelenden einzeln modelliert. Unter der Fläche sitzen Kühlrippen, Kabel und ihre Anschlüsse.

Der Förderantrieb trägt einen geneigten Gurt mit Querstollen auf einem ausgesteiften Stahlgestell. Nysas Filterbank stellt ihre Kartuschen um einen Behälter auf drei Füßen. Eine Ranke folgt der oberen Flanschnaht. Auf Khepra verbinden zwei Rohrbögen den liegenden Druckbehälter mit dem Pumpenunterbau. Der Archivschrank hat sieben Einschübe, von denen zwei aus der Front ragen. Umbra verwendet eine geneigte parabolische Antenne mit hinterer Schale, Randprofil, drei Speisestreben und leuchtendem Empfänger.

Alle Assets werden aus [salvage_kit.py](../../tools/assets/lore_maps/salvage_kit.py) erzeugt. Die lokale Y-Achse zeigt nach oben. Die Geometrie verwendet dieselben Original-PBR-Materialien wie die jeweilige Karte. Die Nahstufe enthält die eingebetteten Basisfarb-, Normalen- und Metall/Rauheitsbilder der verwendeten Industrieoberflächen. Die Fernstufe verwendet den reduzierten Materialsatz des Karten-Cookers. Spanten, tragende Streben, Gerätekörper und asymmetrische Ausleger bleiben in beiden Stufen erhalten. Feinere Kleinteile entfallen mit der Entfernung.

## Reproduzieren

Vom Nemisis-Hauptordner aus erzeugt `python tools/assets/cook_lore_maps.py helion` die Kartenassets für Helion inklusive beider Bergungsgut-GLBs. Der Kartenname ist austauschbar.

```powershell
blender --background --python tools/blender/render_salvage_kit.py --
blender --background --python tools/blender/render_salvage_kit.py -- --close --output docs/map_concepts/salvage-close.jpg
```

Der metrische Abgleich verglich die Boxgrenzen und Dreiecksangaben sämtlicher 14 GLBs mit den erzeugten Quellmeshes. Die 14 Stellplätze wurden zusätzlich gegen fremde feste Kartenvolumen mit 0,5 m horizontalem Abstand geprüft. Der [Wegetest](ABNAHME.md) dokumentiert die Prüfung der Türdurchgänge und Kartenwege.
