#include "settings.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "esp_log.h"

static const char* TAG = "settings";
static const char* NS = "xmastree";

void settings_init()
{
    esp_err_t e = nvs_flash_init();
    if (e == ESP_ERR_NVS_NO_FREE_PAGES || e == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_LOGW(TAG, "NVS wird neu angelegt");
        nvs_flash_erase();
        e = nvs_flash_init();
    }
    if (e != ESP_OK) ESP_LOGE(TAG, "nvs_flash_init: %s", esp_err_to_name(e));
}

bool settings_get_wifi(char* ssid, size_t ssidLen, char* pass, size_t passLen)
{
    nvs_handle_t h;
    if (nvs_open(NS, NVS_READONLY, &h) != ESP_OK) return false;
    size_t n1 = ssidLen, n2 = passLen;
    bool ok = nvs_get_str(h, "ssid", ssid, &n1) == ESP_OK && ssid[0] != 0;
    if (ok && nvs_get_str(h, "pass", pass, &n2) != ESP_OK) pass[0] = 0;
    nvs_close(h);
    return ok;
}

void settings_set_wifi(const char* ssid, const char* pass)
{
    nvs_handle_t h;
    if (nvs_open(NS, NVS_READWRITE, &h) != ESP_OK) return;
    nvs_set_str(h, "ssid", ssid);
    nvs_set_str(h, "pass", pass);
    nvs_commit(h);
    nvs_close(h);
}

void settings_clear_wifi()
{
    nvs_handle_t h;
    if (nvs_open(NS, NVS_READWRITE, &h) != ESP_OK) return;
    nvs_erase_key(h, "ssid");
    nvs_erase_key(h, "pass");
    nvs_commit(h);
    nvs_close(h);
}

uint8_t settings_get_u8(const char* key, uint8_t def)
{
    nvs_handle_t h;
    uint8_t v = def;
    if (nvs_open(NS, NVS_READONLY, &h) == ESP_OK)
    {
        nvs_get_u8(h, key, &v);
        nvs_close(h);
    }
    return v;
}

void settings_set_u8(const char* key, uint8_t value)
{
    nvs_handle_t h;
    if (nvs_open(NS, NVS_READWRITE, &h) != ESP_OK) return;
    nvs_set_u8(h, key, value);
    nvs_commit(h);
    nvs_close(h);
}

uint8_t settings_get_brightness(uint8_t def) { return settings_get_u8("bright", def); }

void settings_set_brightness(uint8_t value) { settings_set_u8("bright", value); }
