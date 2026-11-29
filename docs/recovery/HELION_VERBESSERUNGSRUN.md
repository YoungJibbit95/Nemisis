# Helion Station – Verbesserungsrun vom 22. November 2026

Der [Audit](TECHNIK_UND_SPIELGEFUEHL.md) betrachtete den Frachthof aus Sicht eines einzelnen Operators. Dieser Run führt dieselbe Karte vom normalen Menü bis zum lokalen Duell weiter. Das zerstörte Dock, die Kairon-Beschilderung und die Zollanlage machen aus den beiden Hallen einen Ort der Nemisis-Geschichte. Der Trainingspfad bleibt zum Einüben von Routen und Waffen zugänglich.

## Was sich beim Spielen ändert

![Vulkan-Aufnahme vom Südtor mit sichtbarem Andockring, Zollhaus, M4 und Zielanzeige](visual/2026-11-22-helion/facility.png)

| Bereich | Umsetzung | Qualitätsgrenze |
|---|---|---|
| Welt und Level | Am Eingang ist der beschädigte Andockring schon von unten erkennbar. Frachtmarkierungen führen zwischen Transit und Zoll. Zwei neue Aufbauten auf den Dächern haben dieselbe Form in der Kollision. Der reproduzierbare GLB-Cook enthält sieben Materialgruppen. [Karte](OUTER_FACILITY.md) | Der Hof ist eine erste Kampfarena. Für das Urteil über Flanken, Sichtlinien und Spawn-Sicherheit fehlen organisierte Partien. |
| Oberflächen, Licht und Shader | Eigene Farb-, Normal- und Rauheitsdaten unterscheiden Fahrbahn, Platten, Fassade und Schilder. Gerichtete Schatten und spiegelndes Himmelslicht lassen sich für die Facility getrennt einstellen. Die Himmelstextur wird auf einem Worker berechnet. Für die M4 werden aus der ursprünglichen Höhe echte Tangentennormalen gebacken. Der Graphitlack erhält die Oberfläche und den Kantenabrieb der Vorlage. [Lichtprofil](../../configs/render/dev_range_render.json) · [Waffen-Cook](../../tools/assets/bake_helion_rifle_surfaces.py) | Maskierte Materialien können weiterhin auf den einfachen Shader zurückfallen. Lokale Reflexionsproben und ein kompletter Satz handgefertigter Umgebungsassets stehen aus. |
| Core, Speicher und Leistung | Der Renderer teilt statische Vertex- und Indexdaten mit dem Assetkatalog. Dynamisch verformte Figuren behalten eigene Buffer. Meshstatistiken werden beim Registrieren und Freigeben fortgeschrieben. Im Spiel werden Konfigurationsdateien bis zu viermal je Sekunde geprüft und unveränderte Nutzereinstellungen ohne JSON-Serialisierung verglichen. Metallic/Roughness benötigt auf geeigneten Geräten zwei Farbkanäle. [Katalog](../../../Novacore-Engine/engine/src/render/Mesh.cpp) · [Materialresidenz](../../../Novacore-Engine/engine/src/render/VulkanMaterialTextures.cpp) | Die Materialstatistik zählt nur ihr Teilbudget. Prozess-RAM, Gesamt-VRAM und GPU-Passzeiten benötigen eigene Messungen. |
| Bewegung und Physik | Beim Slide sinkt die Kapselhöhe von 1,80 auf 1,33 m. Die Figur wartet unter einer Decke auf ausreichenden Platz zum Aufrichten. Augenhöhe und Schussursprung folgen der Haltung. Kamera-Bob und Neigung lassen sich reduzieren. Die Kontaktseite bestimmt die Neigung beim Wandlauf. [Kollision](../../game/src/dev/GreyboxCollision.cpp) · [Kamera](../../game/src/player/PlayerCameraRig.cpp) | Die qualitativen Kriterien für die nächsten Läufe sind absichtliche Landepunkte, kontrollierbare Richtungswechsel und lesbare Ziele während des Slidens. |
| Gunplay und Feedback | Magazin und unterbrochener Reload gehören zur jeweiligen Waffe. Im Training berücksichtigt der erste gültige Treffer Deckung, Distanz und Körperzone. Beim erneuten Ziehen einer bereits benutzten Waffe erzeugt deren alter Schusszähler keinen Fire-Event. [Waffensimulation](../../game/src/weapons/WeaponSimulation.cpp) · [Schusskontakt](../../game/src/dev/DevTargetRange.cpp) | Für TTK, Rückstoß und Streuung bleibt eine gemeinsame Spielabnahme mit Maus und Controller erforderlich. |
| First Person, Animation und Rigging | Die M4 behält den geprüften neutralen Hüftanschlag und weicht im Slide sowie beim Mantle aus der Sichtlinie. ADS nutzt den gemessenen Visierpunkt. FR17 und Sidearm verwenden die anatomischen Projektarme und eigene Griffziele. Die verbleibende Kamerabewegung kann im Settings-Tab angepasst werden. [Darstellung](../../game/src/dev/DevRangeRenderScene.cpp) · [Grifftests](../../tests/player_hand_constraints_tests.cpp) | Fingerkontakt in jeder Phase, Magazinwechsel mit eigener Animation und konsistente Autorqualität für den ganzen Waffensatz bleiben offen. |
| Menü und HUD | Das reguläre Spiel bündelt Schrift aus einem FreeType-Atlas pro Frame. Im Play-Tab zeigt die Vorschau die Facility mit Zielen, im Hof nennt das HUD das nächste lebende Ziel samt Entfernung. Das Duell hat Punkte, Restzeit, HP und Magazin als eigene Anzeige. [Menü](../../game/src/ui/GameMenu.cpp) · [Atlas](../../game/src/ui/InterfaceFont.cpp) | Ultrawide, TV-Abstand und die Bedienung mit echtem Controller benötigen gesonderte Spieltests. |
| Audio | Zwölf synthetisierte Signale unterscheiden Waffenklassen, leeren Abzug, Reload, Treffer, Eliminierung und Bewegung. Vier Stimmen priorisieren wichtige Ereignisse. Der Server kann ohne Audiogerät laufen. [Spielaudio](../../game/src/audio/GameAudio.cpp) | Räumliche Ortung, Materialschritte, Hallräume und Mixqualität mit Kopfhörern gehören in die nächste Audioabnahme. |

