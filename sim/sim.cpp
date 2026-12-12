// PC-Simulator: schreibt N Frames der Animation als PPM nach argv[1]-Verzeichnis
#include "../main/tree_anim.h"
#include <stdio.h>
#include <stdlib.h>
int main(int argc, char** argv)
{
    const char* dir = argc > 1 ? argv[1] : ".";
    int n = argc > 2 ? atoi(argv[2]) : 150;
    TreeAnim anim;
    static uint8_t fb[TREE_W * TREE_H * 3];
    for (int i = 0; i < n; i++)
    {
        anim.Step(fb);
        char name[256];
        snprintf(name, sizeof name, "%s/f%04d.ppm", dir, i);
        FILE* f = fopen(name, "wb");
        fprintf(f, "P6\n%d %d\n255\n", TREE_W, TREE_H);
        fwrite(fb, 1, sizeof fb, f);
        fclose(f);
    }
}
