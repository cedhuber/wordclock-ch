# Word Clock – Schwiizerdütsch

Eine Wortuhr auf Schweizerdeutsch («ES ESCH FÜF AB DRÜ») mit 12 × 11 LEDs. Fork von
[johniak/word-clock](https://github.com/johniak/word-clock) mit eigener Frontplatte, neuer Firmware und Web-Oberfläche.

![Frontplatte](print/faceplate_ch_front.png)

## Nachbauen

1. **Drucken:** Frontplatte, Rückwand, Fuss und Bodenplatte, siehe [print/README.md](print/README.md).
2. **LED-Matrix:** Streifen schneiden, aufkleben und verlöten, siehe [docs/device_build.md](docs/device_build.md) (englisch, Original).
3. **Firmware** auf einen NodeMCU Amica v2 (ESP8266) laden, siehe [Firmware](#firmware).
4. **Elektronik** im Fuss: NodeMCU, Lochplatine und USB-C-Modul, siehe [docs/nodemcu_lochplatine.md](docs/nodemcu_lochplatine.md).

## Bedienung

1. **Strom anschliessen:** USB-C am Fuss, Netzteil 5 V mit mindestens 2 A.
2. **Erstes Einrichten:** Findet die Uhr kein bekanntes WLAN, öffnet sie nach etwa 20 s den Hotspot
   **`WORTUHR-SETUP`** (ohne Passwort). Die Minutenpunkte blinken dann blau.
3. Mit dem Handy verbinden. Die Setup-Seite öffnet sich meist von selbst, sonst **http://192.168.4.1** aufrufen.
4. Unter **WLAN** bis zu **3 Netzwerke** eintragen und speichern. Die Uhr startet neu und nimmt jeweils das stärkste
   bekannte Netz. Leeres Passwortfeld = Passwort bleibt, leerer Name = Platz frei.
5. Danach ist die Uhr im selben WLAN unter **http://wortuhr.local** erreichbar
   (falls das nicht klappt: IP-Adresse im Router nachschauen).
6. Die Uhrzeit kommt automatisch aus dem Internet, Sommer- und Winterzeit inklusive.
   Ohne Internet: in der Web-Oberfläche «Uhrzeit vom Handy übernehmen».
7. **Neues WLAN oder Uhr weitergeben:** in der Web-Oberfläche ganz unten «WLAN zurücksetzen». Alle 3 WLANs werden gelöscht,
   die Uhr startet neu im Hotspot `WORTUHR-SETUP` (weiter bei Schritt 3).

In der Web-Oberfläche einstellbar: Farbe (oder zufällig pro Wort), Helligkeit für Tag und Nacht, Nachtzeiten, Minutenpunkte,
sanftes Überblenden, Anzeigemodus (Uhr, Effekte, Lauftext, Wortspiel) und die WLANs.

## Unterschiede zum Original

- **Buchstabenraster und Zeitlogik** auf Schweizerdeutsch, alles an einem Ort in `esp/wordclock/src/SwissTime.h`:
  FÜF / ZÄH / VIERTEL / ZWÄNZG AB, FÜF VOR HALBI, HALBI, FÜF AB HALBI, ZWÄNZG / VIERTEL / ZÄH / FÜF VOR.
  Ab Minute 25 wird die nächste Stunde genannt (HALBI VIERI = 3:30).
- **4 Minutenpunkte** in der untersten Reihe für die Minuten zwischen den 5-Minuten-Schritten.
- **Web-Oberfläche und Setup-Hotspot**, die Einstellungen bleiben im Flash gespeichert.
- **NodeMCU (ESP8266):** LED-Daten an RX (GPIO3) über I2S-DMA, damit das WLAN kein Flackern verursacht.
  Das stündliche GIF ist dort aus, weil der Arbeitsspeicher nicht reicht.
- **Strombegrenzung für die LEDs** (`LED_MAX_MA`): 1000 mA auf dem NodeMCU mit eigener LED-Speisung, 400 mA auf anderen Boards.
  Bilder, die mehr brauchen, werden gedimmt. Gerechnet wird mit 20 mA pro Farbkanal und 1 mA Ruhestrom pro LED.
- **Druckteile:** Frontplatte und Rückwand mit 12 Schraubpunkten, Fuss mit Platz für die Elektronik.
- Übersetzt ist nur die ESP-Firmware. Der Raspberry-Pi-Code ist das englische Original.

## Firmware

1. `esp/wordclock/src/config.h.example` nach `config.h` kopieren. Das WLAN kann leer bleiben und später im Hotspot eingetragen werden.
2. `esp/wordclock` in VS Code mit PlatformIO öffnen und die Umgebung `nodemcuv2` bauen und hochladen,
   oder im Terminal: `pio run -e nodemcuv2 -t upload`.
   Die Umgebung `esp32doit-devkit-v1` baut mit der aktuellen ESP32-Plattform (Arduino Core 3 und neuer) zurzeit nicht,
   weil der Klassenname `NetworkManager` dort schon vergeben ist.
3. Zeitlogik und Strombegrenzung lassen sich am PC testen:
   `g++ -std=c++17 -Iesp/wordclock/src esp/wordclock/test/host/test_swiss_time.cpp && ./a.out`
   (ebenso `test_current_limit.cpp`).

In `tools/` liegen zwei eigenständige Testprogramme: `ledtest` prüft den LED-Streifen vor dem Zuschneiden, `matrixdemo` zeigt
Animationen auf der fertigen Matrix. Beide erwarten die Datenleitung am NodeMCU an **D4**, nicht an RX.

## Lizenz der Druckdateien

CC BY-NC-SA 4.0, abgeleitet vom MakerWorld-Modell von johniak, siehe [print/LICENSE.md](print/LICENSE.md).

---

*Ab hier folgt die README des Originalprojekts.*

# Word Clock Project
## Overview
The Word Clock project features two main platforms: ESP32 and Raspberry Pi. This project allows you to display the time in a creative word format and includes functionalities for handling GIF animations.


You can find printing models on https://makerworld.com/en/models/686196#profileId-614840


## [Device Build Instructions here ](docs/device_build.md)

![Word Clock demo](wordclock.jpg)
## Directory Structure
```
word-clock-main/
├── .gitignore
├── README.md
├── esp/
│   └── wordclock/
└── raspberry-pi/
    ├── heart_art_small.gif
    ├── install.sh
    ├── requirements.txt
    ├── src/
    │   └── wordclock/
    │       ├── __init__.py
    │       ├── clock_display_hal.py
    │       ├── gif.py
    │       ├── main.py
    │       └── word_clock.py
    └── sync.sh
```

## Setup Instructions

### Raspberry Pi

Docs for Raspberry Pi installation can be found [here](docs/installation_raspberry.md)

### ESP32

Docs for ESP32 installation can be found [here](docs/installation_esp32.md)

## Development

The `sync.sh` script is included to help synchronize files between a source directory and a target directory in real-time. This ensures that any changes made in the source directory are reflected in the target directory.

### How to Use Sync Script

1. **Run the Sync Script**
   To synchronize the files, execute the following command in the terminal:
   ```bash
   chmod +x sync.sh
   ./sync.sh /path/to/source /path/to/target
   ```
   Replace `/path/to/source` and `/path/to/target` with the actual paths you want to synchronize.

2. **Automatic Sync**
   You can run this script in the background or set it up as a service to keep your directories synchronized without needing to run the script manually each time.

## Development Guidelines

- **Code Structure**: Follow the existing file organization within the `src/wordclock` directory. This helps maintain clarity in functionality.

- **Comments**: Keep comments to the most important parts of the code, as specified in your development preferences.

- **Contributing**: For any contributions or issues, please raise a pull request or create an issue in the GitHub repository.

## Notes

- Ensure that your Raspberry Pi has a stable internet connection for the initial setup and for the synchronization process.
- For the ESP32, make sure you have the correct board selected in PlatformIO.

Legal:
The provided project, including all instructions and materials, is shared for informational purposes only and is offered without any express or implied warranties. I disclaim all liability for any damages, losses, or injuries that may occur as a result of using, modifying, or following the instructions in this project. The project is shared 'as is,' and I make no guarantees regarding its functionality or suitability for any particular purpose. Use this project at your own risk, and be aware that results may vary based on individual implementation.
