# MOV26 · Wandhand und Waffenführung beim Wiederanlegen

Basis Nemisis `fa89619` mit MOV25 und NovaCore `0f672bf`. Beim ersten
ADS-Anteil verwarfen die Handziele und der Animator bisher die letzte
gelöste Wandpose. Die Hand kehrt nun innerhalb von 120 ms relativ zur
Schulter zurück. Anlegen kann die Rückkehr beschleunigen, Loslassen
lässt sie weiterlaufen. Volles ADS und exklusive Aktionen haben Vorrang.
Die Abzugshand schließt beim Schuss sofort. Die Waffe übernimmt für
Aufstieg und Fall die exponentielle Antwort des Körpers mit 20/s.

Die erweiterten `nemisis_player_animation_tests` melden gegen die Basis
elf fehlgeschlagene Prüfungen. Mit MOV26 bestehen sie einschließlich
60, 120, 165, 240 Hz und unregelmäßiger Kurvenabtastung. Auch die
isolierten Tests für First-Person-Rig und Handconstraints bestehen.

Eine lokale CPU-Probe mit Iris, festen 60 Hz und ruhender Modellwurzel
spielt Sprung, Wallrun auf beiden Seiten, Abstoß in Tick 24 und Landung
mit Richtungswechsel in Tick 53. Die Werte messen sichtbare Wege pro Tick.

| Fall | Basis | MOV26 |
| --- | ---: | ---: |
| Handgelenk links / rechts, ADS im Abstoß-Tick | 464,5 / 346,9 mm | 36,9 / 32,1 mm |
| Größter Schritt links / rechts in Tick 24–31 desselben Falls | 464,5 / 346,9 mm | 135,0 / 99,7 mm |
| Stützhand, ADS und Schuss in Tick 25 | 424,6 mm | 73,0 mm |
| Mündung, Landung aus der Hüfte | 101,6 mm | 89,2 mm |
| Mündung, ADS und Schuss im Landetick | 63,8 mm | 52,0 mm |

Alle 1.060 Vergleichsschritte zeigen gleiche ADS-, Schuss- und
Munitionsverläufe. Bei gehaltenem ADS ab Tick 23, 25, 52 oder 53 liegt
`socket_ads_sight` jeweils erstmals in Tick 60, 62, 89 oder 90 unter
1 mm Abstand zum Zielpunkt 14 cm vor der Kamera, auf beiden Ständen.
Beim Sofortschuss in Tick 25 bleibt ein Abzugshandschritt von 286,1 mm.
Offen sind die Sichtprüfung mit gebündelten Ticks auf Aurelia und der
Abgleich von Kamera, Mündung und Treffer an niedriger Deckung.
