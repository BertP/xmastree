// Hardwareunabhaengige Weihnachtsbaum-Animation im Hochformat (32x64).
// Rendert in einen RGB888-Framebuffer (32*64*3 Bytes), laeuft am PC und auf dem ESP32.
#pragma once
#include <stdint.h>

#define TREE_W 32
#define TREE_H 64

class TreeAnim
{
public:
    TreeAnim(uint32_t seed = 1234);
    // Naechsten Frame (ca. 25 fps) in fb schreiben. fb: TREE_W*TREE_H*3 Bytes, Reihenfolge RGB.
    void Step(uint8_t* fb);

    // Aus anderen Tasks aufrufbar (nur Flags setzen), wirken im naechsten Step().
    void RequestSanta()     { _reqSanta = 1; }
    void RequestMeteor()    { _reqMeteor = 1; }
    void RequestSnowReset() { _reqSnowReset = 1; }

    // Statuswerte fuer die Anzeige (nur lesen, leicht veraltete Werte sind in Ordnung)
    int FlakeTarget() const { return _snowTarget; }
    int GroundSnowTotal() const;
    uint32_t Frame() const { return _frame; }

private:
    enum Kind : uint8_t { BALL, CANDLE, SPARKLE };
    struct Light { int8_t x, y; Kind kind; uint8_t color; uint16_t phase; uint16_t timer; uint8_t level; };
    struct Flake { int8_t x; int16_t y16; bool active; };
    struct Spot { int8_t x, y; };
    struct Spark { int8_t x, y; uint8_t life; uint8_t color; };

    static const int MAX_LIGHTS = 36;
    static const int MAX_FLAKES = 32;          // bei staerkstem Schneefall
    static const int MIN_FLAKES = 6;           // bei schwachem Schneefall
    static const int SNOW_PERIOD = 12000;      // Zyklus Schneefallstaerke in Frames (8 min)
    static const int MELT_BELOW = 13;          // unter dieser Flockenzahl schmilzt der Schnee
    static const int GROUND_MELT_FRAMES = 5;   // beim Schmelzen: ein Bodenpixel alle 0,2 s
    static const int BRANCH_MELT_FRAMES = 40;  // beim Schmelzen: ein Zweigpixel alle 1,6 s
    static const int MAX_SPOTS = 160;          // Randpixel, auf denen Schnee liegen kann
    static const int FLAKE_SPEED = 5;          // 1/16 Pixel je Frame, fuer alle gleich
    static const int BRANCH_SNOW_FRAMES = 75;  // alle 3 s ein Pixel Schnee auf den Zweigen
    static const int METEOR_TAIL = 7;          // Schweiflaenge in Pixeln
    static const int SANTA_FRAMES = 120;       // Flugdauer (ca. 5 s)
    static const int MAX_SPARKS = 48;          // Funken hinter dem Schlitten

    Light _lights[MAX_LIGHTS];
    int _lightCount;
    Flake _flakes[MAX_FLAKES];
    Spot _spots[MAX_SPOTS];      // zufaellig gemischt, die ersten _snowCount sind verschneit
    int _spotCount;
    int _snowCount;
    uint8_t _ground[TREE_W];     // Schneehoehe je Spalte
    bool _meteorActive;
    bool _meteorToRight;
    int _snowTarget;             // aktuell gewuenschte Flockenzahl
    int16_t _meteorX16, _meteorY16, _meteorVX16;  // Kopfposition und Tempo in 1/16 Pixel
    uint16_t _meteorTimer;                         // Frames bis zur naechsten Sternschnuppe
    bool _santaActive;
    bool _santaToRight;          // true: Flug nach rechts oben
    int16_t _santaStep;          // 0..SANTA_FRAMES
    uint16_t _santaTimer;        // Frames bis zum naechsten Flug
    Spark _sparks[MAX_SPARKS];
    volatile uint8_t _reqSanta, _reqMeteor, _reqSnowReset;
    uint32_t _rng;
    uint32_t _frame;

    uint32_t Rand();
    void BuildTree();
    bool InsideTree(int x, int y, int* edgeDist) const;
    void DrawTree(uint8_t* fb) const;
    void DrawStar(uint8_t* fb);
    void DrawLight(uint8_t* fb, Light& l);
    void DrawFlakes(uint8_t* fb);
    void Land(int x);
    void MeltGround();
    int SnowTarget() const;
    void DrawSnow(uint8_t* fb);
    void DrawMeteor(uint8_t* fb);
    void DrawSanta(uint8_t* fb);
    void DrawSparks(uint8_t* fb);
    void EmitSpark(int cx, int cy);
    void DrawGround(uint8_t* fb);
};
