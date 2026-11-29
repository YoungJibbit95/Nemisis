# Khepra · The Glass Desert

Konzept für die Energieumleitung eines Warp-Korridors der Nemisis Company. Die Spiegel richten sich auf orbitale Kairon-Reaktoren. Dunkle Glasrücken gehen auf frühere Energieexperimente zurück. Markierungen am Schaltfeld zeigen zivile Abnehmer und machen den Preis einer Sabotage sichtbar.

![Heliostaten über Glasdünen und unterirdisches Pumpenhaus](concept.jpg)

[Blender-Modellübersicht](blender-overview.png) · [Innenansicht der Kühlpumpen](blender-interior.png)

## Raum und Spielwege

Konzeptmaß 140 × 96 m, zentriert auf X/Z ±70/±48 m. Y=0 entspricht der Hauptzufahrt. West- und Ostzugang führen jeweils zu einem Außenweg und einem geschützten Zugang zur Kühlung.

Im gekochten Kartenmodell liegt die Hauptzufahrt bei Y=3 m und der Kühlring bei Y=0 m. Die Tabelle nutzt die Hauptzufahrt als Bezugsniveau.

| Bereich | Anker in Metern (X, Y, Z) | Geometrie und Orientierung |
| --- | --- | --- |
| Westzugang | −58, 0, −24 | 9 m breite Verladebucht, glasgeschmolzene Dünen als Landmarke |
| Ostzugang | +58, 0, +24 | 9 m breite Gegenstation, niedrige Frachtsegmente |
| Spiegelbank | 0, 0, 0 | 22 × 16 m, Sockel und geneigte Paneele bilden ein sichtbares Zentrum |
| Spiegelbrücke | 0, +3, −24 | 4 m breiter Umlauf mit Rampen und mittlerem Quersteg |
| Kühlring | 0, −3, +24 | 5 m breiter Gang, Pumpenbuchten außerhalb der Laufspur |

Die Außenroute zeigt stellenweise 35–45 m Sichtweite. Zwei gestaffelte Spiegelbasen geben Deckung in den Übergängen. Die Brücke bietet Tempo und Sicht auf die Spiegelbank. Der tiefere Kühlring handelt Sichtweite gegen Abkürzungen und bietet mit seinen zwei Gegenaufgängen einen durchgehenden Weg. Energierinne und Lichtkegel liefern Orientierung im Konzept. Gefahrenzustände brauchen eine abgestimmte Gameplay-Implementierung.


```mermaid
flowchart LR
    W["Westzugang · −58 / 0 / −24"] <--> S["Spiegelbank · 22 × 16 m"]
    W <-->|Rampe| B["Spiegelbrücke · +3 m"]
    W <-->|Aufgang| K["Kühlring · −3 m"]
    B <-->|Quersteg| S
    S <--> O["Ostzugang · +58 / 0 / +24"]
    B <-->|Rampe| O
    K <-->|Aufgang| O
```

## Gebäude, Einrichtung und Vegetation

Heliostaten sind als übereinandergesetzte Rechtecke auf keilförmigen Stützen lesbar. Das Pumpenhaus liegt unter einer dicken sandabweisenden Platte mit Treppenvorbauten und abgedichteten Außenfugen. Innen stehen Pumpen auf fundamentierten Sockeln, seitlich befinden sich Schaltschrankreihe, Armaturen, Werkbank und Gerätewagen. Im aktiven Spiegelgebiet bleibt die Oberfläche steril. Vereinzelt stehen dürre Krusten und niedrige Büsche weit hinter den Brückenzugängen im windgeschützten Gestein.

| Asset | Außenmaß in m | Oberfläche |
| --- | --- | --- |
| Heliostat/Paneel | 8 × 0,4 × 5 | Helles Aluminium mit mattem Rahmen, R 0,18–0,3 am Paneel |
| Spiegelbrückensegment | 4 × 4 × 0,4 | Staubiger grauer Industrieboden mit matten Laufstreifen |
| Pumpensockel mit Schaltkasten | 2,5 × 1,8 × 2,2 | Dunkler hitzefester Lack, Messingschilder, R 0,45–0,65 |
| Basaltglasrücken | 8 × 4 × 2,8 | Aschbraunes Eruptivglas mit facettierten, stumpfen Kanten |
| Sandfang | 2,4 × 0,65 × 1,2 | Aufgerauter Ockerbeton, R 0,78–0,9 |

Die Sonne erzeugt harte Schlagschatten, der Boden gibt warmes Streulicht zurück. Exponierte Wegkanten bleiben hell und matt. Kühles Arbeitslicht im Pumpenhaus trennt die Ebenen.

![Modulare Modelle und Oberflächenstudien](asset-studies.jpg)

## Umsetzungsvorgaben

Maße im Asset-Katalog verwenden Breite × Tiefe × Höhe. R bezeichnet die Rauheit im PBR-Workflow. Die Konzepttafel ist die Referenz für Silhouette, Licht und Einrichtung. Der bemaßte Raumplan setzt die Wegführung für den Konzeptentwurf. Für die modulare Produktion zuerst je einen gemeinsamen Trim-Atlas für Architektur und Einrichtung sowie wiederverwendbare opake Standardmaterialien vorsehen. Basisfarbe und Emission in sRGB, Normalen und glTF-ORM linear (R AO, G Rauheit, B Metall). Richtwert für den ersten Materialsatz sind 512 px/m an großen Wänden und 1024 px/m für griffige Nahobjekte. Starterauflösungen sind 1024² für den Architekturtrim und 512² für mittlere Props. Materialslots je Modul auf ein oder zwei begrenzen. Fensterflanken, Wasser und Eis sind im ersten Durchgang auch mit opaken Stellvertretern darstellbar. Erst gemeinsame Materialbindungen, Bildresidenz bei Kartenwechseln und Lesbarkeit im Lauf prüfen, dann die Detailauflösung erhöhen.

Lore-Grundlage [Nemisis Lore Bible](../../22_NEMISIS_LORE.md#8-planeten-und-maps).


