#include "web.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "esp_app_format.h"
#include "esp_app_desc.h"
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "esp_system.h"
#include "app_state.h"
#include "settings.h"
#include "wifi.h"
#include "env_config.h"

static const char* TAG = "web";

extern const uint8_t index_html_start[] asm("_binary_index_html_start");
extern const uint8_t index_html_end[] asm("_binary_index_html_end");

static void RestartCb(void*) { esp_restart(); }

static void RestartSoon()
{
    static esp_timer_handle_t t = nullptr;
    if (!t)
    {
        esp_timer_create_args_t a = {};
        a.callback = RestartCb;
        a.name = "restart";
        esp_timer_create(&a, &t);
    }
    esp_timer_start_once(t, 1500000);  // erst nach dem Senden der Antwort
}

static esp_err_t SendJson(httpd_req_t* req, const char* json)
{
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_sendstr(req, json);
}

// PIN aus der .env, im Header X-Pin mitgeschickt. Ohne gesetzte PIN sind die geschuetzten Aufrufe gesperrt.
static bool PinOk(httpd_req_t* req)
{
    const size_t n = strlen(ENV_OTA_PIN);
    if (n == 0) return false;
    char v[48] = "";
    if (httpd_req_get_hdr_value_str(req, "X-Pin", v, sizeof v) != ESP_OK) v[0] = 0;
    const size_t m = strlen(v);
    unsigned diff = (unsigned)(n ^ m);
    for (size_t i = 0; i < n; i++) diff |= (unsigned)(ENV_OTA_PIN[i] ^ (i < m ? v[i] : 0));
    if (diff != 0)
    {
        vTaskDelay(pdMS_TO_TICKS(1000));  // bremst Raten
        return false;
    }
    return true;
}

static bool ReadSmallBody(httpd_req_t* req, char* buf, size_t cap)
{
    size_t len = req->content_len;
    if (len >= cap) return false;
    size_t got = 0;
    while (got < len)
    {
        int r = httpd_req_recv(req, buf + got, len - got);
        if (r == HTTPD_SOCK_ERR_TIMEOUT) continue;
        if (r <= 0) return false;
        got += (size_t)r;
    }
    buf[got] = 0;
    return true;
}

static esp_err_t HandleIndex(httpd_req_t* req)
{
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    return httpd_resp_send(req, (const char*)index_html_start, index_html_end - index_html_start - 1);
}

static esp_err_t HandleState(httpd_req_t* req)
{
    char ssid[34];
    strlcpy(ssid, wifi_ssid(), sizeof ssid);
    for (char* p = ssid; *p; p++) if (*p == '"' || *p == '\\' || *p < 32) *p = '_';

    const esp_partition_t* run = esp_ota_get_running_partition();
    char buf[480];
    snprintf(buf, sizeof buf,
             "{\"version\":\"%s\",\"slot\":\"%s\",\"uptime\":%lld,\"brightness\":%u,\"ssid\":\"%s\",\"rssi\":%d,"
             "\"ip\":\"%s\",\"heap\":%u,\"minheap\":%u,\"flakes\":%d,\"snow\":%d,\"pin\":%s,\"motif\":\"%s\",\"flip\":%s}",
             esp_app_get_description()->version, run ? run->label : "?", (long long)(esp_timer_get_time() / 1000000),
             (unsigned)g_app.brightness, ssid, wifi_rssi(), wifi_ip(),
             (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
             (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL),
             g_app.anim ? g_app.anim->FlakeTarget() : 0, g_app.anim ? g_app.anim->GroundSnowTotal() : 0,
             ENV_OTA_PIN[0] ? "true" : "false", g_app.motif == MOTIF_FIRE ? "fire" : "tree", g_app.flip ? "true" : "false");
    return SendJson(req, buf);
}

static esp_err_t HandleParams(httpd_req_t* req)
{
    char body[96];
    if (!ReadSmallBody(req, body, sizeof body)) return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Body fehlt oder zu gross");
    const char* k = strstr(body, "\"brightness\"");
    if (k)
    {
        k = strchr(k, ':');
        if (k)
        {
            int v = atoi(k + 1);
            if (v < 5) v = 5;
            if (v > 255) v = 255;
            g_app.brightness = (uint8_t)v;
            g_app.brightnessDirty = true;
        }
    }
    // Motiv und Drehung werden sofort gespeichert (seltene Aenderungen)
    k = strstr(body, "\"motif\"");
    if (k)
    {
        g_app.motif = strstr(k, "\"fire\"") ? MOTIF_FIRE : MOTIF_TREE;
        settings_set_u8("motif", g_app.motif);
    }
    k = strstr(body, "\"flip\"");
    if (k && (k = strchr(k, ':')) != nullptr)
    {
        g_app.flip = atoi(k + 1) != 0;
        settings_set_u8("flip", g_app.flip ? 1 : 0);
    }
    return SendJson(req, "{\"ok\":true}");
}

static esp_err_t HandleSave(httpd_req_t* req)
{
    settings_set_brightness(g_app.brightness);
    return SendJson(req, "{\"ok\":true}");
}

static esp_err_t HandleEvent(httpd_req_t* req)
{
    char body[48];
    if (!ReadSmallBody(req, body, sizeof body)) return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Body fehlt oder zu gross");
    if (!g_app.anim) return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "keine Animation");
    if (strstr(body, "santa")) g_app.anim->RequestSanta();
    else if (strstr(body, "meteor")) g_app.anim->RequestMeteor();
    else return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "unbekanntes Ereignis");
    return SendJson(req, "{\"ok\":true}");
}

