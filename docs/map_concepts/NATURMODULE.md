# Naturmodule

Jedes aktive Naturmodul hat zwei eigenständige Meshes mit identischem Auflagepunkt. Die fertigen Dateien heißen `map_<karte>_field_near.glb` und `map_<karte>_field_far.glb` im [Ordner der gekochten Kartenmodelle](../../assets/generated/lore_maps/). Sie lassen sich als einzelne Modelle in Blender öffnen. Die Kontakttafeln zeigen jeweils die beiden Detailstufen.

| Karte und Modell | Nahmaß Breite × Höhe × Tiefe | Dreiecke nah / fern | Platzierungen | Kontakttafel |
| --- | --- | ---: | ---: | --- |
| Helion Station · Farn im Pflanzgefäß | 1,48 × 0,71 × 1,47 m | 848 / 254 | 3 | [Helion](helion/field-lod.png) |
| Kairon-9 · Gebrochener Erzblock mit Kairon-Adern | 1,86 × 1,25 × 1,42 m | 2.296 / 56 | 2 | [Kairon](kairon/field-lod.png) |
| Nysa-3 · Regenwaldstamm, Jungbaum, Farne und gefaltetes Laub | 7,27 × 7,53 × 7,06 m | 8.288 / 2.640 | 6 | [Nysa](nysa/field-lod.png) |
| Khepra · Verglaster Basalt mit Splitterkanten | 2,05 × 1,08 × 1,48 m | 2.296 / 56 | 4 | [Khepra](khepra/field-lod.png) |
| Boreas-17 · Eisblock mit blauen Bruchflächen | 1,93 × 1,36 × 1,44 m | 2.296 / 56 | 3 | [Boreas](boreas/field-lod.png) |

Die Näheversionen der Mineralmodelle haben versetzte Schichtlippen, geometrisch unterteilte Bruchflächen und kleine eingelassene Adern. Die Fernmodelle behalten Grundform und Materialgruppen und reduzieren die Schichten und Flächen. Pflanzen bestehen aus Geometrie mit verzweigten Ästen und gefalteten Blattflächen. Die Fernversionen reduzieren die Verzweigungen und Blattpaare. Orison Prime und Umbra Null verwenden Industriekits für ihre geschlossenen Anlagen.

`field_kit.py` gibt die verortete Mesh-Geometrie, Kartenanker und einfache Kollisionsmaße aus. Die Mesh-Ursprünge liegen an der Auflage. Nysas Wurzelränder tauchen für einen geschlossenen Anschluss bis knapp elf Zentimeter in den Boden. Sein schmaler Kollisionskörper bleibt unter der Krone. Die `model field X Y Z`-Zeilen der Karten platzieren die Module. Die Nahmodelle erscheinen im [Blender-Arbeitsablauf](BLENDER.md) in einer eigenen Sammlung. Materialien und Texturskalierung folgen den [natürlichen Texturquellen und Backparametern](../../assets/source/textures/lore_surfaces/README.md).

## Unterwuchs und Regenboden auf Nysa

Die sechs Waldinseln verbinden einen 7,4 m hohen Brettwurzelbaum mit einem schlanken Jungbaum, Farnwedeln und Bodenrosetten. Beide LOD-Stufen nutzen drei Materialgruppen und wechseln bei 22 m zur Kamera. Die gebogenen Blätter besitzen eine Längsrippe und geometrisch gefaltete Kanten. Kleine Blattpaare und feinere Stängel gehören zur Nahstufe.

Entlang von fünf Ufer- und Drainagelinien stehen 208 Gras- und Blattbüschel. Kleine Steine mit unregelmäßigen Bruchflächen, Farne und vier verbogene Metallstücke bilden den Bodenbesatz. Acht unregelmäßige Pfützen sitzen auf dunkleren nassen Bodeninseln. Die Laufkorridore und die Zugänge der beiden Außenlabore bleiben frei. [Bodenanordnung](../../tools/assets/lore_maps/nysa_biome.py) · [Baummodul](../../tools/assets/lore_maps/field_kit.py)

Nassboden und Waldkies verwenden jeweils 1024 × 1024 Pixel für Basisfarbe, Tangentennormale und gepackte AO-/Rauheit-/Metallwerte. Die Texturen leiten sich aus der Nysa-Bodenquelle ab. Die Rauheit liegt in den exportierten Maps bei 94–176 beziehungsweise 184–235 von 255. Für die Pfützen erzeugt der Cook eigene 512er Texturen mit feinen Regenringen in der Normalenkarte und niedriger Rauheit. Im Fern-GLB werden eingebettete Texturen auf höchstens 128 Pixel je Achse reduziert. Sichtbarer Glanz hängt von der Tages- und Nachtbeleuchtung im Spiel ab.
