# SPEC.md: xmastree

Status: Entwurf v0.1, Stand 2026-12-11. Version 1 liegt als lauffaehiger Prototyp im Repo (nur am PC geprueft).

## 1. Ziel
Ein vorhandenes 64x32 HUB75 Display (eely-hodi Hardware) soll waehrend der Weihnachtszeit einen
symbolischen Tannenbaum im Hochformat zeigen, in dem Kugeln, Kerzen und Sternchen aufleuchten, glitzern und blitzen.

## 2. Nicht-Ziele
- Kein WLAN, kein Webinterface, keine Uhrzeit, keine Tibber/Shelly-Anbindung (v1).
- Kein eigener Display-Treiber: der vorhandene Treiber `eely-smart-matrix` wird verwendet.
- Keine Unterstuetzung anderer Chips als klassischer ESP32.

## 3. Hardware (Rahmenbedingung)
ESP32-WROOM-32, 4 MB Flash, kein PSRAM. 64x32 HUB75, 1/16 Scan, Pinbelegung siehe CLAUDE.md. Stromversorgung per USB.

## 4. Funktionale Anforderungen
| ID | Anforderung | Prioritaet |
|----|-------------|-----------|
| F1 | Nach dem Einschalten startet die Animation ohne Eingriff (Boot bis erstes Bild unter 3 s). | Muss |
| F2 | Zu sehen ist ein gruener, dreistufiger Tannenbaum mit braunem Stamm, mittig im Display, im Hochformat (32 breit, 64 hoch). | Muss |
| F3 | Auf der Baumspitze sitzt ein goldener Stern, der langsam pulsiert und gelegentlich weiss aufblitzt. | Muss |
| F4 | Im Baum sind mindestens 15 Lichter verteilt. Mindestabstand ca. 3 Pixel, Verteilung reproduzierbar. | Muss |
| F5 | Lichtart Kugel: 2x2 Pixel, weiches Pulsieren der Helligkeit, Farben rot, gold, blau, magenta, weiss. | Muss |
| F6 | Lichtart Kerze: cremefarbener Koerper, 1 Pixel Flamme mit zufaelligem Flackern (gelb/orange). | Muss |
| F7 | Lichtart Sternchen: kurzes Aufblitzen (ca. 8 Frames) mit Kreuzform, danach zufaellige Pause (ca. 1 bis 5 s). | Muss |
| F8 | Animation laeuft mit ca. 25 Bildern pro Sekunde ohne sichtbares Ruckeln und Flackern des Displays. | Muss |
| F9 | Schneefall im Hintergrund, Flocken verschwinden hinter dem Baum. Alle Flocken fallen gleich schnell und ueberholen sich nicht. Die Staerke (Zahl der Flocken, 6 bis 32) wechselt langsam zyklisch, Periode ca. 8 min. | Soll |
| F10 | Helligkeit ist als Konstante `BRIGHTNESS` zentral einstellbar. | Muss |
| F11 | Die Animation ist ohne Hardware per PC-Simulator als GIF pruefbar. | Muss |
| F12 | Taster oder Serial-Befehl zum Wechsel der Helligkeit oder des Modus. | Kann |
| F13 | Nachtmodus (dunkler) zeitgesteuert. Braucht WLAN/NTP, daher nur nach Freigabe. | Kann |
| F14 | Aufstellrichtung im Hochformat (Kabel unten oder oben) ist als Konstante `CABLE_BOTTOM` einstellbar. | Muss |
| F15 | Schneedecke am Boden: waechst bei starkem Schneefall nach und nach unregelmaessig bis knapp ueber den Stamm (max. 11 Pixel) mit weicher, huegeliger Oberflaeche ohne Zacken, schmilzt bei schwachem Schneefall wieder. | Soll |
| F16 | Schnee auf den Zweigraendern: waechst bei starkem Schneefall bis hoechstens etwa zur Haelfte der Randpixel (Baum bleibt gruen erkennbar), schmilzt bei schwachem Schneefall wieder. | Soll |
| F17 | Eine Sternschnuppe rauscht in zufaelligen Abstaenden (ca. 4 bis 12 s) im oberen Drittel leicht ansteigend durchs Bild, die Richtung wechselt jedes Mal (links nach rechts, dann rechts nach links), mit auslaufendem Schweif. Sie zieht hinter dem Baum durch. | Soll |
| F18 | Santa Claus mit Schlitten und einem Rentier mit leuchtend roter, pulsierender Nase (ca. 21 x 8 Pixel) fliegt regelmaessig (ca. alle 25 bis 35 s) im Vordergrund, also vor dem Baum, in ca. 5 s mit mittlerer Steigung (ca. 35 Grad) von unten seitlich durchs Bild, der Schlitten ca. 20 Grad in Flugrichtung geneigt. Hinter dem Schlitten funkelt eine Spur aus kurz leuchtenden Funken. Er verschwindet in der oberen Ecke, die Seite wechselt jedes Mal. | Soll |

