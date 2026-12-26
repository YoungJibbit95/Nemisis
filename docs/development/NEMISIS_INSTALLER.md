# Nemisis unter Windows installieren und aktualisieren

1. Im Launcher **Installation & Updates** öffnen. Bei der ersten Einrichtung erscheint die Seite direkt.
2. **Ordner wählen** öffnet die Laufwerks- und Ordnerauswahl. Bei `D:\Spiele` verwaltet der Launcher ausschließlich `D:\Spiele\Nemisis`. Für eine vorhandene verwaltete Installation erneut den übergeordneten Ordner auswählen. Ein fremder Unterordner namens `Nemisis` bleibt unberührt.
3. **Nach Updates suchen** fragt das neueste stabile öffentliche GitHub-Release von `YoungJibbit95/Nemisis` ab. Erst der anschließende Installationsklick lädt das Spiel. Ein neuer Commit auf GitHub genügt dafür nicht. Ohne veröffentlichtes Release steht kein Download bereit.
4. Spiel und Server vor einem Update beenden, damit die letzten Einstellungen gespeichert sind. Bei der Installation brauchen ZIP, entpackte Fassung und bisherige Versionen gleichzeitig Platz. Der Launcher zeigt Download, Prüfung, Entpacken und Aktivierung an.
5. Zurück auf der Startseite lässt sich das installierte Spiel auch offline starten. Für eine vorhandene lokale Spielkopie oder einen Entwicklungsbuild stattdessen **Vorhandenes Spiel wählen** nutzen. Diese Dateien werden vom Installer nicht aktualisiert.

## Falls ein Update fehlschlägt

Die bis dahin aktive Version bleibt bei einem Download-, Prüf- oder Entpackfehler erhalten. Bei einem beschädigten Programm oder einer fehlenden Laufzeit-DLL sucht der Launcher beim nächsten Start nach der vorherigen intakten Fassung. **Vorherige Version wiederherstellen** wechselt offline zwischen den beiden letzten intakten Installationen. Das funktioniert ab dem ersten erfolgreichen Update.

Jede Version hat ihren eigenen Ordner `Nemisis/build-…`. Ein Update übernimmt `configs/user/nemisis_user.json` aus der aktiven Installation. Die Wiederherstellung verwendet die Einstellungen der gewählten Fassung. Alte Ordner und individuelle Dateien bleiben erhalten. Bei Platzmangel einen anderen Installationsort wählen. Der Launcher löscht alte Versionen nicht automatisch.

## Veröffentlichungsvertrag

- Für Windows x64 wird genau ein hochgeladenes Asset namens `Nemisis-Windows-x64.zip` erwartet. GitHub muss die Größe in Bytes und `asset.digest` als SHA-256 liefern. Der Launcher vergleicht beide vor dem Entpacken. Es gibt keine Token-Eingabe und keine alternative Downloadquelle.
- Im ZIP liegen `nemisis_game.exe`, `nemisis_match_server.exe`, Laufzeit-DLLs, `assets/`, `configs/` und weitere benötigte Laufzeitordner direkt auf der obersten Ebene. Keine Benutzerdateien unter `configs/user/`, symbolischen Links oder absoluten Pfade einpacken. ZIP mit Store oder Deflate verwenden. Grenzen sind 2 GiB Download, 12 GiB entpackt und 100.000 Einträge.
- Für eindeutige Updates fortlaufende numerische Tags wie `v1.9.0` und `v1.10.0` verwenden. Bei benannten Builds entscheidet das Veröffentlichungsdatum. Derselbe Tag oder identische ZIP-Inhalte werden nicht als Update angeboten. Ein geändertes Paket braucht einen neuen Tag.
- Der Installationshelfer verwendet den Python-Interpreter des Launchers ab 3.10, ohne zusätzliche Pakete. Das Arbeitsverzeichnis des installierten Spiels und Servers ist der jeweilige Runtime-Ordner. Die Offline-Prüfung mit Node.js ab 20 läuft im Projektordner über `node --test tests/nemisis_installer_test.cjs`. Sie nutzt lokale ZIP-Dateien und ersetzt sämtliche Netzwerkaufrufe.
