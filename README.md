# Useless Button

<img src="logo.png" width="100" alt="Türkiser Button mit Mauszeiger">

Ein Knopf, der nur klickt. Du findest ihn **oben rechts im Hauptmenü** von Geometry Dash. In Levels gibt es keinen zusätzlichen Knopf. Dort klickt auf Wunsch die Sprungtaste von Spieler 1. Die Mod verändert die Spielsteuerung nicht.

## Installation unter Windows

Gebaut für **Geometry Dash 2.2091 (64 Bit)** und **[Geode 6.1.0](https://github.com/geode-sdk/geode/releases/tag/v6.1.0)**. Die installierte Geode-Version steht im Geode-Menü. Prüfe vor einem Update, welche Geode-Version zu deiner Spielversion passt.

1. Beende Geometry Dash.
2. Öffne in Steam die Bibliothek. Klicke mit rechts auf **Geometry Dash → Verwalten → Lokale Dateien durchsuchen**.
3. Öffne dort den Ordner **geode → mods** und kopiere **`lukashaas28.uselessbutton.geode`** hinein. Lass diese Datei gepackt. Wenn du ein ZIP von GitHub Actions hast, entpacke nur das äußere ZIP.
4. Starte das Spiel und klicke oben rechts auf den türkisen Button.

Zum Entfernen schließt du das Spiel und nimmst die Datei wieder aus dem Ordner. Der Mod-Code wurde mit KI erstellt. Die Mod ist für die lokale Nutzung gedacht und in dieser Form nicht für den Geode-Index zugelassen.

## Einstellungen

Gehe im Geode-Menü zu den installierten Mods, öffne **Useless Button** und klicke auf das Zahnrad. Übernimm deine Änderungen.

| Option | Wirkung |
| --- | --- |
| Klick beim Springen | Ist anfangs eingeschaltet. Schalte es aus, wenn nur der Knopf im Hauptmenü klicken soll. |
| Klang | Klick ist ein kurzer mechanischer Tastendruck, Tock klingt tiefer und Pop etwas heller. |
| Lautstärke und Tonhöhe | Die Lautstärke hängt zusätzlich vom SFX-Regler im Spiel ab. 100 % Tonhöhe ist die Originalgeschwindigkeit. |
| Eigener Sound | Wähle eine lokale WAV-, OGG- oder MP3-Datei mit maximal 2 MiB und 3 Sekunden Länge. |
| Position und Größe | Oben rechts, links oder rechts. Die Größe lässt sich von 26 bis 46 einstellen. |
| Form und Buttonfarbe | Kreis, Kachel oder Sechseck mit frei wählbarer Farbe. |
| Eigenes PNG | Ersetzt Form und Farbe. Das Seitenverhältnis bleibt erhalten. Maximal 1024 × 1024 Pixel und 5 MiB. |

Die Dateien bleiben auf deinem PC. Lass sie am gewählten Ort liegen. Über den Zurücksetzen-Pfeil am jeweiligen Dateifeld wechselst du wieder zur Vorgabe. Bei nicht lesbaren Dateien verwendet die Mod die entsprechenden mitgelieferten Ressourcen. Die Grafiken und kurzen Sounds wurden für diese Mod erstellt.

## Prüfen im Spiel

- Klicke mehrmals im Hauptmenü. Jeder Klick soll genau einmal zu hören sein.
- Öffne ein Level. Der Button soll verschwinden. Halte die Sprungtaste und lass sie los. Nur das Drücken soll klicken. Teste auch einen Neustart und eine Pause.
- Prüfe im Zwei-Spieler-Modus, dass die zweite Sprungtaste stumm bleibt. Auch Links und Rechts im Plattformmodus sollen keinen Ton auslösen.
- Schalte den Sprung-Klick aus. Der Menüknopf soll weiter funktionieren. Teste dann ein eigenes PNG und einen eigenen kurzen Sound.

## Erneut bauen

Auf GitHub kannst du unter **Actions → Useless Button (Windows) → Run workflow** einen Build starten. Das ZIP unter **Artifacts** enthält die Mod. Der Workflow ist manuell und veröffentlicht nichts im Geode-Index.

Für einen lokalen Windows-Build brauchst du das Geode-SDK 6.1.0 mit den Windows-Binärdateien, Geode CLI ab 4.0.1, CMake ab 3.25, Ninja, Clang ab 19 und die MSVC-Entwicklungsumgebung mit Windows SDK. Setze `GEODE_SDK` auf das SDK-Verzeichnis. Im Developer-Terminal im Projektordner:

```sh
cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_SCAN_FOR_MODULES=OFF -DGEODE_DONT_INSTALL_MODS=ON
cmake --build build
clang++ -std=c++23 tests/click.cpp -o build/click-test.exe
./build/click-test.exe
python tests/check_package.py build/lukashaas28.uselessbutton.geode
```
