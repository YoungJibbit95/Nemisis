# Umbra Null · Ascension Core

Konzept für die zentrale Warp-Synchronisationsanlage im Orbit eines sternlosen Wanderplaneten. Der Core ist zugleich Rechenzentrum und Gravitationsmaschine. Ein einziges großes Sichtfenster zum dunklen Planeten und die massiven exzentrischen Synchronisationsringe halten die Orientierung inmitten der Industriearchitektur.

![Station im Orbit und eingerichtete Kontrollgalerie](concept.jpg)

[Blender-Modellübersicht](blender-overview.png) · [Innenansicht der Kernkontrolle](blender-interior.png)

## Raum und Spielwege

Konzeptmaß 108 × 88 m, zentriert auf X/Z ±54/±44 m. Y=0 bezeichnet das Hauptdeck. Dieser Blockout zeigt den verriegelten Wartungszustand der Anlage.

| Bereich | Anker in Metern (X, Y, Z) | Geometrie und Orientierung |
| --- | --- | --- |
| Westzugang | −43, 0, −24 | 8 m breites Druckportal mit Portalwangen |
| Ostzugang | +43, 0, +24 | 8 m breiter Zugang neben der Kontrollgalerie |
| Synchronisator | 0, 0, 0 | 18 × 18 m, mit einem überdachten Ringweg von 5 m Breite |
| Außenringgalerie | 0, +3, −29 | 4 m breite Galerie, Rampenzugänge an beiden Ringarmen |
| Kontrollstation | 0, 0, +27 | 18 × 10 m Raumbucht, zwei Eingänge, quer zum Ring versetzte Konsolen |

Der geschlossene Ring bietet zwei gleichwertige Seiten zum Umlaufen des Cores. Zwei Quergänge hinter den Wartungskonsolen bilden kürzere Sektorwechsel. An der Galerie rahmen Streben den Blick ins Zentrum. Die langen Randblicke enden an Portalwangen oder versetzten Gehäusen. Rotationsachsen und Abstand der Synchronisator-Arme bleiben sichtbar, spätere Schwerkraftwechsel brauchen eine eigene Simulation und eigene Lesbarkeitsprüfung.


```mermaid
flowchart LR
    W["Westzugang · −43 / 0 / −24"] <--> N["Ringarm Nord · ebenerdig"]
    W <--> S["Ringarm Süd · ebenerdig"]
    W <-->|Rampe| G["Außenringgalerie · +3 m"]
    N <-->|Zwei Quergänge| S
    S <--> K["Kontrollstation · 18 × 10 m"]
    N <--> O["Ostzugang · +43 / 0 / +24"]
    K <--> O
    G <-->|Rampe| O
```

## Gebäude, Einrichtung und Vegetation

Überlagerte elliptische Streben führen von den Auflagern zur Synchronisatorkammer. Diagonal angeschnittene Portalrahmen und dick gerahmte Fenster geben Tiefe. Die Galerie hat verschraubte Konsolen, Drehstühle, Schaltschränke, einen Wandtisch für Wartungsprotokolle und Motorsteuerungen. Der Betriebsbereich bietet reine Technikflächen. Die planetare Silhouette trägt als Außenmotiv allein.

| Asset | Außenmaß in m | Oberfläche |
| --- | --- | --- |
| Segment des Synchronisatorrings | 6 × 2,4 × 2,2 | Graphitfarbener Stahl, R 0,35–0,58, mit hellen Anschlussfugen |
| Portalwange | 1 × 1 × 3,8 | Heller keramischer Verbundstoff mit Reparaturplatten |
| Konsoleninsel | 2,8 × 1,4 × 1,15 | Mattschwarzes Gehäuse, sandgraue Tischplatte |
| Druckfenstersegment | 4 × 0,5 × 2,8 | Geschichteter Rahmen und dunkle Scheibe, helle Dichtungsfuge |
| Bodenmarker / Lichtschiene | 4 × 0,2 × 0,08 | Warmweiße Laufmarken, violett nur am aktiven Core |

Warmweiße Deckbeleuchtung markiert die Laufebenen. Dunkle Räume behalten Helligkeitsabstufungen in den Architekturformen. Der Core bündelt violette Emission auf den Abstandsfugen und liefert aus allen Ringabschnitten einen Orientierungspunkt.

![Modulare Modelle und Oberflächenstudien](asset-studies.jpg)

## Umsetzungsvorgaben

Maße im Asset-Katalog verwenden Breite × Tiefe × Höhe. R bezeichnet die Rauheit im PBR-Workflow. Die Konzepttafel ist die Referenz für Silhouette, Licht und Einrichtung. Der bemaßte Raumplan setzt die Wegführung für den Konzeptentwurf. Für die modulare Produktion zuerst je einen gemeinsamen Trim-Atlas für Architektur und Einrichtung sowie wiederverwendbare opake Standardmaterialien vorsehen. Basisfarbe und Emission in sRGB, Normalen und glTF-ORM linear (R AO, G Rauheit, B Metall). Richtwert für den ersten Materialsatz sind 512 px/m an großen Wänden und 1024 px/m für griffige Nahobjekte. Starterauflösungen sind 1024² für den Architekturtrim und 512² für mittlere Props. Materialslots je Modul auf ein oder zwei begrenzen. Fensterflanken, Wasser und Eis sind im ersten Durchgang auch mit opaken Stellvertretern darstellbar. Erst gemeinsame Materialbindungen, Bildresidenz bei Kartenwechseln und Lesbarkeit im Lauf prüfen, dann die Detailauflösung erhöhen.

Lore-Grundlage [Nemisis Lore Bible](../../22_NEMISIS_LORE.md#8-planeten-und-maps).


