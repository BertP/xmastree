#include "tree_anim.h"
#include <stdlib.h>

namespace {
struct Tier { int y0, y1, hw0, hw1; };
const int CX = 16;
const Tier TIERS[] = { {9, 23, 1, 9}, {20, 38, 4, 12}, {34, 53, 6, 15} };
const int TRUNK_Y0 = 54, TRUNK_Y1 = 60, TRUNK_X0 = 14, TRUNK_X1 = 18;

// maximale Schneehoehe je Spalte: zwei flache, weiche Huegel knapp bis ueber den Stamm (Zweige enden bei y = 53)
const uint8_t GROUND_LIMIT[TREE_W] = { 9,9,9,9,10,10,10,10,11,11,11,10,10,10,9,9, 9,9,10,10,10,10,11,11,11,10,10,10,10,9,9,9 };

// Santa mit Schlitten und Rentier, blickt nach rechts, 21 x 8 Pixel (N = Nase, H = Leuchten um die Nase)
const int SANTA_W = 21, SANTA_H = 8;
const int SANTA_R = 13;                       // halbe Kantenlaenge des Zeichenbereichs nach der Drehung
const int SANTA_COS = 240, SANTA_SIN = 88;    // cos/sin von 20 Grad, mal 256
const char* const SANTA[SANTA_H] = {
    "...W............A.A..",
    "....RR..........AAA..",
    "....SS..........BBBNH",
    "...RWW.....BBBBBBBBNH",
    "...RRRR....BBBBB.....",
    ".RRRRRRRRRLBBBBB.....",
    "GRRRRRRRRR...........",
    "GGGGGGGGGGG..........",
};

struct Rgb { uint8_t r, g, b; };
const Rgb PALETTE[] = { {255, 20, 20}, {255, 170, 20}, {50, 90, 255}, {255, 50, 200}, {255, 255, 255} };
const int PALETTE_N = sizeof(PALETTE) / sizeof(PALETTE[0]);

inline void Put(uint8_t* fb, int x, int y, int r, int g, int b)
{
    if (x < 0 || y < 0 || x >= TREE_W || y >= TREE_H) return;
    if (r > 255) r = 255;
    if (g > 255) g = 255;
    if (b > 255) b = 255;
    uint8_t* p = fb + (y * TREE_W + x) * 3;
    p[0] = r; p[1] = g; p[2] = b;
}
inline void PutScaled(uint8_t* fb, int x, int y, Rgb c, int level)  // level 0..255
{
    Put(fb, x, y, c.r * level / 255, c.g * level / 255, c.b * level / 255);
}
inline int Tri(uint16_t p)  // 0..254 Dreieckswelle
{
    p &= 255;
    return p < 128 ? p * 2 : (255 - p) * 2;
}
}  // namespace

TreeAnim::TreeAnim(uint32_t seed)
    : _lightCount(0), _spotCount(0), _snowCount(0), _ground{}, _meteorActive(false), _meteorX16(0), _meteorY16(0), _meteorVX16(0), _meteorTimer(50), _santaActive(false), _santaToRight(true), _santaStep(0), _santaTimer(200), _rng(seed ? seed : 1), _frame(0)
{
    for (int i = 0; i < MAX_SPARKS; i++) _sparks[i] = {0, 0, 0, 0};
    _reqSanta = 0; _reqMeteor = 0; _reqSnowReset = 0;
    _meteorToRight = false;
    _snowTarget = 19;
    BuildTree();
}

uint32_t TreeAnim::Rand()
{
    _rng ^= _rng << 13;
    _rng ^= _rng >> 17;
    _rng ^= _rng << 5;
    return _rng;
}

bool TreeAnim::InsideTree(int x, int y, int* edgeDist) const
{
    bool inside = false;
    int best = -1;
    for (const Tier& t : TIERS)
    {
        if (y < t.y0 || y > t.y1) continue;
        int h = t.y1 - t.y0;
        int hw = t.hw0 + ((t.hw1 - t.hw0) * (y - t.y0) * 2 + h) / (2 * h);  // gerundet
        int d = x - CX;
        if (d < 0) d = -d;
        if (d <= hw && hw - d > best) { best = hw - d; inside = true; }
    }
    if (edgeDist) *edgeDist = best;
    return inside;
}

