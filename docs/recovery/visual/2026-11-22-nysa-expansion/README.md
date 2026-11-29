# Nysa-3 im Vulkan-Spielclient

Die Bildfahrt besucht acht Stellen der 156 × 124 m großen Kolonie. Tag und Nacht verwenden dieselben Kamerapositionen und dieselbe Simulationszeit. Die Spielgeometrie, Himmelsbewegung, Beleuchtung und Materialien laufen im regulären CLion-Release. Die Referenzkamera blendet den Spieler und das HUD aus. [Spielbilder](spielbilder.jpg) · [Prüfsummen von Client, Bildern und Modellpaketen](bildnachweis.json)

| Standort | Tag | Nacht | Sichtbefund |
| --- | --- | --- | --- |
| Nordhimmel | [Korvette](nysa-day-survey-6.jpg), [Weiterflug](nysa-day-survey-74.jpg) | [Mondsichel und Verkehr](nysa-night-survey-74.jpg) | Drei separate Silhouetten bewegen sich vor Wolken und Planet. |
| Hauptlabor | [Außentreppe](nysa-day-survey-170.jpg) | [Beleuchtete Schwellen](nysa-night-survey-170.jpg) | Der Blick vom Treppenfuß umfasst beide Etagen und den Bewuchs an den Betonflächen. |
| Nordwestliches Probenlabor | [Arbeitsbucht](nysa-day-survey-266.jpg) | [Arbeitslicht](nysa-night-survey-266.jpg) | Die Sichttrennwand schirmt den Mittelgang ab. Der Arbeitsplatz ist aus der Bucht erreichbar. |
| Basaltsattel | [Blick über den Hof](nysa-day-survey-362.jpg) | [Nachtansicht](nysa-night-survey-362.jpg) | Niedriger Bewuchs markiert die Geländeschulter. Der Weg über den Sattel ist auf beiden Seiten begehbar. |
| Wrackgarten | [Triebwerksgondel](nysa-day-survey-458.jpg) | [Glut und lokales Licht](nysa-night-survey-458.jpg) | Die aufgebrochene Hülle sitzt zwischen Wurzel und Uferweg. Der Wald setzt hinter den Gebäuden an. |
| Oberlabor | [Arbeitsplatz](nysa-day-survey-554.jpg) | [Arbeitsplatz bei Nacht](nysa-night-survey-554.jpg) | Der Raum auf +5,35 m hat einen eigenen eingerichteten Arbeitsplatz. |
| Versorgungslabor | [Werkstattbucht](nysa-day-survey-650.jpg) | [Werkstatt bei Nacht](nysa-night-survey-650.jpg) | Zwischen Türe und Arbeitsbank liegt eine feste Trennwand. |
| Wasserhof | [Ufer und Fassade](nysa-day-survey-746.jpg) | [Wasser bei Nacht](nysa-night-survey-746.jpg) | Der trockene Steg und die nasse Senke lassen sich aus Augenhöhe unterscheiden. |

## Reproduktion

Im CLion-Ziel **Nemisis - Latest Dev (Vulkan)** gelten die Argumente `--game --map=nysa --time=day --map-reference-run=colony --profile-size=1920x1080`. Für die Nachtfahrt `--time=night` setzen. Beide Fahrten verwenden 768 feste Simulationsschritte bei 60 Hz. Die Logs enthalten die Kamerapose pro Schritt. [Tageslauf](nysa-day-survey.log) · [Nachtlauf](nysa-night-survey.log)

Der Bildlauf dient der visuellen Prüfung. Die Weg- und Matchprüfung verwendet die produktiven Kartendaten und umfasst die fünf Gebäudedurchgänge, drei Höhenzüge und kurze dedizierte 1v1- und 2v2-Runden. Eine belastbare 165-FPS-Messung für diesen Nysa-Ausbau steht aus. [Weg- und Matchprotokoll](nysa-walk-and-match.txt)