## Lokal spielen

Den Vulkan-Release aus seinem [Buildordner](../../build/playtest-vulkan) starten. **Play → Helion Station** öffnet den Solo-Hof. Für das Duell in diesem Ordner einen Server starten und in zwei Spielfenstern **Modes → Join local duel** auswählen. Der direkte Clienteinstieg ist ebenfalls verfügbar.

```powershell
.\nemisis_game.exe --match-server=27015
# In zwei weiteren Fenstern jeweils aus demselben Buildordner
.\nemisis_game.exe --join-local=27015
```

Beide Clients verwenden die Facility-Kollision und sagen Eingaben lokal voraus. Der Server entscheidet über Treffer, HP, Respawn und Endstand. Die Fremdansicht verwendet eine eigene Skelettpose. Im Kopf-an-Kopf-Test wechselte der Schütze nach dem ersten Abschuss vom Gewehr zur Pistole. Server und Clients bestätigten im selben Lauf 2:0, zehn Treffer, 150:0 HP, zehn Schuss in der Pistole und 25 im geholsterten Gewehr. [Dreiprozestest und Regeln](../development/LOCAL_FACILITY_DUEL.md)

Eine separate Grafikprobe lief mit einem Server und zwei vollwertigen Vulkan-Fenstern. Aus beiden Blickrichtungen sind der gegnerische Operator, die Rundenuhr und das Match-HUD sichtbar. Die Bilder stammen aus den jeweiligen Swapchains und wurden zu unterschiedlichen Zeitpunkten gespeichert. Der erste Client meldete 709 Gelenke und 78.456 aktualisierte Vertices für den entfernten Operator. [Blick zum Ring](visual/2026-11-22-helion/duel-0.png) · [Gegenansicht](visual/2026-11-22-helion/duel-1.png) · [Clientprotokoll](visual/2026-11-22-helion/duel-client.txt) · [FR17 auf der Laufroute](visual/2026-11-22-helion/fr17.png) · [Play-Menü](visual/2026-11-22-helion/menu.png)

Die Gegenansicht zeigt den größten gestalterischen Unterschied im Hof. Vom Südeingang aus führen Ring und Architektur den Blick. Der zweite Operator sieht beim Spawn hinter seinem Gegner vorwiegend eine leere Begrenzungswand. Für diese Seite lohnt sich als nächstes eine gegliederte Frachtschleuse mit seitlicher Deckung und einer erkennbaren zweiten Route. Sie würde den Einstieg beider Seiten verbessern und dem nächsten Spieltest eine konkrete Frage geben.

## Speicherabnahme

Beim gleichen Vulkan-Kartenwechsel mit Ladeabbruch und Rückkehr sank die Zahl abgewiesener Materialbildanforderungen von sechs auf null. Der alte Lauf hielt 48 Bilder und 1.051.520.000 Byte, der neue 62 Bilder und 1.044.502.016 Byte. Damit blieben 27,89 MiB im 1-GiB-Teilbudget frei. Bei der letzten Registrierung entfielen 20.697.684 Byte auf gemeinsam genutzte Vertex- und Indexdaten. Der Zähler beschreibt genau diese Arrays. [Alter Lauf](visual/2026-11-22/deployment-vulkan.txt) · [Neuer Lauf](visual/2026-11-22-helion/deployment-vulkan.txt)

Die visuelle Handprüfung hat die Gestaltung tatsächlich verändert. Eine tiefer platzierte M4 verdeckte zu viel von der Schusshand. Der gewählte Hüftanschlag zeigt im CPU-Rastertest 284 von 625 gemessenen Handpixeln. Für FR17 und Sidearm prüft die Suite mit den echten GLBs zwölf Kombinationen aus Hüfte, ADS und Blickneigung. [Test der importierten Geometrie und Griffziele](../../tests/dev_range_render_scene_tests.cpp)

