// WLAN-Station. Zugang: NVS (Serial-Befehl) hat Vorrang vor den Standardwerten aus der .env.
#pragma once

void wifi_start();          // kehrt sofort zurueck, Verbindung im Hintergrund, ohne SSID passiert nichts
bool wifi_connected();
const char* wifi_ip();      // "-" solange nicht verbunden
const char* wifi_ssid();    // "" wenn nicht konfiguriert
int wifi_rssi();            // dBm, 0 wenn nicht verbunden
