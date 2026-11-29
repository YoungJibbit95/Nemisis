# Lokales Facility-Duell

Ein Nemisis-Server und zwei Fenster spielen auf demselben Rechner. Den Server mit `nemisis_game --match-server=27015` starten und in zwei weiteren Prozessen `nemisis_game --join-local=27015` ausführen. Der erste fertig geladene Client wartet auf den zweiten. Die Standardbelegung für Primärwaffe und Pistole entspricht dem Solospiel. Mit den Standardregeln beendet der Server die Runde nach zehn Eliminierungen oder drei Minuten. Bei Gleichstand nach Zeitablauf endet sie unentschieden. Eine Eliminierung löst nach 90 Serverticks die Rückkehr am Startpunkt aus. Der beschriebene Test verwendet 127.0.0.1.

## Zuständigkeit pro Tick

1. Der Client übernimmt Blick-, Bewegungs- und Waffenaktionen aus dem GameplayInputBuffer. Sein FacilityMatchClient vergibt eine lokale Befehlsnummer, behält den Befehl bis zur Bestätigung und simuliert Bewegung, Kollision, Magazin und Rückstoß voraus.
2. Der Server ordnet einen lokalen UDP-Absender genau einem der beiden Spieler zu. Pro Spieler und festem 60-Hz-Schritt verarbeitet er höchstens einen neuen Befehl. Wiederholte Befehlsnummern fallen weg. Daraufhin führt er denselben FacilityMotor mit der statischen Outer-Facility-Geometrie aus. NovaCore liefert Datagramme und die generischen Kollisionsabfragen. Nemisis legt Traversal, Spawnpunkte, Waffen und Spielregeln fest.
3. Nach der Bewegung beider Figuren ordnet der Server Schüsse nach ihrer Entfernung zu Facility-Deckung und gegnerischen Trefferzonen ein. Seine Waffendefinition bestimmt den Schaden. Zwei im selben Tick abgegebene Schüsse können beide treffen. Nur der Server ändert HP, Trefferzähler, Punkte, Respawn und Rundenuhr.
4. Jeder Client erhält beide Spieler, die letzte bearbeitete Befehlsnummer, Waffenmagazine einschließlich Holster und den vollständigen Traversalzustand. Er verwirft bestätigte Eingaben, übernimmt den Serverzustand und spielt ausstehende Befehle erneut ab. Die Gegnerpose nutzt die replizierten Werte. Trefferfeedback verwendet den bestätigten Trefferzähler.

## Nachweis mit drei Prozessen

`ctest --test-dir build/playtest-vulkan -R nemisis_local_facility_duel -V` startet einen Server auf einem freien Port und zwei Clients ohne Fenster. Beide bewegen sich mit Eingabe 1 vorwärts. Spieler 1 erzielt mit dem Gewehr eine Eliminierung, wechselt zur Pistole und trifft nach dem Wiedereinstieg erneut. Der Test vergleicht den Endstand beider Clients einschließlich Uhr, Positionen, HP und beider Magazine mit der Serverausgabe.

Getesteter Quellstand vom 22. November 2026 ist NovaCore `fbbbfb3a18e945c28c2dc0bc7c5a8d8f8d541f56` und Nemisis `e1d8801bb249bacb3afd0c8377d1bc08f4be481c`, jeweils mit lokalen Änderungen dieses Arbeitsstands. Im eigenständigen MinGW-Test lagen Vorhersage, Serverwert und Bestätigung bei Eingabe 1 für Spieler 1 bei Z = −25,9872 m und für Spieler 2 bei Z = −16,0128 m. Ein Lauf endete bei Servertick 158 mit 2 zu 0, 150 zu 0 HP, zehn bestätigten Treffern und zehn verbleibenden Pistolenschüssen. Im geholsterten Gewehr blieben 25 Schuss. Beide Clients meldeten dieselben Werte. Die genaue Abschluss-Ticknummer hängt von der lokalen Prozessplanung ab.

Der gemeinsame Integrationsstand kann frühere Gegnerpositionen anhand eines vom Server begrenzten Tickfensters auswerten. Der hier beschriebene Mehrprozesstest lief über Loopback. Latenz, Jitter und Paketverlust auf zwei physischen Rechnern brauchen einen eigenen Versuch. Die aktuelle Runde verwendet feste Spawnpunkte. Spawn-Auswahl nach Sichtlinien, Körperverdrängung und der Wiedereinstieg unter Beschuss gehören zum nächsten Spieltest.

