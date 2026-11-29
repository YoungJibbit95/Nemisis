# Art-Abnahme im Vulkan-Client

Die [Galerie](../map_concepts/spielansicht.html) zeigt Spielbilder in 1280 × 720 auf einer RTX 3070 Ti. Grundlage sind der lokale Nemisis-Stand `e1d8801` und NovaCore `fbbbfb3`, jeweils mit den gemeinsamen Änderungen. Die Bildläufe dienten zur Prüfung von Geometrie, Sichtlinien, Eingabe und Haltung. Framezeiten stammen aus den getrennten Release-Messungen. [Rendering-Messungen](RENDERER_165HZ.md)

## Karten und Maßstab

Vier Kamerafahrten durch Helion und Nysa liefen je 480 Frames, jeweils bei Tag und Nacht. Der Gepäckwagen rechts vor dem Zoll ist samt Griffbügel und Koffern aus der Anlaufrichtung sichtbar. An Nysas Laborzugang steht die Filteranlage links neben der Tür. Am Wassersteg lässt sich das Gerät seitlich betrachten. Im Feld sind die geknickten Blätter, Brettwurzeln und niedrigen Pflanzen unterhalb der Baumkrone zu erkennen. Zwischen den Pflanzinseln bleibt freier Boden sichtbar. In den vier Fahrten meldete das Spiel jeweils null Pose-Samples, Skinning- und Uploadvorgänge für den unsichtbaren lokalen Körper und die Arme.

Der Geometrieprüfer erreichte beide Türen und die Innenraumdurchquerung in allen 14 Gebäuden. Im separaten Mehrspieler-Raster betrug die größte Wegdifferenz zwischen gleichrangigen Startplätzen bis zum ersten gemeinsamen Ziel auf Helion 1,15 m und auf Nysa 0,60 m. [Geometrie und Material](../map_concepts/ABNAHME.md) · [Mehrspielerpläne](../map_concepts/MEHRSPIELER.md)

## Eingabe im regulären Spiel

Auf Helion startet jeder der vier Läufe mit der jeweiligen ausgerüsteten Waffe. Hüftansicht aufnehmen, die rechte Maustaste halten und bis zum Ende des Anschlags warten. Im Visier schießen, beide Maustasten lösen und R drücken. Nach dem Nachladen mit Umschalt+W anlaufen und aus dem Lauf mit C in den Slide wechseln. Die Tasten 4 und 6 wechseln zwischen Primärwaffe und Pistole. Zum Wiederholen des Kartenstarts genügt die CLion-Startkonfiguration **Nemisis - Latest Dev (Vulkan)** mit den Argumenten `--game --map=helion`.

Die ursprüngliche Belegung fragte die mittlere Maustaste für das Zielen ab. Der normale Rechtsklick erreicht jetzt das ADS-Eingabesignal. Der Eingabetest übergibt dieselbe numerische Maustaste wie SDL. Die M4-Aufnahme zeigt das hintere Visier vor der Bildmitte und das ausgeblendete Hüftfadenkreuz. [M4 im Visier](visual/2026-11-22-art-playtest/ar_01-ads.jpg)

| Projektwaffe | Befund aus der Spielkamera |
| --- | --- |
| M4A1 | Die Öffnung im hinteren Visier liegt in der Bildmitte. Im Sprint bleiben Lauf, Waffengehäuse und Stützhand im Bild. Beim Slide sinkt die Kamerahöhe mit dem Körper. [Sprint](visual/2026-11-22-art-playtest/ar_01-sprint.jpg) · [Slide](visual/2026-11-22-art-playtest/ar_01-slide.jpg) |
| FR-17 | Durch die offene Reflexfassung ist der Himmel hinter dem Dock sichtbar. Der kleine beleuchtete Zielpunkt erscheint bei ausgerichteter Optik. [Visier](visual/2026-11-22-art-playtest/smg_01-ads.jpg) |
| Glock 19 | Kimme und Korn liegen in der Bildmitte. Die Stützfinger schließen sich um die Griffhand. [Visier und Hände](visual/2026-11-22-art-playtest/sidearm_01-ads.jpg) |
| NCAR Breach Rifle | Die überarbeitete Öffnung gibt die Sicht durch die Fassung frei. Das längere Modell wird in der Bewegung näher am Oberkörper getragen. [Visier](visual/2026-11-22-art-playtest/shotgun_01-ads.jpg) · [Sprint](visual/2026-11-22-art-playtest/shotgun_01-sprint.jpg) |