static esp_err_t HandleSnowReset(httpd_req_t* req)
{
    if (g_app.anim) g_app.anim->RequestSnowReset();
    return SendJson(req, "{\"ok\":true}");
}

static esp_err_t HandleReboot(httpd_req_t* req)
{
    if (!PinOk(req)) return httpd_resp_send_err(req, HTTPD_403_FORBIDDEN, "PIN falsch oder nicht gesetzt");
    SendJson(req, "{\"ok\":true}");
    RestartSoon();
    return ESP_OK;
}

// Liest genau n Bytes (oder bricht ab)
static bool RecvAll(httpd_req_t* req, uint8_t* buf, size_t n)
{
    size_t got = 0;
    int timeouts = 0;
    while (got < n)
    {
        int r = httpd_req_recv(req, (char*)buf + got, n - got);
        if (r == HTTPD_SOCK_ERR_TIMEOUT) { if (++timeouts > 5) return false; continue; }
        if (r <= 0) return false;
        timeouts = 0;
        got += (size_t)r;
    }
    return true;
}

static esp_err_t HandleOta(httpd_req_t* req)
{
    if (!PinOk(req)) return httpd_resp_send_err(req, HTTPD_403_FORBIDDEN, "PIN falsch oder nicht gesetzt");

    const esp_partition_t* part = esp_ota_get_next_update_partition(nullptr);
    if (!part) return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "kein freier App-Slot");

    size_t total = req->content_len;
    const size_t HDR = sizeof(esp_image_header_t) + sizeof(esp_image_segment_header_t) + sizeof(esp_app_desc_t);
    if (total < HDR || total > part->size) return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Dateigroesse passt nicht");

    const size_t CHUNK = 4096;
    uint8_t* buf = (uint8_t*)malloc(CHUNK);
    if (!buf) return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "zu wenig Speicher");

    esp_ota_handle_t handle = 0;
    bool began = false;
    const char* err = nullptr;
    size_t done = 0;

    while (done < total && !err)
    {
        size_t n = total - done < CHUNK ? total - done : CHUNK;
        if (!RecvAll(req, buf, n)) { err = "Empfang abgebrochen"; break; }
        if (done == 0)
        {
            // Plausibilitaet: Image-Magic und Projektname aus dem App-Descriptor
            const esp_app_desc_t* d = (const esp_app_desc_t*)(buf + sizeof(esp_image_header_t) + sizeof(esp_image_segment_header_t));
            if (n < HDR || buf[0] != ESP_IMAGE_HEADER_MAGIC || d->magic_word != ESP_APP_DESC_MAGIC_WORD ||
                strncmp(d->project_name, "xmastree", sizeof d->project_name) != 0)
            {
                err = "Das ist keine xmastree-Firmware";
                break;
            }
            ESP_LOGI(TAG, "OTA: neue Version %s nach Slot %s, %u Byte", d->version, part->label, (unsigned)total);
            if (esp_ota_begin(part, OTA_WITH_SEQUENTIAL_WRITES, &handle) != ESP_OK) { err = "OTA-Start fehlgeschlagen"; break; }
            began = true;
        }
        if (esp_ota_write(handle, buf, n) != ESP_OK) { err = "Schreiben in den Flash fehlgeschlagen"; break; }
        done += n;
    }
    free(buf);

    if (!err && esp_ota_end(handle) != ESP_OK) { err = "Pruefsumme der Firmware ungueltig"; began = false; }
    else if (!err && esp_ota_set_boot_partition(part) != ESP_OK) err = "Boot-Slot konnte nicht gesetzt werden";

    if (err)
    {
        if (began) esp_ota_abort(handle);
        ESP_LOGE(TAG, "OTA fehlgeschlagen: %s", err);
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, err);
    }

    ESP_LOGI(TAG, "OTA fertig, Neustart");
    SendJson(req, "{\"ok\":true}");
    RestartSoon();
    return ESP_OK;
}

void web_start()
{
    httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
    cfg.core_id = 1;              // Core 0 gehoert dem Display-Treiber
    cfg.stack_size = 6144;
    cfg.max_uri_handlers = 12;
    cfg.max_open_sockets = 4;
    cfg.lru_purge_enable = true;
    cfg.recv_wait_timeout = 10;
    cfg.send_wait_timeout = 10;

    httpd_handle_t srv = nullptr;
    if (httpd_start(&srv, &cfg) != ESP_OK)
    {
        ESP_LOGE(TAG, "HTTP-Server konnte nicht starten");
        return;
    }
    const httpd_uri_t uris[] = {
        { "/",                 HTTP_GET,  HandleIndex,     nullptr },
        { "/api/state",        HTTP_GET,  HandleState,     nullptr },
        { "/api/params",       HTTP_POST, HandleParams,    nullptr },
        { "/api/save",         HTTP_POST, HandleSave,      nullptr },
        { "/api/event",        HTTP_POST, HandleEvent,     nullptr },
        { "/api/snow/reset",   HTTP_POST, HandleSnowReset, nullptr },
        { "/api/reboot",       HTTP_POST, HandleReboot,    nullptr },
        { "/api/ota",          HTTP_POST, HandleOta,       nullptr },
    };
    for (const httpd_uri_t& u : uris) httpd_register_uri_handler(srv, &u);
    ESP_LOGI(TAG, "Webserver laeuft (Port 80), PIN fuer OTA/Neustart: %s", ENV_OTA_PIN[0] ? "gesetzt" : "NICHT gesetzt, gesperrt");
}
