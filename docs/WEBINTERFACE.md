# Konzept: Webinterface fuer xmastree

Status: Stufe 1 mit OTA und .env ist gebaut (Build fehlerfrei), aber noch nicht auf der Hardware getestet. Gehoert zu
SPEC.md Abschnitt 9 (W1 bis W9). Abweichungen vom urspruenglichen Entwurf: kein mDNS (das Modul ist eine externe
Komponente und braucht beim Bauen Internet), stattdessen DHCP-Hostname `xmastree` und IP im Serial-Log. Der PIN
schuetzt in Stufe 1 nur Firmware-Update und Neustart. Stufe 2 (alle Parameter, `TreeParams`) und W8 sind offen. Aussagen sind mit
[Sicher], [Wahrscheinlich] oder [Vermutung] gekennzeichnet. Nichts davon ist auf der Hardware getestet.

## 1. Idee
Das Display verbindet sich mit dem Heimnetz und stellt eine kleine Seite bereit.
Dort stellt man Parameter ein, die sonst Konstanten im Code sind. Die Animation laeuft immer weiter,
auch ohne WLAN. Keine Cloud, kein Account, nur lokales Netz.

## 2. Bedienung (Skizze)
```
 xmastree                                  WLAN: dein-netz, -58 dBm
 -------------------------------------------------------------------
 Helligkeit        [=======o-----]  60
 Schneefall        (o) automatisch  ( ) manuell  [=====o------] 18 Flocken
 Schneedecke       [ ] Schnee zeigen      [ Zuruecksetzen ]
 Santa             alle [ 30 ] s   [ Santa jetzt ]
 Sternschnuppe     alle [  8 ] s   [ Sternschnuppe jetzt ]
 Lichter           Anzahl [ 24 ]   Stimmung ( ) dezent (o) lebhaft
 Tempo             [=====o------]  25 fps
 Aufstellung       (o) Kabel unten  ( ) Kabel oben
 -------------------------------------------------------------------
 [ Speichern ]   [ Werkseinstellungen ]            Version, Laufzeit
```
Eine einzige HTML-Seite mit etwas JavaScript, ohne externe Bibliotheken (laeuft ohne Internet).
Aenderungen gelten sofort (Regler senden beim Loslassen), "Speichern" schreibt sie in den Flash.

## 3. Parameter
| Parameter | Bereich | Default | Heute |
|---|---|---|---|
| Helligkeit | 5 bis 255 | 60 | `BRIGHTNESS` in main.cpp |
| Schneefall auto/manuell | auto, 0 bis 32 Flocken | auto | `SnowTarget()` |
| Schneedecke an/aus | an, aus | an | `GROUND_LIMIT` |
| Santa Abstand | 10 bis 300 s, 0 = aus | 30 s | `_santaTimer` |
| Sternschnuppe Abstand | 3 bis 120 s, 0 = aus | 8 s | `_meteorTimer` |
| Lichter Anzahl | 10 bis 36 | 36 | `MAX_LIGHTS` |
| Farbstimmung | dezent, lebhaft | lebhaft | offener Punkt in SPEC 8 |
| Tempo | 15 bis 30 fps | 25 | `vTaskDelay(4)` |
| Kabel unten/oben | unten, oben | unten | `CABLE_BOTTOM` |

Die Lichterverteilung bleibt reproduzierbar (feste Seed, N4). Bei geaenderter Anzahl wird sie mit derselben
Seed neu aufgebaut, nimmt also immer die ersten n Lichter derselben Reihenfolge.

## 4. Architektur
```
 Browser  <--HTTP/JSON-->  web.cpp (esp_http_server)  --Params-->  main.cpp  --Step(fb)-->  Display
                           wifi.cpp (STA, mDNS)        ^                  ^
                           settings.cpp (NVS)  --------+        tree_anim.cpp (weiter ohne ESP-IDF)
```
- `tree_anim.{h,cpp}` bleibt frei von ESP-IDF (N1). Neu ist nur ein einfaches Struct `TreeParams`
  (nur int und bool) und `TreeAnim::SetParams(const TreeParams&)`. Der Simulator kann es ebenfalls setzen,
  dadurch sind alle Parameter auch im PC-GIF pruefbar.
- `main/wifi.cpp`: WLAN-Station, Reconnect mit Backoff, mDNS-Name `xmastree.local`. Startet nach dem
  ersten gerenderten Bild, damit F1 (unter 3 s bis zum ersten Bild) gilt.
- `main/web.cpp`: `esp_http_server`, kein TLS, keine Cloud.
- `main/settings.cpp`: Parameter in NVS (Namespace `xmastree`), geladen vor dem ersten Frame.
- Datenuebergabe: Der Web-Task schreibt in ein Struct, die Render-Schleife kopiert es einmal pro Frame
  (Versionszaehler, kein Mutex im Render-Pfad). Die Render-Schleife bleibt ohne Heap (Regel 4). Heap im
  HTTP-Handler ist unkritisch, er laeuft nicht in der Render-Schleife.

