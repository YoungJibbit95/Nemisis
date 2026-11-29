# Industrielle Oberflächen

Eigene ImageGen-Materialvorlagen für Nemisis. Die Quellen zeigen senkrecht betrachtete, gleichmäßig ausgeleuchtete Metalloberflächen. `cladding.jpg` und `service_deck.jpg` enthalten je 1254 × 1254 Pixel. `enamel.jpg` und `machined.jpg` sind 623 × 623 Pixel große Ausschnitte aus einer eigens erzeugten Materialtafel.

`tools/assets/lore_maps/metal_surfaces.py` gleicht die gegenüberliegenden Bildkanten an und passt die Farbgebung an den Schauplatz an. Die Reliefnormalen entstehen aus lokalen Helligkeitsänderungen und breiteren Fugen. Lackschicht, freiliegende Metallstellen und Verschmutzung erhalten unterschiedliche Metall- und Rauheitswerte. Die Normalen sind aus den Vorlagen abgeleitete Gestaltung, keine gemessenen Oberflächenhöhen.

Der Cook bettet die Basisfarbe in sRGB sowie Tangentennormale und ORM für lineare Abtastung in die GLBs ein. Die Texturexporte unter `docs/map_concepts/<karte>/pbr-texturen.zip` enthalten die eingebetteten Bilder. Hüllen und Griffkanten verwenden zusätzlich geometrische Fasen.

