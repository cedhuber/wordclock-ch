# Word Clock – Schwiizerdütsch

Fork of [johniak/word-clock](https://github.com/johniak/word-clock) that tells the time in Swiss German
("ES ESCH FÜF AB DRÜ") on the same 12 x 11 LED hardware.

![Faceplate preview](print/faceplate_ch_front.png)

## Schnellstart

1. **Strom anschliessen:** USB-C am Fuss (Netzteil mind. 2 A). Die Micro-USB-Buchse des NodeMCU ist nur zum
   Flashen da, Aufbau siehe [docs/nodemcu_lochplatine.md](docs/nodemcu_lochplatine.md).
2. **Erstes Einrichten:** Findet die Uhr kein bekanntes WLAN, öffnet sie nach ca. 20 s den Hotspot
   **`WORTUHR-SETUP`** (ohne Passwort). Die Minutenpunkte blinken dann blau.
3. Mit dem Handy verbinden. Die Setup-Seite öffnet sich meist von selbst, sonst **http://192.168.4.1** aufrufen.
4. Unter **WLAN** bis zu **3 Netzwerke** eintragen (z.B. Zuhause, Handy-Hotspot) und speichern.
   Die Uhr startet neu und nimmt jeweils das stärkste bekannte Netz. Leeres Passwortfeld = Passwort bleibt,
   leerer Name = Platz frei.
5. Danach ist die Uhr im selben WLAN unter **http://wortuhr.local** erreichbar
   (falls das nicht klappt: IP-Adresse im Router nachschauen).
6. Die Uhrzeit kommt automatisch aus dem Internet, Sommer-/Winterzeit inklusive.
   Ohne Internet: im Web-UI «Uhrzeit vom Handy übernehmen».
7. **Neues WLAN / Uhr weitergeben:** im Web-UI ganz unten «WLAN zurücksetzen». Alle 3 WLANs werden gelöscht,
   die Uhr startet neu im Hotspot `WORTUHR-SETUP` (weiter bei Schritt 3).

Im Web-UI einstellbar: Farbe (oder zufällig pro Wort), Helligkeit Tag/Nacht, Nachtzeiten, Minutenpunkte,
sanftes Überblenden, Anzeigemodus (Uhr, Effekte, Lauftext, Wortspiel) und die WLANs.

**What is different from the original**
- New letter grid and time logic: `esp/wordclock/src/SwissTime.h` (one place for grid, word positions and phrasing).
- Phrasing: FÜF / ZÄH / VIERTEL / ZWÄNZG AB, FÜF VOR HALBI, HALBI, FÜF AB HALBI, ZWÄNZG / VIERTEL / ZÄH / FÜF VOR.
  From :25 on, the next hour is shown (HALBI VIERI = 3:30).
- 4 minute dots in the bottom row for the minutes between the 5-minute steps.
- Web UI at http://wortuhr.local: colour (or random per word), brightness day/night, night hours, minute dots, soft fading, display mode (clock, effects, scrolling text, word play), up to 3 WiFi networks. Settings are kept in flash.
- First setup without WiFi in `config.h`: the clock opens the hotspot `WORTUHR-SETUP` with a captive portal (minute dots blink blue). Without internet the time can be taken from the phone.
- Time zone as POSIX string (default Switzerland), summer time switches automatically.
- Second PlatformIO environment `nodemcuv2` for an ESP8266 NodeMCU (LED data on RX (GPIO3) via I2S DMA, so WiFi cannot cause flicker; hourly GIF disabled for lack of RAM).
- Software current limit for the LEDs (`LED_MAX_MA`, default 1000 mA on the NodeMCU with its own LED supply line, 400 mA on the other boards). Frames that would need more are dimmed. The estimate assumes 20 mA per colour channel plus 1 mA idle per LED.
- Faceplate: `faceplate/build_faceplate.py` takes the original faceplate STL from MakerWorld, keeps frame, light grid and screw posts, and swaps the letters for the Swiss German grid in `SwissTime.h` (output: body + letter inlays as STL and 3MF). Ready-to-print files (faceplate with 12 screw posts, back plate with 12 holes, foot with NodeMCU compartment) are in `print/` (CC BY-NC-SA 4.0, derived from johniak's MakerWorld model).
- Only the ESP firmware is translated. The Raspberry Pi code is still the English original.

**Build**
1. Copy `esp/wordclock/src/config.h.example` to `config.h`. WiFi there is optional, it can also be set in the hotspot.
2. Open `esp/wordclock` in VS Code with PlatformIO and build/upload `esp32doit-devkit-v1` or `nodemcuv2`.
3. Test the time logic on a PC: `g++ -std=c++17 -Iesp/wordclock/src esp/wordclock/test/host/test_swiss_time.cpp && ./a.out`
   (same for `test_current_limit.cpp`)

---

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
