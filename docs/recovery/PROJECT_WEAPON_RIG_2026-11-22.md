# Projektfigur und Waffenrig im regulären Spiel

Der CLion-Vulkan-Build mit Project-FPS-Cook und Hand-IK benutzt für alle vier spielbaren Waffen dieselben anatomischen Arme und denselben Körper der Projektfigur. Im Netzwerkspiel verwenden die anderen Spieler diese Figur vollständig mit Kopf und Haar. Mündung und Handziele folgen jeweils der tatsächlich gehaltenen Waffe.

| Spiel-ID | Modell | Hand- und Blickführung |
| --- | --- | --- |
| `ar_01` | Projekt-M4A1 mit Helion-Oberfläche | Brustmontage und beide Handflächen aus dem Cook. Visier richtet sich in ADS auf den Kamerastrahl aus. |
| `smg_01` | Projekt-FR-17 | Lauf und beide Griffe aus dem GLB. Eigene Haltung mit Stützhand vorn. |
| `shotgun_01` | Projekt-NCAR als Breach Rifle | Körper, Lauf, Visier, Handflächen und Nachladeziel am vorhandenen Projektmodell. |
| `sidearm_01` | Projekt-Glock19 | Zweihändige Pistolenhaltung mit separaten Kontaktzielen der beiden Hände. |

Die Breach Rifle verwendet das bereits dem Waffenplatz zugeordnete futuristische NCAR. Das Inventar der Projektquellen enthält Gewehre, die FR-17 und zwei Pistolen. Ein eigenes Flintenmodell ist darin unbesetzt. Die sichtbare Modellwahl betrifft allein die Präsentation.

## NCAR von der Quelle zum Spiel

Die [originale NCAR-Quelle](../../assets/project_assets/weapon_rifle_ncar.glb) blieb erhalten. Die vorherige Ausrichtung war am Modell selbst erkennbar. Das Magazin zeigte nach oben, der Lauf nach −Z. Der damalige Mündungsmarker lag am Schaft. Im [Normalisierungsrezept](../../assets/metadata/asset_normalization_fixups.json) dreht Blender die Vorlage einmal in die Spielachsen. Die exportierte Länge beträgt rund 0,90 m. Der Ursprung liegt am rechten Griff. Die Mündung und ihr Effektmarker liegen am vorderen Abschluss von `Cube.032` bei Z ≈ 0,683 m. Rechter Griff, linker Griff, Magazinbereich und Optik beziehen sich jeweils auf die lokale Geometrie. Die beiden Palm-Frames und die Nachladeposition sind eigene GLB-Knoten. Die Laufzeit setzt die Waffe beim Hüftanschlag näher an den Körper, damit die Stützhand den langen Vorderschaft erreicht.

Das Kochwerkzeug lässt sich aus dem Repository mit Blender 5.1 wiederholen.

```powershell
blender --background --factory-startup --python tools/blender/normalize_project_assets.py -- --repo-root . --only wpn_project_rifle_ncar --export --report build/ncar-normalization-report.json
```

Der Vorher-Nachher-Vergleich ergab in beiden GLBs 77 Meshes und 118.970 Dreiecke. Die 28 eingebetteten Bilddateien haben paarweise identische SHA-256-Prüfsummen. Zwei unabhängige Blender-Exporte des korrigierten Cooks lieferten dieselbe Prüfsumme `3eab597d016daa83705ad45949e24f38f74fe9c04cffcbf5cda0bc0ca587c52d` bei 66.315.956 Bytes.

## Projektfigur im Beobachterbild

Der vorhandene Ready-Cook schreibt `observer_ready.glb` mit vollständiger Projektgeometrie. Der gleiche Offline-Rahmen wie bei den FPS-Teilmengen setzt beide Fußspitzen nach +Z und den horizontalen Rig-Ursprung auf den Spielerursprung. Die Originalmeshes, Skin-Paletten, Gewichte, Inverse-Bind-Matrizen und ursprünglichen Animationsdaten bleiben erhalten. Der Cook ergänzt den anatomischen Augensockel, die an die Deform-Handgelenke gebundenen Palm-Frames und dieselben gehaltenen M4-Clips.

Das gemeinsame Observer-GLB belegt 77.967.768 Bytes. Der Client bindet es vor der Match-Aufnahme. Jeder belegte externe Slot erhält im Sichtbereich eine eigene Pose und einen eigenen dynamischen Vertexpuffer. Die kodierten Texturdaten bleiben zwischen den Skinning-Kopien geteilt. Waffe und Körper verwenden denselben Zustand und dieselbe Platzierung an replizierten Füßen und Blickrichtung. Ein konservativer Kamerakegel mit zwei Metern Reserve begrenzt Anlage und Aktualisierung. Im Sichtbereich liegt der reguläre Upload-Takt bei 30 Hz und ab 30 m bei 15 Hz. Die erste sichtbare Pose, ein Wiedereintritt ins Blickfeld, ein Respawn und ein Waffenwechsel aktualisieren im nächsten sichtbaren Frame. Abgelegte GPU-Ressourcen werden beim Runden- oder Matchwechsel freigegeben. Die aktuelle Netzwerkpose enthält ADS und Schusszähler. Das Nachladen des Gegners braucht einen replizierten Zeitstand.

## Reproduzierbare Abnahme