## 5. API
| Methode, Pfad | Zweck |
|---|---|
| `GET /` | die HTML-Seite (im Flash eingebettet, ca. 6 bis 10 KB) |
| `GET /api/state` | Parameter, Status (WLAN, Version, Laufzeit, aktuelle Flockenzahl, Schneehoehe) |
| `POST /api/params` | JSON mit einem oder mehreren Parametern, wirkt sofort |
| `POST /api/save` | aktuelle Parameter in NVS schreiben |
| `POST /api/reset` | Werkseinstellungen |
| `POST /api/event` | `{"santa":1}` oder `{"meteor":1}` startet sofort einen Flug |
| `POST /api/snow/reset` | Schneedecke leeren |

## 6. WLAN und Zugangsdaten
- SSID und Passwort stehen in der `.env`. Das Passwort gehoert nicht ins Repo und nicht in den Chat (W3).
- Eingabe, Variante A: `idf.py menuconfig`, Eintrag "xmastree WLAN". Landet in `sdkconfig`, das nicht
  eingecheckt wird. Variante B (empfohlen): Serial-Befehl `wifi <ssid> <passwort>` einmalig am Terminal,
  gespeichert in NVS. Dann steckt das Passwort auch nicht in der Binary, die du weitergibst.
- Ohne WLAN laeuft die Animation normal, ein Retry im Hintergrund holt die Verbindung nach.
- Optional: Setup-Modus mit eigenem Access Point `xmastree-setup`, falls das Netz wechselt (nicht noetig,
  solange Serial reicht).
- Sicherheit: HTTP ohne Verschluesselung, nur im lokalen Netz sinnvoll. Optional ein PIN (W9).
  Kein Port nach aussen oeffnen.

## 7. Risiken und Gegenmassnahmen
1. [Wahrscheinlich] Flackern durch Konkurrenz mit dem Treiber. Der Treiber hat eine Calc-Task auf Core 0.
   WLAN und LWIP laufen standardmaessig ebenfalls auf Core 0. Gegenmassnahme: WLAN, LWIP und HTTP auf
   Core 1 legen (`CONFIG_ESP_WIFI_TASK_CORE_ID=1`, LWIP-Affinitaet Core 1) und in `main.cpp` die Render-Schleife
   weiter niedrig priorisieren. Das ist der wichtigste Test auf der Hardware (CLAUDE.md "Stolpersteine").
2. [Wahrscheinlich] RAM reicht. Laut Boot-Log bleiben nach dem Treiber ca. 210 KB DMA-faehiger und ca. 288 KB
   interner Heap frei. Ein WLAN-Stack mit HTTP-Server braucht typischerweise 60 bis 100 KB. Wird beim
   ersten Bau mit `heap_caps_get_free_size` geprueft.
3. [Wahrscheinlich] Flash reicht. Die Firmware hat 197 KB, mit WLAN und HTTP eher 700 KB bis 900 KB. Die
   Standard-App-Partition ist 1 MB gross. Fuer OTA (W7) braucht es eine eigene Partitionstabelle mit zwei
   App-Slots, das ist beim 4-MB-Chip machbar.
4. [Sicher] Eine neue Partitionstabelle wird nur beim naechsten USB-Flashen uebernommen. Danach geht jedes
   weitere Update per Browser.
5. [Vermutung] Strom: WLAN-Sendespitzen von ca. 300 mA kommen zum Panel dazu. Bei einem schwachen USB-Netzteil
   kann es brummen oder neu starten. Wir haben das Display bereits einmal an einem Laptop-Port betrieben,
   ein 2-A-Netzteil ist fuer den Dauerbetrieb besser.

## 8. Umsetzung in Stufen
1. Stufe 1: WLAN, mDNS, Seite mit Status, Helligkeit und den Buttons "Santa jetzt" und "Sternschnuppe jetzt".
   Pruefen: Kein Flackern, Boot unter 3 s.
2. Stufe 2: alle Parameter, `TreeParams`, NVS, Werkseinstellungen, Simulator nutzt `TreeParams` fuer GIFs.
3. Stufe 3 (optional): OTA mit zwei Slots, NTP und Nachtmodus (W8), PIN (W9).

Jede Stufe wird erst im Simulator geprueft, gebaut und erst auf deinen Wunsch geflasht.

## 9. Offene Fragen an Bert
1. Passwort-Eingabe per Serial-Befehl (empfohlen) oder per menuconfig?
2. Soll das Geraet im Netz `xmastree.local` heissen, oder lieber eine feste IP per DHCP-Reservierung?
3. OTA gleich in Stufe 1 oder Stufe 3? [Wahrscheinlich] Stufe 1 lohnt sich, dann entfaellt das usbipd-Gefummel.
4. Zugriffsschutz mit PIN, oder reicht das IoT-Netz?
5. Nachtmodus per NTP (W8) gewuenscht, z. B. ab 22 Uhr dunkler?
6. Welche weiteren Parameter wuerdest du gern verstellen koennen (zum Beispiel Schneefarbe, Santa an/aus)?
