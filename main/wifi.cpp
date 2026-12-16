#include "wifi.h"
#include <string.h>
#include <stdio.h>
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "settings.h"
#include "env_config.h"

static const char* TAG = "wifi";
static volatile bool s_connected = false;
static char s_ip[16] = "-";
static char s_ssid[33] = "";
static esp_timer_handle_t s_retryTimer = nullptr;
static int s_retries = 0;

static void RetryCb(void*) { esp_wifi_connect(); }

static void OnEvent(void*, esp_event_base_t base, int32_t id, void* data)
{
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_START)
    {
        esp_wifi_connect();
    }
    else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED)
    {
        s_connected = false;
        strcpy(s_ip, "-");
        // Wiederholen mit wachsendem Abstand: 1, 2, 4, 8, 16, 30 s
        int shift = s_retries < 5 ? s_retries : 5;
        int delayS = 1 << shift;
        if (delayS > 30) delayS = 30;
        s_retries++;
        esp_timer_stop(s_retryTimer);
        esp_timer_start_once(s_retryTimer, (uint64_t)delayS * 1000000ULL);
        ESP_LOGW(TAG, "getrennt, neuer Versuch in %d s", delayS);
    }
    else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP)
    {
        ip_event_got_ip_t* e = (ip_event_got_ip_t*)data;
        snprintf(s_ip, sizeof s_ip, IPSTR, IP2STR(&e->ip_info.ip));
        s_connected = true;
        s_retries = 0;
        ESP_LOGI(TAG, "verbunden mit \"%s\", IP %s, Hostname %s", s_ssid, s_ip, ENV_HOSTNAME);
    }
}

void wifi_start()
{
    char pass[65] = "";
    if (!settings_get_wifi(s_ssid, sizeof s_ssid, pass, sizeof pass))
    {
        strlcpy(s_ssid, ENV_WIFI_SSID, sizeof s_ssid);
        strlcpy(pass, ENV_WIFI_PASS, sizeof pass);
    }
    if (s_ssid[0] == 0)
    {
        ESP_LOGW(TAG, "kein WLAN konfiguriert (.env oder Serial-Befehl \"wifi <ssid> <passwort>\"), Animation laeuft ohne WLAN");
        return;
    }

    ESP_ERROR_CHECK(esp_netif_init());
    esp_err_t e = esp_event_loop_create_default();
    if (e != ESP_OK && e != ESP_ERR_INVALID_STATE) ESP_ERROR_CHECK(e);
    esp_netif_t* netif = esp_netif_create_default_wifi_sta();
    esp_netif_set_hostname(netif, ENV_HOSTNAME);

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    esp_wifi_set_storage(WIFI_STORAGE_RAM);

    esp_timer_create_args_t ta = {};
    ta.callback = RetryCb;
    ta.name = "wifi_retry";
    ESP_ERROR_CHECK(esp_timer_create(&ta, &s_retryTimer));

    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, OnEvent, nullptr));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, OnEvent, nullptr));

    wifi_config_t wc = {};
    strlcpy((char*)wc.sta.ssid, s_ssid, sizeof wc.sta.ssid);
    strlcpy((char*)wc.sta.password, pass, sizeof wc.sta.password);
    wc.sta.threshold.authmode = pass[0] ? WIFI_AUTH_WPA_PSK : WIFI_AUTH_OPEN;
    wc.sta.pmf_cfg.capable = true;
    wc.sta.pmf_cfg.required = false;

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wc));
    ESP_ERROR_CHECK(esp_wifi_start());
    // Kein Modem-Sleep: sonst antwortet das Geraet erst nach Sekundenbruchteilen. Strom kommt aus dem Netzteil.
    esp_wifi_set_ps(WIFI_PS_NONE);
    ESP_LOGI(TAG, "WLAN gestartet, verbinde mit \"%s\"", s_ssid);
}

bool wifi_connected() { return s_connected; }
const char* wifi_ip() { return s_ip; }
const char* wifi_ssid() { return s_ssid; }

int wifi_rssi()
{
    if (!s_connected) return 0;
    wifi_ap_record_t ap;
    if (esp_wifi_sta_get_ap_info(&ap) != ESP_OK) return 0;
    return ap.rssi;
}
