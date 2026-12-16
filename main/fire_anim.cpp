#include "fire_anim.h"

namespace {
inline void Put(uint8_t* fb, int x, int y, int r, int g, int b)
{
    if (x < 0 || y < 0 || x >= FIRE_W || y >= FIRE_H) return;
    uint8_t* p = fb + (y * FIRE_W + x) * 3;
    p[0] = r > 255 ? 255 : r;
    p[1] = g > 255 ? 255 : g;
    p[2] = b > 255 ? 255 : b;
}

// Farbverlauf der Flamme: Stuetzstellen Hitze -> RGB, dazwischen linear
struct Stop { int h, r, g, b; };
const Stop STOPS[] = {
    {  0,   0,   0,  0 }, { 30,   0,   0,  0 }, { 55,  75,   0,  0 }, { 90, 185,  12,  0 },
    {125, 255,  60,  0 }, {165, 255, 130,  0 }, {205, 255, 195, 15 }, {255, 255, 240, 130 },
};

}  // namespace

FireAnim::FireAnim(uint32_t seed) : _heat{}, _knots{}, _sparks{}, _rng(seed ? seed : 1), _frame(0)
{
    for (int i = 0; i < 60; i++) Burn();  // Feuer brennt schon beim ersten Bild
}

uint32_t FireAnim::Rand()
{
    _rng ^= _rng << 13;
    _rng ^= _rng >> 17;
    _rng ^= _rng << 5;
    return _rng;
}

void FireAnim::Burn()
{
    // Stuetzstellen entlang der Breite schwanken weich, dadurch lodert das Feuer ohne feste Herde
    for (int i = 0; i < KNOTS; i++)
    {
        Knot& k = _knots[i];
        if (Rand() % 6 == 0) k.target = (int)(Rand() % 341) - 190;   // tiefe Taeler und hohe Spitzen
        k.value += (k.target > k.value + 14) ? 15 : (k.target < k.value - 14 ? -15 : 0);
    }

    // Hitzequelle: ein Huegel mit Maximum in der Mitte, zu den Raendern auslaufend
    for (int x = 0; x < FIRE_W; x++)
    {
        const int d2 = (2 * x - (FIRE_W - 1)) * (2 * x - (FIRE_W - 1));      // 1 in der Mitte, 63*63 am Rand
        const int env = 255 - d2 * 225 / (63 * 63);
        const int k = x / KNOT_STEP, f = x % KNOT_STEP;
        const int noise = (_knots[k].value * (KNOT_STEP - f) + _knots[k + 1].value * f) / KNOT_STEP;
        int v = env * (215 + noise) / 230 + (int)(Rand() % 70) - 35;
        if (v < 0) v = 0;
        if (v > 255) v = 255;
        for (int r = 0; r < SRC_ROWS; r++) _heat[FIRE_H + r][x] = v;
    }

    // Hitze steigt auf, verteilt sich und kuehlt ab (von oben nach unten, liest die alte Zeile darunter)
    for (int y = 0; y < FIRE_H + SRC_ROWS - 1; y++)
    {
        if (y >= FIRE_H) break;
        const int y1 = y + 1, y2 = y + 2 < FIRE_H + SRC_ROWS ? y + 2 : y + 1;
        for (int x = 0; x < FIRE_W; x++)
        {
            // zufaellig seitlich versetzt abtasten, dadurch zuengeln die Flammen
            int sx = x + (int)(Rand() % 3) - 1;
            if (Rand() % 7 == 0) sx += x < FIRE_W / 2 ? -1 : 1;   // Flammen ziehen nach oben zur Mitte
            if (sx < 0) sx = 0;
            if (sx >= FIRE_W) sx = FIRE_W - 1;
            int l = sx > 0 ? _heat[y1][sx - 1] : 0;
            int r = sx < FIRE_W - 1 ? _heat[y1][sx + 1] : 0;
            int d = x - FIRE_W / 2;
            if (d < 0) d = -d;
            int cool = (int)(Rand() % 9) + d / 8;       // zu den Seiten kuehlt es schneller: Flammen dort niedriger
            if (Rand() % 9 == 0) cool += 40;    // einzelne kalte Stellen reissen Loecher in die Flamme
            int v = (l + r + 3 * _heat[y1][sx] + 2 * _heat[y2][sx]) / 7 - cool;
            _heat[y][x] = v > 0 ? v : 0;
        }
    }
}

void FireAnim::DrawFlames(uint8_t* fb) const
{
    for (int y = 0; y < FIRE_H; y++)
    {
        for (int x = 0; x < FIRE_W; x++)
        {
            const int h = _heat[y][x];
            int i = 1;
            while (h > STOPS[i].h) i++;
            const Stop& a = STOPS[i - 1];
            const Stop& b = STOPS[i];
            const int f = h - a.h, n = b.h - a.h;
            Put(fb, x, y, a.r + (b.r - a.r) * f / n, a.g + (b.g - a.g) * f / n, a.b + (b.b - a.b) * f / n);
        }
    }
}

void FireAnim::DrawSparks(uint8_t* fb)
{
    for (int i = 0; i < MAX_SPARKS; i++)
    {
        Spark& s = _sparks[i];
        if (!s.life)
        {
            if (Rand() % 120 != 0) continue;
            s.x16 = (20 + (int)(Rand() % 24)) * 16;
            s.y16 = (14 + (int)(Rand() % 8)) * 16;
            s.vx = (int)(Rand() % 9) - 4;
            s.vy = 8 + Rand() % 10;
            s.life = 18 + Rand() % 25;
        }
        s.life--;
        if (Rand() % 4 == 0) s.vx += (int)(Rand() % 5) - 2;
        s.x16 += s.vx;
        s.y16 -= s.vy;
        if (s.y16 < 0) { s.life = 0; continue; }
        const int lvl = 90 + s.life * 4;
        Put(fb, s.x16 / 16, s.y16 / 16, lvl + 60, lvl * 2 / 3, lvl / 8);
    }
}

void FireAnim::Step(uint8_t* fb)
{
    Burn();
    DrawFlames(fb);
    DrawSparks(fb);
    _frame++;
}
