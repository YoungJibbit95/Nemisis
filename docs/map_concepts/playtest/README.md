# Spielbilder und Messwerte

Alle sieben Karten liefen bei Tag und Nacht im lokalen Vulkan-Build mit einer NVIDIA GeForce RTX 3070 Ti in 1280 × 720. Der Referenzlauf verwendet denselben Bewegungsablauf und dieselbe Bildnummer für beide Zustände einer Welt. Alle 14 Prozesse endeten regulär, registrierten das passende Panorama und meldeten die Ressource für gerichtete Schatten als bereit. Die Bilder stammen aus dem Vulkan-Framebuffer. Der Orison-Clip zeigt 179 Einzelbilder bei feststehender Kamera über 5,97 Sekunden.

Windows-MinGW-Debugbuild mit aktiver Bildschirmaufnahme, parallelen Prozessen und 107 Framezeitstichproben pro Lauf. Import umfasst Asset-Import und GPU-Registrierung. Die Zahlen dienen als Ausgangspunkt für die gesonderte Performancearbeit.

| Karte | Aufnahmen | p50 Tag / Nacht in ms | p95 Tag / Nacht in ms | Import Tag / Nacht in s |
|---|---|---:|---:|---:|
| Helion | [Tag](helion.jpg) · [Nacht](helion-night.jpg) | 33,8 / 41,8 | 40,0 / 163,6 | 24,2 / 24,1 |
| Kairon | [Tag](kairon.jpg) · [Nacht](kairon-night.jpg) | 31,1 / 30,9 | 34,8 / 33,3 | 22,6 / 37,1 |
| Orison | [Tag](orison.jpg) · [Nacht](orison-night.jpg) | 31,9 / 31,1 | 36,8 / 35,7 | 20,8 / 49,0 |
| Nysa | [Tag](nysa.jpg) · [Nacht](nysa-night.jpg) | 32,5 / 31,9 | 38,8 / 38,6 | 39,5 / 57,1 |
| Khepra | [Tag](khepra.jpg) · [Nacht](khepra-night.jpg) | 33,3 / 30,8 | 41,0 / 37,8 | 22,9 / 30,6 |
| Boreas | [Tag](boreas.jpg) · [Nacht](boreas-night.jpg) | 32,8 / 30,7 | 55,0 / 40,9 | 23,2 / 29,6 |
| Umbra | [Tag](umbra.jpg) · [Nacht](umbra-night.jpg) | 34,4 / 25,2 | 49,3 / 29,6 | 22,2 / 28,9 |

[Einzelmessungen](messwerte.json) · [Orison-Film](orison-atmosphere.mp4) · [Vergleich im Atlas](../index.html)

Die Prüfung verwendete den lokalen NovaCore-Arbeitsstand auf `fbbbfb3a18e945c28c2dc0bc7c5a8d8f8d541f56` mit den zugehörigen lokalen Shaderänderungen. Vier gezielte Spieltests, zwei NovaCore-Tests und die SPIR-V-Validierung von zehn Weltshader-Varianten bestanden.