void TreeAnim::BuildTree()
{
    // Lichter mit Mindestabstand zufaellig, aber reproduzierbar (feste Seed) auf den Baum verteilen
    for (int attempt = 0; attempt < 3000 && _lightCount < MAX_LIGHTS; attempt++)
    {
        int x = CX - 14 + (int)(Rand() % 29);
        int y = 11 + (int)(Rand() % 42);
        int e;
        if (!InsideTree(x, y, &e) || e < 2) continue;
        if (!InsideTree(x + 1, y + 1, &e) || e < 1) continue;
        bool ok = true;
        for (int i = 0; i < _lightCount; i++)
        {
            int dx = _lights[i].x - x, dy = _lights[i].y - y;
            if (dx < 0) dx = -dx;
            if (dy < 0) dy = -dy;
            if ((dx > dy ? dx : dy) < 3) { ok = false; break; }
        }
        if (!ok) continue;

        Light& l = _lights[_lightCount++];
        l.x = x; l.y = y;
        int r = Rand() % 10;
        l.kind = r < 5 ? BALL : (r < 7 ? CANDLE : SPARKLE);
        l.color = Rand() % PALETTE_N;
        l.phase = Rand() & 255;
        if (l.kind == SPARKLE) l.phase = 0;  // Funkeln startet im Ruhezustand
        l.timer = 10 + Rand() % 100;
        l.level = 0;
    }
    for (int i = 0; i < MAX_FLAKES; i++)
    {
        _flakes[i].x = Rand() % TREE_W;
        _flakes[i].y16 = (Rand() % TREE_H) * 16;
        _flakes[i].active = i < 16;
    }
    // Schneeplaetze: Seitenraender und Oberkanten der Zweige
    for (int y = TIERS[0].y0; y < TRUNK_Y0; y++)
    {
        for (int x = 0; x < TREE_W && _spotCount < MAX_SPOTS; x++)
        {
            int e;
            if (!InsideTree(x, y, &e)) continue;
            if (e == 0 || !InsideTree(x, y - 1, nullptr)) _spots[_spotCount++] = { (int8_t)x, (int8_t)y };
        }
    }
    for (int i = _spotCount - 1; i > 0; i--)
    {
        int j = Rand() % (i + 1);
        Spot t = _spots[i]; _spots[i] = _spots[j]; _spots[j] = t;
    }
}

void TreeAnim::DrawTree(uint8_t* fb) const
{
    for (int y = TIERS[0].y0; y <= TRUNK_Y1; y++)
    {
        for (int x = CX - 15; x <= CX + 15; x++)
        {
            int e;
            if (y >= TRUNK_Y0)
            {
                if (x >= TRUNK_X0 && x <= TRUNK_X1) Put(fb, x, y, 70, 38, 10);
                continue;
            }
            if (!InsideTree(x, y, &e)) continue;
            int g = 62 + (((x * 7 + y * 13) & 3) * 9);  // leichte Textur
            if (e == 0) g += 28;                        // hellere Kante
            Put(fb, x, y, 0, g, 14);
        }
    }
}

void TreeAnim::DrawStar(uint8_t* fb)
{
    int t = Tri(_frame * 3);
    int lvl = 190 + t * 65 / 254;
    Rgb gold = {255, 190, 30};
    const int sy = TIERS[0].y0 - 3;  // Sternmitte
    PutScaled(fb, CX, sy, gold, lvl);
    for (int d = 1; d <= 2; d++)
    {
        int l = d == 1 ? lvl * 3 / 4 : lvl / 3;
        PutScaled(fb, CX - d, sy, gold, l);
        PutScaled(fb, CX + d, sy, gold, l);
        PutScaled(fb, CX, sy - d, gold, l);
        PutScaled(fb, CX, sy + d, gold, l);
    }
    // gelegentliches weisses Aufblitzen
    if ((_frame % 160) < 4) Put(fb, CX, sy, 255, 255, 255);
}

