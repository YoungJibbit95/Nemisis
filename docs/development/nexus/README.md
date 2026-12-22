# Nemisis · Entwicklungsplanung

[Gemeinsame Integration](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/README.md) · [NovaCore Engine](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/README.md) · **Nemisis** · [NovaCore Studio](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/README.md)

[Entwicklung](reference/Entwicklung.md) · [Roadmap](reference/Roadmap.md) · [Befunde](reference/Befunde.md) · [Ideen](reference/Ideen.md) · [Abnahme](reference/Abnahme.md) · [Verlauf](reference/Verlauf.md)

**155 Spielaufgaben** umfassen 148 offene Pakete, zwei laufende Entwürfe und fünf in Nexus dokumentierte Abschlüsse. Die erste Produktabnahme bleibt eine komplette Runde in Outer Facility. Für die spätere Übertragung auf Nysa muss dieselbe Version der Karte vom Editor über das Spiel bis zum Host nachweisbar sein.

## Der nächste spielbare Meilenstein

| Schritt | Nachweis | Übergabe |
| --- | --- | --- |
| [Revisionen festhalten](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/INTEGRATION.md#hq-3d61414d) | Spiel-, Engine- und UI-Revision, Build, Arena und Konfiguration im Protokoll festhalten. | Testfälle bekommen eine reproduzierbare Ausgangslage. |
| [Runde automatisiert reproduzieren](tasks/BASE.md#nem-7893fa02) | Ein autoritativer Host und zwei Clients durchlaufen Beitritt, Start, Bewegung, Treffer, Tod, Respawn und Rundenende. Zeit, Punkte und Endzustand müssen übereinstimmen. | Eingaben, Ticks, Ereignisse und Ergebnis für Wiederholungen sichern. |
| [Mit zwei echten Clients spielen](tasks/BASE.md#nem-e09692a3) | Auf beiden Clients Positionen, Rückmeldungen, Lebenspunkte, Munition, Uhr und Ergebnis beobachten. | Abweichungen mit Tick und Client kennzeichnen. Den [HUD-Abgleich](tasks/BASE.md#nem-bf5967c0) anhand derselben Runde führen. |
| [Nysa aus Studio laden](tasks/BASE.md#nem-49af50ae) | Arbeitskopie bearbeiten, sichern, erneut öffnen und im Spiel anhand derselben Datei prüfen. | Nach Facility und Nysa den [Transfer des Tests](tasks/BASE.md#nem-78b178e8) beurteilen. |
| [Größere Modi entscheiden](tasks/BASE.md#nem-41c6f3f3) | Erst die manuelle Facility-Abnahme auswerten. | Die bestehende 6v6-Messreihe dient der Lastprüfung. Die Modusentscheidung liegt beim Owner. |

## Spielarchitektur

Das Spiel übersetzt Eingaben in seine Bewegungsregeln, verarbeitet Aktionen im festen Tick und überlässt die Entscheidung über den Matchzustand dem Host. Clientvorhersage, Animation, Ton und HUD greifen auf eindeutig zugeordnete Ereignisse zu. Bei einer Korrektur dürfen Effekte und Punkte nicht erneut ausgelöst werden.

Für die Aufteilung von `GameApp` und `HostedRound` zuerst die Ergebnisse der bestehenden Pfade dokumentieren. Trainingswelt, privates Match und Host erhalten eine [gemeinsame Referenzmessung](tasks/GPL.md#nem-50be4ffe). Danach lassen sich [Host, Match und Transport](tasks/SRV.md#nem-d028d569) einzeln trennen. Die Charakterdarstellung prüft die [Landung aus Beobachtersicht](tasks/BASE.md#nem-0e21a7a3) und den [Wandkontakt in der Egoansicht](tasks/BASE.md#nem-d018da23) als eigene Entwürfe.

## Karten und Spieltest

Die drei World-JSON-Beispiele liegen unter [configs/maps](../../../configs/maps). Für Nysa-3 ist die [Projektkarte](../../../assets/maps/prototypes/nysa.map) mit ihrem Adapter maßgeblich. Eine Änderung an einer Arbeitskopie muss nach erneutem Laden im Spiel sichtbar sein. Gebackene Architektur, Himmel und gespiegelte Teamstarts haben eigene Quellen. Die [Duell-Konfiguration](../../../configs/maps/duel) und der daraus erzeugte Match-Stand sind separat zu prüfen. Das Inventar der Formate steht im [Weltplan](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/WLD.md#eng-5f82c907).

## Arbeitspakete nach Fachbereich

Die Nummern in den Titeln stammen aus dem Fachplan. Die Spalte P0 zählt Aufgaben mit dieser Kennzeichnung im Titel. Die separate Priorität der Nexus-Karte steht im jeweiligen Detailblatt.

| Paket | Aufgaben | P0 | Ziel und Abnahme |
| --- | ---: | ---: | --- |
| [BASE · Bestand und erste Abnahmen](tasks/BASE.md) | 16 | 2 | Facility, Kameraführung, UI-Abgleich und den Nysa-Test mit den echten Projektdateien protokollieren. |
| [MOV · Movement und Eingabe](tasks/MOV.md) | 22 | 16 | Eingabe, Locomotion, Fähigkeiten und Kamera auf denselben Strecken mit reproduzierbaren Ticks vergleichen. |
| [PHY · Physik und Kollision](tasks/PHY.md) | 3 | 3 | Projektkollision und Motorverhalten auf realen Hindernissen prüfen. Abweichungen gegenüber der Referenz quantifizieren. |
| [NET · Netzwerk und Replikation](tasks/NET.md) | 14 | 8 | Autorität, Vorhersage, Ereignisse und Wiederverbindung mit zwei Clients und einem gemeinsamen Verlauf prüfen. |
| [SRV · Dedicated Server](tasks/SRV.md) | 20 | 9 | Hostzustände, Abbruch, Überlastung, Matchende und Freigabe der Ressourcen im Prozess messen. |
| [GPL · Gameplay-Framework](tasks/GPL.md) | 22 | 12 | Regeln und Gameplay-Definitionen konsistent in Training, Client und Host anwenden. Fehler vor einer Zustandsänderung erkennen. |
| [ANM · Animation und Rigging](tasks/ANM.md) | 15 | 7 | Erste und dritte Person am selben Aktionszustand auswerten und die Kontaktzeitpunkte am Modell kontrollieren. |
| [WLD · Welt und Level](tasks/WLD.md) | 15 | 7 | Kartenquellen, IDs, Spawns und Kollision je Format prüfen. Nysa ist die gemeinsame Referenz für große Szenen. |
| [AST · Assets und Content-Pipeline](tasks/AST.md) | 1 | 1 | Den realen Spielkatalog mit dem aufbereiteten Paket vergleichen und fehlende Referenzen kenntlich machen. |
| [RND · Rendering und GPU-Ressourcen](tasks/RND.md) | 1 | 0 | Lesbarkeit und Bildkosten unter denselben Kamera- und Gerätebedingungen vergleichen. |
| [CORE · Core und ECS](tasks/CORE.md) | 6 | 5 | Die Laufzeitverträge an Spielobjekten, Tickgrenzen, Speicherung und Diagnose testen. |
| [AUD · Audio](tasks/AUD.md) | 17 | 5 | Spielereignisse hörbar zuordnen und doppelte Wiedergabe bei Netzwerkkorrekturen erkennen. |
| [STU · Studio und Authoring](tasks/STU.md) | 3 | 1 | Einen realen UI-Bildschirm, den Versionsabgleich beim Spielstart und getrennte Mehrprozessprofile nachweisen. |

[Abnahmekriterien](../../recovery/ROADMAP.md) · [Spielarchitektur](../../01_GAMEPLAY_ARCHITECTURE.md) · [Playtest](../../AUTHORED_WORLD_PLAYTEST.md) · [Projekt-Kanban](../../19_PROJECT_KANBAN.md)
