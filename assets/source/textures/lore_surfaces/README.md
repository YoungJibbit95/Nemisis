# Natürliche Lore-Oberflächen

Die sechs RGB-Quellen stammen aus zwei für Nemisis erzeugten ImageGen-Atlanten. Die vier Gelände-Crops haben je 623 × 623 Pixel. Rinde und Blattlamina haben je 883 × 883 Pixel. Die Quellen sind flach und neutral ausgeleuchtet. Alle verwendeten Quellen liegen in diesem Ordner.

| Quelle | Materialmotiv | Zuordnung |
| --- | --- | --- |
| `nysa.jpg` | Feuchter Waldboden, Laubstreu und Moos | Nysa-3 |
| `khepra.jpg` | Eisenoxidfarbener Sandstein mit dunklem Split | Khepra |
| `boreas.jpg` | Hellblaues, kompaktes Gletschereis mit Rissen | Boreas-17 |
| `kairon.jpg` | Dunkler Basaltregolith mit feinen Bruchstücken | Kairon-9 |
| `bark.jpg` | Längs gerissene, stellenweise bemooste Regenwaldrinde | Nysa-3 und Helion Station |
| `foliage.jpg` | Olivgrüne Blattlamina mit Mittelrippe und Adern | Nysa-3 und Helion Station |

Der Cooker erzeugt pro Material 1024 × 1024 Pixel. Gelände und Rinde werden im linearen Farbraum periodisch überblendet. Die Blattlamina verwendet eine einzelne UV-Insel pro geformtem Blatt. Das erhält die Position der Mittelrippe. Boden und Fels verwenden vier Meter pro Wiederholung. An gewachsenen Rindensträngen entsprechen zwei Meter einer Wiederholung in Längsrichtung.

Die Basisfarbe wird als sRGB kodiert. Tangentenraumnormalen entstehen aus der lokalen Helligkeitsstruktur. Die gepackten linearen Materialdaten enthalten im grünen Kanal die Rauheit und im blauen Kanal die Metallizität. Die Naturmaterialien sind dielektrisch. Es gibt keine separat gemessenen Höhen- oder Rauheitsdaten.

Zum erneuten Backen im Repository-Hauptordner `python tools/assets/cook_lore_maps.py` ausführen. Der Cooker bettet die Backdaten in die GLBs ein.