`nemisis_project_rifle_ready_cook_tests` kontrolliert die NCAR-Marker an benannten echten Meshbereichen und die kanonische Ausrichtung der vollständigen Projektfigur. `nemisis_project_rifle_ready_tests` importiert alle vier Laufzeitwaffen und prüft jeweils Hüft- und Zielhaltung bei −15°, 0° und +15° Blickneigung, jeweils mit FPS-Teilmengen und voller Beobachterfigur. Die beiden Handpositionen stimmen in Spielerkoordinaten innerhalb von 1 mm überein. Die Mündung stimmt nach einmaliger Transformation in die gedrehte Beobachterwelt ebenfalls innerhalb von 1 mm überein. Verwendeter NovaCore-Checkout mit lokalen Integrationsänderungen auf Basis von `fbbbfb3a18e945c28c2dc0bc7c5a8d8f8d541f56`.

Der MinGW-Release-Build mit Hand-IK und Project-FPS-Cook kompilierte Spiel und Host. Szenentest, Ready-Rig-Test, Cook-Test und lokaler Host-Test liefen in zusammen 44 Sekunden durch. Der Host-Test belegte auf Helion und Nysa die jeweiligen 1v1- und 2v2-Runden mit fensterlosen Probes. Die Prüfung der gerenderten Zusatzslots benötigt einen echten Client-Present, bevor der Client dem Server die Bereitschaft für die Karte meldet.

Für die Bildabnahme eignen sich im normalen Schießstand alle vier Waffen in der Hüft- und Zielhaltung, beim Wechsel und in der Mitte des Nachladens. Beim NCAR zeigt sich die korrigierte Laufachse am Mündungsblitz und an der Magazinausrichtung. Im Duell lassen sich M4 und Glock beim Gegner mit beiden Händen aus schräger Frontansicht vergleichen. Eigenständige Fingerclips pro Waffe und animierte Komponenten für alle Projektmodelle sind weiterhin Gegenstand der Animationserstellung.

## Änderungen aus der ersten ADS-Bildrunde

Im alten NCAR-Export blockierten zwei Scheiben und Teile ihrer Fassung die Visierachse. Der Blender-Cook entfernt die Scheiben und öffnet die vorhandene Fassung über eine Achse von 24 mm Durchmesser. Der GLB-Test prüft den zentralen Strahl und vier Strahlen mit je 5 mm Abstand durch die vollständige exportierte Waffenoberfläche. Der überarbeitete Export belegt 66.298.624 Bytes.

Die Glock-Griffe besitzen jetzt zwei benannte und nach innen orientierte Handflächenrahmen. Der Glock-Clip enthält 30 Rotationen an den vermessenen anatomischen Beugeachsen des Projektcharakters. Die bestehende Bewegungsanimation liefert Körper und Arme. Beim Ausrüsten der Glock ergänzt der Skinpfad die Fingerpose und löst anschließend beide Handflächen an der Waffe. Dieselben Clipdaten liegen in der vollständigen Beobachterfigur. [Glock-Pose](../../assets/metadata/project_glock_grip_pose.json)

Bei der FR-17 blockierten die opake Glasscheibe `Plane.022` und die Retikelscheibe `Circle` die vorhandene Reflexfassung. Der Export behält die Fassung und lässt fünf Strahlen frei, den mittleren und vier mit je 8 mm Versatz. Der lokale Visiermarker liegt bei X = 0 m, Y = 0,13635 m und Z = 0,154 m. Er weist nach +Z. Die Kameramontage verwendet 0,394 m Augenabstand.

Die Glock behält ihr vorhandenes offenes Visier. Die Kimmenoberkante liegt bei Y = 0,067476 m, das Korn bei Y = 0,066652 m. Bei der Kimme verläuft der Zielstrahl bei X = 0,0000144 m, Y = 0,06765 m und Z = −0,0109 m. Die Achse fällt um 0,306° und zieht am Korn 0,173 mm über der Krone vorbei. Die Kameramontage verwendet 0,3291 m Augenabstand. Beide Waffen richten den Visiermarker im vollen ADS auf die Mitte der dargestellten Kamera aus.

## M4-Stützgriff beim Schuss in Bewegung

Im Helion-Schussbild bei Host-Tick 291 stehen die Finger der linken Stützhand rechts neben dem M4-Gehäuse ab. Die älteren Walk-/Run-Kompositionen hatten andere Fingerrotationen als der auf die M4-Geometrie eingemessene Idle-Clip. Die Finger erben dieselbe montierte Handfläche. Negative X-Werte liegen bei Blick entlang +Z rechts im Bild.

| Anatomischer Finger links | Kürzester Hautabstand zuvor | Kürzester Hautabstand mit eingemessener Haltung |
| --- | ---: | ---: |
| Zeigefinger | 15,54 mm | 0,09 mm |
| Mittelfinger | 60,55 mm | 0,03 mm |
| Ringfinger | 32,96 mm | 0,07 mm |
| Kleiner Finger | 15,69 mm | 0,03 mm |

Die Messung verwendet die tatsächlichen Dreiecke des M4-GLB und die Vertices, deren Hautgewicht zu mehr als 60 Prozent auf dem jeweiligen distalen Deformgelenk liegt. Beide Posen verwenden dieselben Handflächenkoordinaten. Der Spielpfad übernimmt für die ausgerüstete M4 beim Halten die 15 anatomischen Stützfingerrotationen des vorhandenen Idle-Clips. Arm- und Körperbewegung kommen weiter aus der jeweiligen Lokomotion. Beim Nachladen wird die vorhandene Bewegung samt Handfreigabe weitergegeben. [Befundbild](visual/2026-11-22-render-playtest/integrated-combat/first-person-fire.png)

Der Laufzeittest für einen Schuss im Gehen bei vollem ADS vergleicht die tatsächliche Hautdeformation an 143 Vertices des linken Mittelfingers. Die seitliche Ausladung zur Waffenachse sinkt bei identischen Handflächenzielen von 107,54 auf 56,80 mm. Eine zweite Probe in der Mitte des Magazinwechsels prüft die identische abgelöste Fingerpose.
