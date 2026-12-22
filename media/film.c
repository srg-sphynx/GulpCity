/* film.c <raw file>: the game plays itself; every second frame is written as 240 x 432 RGB.
 * Seven short scenes, one in each city, growing between them. */
#include "../app/core/gulp.c"
#include "../app/host/soft.h"
static uint32_t ms = 1000; static const gc_list *L; static FILE *out;
static void frame(int down, int x, int y) { gc_input in = { .w = 240, .h = 432, .ms = ms += 16, .down = down, .x = x, .y = y }; L = gc_frame(&in); }
static void run(int n, int film)
{
    static float x, z;
    while (n--) {
        if (g.playing && gm.screen == S_PLAY && ho[0].alive) { hole_t k = ho[0]; ho[0].dx = x; ho[0].dz = z; ho[0].skill = .95f; steer(0); x = ho[0].dx; z = ho[0].dz; ho[0].dx = k.dx; ho[0].dz = k.dz; if (!gm.joy) frame(1, 120, 324); else frame(1, (int)((gm.jx + x * 24) * ui.s), (int)((gm.jy + z * 24) * ui.s)); }
        else frame(0, 0, 0);
        if (film && n % 2 == 0) { soft_draw(L); for (int k = 0; k < 240 * 432 * 3; k++) fputc((int)(F[k] * 255), out); }
    }
}
int main(int c, char **v)
{
    static const int SKIN_OF[7] = { 0, 12, 10, 14, 18, 13, 21 }, GIVE[7] = { 6, 60, 180, 420, 300, 900, 1400 };
    gc_config cf = { .max_tris = 1250, .seed = 41 }; (void)c; out = fopen(v[1], "wb"); gc_init(&cf, 0, 0); soft_init(240, 432); sv.xp = 2000; sv.coins = 512; sv.seen = 1;
    for (int t = 0; t < N_CITIES; t++) { sv.theme = t; sv.mode = CLASSIC; sv.skin = SKIN_OF[t]; begin(); run(260, 0); give(0, GIVE[t]); run(200, 0); run(150, 1); }
    fclose(out); return 0;
}
