# Fernhorizonte der Lore-Karten

Die vierzehn JPEG-Dateien in diesem Ordner wurden für Nemisis am 22. November 2026 mit OpenAI ImageGen aus projektspezifischen Textbeschreibungen erzeugt. Die Motive basieren auf der Nemisis-Lore. Persönliche Fotos und fremde Bildvorlagen wurden nicht verwendet.

Die Nachtfassungen wurden mit dem jeweiligen Tagesbild als Referenz generiert. Jedes Panorama misst 1774 × 887 Pixel und umfasst 360° horizontal. Der Horizont liegt nahe der Bildmitte, der Zenit oben. Für den horizontalen Abschluss wurden jeweils die äußeren 32 Pixel weich angeglichen. Die mittlere Differenz der beiden äußeren Bildspalten beträgt nach dem JPEG-Export weniger als eine 8-Bit-Farbstufe pro Kanal. U umlaufend abtasten, V an den Polen begrenzen.

| Karte | Fernmotiv |
| --- | --- |
| Helion | Kühler Planetensaum und vereinzelte Positionslichter auf den Handelsrouten |
| Kairon-9 | Terrassierte Kraterwände mit entfernten beleuchteten Förderstollen |
| Orison Prime | Violetter Wolkenwirbel über einem kupferfarbenen Wolkenmeer |
| Nysa-3 | Mehrere dunstige Ebenen dicht bewachsener Bergrücken |
| Khepra | Dunkle Glasdünen und niedrige Tafelberge in ockerfarbenem Staub |
| Boreas-17 | Ein Gletscherkessel mit blaugrauen Gipfeln |
| Umbra Null | Schmaler violetter Planetensaum im fast schwarzen Sternfeld |


## Lichtwechsel und Ausrichtung

`<karte>.jpg` enthält den Tag oder Betriebszustand, `<karte>_night.jpg` die Nacht oder den Notbetrieb. Die Horizontlinie und feste Geländemerkmale behalten bei beiden Zuständen dieselbe Orientierung. Die Vergleichstafeln im Kartenatlas zeigen beide Panoramen vollständig.

Der Kartendom verwendet U = 0,5 für +Z und U = 0,75 für +X. Die Bildmitte in der Höhe liegt auf dem geometrischen Horizont. Für eine Bildkoordinate (U, V) lauten die Winkel Azimut = (U − 0,5) × 360° und Höhe = (0,5 − V) × 180°. Positive Höhen liegen über dem Horizont. Die folgenden Werte beziehen sich auf sichtbare Lichtmotive. Felskanten, Wolken und Betriebslampen liefern dabei eine Bezugsrichtung für die Bildgestaltung. Entfernte Sternpunkte liefern kein gerichtetes Sonnenlicht.

| Karte | Tag · Azimut / Höhe | Nacht · Azimut / Höhe | Nachtmotiv |
| --- | --- | --- | --- |
| Helion | +4° / +15°, blauer Planetensaum | −38° / +12°, kupferner Saum | Nachtseite des Planeten mit Siedlungslichtern und zivilen Flugbewegungen |
| Kairon | +107° / +12°, beleuchtete Felskante | −15° / +17°, Hauptgalerie | Bernsteinfarbene Schichtbeleuchtung und getrennte weiße Arbeitsleuchten |
| Orison | +80° / 0°, orangefarbener Wolkensaum | +49° / +15°, Gewitterzelle | Binnenblitze erhellen einzelne Wolkentürme über dem tiefen Wirbel |
| Nysa | +38° / +24°, Sonne | +42° / +24°, Mondsichel | Aufgerissene Wolken und bodennaher Nebel über den Baumkronen |
| Khepra | −2° / +10°, Sonnenstreuung | +4° / +12°, Mondsichel | Sternband über den Mesas und silberne Reflexe auf den Dünen |
| Boreas | −85° / +24°, Sonne | −87° / +24°, Mond | Grünes Polarlicht vor sternklarem Himmel und kaltes Streiflicht auf dem Eis |
| Umbra | +58° / +3°, Planetensaum | +58° / +3°, Planetensaum | Reduzierter Stationsbetrieb und einzelne rotviolette Positionslichter am Orbitalbogen |
