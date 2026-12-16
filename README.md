# xmastree

Weihnachtsbaum mit funkelnden Kugeln, flackernden Kerzen und blitzenden Sternchen fuer die
eely-HoDi-Hardware (ESP32, 64x32 HUB75). Der Treiber `components/eely-smart-matrix` stammt aus
https://github.com/JPlenert/eely-smart-matrix (siehe dortige Lizenz). Die Pinbelegung steht in
`components/eely-smart-matrix/MatrixHardware_ESP32_V0.h` und ist identisch zum Originalprojekt.

## Animation am PC ansehen (ohne Hardware)
    g++ -O1 -o /tmp/sim sim/sim.cpp main/tree_anim.cpp
    mkdir -p /tmp/frames && /tmp/sim /tmp/frames 200
    python3 sim/make_gif.py /tmp/frames tree.gif      # braucht pillow

## Bauen und flashen (ESP-IDF 5.3, wie das Originalprojekt)
    . ~/esp/esp-idf/export.sh
    idf.py set-target esp32
    idf.py build
    idf.py -p /dev/ttyUSB0 flash          # aus WSL2 nur mit usbipd-win, sonst .bin ueber den Web-Flasher

Wichtig: Beim USB-Flashen liegt alles in `build/flash_args` (Bootloader 0x1000, Partitionstabelle 0x8000,
ota_data_initial.bin 0xf000, App 0x20000). Das Originalprojekt liegt danach nicht mehr auf dem Chip.

## Motive
Weihnachtsbaum (Hochformat) oder Kaminfeuer (Querformat), Auswahl auf der Webseite, bleibt nach dem Neustart erhalten.
Das Kaminfeuer nur in einen kalten, nicht genutzten Ofen stellen.

## WLAN und Webinterface
1. Die `.env` (beim ersten Build leer angelegt) mit den Werten aus `.env.example` fuellen, mindestens `WIFI_PASS` und `OTA_PIN`.
   Werte stehen woertlich da, ohne Escape-Zeichen, Anfuehrungszeichen aussen sind optional. Die Datei wird nie eingecheckt.
2. Bauen und einmal per USB flashen. Danach `http://xmastree` oder die IP aus dem Serial-Log (115200 Baud) aufrufen.
3. Weitere Updates: Webseite, `build/xmastree.bin` hochladen, PIN eingeben.
4. WLAN ohne Neubau aendern: Serial-Befehl `wifi <ssid> <passwort>`, `wifi clear`, `status`, `reboot`.
# xmastree
