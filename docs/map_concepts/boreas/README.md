# Boreas-17 · White Archive

Konzept für ein geheimes Nemisis-Datenarchiv unter dem Gletscher. Die Anlage speichert gelöschte Kolonieprotokolle, frühe Mnemosyne-Fragmente und die Belege zur Beteiligung von Aris am ursprünglichen Ascension-Projekt. Die Zugangshalle wirkt wie eine unscheinbare Geothermiestation.

![Archivzugang am Gletscher und eingerichteter Datenraum](concept.jpg)

[Blender-Modellübersicht](blender-overview.png) · [Innenansicht des Datenarchivs](blender-interior.png)

## Raum und Spielwege

Konzeptmaß 104 × 72 m, zentriert auf X/Z ±52/±36 m. Y=0 bezeichnet die Zugangsebene.

| Bereich | Anker in Metern (X, Y, Z) | Geometrie und Orientierung |
| --- | --- | --- |
| Westzugang | −42, 0, −19 | 7 m breite Druckschleuse mit Rückwand |
| Ostzugang | +42, 0, +19 | 7 m breite Servicezufahrt mit markanten Geothermierohren |
| Archiveinbau | 0, 0, 0 | 20 × 16 m, Serverblöcke auf zwei Seiten, 4 m durchgehender Hauptgang |
| Mezzanin | 0, +3, −20 | 4 m breite Galerie, Treppenzugänge an den Flanken |
| Gletscherschneise | 0, 0, +21 | 8 m breite Außenroute, Nebenpfad über getrennte Eisrippen |

Der Hauptgang bietet 28–34 m Sicht auf die gegenüberliegende Tür. Serverreihen ermöglichen kurze Seitenwechsel. Der Außenpfad bleibt auf Bodenhöhe umlaufbar. Seine Eisrippen bilden eine kurze, optionale Sprungroute. Eine gerippte Servicerampe macht den Galerieanschluss auch ohne spezielle Eisphysik lesbar.


```mermaid
flowchart LR
    W["Westzugang · −42 / 0 / −19"] <--> A["Datenarchiv · 20 × 16 m"]
    W <-->|Servicerampe| M["Mezzanin · +3 m"]
    W <--> G["Gletscherschneise · ebenerdig"]
    A <--> O["Ostzugang · +42 / 0 / +19"]
    M <-->|Treppe| O
    G <--> O
```

## Gebäude, Einrichtung und Vegetation

Schwere horizontale Brüstungen verschwinden in blassblauem Eis. Schmale Druckschleusen kontrastieren mit breiten, einem Lüftungsraster folgenden Datenhallen. Innen gliedern erhöhte Serverblöcke, Zugangspult, Rollenstühle, Datentresore und Schienen für Wartungsleiter die Räume. Kupferne Rohrisolierung setzt wenige warme Akzente. Außen sind blasse Flechtenkrusten auf geothermisch erwärmtem Gestein plausibel. Alle bewegungsrelevanten Flächen halten sich an klare Kanten und gut sichtbare Höhenwechsel.

| Asset | Außenmaß in m | Oberfläche |
| --- | --- | --- |
| Druckschleusenrahmen | 4 × 1 × 3,4 | Elfenbeinfarbener Emaillelack, R 0,44–0,6 |
| Serverblock / Konsole | 2,4 × 0,8 × 2,4 / 1,8 × 0,7 × 1,1 | Schwarzer Stahl mit gebrochenen Kanten und sparsamen Statuslichtern |
| Eisrippe | 5 × 2 × 1,2 | Mattes Eis mit Rissnormalen, R 0,4–0,65 |
| Geothermie-Wandstrang | 4 × 0,6 × 0,7 | Patiniertes Kupfer mit dunkelgrauer Ummantelung |

Abgezogene Spuren legen am Eis die blaugraue Grundfarbe frei. Neutrale Deckenleuchten zeichnen den Hauptgang. Serverflächen bleiben ruhig, die Kühlrippen erhalten hartes Streiflicht.

![Modulare Modelle und Oberflächenstudien](asset-studies.jpg)

## Umsetzungsvorgaben

Maße im Asset-Katalog verwenden Breite × Tiefe × Höhe. R bezeichnet die Rauheit im PBR-Workflow. Die Konzepttafel ist die Referenz für Silhouette, Licht und Einrichtung. Der bemaßte Raumplan setzt die Wegführung für den Konzeptentwurf. Für die modulare Produktion zuerst je einen gemeinsamen Trim-Atlas für Architektur und Einrichtung sowie wiederverwendbare opake Standardmaterialien vorsehen. Basisfarbe und Emission in sRGB, Normalen und glTF-ORM linear (R AO, G Rauheit, B Metall). Richtwert für den ersten Materialsatz sind 512 px/m an großen Wänden und 1024 px/m für griffige Nahobjekte. Starterauflösungen sind 1024² für den Architekturtrim und 512² für mittlere Props. Materialslots je Modul auf ein oder zwei begrenzen. Fensterflanken, Wasser und Eis sind im ersten Durchgang auch mit opaken Stellvertretern darstellbar. Erst gemeinsame Materialbindungen, Bildresidenz bei Kartenwechseln und Lesbarkeit im Lauf prüfen, dann die Detailauflösung erhöhen.

Lore-Grundlage [Nemisis Lore Bible](../../22_NEMISIS_LORE.md#8-planeten-und-maps).