Auf der bewegten Sidearm-Route wurden 98 Posen auf die GPU übertragen. Bei 17 davon meldete der Solver mindestens ein unerreichbares Griffziel. Damit ist die anatomische Darstellung im Spiel angekommen. Die dynamischen Übergänge benötigen eine weitere Posekorrektur. Im Facility-Aufnahmelauf beanspruchte die Himmelsberechnung auf dem Worker 1.249 ms, die Übernahme auf dem Renderthread 3,01 ms. Der frühere synchrone Versuch blockierte den Renderthread rund 795 ms. Diese Einzelwerte entstanden unter unterschiedlicher Systemlast. [Sidearm im Spiel](visual/2026-11-22-helion/sidearm.png) · [Routenprotokoll](visual/2026-11-22-helion/sidearm-route.txt) · [Licht- und Uploadprotokoll](visual/2026-11-22-helion/facility-vulkan.txt)

## Bildzeiten bei 1080p

Der neue Benchmark fährt 540 feste Simulationsschritte mit der M4 ab. Er beginnt die Messung erst nach bestätigter Vulkan-Präsentation mit den angeforderten Himmelsreflexionen. Alle drei Durchläufe erreichten bei 1920 × 1080 exakt dieselbe Endposition, 13 Schüsse und vier Treffer. Die Ø-Bildraten lagen bei 174,2, 206,9 und 118,9 FPS, die jeweiligen p99-Framezeiten bei 11,43, 11,03 und 19,56 ms. Auf diesem Rechner mit konkurrierenden Workloads waren damit dauerhaft 144 Hz nicht nachweisbar. Die Messung beurteilt die Solo-Route im Release-Build. [Messprotokoll mit EXE-Prüfsumme](visual/2026-11-22-helion/benchmark/summary.json)

Im bisherigen Verfahren mit 900 dargestellten Frames lagen die neuen 1080p-Läufe bei 46,74 / 136,98 / 57,58 FPS. Das Audit hatte 115,17 / 147,33 / 130,50 FPS gemessen. Szene, Anzahl simulierter Ticks und Hintergrundlast variierten. Zwei neue Läufe hatten p99 über 100 ms. Eine allgemeine Beschleunigung lässt sich daraus nicht ableiten. [Detaillierter Vorher-nachher-Vergleich, Histogramme und Rohdaten](visual/2026-11-22-helion/PERFORMANCE.md)

## Getesteter Stand

Nemisis lief auf `foundation/latest-dev` mit Basis `e1d8801bb249bacb3afd0c8377d1bc08f4be481c`. NovaCore wurde aus dem benachbarten Checkout mit Basis `fbbbfb3a18e945c28c2dc0bc7c5a8d8f8d541f56` und lokalen Änderungen gebaut. Die gemessene Spiel-EXE hat SHA-256 `cd4a38734eb9c341999124c7db55a18d8ff7420aee6f00a572f76d248bed44bd`. Während der Abnahme wurden im gemeinsamen Arbeitsbereich auch Netzwerk- und Prototypkarten weiterentwickelt. Die Pin-Dateien verwiesen bei Abschluss auf den separaten Transport-Commit `413f73997f6f498a6793fb999a104bd39f49c515`. Für eine Reproduktion werden zusätzlich die lokalen Engine- und Spieländerungen dieses Runs benötigt.

Alle 11 Engine-Tests und alle 42 Tests des unabhängigen MSVC-Debug-Builds bestanden. Im Vulkan-Release bestanden nach den gezielten Korrekturen und Wiederholungen 60 unterschiedliche Spieltests, darunter sieben GPU-Tests. Der erste Prüflauf beanstandete die Sichtbarkeit der M4-Griffhand. Bei einer Wiederholung traf der Menütest auf ein neueres Kartenformat. Er bestand mit dem zugehörigen aktualisierten Parser in Debug und Release. [Einzelergebnisse einschließlich der ersten Fehlversuche](visual/2026-11-22-helion/testlaeufe.txt)

## Reihenfolge für die nächste Spielabnahme

1. Zwei Menschen spielen wiederholt den Wechsel zwischen Hof und Dächern. Pro Begegnung festhalten, ob Gegner, Deckung und Fluchtweg früh genug lesbar waren, wie viele Treffer nach dem Überqueren der Deckung erschienen und ob der Spawn eine zweite Route bot.
2. Auf dieser Strecke je einen Rifle- und Sidearm-Durchgang mit identischen Eingaben aus erster und fremder Sicht aufnehmen. Griffwechsel, Visier, Mündungslicht, Fußkontakt, Slide-Ende und Rückkehr aus dem Reload nebeneinander abnehmen.
3. Erst danach den zweiten Sektor mit derselben Materialbibliothek ausarbeiten. Auflösung, Assetresidenz und Frametimes über den ganzen Kartenwechsel parallel zur Spielbildabnahme prüfen.