void TreeAnim::DrawLight(uint8_t* fb, Light& l)
{
    const Rgb c = PALETTE[l.color];
    switch (l.kind)
    {
    case BALL:
    {
        l.phase += 3 + (l.x & 3);
        int lvl = 70 + Tri(l.phase) * 185 / 254;
        PutScaled(fb, l.x, l.y, c, lvl);
        PutScaled(fb, l.x + 1, l.y, c, lvl * 3 / 4);
        PutScaled(fb, l.x, l.y + 1, c, lvl * 3 / 4);
        PutScaled(fb, l.x + 1, l.y + 1, c, lvl / 2);
        // Glanzpunkt
        Put(fb, l.x, l.y, c.r * lvl / 255 / 2 + 128, c.g * lvl / 255 / 2 + 128, c.b * lvl / 255 / 2 + 128);
        break;
    }
    case CANDLE:
    {
        // Kerzenkoerper (cremefarben) und flackernde Flamme darueber
        Put(fb, l.x, l.y + 1, 150, 140, 110);
        if ((_frame & 1) == 0 || l.level == 0) l.level = 140 + Rand() % 116;
        Put(fb, l.x, l.y, l.level, l.level * 2 / 3 , l.level / 10);
        break;
    }
    case SPARKLE:
    {
        if (l.phase == 0)
        {
            if (l.timer == 0) { l.phase = 8; l.timer = 25 + Rand() % 110; }
            else l.timer--;
            break;
        }
        int k = l.phase--;  // 8..1
        int lvl = k * 255 / 8;
        Put(fb, l.x, l.y, lvl, lvl, lvl);
        if (k > 3)
        {
            int a = lvl / 2;
            Put(fb, l.x - 1, l.y, a, a, a);
            Put(fb, l.x + 1, l.y, a, a, a);
            Put(fb, l.x, l.y - 1, a, a, a);
            Put(fb, l.x, l.y + 1, a, a, a);
        }
        break;
    }
    }
}

int TreeAnim::SnowTarget() const
{
    // Dreieckswelle: Schneefall nimmt zu und ab, Start bei mittlerer Staerke und steigend
    const int half = SNOW_PERIOD / 2;
    int phase = (int)((_frame + SNOW_PERIOD / 4) % SNOW_PERIOD);
    int p = phase < half ? phase : SNOW_PERIOD - phase;
    return MIN_FLAKES + (MAX_FLAKES - MIN_FLAKES) * (p * 256 / half) / 256;
}

void TreeAnim::DrawFlakes(uint8_t* fb)
{
    for (int i = 0; i < MAX_FLAKES; i++)
    {
        Flake& f = _flakes[i];
        if (!f.active)
        {
            // bei staerkerem Schneefall nach und nach oben neue Flocken starten
            if (i >= _snowTarget || (int)(_frame & 7) != (i & 7)) continue;
            f.active = true;
            f.y16 = 0;
            f.x = Rand() % TREE_W;
        }
        f.y16 += FLAKE_SPEED;
        if (f.y16 / 16 >= TREE_H - _ground[f.x])  // auf Boden oder Schneedecke angekommen
        {
            Land(f.x);
            f.y16 = 0;
            f.x = Rand() % TREE_W;
            if (i >= _snowTarget) { f.active = false; continue; }  // bei schwachem Schneefall pausieren
        }
        int y = f.y16 / 16;
        if (!InsideTree(f.x, y, nullptr) && !(y >= TRUNK_Y0 && y <= TRUNK_Y1 && f.x >= TRUNK_X0 && f.x <= TRUNK_X1))
            Put(fb, f.x, y, 90, 95, 120);
    }
}

void TreeAnim::Land(int x)
{
    if (Rand() & 1) return;  // nur jede zweite Flocke bleibt liegen
    // in die Spalte der Umgebung rutschen, der am meisten zur Hoechsthoehe fehlt: die Decke waechst gleichmaessig
    int best = x;
    for (int n = x - 3; n <= x + 3; n++)
    {
        if (n < 0 || n >= TREE_W) continue;
        if (GROUND_LIMIT[n] - _ground[n] > GROUND_LIMIT[best] - _ground[best]) best = n;
    }
    if (_ground[best] < GROUND_LIMIT[best]) _ground[best]++;
}

void TreeAnim::MeltGround()
{
    // immer an der hoechsten Stelle abtauen, dadurch keine Zacken
    const int start = Rand() % TREE_W;
    int best = start;
    for (int k = 1; k < TREE_W; k++)
    {
        const int x = (start + k) % TREE_W;
        if (_ground[x] > _ground[best]) best = x;
    }
    if (_ground[best] > 0) _ground[best]--;
}

