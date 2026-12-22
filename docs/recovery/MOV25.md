# MOV25 · Gleichmäßiger Kameraversatz im freien Sprung

Nemisis `6fed460f8510b44f2bcd688e9494e97bd71d4d99` mit beiden NovaCore-Pins auf
`0f672bf7ffe1d6932c260fea772936720a23185e`. Teil von [MOV-P09b](../development/nexus/tasks/MOV.md#nem-6c46614c).

Der bestehende Renderpfad für das lokale Auge und die First-Person-Geometrie
verwendet jetzt auch bestätigte gerade Flugsegmente. Bei Kontakt, bestätigter
Landung, Haltungswechsel, versetztem Sweep-Start oder korrigiertem Ende gilt
die aktuelle Position. Das gilt auch für Wallrun, Mantle und Dash. Der
Versatz wird nach der festen Simulation auf die sichtbaren Modelle und
die Kamera angewandt.

Der isolierte MinGW-Test kompiliert dieselben Kamera- und Blick-Quellen wie
`nemisis_player_camera_rig_tests`. Mit der Kamera der Basis schlagen 29
Regressionsprüfungen fehl. Mit MOV25 besteht der gesamte Kameratest.
Die synthetische Reihe misst Aufstieg und Abstieg mit je 100 mm vertikaler
Bewegung pro 60-Hz-Tick. Eine zweite Probe prüft variable Renderintervalle
beim Absprung und die Darstellung im ersten Kontaktbild.

| Renderfrequenz | Größter vertikaler Schritt vorher → jetzt | Wiederholbilder je Reihe vorher → jetzt |
| --- | ---: | ---: |
| 30 Hz | 200 → 200 mm | 0 → 0 |
| 60 Hz | 100 → 100 mm | 0 → 0 |
| 120 Hz | 100 → 50,0 mm | 15 → 0 |
| 165 Hz | 100 → 36,4 mm | 27 → 0 |
| 240 Hz | 100 → 25,0 mm | 45 → 0 |

Unabhängige Prüfung durch `mov25_review` mit GPT-6.3 Astra. Das sichtbare
Auge kann im freien Flug bis zu einen Tick hinter dem aktuellen Schussursprung
liegen. An Kontakten wechselt die Darstellung sofort zum gelösten Stand.
Die zentrale Spielprüfung auf Aurelia soll [die Nordarkade](MOV24.md),
ADS über niedriger Deckung und das Zusammenspiel von Auge, Körper und Händen
bei Absprung und Landung abdecken.
