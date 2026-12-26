# Nemisis Launcher und Serververwaltung

Die beiden CLion-Profile verwenden die jeweils gebauten Programme neben `nemisis_desktop.exe`. Die Starter unter `Launch/` bevorzugen den vorhandenen Entwicklungsbuild in `build/playtest-vulkan`. Die Startmenüeinträge der separaten Installation verwenden die im Launcher ausgewählte Spielversion. Der Entwicklungsstart ändert diese Auswahl nicht.

Start unter Windows: `Launch/Nemisis Launcher.cmd`. Python 3.10 oder neuer wird benötigt; der bestehende Local-Match-Starter stellt den auf Version 45.8.2 festgelegten Electron-Laufzeitstand beim ersten Gebrauch mit SHA-256-Prüfung bereit. Keine zusätzlichen npm-Pakete werden für den Launcher installiert. Die Kontoansicht ist eine lokale Vorlage ohne Konto oder Datenübertragung.

Beim ersten Start unter **Installation & Updates** entweder den vorhandenen Ordner mit `nemisis_game.exe` auswählen oder einen Installationsort und anschließend **Nach Updates suchen** wählen. Die Suche fragt das neueste stabile GitHub-Release von YoungJibbit95/Nemisis und das Paket `Nemisis-Windows-x64.zip` ab. Fehlt ein Release oder das Paket, wird dies angezeigt. Der Launcher überträgt keine privaten Zugangsdaten. Das Paket wird vor Aktivierung anhand des veröffentlichten SHA-256 überprüft; bei vorhandener früherer Version ist Wiederherstellen verfügbar. Vor Update und Wiederherstellung Spiel und Server beenden. Installierte Versionen können offline gestartet werden. Ein entpacktes Release mit `assets/` und `configs/` nutzt seinen eigenen Arbeitsordner; Entwicklungs-Builds starten im Repository.

Auf der Startseite startet **Spiel starten** das Spiel. Unter **Serverliste** eine IPv4-Adresse mit Port und optionalem Namen eintragen; **Beitreten** startet das Spiel mit genau `--join=IPv4:Port`. Die Liste wird lokal gespeichert. Unter „Hintergrund“ stehen Hangar, Nysa-3 und Aurelia zur Auswahl. Die Wahl ändert keine Spiel- oder Servereinstellungen. Die Launcher-Grafiken sind verlustfreie Laufzeitformate der Projektdateien `assets/ui/orbital_hangar.tga` und `assets/ui/field_operator.tga`.

`Launch/LocalMatch.cmd` öffnet die Serververwaltung. Karte, Modus, Spieler pro Team, Botanzahl, Schwierigkeit, Punktelimit, Zeit und Port wählen. Die Team- und Botgrenzen folgen der Karte. Standardmäßig ist `127.0.0.1` gewählt und nur lokal erreichbar. Für Spieler im eigenen Netzwerk explizit eine angezeigte IPv4-Schnittstelle wählen; die App öffnet keine Firewall und veröffentlicht nichts automatisch. Nach `MATCH_LISTEN` zeigt das Adressfeld die gewählte IP und den tatsächlichen Port; **Adresse kopieren** und **Beitreten** verwenden. Der verwaltete Prozess endet beim Schließen der Verwaltung. Ein Spielstart prüft den vollständigen Beitritt erst im Spiel; die Anzeige allein beweist keine Erreichbarkeit zwischen Rechnern. Die frühere Local-Match-App mit Kartenbrowser und lokalen Anzeigen bleibt über **Klassisches Local Match** erreichbar; ihre eigenen Server laufen wie bisher weiter.

Die bisherigen CLI-Aktionen bleiben erhalten. Zusätzlich akzeptieren Python und PowerShell `--bot-difficulty easy|normal|hard` bzw. `-BotDifficulty easy|normal|hard`; ohne Angabe bleibt das bisherige Verhalten erhalten. Beispiele:

```powershell
.\tools\LocalMatch.ps1 -Action Start -Map nysa -Mode tdm -Team 2 -Bots 3 -BotDifficulty hard
.\tools\LocalMatch.ps1 -Action List
.\tools\LocalMatch.ps1 -Action Stop -Port 27015
```

Das Netzpaket, die Schwierigkeit und der entfernte Beitritt benötigen entsprechende aktuelle Spiel- und Server-Builds. Der Launcher installiert keine Netzwerktreiber und ändert weder Firewall noch Router. Bei Rechnern außerhalb desselben Netzes hängt die Erreichbarkeit von der vorhandenen Netzwerkumgebung ab.
