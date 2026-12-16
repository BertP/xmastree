// Einstellungen im NVS-Flash (bleiben nach Neustart erhalten)
#pragma once
#include <stddef.h>
#include <stdint.h>

void settings_init();
// WLAN-Zugang, per Serial-Befehl gesetzt. Liefert false, wenn nichts gespeichert ist.
bool settings_get_wifi(char* ssid, size_t ssidLen, char* pass, size_t passLen);
void settings_set_wifi(const char* ssid, const char* pass);
void settings_clear_wifi();
uint8_t settings_get_brightness(uint8_t def);
void settings_set_brightness(uint8_t value);
// Kleine Einzelwerte, z. B. "motif" und "flip"
uint8_t settings_get_u8(const char* key, uint8_t def);
void settings_set_u8(const char* key, uint8_t value);
