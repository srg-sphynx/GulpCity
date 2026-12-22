/* logo.c <raw file>: the title lettering from the game's own art, 1408 x 624 RGBA. */
#include "../app/art/canvas.h"
#include "../app/art/textures.h"
int main(int c, char **v)
{
    FILE *f = fopen(v[c - 1], "wb"); int X = 0, Y = 0; paint_art();
    for (int k = 0; k < n_art; k++) if (!strcmp(ART[k].name, "LOGO")) { X = ART[k].x; Y = ART[k].y; }
    for (int y = 0; y < 78 * SS; y++) for (int x = 0; x < 176 * SS; x++) { col q = C[Y * SS + y][X * SS + x]; fputc((int)(q.r * 255), f); fputc((int)(q.g * 255), f); fputc((int)(q.b * 255), f); fputc((int)(q.a * 255), f); }
    fclose(f); return 0;
}
