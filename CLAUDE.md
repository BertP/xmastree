# CLAUDE.md: xmastree

Arbeitsanweisungen fuer Claude Code in diesem Repo. Die fachliche Beschreibung steht in `SPEC.md`.

## Worum es geht
Weihnachtsbaum-Animation fuer ein vorhandenes 64x32 HUB75 LED-Display (Hardware aus dem Projekt
eely-hodi von Joerg Plenert). Eigenstaendige ESP32-Firmware, kein WLAN, keine Cloud.
Entwickler: Bert, Elektroingenieur, ehemaliger Product Owner. Kommunikation auf Deutsch, knapp, ohne
Floskeln, keine Gedankenstriche (Em Dashes) in Texten.

## Hardware (feststehend)
- Chip: ESP32-WROOM-32 (klassischer ESP32, Xtensa) auf einem D1-mini-formatigen Board, 4 MB Flash.
- Display: 64x32 RGB-LED-Matrix, HUB75, Scan 1/16 (`SM_PANELTYPE_HUB75_32ROW_MOD16SCAN`).
- Pinbelegung, handverdrahtet, laeuft bewiesen: siehe `components/eely-smart-matrix/MatrixHardware_ESP32_V0.h`
  (R1=0, G1=15, B1=4, R2=16, G2=27, B2=17, A=5, B=18, C=19, D=21, E=12, LAT=33, OE=25, CLK=22).
  Diese Pins NICHT aendern, ausser Bert verlangt es ausdruecklich.
- Ein ESP32-C6 ist NICHT im Display. Der C6 hat kein I2S-Parallel, der Treiber laeuft dort nicht.

## Aufbau des Repos
- `main/tree_anim.{h,cpp}`: Animation. Reines C++, KEINE ESP-IDF-Abhaengigkeit. Rendert in einen
  RGB888-Framebuffer im Hochformat (32*64*3). Muss auf dem PC kompilierbar bleiben.
- `main/fire_anim.{h,cpp}`: zweites Motiv Kaminfeuer im Querformat (64*32*3), ebenfalls ohne ESP-IDF. Motivwahl im Web.
- `main/main.cpp`: Display-Initialisierung und Ausgabeschleife (nur ESP-spezifischer Code).
- `main/wifi.cpp`, `web.cpp`, `serial_cmd.cpp`, `settings.cpp`, `web/index.html`: WLAN, Webinterface mit OTA, Serial-Befehle,
  NVS-Einstellungen, eingebettete Seite. Konzept in `docs/WEBINTERFACE.md`. Laufen auf Core 1, der Display-Treiber auf Core 0.
- `.env` (nicht im Repo, Vorlage `.env.example`): WLAN-Standardwerte und OTA_PIN, werden beim Bauen in `build/.../env_config.h` eingebaut.
- `partitions.csv`: zwei OTA-Slots (je 1920 KB) statt Factory-Slot.
- `components/eely-smart-matrix/`: Fremdcode (GPL, abgeleitet von SmartMatrix). Nur anfassen, wenn es
  nicht anders geht, und dann Aenderung in `docs/` notieren.
- `sim/`: PC-Simulator (`sim.cpp`) und GIF-Erzeugung (`make_gif.py`, braucht pillow).
- `docs/preview.gif`: Vorschau des aktuellen Stands.

## Befehle
- Simulator: `g++ -O1 -Wall -Wextra -o /tmp/sim sim/sim.cpp main/tree_anim.cpp && mkdir -p /tmp/frames && /tmp/sim /tmp/frames 330 && python3 sim/make_gif.py /tmp/frames docs/preview.gif`
- Simulator Kamin: `g++ -O1 -Wall -Wextra -o /tmp/sim_fire sim/sim_fire.cpp main/fire_anim.cpp && mkdir -p /tmp/fire && /tmp/sim_fire /tmp/fire 100 && python3 sim/make_gif.py /tmp/fire docs/preview_kamin.gif`
- ESP-IDF laden (Version 5.3 oder neuer, Pfad pruefen): `. ~/esp/esp-idf/export.sh`
- Bauen: `idf.py set-target esp32 && idf.py build`
- Flashen per USB: `idf.py -p /dev/ttyUSB0 flash`. Aus WSL2 nur mit usbipd-win. Sonst Binaries aus `build/` ueber den
  Web-Flasher unter Windows flashen (Adressen in `build/flash_args`: 0x1000 Bootloader, 0x8000 Partitionstabelle,
  0xf000 ota_data_initial.bin, 0x20000 xmastree.bin).
- Update per Browser (nach dem ersten USB-Flashen mit dieser Partitionstabelle): Webinterface, `build/xmastree.bin` hochladen, PIN aus der `.env`.

## Arbeitsregeln
1. Spec-getrieben: Jede Aenderung muss zu einer Anforderung in `SPEC.md` passen. Fehlt sie, erst die Spec
   erweitern und Bert fragen, dann implementieren.
2. Animation zuerst im Simulator pruefen (GIF ansehen), erst dann auf Hardware.
3. Nie flashen, ohne dass Bert es verlangt. Der Chip enthaelt evtl. noch die eely-hodi-Firmware.
4. Kein dynamischer Speicher in der Render-Schleife, keine Ausnahmen/RTTI (Projekt ist ohne gebaut).
5. Rendering deterministisch halten (feste Seed), damit Simulator und Geraet gleich aussehen.
6. Nach jeder Aenderung: Simulator-Build ohne Warnungen, und wenn ESP-IDF da ist, `idf.py build`.
7. Unsicherheiten benennen (sicher / wahrscheinlich / Vermutung). Keine Behauptung "laeuft auf dem Display",
   solange nicht auf der Hardware getestet.
8. Commits klein und mit sprechender Nachricht auf Deutsch.
9. `.env` nie lesen, ausgeben, einchecken oder in Logs, Chats und Doku zitieren. Nur `.env.example` ist Teil des Repos.

## Bekannte Stolpersteine
- `#define ESP32` muss vor `MatrixHardware_ESP32_V0.h` stehen.
- Der Treiber belegt I2S1 und eine Calc-Task, weitere schwere Tasks koennen Flackern erzeugen.
- WLAN und LWIP laufen per sdkconfig auf Core 1, damit der Display-Treiber (Calc-Task auf Core 0) nicht gestoert wird.
  Flackert das Bild mit WLAN, zuerst das pruefen. Netzteil: 5 V / 2 A.
- Neue Partitionstabelle (OTA) wird nur per USB uebernommen, nicht per OTA.
- LED-Matrizen wirken heller und weniger gesaettigt als der Simulator, Helligkeit (`BRIGHTNESS`) am Geraet einstellen.