## 5. Nicht-funktionale Anforderungen
- N1: Animationslogik ohne ESP-IDF-Abhaengigkeit, auf dem PC kompilierbar (`g++`).
- N2: Kein Heap-Zugriff in der Render-Schleife.
- N3: Bau mit ESP-IDF 5.3 oder neuer, Target `esp32`, 4 MB Flash.
- N4: Deterministische Ausgabe (feste Zufalls-Seed), damit Simulator und Geraet uebereinstimmen.
- N5: Fremdcode (`components/eely-smart-matrix`, GPL) bleibt unveraendert, Lizenzhinweis bleibt erhalten.

## 6. Abnahmekriterien
1. `g++`-Build des Simulators ohne Warnungen, GIF zeigt Baum, Stern, mindestens 15 Lichter aller drei Arten.
2. `idf.py build` laeuft fehlerfrei durch.
3. Auf dem Display: Baum erkennbar, keine Geisterbilder oder Zeilenflackern, Animation fluessig, Lichter unterscheidbar.
4. Dauerlauf mindestens 1 Stunde ohne Absturz oder Neustart.

## 7. Meilensteine
- M1 (erledigt am PC): Prototyp der Animation und Simulator.
- M2: Bau in WSL, Flashen, erster Test auf dem Display.
- M3: Feintuning vor Ort (Helligkeit, Farben, Tempo, Dichte der Lichter).
- M4: Optionale Erweiterungen (F12, evtl. weitere Motive).

## 8. Offene Punkte
- Welche ESP-IDF-Version ist in WSL installiert, wie kommt der Chip zum Flashen (usbipd oder Web-Flasher)?
- Soll der alte eely-hodi-Stand vor dem Flashen gesichert werden?
- Gewuenschte Farbstimmung: eher dezent oder lebhaft?

## 9. Webinterface (freigegeben am 2026-12-12: Stufe 1 mit OTA und .env, Stufe 2 folgt)
Konzept: `docs/WEBINTERFACE.md`. Mit der Freigabe entfaellt in Abschnitt 2 "Kein WLAN, kein Webinterface" fuer diese Funktionen. Anbindung nur ans lokale Heimnetz, keine Cloud.

| ID | Anforderung | Prioritaet |
|----|-------------|-----------|
| W1 | Das Geraet verbindet sich im Hintergrund mit dem WLAN. Die Animation startet unabhaengig davon (F1 bleibt erfuellt) und laeuft ohne WLAN weiter. | Muss |
| W2 | Eine Weboberflaeche (eine eingebettete HTML-Seite, keine externen Bibliotheken) unter `http://xmastree` (DHCP-Hostname, sonst die IP aus dem Serial-Log oder vom Router) zeigt Status und erlaubt das Einstellen der Parameter aus `docs/WEBINTERFACE.md`. Aenderungen wirken sofort. | Muss |
| W3 | WLAN-Zugangsdaten stehen nicht im Repo. Standardwerte kommen beim Bauen aus einer `.env` (nicht eingecheckt, Vorlage `.env.example`), ein Serial-Befehl `wifi <ssid> <pass>` ueberschreibt sie im NVS-Speicher. Ohne beides startet die Animation ohne WLAN. | Muss |
| W4 | Parameter bleiben ueber einen Neustart erhalten (NVS). Button "Werkseinstellungen". | Soll |
| W5 | Buttons "Santa jetzt", "Sternschnuppe jetzt", "Schnee zuruecksetzen". | Soll |
| W6 | Webserver und WLAN stoeren die Animation nicht (kein Flackern, F8 bleibt erfuellt). | Muss |
| W7 | Firmware-Update ueber die Weboberflaeche (OTA, zwei App-Slots, Rollback bei Fehlstart). Nur mit gesetzter `OTA_PIN` aus der `.env`, sonst gesperrt. Erfordert einmalig neue Partitionstabelle per USB. | Soll |
| W8 | Nachtmodus per Uhrzeit (NTP), ersetzt F13. | Kann |
| W9 | Zugriffsschutz fuer alle aendernden Aufrufe durch PIN (Stufe 2). | Kann |

## 10. Motiv Kaminfeuer (freigegeben am 2026-12-16)
Aufstellort: im kalten, nicht genutzten Kaminofen. Elektronik und Netzteil duerfen nie in einem beheizten oder
noch warmen Ofen stehen.

| ID | Anforderung | Prioritaet |
|----|-------------|-----------|
| K1 | Zweites Motiv im Querformat (64 breit, 32 hoch): ein zusammenhaengendes, mittig zentriertes Feuer mit zuengelnden Flammen, zu den Seiten niedriger auslaufend, volle Breite nutzbar, ohne Holz, von dunkelrot ueber orange bis gelb. | Muss |
| K2 | Gelegentlich aufsteigende Funken. | Soll |
| K3 | Reines C++ ohne ESP-IDF, ohne Heap, feste Seed, per Simulator als GIF pruefbar (wie N1, N2, N4). | Muss |
| K4 | Motiv (Baum oder Kamin) im Webinterface waehlbar, bleibt nach Neustart erhalten. Aufstellrichtung um 180 Grad drehbar. | Muss |
