// PC-Simulator Kaminfeuer: schreibt N Frames als PPM nach argv[1]-Verzeichnis
#include "../main/fire_anim.h"
#include <stdio.h>
#include <stdlib.h>
int main(int argc, char** argv)
{
    const char* dir = argc > 1 ? argv[1] : ".";
    int n = argc > 2 ? atoi(argv[2]) : 150;
    static FireAnim anim;
    static uint8_t fb[FIRE_W * FIRE_H * 3];
    for (int i = 0; i < n; i++)
    {
        anim.Step(fb);
        char name[256];
        snprintf(name, sizeof name, "%s/f%04d.ppm", dir, i);
        FILE* f = fopen(name, "wb");
        if (!f) return 1;
        fprintf(f, "P6\n%d %d\n255\n", FIRE_W, FIRE_H);
        fwrite(fb, 1, sizeof fb, f);
        fclose(f);
    }
}