void TreeAnim::DrawSnow(uint8_t* fb)
{
    if (_snowTarget >= MELT_BELOW)
    {
        if (_frame % BRANCH_SNOW_FRAMES == BRANCH_SNOW_FRAMES - 1 && _snowCount < _spotCount / 2) _snowCount++;
    }
    else
    {
        if (_frame % GROUND_MELT_FRAMES == 0) MeltGround();
        if (_frame % BRANCH_MELT_FRAMES == 0 && _snowCount > 0) _snowCount--;
    }
    for (int i = 0; i < _snowCount; i++) Put(fb, _spots[i].x, _spots[i].y, 130, 145, 165);
}

void TreeAnim::DrawGround(uint8_t* fb)
{
    for (int x = 0; x < TREE_W; x++)
    {
        // Oberflaeche ueber 5 Spalten gemittelt zeichnen, das glaettet die einzelnen Flocken weg
        int sum = 0;
        for (int n = -2; n <= 2; n++)
        {
            int i = x + n;
            if (i < 0) i = 0;
            if (i >= TREE_W) i = TREE_W - 1;
            sum += _ground[i];
        }
        const int top = (sum + 2) / 5;
        for (int h = 0; h < top; h++) Put(fb, x, TREE_H - 1 - h, 120, 130, 160);
    }
}

void TreeAnim::DrawMeteor(uint8_t* fb)
{
    if (!_meteorActive)
    {
        if (_meteorTimer > 0) { _meteorTimer--; return; }
        // neue Sternschnuppe im oberen Drittel, Richtung zufaellig, leicht ansteigend
        _meteorToRight = !_meteorToRight;
        const bool toRight = _meteorToRight;
        _meteorVX16 = toRight ? 24 : -24;
        _meteorX16 = toRight ? -16 : TREE_W * 16;
        _meteorY16 = (10 + (int)(Rand() % 11)) * 16;  // steigt auf dem Weg um ca. 8 Pixel
        _meteorActive = true;
    }
    _meteorX16 += _meteorVX16;
    _meteorY16 -= 4;
    const int dir = _meteorVX16 > 0 ? 1 : -1;
    const int hx = _meteorX16 / 16;  // Division rundet gegen 0, Bereich ist hier symmetrisch genug
    for (int i = 0; i <= METEOR_TAIL; i++)
    {
        int lvl = 255 * (METEOR_TAIL + 1 - i) / (METEOR_TAIL + 1);
        lvl = lvl * lvl / 255;
        int x = hx - dir * i;
        int y = (_meteorY16 + i * 8 / 3) / 16;  // Schweif liegt unter dem Kopf
        if (i == 0) Put(fb, x, y, 255, 255, 255);
        else Put(fb, x, y, 170 * lvl / 255, 200 * lvl / 255, 255 * lvl / 255);
    }
    if ((dir > 0 && hx > TREE_W + METEOR_TAIL) || (dir < 0 && hx < -METEOR_TAIL))
    {
        _meteorActive = false;
        _meteorTimer = 100 + Rand() % 200;  // 4 bis 12 s
    }
}

void TreeAnim::EmitSpark(int cx, int cy)
{
    for (int i = 0; i < MAX_SPARKS; i++)
    {
        Spark& sp = _sparks[i];
        if (sp.life) continue;
        // Punkt hinter und auf Hoehe des Schlittens, in Spritekoordinaten, dann gedreht (Festkomma wie beim Sprite)
        int col = -1 - (int)(Rand() % 3), row = 3 + (int)(Rand() % 5);
        int px = 2 * col + 1 - SANTA_W, py = 2 * row + 1 - SANTA_H;
        int dx = (SANTA_COS * px + SANTA_SIN * py) / 512;
        int dy = (-SANTA_SIN * px + SANTA_COS * py) / 512;
        sp.x = cx + (_santaToRight ? dx : -1 - dx);
        sp.y = cy + dy;
        sp.life = 14 + Rand() % 12;
        sp.color = Rand() % 3;
        return;
    }
}

void TreeAnim::DrawSparks(uint8_t* fb)
{
    static const Rgb COL[3] = { {255, 205, 70}, {255, 255, 255}, {150, 200, 255} };
    for (int i = 0; i < MAX_SPARKS; i++)
    {
        Spark& sp = _sparks[i];
        if (!sp.life) continue;
        sp.life--;
        if (((sp.life + sp.x + sp.y) & 3) == 0) continue;  // funkelt: einzelne Frames aus
        PutScaled(fb, sp.x, sp.y, COL[sp.color], 70 + sp.life * 185 / 26);
    }
}

