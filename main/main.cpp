// xmastree: Weihnachtsbaum fuer die eely-HoDi-Hardware (ESP32 + 64x32 HUB75, Pinbelegung wie im Original)
#define ESP32
#include <MatrixHardware_ESP32_V0.h>
#include <SmartMatrix.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "tree_anim.h"
#include "fire_anim.h"
#include "app_state.h"
#include "settings.h"
#include "wifi.h"
#include "web.h"
#include "serial_cmd.h"
#include "esp_ota_ops.h"
#include "esp_log.h"
#include "esp_heap_caps.h"

#define DISPLAY_COLOR_DEPTH 24
#define DISPLAY_MATRIX_WIDTH 64
#define DISPLAY_MATRIX_HEIGHT 32
#define DISPLAY_REFRESH_DEPTH 36
#define DISPLAY_PANELTYPE SM_PANELTYPE_HUB75_32ROW_MOD16SCAN
#define DISPLAY_MATRIX_OPTIONS SM_HUB75_OPTIONS_NONE

#define BRIGHTNESS 60  // 0..255, Original-Firmware nutzt 50
#define CABLE_BOTTOM 1  // Hochformat: 1 = Kabel unten, 0 = Kabel oben

static_assert(FIRE_W == DISPLAY_MATRIX_WIDTH && FIRE_H == DISPLAY_MATRIX_HEIGHT, "Kaminfeuer passt nicht zum Panel");
static_assert(TREE_W == DISPLAY_MATRIX_HEIGHT && TREE_H == DISPLAY_MATRIX_WIDTH, "Hochformat passt nicht zum Panel");

SMLayerBackground<rgb24, 0> backgroundLayer(DISPLAY_MATRIX_WIDTH, DISPLAY_MATRIX_HEIGHT);
SmartMatrixHub75Refresh<DISPLAY_REFRESH_DEPTH, DISPLAY_MATRIX_WIDTH, DISPLAY_MATRIX_HEIGHT, DISPLAY_PANELTYPE, DISPLAY_MATRIX_OPTIONS> matrixRefresh;
SmartMatrixHub75Calc<DISPLAY_REFRESH_DEPTH, DISPLAY_MATRIX_WIDTH, DISPLAY_MATRIX_HEIGHT, DISPLAY_PANELTYPE, DISPLAY_MATRIX_OPTIONS> matrix;

AppState g_app = {BRIGHTNESS, false, nullptr, MOTIF_TREE, false};

extern "C" void app_main(void)
{
    settings_init();
    g_app.brightness = settings_get_brightness(BRIGHTNESS);
    g_app.motif = settings_get_u8("motif", MOTIF_TREE);
    g_app.flip = settings_get_u8("flip", 0) != 0;

    matrix.addLayer(&backgroundLayer);
    matrix.begin();
    matrix.setBrightness(g_app.brightness);

    TreeAnim anim;
    g_app.anim = &anim;
    static FireAnim fire;  // statisch: die Hitzekarte ist zu gross fuer den Stack
    static uint8_t fb[TREE_W * TREE_H * 3];  // gleich gross wie FIRE_W * FIRE_H * 3
    uint32_t frames = 0;

    while (true)
    {
        const bool flip = g_app.flip;
        const uint8_t* p = fb;
        if (g_app.motif == MOTIF_FIRE)
        {
            // Querformat: liegt direkt auf dem Panel
            fire.Step(fb);
            for (int y = 0; y < FIRE_H; y++)
                for (int x = 0; x < FIRE_W; x++, p += 3)
                    backgroundLayer.drawPixel(flip ? FIRE_W - 1 - x : x, flip ? FIRE_H - 1 - y : y, rgb24(p[0], p[1], p[2]));
        }
        else
        {
            // Hochformat um 90 Grad auf das quer verdrahtete 64x32 Panel drehen
            anim.Step(fb);
            const bool cableBottom = (CABLE_BOTTOM != 0) != flip;
            for (int y = 0; y < TREE_H; y++)
                for (int x = 0; x < TREE_W; x++, p += 3)
                {
                    if (cableBottom) backgroundLayer.drawPixel(TREE_H - 1 - y, x, rgb24(p[0], p[1], p[2]));
                    else backgroundLayer.drawPixel(y, TREE_W - 1 - x, rgb24(p[0], p[1], p[2]));
                }
        }
        backgroundLayer.swapBuffers(false);
        frames++;

        if (frames == 1)
        {
            // Erst nach dem ersten Bild: Bedienung und Netzwerk starten (F1: erstes Bild unter 3 s)
            serial_cmd_start();
            wifi_start();
            web_start();
            ESP_LOGI("main", "Dienste gestartet, freier Heap %u Byte", (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL));
        }
        if (g_app.brightnessDirty)
        {
            g_app.brightnessDirty = false;
            matrix.setBrightness(g_app.brightness);
        }
        if (frames == 500)  // nach ca. 20 s ohne Absturz gilt eine frisch eingespielte Firmware als gueltig (sonst Rollback)
            esp_ota_mark_app_valid_cancel_rollback();

        vTaskDelay(4);  // 4 Ticks bei 100 Hz = 40 ms, ca. 25 fps
    }
}
