// Hardwareunabhaengige Kaminfeuer-Animation im Querformat (64x32).
// Rendert in einen RGB888-Framebuffer (64*32*3 Bytes), laeuft am PC und auf dem ESP32.
#pragma once
#include <stdint.h>

#define FIRE_W 64
#define FIRE_H 32

class FireAnim
{
public:
    FireAnim(uint32_t seed = 4321);
    // Naechsten Frame (ca. 25 fps) in fb schreiben. Reihenfolge RGB.
    void Step(uint8_t* fb);

private:
    static const int SRC_ROWS = 2;      // unsichtbare Zeilen unter dem Bild, dort entsteht die Hitze
    static const int KNOT_STEP = 6;     // Abstand der schwankenden Stuetzstellen in Pixeln
    static const int KNOTS = FIRE_W / KNOT_STEP + 2;
    static const int MAX_SPARKS = 10;

    struct Knot { int16_t value, target; };
    struct Spark { int16_t x16, y16; int8_t vx; uint8_t vy, life; };

    uint8_t _heat[FIRE_H + SRC_ROWS][FIRE_W];
    Knot _knots[KNOTS];
    Spark _sparks[MAX_SPARKS];
    uint32_t _rng;
    uint32_t _frame;

    uint32_t Rand();
    void Burn();
    void DrawFlames(uint8_t* fb) const;
    void DrawSparks(uint8_t* fb);
};