void TreeAnim::DrawSanta(uint8_t* fb)
{
    DrawSparks(fb);  // Funken liegen unter Santa und bleiben auch nach seinem Flug noch kurz sichtbar
    if (!_santaActive)
    {
        if (_santaTimer > 0) { _santaTimer--; return; }
        _santaToRight = !_santaToRight;  // Seite wechselt jedes Mal
        _santaStep = 0;
        _santaActive = true;
    }
    // Mittelpunkt fliegt von unten seitlich ins Bild, schraeg nach oben, links oder rechts oben hinaus
    const int xStart = _santaToRight ? -12 : TREE_W + 12;
    const int xEnd = _santaToRight ? TREE_W + 12 : -12;
    const int yStart = 26, yEnd = -12;
    const int cx = xStart + (xEnd - xStart) * _santaStep / SANTA_FRAMES;
    const int cy = yStart + (yEnd - yStart) * _santaStep / SANTA_FRAMES;
    const bool legsB = ((_frame / 4) & 1) != 0;

    // Sprite um TILT drehen (Nase nach oben), per Rueckwaertsabbildung ohne Luecken, Festkomma 1/256
    const int C = SANTA_COS, S = SANTA_SIN;
    for (int dy = -SANTA_R; dy < SANTA_R; dy++)
    {
        for (int dx = -SANTA_R; dx < SANTA_R; dx++)
        {
            int u = C * (2 * dx + 1) - S * (2 * dy + 1) + SANTA_W * 256;  // 1/512 Pixel
            int v = S * (2 * dx + 1) + C * (2 * dy + 1) + SANTA_H * 256;
            if (u < 0 || v < 0) continue;
            int col = u / 512, row = v / 512;
            if (col >= SANTA_W || row >= SANTA_H) continue;
            char ch = SANTA[row][col];
            if (row >= 6 && (col == (legsB ? 12 : 11) || col == (legsB ? 15 : 14))) ch = 'B';  // Beine
            if (ch == '.') continue;
            Rgb c;
            switch (ch)
            {
            case 'R': c = {215, 20, 25}; break;
            case 'W': c = {255, 255, 255}; break;
            case 'S': c = {255, 200, 160}; break;
            case 'G': c = {255, 190, 30}; break;
            case 'B': c = {140, 80, 30}; break;
            case 'A': c = {190, 140, 60}; break;
            case 'N': c = {255, 0, 0}; break;
            case 'H': { int g = 70 + Tri(_frame * 8) * 185 / 254; c = {(uint8_t)g, 0, 0}; break; }
            default:  c = {220, 200, 150}; break;  // 'L' Leine
            }
            Put(fb, cx + (_santaToRight ? dx : -1 - dx), cy + dy, c.r, c.g, c.b);
        }
    }
    // hinter den Kufen entstehen Funken, die dort liegen bleiben und ausfunkeln
    EmitSpark(cx, cy);
    if (_frame & 1) EmitSpark(cx, cy);

    if (++_santaStep > SANTA_FRAMES)
    {
        _santaActive = false;
        _santaTimer = 625 + Rand() % 250;  // 25 bis 35 s
    }
}

int TreeAnim::GroundSnowTotal() const
{
    int sum = 0;
    for (int x = 0; x < TREE_W; x++) sum += _ground[x];
    return sum;
}

void TreeAnim::Step(uint8_t* fb)
{
    for (int i = 0; i < TREE_W * TREE_H * 3; i++) fb[i] = 0;
    // Befehle von aussen (z. B. Webinterface) abarbeiten
    if (_reqSanta)     { _reqSanta = 0;     if (!_santaActive)  _santaTimer = 0; }
    if (_reqMeteor)    { _reqMeteor = 0;    if (!_meteorActive) _meteorTimer = 0; }
    if (_reqSnowReset) { _reqSnowReset = 0; for (int x = 0; x < TREE_W; x++) _ground[x] = 0; _snowCount = 0; }
    _snowTarget = SnowTarget();
    DrawFlakes(fb);
    DrawMeteor(fb);
    DrawTree(fb);
    DrawSnow(fb);
    for (int i = 0; i < _lightCount; i++) DrawLight(fb, _lights[i]);
    DrawGround(fb);
    DrawStar(fb);
    DrawSanta(fb);
    _frame++;
}
