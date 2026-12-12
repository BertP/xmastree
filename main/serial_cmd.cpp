#include "serial_cmd.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/uart.h"
#include "esp_system.h"
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "settings.h"
#include "wifi.h"
#include "app_state.h"

static void Handle(char* line)
{
    while (*line == ' ') line++;
    if (*line == 0) return;

    if (strcmp(line, "help") == 0)
    {
        printf("\r\nBefehle: help | status | wifi <ssid> <passwort> | wifi clear | reboot\r\n"
               "SSID ohne Leerzeichen, das Passwort darf Leerzeichen enthalten.\r\n");
    }
    else if (strcmp(line, "status") == 0)
    {
        printf("\r\nWLAN: %s, IP %s, %d dBm\r\nHelligkeit: %u\r\nFreier Heap: %u Byte\r\nLaufzeit: %lld s\r\n",
               wifi_ssid()[0] ? wifi_ssid() : "(nicht konfiguriert)", wifi_ip(), wifi_rssi(), (unsigned)g_app.brightness,
               (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL), (long long)(esp_timer_get_time() / 1000000));
    }
    else if (strcmp(line, "wifi clear") == 0)
    {
        settings_clear_wifi();
        printf("\r\nWLAN-Zugang im Flash geloescht, Standardwerte aus der .env gelten wieder. Neustart...\r\n");
        vTaskDelay(pdMS_TO_TICKS(300));
        esp_restart();
    }
    else if (strncmp(line, "wifi ", 5) == 0)
    {
        char* ssid = line + 5;
        while (*ssid == ' ') ssid++;
        char* pass = strchr(ssid, ' ');
        if (pass) { *pass++ = 0; while (*pass == ' ') pass++; }
        if (*ssid == 0 || strlen(ssid) > 32 || (pass && strlen(pass) > 64))
        {
            printf("\r\nFormat: wifi <ssid> <passwort>  (SSID max. 32, Passwort max. 64 Zeichen)\r\n");
            return;
        }
        settings_set_wifi(ssid, pass ? pass : "");
        printf("\r\nWLAN-Zugang fuer \"%s\" im Flash gespeichert. Neustart...\r\n", ssid);
        vTaskDelay(pdMS_TO_TICKS(300));
        esp_restart();
    }
    else if (strcmp(line, "reboot") == 0)
    {
        printf("\r\nNeustart...\r\n");
        vTaskDelay(pdMS_TO_TICKS(300));
        esp_restart();
    }
    else
    {
        printf("\r\nUnbekannter Befehl, \"help\" zeigt die Liste.\r\n");
    }
}

static void Task(void*)
{
    char line[160];
    size_t n = 0;
    for (;;)
    {
        uint8_t c;
        if (uart_read_bytes(UART_NUM_0, &c, 1, pdMS_TO_TICKS(200)) != 1) continue;
        if (c == '\r' || c == '\n')
        {
            line[n] = 0;
            n = 0;
            Handle(line);
        }
        else if (c == 0x7f || c == 8)
        {
            if (n > 0) n--;
        }
        else if (c >= 32 && n < sizeof line - 1)
        {
            line[n++] = (char)c;  // bewusst kein Echo des Passworts
        }
    }
}

void serial_cmd_start()
{
    // UART0 ist die USB-Seriell-Schnittstelle. Der Treiber ist nur fuer das Lesen noetig, Log-Ausgabe bleibt unveraendert.
    if (uart_driver_install(UART_NUM_0, 256, 0, 0, nullptr, 0) != ESP_OK) return;
    xTaskCreatePinnedToCore(Task, "serial_cmd", 4096, nullptr, 1, nullptr, 1);
}