Der Test mit den Originalmodellen durchlief 355 Posen je Waffe. In allen 1.420 Zuständen erreichten beide Hände ihre Griffziele mit weniger als 1 mm Abweichung. In den 560 Bewegungsproben blieben Mündung und Armgeometrie im Kamerafrustum. Für die Bildprüfung wurden Schuss, Nachladen, Sprint, Slide und Waffenwechsel über reguläre Spieleingaben ausgelöst. Die Nachladesequenz der M4 lässt sich bildweise mit dem [Clip aus 17 Spielbildern](visual/2026-11-22-art-playtest/ar_01-reload.mp4) vergleichen.

In den abschließenden nativen Eingabeläufen berechnete das Spiel jeweils 363 Armposen für M4, FR-17 und Glock sowie 366 für NCAR. Alle 1.455 erreichten ihre Handziele. Der Solver meldete null ungültige oder unerreichbare Posen. In der früheren NCAR-Fassung überstieg die Stützhand beim Anlaufen aus dem Stand für zwei Bilder ihre Reichweite. Ein Trace maß 5,4 und 25,9 mm Restabstand. Die getragene Haltung baut sich jetzt zusammen mit der Laufanimation auf. Alle vier Läufe endeten nach dem Waffenwechsel regulär. Die sieben fokussierten Tests für Eingabe, Menü, HUD, Animation, Szene, Rig und Cook bestanden. [Bild- und Build-Prüfsummen](visual/2026-11-22-art-playtest/capture-evidence.json)

Der M4-Cook gibt das ursprüngliche Magazin als eigene Zeichengruppe frei. Der Nachladeverlauf bewegt es relativ zum Gehäuse. Die drei anderen Projektwaffen nutzen ihre eigenen Griffziele und animierte Hand- und Waffenhaltungen. Separate bewegliche Verschlüsse und Magazine für diese drei Waffen sowie eigene Animationsclips aus einer DCC-Anwendung bleiben offen. [Rigquellen](PROJECT_WEAPON_RIG_2026-11-22.md) · [Posen und Bewegungsprüfung](FIRST_PERSON_RECOVERY.md)

## Mehrspieler

Im Nysa-2v2 standen ein Vulkan-Client und drei fensterlose Clients auf dem dedizierten Server. Im Spielbild sind der Teamoperator mit M4, die Matchuhr und die segmentierten Anzeigen lesbar. Alle drei Remote-Slots luden die Figur hoch. Zwei Figuren blieben hinter dem Labor verdeckt. Im Nahbild zeichnen sich am Haaransatz harte Kanten ab. Das Match endete bei Tick 1560 mit einem Unentschieden.

Im Duell auf Outer Facility registrierte der Host zwei Treffer und 74,4 verbleibende Lebenspunkte des Gegners. Die Bildfolge zeigt den Trefferindikator, den Magazinstand 28, die orangefarbenen Nachladesegmente und anschließend wieder 30 Patronen. Gegnerisches Nachladen benötigt im Netzwerk noch einen replizierten Fortschritt. [Sieben native Matchbilder und Prüfdatensatz](visual/2026-11-22-art-playtest/match/README.md)

Der frühere gelbe Schusseffekt verdeckte in einem Helion-Duell einen Teil der Sicht. Der Renderer zeichnet nun kurze additive Lichtimpulse mit Tiefentest. Im wiederholten Duell bleibt der Spieler hinter dem Visier zu sehen. Der Auswurfimpuls sitzt leicht unterhalb und rechts davon. Der Host bestätigte vier Treffer aus elf lokalen Schüssen. [Bild des früheren Effekts](visual/2026-11-22-helion-combat/first-person-fire.png) · [Aktuelles Schussbild](visual/2026-11-22-render-playtest/final-combat/first-person-fire.png)

Im früheren CLion-Match standen rechts neben der M4 drei Finger der linken Stützhand vom Gehäuse ab. Der Bewegungspfad übernimmt jetzt deren Griffpose aus der am Projektmodell eingemessenen Ruhehaltung. Das Nachladen behält seinen eigenen Verlauf. Im neuen Helion-Duell schließt sich die Hand auch beim Schuss in Bewegung um das Gehäuse. Die Bilder zeigen vergleichbare Blickrichtungen bei Tick 291 und Tick 280. Beim ersten Wiederholungsversuch kamen die Spieler nur kurz in Sichtkontakt. Die ausgewertete zweite Runde endete bei Tick 600 mit vier bestätigten Treffern aus sechs lokalen Schüssen. [Früherer Griff](visual/2026-11-22-render-playtest/integrated-combat/first-person-fire.png) · [Aktueller Griff](visual/2026-11-22-art-playtest/match/m4-griff/first-person-fire.png) · [Release-Client, Server und Bildprüfsummen](visual/2026-11-22-art-playtest/match/m4-griff/summary.json)
