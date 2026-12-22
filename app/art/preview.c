/* preview.c <dir>: write every atlas as a bitmap at 4x, to look at. */
#include "canvas.h"
#include "textures.h"
static void bmp(const char *dir, const char *name, unsigned bg)
{
    char p[512]; snprintf(p, sizeof p, "%s/%s.bmp", dir, name); FILE *f = fopen(p, "wb");
    int k = 4, w = AW * k, h = AH * k; uint8_t hd[54] = { 'B', 'M' }; *(uint32_t *)(hd + 2) = 54 + w * h * 4; hd[10] = 54; hd[14] = 40; *(int *)(hd + 18) = w; *(int *)(hd + 22) = -h; hd[26] = 1; hd[28] = 32; fwrite(hd, 54, 1, f);
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { col s = { 0 }; for (int j = 0; j < SS / k; j++) for (int i = 0; i < SS / k; i++) { col d = rgb(bg); over(&d, C[y * (SS / k) + j][x * (SS / k) + i]); s.r += d.r; s.g += d.g; s.b += d.b; }
        float n = (SS / k) * (SS / k); uint8_t q[4] = { (uint8_t)(s.b / n * 255), (uint8_t)(s.g / n * 255), (uint8_t)(s.r / n * 255), 255 }; fwrite(q, 4, 1, f); }
    fclose(f);
}
int main(int c, char **v)
{
    const char *d = c > 1 ? v[1] : "."; char n[32];
    for (int t = 0; t < N_THEMES; t++) { paint_ground(t); snprintf(n, 32, "ground%d", t); bmp(d, n, 0); }
    for (int t = 0; t < 2; t++) { paint_world(t); snprintf(n, 32, "world%d", t); bmp(d, n, 0); }
    paint_ui(); bmp(d, "ui", 0x6a7ab0); paint_art(); bmp(d, "art", 0x6a7ab0);
}
