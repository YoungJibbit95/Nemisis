# Movement · historische Prüfungen

| Prüfung | Beobachtung |
|---|---|
| Skillformat und Referenzen | `quick_validate.py` mit Python 3.10 und PyYAML 6.0.1 meldete für den neuen Skill und den Benutzer-Skill jeweils „Skill is valid!“. Alle acht im Text genannten Code-/Dokumentationspfade existieren im Kandidaten. |
| Jolt ausgeschaltet | Im vorhandenen MSVC-Debug-Build mit `NOVACORE_ENABLE_JOLT=OFF` meldete die isolierte Auswahl des CharacterVirtual-Tests mit `--no-tests=error` erwartungsgemäß einen Fehler. Der native KCC-Test lief erfolgreich. In diesem Build war kein zusätzlicher authored-collision-Test registriert. |
| Jolt eingeschaltet | Im vorhandenen Archivbuild `recovery/tech-20261202/physics-build`, Release, Jolt ON, lief der isolierte Vergleich erneut erfolgreich. SHA-256 der ausgeführten EXE `1eef926b46e6843091f2f847ebe16f9c71bee063454933b39183217c9ffb45af`. Alle fünf Routen liefen. Der Bordstein überschritt die 35-mm-Schwelle auf Tick 24, Spitze 0,320 m. Z-Endpositionen 4,00000 m bzw. 3,86501 m. Die anderen vier Routen blieben unter 35 mm. Der Lauf bestätigt die Interpretation der historischen Fixture. |

## Unabhängiges Review des Replay-Fixes

Commit `46bac82186ac724b58c67c939a4f0b7c88a712cc` ändert die Phasendauer des Sandbox-Skripts und den Regressionstest. Der Aufrufer `runEngineSandbox` prüft die tatsächliche simulierte Dauer und übernimmt die Replay-Telemetrie. Jede ausgegebene Phase ist jetzt positiv und höchstens so lang wie das Restbudget. Die vorherige Eingabereihenfolge und die längeren Skripte bleiben erhalten. Es ergaben sich keine Review-Findings.

Der KCC-Test lief im Release-Kandidatenbuild erfolgreich. Die Prüfung über `novacore_engine_sandbox --scenario movement_replay --ticks … --no-preview` erfolgte mit 1, 12, 13, 32, 48, 52, 53, 54, 96, 720, 721 und 4.294.967.295. Alle gültigen Werte lieferten Exit 0 mit der erwarteten Dauer zwischen 1 und 720 Ticks. Bei 13 Ticks lief auch die Variante ohne Sprint. Die öffentliche CLI lehnt 0 mit Exit 2 ab. Der direkte C++-Aufruf mit 0 liefert vertragsgemäß einen Tick.
