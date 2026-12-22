# MOV27 · Bewegung aus der Ich-Perspektive

Stand vom 16. Dezember 2026 auf [Nemisis #187](https://github.com/YoungJibbit95/Nemisis/pull/187)
(`a25c22fc277a3107ff214988b5f9a83a06f741e5`) mit [NovaCore #165](https://github.com/YoungJibbit95/Novacore-Engine/pull/165)
(`35b8d2add48cbe2bad191e481a364e456bc1cf99`). Die Änderungen betreffen die Darstellung.
Der gemeinsame Motor bestimmt die Kontakte und den zweiten Absprung.

![Vulkan-Spielaufnahme in halber Geschwindigkeit mit Slide, HoloStep und beiden Wandseiten](MOV27.webp)

## Reproduktion

Windows Release mit MinGW, Vulkan, Ozz, `NEMISIS_BUILD_PROJECT_FPS_CANDIDATE=ON`
und `NEMISIS_ENABLE_HAND_IK=ON`. Im Spielverzeichnis den gebauten Client mit
`--traversal-check` über `tools/run_background_test.py` ausführen.
Für den Rohmitschnitt `NOVACORE_CAPTURE_BGRA` auf eine freie Ausgabedatei
und `NOVACORE_CAPTURE_FRAMES` auf 300 setzen. Das Bild oben enthält jeden
dritten Frame der 60-Hz-Route bei halber Geschwindigkeit.

| Tick ab 0 | Was im Bild zu prüfen ist |
| --- | --- |
| 0–28 | Antritt und abgesenkte Tragehaltung im Sprint |
| 29–55 | Offene Hand, vorgeschobener Schuh und gebeugtes zweites Bein |
| 56–76 | Hand kehrt über eine Daumen-hoch-Pose zurück, Blick folgt dem Sprung |
| 77–123 | Abwärtsbewegung der Hand bis zur Plattform unter den Füßen, Rückkehr und Flug |
| 124–149 | Landung mit gedämpfter Kompression, danach Anvisieren |
| 150–224 und 225–299 | Wand links und rechts, offener Handschuh an der Fläche, Oberkörper und Kamera von der Wand weg, Hand löst sich am oberen Rand |

Die zwei Schnitte setzen nur die Ausgangslage für die getrennten Wände.
Die Route benutzt normale Eingaben und echte Flächen der Dev Range.
`traversal` protokolliert Tick, Clip, Slide, Wandseite mit Gewicht, Wurf,
Landung, Kamerarollwinkel, vertikales Sichtfeld und Kontaktgewicht.
Der letzte Tick verlangt alle Phasen und beidseitig je einen starken
Kontakt mit zwei erreichten Handzielen und mehr als 14° Kameraneigung.

## Zuständigkeiten und Grenzen

* `PlayerAnimation.cpp` liefert die Gewichte. `player/locomotion/TraversalPose.cpp`
  löst Becken, Brustkorb, Knie und Schuhe. Die Kamera folgt dem Augensocket.
* `PlayerCameraRig.cpp` verarbeitet Landegeschwindigkeit, Luftbewegung und
  Sichtfeld. Der Wandlauf erreicht bei der Standardstärke etwa 15,3°.
  Der Wert null für die Bewegungsstärke schaltet die Kameraneigung aus.
* `player/locomotion/EquipmentMotion.cpp` koppelt die getragenen Objekte
  an den Gang. `TraversalContacts.hpp` priorisiert belegte Hände und prüft
  die lokale Fläche. `PlayerHandConstraints.cpp` setzt Handziele,
  `ProjectHandConstraints.cpp` verteilt die Drehung im gewichteten Rig.
* Nur lokal liegt eine bestätigte Panel-ID vor. Entfernte Figuren erhalten
  die Körperpose, aber keinen erfundenen Handkontakt. Handpositionen werden
  bei fehlender Reichweite, an Kanten und beim Anvisieren freigegeben.
  Die Aufnahme prüft die Project-Figur. Sie ersetzt keinen manuellen
  Komforttest und keine Prüfung aller Ausrüstungskombinationen.

## Nachweis

Sieben fokussierte CTests für Kamera, Animation, Skelett, Szene,
beide Handlöser und die Project-Tragepose bestanden. Der Vulkan-Lauf
lieferte 300 Bilder in 1280 × 720, 300 angewandte Handlösungen, keine
ungültige und keine unerreichbare Pose. Die erste Probe verfehlte
die Rollgrenze mit 10,4°. Der Test der halben Slide-Pose deckte zusätzlich
ein zu stark gebeugtes Handgelenk auf. Beide Prüfungen bestanden nach
der Korrektur. Den vollständigen Prüflauf und die Integration dokumentiert
der zugehörige Pull Request.

SHA-256 der lokalen Aufnahmeversion und ihrer Inhalte

```text
nemisis_game.exe 87a453333fcbfd491b33db061f2264b9fceb7b4a93b1298df7f91fe9b06fade3
arms_ready.glb e20e29d5410fba95932ef94c0da084c3d29ff6b2bb1c6358b92d377ae51871e3
body_ready.glb 3f9a9159d7542080724271a48d7febbeaadb3a8dbc129f0276cb0e3f532b87f6
iris_ready.glb 12e6cb0e6d9cbce25056092fdbf8363671ddfad63457fb5f644139d0f501c2c5
nemisis_assets.json 7a9a739d2695f4a3c76bc3f0279b80da78e9f937c5039c487682bd65380a1d16
```
