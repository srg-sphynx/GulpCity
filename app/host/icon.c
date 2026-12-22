/* icon.c <icon.bgra> [preview.bmp]: the Home screen icon, 112 x 112, from the game's own
 * models: a tower tipping into a pink hole. */
#include "../core/gulp.c"
#include "soft.h"
#define N 112
#define K 4
int main(int c, char **v)
{
    gc_config cf = { .max_tris = 1250, .seed = 3 }; FILE *f; static uint8_t o[N * N * 4]; gc_init(&cf, 0, 0); soft_init(N * K, N * K);
    r_begin(N * K, N * K, 1250); ui.s = N * K / 112.f; ui.w = ui.h = 112;
    n_ob = 0; for (int i = 0; i < CELLS * CELLS; i++) head[i] = -1;
    n_ho = 1; ho[0] = (hole_t){ .x = 100, .z = 100, .r = 8.8f, .alive = 1, .skin = 0 }; g.theme = 0; g.t = 0;
    for (int z = 0; z < NB; z++) for (int x = 0; x < NB; x++) for (int k = 0; k < 4; k++) mat[z][x][k] = G_GRASS;
    { int i = put(M_SHOP, 99.2f, 98.4f, .4f, 0xffd9a0); ob[i].tilt = .5f; ob[i].lx = .75f; ob[i].lz = .66f; ob[i].y = -1.4f; ob[i].state = FALL; ob[i].hole = 0; }
    put(M_CAR, 108.f, 108.2f, 2.3f, 0xffc93c); put(M_TREE, 89.8f, 107.4f, 0, 0x7fd257); put(M_TREE, 110.4f, 91.6f, 0, 0x62c04a); put(M_TREE, 89.4f, 92.4f, 1, 0xf2a14a);
    camera(100, 99.4f, 26.f, .95f, 0);
    draw_city(0, -1);
    { gc_list l = { rv, ri, rd, r_nv, r_ni, r_nd, { PIT / 65536 / 255.f, .03f, .13f } }; soft_draw(&l); if (c > 2) soft_save(v[2]); }
    for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) {       /* rounded corners like the others */
        float s[3] = { 0 }, a = 0; for (int j = 0; j < K; j++) for (int i = 0; i < K; i++) { float px = x + (i + .5f) / K, py = y + (j + .5f) / K, r = 20, dx = fmaxf(0, fmaxf(r - px, px - (N - r))), dy = fmaxf(0, fmaxf(r - py, py - (N - r))); if (dx * dx + dy * dy <= r * r) { a++; for (int q = 0; q < 3; q++) s[q] += F[((y * K + j) * N * K + x * K + i) * 3 + q]; } }
        for (int q = 0; q < 3; q++) o[(y * N + x) * 4 + q] = (uint8_t)(a ? s[2 - q] / a * 255 : 0); o[(y * N + x) * 4 + 3] = (uint8_t)(a / (K * K) * 255);
    }
    f = fopen(v[1], "wb"); fwrite(o, sizeof o, 1, f); fclose(f); return 0;
}
